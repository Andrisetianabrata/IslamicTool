// Native tests for the optional Javanese module.
// Build with JAVANESE_CALENDAR enabled, e.g.:
//   g++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic
//     -DJAVANESE_CALENDAR=1 -I src src/IslamicTool.cpp
//     test/native/test_javanese.cpp -o javanese_test
//   ./javanese_test
//
// Expected month-start dinten/pasaran values are the upstream test vectors
// from pustaka-javanese-calendar (src/__tests__/_data.js and _index.test.js).

#define JAVANESE_CALENDAR 1
#include "JavaneseCalendar.h"

#include <cstdio>
#include <cstring>

using namespace islamictool;
using namespace islamictool::javanese;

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

void checkFirstDay(int32_t year, uint8_t month, Dinten dinten,
                   Pasaran pasaran) {
  JavaneseDayInfo info;
  const Status status = firstDayInfo(year, month, info);
  ++checks;
  if (status != STATUS_OK || info.dinten != dinten ||
      info.pasaran != pasaran) {
    ++failures;
    std::printf("FAIL firstDay %ld-%u: status=%d dinten=%d pasaran=%d\n",
                (long)year, month, (int)status, (int)info.dinten,
                (int)info.pasaran);
  }
}

void checkConversion(int32_t jy, uint8_t jm, uint8_t jd, int32_t gy,
                     uint8_t gm, uint8_t gd) {
  JavaneseDate j = {(int32_t)jy, jm, jd};
  GregorianDate g;
  ++checks;
  if (javaneseToGregorian(j, g) != STATUS_OK || g.year != gy ||
      g.month != gm || g.day != gd) {
    ++failures;
    std::printf("FAIL %ld-%u-%u -> %ld-%u-%u (expected %ld-%u-%u)\n",
                (long)jy, jm, jd, (long)g.year, g.month, g.day, (long)gy, gm,
                gd);
  }
  ++checks;
  if (createJavaneseDate(g, j) != STATUS_OK || j.year != jy ||
      j.month != jm || j.day != jd) {
    ++failures;
    std::printf("FAIL roundtrip %ld-%u-%u\n", (long)gy, gm, gd);
  }
}

void testUpstreamVectors() {
  // Year 1952 (Be, Asapon): every month start from _data.js.
  checkFirstDay(1952, 1, JAVANESE_REBO, JAVANESE_KLIWON);
  checkFirstDay(1952, 2, JAVANESE_JEMAH, JAVANESE_KLIWON);
  checkFirstDay(1952, 3, JAVANESE_SEBTU, JAVANESE_WAGE);
  checkFirstDay(1952, 4, JAVANESE_SENEN, JAVANESE_WAGE);
  checkFirstDay(1952, 5, JAVANESE_SELASA, JAVANESE_PON);
  checkFirstDay(1952, 6, JAVANESE_KEMIS, JAVANESE_PON);
  checkFirstDay(1952, 7, JAVANESE_JEMAH, JAVANESE_PAHING);
  checkFirstDay(1952, 8, JAVANESE_AKAD, JAVANESE_PAHING);
  checkFirstDay(1952, 9, JAVANESE_SENEN, JAVANESE_LEGI);
  checkFirstDay(1952, 10, JAVANESE_REBO, JAVANESE_LEGI);
  checkFirstDay(1952, 11, JAVANESE_KEMIS, JAVANESE_KLIWON);
  checkFirstDay(1952, 12, JAVANESE_SEBTU, JAVANESE_KLIWON);

  // 1881 (Wawu, Asapon), 2000 (Be, Anenhing), 2077 (Jimawal, Anenhing).
  checkFirstDay(1881, 11, JAVANESE_SENEN, JAVANESE_WAGE);
  checkFirstDay(1881, 12, JAVANESE_REBO, JAVANESE_WAGE);
  checkFirstDay(2000, 1, JAVANESE_SELASA, JAVANESE_WAGE);
  checkFirstDay(2077, 1, JAVANESE_REBO, JAVANESE_LEGI);

  // Mukarom over one windu, 1907..1914 (Asapon).
  const Dinten dintens[] = {JAVANESE_SELASA, JAVANESE_SEBTU, JAVANESE_KEMIS,
                            JAVANESE_SENEN,   JAVANESE_JEMAH, JAVANESE_REBO,
                            JAVANESE_AKAD,    JAVANESE_KEMIS};
  const Pasaran pasarans[] = {JAVANESE_PON,   JAVANESE_PAHING, JAVANESE_PAHING,
                              JAVANESE_LEGI,  JAVANESE_KLIWON, JAVANESE_KLIWON,
                              JAVANESE_WAGE,  JAVANESE_PON};
  for (int i = 0; i < 8; ++i) {
    checkFirstDay(1907 + i, 1, dintens[i], pasarans[i]);
  }

  // neptu/bobot of a known day: 1 Mukarom 1952 is Rebo Kliwon.
  JavaneseDayInfo info;
  check(firstDayInfo(1952, 1, info) == STATUS_OK, "firstDay 1952 status");
  check(info.pasaranNeptu == 8, "Kliwon neptu 8");
  check(info.dintenBobot == 7, "Rebo bobot 7");
  check(info.weekday == WEEKDAY_WEDNESDAY, "Rebo is Wednesday");

  // Dulkijah length follows the windu year length (354 -> 29, 355 -> 30).
  check(daysInJavaneseMonth(1952, 12) == 29, "Dulkijah 1952 (Be) 29 days");
  check(daysInJavaneseMonth(1911, 12) == 30, "Dulkijah 1911 (Dal) 30 days");
  check(isJavaneseDateValid(JavaneseDate{1911, 12, 30}), "1911-12-30 valid");
  check(!isJavaneseDateValid(JavaneseDate{1952, 12, 30}),
        "1952-12-30 invalid");
}

