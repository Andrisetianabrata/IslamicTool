// IslamicTool C++ implementation.
//
// Author: Andri Setianabrata (https://github.com/Andrisetianabrata).
// Based on the original Go implementation go-hijri by Radhi Fadlillah
// (https://github.com/hablullah/go-hijri, MIT). See LICENSE.

#include "IslamicTool.h"

// Platform flash access must be included before UmmAlQuraData.h: that
// header defines PROGMEM as empty when it is not defined yet, which used
// to place the whole Umm al-Qura table in RAM on AVR (3482 bytes).
#if defined(__AVR__)
#include <avr/pgmspace.h>
#define ISLAMICTOOL_PGM_READ_WORD(p) pgm_read_word(p)
#define ISLAMICTOOL_PGM_READ_BYTE(p) pgm_read_byte(p)
#elif defined(ESP8266)
#include <pgmspace.h>
#define ISLAMICTOOL_PGM_READ_WORD(p) pgm_read_word(p)
#define ISLAMICTOOL_PGM_READ_BYTE(p) pgm_read_byte(p)
#else
#define ISLAMICTOOL_PGM_READ_WORD(p) (*(p))
#define ISLAMICTOOL_PGM_READ_BYTE(p) (*(p))
#endif

#ifndef ISLAMICTOOL_NO_UMMALQURA
#include "UmmAlQuraData.h"
#endif

