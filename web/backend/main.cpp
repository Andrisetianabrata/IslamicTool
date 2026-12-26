// IslamicTool web backend: serves the C++ library results as JSON.
//
// This file does NOT reimplement any calendar or prayer-time formula.
// It only calls the library in ../../src (IslamicTool, JavaneseCalendar,
// AdhanCalendar) and formats the results. The library sources are used
// as-is; do not edit them for the web UI.
//
// Build (from web/):
//   g++ -std=c++11 -O2 -Wall -Wextra \
//       -I ../src ../src/IslamicTool.cpp backend/main.cpp \
//       -o backend/islamictool-server
// Run (from web/):
//   ./backend/islamictool-server 8080        # http://127.0.0.1:8080/
//   ./backend/islamictool-server --export 2026-12 data.json
//
// API: GET /api/month?year=2026&month=12&lat=-6.2088&lng=106.8456
//           &tz=420&method=9&madhab=0
//   method: 0 MWL, 1 Egyptian, 2 Karachi, 3 Umm Al-Qura, 4 Gulf,
//           5 Moon Sighting, 6 North America, 7 Kuwait, 8 Qatar,
//           9 Custom (Fajr 20 deg, Isha 18 deg, as in examples/PrayerTimes),
//           10 Tehran, 11 Jafari, 12 Singapore, 13 France, 14 Turkey,
//           15 Russia, 16 Dubai, 17 JAKIM, 18 Tunisia, 19 Algeria,
//           20 Indonesia, 21 Morocco, 22 Portugal, 23 Jordan
//   madhab: 0 Syafi'i, 1 Hanafi

#define JAVANESE_CALENDAR 1
#define ADHAN_CALENDAR 1
#include "IslamicTool.h"
#include "JavaneseCalendar.h"
#include "AdhanCalendar.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

using namespace islamictool;
using namespace islamictool::adhan;
using namespace islamictool::javanese;

namespace {

const char* kMethodNames[] = {
    "Muslim World League", "Egyptian", "Karachi", "Umm Al-Qura", "Gulf",
    "Moon Sighting Committee", "North America", "Kuwait", "Qatar",
    "Kustom (Fajr 20, Isya 18)", "Tehran", "Jafari", "Singapore", "France",
    "Turkey", "Russia", "Dubai", "JAKIM", "Tunisia", "Algeria", "Indonesia",
    "Morocco", "Portugal", "Jordan"};

struct Params {
  int year;
  int month;
  double lat;
  double lng;
  int tzMinutes;
  int method;
  int madhab;
  Params()
      : year(2026), month(12), lat(-1.24025), lng(116.87376),
        tzMinutes(480), method(9), madhab(0) {}
};

int daysInGregorianMonth(int year, int month) {
  int count = 0;
  for (int day = 1; day <= 31; ++day) {
    GregorianDate g = {year, (uint8_t)month, (uint8_t)day};
    if (isGregorianDateValid(g)) ++count;
  }
  return count;
}

// Weekday (0 = Sunday) from the library where available; the JDN anchor
// (JDN 2451545 = Saturday 2000-01-01) only covers dates outside both the
// Umm Al-Qura and Javanese ranges. Glue for the grid, not a conversion.
int weekdayOf(const GregorianDate& date) {
  UmmAlQuraDate umm;
  if (createUmmAlQuraDate(date, umm) == STATUS_OK) return umm.weekday;
  JavaneseDate jav;
  JavaneseDayInfo info;
  if (createJavaneseDate(date, jav) == STATUS_OK &&
      javaneseDayInfo(jav, info) == STATUS_OK) {
    return (int)info.weekday;
  }
  long long diff = (long long)gregorianToJdn(date) - 2451545;
  long long wd = (diff % 7 + 7 + 6) % 7;  // 6 = Saturday.
  return (int)wd;
}

std::string fmtTime(int32_t seconds) {
  long long s = seconds;
  s = ((s % 86400) + 86400) % 86400;
  char buf[8];
  std::snprintf(buf, sizeof(buf), "%02lld:%02lld", s / 3600, (s % 3600) / 60);
  return std::string(buf);
}

int32_t wrapped(int32_t seconds) {
  long long s = seconds;
  return (int32_t)(((s % 86400) + 86400) % 86400);
}

void appendf(std::string& out, const char* fmt, ...) {
  char buf[1024];
  va_list ap;
  va_start(ap, fmt);
  std::vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);
  out += buf;
}

std::string jsonEscape(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    char c = s[i];
    if (c == '"' || c == '\\') { out += '\\'; out += c; }
    else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); out += b; }
    else out += c;
  }
  return out;
}

