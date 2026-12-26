// Native tests for the optional Adhan module.
// Build with ADHAN_CALENDAR enabled, e.g.:
//   g++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic
//     -DADHAN_CALENDAR=1 -I src src/IslamicTool.cpp
//     test/native/test_adhan.cpp -o adhan_test
//   ./adhan_test
//
// Expected clock times are the upstream C test vectors
// (prayer_times_test.cpp), expressed with the timezone offset that the
// upstream tests apply via the system timezone (EDT -240, EST -300,
// Oslo CET +60 for the January cases).

#define ADHAN_CALENDAR 1
#include "AdhanCalendar.h"

#include <cmath>
#include <cstdio>
#include <cstring>

using namespace islamictool;
using namespace islamictool::adhan;

namespace {

int failures = 0;
int checks = 0;

void check(bool condition, const char* label) {
  ++checks;
  if (!condition) {
    ++failures;
    std::printf("FAIL %s\n", label);
  }
}

void checkTime(const char* label, int32_t seconds, int hour, int minute) {
  ++checks;
  if (seconds != hour * 3600 + minute * 60) {
    ++failures;
    std::printf("FAIL %s: got %02d:%02d, expected %02d:%02d\n", label,
                seconds / 3600, (seconds % 3600) / 60, hour, minute);
  }
}

void checkCase(const char* label, const GregorianDate& date, float latitude,
               float longitude, const CalculationParameters& params,
               int32_t tzOffsetMinutes, int fajrH, int fajrM, int sunriseH,
               int sunriseM, int dhuhrH, int dhuhrM, int asrH, int asrM,
               int maghribH, int maghribM, int ishaH, int ishaM) {
  PrayerTimes times;
  const Status status = createPrayerTimes(
      date, Coordinates{latitude, longitude}, params, tzOffsetMinutes, times);
  ++checks;
  if (status != STATUS_OK) {
    ++failures;
    std::printf("FAIL %s: status=%d\n", label, (int)status);
    return;
  }
  checkTime("fajr", times.fajr, fajrH, fajrM);
  checkTime("sunrise", times.sunrise, sunriseH, sunriseM);
  checkTime("dhuhr", times.dhuhr, dhuhrH, dhuhrM);
  checkTime("asr", times.asr, asrH, asrM);
  checkTime("maghrib", times.maghrib, maghribH, maghribM);
  checkTime("isha", times.isha, ishaH, ishaM);
  (void)label;
}

void testUpstreamVectors() {
  // North America, Hanafi, Raleigh NC, 12 Jul 2015 (EDT).
  {
    CalculationParameters params = parametersForMethod(ADHAN_NORTH_AMERICA);
    params.madhab = ADHAN_HANAFI;
    checkCase("north america 2015-07-12", GregorianDate{2015, 7, 12},
              35.7750f, -78.6336f, params, -240, 4, 42, 6, 8, 13, 21, 18, 22,
              20, 32, 21, 57);
  }

  // Muslim World League, Raleigh NC, 1 Dec 2015 (EST), then +10 min each.
  {
    CalculationParameters params =
        parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
    checkCase("mwl 2015-12-01", GregorianDate{2015, 12, 1}, 35.7750f,
              -78.6336f, params, -300, 5, 35, 7, 6, 12, 5, 14, 42, 17, 1, 18,
              26);
    params.adjustments.fajr = 10;
    params.adjustments.sunrise = 10;
    params.adjustments.dhuhr = 10;
    params.adjustments.asr = 10;
    params.adjustments.maghrib = 10;
    params.adjustments.isha = 10;
    checkCase("mwl +10min adjustments", GregorianDate{2015, 12, 1}, 35.7750f,
              -78.6336f, params, -300, 5, 45, 7, 16, 12, 15, 14, 52, 17, 11,
              18, 36);
  }

  // Moonsighting Committee, Raleigh NC, 31 Jan 2016 (EST).
  {
    CalculationParameters params =
        parametersForMethod(ADHAN_MOON_SIGHTING_COMMITTEE);
    checkCase("moonsighting 2016-01-31", GregorianDate{2016, 1, 31},
              35.7750f, -78.6336f, params, -300, 5, 48, 7, 16, 12, 33, 15, 20,
              17, 43, 19, 5);
  }

  // Moonsighting Committee, Hanafi, Oslo, 1 Jan 2016 (CET).
  {
    CalculationParameters params =
        parametersForMethod(ADHAN_MOON_SIGHTING_COMMITTEE);
    params.madhab = ADHAN_HANAFI;
    checkCase("moonsighting high-lat 2016-01-01", GregorianDate{2016, 1, 1},
              59.9094f, 10.7349f, params, 60, 7, 34, 9, 19, 12, 25, 13, 36,
              15, 25, 17, 2);
  }
}

void testMethodTable() {
  struct Expected {
    CalculationMethod method;
    float fajr;
    float isha;
    int16_t interval;
  };
  const Expected expected[] = {
      {ADHAN_MUSLIM_WORLD_LEAGUE, 18, 17, 0},   {ADHAN_EGYPTIAN, 20, 18, 0},
      {ADHAN_KARACHI, 18, 18, 0},               {ADHAN_UMM_AL_QURA, 18.5f, 0, 90},
      {ADHAN_GULF, 19.5f, 0, 90},               {ADHAN_MOON_SIGHTING_COMMITTEE, 18, 18, 0},
      {ADHAN_NORTH_AMERICA, 15, 15, 0},         {ADHAN_KUWAIT, 18, 17.5f, 0},
      {ADHAN_QATAR, 18, 0, 90},                 {ADHAN_OTHER, 0, 0, 0},
  };
  for (const Expected& e : expected) {
    const CalculationParameters p = parametersForMethod(e.method);
    check(std::fabs(p.fajrAngle - e.fajr) < 0.000001 &&
              std::fabs(p.ishaAngle - e.isha) < 0.000001 &&
              p.ishaIntervalMinutes == e.interval && p.method == e.method,
          "method table");
    check(p.madhab == ADHAN_SHAFI &&
              p.highLatitudeRule == ADHAN_TWILIGHT_ANGLE &&
              p.adjustments.fajr == 0 && p.adjustments.isha == 0,
          "method defaults");
  }

  const CalculationParameters custom = customParameters(15, 13);
  check(custom.method == ADHAN_OTHER && custom.fajrAngle == 15 &&
            custom.ishaAngle == 13 && custom.ishaIntervalMinutes == 0,
        "custom angles");
  const CalculationParameters interval = customParametersWithInterval(18.5f, 90);
  check(interval.method == ADHAN_OTHER && interval.fajrAngle == 18.5f &&
            interval.ishaIntervalMinutes == 90,
        "custom interval");
}

int daysSinceSolsticeFor(int32_t year, uint8_t month, uint8_t day,
                         float latitude) {
  return daysSinceSolstice(detail::dayOfYear(year, month, day), year,
                           latitude);
}

void testDaysSinceSolstice() {
  check(daysSinceSolsticeFor(2016, 1, 1, 1) == 11, "dss 2016-01-01 N");
  check(daysSinceSolsticeFor(2015, 12, 31, 1) == 10, "dss 2015-12-31 N");
  check(daysSinceSolsticeFor(2016, 12, 31, 1) == 10, "dss 2016-12-31 N");
  check(daysSinceSolsticeFor(2016, 12, 21, 1) == 0, "dss 2016-12-21 N");
  check(daysSinceSolsticeFor(2016, 12, 22, 1) == 1, "dss 2016-12-22 N");
  check(daysSinceSolsticeFor(2016, 3, 1, 1) == 71, "dss 2016-03-01 N");
  check(daysSinceSolsticeFor(2015, 3, 1, 1) == 70, "dss 2015-03-01 N");
  check(daysSinceSolsticeFor(2016, 12, 20, 1) == 365, "dss 2016-12-20 N");
  check(daysSinceSolsticeFor(2015, 12, 20, 1) == 364, "dss 2015-12-20 N");
  check(daysSinceSolsticeFor(2015, 6, 21, -1) == 0, "dss 2015-06-21 S");
  check(daysSinceSolsticeFor(2016, 6, 21, -1) == 0, "dss 2016-06-21 S");
  check(daysSinceSolsticeFor(2015, 6, 20, -1) == 364, "dss 2015-06-20 S");
  check(daysSinceSolsticeFor(2016, 6, 20, -1) == 365, "dss 2016-06-20 S");
}

void testCurrentAndNextPrayer() {
  CalculationParameters params = parametersForMethod(ADHAN_KARACHI);
  params.madhab = ADHAN_HANAFI;
  params.highLatitudeRule = ADHAN_TWILIGHT_ANGLE;
  PrayerTimes times;
  // PKT offset +300 keeps all times inside the local day, mirroring the
  // upstream relational test (which uses absolute time_t values).
  check(createPrayerTimes(GregorianDate{2015, 9, 1},
                          Coordinates{33.720817f, 73.090032f}, params, 300,
                          times) == STATUS_OK,
        "karachi islamabad status");
  check(times.fajr < times.sunrise && times.sunrise < times.dhuhr &&
            times.dhuhr < times.asr && times.asr < times.maghrib &&
            times.maghrib < times.isha,
        "prayer order within day");

  check(currentPrayer(times, times.fajr - 1) == PRAYER_NONE, "current before fajr");
  check(currentPrayer(times, times.fajr) == PRAYER_FAJR, "current at fajr");
  check(currentPrayer(times, times.fajr + 1) == PRAYER_FAJR, "current after fajr");
  check(currentPrayer(times, times.sunrise + 1) == PRAYER_SUNRISE, "current sunrise");
  check(currentPrayer(times, times.dhuhr + 1) == PRAYER_DHUHR, "current dhuhr");
  check(currentPrayer(times, times.asr + 1) == PRAYER_ASR, "current asr");
  check(currentPrayer(times, times.maghrib + 1) == PRAYER_MAGHRIB, "current maghrib");
  check(currentPrayer(times, times.isha + 1) == PRAYER_ISHA, "current isha");

  check(nextPrayer(times, times.fajr - 1) == PRAYER_FAJR, "next before fajr");
  check(nextPrayer(times, times.fajr) == PRAYER_SUNRISE, "next at fajr");
  check(nextPrayer(times, times.sunrise + 1) == PRAYER_DHUHR, "next sunrise");
  check(nextPrayer(times, times.dhuhr + 1) == PRAYER_ASR, "next dhuhr");
  check(nextPrayer(times, times.asr + 1) == PRAYER_MAGHRIB, "next asr");
  check(nextPrayer(times, times.maghrib + 1) == PRAYER_ISHA, "next maghrib");
  check(nextPrayer(times, times.isha + 1) == PRAYER_NONE, "next after isha");

  check(timeForPrayer(times, PRAYER_FAJR) == times.fajr, "timeForPrayer fajr");
  check(timeForPrayer(times, PRAYER_SUNRISE) == times.sunrise, "timeForPrayer sunrise");
  check(timeForPrayer(times, PRAYER_DHUHR) == times.dhuhr, "timeForPrayer dhuhr");
  check(timeForPrayer(times, PRAYER_ASR) == times.asr, "timeForPrayer asr");
  check(timeForPrayer(times, PRAYER_MAGHRIB) == times.maghrib, "timeForPrayer maghrib");
  check(timeForPrayer(times, PRAYER_ISHA) == times.isha, "timeForPrayer isha");
  check(timeForPrayer(times, PRAYER_NONE) == -1, "timeForPrayer none");
}

void testPresetsAndExtras() {
  // New PrayTimes-style presets and aliases.
  const CalculationParameters tehran = parametersForMethod(ADHAN_TEHRAN);
  check(std::fabs(tehran.fajrAngle - 17.7f) < 0.000001 &&
            std::fabs(tehran.ishaAngle - 14) < 0.000001 &&
            std::fabs(tehran.maghribAngle - 4.5f) < 0.000001 &&
            tehran.method == ADHAN_TEHRAN,
        "tehran preset");
  const CalculationParameters jafari = parametersForMethod(ADHAN_JAFARI);
  check(jafari.fajrAngle == 16 && jafari.ishaAngle == 14 &&
            jafari.maghribAngle == 4,
        "jafari preset");
  check(parametersForMethod(ADHAN_FRANCE).fajrAngle == 12 &&
            parametersForMethod(ADHAN_FRANCE).ishaAngle == 12 &&
            parametersForMethod(ADHAN_JAKIM).fajrAngle == 20 &&
            parametersForMethod(ADHAN_JAKIM).ishaAngle == 18 &&
            parametersForMethod(ADHAN_INDONESIA).fajrAngle == 20 &&
            parametersForMethod(ADHAN_DUBAI).fajrAngle == 18.2f &&
            parametersForMethod(ADHAN_PORTUGAL).ishaIntervalMinutes == 77 &&
            parametersForMethod(ADHAN_MOROCCO).fajrAngle == 19,
        "more presets");
  check(ADHAN_ISNA == ADHAN_NORTH_AMERICA &&
            ADHAN_MAKKAH == ADHAN_UMM_AL_QURA &&
            parametersForMethod(ADHAN_ISNA).fajrAngle == 15,
        "method aliases");
  const CalculationParameters custom = customParameters(18, 17);
  check(custom.imsakOffsetMinutes == 10 && custom.duhaAngle == 4.5f &&
            custom.maghribAngle == 0,
        "extra defaults");

  // Tehran: Maghrib is after sunset by the 4.5-degree maghrib angle.
  const GregorianDate date{2015, 12, 1};
  const Coordinates coord{35.6892f, 51.3890f};
  PrayerTimes tehranTimes;
  PrayerTimes mwlTimes;
  check(createPrayerTimes(date, coord, parametersForMethod(ADHAN_TEHRAN),
                          210, tehranTimes) == STATUS_OK,
        "tehran computes");
  check(createPrayerTimes(date, coord,
                          parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE),
                          210, mwlTimes) == STATUS_OK,
        "mwl computes");
  check(tehranTimes.maghrib > mwlTimes.maghrib &&
            tehranTimes.maghrib < mwlTimes.maghrib + 60 * 60,
        "tehran maghrib after sunset");
  check(tehranTimes.fajr < tehranTimes.sunrise &&
            tehranTimes.sunrise < tehranTimes.dhuhr &&
            tehranTimes.dhuhr < tehranTimes.asr &&
            tehranTimes.asr < tehranTimes.maghrib &&
            tehranTimes.maghrib < tehranTimes.isha,
        "tehran order");