void testYearInfo() {
  const uint8_t neptu[] = {1, 5, 3, 7, 4, 2, 6, 3};
  const uint16_t days[] = {354, 355, 354, 354, 355, 354, 354, 355};
  for (int32_t year = 1867; year <= 2106; ++year) {
    JavaneseYearInfo info;
    const uint8_t windu = (uint8_t)((year - 1867) % 8);
    ++checks;
    if (javaneseYearInfo(year, info) != STATUS_OK ||
        info.year != (JavaneseYear)(windu + 1) || info.neptu != neptu[windu] ||
        info.days != days[windu] ||
        info.kurup != (year < 1987 ? KURUP_ASAPON : KURUP_ANENHING)) {
      ++failures;
      std::printf("FAIL yearInfo %ld\n", (long)year);
    }
  }

  JavaneseYearInfo info;
  check(javaneseYearInfo(1959, info) == STATUS_OK &&
            info.year == JAVANESE_YEAR_DAL && info.neptu == 4 &&
            info.days == 355,
        "1959 is Dal, neptu 4, 355 days");
  check(javaneseYearInfo(1866, info) == STATUS_OUT_OF_RANGE,
        "1866 out of range");
  check(javaneseYearInfo(2107, info) == STATUS_OUT_OF_RANGE,
        "2107 out of range");
}

void testConversions() {
  // Epochs and kurup correction.
  checkConversion(1867, 1, 1, 1936, 3, 24);
  checkConversion(1986, 12, 29, 2052, 8, 25);
  checkConversion(1987, 1, 1, 2052, 8, 26);
  checkConversion(2106, 12, 30, 2169, 1, 29);
  // Interior anchors (also checked against upstream dinten/pasaran).
  checkConversion(1952, 1, 1, 2018, 9, 12);
  checkConversion(1959, 1, 1, 2025, 6, 27);
  checkConversion(2000, 1, 1, 2065, 4, 7);

  JavaneseDate j;
  check(createJavaneseDate(GregorianDate{1936, 3, 23}, j) ==
            STATUS_OUT_OF_RANGE,
        "day before epoch out of range");
  check(createJavaneseDate(GregorianDate{2169, 1, 30}, j) ==
            STATUS_OUT_OF_RANGE,
        "day after last supported out of range");
  check(createJavaneseDate(GregorianDate{2026, 2, 29}, j) ==
            STATUS_INVALID_DATE,
        "invalid Gregorian date rejected");
}

