// IslamicTool: Javanese (Jawa) calendar, optional module.
//
// Author: Andri Setianabrata (https://github.com/Andrisetianabrata).
// This C++ rewrite is written by Andri Setianabrata, based on the
// original owner KalenderJawa.Dev (kalenderjawa/pustaka, MIT, including
// the @kalenderjawa/saptawara and @kalenderjawa/pancawara data), via
// the Andrisetianabrata/pustaka-javanese-calendar fork. See LICENSE.
//
// It is a rewrite of the "kalender jawa abadi" calculations in
// https://github.com/Andrisetianabrata/pustaka-javanese-calendar (a fork of
// kalenderjawa/pustaka, MIT), optimized for AVR-class parts: no heap, no
// string-keyed maps, no floating point, and the 12x8 month-start formula
// table packed into 96 bytes of PROGMEM (see JavaneseData.h).
//
// This module is OPT-IN and header-only. It is compiled into your sketch
// only when JAVANESE_CALENDAR is defined before including this header:
//
//   #define JAVANESE_CALENDAR 1   // or: true
//   #include <JavaneseCalendar.h>
//
// Accepted values: 1, true (and a bare -DJAVANESE_CALENDAR) enable it;
// 0 or false disable it. Without the define this header is empty except
// for the ISLAMICTOOL_HAS_JAVANESE macro (1 or 0), so including it everywhere
// costs nothing when the feature is off. Defining the macro in a sketch
// is sufficient because the implementation lives in this header; with
// PlatformIO you can equally use build_flags = -DJAVANESE_CALENDAR=1.
//
// Supported range: Javanese years 1867..2106 (Asapon kurup 1867..1986 and
// Anenhing kurup 1987..2106). Gregorian conversion uses the day count from
// 1 Mukarom 1867 AJ (= 24 March 1936, JDN 2428252) with the one-day kurup
// correction at 1987 AJ (= 26 August 2052, JDN 2470776); the resulting
// month-start weekdays/pasarans match all 2880 upstream formulas. At the
// kurup change one day is dropped, like the Gregorian reform skip:
// 30 Dulkijah 1986 AJ does not occur and javaneseToGregorian() rejects it,
// even though daysInJavaneseMonth() still reports that month as 30 days
// (matching the upstream month listing).

#ifndef ISLAMICTOOL_JAVANESE_CALENDAR_H
#define ISLAMICTOOL_JAVANESE_CALENDAR_H

// --- Evaluate JAVANESE_CALENDAR -------------------------------------------
// `true` is a C++ keyword, not a preprocessor constant (`#if true` reads
// as 0), so the value token is pasted onto a prefix and the resulting
// macro carries the decision. Supported: 1/true on, 0/false off. A bare
// -DJAVANESE_CALENDAR also works (compilers define it as 1); a bare
// `#define JAVANESE_CALENDAR` with no value does not.
#define ISLAMICTOOL_JV_CAT_(a, b) a##b
#define ISLAMICTOOL_JV_CAT(a, b) ISLAMICTOOL_JV_CAT_(a, b)
#define ISLAMICTOOL_JV_CHECK_0 0
#define ISLAMICTOOL_JV_CHECK_00 0
#define ISLAMICTOOL_JV_CHECK_false 0
#define ISLAMICTOOL_JV_CHECK_1 1
#define ISLAMICTOOL_JV_CHECK_2 1
#define ISLAMICTOOL_JV_CHECK_true 1
#if defined(JAVANESE_CALENDAR) && \
    ISLAMICTOOL_JV_CAT(ISLAMICTOOL_JV_CHECK_, JAVANESE_CALENDAR)
#define ISLAMICTOOL_HAS_JAVANESE 1
#else
#define ISLAMICTOOL_HAS_JAVANESE 0
#endif
#undef ISLAMICTOOL_JV_CAT_
#undef ISLAMICTOOL_JV_CAT
#undef ISLAMICTOOL_JV_CHECK_0
#undef ISLAMICTOOL_JV_CHECK_00
#undef ISLAMICTOOL_JV_CHECK_false
#undef ISLAMICTOOL_JV_CHECK_1
#undef ISLAMICTOOL_JV_CHECK_2
#undef ISLAMICTOOL_JV_CHECK_true