std::string quoted(const char* s) {
  return "\"" + jsonEscape(s ? s : "") + "\"";
}

// Returns "" on success, otherwise an error message.
std::string buildMonthJson(const Params& p, std::string& out) {
  if (p.month < 1 || p.month > 12) return "month out of range (1-12)";
  if (p.year < 1600 || p.year > 2400) return "year out of range (1600-2400)";
  if (!(p.lat >= -90 && p.lat <= 90)) return "lat out of range (-90-90)";
  if (!(p.lng >= -180 && p.lng <= 180)) return "lng out of range (-180-180)";
  if (p.tzMinutes < -840 || p.tzMinutes > 840) return "tz out of range (-840-840)";
  if (p.method < 0 || p.method > 23) return "method out of range (0-23)";
  if (p.madhab < 0 || p.madhab > 1) return "madhab out of range (0-1)";

  CalculationParameters params;
  if (p.method == ADHAN_OTHER) {
    params = customParameters(20, 18);  // examples/PrayerTimes default.
  } else {
    params = parametersForMethod((CalculationMethod)p.method);
  }
  params.madhab = (Madhab)p.madhab;
  Coordinates coord = {(float)p.lat, (float)p.lng};

  int dim = daysInGregorianMonth(p.year, p.month);
  GregorianDate first = {p.year, (uint8_t)p.month, 1};
  int firstWeekday = weekdayOf(first);

  out.clear();
  appendf(out,
          "{\"year\":%d,\"month\":%d,\"daysInMonth\":%d,\"firstWeekday\":%d,"
          "\"lat\":%.10g,\"lng\":%.10g,\"tzMinutes\":%d,\"method\":%d,"
          "\"methodName\":%s,\"madhab\":%d,\"days\":[",
          p.year, p.month, dim, firstWeekday, p.lat, p.lng, p.tzMinutes,
          p.method, quoted(kMethodNames[p.method]).c_str(), p.madhab);

  for (int day = 1; day <= dim; ++day) {
    GregorianDate g = {p.year, (uint8_t)p.month, (uint8_t)day};
    if (day > 1) out += ",";
    char dateBuf[16];
    std::snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d", p.year, p.month, day);
    int wd = (day == 1) ? firstWeekday : weekdayOf(g);
    appendf(out, "{\"date\":%s,\"weekday\":%d,\"weekdayName\":%s,\"gregorian\":"
                 "{\"year\":%d,\"month\":%d,\"day\":%d}",
            quoted(dateBuf).c_str(), wd, quoted(weekdayName((uint8_t)wd)).c_str(),
            p.year, p.month, day);

    // Hijriah aritmetik (siklus 30 tahun).
    HijriDate hijri;
    if (createHijriDate(g, hijri) == STATUS_OK) {
      std::string name = hijriMonthName(hijri.month);
      appendf(out, ",\"hijri\":{\"day\":%d,\"month\":%d,\"monthName\":%s,\"year\":%d}",
              hijri.day, hijri.month, quoted(name.c_str()).c_str(), hijri.year);
    } else {
      out += ",\"hijri\":null";
    }

    // Hijriah Umm Al-Qura (tabel resmi, 1937-03-14 .. 2077-11-16).
    UmmAlQuraDate umm;
    if (createUmmAlQuraDate(g, umm) == STATUS_OK) {
      std::string name = hijriMonthName(umm.month);
      appendf(out, ",\"ummAlQura\":{\"day\":%d,\"month\":%d,\"monthName\":%s,\"year\":%d}",
              umm.day, umm.month, quoted(name.c_str()).c_str(), umm.year);
    } else {
      out += ",\"ummAlQura\":null";
    }

    // Kalender Jawa (1867-2106 AJ).
    JavaneseDate jav;
    if (createJavaneseDate(g, jav) == STATUS_OK) {
      JavaneseDayInfo info;
      JavaneseYearInfo yinfo;
      javaneseDayInfo(jav, info);
      Status ys = javaneseYearInfo(jav.year, yinfo);
      std::string mName = javaneseMonthName(jav.month);
      std::string yName = javaneseYearName(ys == STATUS_OK ? (uint8_t)yinfo.year : 0);
      std::string dName = dintenName(info.dinten);
      std::string pName = pasaranName(info.pasaran);
      // pasaranNeptu/dintenBobot sengaja tidak diekspos: di library
      // nilainya tidak diperbarui javaneseDayInfo() untuk hari > 1
      // (masih nilai hari ke-1 bulan ybs), jadi menyesatkan di UI.
      appendf(out,
              ",\"javanese\":{\"day\":%d,\"month\":%d,\"monthName\":%s,"
              "\"year\":%d,\"yearName\":%s,\"winduYear\":%d,"
              "\"kurup\":%s,\"dintenName\":%s,\"pasaranName\":%s,"
              "\"yearNeptu\":%d}",
              jav.day, jav.month, quoted(mName.c_str()).c_str(), jav.year,
              quoted(yName.c_str()).c_str(),
              ys == STATUS_OK ? (int)yinfo.year : 0,
              quoted(ys == STATUS_OK && yinfo.kurup == KURUP_ANENHING
                         ? "Anenhing" : "Asapon").c_str(),
              quoted(dName.c_str()).c_str(), quoted(pName.c_str()).c_str(),
              ys == STATUS_OK ? (int)yinfo.neptu : 0);
    } else {
      out += ",\"javanese\":null";
    }

    // Jadwal sholat (detik lokal sejak tengah malam, sudah di-wrap backend).
    PrayerTimes times;
    if (createPrayerTimes(g, coord, params, p.tzMinutes, times) == STATUS_OK) {
      const int32_t vals[8] = {times.fajr, times.sunrise, times.dhuhr,
                               times.asr, times.maghrib, times.isha,
                               times.imsak, times.duha};
      const char* keys[8] = {"fajr",   "sunrise", "dhuhr", "asr",
                             "maghrib", "isha",    "imsak", "duha"};
      out += ",\"prayer\":{";
      for (int i = 0; i < 8; ++i) {
        if (i) out += ",";
        appendf(out, "\"%s\":{\"seconds\":%d,\"time\":%s}", keys[i],
                wrapped(vals[i]), quoted(fmtTime(vals[i]).c_str()).c_str());
      }
      out += "}";
    } else {
      out += ",\"prayer\":null";
    }
    out += "}";
  }
  out += "]}";
  return "";
}