  // Imsak is Fajr minus the offset; Duha sits after sunrise, before Dhuhr.
  check(tehranTimes.imsak == tehranTimes.fajr - 600, "imsak default 10min");
  check(tehranTimes.duha > tehranTimes.sunrise &&
            tehranTimes.duha < tehranTimes.dhuhr,
        "duha window");
  check(timeForPrayer(tehranTimes, PRAYER_IMSAK) == tehranTimes.imsak &&
            timeForPrayer(tehranTimes, PRAYER_DUHA) == tehranTimes.duha,
        "timeForPrayer extras");
  CalculationParameters noDuha = parametersForMethod(ADHAN_TEHRAN);
  noDuha.duhaAngle = 0;
  PrayerTimes noDuhaTimes;
  check(createPrayerTimes(date, coord, noDuha, 210, noDuhaTimes) ==
            STATUS_OK &&
            noDuhaTimes.duha == noDuhaTimes.sunrise,
        "duha disabled falls back to sunrise");
  CalculationParameters imsak18 = parametersForMethod(ADHAN_TEHRAN);
  imsak18.imsakOffsetMinutes = 18;
  PrayerTimes imsak18Times;
  check(createPrayerTimes(date, coord, imsak18, 210, imsak18Times) ==
            STATUS_OK &&
            imsak18Times.imsak == imsak18Times.fajr - 1080,
        "imsak offset 18");

