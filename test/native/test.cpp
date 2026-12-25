#include "IslamicTool.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

using namespace islamictool;

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const char* label, int line = 0) {
  ++checks;
  if (!condition) {
    ++failures;
    std::printf("FAIL %s", label);
    if (line > 0) {
      std::printf(" (line %d)", line);
    }
    std::printf("\n");
  }
}

void checkStatus(Status status, const char* label, int line = 0) {
  check(status == STATUS_OK, label, line);
}

bool sameGregorian(const GregorianDate& a, int y, int m, int d) {
  return a.year == y && a.month == m && a.day == d;
}

bool sameHijri(const HijriDate& a, int y, int m, int d) {
  return a.year == y && a.month == m && a.day == d;
}

bool sameUmmAlQura(const UmmAlQuraDate& a, int y, int m, int d) {
  return a.year == y && a.month == m && a.day == d;
}

void testHijriCsv(const char* path) {
  std::ifstream file(path);
  if (!file) {
    std::printf("FAIL cannot open %s\n", path);
    ++failures;
    return;
  }

  std::string line;
  int lineNo = 0;
  int rows = 0;
  while (std::getline(file, line)) {
    ++lineNo;
    if (line.empty()) {
      continue;
    }

    int gy = 0, gm = 0, gd = 0;
    int hy = 0, hm = 0, hd = 0;
    if (std::sscanf(line.c_str(), "%d-%d-%d,%d-%d-%d", &gy, &gm, &gd, &hy,
                    &hm, &hd) != 6) {
      std::printf("FAIL bad CSV row at %s:%d: %s\n", path, lineNo,
                  line.c_str());
      ++failures;
      continue;
    }

    GregorianDate g = {gy, (uint8_t)gm, (uint8_t)gd};
    HijriDate h;
    const Status status = createHijriDate(g, h);
    checkStatus(status, "createHijriDate", lineNo);
    if (status == STATUS_OK) {
      check(sameHijri(h, hy, hm, hd), "Hijri date", lineNo);
      GregorianDate back;
      checkStatus(hijriToGregorian(h, back), "hijriToGregorian", lineNo);
      check(sameGregorian(back, gy, gm, gd), "Hijri roundtrip", lineNo);
    }

    ++rows;
  }

  std::printf("Hijri CSV: %d rows\n", rows);
}

void testUmmAlQuraCsv(const char* path) {
  std::ifstream file(path);
  if (!file) {
    std::printf("FAIL cannot open %s\n", path);
    ++failures;
    return;
  }

  std::string line;
  int lineNo = 0;
  int rows = 0;
  while (std::getline(file, line)) {
    ++lineNo;
    if (line.empty()) {
      continue;
    }

    int gy = 0, gm = 0, gd = 0;
    int uy = 0, um = 0, ud = 0;
    if (std::sscanf(line.c_str(), "%d-%d-%d,%d-%d-%d", &gy, &gm, &gd, &uy,
                    &um, &ud) != 6) {
      std::printf("FAIL bad CSV row at %s:%d: %s\n", path, lineNo,
                  line.c_str());
      ++failures;
      continue;
    }

    GregorianDate g = {gy, (uint8_t)gm, (uint8_t)gd};
    UmmAlQuraDate u;
    const Status status = createUmmAlQuraDate(g, u);
    checkStatus(status, "createUmmAlQuraDate", lineNo);
    if (status == STATUS_OK) {
      check(sameUmmAlQura(u, uy, um, ud), "Umm al-Qura date", lineNo);
      GregorianDate back;
      checkStatus(ummAlQuraToGregorian(u, back), "ummAlQuraToGregorian",
                  lineNo);
      check(sameGregorian(back, gy, gm, gd), "Umm al-Qura roundtrip",
            lineNo);
    }

    ++rows;
  }

  std::printf("Umm al-Qura CSV: %d rows\n", rows);
}

void testKnownDates() {
  struct Known {
    GregorianDate gregorian;
    int hijriYear;
    int hijriMonth;
    int hijriDay;
    int ummYear;
    int ummMonth;
    int ummDay;
    int weekday;  // 0 = Sunday
  };

  const Known cases[] = {
      // From the Go README.
      {{2020, 1, 1}, 1441, 5, 5, 1441, 5, 6, 3},
      // From the calendar in the screenshot.
      {{2026, 12, 7}, 1448, 6, 26, 1448, 6, 27, 1},
      // Umm al-Qura start and end.
      {{1937, 3, 14}, 1356, 1, 1, 1356, 1, 1, 0},
      {{2077, 11, 16}, 1500, 12, 29, 1500, 12, 30, 2},
      // Leap-day and weekday checks.
      {{2000, 1, 1}, 1420, 9, 24, 1420, 9, 24, 6},
      {{2024, 2, 29}, 1445, 8, 19, 1445, 8, 19, 4},
  };

  for (const Known& k : cases) {
    HijriDate h;
    checkStatus(createHijriDate(k.gregorian, h), "known Hijri");
    check(sameHijri(h, k.hijriYear, k.hijriMonth, k.hijriDay),
          "known Hijri value");

    UmmAlQuraDate u;
    checkStatus(createUmmAlQuraDate(k.gregorian, u), "known Umm al-Qura");
    check(sameUmmAlQura(u, k.ummYear, k.ummMonth, k.ummDay),
          "known Umm al-Qura value");
    check(u.weekday == k.weekday, "known Umm al-Qura weekday");
  }
}