bool readFile(const std::string& path, std::string& out) {
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  char buf[8192];
  size_t n;
  while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
  std::fclose(f);
  return true;
}

bool fileExists(const std::string& path) {
  struct stat st;
  return ::stat(path.c_str(), &st) == 0;
}

std::string webRoot() {
  if (fileExists("index.html")) return ".";
  if (fileExists("web/index.html")) return "web";
  return ".";
}

const char* contentType(const std::string& path) {
  if (path.size() >= 5 && path.compare(path.size() - 5, 5, ".html") == 0) return "text/html; charset=utf-8";
  if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".css") == 0) return "text/css; charset=utf-8";
  if (path.size() >= 3 && path.compare(path.size() - 3, 3, ".js") == 0) return "text/javascript; charset=utf-8";
  if (path.size() >= 5 && path.compare(path.size() - 5, 5, ".json") == 0) return "application/json; charset=utf-8";
  if (path.size() >= 4 && path.compare(path.size() - 4, 4, ".svg") == 0) return "image/svg+xml";
  return "application/octet-stream";
}

void sendAll(int fd, const std::string& data) {
  size_t sent = 0;
  while (sent < data.size()) {
    ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, 0);
    if (n <= 0) break;
    sent += (size_t)n;
  }
}

void sendResponse(int fd, int code, const char* type, const std::string& body) {
  std::string head;
  appendf(head,
          "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
          "Connection: close\r\n\r\n",
          code, code == 200 ? "OK" : (code == 400 ? "Bad Request" : "Not Found"),
          type, body.size());
  sendAll(fd, head);
  sendAll(fd, body);
}

bool queryValue(const std::string& query, const char* key, std::string& value) {
  std::string pat = std::string(key) + "=";
  size_t pos = query.find(pat);
  if (pos == std::string::npos) return false;
  pos += pat.size();
  size_t end = query.find('&', pos);
  value = query.substr(pos, end == std::string::npos ? std::string::npos : end - pos);
  return true;
}

Params paramsFromQuery(const std::string& query) {
  Params p;
  std::string v;
  if (queryValue(query, "year", v)) p.year = std::atoi(v.c_str());
  if (queryValue(query, "month", v)) p.month = std::atoi(v.c_str());
  if (queryValue(query, "lat", v)) p.lat = std::atof(v.c_str());
  if (queryValue(query, "lng", v)) p.lng = std::atof(v.c_str());
  if (queryValue(query, "tz", v)) p.tzMinutes = std::atoi(v.c_str());
  if (queryValue(query, "method", v)) p.method = std::atoi(v.c_str());
  if (queryValue(query, "madhab", v)) p.madhab = std::atoi(v.c_str());
  return p;
}