  // DST wrapper equals the summed explicit offset.
  PrayerTimes dstTimes;
  PrayerTimes summedTimes;
  const CalculationParameters mwl = parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  check(createPrayerTimesWithDstOffset(date, coord, mwl, -300, 60, dstTimes) ==
            STATUS_OK &&
            createPrayerTimes(date, coord, mwl, -240, summedTimes) ==
                STATUS_OK &&
            dstTimes.fajr == summedTimes.fajr &&
            dstTimes.isha == summedTimes.isha &&
            dstTimes.imsak == summedTimes.imsak &&
            dstTimes.duha == summedTimes.duha,
        "dst wrapper");
  PrayerTimes overflowTimes;
  check(createPrayerTimesWithDstOffset(date, coord, mwl, 2147483647, 60,
                                       overflowTimes) ==
            STATUS_INVALID_DATE &&
            createPrayerTimesWithDstOffset(date, coord, mwl, -2147483647,
                                           -60, overflowTimes) ==
                STATUS_INVALID_DATE,
        "dst wrapper overflow guard");

  // ADHAN_NONE: no safe fallback where twilight does not occur.
  CalculationParameters noneParams =
      parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  noneParams.highLatitudeRule = ADHAN_NONE;
  PrayerTimes noneTimes;
  check(createPrayerTimes(GregorianDate{2016, 6, 21},
                          Coordinates{59.9094f, 10.7349f}, noneParams, 60,
                          noneTimes) == STATUS_OUT_OF_RANGE,
        "none rule no twilight");
  CalculationParameters twilightParams =
      parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  check(createPrayerTimes(GregorianDate{2016, 6, 21},
                          Coordinates{59.9094f, 10.7349f}, twilightParams,
                          60, noneTimes) == STATUS_OK,
        "twilight rule no-twilight fallback");

