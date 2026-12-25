// IslamicTool: Gregorian, arithmetic Hijri, and Umm al-Qura date conversion.
//
// Author: Andri Setianabrata (https://github.com/Andrisetianabrata).
// This C++ port is written by Andri Setianabrata, based on the original
// Go implementation go-hijri by Radhi Fadlillah
// (https://github.com/hablullah/go-hijri, MIT), whose Umm al-Qura table
// and test data are reused here. See LICENSE and README
// "Credits and authorship".
//
// The API uses plain integer date structs, so it works on Arduino, ESP32,
// and native C++ without <time.h> or a real-time clock. Following the Go
// source, dates before 15 October 1582 use the Julian calendar.
//
// Optional compile-time switches for flash-constrained boards (ATtiny85
// and friends). Define them in your build flags, e.g. PlatformIO
// `build_flags = -DISLAMICTOOL_NO_NAMES`, before the library is compiled;
// defining them only in a sketch does not reach the library on Arduino IDE:
//   ISLAMICTOOL_NO_UMMALQURA  drop the Umm al-Qura functions and its table
//   ISLAMICTOOL_NO_NAMES      drop hijriMonthName() and weekdayName()
//
// The optional Javanese calendar and Adhan prayer times are the opposite
// switch: they live in the separate header-only <JavaneseCalendar.h> and
// <AdhanCalendar.h> and are compiled only when JAVANESE_CALENDAR /
// ADHAN_CALENDAR is defined (1 or true) before including them.

#ifndef ISLAMICTOOL_H
#define ISLAMICTOOL_H

#include <stdint.h>
#include <stddef.h>

// Deprecated GoHijri 1.x macro aliases, renamed in IslamicTool 2.0.0.
#if defined(GOHIJRI_NO_UMMALQURA) && !defined(ISLAMICTOOL_NO_UMMALQURA)
#define ISLAMICTOOL_NO_UMMALQURA 1
#endif
#if defined(GOHIJRI_NO_NAMES) && !defined(ISLAMICTOOL_NO_NAMES)
#define ISLAMICTOOL_NO_NAMES 1
#endif

namespace islamictool {

// Same order as the Go LeapYearsPattern values.
enum LeapYearsPattern : uint8_t {
  LEAP_YEARS_DEFAULT = 0,
  LEAP_YEARS_BASE15 = 1,
  LEAP_YEARS_FATTIMID = 2,
  LEAP_YEARS_HABASH_AL_HASIB = 3
};

enum Status : uint8_t {
  STATUS_OK = 0,
  STATUS_INVALID_DATE,
  STATUS_BEFORE_HIJRI,
  STATUS_OUTSIDE_UMM_AL_QURA,
  STATUS_OUT_OF_RANGE
};

// 0 = Sunday, 1 = Monday, ... 6 = Saturday. This matches struct tm::tm_wday.
enum Weekday : uint8_t {
  WEEKDAY_SUNDAY = 0,
  WEEKDAY_MONDAY = 1,
  WEEKDAY_TUESDAY = 2,
  WEEKDAY_WEDNESDAY = 3,
  WEEKDAY_THURSDAY = 4,
  WEEKDAY_FRIDAY = 5,
  WEEKDAY_SATURDAY = 6
};

struct GregorianDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
};

struct HijriDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
  LeapYearsPattern pattern;
};

struct UmmAlQuraDate {
  int32_t year;
  uint8_t month;
  uint8_t day;
  uint8_t weekday;  // See Weekday.
};

// Julian Day Number conversions, shared with the Javanese/Adhan modules
// so the formulas exist only once. Dates before 15 October 1582 use the
// Julian calendar, matching the conversion behavior above.
int32_t gregorianToJdn(const GregorianDate& date);
GregorianDate jdnToGregorian(int32_t jdn);

// Date validation. Blank Gregorian days 5..14 October 1582 are rejected.
bool isGregorianDateValid(const GregorianDate& date);
bool isHijriDateValid(const HijriDate& date);
#ifndef ISLAMICTOOL_NO_UMMALQURA
bool isUmmAlQuraDateValid(const UmmAlQuraDate& date);
#endif

// Gregorian to Hijri. The arithmetic calendar supports dates on or after
// 16 July 622 (1 Muharram 1 H). The Umm al-Qura calendar supports
// 14 March 1937 through 16 November 2077.
Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern = LEAP_YEARS_DEFAULT);

#ifndef ISLAMICTOOL_NO_UMMALQURA
Status createUmmAlQuraDate(const GregorianDate& date, UmmAlQuraDate& result);
#endif

// Hijri to Gregorian.
Status hijriToGregorian(const HijriDate& date, GregorianDate& result);

#ifndef ISLAMICTOOL_NO_UMMALQURA
Status ummAlQuraToGregorian(const UmmAlQuraDate& date, GregorianDate& result);
// isUmmAlQuraDateValid() above is also dropped with ISLAMICTOOL_NO_UMMALQURA.
#endif

// Names for display. Return an empty string for an invalid index.
// On AVR the names live in PROGMEM and are copied into a small shared
// buffer, so use each result before calling again (printing them one at
// a time with Serial.print() is fine).
#ifndef ISLAMICTOOL_NO_NAMES
const char* hijriMonthName(uint8_t month);
const char* weekdayName(uint8_t weekday);
#endif

}  // namespace islamictool

#endif  // ISLAMICTOOL_H