// Deprecated GoHijri 1.x alias (renamed in IslamicTool 2.0.0).
#define GOHIJRI_HAS_JAVANESE ISLAMICTOOL_HAS_JAVANESE

#if ISLAMICTOOL_HAS_JAVANESE

#include "IslamicTool.h"

#include <stdint.h>

// Platform flash access, included before JavaneseData.h (which must not
// fall back to an empty PROGMEM and land the table in RAM on AVR).
#if defined(__AVR__)
#include <avr/pgmspace.h>
#define ISLAMICTOOL_JV_PGM_READ_BYTE(p) pgm_read_byte(p)
#elif defined(ESP8266)
#include <pgmspace.h>
#define ISLAMICTOOL_JV_PGM_READ_BYTE(p) pgm_read_byte(p)
#else
#define ISLAMICTOOL_JV_PGM_READ_BYTE(p) (*(p))
#endif

#include "JavaneseData.h"

namespace islamictool {
namespace javanese {

// Kurup (120-year era). Asapon starts on Selasa Pon, Anenhing on Senen
// Pahing (the weekday/pasaran of 1 Mukarom in an Alip year).
enum Kurup : uint8_t {
  KURUP_ASAPON = 0,
  KURUP_ANENHING = 1
};

// Javanese months (sasi), 1..12 in year order.
enum JavaneseMonth : uint8_t {
  JAVANESE_MUKAROM = 1,
  JAVANESE_SAPAR = 2,
  JAVANESE_ROBIULAWAL = 3,
  JAVANESE_ROBIULAKIR = 4,
  JAVANESE_JUMADILAWAL = 5,
  JAVANESE_JUMADILAKIR = 6,
  JAVANESE_ROJAB = 7,
  JAVANESE_SAKBAN = 8,
  JAVANESE_ROMADON = 9,
  JAVANESE_SAWAL = 10,
  JAVANESE_DULKODAH = 11,
  JAVANESE_DULKIJAH = 12
};

// Years of the 8-year windu cycle, in order.
enum JavaneseYear : uint8_t {
  JAVANESE_YEAR_ALIP = 1,
  JAVANESE_YEAR_EHE = 2,
  JAVANESE_YEAR_JIMAWAL = 3,
  JAVANESE_YEAR_JE = 4,
  JAVANESE_YEAR_DAL = 5,
  JAVANESE_YEAR_BE = 6,
  JAVANESE_YEAR_WAWU = 7,
  JAVANESE_YEAR_JIMAKIR = 8
};

// Weekdays in Javanese order, 1 = Senen (Monday) .. 7 = Akad (Sunday).
// This matches the upstream urutan numbering, not islamictool::Weekday.
enum Dinten : uint8_t {
  JAVANESE_SENEN = 1,
  JAVANESE_SELASA = 2,
  JAVANESE_REBO = 3,
  JAVANESE_KEMIS = 4,
  JAVANESE_JEMAH = 5,
  JAVANESE_SEBTU = 6,
  JAVANESE_AKAD = 7
};

// Five-day pasaran cycle, 1 = Legi .. 5 = Kliwon (upstream urutan).
enum Pasaran : uint8_t {
  JAVANESE_LEGI = 1,
  JAVANESE_PAHING = 2,
  JAVANESE_PON = 3,
  JAVANESE_WAGE = 4,
  JAVANESE_KLIWON = 5
};

struct JavaneseDate {
  int32_t year;    // 1867..2106
  uint8_t month;   // JavaneseMonth, 1..12
  uint8_t day;     // 1..30
};

struct JavaneseYearInfo {
  JavaneseYear year;  // Position in the windu cycle.
  Kurup kurup;
  uint8_t neptu;      // Windu year neptu (1, 5, 3, 7, 4, 2, 6, 3).
  uint16_t days;      // 354 or 355.
};

// Weekday/pasaran of one Javanese day (the upstream `sasi` day entries).
struct JavaneseDayInfo {
  Dinten dinten;          // Javanese weekday, 1..7.
  Weekday weekday;        // Same day as islamictool::Weekday (0 = Sunday).
  Pasaran pasaran;        // 1..5.
  uint8_t pasaranNeptu;   // Legi 5, Pahing 9, Pon 7, Wage 4, Kliwon 8.
  uint8_t dintenBobot;    // Senen 4, Selasa 3, Rebo 7, Kemis 8, Jemah 6,
                          // Sebtu 9, Akad 5.
};

namespace detail {

const int32_t kFirstYear = 1867;
const int32_t kLastYear = 2106;
const int32_t kAnenhingFirstYear = 1987;

// JDN of 1 Mukarom 1867 AJ (24 March 1936) and of 1 Mukarom 1987 AJ
// (26 August 2052). A 120-year kurup is 15 windu cycles of 2835 days
// (42525 days, a multiple of both 5 and 7); the Anenhing anchor is one
// day earlier than the continuous count, hence the -1 correction.
const int32_t kAsaponEpochJdn = 2428252;
const int32_t kKurupDays = 42525;
const int32_t kAnenhingEpochJdn = kAsaponEpochJdn + kKurupDays - 1;
const int32_t kLastJdn = kAnenhingEpochJdn + kKurupDays - 1;

inline bool isYearInScope(int32_t year) {
  return year >= kFirstYear && year <= kLastYear;
}

inline Kurup kurupForYear(int32_t year) {
  return year < kAnenhingFirstYear ? KURUP_ASAPON : KURUP_ANENHING;
}

// 0-based windu position. Callers guarantee the year is in scope.
inline uint8_t winduIndex(int32_t year) {
  return (uint8_t)((year - kFirstYear) % 8);
}

inline uint16_t daysInWinduYear(uint8_t windu) {
  // Ehe, Dal and Jimakir (indices 1, 4, 7) have 355 days, the rest 354.
  return (windu == 1 || windu == 4 || windu == 7) ? 355 : 354;
}

inline uint8_t daysInMonthOfYear(int32_t year, uint8_t month) {
  if (month < 12) {
    return (month & 1) ? 30 : 29;  // Odd months 30, even months 29.
  }
  return daysInWinduYear(winduIndex(year)) == 355 ? 30 : 29;
}

// Small lookup tables in flash on AVR/ESP8266 (PROGMEM), plain data
// elsewhere. Indexed by the enums above minus one.
static const uint8_t kYearNeptu[] PROGMEM = {1, 5, 3, 7, 4, 2, 6, 3};
static const uint8_t kPasaranNeptu[] PROGMEM = {5, 9, 7, 4, 8};
static const uint8_t kDintenBobot[] PROGMEM = {4, 3, 7, 8, 6, 9, 5};

inline uint8_t wrapDay(uint8_t value, uint8_t cycle) {
  // value is a 1-based position that may exceed the cycle once.
  return (uint8_t)(value > cycle ? value - cycle : value);
}

inline uint16_t daysBeforeYearInKurup(int32_t year) {
  const int32_t first = kurupForYear(year) == KURUP_ASAPON ? kFirstYear
                                                           : kAnenhingFirstYear;
  const int32_t years = year - first;
  uint32_t days = (uint32_t)(years / 8) * 2835u;  // Full windu cycles.
  const int32_t rem = years % 8;
  for (int32_t i = 0; i < rem; ++i) {
    days += daysInWinduYear((uint8_t)i);
  }
  return (uint16_t)days;
}

inline uint16_t daysBeforeMonth(int32_t year, uint8_t month) {
  uint16_t days = 0;
  for (uint8_t m = 1; m < month; ++m) {
    days = (uint16_t)(days + daysInMonthOfYear(year, m));
  }
  return days;
}

inline int32_t javaneseToJdn(const JavaneseDate& date) {
  const int32_t epoch = kurupForYear(date.year) == KURUP_ASAPON
                            ? kAsaponEpochJdn
                            : kAnenhingEpochJdn;
  return epoch + daysBeforeYearInKurup(date.year) +
         daysBeforeMonth(date.year, date.month) + date.day - 1;
}

// Gregorian <-> JDN conversions. Same formulas as the anonymous-namespace
// helpers in IslamicTool.cpp (duplicated because this module is header-only).
inline int32_t gregorianToJdn(const GregorianDate& date) {
  const int32_t a = (14 - date.month) / 12;
  const int32_t y = date.year + 4800 - a;
  const int32_t m = date.month + 12 * a - 3;
  return date.day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 +
         y / 400 - 32045;
}

inline GregorianDate jdnToGregorian(int32_t jdn) {
  const int32_t a = jdn + 32044;
  const int32_t b = (4 * a + 3) / 146097;
  const int32_t c = a - (146097 * b) / 4;
  const int32_t d = (4 * c + 3) / 1461;
  const int32_t e = c - (1461 * d) / 4;
  const int32_t m = (5 * e + 2) / 153;

  GregorianDate result;
  result.day = (uint8_t)(e - (153 * m + 2) / 5 + 1);
  result.month = (uint8_t)(m + 3 - 12 * (m / 10));
  result.year = 100 * b + d - 4800 + m / 10;
  return result;
}

inline void fillDayInfo(JavaneseDayInfo& info, uint8_t dinten,
                        uint8_t pasaran) {
  info.dinten = (Dinten)dinten;
  info.weekday = dinten == JAVANESE_AKAD ? WEEKDAY_SUNDAY
                                         : (Weekday)dinten;
  info.pasaran = (Pasaran)pasaran;
  info.pasaranNeptu = ISLAMICTOOL_JV_PGM_READ_BYTE(&kPasaranNeptu[pasaran - 1]);
  info.dintenBobot = ISLAMICTOOL_JV_PGM_READ_BYTE(&kDintenBobot[dinten - 1]);
}

}  // namespace detail

inline uint16_t daysInJavaneseYear(int32_t year) {
  if (!detail::isYearInScope(year)) {
    return 0;
  }
  return detail::daysInWinduYear(detail::winduIndex(year));
}

inline uint8_t daysInJavaneseMonth(int32_t year, uint8_t month) {
  if (!detail::isYearInScope(year) || month < 1 || month > 12) {
    return 0;
  }
  return detail::daysInMonthOfYear(year, month);
}

inline bool isJavaneseDateValid(const JavaneseDate& date) {
  return date.day >= 1 && date.day <= daysInJavaneseMonth(date.year, date.month);
}

inline Status javaneseYearInfo(int32_t year, JavaneseYearInfo& result) {
  if (!detail::isYearInScope(year)) {
    return STATUS_OUT_OF_RANGE;
  }
  const uint8_t windu = detail::winduIndex(year);
  result.year = (JavaneseYear)(windu + 1);
  result.kurup = detail::kurupForYear(year);
  result.neptu = ISLAMICTOOL_JV_PGM_READ_BYTE(&detail::kYearNeptu[windu]);
  result.days = detail::daysInWinduYear(windu);
  return STATUS_OK;
}

// Weekday and pasaran of day 1 of the given Javanese month, applying the
// eternal (abadi) rumus offset for its (month, windu year) to the kurup
// anchor: Asapon Selasa Pon, Anenhing Senen Pahing.
inline Status firstDayInfo(int32_t year, uint8_t month,
                           JavaneseDayInfo& result) {
  if (!detail::isYearInScope(year) || month < 1 || month > 12) {
    return STATUS_INVALID_DATE;
  }
  const Kurup kurup = detail::kurupForYear(year);
  const uint8_t anchorDinten = kurup == KURUP_ASAPON ? JAVANESE_SELASA
                                                     : JAVANESE_SENEN;
  const uint8_t anchorPasaran = kurup == KURUP_ASAPON ? JAVANESE_PON
                                                      : JAVANESE_PAHING;
  const size_t idx = (size_t)(month - 1) * 8 + detail::winduIndex(year);
  const uint8_t rumus = ISLAMICTOOL_JV_PGM_READ_BYTE(&detail::kMonthStartRumus[idx]);
  const uint8_t dinoOffset = (uint8_t)((rumus >> 3) + 1);
  const uint8_t pasaranOffset = (uint8_t)((rumus & 7) + 1);
  detail::fillDayInfo(
      result,
      detail::wrapDay((uint8_t)(anchorDinten + dinoOffset - 1), 7),
      detail::wrapDay((uint8_t)(anchorPasaran + pasaranOffset - 1), 5));
  return STATUS_OK;
}

inline Status javaneseDayInfo(const JavaneseDate& date,
                              JavaneseDayInfo& result) {
  if (!isJavaneseDateValid(date)) {
    return STATUS_INVALID_DATE;
  }
  Status status = firstDayInfo(date.year, date.month, result);
  if (status != STATUS_OK) {
    return status;
  }
  if (date.day > 1) {
    const uint8_t step = (uint8_t)(date.day - 1);
    result.dinten = (Dinten)detail::wrapDay(
        (uint8_t)(((uint8_t)result.dinten - 1 + step) % 7 + 1), 7);
    result.weekday = result.dinten == JAVANESE_AKAD
                         ? WEEKDAY_SUNDAY
                         : (Weekday)result.dinten;
    result.pasaran = (Pasaran)(((uint8_t)result.pasaran - 1 + step) % 5 + 1);
  }
  return STATUS_OK;
}

inline Status createJavaneseDate(const GregorianDate& date,
                                 JavaneseDate& result) {
  result = JavaneseDate();
  if (!isGregorianDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t jdn = detail::gregorianToJdn(date);
  if (jdn < detail::kAsaponEpochJdn || jdn > detail::kLastJdn) {
    return STATUS_OUT_OF_RANGE;
  }

  const Kurup kurup = jdn < detail::kAnenhingEpochJdn ? KURUP_ASAPON
                                                      : KURUP_ANENHING;
  const int32_t firstYear = kurup == KURUP_ASAPON ? detail::kFirstYear
                                                  : detail::kAnenhingFirstYear;
  uint32_t offset = (uint32_t)(jdn - (kurup == KURUP_ASAPON
                                         ? detail::kAsaponEpochJdn
                                         : detail::kAnenhingEpochJdn));

  const uint32_t cycles = offset / 2835u;
  offset %= 2835u;
  int32_t year = firstYear + (int32_t)cycles * 8;
  uint8_t windu = 0;
  while (offset >= detail::daysInWinduYear(windu)) {
    offset -= detail::daysInWinduYear(windu);
    ++year;
    ++windu;
  }
  (void)windu;

  uint8_t month = 1;
  while (offset >= detail::daysInMonthOfYear(year, month)) {
    offset -= detail::daysInMonthOfYear(year, month);
    ++month;
  }

  result.year = year;
  result.month = month;
  result.day = (uint8_t)(offset + 1);
  return STATUS_OK;
}

inline Status javaneseToGregorian(const JavaneseDate& date,
                                  GregorianDate& result) {
  result = GregorianDate();
  if (!isJavaneseDateValid(date)) {
    return STATUS_INVALID_DATE;
  }
  // Skipped at the kurup change: this date has no Gregorian equivalent
  // (the next day is 1 Mukarom 1987 AJ). See the file header comment.
  if (date.year == 1986 && date.month == 12 && date.day == 30) {
    return STATUS_INVALID_DATE;
  }
  result = detail::jdnToGregorian(detail::javaneseToJdn(date));
  return STATUS_OK;
}

#ifndef ISLAMICTOOL_NO_NAMES
namespace detail {

#if defined(__AVR__)
// Packed PROGMEM name tables, copied into a shared buffer on return
// (same scheme as the Hijri names in IslamicTool.cpp).
const char kMonthNames[] PROGMEM =
    "mukarom\0sapar\0robiulawal\0robiulakir\0jumadilawal\0jumadilakir\0"
    "rojab\0sakban\0romadon\0sawal\0dulkodah\0dulkijah";
const char kYearNames[] PROGMEM =
    "alip\0ehe\0jimawal\0je\0dal\0be\0wawu\0jimakir";
const char kDintenNames[] PROGMEM =
    "senen\0selasa\0rebo\0kemis\0jemah\0sebtu\0akad";
const char kPasaranNames[] PROGMEM = "legi\0pahing\0pon\0wage\0kliwon";
char nameBuffer[12];  // Longest name is "jumadilawal" (11) + NUL.

inline const char* copyPgmName(const char* table, uint8_t skip) {
  const uint8_t* p = (const uint8_t*)table;
  for (uint8_t s = 0; s < skip; ++s) {
    while (pgm_read_byte(p++) != 0) {
    }
  }
  uint8_t i = 0;
  uint8_t c;
  while ((c = pgm_read_byte(p++)) != 0 && i < sizeof(nameBuffer) - 1) {
    nameBuffer[i++] = (char)c;
  }
  nameBuffer[i] = '\0';
  return nameBuffer;
}

inline const char* emptyName() {
  nameBuffer[0] = '\0';
  return nameBuffer;
}
#else
static const char* const kMonthNames[] = {
    "", "mukarom", "sapar", "robiulawal", "robiulakir", "jumadilawal",
    "jumadilakir", "rojab", "sakban", "romadon", "sawal", "dulkodah",
    "dulkijah",
};
static const char* const kYearNames[] = {
    "", "alip", "ehe", "jimawal", "je", "dal", "be", "wawu", "jimakir",
};
static const char* const kDintenNames[] = {
    "", "senen", "selasa", "rebo", "kemis", "jemah", "sebtu", "akad",
};
static const char* const kPasaranNames[] = {
    "", "legi", "pahing", "pon", "wage", "kliwon",
};
#endif  // __AVR__

}  // namespace detail

inline const char* javaneseMonthName(uint8_t month) {
#if defined(__AVR__)
  if (month < 1 || month > 12) {
    return detail::emptyName();
  }
  return detail::copyPgmName(detail::kMonthNames, (uint8_t)(month - 1));
#else
  return month >= 1 && month <= 12 ? detail::kMonthNames[month] : "";
#endif
}

inline const char* javaneseYearName(uint8_t year) {
#if defined(__AVR__)
  if (year < 1 || year > 8) {
    return detail::emptyName();
  }
  return detail::copyPgmName(detail::kYearNames, (uint8_t)(year - 1));
#else
  return year >= 1 && year <= 8 ? detail::kYearNames[year] : "";
#endif
}

inline const char* dintenName(uint8_t dinten) {
#if defined(__AVR__)
  if (dinten < 1 || dinten > 7) {
    return detail::emptyName();
  }
  return detail::copyPgmName(detail::kDintenNames, (uint8_t)(dinten - 1));
#else
  return dinten >= 1 && dinten <= 7 ? detail::kDintenNames[dinten] : "";
#endif
}

inline const char* pasaranName(uint8_t pasaran) {
#if defined(__AVR__)
  if (pasaran < 1 || pasaran > 5) {
    return detail::emptyName();
  }
  return detail::copyPgmName(detail::kPasaranNames, (uint8_t)(pasaran - 1));
#else
  return pasaran >= 1 && pasaran <= 5 ? detail::kPasaranNames[pasaran] : "";
#endif
}
#endif  // ISLAMICTOOL_NO_NAMES

}  // namespace javanese
}  // namespace islamictool

#undef ISLAMICTOOL_JV_PGM_READ_BYTE

#endif  // ISLAMICTOOL_HAS_JAVANESE

#endif  // ISLAMICTOOL_JAVANESE_CALENDAR_H