  // High-latitude helpers.
  check(isHighLatitude(67) && !isHighLatitude(66.5f) &&
            isHighLatitude(-67) && !isHighLatitude(0),
        "isHighLatitude");
  check(recommendedHighLatitudeRule(70) == ADHAN_MIDDLE_OF_THE_NIGHT &&
            recommendedHighLatitudeRule(0) == ADHAN_TWILIGHT_ANGLE,
        "recommended rule");

  // Formatting without String/snprintf.
  char buf[16];
  formatTimeOfDay(0, false, buf, sizeof(buf));
  check(std::strcmp(buf, "00:00") == 0, "format 24h midnight");
  formatTimeOfDay(0, true, buf, sizeof(buf));
  check(std::strcmp(buf, "12:00 AM") == 0, "format 12h midnight");
  formatTimeOfDay(13 * 3600 + 5 * 60, true, buf, sizeof(buf));
  check(std::strcmp(buf, "1:05 PM") == 0, "format 12h pm");
  formatTimeOfDay(13 * 3600 + 5 * 60, false, buf, sizeof(buf));
  check(std::strcmp(buf, "13:05") == 0, "format 24h");
  formatTimeOfDay(-60, false, buf, sizeof(buf));
  check(std::strcmp(buf, "23:59") == 0, "format wraps negative");
  char small[4];
  formatTimeOfDay(3600, false, small, sizeof(small));
  check(small[0] == '\0', "format small buffer empty");