int serve(int port) {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) { std::perror("socket"); return 1; }
  int one = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  struct sockaddr_in addr;
  std::memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_port = htons((uint16_t)port);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // 127.0.0.1 only.
  if (::bind(fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
    std::perror("bind"); ::close(fd); return 1;
  }
  if (::listen(fd, 16) < 0) { std::perror("listen"); ::close(fd); return 1; }
  std::printf("IslamicTool web: http://127.0.0.1:%d/  (web root: %s)\n", port,
              webRoot().c_str());
  std::fflush(stdout);

  for (;;) {
    int c = ::accept(fd, NULL, NULL);
    if (c < 0) continue;
    std::string req;
    char buf[4096];
    struct timeval tv;
    tv.tv_sec = 5; tv.tv_usec = 0;
    ::setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    while (req.find("\r\n\r\n") == std::string::npos && req.size() < 16384) {
      ssize_t n = ::recv(c, buf, sizeof(buf), 0);
      if (n <= 0) break;
      req.append(buf, (size_t)n);
    }
    // Request line: METHOD SP PATH SP HTTP/...
    std::string path = "/";
    size_t sp1 = req.find(' ');
    if (sp1 != std::string::npos) {
      size_t sp2 = req.find(' ', sp1 + 1);
      if (sp2 != std::string::npos) path = req.substr(sp1 + 1, sp2 - sp1 - 1);
    }
    std::string route = path, query;
    size_t q = path.find('?');
    if (q != std::string::npos) {
      route = path.substr(0, q);
      query = path.substr(q + 1);
    }

    if (route == "/api/month") {
      Params p = paramsFromQuery(query);
      std::string json, err = buildMonthJson(p, json);
      if (!err.empty()) {
        sendResponse(c, 400, "application/json; charset=utf-8",
                     "{\"error\":" + quoted(err.c_str()) + "}");
      } else {
        sendResponse(c, 200, "application/json; charset=utf-8", json);
      }
    } else {
      if (route == "/") route = "/index.html";
      bool safe = route.find("..") == std::string::npos &&
                  (route == "/index.html" || route == "/css/app.css" ||
                   route == "/js/app.js" || route == "/data.json" ||
                   route == "/favicon.svg");
      std::string body;
      std::string full = webRoot() + route;
      if (safe && readFile(full, body)) {
        sendResponse(c, 200, contentType(route), body);
      } else {
        sendResponse(c, 404, "application/json; charset=utf-8",
                     "{\"error\":\"not found\"}");
      }
    }
    ::close(c);
  }
  return 0;
}

void usage() {
  std::printf(
      "Usage:\n"
      "  islamictool-server [port]                     serve web/ on 127.0.0.1\n"
      "  islamictool-server --export YYYY-MM out.json [lat lng tz method madhab]\n");
}

}  // namespace

int main(int argc, char** argv) {
  if (argc >= 2 && std::strcmp(argv[1], "--export") == 0) {
    if (argc < 4) { usage(); return 2; }
    Params p;
    // YYYY-MM
    p.year = std::atoi(argv[2]);
    const char* dash = std::strchr(argv[2], '-');
    p.month = dash ? std::atoi(dash + 1) : 1;
    if (argc > 4) p.lat = std::atof(argv[4]);
    if (argc > 5) p.lng = std::atof(argv[5]);
    if (argc > 6) p.tzMinutes = std::atoi(argv[6]);
    if (argc > 7) p.method = std::atoi(argv[7]);
    if (argc > 8) p.madhab = std::atoi(argv[8]);
    std::string json;
    std::string err = buildMonthJson(p, json);
    if (!err.empty()) {
      std::fprintf(stderr, "error: %s\n", err.c_str());
      return 1;
    }
    FILE* f = std::fopen(argv[3], "wb");
    if (!f) { std::perror("fopen"); return 1; }
    std::fwrite(json.data(), 1, json.size(), f);
    std::fclose(f);
    std::printf("wrote %s (year=%d month=%d)\n", argv[3], p.year, p.month);
    return 0;
  }
  if (argc >= 2 && (std::strcmp(argv[1], "--help") == 0 ||
                    std::strcmp(argv[1], "-h") == 0)) {
    usage();
    return 0;
  }
  int port = 8080;
  if (argc >= 2) port = std::atoi(argv[1]);
  if (port <= 0 || port > 65535) { usage(); return 2; }
  return serve(port);
}