void testExhaustive() {
  uint32_t days = 0;
  for (int32_t year = 1867; year <= 2106; ++year) {
    for (uint8_t month = 1; month <= 12; ++month) {
      const uint8_t monthDays = daysInJavaneseMonth(year, month);
      check(monthDays == 29 || monthDays == 30, "month length 29/30");

      // Cross-check the rumus-table month start against the weekday and
      // pasaran implied by the absolute day count (Gregorian conversion).
      JavaneseDayInfo first;
      check(firstDayInfo(year, month, first) == STATUS_OK, "firstDay ok");
      GregorianDate g;
      check(javaneseToGregorian(JavaneseDate{year, month, 1}, g) ==
                STATUS_OK,
            "month start to Gregorian");
      const int32_t jdn = detail::gregorianToJdn(g);
      const bool anenhing = year >= 1987;
      const int32_t epoch = anenhing ? detail::kAnenhingEpochJdn
                                     : detail::kAsaponEpochJdn;
      const int32_t offset = jdn - epoch;
      const uint8_t anchorDinten = anenhing ? JAVANESE_SENEN : JAVANESE_SELASA;
      const uint8_t anchorPasaran =
          anenhing ? JAVANESE_PAHING : JAVANESE_PON;
      const uint8_t expectDinten =
          (uint8_t)(((anchorDinten - 1 + offset) % 7) + 1);
      const uint8_t expectPasaran =
          (uint8_t)(((anchorPasaran - 1 + offset) % 5) + 1);
      check(first.dinten == (Dinten)expectDinten &&
                first.pasaran == (Pasaran)expectPasaran,
            "month start matches day count");

      for (uint8_t day = 1; day <= monthDays; ++day) {
        const JavaneseDate j = {year, month, day};
        GregorianDate back_g;
        JavaneseDate back_j;
        ++checks;
        if (year == 1986 && month == 12 && day == 30) {
          // Dropped at the kurup change (see JavaneseCalendar.h).
          if (javaneseToGregorian(j, back_g) != STATUS_INVALID_DATE) {
            ++failures;
            std::printf("FAIL skipped kurup day not rejected\n");
          }
          continue;
        }
        if (javaneseToGregorian(j, back_g) != STATUS_OK ||
            createJavaneseDate(back_g, back_j) != STATUS_OK ||
            back_j.year != j.year || back_j.month != j.month ||
            back_j.day != j.day) {
          ++failures;
          std::printf("FAIL roundtrip %ld-%u-%u\n", (long)year, month, day);
        } else {
          ++days;
        }
      }
    }
  }
  std::printf("Exhaustive roundtrip: %u days\n", days);
  check(days == 85049,
        "85049 convertible days in 1867..2106 (one kurup day skipped)");
}

void testNames() {
  check(ISLAMICTOOL_HAS_JAVANESE == 1, "module enabled");
  check(std::strcmp(javaneseMonthName(1), "mukarom") == 0, "month 1 name");
  check(std::strcmp(javaneseMonthName(5), "jumadilawal") == 0,
        "month 5 name");
  check(std::strcmp(javaneseMonthName(9), "romadon") == 0, "month 9 name");
  check(std::strcmp(javaneseMonthName(12), "dulkijah") == 0, "month 12 name");
  check(std::strcmp(javaneseMonthName(13), "") == 0, "month 13 empty");
  check(std::strcmp(javaneseYearName(5), "dal") == 0, "year Dal name");
  check(std::strcmp(dintenName(7), "akad") == 0, "Akad name");
  check(std::strcmp(pasaranName(5), "kliwon") == 0, "Kliwon name");
  check(std::strcmp(pasaranName(0), "") == 0, "pasaran 0 empty");
}

}  // namespace

int main() {
  testUpstreamVectors();
  testYearInfo();
  testConversions();
  testExhaustive();
  testNames();
  std::printf("%d checks, %d failures\n", checks, failures);
  return failures == 0 ? 0 : 1;
}