namespace islamictool {
namespace {

// JDN offset for the arithmetic calendar. 1 Muharram 1 H is JDN 1948440,
// so the integer day count is jdn - kHijriJdnOffset.
const int32_t kHijriJdnOffset = 1948439;

#ifndef ISLAMICTOOL_NO_UMMALQURA
// Umm al-Qura uses Modified Chronological Julian Day Number.
const int32_t kUmmAlQuraEpochJdn = 2400000;
#endif

bool isLeapGregorianYear(int32_t year) {
  return (year % 4 == 0) && (year % 100 != 0 || year % 400 == 0);
}

bool isLeapJulianYear(int32_t year) {
  return year % 4 == 0;
}

uint8_t daysInGregorianMonth(int32_t year, uint8_t month) {
  if (month == 2) {
    // The source library follows the historical Julian calendar before the
    // Gregorian cutover. February 1582 is therefore a Julian month.
    const bool leap = (year > 1582) ? isLeapGregorianYear(year)
                                    : isLeapJulianYear(year);
    return leap ? 29 : 28;
  }

  // 31/30 alternating, with the July/August pair both having 31 days.
  return ((month & 1) == (month < 8 ? 1 : 0)) ? 31 : 30;
}

bool isLeapYear(int32_t year, LeapYearsPattern pattern) {
  const int32_t y = year % 30;
  if (y < 0) {
    return false;
  }

  // Bit y of the mask is set when year y of the 30-year cycle is leap.
  // One constant per pattern replaces four 11-case switches.
  uint32_t mask;
  switch (pattern) {
    case LEAP_YEARS_DEFAULT:  // 2,5,7,10,13,16,18,21,24,26,29
      mask = 0x252524A4u;
      break;
    case LEAP_YEARS_BASE15:  // 2,5,7,10,13,15,18,21,24,26,29
      mask = 0x2524A4A4u;
      break;
    case LEAP_YEARS_FATTIMID:  // 2,5,8,10,13,16,19,21,24,27,29
      mask = 0x29292524u;
      break;
    case LEAP_YEARS_HABASH_AL_HASIB:
      // 0,2,5,8,11,13,16,19,21,24,27 (year 30 of the cycle is 0 mod 30).
      mask = 0x09292925u;
      break;
    default:
      return false;
  }
  return (mask >> y) & 1u;
}

uint8_t daysInHijriMonth(int32_t year, uint8_t month,
                         LeapYearsPattern pattern) {
  uint8_t days = (uint8_t)(29 + (month % 2));
  if (month == 12 && isLeapYear(year, pattern)) {
    days = 30;
  }
  return days;
}

int32_t gregorianToJdnImpl(const GregorianDate& date) {
  const int32_t a = (14 - date.month) / 12;
  const int32_t y = date.year + 4800 - a;
  const int32_t m = date.month + 12 * a - 3;

  const bool isGregorian =
      (date.year > 1582) ||
      (date.year == 1582 &&
       (date.month > 10 || (date.month == 10 && date.day >= 15)));

  if (isGregorian) {
    return date.day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 +
           y / 400 - 32045;
  }

  return date.day + (153 * m + 2) / 5 + 365 * y + y / 4 - 32083;
}

GregorianDate jdnToGregorianImpl(int32_t jdn) {
  int32_t b = 0;
  int32_t c = 0;

  if (jdn >= 2299161) {
    const int32_t a = jdn + 32044;
    b = (4 * a + 3) / 146097;
    c = a - (146097 * b) / 4;
  } else {
    c = jdn + 32082;
  }

  const int32_t d = (4 * c + 3) / 1461;
  const int32_t e = c - (1461 * d) / 4;
  const int32_t m = (5 * e + 2) / 153;

  GregorianDate result;
  result.day = (uint8_t)(e - (153 * m + 2) / 5 + 1);
  result.month = (uint8_t)(m + 3 - 12 * (m / 10));
  result.year = (jdn >= 2299161) ? (100 * b + d - 4800 + m / 10)
                                 : (d - 4800 + m / 10);
  return result;
}

#ifndef ISLAMICTOOL_NO_UMMALQURA
// Length of lunation `index` (0-based). The packed table holds one bit
// per lunation (1 = 30 days, 0 = 29 days) plus a few exceptions such as
// the single 28-day lunation in the upstream data.
uint8_t ummAlQuraLunationLength(size_t index) {
  for (size_t e = 0; e < detail::kUmmAlQuraExceptionCount; ++e) {
    if ((size_t)ISLAMICTOOL_PGM_READ_WORD(&detail::kUmmAlQuraExceptionIndex[e]) ==
        index) {
      return ISLAMICTOOL_PGM_READ_BYTE(&detail::kUmmAlQuraExceptionDays[e]);
    }
  }
  const uint8_t bits =
      ISLAMICTOOL_PGM_READ_BYTE(&detail::kUmmAlQuraDays30Bits[index >> 3]);
  return (uint8_t)(29 + ((bits >> (index & 7)) & 1u));
}

// Modified Chronological Julian Day Number of the start of lunation
// `index`, rebuilt by summing the packed lengths before it.
int32_t ummAlQuraLunationStart(size_t index) {
  int32_t start = detail::kUmmAlQuraLunationBase;
  for (size_t i = 0; i < index; ++i) {
    start += ummAlQuraLunationLength(i);
  }
  return start;
}
#endif  // ISLAMICTOOL_NO_UMMALQURA

#ifndef ISLAMICTOOL_NO_UMMALQURA
bool isBeforeDate(const GregorianDate& date, int32_t year, uint8_t month,
                  uint8_t day) {
  if (date.year != year) {
    return date.year < year;
  }
  if (date.month != month) {
    return date.month < month;
  }
  return date.day < day;
}

bool isAfterDate(const GregorianDate& date, int32_t year, uint8_t month,
                 uint8_t day) {
  if (date.year != year) {
    return date.year > year;
  }
  if (date.month != month) {
    return date.month > month;
  }
  return date.day > day;
}
#endif  // ISLAMICTOOL_NO_UMMALQURA

#ifndef ISLAMICTOOL_NO_NAMES
#if defined(__AVR__)
// Packed PROGMEM string tables: no pointer arrays and no RAM copies of
// the strings. AVR cannot dereference flash as RAM, so the selected
// name is copied into a shared buffer before it is returned.
const char kHijriMonthNames[] PROGMEM =
    "Muharram\0Safar\0Rabiul Awal\0Rabiul Akhir\0Jumadil Awal\0"
    "Jumadil Akhir\0Rajab\0Syaban\0Ramadan\0Syawal\0Zulkaidah\0Zulhijah";
const char kWeekdayNames[] PROGMEM =
    "Sunday\0Monday\0Tuesday\0Wednesday\0Thursday\0Friday\0Saturday";
char g_nameBuffer[14];  // Longest name is "Jumadil Akhir" (13) + NUL.

const char* copyPgmName(const char* table, uint8_t skip) {
  const uint8_t* p = (const uint8_t*)table;
  for (uint8_t s = 0; s < skip; ++s) {
    while (pgm_read_byte(p++) != 0) {
    }
  }
  uint8_t i = 0;
  uint8_t c;
  while ((c = pgm_read_byte(p++)) != 0 && i < sizeof(g_nameBuffer) - 1) {
    g_nameBuffer[i++] = (char)c;
  }
  g_nameBuffer[i] = '\0';
  return g_nameBuffer;
}
#endif  // __AVR__
#endif  // ISLAMICTOOL_NO_NAMES

}  // namespace

int32_t gregorianToJdn(const GregorianDate& date) {
  return gregorianToJdnImpl(date);
}

GregorianDate jdnToGregorian(int32_t jdn) {
  return jdnToGregorianImpl(jdn);
}

bool isGregorianDateValid(const GregorianDate& date) {
  if (date.year < -4712 || date.month < 1 || date.month > 12 || date.day < 1) {
    return false;
  }

  // The Gregorian reform skipped these ten dates.
  if (date.year == 1582 && date.month == 10 && date.day >= 5 &&
      date.day <= 14) {
    return false;
  }

  return date.day <= daysInGregorianMonth(date.year, date.month);
}

bool isHijriDateValid(const HijriDate& date) {
  if (date.pattern > LEAP_YEARS_HABASH_AL_HASIB || date.year < 1 ||
      date.month < 1 || date.month > 12 || date.day < 1) {
    return false;
  }

  return date.day <= daysInHijriMonth(date.year, date.month, date.pattern);
}

#ifndef ISLAMICTOOL_NO_UMMALQURA
bool isUmmAlQuraDateValid(const UmmAlQuraDate& date) {
  if (date.year < 1356 || date.year > 1500 || date.month < 1 ||
      date.month > 12 || date.day < 1 || date.day > 30) {
    return false;
  }

  const int32_t lunationIdx =
      date.month + 12 * (date.year - 1) - 16260;
  if (lunationIdx < 1 ||
      (size_t)lunationIdx >= detail::kUmmAlQuraLunationCount) {
    return false;
  }

  return date.day <= ummAlQuraLunationLength((size_t)lunationIdx - 1);
}
#endif  // ISLAMICTOOL_NO_UMMALQURA

Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern) {
  result = HijriDate();

  if (pattern > LEAP_YEARS_HABASH_AL_HASIB ||
      !isGregorianDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t jdn = gregorianToJdnImpl(date);
  int32_t islamicDays = jdn - kHijriJdnOffset;
  if (islamicDays <= 0) {
    // 1 Muharram 1 H is the first valid day. The Go source allowed the
    // previous day through as year 0, which is not a valid Hijri date.
    return STATUS_BEFORE_HIJRI;
  }

  // islamicDays is positive here, so unsigned division is enough.
  const uint32_t daysSinceEpoch = (uint32_t)islamicDays;
  const int32_t nCycles = (int32_t)(daysSinceEpoch / 10631u);
  int32_t leftoverDays = (int32_t)(daysSinceEpoch % 10631u);
  const int32_t leftoverYears = leftoverDays / 354;
  leftoverDays %= 354;

  for (int32_t year = 1; year <= leftoverYears; ++year) {
    if (isLeapYear(year, pattern)) {
      --leftoverDays;
    }
  }

  int32_t hijriYear = nCycles * 30 + leftoverYears;
  if (leftoverDays > 0) {
    ++hijriYear;
  } else {
    leftoverDays += 354;
    if (isLeapYear(hijriYear, pattern)) {
      ++leftoverDays;
    }
  }

  int32_t hijriDay = 0;
  int32_t hijriMonth = 0;
  const bool inLeapYear = isLeapYear(hijriYear, pattern);

  for (int32_t month = 1; month <= 12; ++month) {
    hijriMonth = month;
    int32_t daysInMonth = 29 + (month % 2);
    if (inLeapYear && month == 12) {
      daysInMonth = 30;
    }

    leftoverDays -= daysInMonth;
    if (leftoverDays <= 0) {
      hijriDay = leftoverDays + daysInMonth;
      break;
    }
  }

  result.year = hijriYear;
  result.month = (uint8_t)hijriMonth;
  result.day = (uint8_t)hijriDay;
  result.pattern = pattern;
  return STATUS_OK;
}

#ifndef ISLAMICTOOL_NO_UMMALQURA
Status createUmmAlQuraDate(const GregorianDate& date,
                           UmmAlQuraDate& result) {
  result = UmmAlQuraDate();

  if (!isGregorianDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const GregorianDate first = {1937, 3, 14};
  const GregorianDate last = {2077, 11, 16};
  if (isBeforeDate(date, first.year, first.month, first.day) ||
      isAfterDate(date, last.year, last.month, last.day)) {
    return STATUS_OUTSIDE_UMM_AL_QURA;
  }

  const int32_t jdn = gregorianToJdnImpl(date);
  const int32_t mcjdn = jdn - kUmmAlQuraEpochJdn;

  // Walk the packed lengths once, accumulating lunation starts, until
  // the lunation containing mcjdn is found.
  int32_t start = detail::kUmmAlQuraLunationBase;
  size_t lunation = detail::kUmmAlQuraLunationCount;
  for (size_t i = 0; i + 1 < detail::kUmmAlQuraLunationCount; ++i) {
    const int32_t length = ummAlQuraLunationLength(i);
    if (mcjdn < start + length) {
      lunation = i;
      break;
    }
    start += length;
  }

  if (lunation >= detail::kUmmAlQuraLunationCount - 1) {
    return STATUS_OUT_OF_RANGE;
  }

  const int32_t iln = (int32_t)lunation + 16261;
  const int32_t ii = (iln - 1) / 12;
  const int32_t year = ii + 1;
  const uint8_t month = (uint8_t)(iln - 12 * ii);
  const int32_t day = mcjdn - start + 1;

  result.year = year;
  result.month = month;
  result.day = (uint8_t)day;
  // The Go source produced a 1-based weekday. This port uses the usual
  // 0 = Sunday convention, matching struct tm::tm_wday.
  result.weekday = (uint8_t)(((uint32_t)jdn + 1u) % 7u);
  return STATUS_OK;
}
#endif  // ISLAMICTOOL_NO_UMMALQURA

Status hijriToGregorian(const HijriDate& date, GregorianDate& result) {
  result = GregorianDate();

  if (!isHijriDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t passedYear = date.year - 1;
  const int32_t nCycles = passedYear / 30;
  const int32_t leftoverYears = passedYear % 30;
  int32_t passedDays = nCycles * 10631 + leftoverYears * 354;

  for (int32_t year = 1; year <= leftoverYears; ++year) {
    if (isLeapYear(year, date.pattern)) {
      ++passedDays;
    }
  }

  const int32_t passedMonths = date.month - 1;
  for (int32_t month = 1; month <= passedMonths; ++month) {
    passedDays += 29 + (month % 2);
  }

  passedDays += date.day;

  const int32_t jdn = kHijriJdnOffset + passedDays;
  result = jdnToGregorianImpl(jdn);
  return STATUS_OK;
}

#ifndef ISLAMICTOOL_NO_UMMALQURA
Status ummAlQuraToGregorian(const UmmAlQuraDate& date,
                            GregorianDate& result) {
  result = GregorianDate();

  if (!isUmmAlQuraDateValid(date)) {
    return STATUS_INVALID_DATE;
  }

  const int32_t lunationIdx =
      date.month + 12 * (date.year - 1) - 16260;
  const int32_t start = ummAlQuraLunationStart((size_t)lunationIdx - 1);
  const int32_t mcjdn = date.day - 1 + start;
  const int32_t jdn = mcjdn + kUmmAlQuraEpochJdn;

  result = jdnToGregorianImpl(jdn);
  return STATUS_OK;
}
#endif  // ISLAMICTOOL_NO_UMMALQURA

#ifndef ISLAMICTOOL_NO_NAMES
const char* hijriMonthName(uint8_t month) {
#if defined(__AVR__)
  if (month < 1 || month > 12) {
    g_nameBuffer[0] = '\0';
    return g_nameBuffer;
  }
  return copyPgmName(kHijriMonthNames, (uint8_t)(month - 1));
#else
  static const char* const names[] = {
      "",
      "Muharram",
      "Safar",
      "Rabiul Awal",
      "Rabiul Akhir",
      "Jumadil Awal",
      "Jumadil Akhir",
      "Rajab",
      "Syaban",
      "Ramadan",
      "Syawal",
      "Zulkaidah",
      "Zulhijah",
  };

  if (month < 1 || month > 12) {
    return "";
  }
  return names[month];
#endif
}

const char* weekdayName(uint8_t weekday) {
#if defined(__AVR__)
  if (weekday > 6) {
    g_nameBuffer[0] = '\0';
    return g_nameBuffer;
  }
  return copyPgmName(kWeekdayNames, weekday);
#else
  static const char* const names[] = {
      "Sunday",
      "Monday",
      "Tuesday",
      "Wednesday",
      "Thursday",
      "Friday",
      "Saturday",
  };

  if (weekday > 6) {
    return "";
  }
  return names[weekday];
#endif
}
#endif  // ISLAMICTOOL_NO_NAMES

}  // namespace islamictool