  // New invalid parameters are rejected.
  CalculationParameters bad = parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  bad.maghribAngle = -1;
  PrayerTimes badTimes;
  check(createPrayerTimes(date, coord, bad, 0, badTimes) ==
            STATUS_INVALID_DATE,
        "maghrib angle invalid");
  bad = parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  bad.imsakOffsetMinutes = -1;
  check(createPrayerTimes(date, coord, bad, 0, badTimes) ==
            STATUS_INVALID_DATE,
        "imsak offset invalid");
}

void testInvalidInputs() {
  const CalculationParameters params =
      parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
  PrayerTimes times;
  const GregorianDate date{2015, 12, 1};
  check(createPrayerTimes(date, Coordinates{91, 0}, params, 0, times) ==
            STATUS_INVALID_DATE,
        "latitude 91 invalid");
  check(createPrayerTimes(date, Coordinates{0, 181}, params, 0, times) ==
            STATUS_INVALID_DATE,
        "longitude 181 invalid");
  check(createPrayerTimes(date, Coordinates{0, 0}, params, 1000, times) ==
            STATUS_INVALID_DATE,
        "timezone 1000 invalid");
  check(createPrayerTimes(GregorianDate{2026, 2, 29}, Coordinates{0, 0},
                          params, 0, times) == STATUS_INVALID_DATE,
        "invalid Gregorian date");
  check(createPrayerTimes(GregorianDate{1500, 1, 1}, Coordinates{0, 0},
                          params, 0, times) == STATUS_INVALID_DATE,
        "year before supported range");

  // Polar day: the sun never rises, so upstream returns no times.
  check(createPrayerTimes(GregorianDate{2016, 6, 21}, Coordinates{89, 0},
                          params, 0, times) == STATUS_OUT_OF_RANGE,
        "polar day out of range");
  check(times.fajr == 0 && times.isha == 0, "result zeroed on failure");
}

}  // namespace

int main() {
  check(ISLAMICTOOL_HAS_ADHAN == 1, "module enabled");
  testUpstreamVectors();
  testMethodTable();
  testDaysSinceSolstice();
  testCurrentAndNextPrayer();
  testPresetsAndExtras();
  testInvalidInputs();
  std::printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