void testArithmeticRoundtrips() {
  for (uint8_t pattern = LEAP_YEARS_DEFAULT;
       pattern <= LEAP_YEARS_HABASH_AL_HASIB; ++pattern) {
    for (int year = 1; year <= 1600; ++year) {
      for (int month = 1; month <= 12; ++month) {
        for (int day = 1; day <= 30; ++day) {
          HijriDate h = {year, (uint8_t)month, (uint8_t)day,
                         (LeapYearsPattern)pattern};
          if (!isHijriDateValid(h)) {
            continue;
          }

          GregorianDate g;
          checkStatus(hijriToGregorian(h, g), "Hijri roundtrip -> Gregorian");
          HijriDate back;
          checkStatus(createHijriDate(g, back, (LeapYearsPattern)pattern),
                      "Hijri roundtrip -> Hijri");
          check(sameHijri(back, year, month, day), "Hijri roundtrip value");
        }
      }
    }
  }
}

void testUmmAlQuraRoundtrips() {
  for (int year = 1356; year <= 1500; ++year) {
    for (int month = 1; month <= 12; ++month) {
      for (int day = 1; day <= 30; ++day) {
        UmmAlQuraDate u = {year, (uint8_t)month, (uint8_t)day, 0};
        if (!isUmmAlQuraDateValid(u)) {
          continue;
        }

        GregorianDate g;
        checkStatus(ummAlQuraToGregorian(u, g),
                    "Umm al-Qura roundtrip -> Gregorian");
        UmmAlQuraDate back;
        checkStatus(createUmmAlQuraDate(g, back),
                    "Umm al-Qura roundtrip -> Umm al-Qura");
        check(sameUmmAlQura(back, year, month, day),
              "Umm al-Qura roundtrip value");
      }
    }
  }
}

void testEdgeCases() {
  GregorianDate blank = {1582, 10, 10};
  check(!isGregorianDateValid(blank), "blank Gregorian day rejected");
  HijriDate blankHijri;
  check(createHijriDate(blank, blankHijri) == STATUS_INVALID_DATE,
        "blank date status");

  GregorianDate invalid = {2026, 2, 29};
  check(!isGregorianDateValid(invalid), "non-leap February rejected");

  GregorianDate beforeHijri = {622, 7, 15};
  HijriDate h;
  check(createHijriDate(beforeHijri, h) == STATUS_BEFORE_HIJRI,
        "date before Hijri rejected");

  GregorianDate outside = {2077, 11, 17};
  UmmAlQuraDate u;
  check(createUmmAlQuraDate(outside, u) == STATUS_OUTSIDE_UMM_AL_QURA,
        "date outside Umm al-Qura scope");

  GregorianDate g = {2026, 12, 7};
  HijriDate invalidHijri = {1448, 6, 30, LEAP_YEARS_DEFAULT};
  check(!isHijriDateValid(invalidHijri), "invalid Hijri day rejected");

  GregorianDate roundtrip;
  check(hijriToGregorian(invalidHijri, roundtrip) == STATUS_INVALID_DATE,
        "invalid Hijri status");

  // The 1-based weekday in the original Go code is corrected to 0 = Sunday.
  UmmAlQuraDate uq;
  checkStatus(createUmmAlQuraDate(g, uq), "weekday sample");
  check(uq.weekday == WEEKDAY_MONDAY, "Monday is 1");
  check(std::strcmp(weekdayName(uq.weekday), "Monday") == 0,
        "weekday name");

  check(std::strcmp(hijriMonthName(6), "Jumadil Akhir") == 0,
        "Hijri month name");
  check(std::strcmp(hijriMonthName(13), "") == 0,
        "invalid Hijri month name");
}

}  // namespace

int main() {
  testKnownDates();
  testArithmeticRoundtrips();
  testUmmAlQuraRoundtrips();
  testEdgeCases();
  testHijriCsv("test/hijri.csv");
  testUmmAlQuraCsv("test/ummalqura.csv");

  std::printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
