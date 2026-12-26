// IslamicTool: prayer times (jadwal sholat), optional module.
//
// Author: Andri Setianabrata (https://github.com/Andrisetianabrata).
// This C++ rewrite is written by Andri Setianabrata, based on the
// original owner Batoul Apps (Adhan C, MIT), via the radcheb/Adhan
// fork. See LICENSE.
//
// It is a rewrite of the astronomical prayer-time calculations in
// https://github.com/radcheb/Adhan/tree/master/C/adhan (MIT, Batoul Apps),
// optimized for AVR-class parts:
//   - no time_t / mktime / localtime (absent or wrong on AVR): the caller
//     passes a Gregorian date, coordinates and a timezone offset, and
//     results are seconds of the local day;
//   - float arithmetic on AVR (where double is 32-bit anyway), double
//     elsewhere; pow() replaced by multiplications;
//   - Julian centuries computed from integer day counts instead of a
//     large float Julian Day, and the sidereal-time coefficient reduced
//     modulo 360 before multiplying by the day count.
//
// This module is OPT-IN and header-only. It is compiled into your sketch
// only when ADHAN_CALENDAR (or the shorter ADHAN) is defined before
// including this header:
//
//   #define ADHAN_CALENDAR 1   // or: true
//   #include <AdhanCalendar.h>
//
// Accepted values: 1, true (and a bare -DADHAN_CALENDAR) enable it; 0 or
// false disable it. Without the define this header is empty except for
// the ISLAMICTOOL_HAS_ADHAN macro (1 or 0). Defining the macro in a sketch
// is sufficient because the implementation lives in this header; with
// PlatformIO you can equally use build_flags = -DADHAN_CALENDAR=1.
//
// Calculation parameters follow the upstream C code exactly, including
// its method table (e.g. Egyptian fajr 20 / isha 18 as asserted by the
// upstream tests, not the 19.5/17.5 mentioned in its header comment).
// Additional PrayTimes-style presets (Tehran, Jafari, Singapore, France,
// Turkey, Russia, Dubai, JAKIM, Tunisia, Algeria, Indonesia, Morocco,
// Portugal, Jordan), the Imsak/Duha outputs and the helpers at the end of
// this header are appended without changing the upstream calculations.

#ifndef ISLAMICTOOL_ADHAN_CALENDAR_H
#define ISLAMICTOOL_ADHAN_CALENDAR_H

// --- Evaluate ADHAN_CALENDAR / ADHAN --------------------------------------
// `true` is a C++ keyword, not a preprocessor constant (`#if true` reads
// as 0), so the value token is pasted onto a prefix and the resulting
// macro carries the decision. Supported: 1/true on, 0/false off. A bare
// -DADHAN_CALENDAR also works (compilers define it as 1); a bare
// `#define ADHAN_CALENDAR` with no value does not.
#define ISLAMICTOOL_ADHAN_CAT_(a, b) a##b
#define ISLAMICTOOL_ADHAN_CAT(a, b) ISLAMICTOOL_ADHAN_CAT_(a, b)
#define ISLAMICTOOL_ADHAN_CHECK_0 0
#define ISLAMICTOOL_ADHAN_CHECK_00 0
#define ISLAMICTOOL_ADHAN_CHECK_false 0
#define ISLAMICTOOL_ADHAN_CHECK_1 1
#define ISLAMICTOOL_ADHAN_CHECK_2 1
#define ISLAMICTOOL_ADHAN_CHECK_true 1
#if (defined(ADHAN_CALENDAR) && \
     ISLAMICTOOL_ADHAN_CAT(ISLAMICTOOL_ADHAN_CHECK_, ADHAN_CALENDAR)) || \
    (defined(ADHAN) && ISLAMICTOOL_ADHAN_CAT(ISLAMICTOOL_ADHAN_CHECK_, ADHAN))
#define ISLAMICTOOL_HAS_ADHAN 1
#else
#define ISLAMICTOOL_HAS_ADHAN 0
#endif
#undef ISLAMICTOOL_ADHAN_CAT_
#undef ISLAMICTOOL_ADHAN_CAT
#undef ISLAMICTOOL_ADHAN_CHECK_0
#undef ISLAMICTOOL_ADHAN_CHECK_00
#undef ISLAMICTOOL_ADHAN_CHECK_false
#undef ISLAMICTOOL_ADHAN_CHECK_1
#undef ISLAMICTOOL_ADHAN_CHECK_2
#undef ISLAMICTOOL_ADHAN_CHECK_true

// Deprecated GoHijri 1.x alias (renamed in IslamicTool 2.0.0).
#define GOHIJRI_HAS_ADHAN ISLAMICTOOL_HAS_ADHAN

#if ISLAMICTOOL_HAS_ADHAN

#include "IslamicTool.h"

#include <math.h>
#include <stdint.h>

namespace islamictool {
namespace adhan {

// Calculation methods (upstream calculation_method order and angles).
enum CalculationMethod : uint8_t {
  ADHAN_MUSLIM_WORLD_LEAGUE = 0,   // Fajr 18, Isha 17.
  ADHAN_EGYPTIAN = 1,              // Fajr 20, Isha 18 (upstream C table).
  ADHAN_KARACHI = 2,               // Fajr 18, Isha 18.
  ADHAN_UMM_AL_QURA = 3,           // Fajr 18.5, Isha = Maghrib + 90 min.
  ADHAN_MAKKAH = 3,                // Alias of ADHAN_UMM_AL_QURA.
  ADHAN_GULF = 4,                  // Fajr 19.5, Isha = Maghrib + 90 min.
  ADHAN_MOON_SIGHTING_COMMITTEE = 5,  // Fajr 18, Isha 18, seasonal adj.
  ADHAN_NORTH_AMERICA = 6,         // Fajr 15, Isha 15.
  ADHAN_ISNA = 6,                  // Alias of ADHAN_NORTH_AMERICA.
  ADHAN_KUWAIT = 7,                // Fajr 18, Isha 17.5.
  ADHAN_QATAR = 8,                 // Fajr 18, Isha = Maghrib + 90 min.
  ADHAN_OTHER = 9,                 // Custom angles from the parameters.
  // Presets added for parity with PrayTimes-style method lists (angles from
  // the published PrayTimes/a-saab PrayerTimes tables). Values 10+ are
  // appended so existing enumerators keep their numbers.
  ADHAN_TEHRAN = 10,               // Fajr 17.7, Isha 14, Maghrib angle 4.5.
  ADHAN_JAFARI = 11,               // Fajr 16, Isha 14, Maghrib angle 4.
  ADHAN_SINGAPORE = 12,            // Fajr 20, Isha 18.
  ADHAN_FRANCE = 13,               // Fajr 12, Isha 12.
  ADHAN_TURKEY = 14,               // Fajr 18, Isha 17.
  ADHAN_RUSSIA = 15,               // Fajr 16, Isha 15.
  ADHAN_DUBAI = 16,                // Fajr 18.2, Isha 18.2.
  ADHAN_JAKIM = 17,                // Fajr 20, Isha 18.
  ADHAN_TUNISIA = 18,              // Fajr 18, Isha 18.
  ADHAN_ALGERIA = 19,              // Fajr 18, Isha 17.
  ADHAN_INDONESIA = 20,            // Fajr 20, Isha 18.
  ADHAN_MOROCCO = 21,              // Fajr 19, Isha 17.
  ADHAN_PORTUGAL = 22,             // Fajr 18, Isha = Maghrib + 77 min.
  ADHAN_JORDAN = 23                // Fajr 18, Isha 18.
};

enum Madhab : uint8_t {
  ADHAN_SHAFI = 0,   // Asr shadow length multiplier 1.
  ADHAN_HANAFI = 1   // Asr shadow length multiplier 2.
};

enum HighLatitudeRule : uint8_t {
  ADHAN_MIDDLE_OF_THE_NIGHT = 0,
  ADHAN_SEVENTH_OF_THE_NIGHT = 1,
  ADHAN_TWILIGHT_ANGLE = 2,
  ADHAN_NONE = 3  // No safe fallback: raw angle result, or STATUS_OUT_OF_RANGE.
};

enum Prayer : uint8_t {
  PRAYER_NONE = 0,
  PRAYER_FAJR = 1,
  PRAYER_SUNRISE = 2,
  PRAYER_DHUHR = 3,
  PRAYER_ASR = 4,
  PRAYER_MAGHRIB = 5,
  PRAYER_ISHA = 6,
  PRAYER_IMSAK = 7,  // Fasting start (Fajr minus the Imsak offset); not a
                     // prayer in currentPrayer()/nextPrayer(), see below.
  PRAYER_DUHA = 8    // Forenoon prayer; likewise outside current/next.
};

struct Coordinates {
  float latitude;   // Degrees, -90..90 (negative = south).
  float longitude;  // Degrees, -180..180 (negative = west).
};

struct PrayerAdjustments {
  int16_t fajr;
  int16_t sunrise;
  int16_t dhuhr;
  int16_t asr;
  int16_t maghrib;
  int16_t isha;
};  // Minutes, added to each prayer time.

struct CalculationParameters {
  CalculationMethod method;
  float fajrAngle;            // Degrees below the horizon.
  float ishaAngle;            // Degrees below the horizon.
  int16_t ishaIntervalMinutes;  // If > 0, Isha = Maghrib + this instead
                                // of the isha angle.
  Madhab madhab;
  HighLatitudeRule highLatitudeRule;
  PrayerAdjustments adjustments;
  float maghribAngle;         // Degrees below the horizon for Maghrib
                              // (Tehran/Jafari); 0 = sunset (default).
  int16_t imsakOffsetMinutes; // Imsak = Fajr - this (default 10).
  float duhaAngle;            // Sun altitude for Duha, degrees above the
                              // horizon (default 4.5); <= 0 falls back to
                              // sunrise for the Duha result.
};

// Prayer times as seconds relative to local midnight of the requested
// date. Values normally fall in [0, 86400), but a timezone offset far
// from the longitude can move a prayer across midnight (e.g. Fajr at
// UTC-2760s): values are then negative or >= 86400 and the ordering
// fajr < sunrise < dhuhr < asr < maghrib < isha is preserved. Wrap with
// ((s % 86400) + 86400) % 86400 for clock display.
// Zeroed when createPrayerTimes() does not return STATUS_OK.
struct PrayerTimes {
  int32_t fajr;
  int32_t sunrise;
  int32_t dhuhr;
  int32_t asr;
  int32_t maghrib;
  int32_t isha;
  int32_t imsak;  // Fasting start: Fajr minus imsakOffsetMinutes.
  int32_t duha;   // Sun at duhaAngle above the horizon (or sunrise when
                  // that altitude is never reached / duhaAngle <= 0).
};

namespace detail {

// AVR arithmetic is single-precision (double == float there); use float
// explicitly so the API and math stay lean, double everywhere else.
#if defined(__AVR__)
typedef float Real;
#else
typedef double Real;
#endif

const Real kPi = Real(3.14159265358979323846);
const Real kDegToRad = Real(3.14159265358979323846 / 180.0);
const Real kRadToDeg = Real(180.0 / 3.14159265358979323846);

inline Real toRadians(Real degrees) { return degrees * kDegToRad; }
inline Real toDegrees(Real radians) { return radians * kRadToDeg; }

inline int32_t floorToInt32(Real value) {
  int32_t result = (int32_t)value;
  if ((Real)result > value) {
    --result;
  }
  return result;
}

inline Real normalizeAngle(Real value) {
  return value - Real(360) * Real(floorToInt32(value / Real(360)));
}

inline Real closestAngle(Real angle) {
  if (angle >= Real(-180) && angle <= Real(180)) {
    return angle;
  }
  Real result = normalizeAngle(angle);
  return result > Real(180) ? result - Real(360) : result;
}

inline Real clampToUnit(Real value) {
  return value > Real(1) ? Real(1) : (value < Real(-1) ? Real(-1) : value);
}

inline Real interpolate(Real y2, Real y1, Real y3, Real n) {
  const Real a = y2 - y1;
  const Real b = y3 - y2;
  const Real c = b - a;
  return y2 + ((n / Real(2)) * (a + b + (n * c)));
}

inline Real interpolateAngles(Real y2, Real y1, Real y3, Real n) {
  const Real a = normalizeAngle(y2 - y1);
  const Real b = normalizeAngle(y3 - y2);
  const Real c = b - a;
  return y2 + ((n / Real(2)) * (a + b + (n * c)));
}

inline Real meanSolarLongitude(Real t) {
  return normalizeAngle(Real(280.4664567) + Real(36000.76983) * t +
                        Real(0.0003032) * t * t);
}

inline Real meanLunarLongitude(Real t) {
  return normalizeAngle(Real(218.3165) + Real(481267.8813) * t);
}

inline Real meanSolarAnomaly(Real t) {
  return normalizeAngle(Real(357.52911) + Real(35999.05029) * t -
                        Real(0.0001537) * t * t);
}

inline Real solarEquationOfTheCenter(Real t, Real anomalyDegrees) {
  const Real m = toRadians(anomalyDegrees);
  // sin(2m) and sin(3m) from sin(m)/cos(m) instead of three sin() calls.
  const Real sinM = sin(m);
  const Real cosM = cos(m);
  const Real term1 =
      (Real(1.914602) - Real(0.004817) * t - Real(0.000014) * t * t) * sinM;
  const Real term2 =
      (Real(0.019993) - Real(0.000101) * t) * (Real(2) * sinM * cosM);
  const Real term3 = Real(0.000289) * (sinM * (Real(3) - Real(4) * sinM * sinM));
  return term1 + term2 + term3;
}

inline Real apparentSolarLongitude(Real t, Real meanLongitude) {
  const Real longitude =
      meanLongitude + solarEquationOfTheCenter(t, meanSolarAnomaly(t));
#if defined(__AVR__)
  // shortcut: the -0.00478*sin(omega) aberration term (< ~1s of time) is
  // skipped on AVR with the nutation terms above; restore when flash
  // budget allows.
  return normalizeAngle(longitude - Real(0.00569));
#else
  const Real omega = Real(125.04) - Real(1934.136) * t;
  const Real lambda =
      longitude - Real(0.00569) - Real(0.00478) * sin(toRadians(omega));
  return normalizeAngle(lambda);
#endif
}

inline Real ascendingLunarNodeLongitude(Real t) {
  return normalizeAngle(Real(125.04452) - Real(1934.136261) * t +
                        Real(0.0020708) * t * t +
                        t * t * t / Real(450000));
}

inline Real meanObliquityOfTheEcliptic(Real t) {
  return Real(23.439291) - Real(0.013004167) * t -
         Real(0.0000001639) * t * t + Real(0.0000005036) * t * t * t;
}

// daysSinceJ2000 is JD - 2451545 for the day in question. The sidereal
// coefficient is reduced mod 360 against the whole-day part first, which
// keeps the product small (and single-precision friendly on AVR).
inline Real meanSiderealTime(Real daysSinceJ2000, Real t) {
  const int32_t wholeDays = floorToInt32(daysSinceJ2000);
  const Real fraction = daysSinceJ2000 - Real(wholeDays);
  const Real theta = Real(280.46061837) +
                     Real(360.98564736629) * fraction +
                     Real(0.98564736629) * Real(wholeDays) +
                     Real(0.000387933) * t * t -
                     t * t * t / Real(38710000);
  return normalizeAngle(theta);
}

// Nutation in longitude/obliquity, computed together so each angle's
// sin/cos is evaluated once and the double-angle terms are derived.
// (Upstream equations from Astronomical Algorithms page 144.)
inline void nutations(Real l0, Real lp, Real omega, Real& deltaPsi,
                      Real& deltaEpsilon) {
  const Real sinOmega = sin(toRadians(omega));
  const Real cosOmega = cos(toRadians(omega));
  const Real sinL0 = sin(toRadians(l0));
  const Real cosL0 = cos(toRadians(l0));
  const Real sinLp = sin(toRadians(lp));
  const Real cosLp = cos(toRadians(lp));

  deltaPsi = (-Real(17.2) / Real(3600)) * sinOmega -
             (Real(1.32) / Real(3600)) * (Real(2) * sinL0 * cosL0) -
             (Real(0.23) / Real(3600)) * (Real(2) * sinLp * cosLp) +
             (Real(0.21) / Real(3600)) * (Real(2) * sinOmega * cosOmega);
  deltaEpsilon = (Real(9.2) / Real(3600)) * cosOmega +
                 (Real(0.57) / Real(3600)) * (cosL0 * cosL0 - sinL0 * sinL0) +
                 (Real(0.10) / Real(3600)) * (cosLp * cosLp - sinLp * sinLp) -
                 (Real(0.09) / Real(3600)) *
                     (cosOmega * cosOmega - sinOmega * sinOmega);
}

struct SolarCoordinates {
  Real declination;
  Real rightAscension;
  Real apparentSiderealTime;
};

inline SolarCoordinates solarCoordinates(Real daysSinceJ2000) {
  const Real t = daysSinceJ2000 / Real(36525);
  const Real l0 = meanSolarLongitude(t);
  const Real lambda = toRadians(apparentSolarLongitude(t, l0));
  const Real theta0 = meanSiderealTime(daysSinceJ2000, t);
  const Real epsilon0 = meanObliquityOfTheEcliptic(t);
#if defined(__AVR__)
  // shortcut: nutation terms (worth < ~2 seconds of time) are skipped on
  // AVR to save flash; restore the nutations() call below when the flash
  // budget allows. Native targets keep the full upstream computation.
  const Real epsilonApp = toRadians(epsilon0);
  const Real deltaPsi = Real(0);
  const Real deltaEpsilon = Real(0);
#else
  const Real lp = meanLunarLongitude(t);
  const Real omega = ascendingLunarNodeLongitude(t);
  Real deltaPsi;
  Real deltaEpsilon;
  nutations(l0, lp, omega, deltaPsi, deltaEpsilon);
  const Real epsilonApp = toRadians(epsilon0 + Real(0.00256) *
                          cos(toRadians(Real(125.04) -
                                             Real(1934.136) * t)));
#endif
  const Real sinLambda = sin(lambda);
  const Real cosLambda = cos(lambda);

  SolarCoordinates result;
  result.declination = toDegrees(
      asin((Real)clampToUnit(sin(epsilonApp) * sinLambda)));
  // Right ascension via atan() + quadrant fix instead of atan2().
  Real rightAscension =
      toDegrees(atan(cos(epsilonApp) * sinLambda / cosLambda));
  if (cosLambda < Real(0)) {
    rightAscension += Real(180);
  }
  if (rightAscension < Real(0)) {
    rightAscension += Real(360);
  }
  result.rightAscension = rightAscension;
  result.apparentSiderealTime =
      theta0 + deltaPsi * cos(toRadians(epsilon0 + deltaEpsilon));
  return result;
}

struct SolarTime {
  SolarCoordinates prev;
  SolarCoordinates today;
  SolarCoordinates next;
  Real approximateTransit;  // Day fraction in [0, 1).
};

inline Real approximateTransit(Real longitude, Real theta0, Real alpha2) {
  const Real value = (alpha2 - longitude - theta0) / Real(360);
  return value - Real(floorToInt32(value));
}

inline Real correctedTransitHours(Real m0, Real longitude, Real theta0,
                                  Real alpha2, Real alpha1, Real alpha3) {
  const Real theta = normalizeAngle(theta0 + Real(360.985647) * m0);
  const Real alpha =
      normalizeAngle(interpolateAngles(alpha2, alpha1, alpha3, m0));
  const Real hourAngle = closestAngle(theta + longitude - alpha);
  return (m0 + hourAngle / Real(-360)) * Real(24);
}

// Returns false when the acos argument is outside [-1, 1] (the sun never
// reaches the requested altitude, e.g. high-latitude twilight): callers
// then fall back to the high-latitude rule, as upstream does with NaN.
inline bool correctedHourAngleHours(Real m0, Real altitudeDegrees,
                                    const Coordinates& observer,
                                    bool afterTransit, Real theta0,
                                    Real alpha2, Real alpha1, Real alpha3,
                                    Real delta2, Real delta1, Real delta3,
                                    Real& resultHours) {
  const Real latitude = Real(observer.latitude);
  const Real sinLatitude = sin(toRadians(latitude));
  const Real cosLatitude = cos(toRadians(latitude));
  const Real cosDecl2 = cos(toRadians(delta2));
  const Real term2 = cosLatitude * cosDecl2;
  if (term2 == Real(0)) {
    return false;
  }
  const Real ratio = (sin(toRadians(altitudeDegrees)) -
                      sinLatitude * sin(toRadians(delta2))) /
                     term2;
  const Real epsilon = Real(0.000001);
  if (ratio > Real(1) + epsilon || ratio < Real(-1) - epsilon) {
    return false;
  }
  // acos(ratio) as 90 - asin(ratio): asin is already linked for the
  // declination/altitude computations, acos is not needed.
  const Real h0 = Real(90) - toDegrees(asin((Real)clampToUnit(ratio)));
  const Real m = afterTransit ? m0 + h0 / Real(360) : m0 - h0 / Real(360);
  const Real theta = normalizeAngle(theta0 + Real(360.985647) * m);
  const Real alpha =
      normalizeAngle(interpolateAngles(alpha2, alpha1, alpha3, m));
  const Real delta = interpolate(delta2, delta1, delta3, m);
  const Real hourAngle = theta + Real(observer.longitude) - alpha;
  const Real altitude = toDegrees(asin((Real)clampToUnit(
      sinLatitude * sin(toRadians(delta)) +
      cosLatitude * cos(toRadians(delta)) *
          cos(toRadians(hourAngle)))));
  const Real denominator = Real(360) * cos(toRadians(delta)) * cosLatitude *
                           sin(toRadians(hourAngle));
  if (denominator == Real(0)) {
    return false;
  }
  const Real deltaM = (altitude - altitudeDegrees) / denominator;
  resultHours = (m + deltaM) * Real(24);
  return resultHours == resultHours;  // Reject NaN.
}

inline bool hourAngleHours(const SolarTime& solar,
                           const Coordinates& observer,
                           Real angleDegrees, bool afterTransit,
                           Real& resultHours) {
  return correctedHourAngleHours(
      solar.approximateTransit, angleDegrees, observer, afterTransit,
      solar.today.apparentSiderealTime, solar.today.rightAscension,
      solar.prev.rightAscension, solar.next.rightAscension,
      solar.today.declination, solar.prev.declination,
      solar.next.declination, resultHours);
}

inline bool afternoonHours(const SolarTime& solar,
                           const Coordinates& observer, Madhab madhab,
                           Real& resultHours) {
  const Real shadow = madhab == ADHAN_HANAFI ? Real(2) : Real(1);
  Real tangent = Real(observer.latitude) - solar.today.declination;
  if (tangent < Real(0)) {
    tangent = -tangent;
  }
  const Real angle =
      toDegrees(atan(Real(1) / (shadow + tan(toRadians(tangent)))));
  return hourAngleHours(solar, observer, angle, true, resultHours);
}

// Seconds-of-day from fractional hours, truncated like upstream
// from_double(). Returns false for non-finite values.
inline bool secondsFromHours(Real hours, int32_t& resultSeconds) {
  if (!(hours == hours) || hours > Real(48) || hours < Real(-48)) {
    return false;
  }
  resultSeconds = floorToInt32(hours * Real(3600));
  return true;
}

inline int32_t roundToMinute(int32_t seconds) {
  const int32_t shifted = seconds + 30;
  const int32_t minutes =
      shifted >= 0 ? shifted / 60 : -((-shifted + 59) / 60);
  return minutes * 60;
}

// Gregorian -> JDN comes from islamictool (shared, see IslamicTool.h).

inline bool isLeapYear(int32_t year) {
  return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
}

inline int32_t dayOfYear(int32_t year, uint8_t month, uint8_t day) {
  static const uint16_t kDaysBeforeMonth[] = {0,   31,  59,  90,  120, 151,
                                              181, 212, 243, 273, 304, 334};
  int32_t result = kDaysBeforeMonth[month - 1] + day;
  if (month > 2 && isLeapYear(year)) {
    ++result;
  }
  return result;
}

}  // namespace detail

inline CalculationParameters parametersForMethod(CalculationMethod method) {
  CalculationParameters params;
  params.method = method;
  params.fajrAngle = 0;
  params.ishaAngle = 0;
  params.ishaIntervalMinutes = 0;
  params.madhab = ADHAN_SHAFI;
  params.highLatitudeRule = ADHAN_TWILIGHT_ANGLE;
  params.adjustments = PrayerAdjustments();
  params.maghribAngle = 0;
  params.imsakOffsetMinutes = 10;
  params.duhaAngle = 4.5f;

  switch (method) {
    case ADHAN_MUSLIM_WORLD_LEAGUE:
      params.fajrAngle = 18;
      params.ishaAngle = 17;
      break;
    case ADHAN_EGYPTIAN:  // 20/18 in the upstream C table and tests.
      params.fajrAngle = 20;
      params.ishaAngle = 18;
      break;
    case ADHAN_KARACHI:
      params.fajrAngle = 18;
      params.ishaAngle = 18;
      break;
    case ADHAN_UMM_AL_QURA:
      params.fajrAngle = 18.5f;
      params.ishaIntervalMinutes = 90;
      break;
    case ADHAN_GULF:
      params.fajrAngle = 19.5f;
      params.ishaIntervalMinutes = 90;
      break;
    case ADHAN_MOON_SIGHTING_COMMITTEE:
      params.fajrAngle = 18;
      params.ishaAngle = 18;
      break;
    case ADHAN_NORTH_AMERICA:
      params.fajrAngle = 15;
      params.ishaAngle = 15;
      break;
    case ADHAN_KUWAIT:
      params.fajrAngle = 18;
      params.ishaAngle = 17.5f;
      break;
    case ADHAN_QATAR:
      params.fajrAngle = 18;
      params.ishaIntervalMinutes = 90;
      break;
    case ADHAN_TEHRAN:  // Maghrib angle per PrayTimes (not sunset).
      params.fajrAngle = 17.7f;
      params.ishaAngle = 14;
      params.maghribAngle = 4.5f;
      break;
    case ADHAN_JAFARI:
      params.fajrAngle = 16;
      params.ishaAngle = 14;
      params.maghribAngle = 4;
      break;
    case ADHAN_SINGAPORE:
    case ADHAN_JAKIM:
    case ADHAN_INDONESIA:
      params.fajrAngle = 20;
      params.ishaAngle = 18;
      break;
    case ADHAN_FRANCE:
      params.fajrAngle = 12;
      params.ishaAngle = 12;
      break;
    case ADHAN_TURKEY:
    case ADHAN_ALGERIA:
      params.fajrAngle = 18;
      params.ishaAngle = 17;
      break;
    case ADHAN_RUSSIA:
      params.fajrAngle = 16;
      params.ishaAngle = 15;
      break;
    case ADHAN_DUBAI:
      params.fajrAngle = 18.2f;
      params.ishaAngle = 18.2f;
      break;
    case ADHAN_TUNISIA:
    case ADHAN_JORDAN:
      params.fajrAngle = 18;
      params.ishaAngle = 18;
      break;
    case ADHAN_MOROCCO:
      params.fajrAngle = 19;
      params.ishaAngle = 17;
      break;
    case ADHAN_PORTUGAL:
      params.fajrAngle = 18;
      params.ishaIntervalMinutes = 77;
      break;
    case ADHAN_OTHER:
    default:
      params.method = ADHAN_OTHER;
      break;
  }
  return params;
}

inline CalculationParameters customParameters(float fajrAngle,
                                              float ishaAngle) {
  CalculationParameters params = parametersForMethod(ADHAN_OTHER);
  params.fajrAngle = fajrAngle;
  params.ishaAngle = ishaAngle;
  return params;
}

inline CalculationParameters customParametersWithInterval(
    float fajrAngle, int16_t ishaIntervalMinutes) {
  CalculationParameters params = parametersForMethod(ADHAN_OTHER);
  params.fajrAngle = fajrAngle;
  params.ishaIntervalMinutes = ishaIntervalMinutes;
  return params;
}

inline int32_t daysSinceSolstice(int32_t dayOfYearValue, int32_t year,
                                 float latitude) {
  const bool leap = detail::isLeapYear(year);
  const int32_t daysInYear = leap ? 366 : 365;
  if (latitude >= 0) {
    int32_t result = dayOfYearValue + 10;
    if (result >= daysInYear) {
      result -= daysInYear;
    }
    return result;
  }
  int32_t result = dayOfYearValue - (leap ? 173 : 172);
  if (result < 0) {
    result += daysInYear;
  }
  return result;
}

namespace detail {

inline int32_t seasonAdjustedMorningTwilight(float latitude,
                                             int32_t dayOfYearValue,
                                             int32_t year,
                                             int32_t sunriseSeconds) {
  const Real lat = latitude < 0 ? -Real(latitude) : Real(latitude);
  const Real a = Real(75) + (Real(28.65) / Real(55)) * lat;
  const Real b = Real(75) + (Real(19.44) / Real(55)) * lat;
  const Real c = Real(75) + (Real(32.74) / Real(55)) * lat;
  const Real d = Real(75) + (Real(48.10) / Real(55)) * lat;
  const int32_t dyy = daysSinceSolstice(dayOfYearValue, year, latitude);
  Real adjustment;
  if (dyy < 91) {
    adjustment = a + (b - a) / Real(91) * Real(dyy);
  } else if (dyy < 137) {
    adjustment = b + (c - b) / Real(46) * Real(dyy - 91);
  } else if (dyy < 183) {
    adjustment = c + (d - c) / Real(46) * Real(dyy - 137);
  } else if (dyy < 229) {
    adjustment = d + (c - d) / Real(46) * Real(dyy - 183);
  } else if (dyy < 275) {
    adjustment = c + (b - c) / Real(46) * Real(dyy - 229);
  } else {
    adjustment = b + (a - b) / Real(91) * Real(dyy - 275);
  }
  const int32_t adjustmentSeconds =
      floorToInt32(adjustment * Real(60) + Real(0.5));
  return sunriseSeconds - adjustmentSeconds;
}

inline int32_t seasonAdjustedEveningTwilight(float latitude,
                                             int32_t dayOfYearValue,
                                             int32_t year,
                                             int32_t sunsetSeconds) {
  const Real lat = latitude < 0 ? -Real(latitude) : Real(latitude);
  const Real a = Real(75) + (Real(25.60) / Real(55)) * lat;
  const Real b = Real(75) + (Real(2.050) / Real(55)) * lat;
  const Real c = Real(75) - (Real(9.210) / Real(55)) * lat;
  const Real d = Real(75) + (Real(6.140) / Real(55)) * lat;
  const int32_t dyy = daysSinceSolstice(dayOfYearValue, year, latitude);
  Real adjustment;
  if (dyy < 91) {
    adjustment = a + (b - a) / Real(91) * Real(dyy);
  } else if (dyy < 137) {
    adjustment = b + (c - b) / Real(46) * Real(dyy - 91);
  } else if (dyy < 183) {
    adjustment = c + (d - c) / Real(46) * Real(dyy - 137);
  } else if (dyy < 229) {
    adjustment = d + (c - d) / Real(46) * Real(dyy - 183);
  } else if (dyy < 275) {
    adjustment = c + (b - c) / Real(46) * Real(dyy - 229);
  } else {
    adjustment = b + (a - b) / Real(91) * Real(dyy - 275);
  }
  const int32_t adjustmentSeconds =
      floorToInt32(adjustment * Real(60) + Real(0.5));
  return sunsetSeconds + adjustmentSeconds;
}

}  // namespace detail

// Prayer times for one local calendar date. timezoneOffsetMinutes is the
// local offset from UTC in minutes (e.g. 420 for WIB, -240 for EDT);
// DST, where applicable, is the caller's responsibility, as upstream
// delegates it to the system timezone. Supported Gregorian years are
// 1600..2400. Returns STATUS_OUT_OF_RANGE when the sun times cannot be
// computed for the date/location (e.g. polar day/night), mirroring
// upstream returning all-zero times in that case.
inline Status createPrayerTimes(const GregorianDate& date,
                                const Coordinates& coordinates,
                                const CalculationParameters& params,
                                int32_t timezoneOffsetMinutes,
                                PrayerTimes& result) {
  result = PrayerTimes();
  if (!isGregorianDateValid(date) || date.year < 1600 || date.year > 2400) {
    return STATUS_INVALID_DATE;
  }
  const float latitude = coordinates.latitude;
  const float longitude = coordinates.longitude;
  if (!(latitude >= -90 && latitude <= 90) ||
      !(longitude >= -180 && longitude <= 180) ||
      timezoneOffsetMinutes < -840 || timezoneOffsetMinutes > 840) {
    return STATUS_INVALID_DATE;
  }
  if (!(params.maghribAngle >= 0 && params.maghribAngle <= 90) ||
      !(params.duhaAngle >= 0 && params.duhaAngle <= 90) ||
      params.imsakOffsetMinutes < 0) {
    return STATUS_INVALID_DATE;
  }

  const int32_t jdn = gregorianToJdn(date);
  const detail::Real days = detail::Real(jdn - 2451545) - detail::Real(0.5);

  detail::SolarTime solar;
  solar.prev = detail::solarCoordinates(days - 1);
  solar.today = detail::solarCoordinates(days);
  solar.next = detail::solarCoordinates(days + 1);
  solar.approximateTransit = detail::approximateTransit(
      detail::Real(longitude), solar.today.apparentSiderealTime,
      solar.today.rightAscension);

  const detail::Real transitHours = detail::correctedTransitHours(
      solar.approximateTransit, detail::Real(longitude),
      solar.today.apparentSiderealTime, solar.today.rightAscension,
      solar.prev.rightAscension, solar.next.rightAscension);

  const detail::Real solarAltitude = detail::Real(-50) / detail::Real(60);
  detail::Real sunriseHours = 0;
  detail::Real sunsetHours = 0;
  const bool sunriseOk = detail::correctedHourAngleHours(
      solar.approximateTransit, solarAltitude, coordinates, false,
      solar.today.apparentSiderealTime, solar.today.rightAscension,
      solar.prev.rightAscension, solar.next.rightAscension,
      solar.today.declination, solar.prev.declination,
      solar.next.declination, sunriseHours);
  const bool sunsetOk = detail::correctedHourAngleHours(
      solar.approximateTransit, solarAltitude, coordinates, true,
      solar.today.apparentSiderealTime, solar.today.rightAscension,
      solar.prev.rightAscension, solar.next.rightAscension,
      solar.today.declination, solar.prev.declination,
      solar.next.declination, sunsetHours);

  int32_t transitSeconds = 0;
  int32_t sunriseSeconds = 0;
  int32_t sunsetSeconds = 0;
  if (!sunriseOk || !sunsetOk ||
      !detail::secondsFromHours(transitHours, transitSeconds) ||
      !detail::secondsFromHours(sunriseHours, sunriseSeconds) ||
      !detail::secondsFromHours(sunsetHours, sunsetSeconds)) {
    return STATUS_OUT_OF_RANGE;
  }

  // Maghrib is sunset unless a method (Tehran/Jafari) defines it by a sun
  // depression angle below sunset; night length below keeps using sunset.
  int32_t maghribSeconds = sunsetSeconds;
  if (params.maghribAngle > 0) {
    detail::Real maghribHours = 0;
    if (!detail::hourAngleHours(solar, coordinates,
                                -detail::Real(params.maghribAngle), true,
                                maghribHours) ||
        !detail::secondsFromHours(maghribHours, maghribSeconds)) {
      return STATUS_OUT_OF_RANGE;
    }
  }

  detail::Real asrHours = 0;
  int32_t asrSeconds = 0;
  if (!detail::afternoonHours(solar, coordinates, params.madhab, asrHours) ||
      !detail::secondsFromHours(asrHours, asrSeconds)) {
    return STATUS_OUT_OF_RANGE;
  }

  // Duha: sun at duhaAngle above the horizon in the morning. Unreachable
  // altitude (e.g. high-latitude winter) falls back to sunrise rather than
  // failing the whole day; duhaAngle <= 0 disables it the same way.
  int32_t duhaSeconds = sunriseSeconds;
  if (params.duhaAngle > 0) {
    detail::Real duhaHours = 0;
    int32_t duhaTmp = 0;
    if (detail::hourAngleHours(solar, coordinates,
                               detail::Real(params.duhaAngle), false,
                               duhaHours) &&
        detail::secondsFromHours(duhaHours, duhaTmp)) {
      duhaSeconds = duhaTmp;
    }
  }

  const int32_t nightSeconds = sunriseSeconds + 86400 - sunsetSeconds;
  const bool moonSighting = params.method == ADHAN_MOON_SIGHTING_COMMITTEE;
  const int32_t dayOfYearValue =
      detail::dayOfYear(date.year, date.month, date.day);

  // Fajr, with the high-latitude safe value as fallback.
  detail::Real fajrHours = 0;
  bool fajrValid = detail::hourAngleHours(solar, coordinates,
                                          -detail::Real(params.fajrAngle),
                                          false, fajrHours);
  int32_t fajrSeconds = 0;
  if (fajrValid) {
    fajrValid = detail::secondsFromHours(fajrHours, fajrSeconds);
  }
  if (moonSighting && latitude >= 55) {
    fajrSeconds = sunriseSeconds - nightSeconds / 7;
    fajrValid = true;
  }
  const bool noFajrFallback = !moonSighting &&
                              params.highLatitudeRule == ADHAN_NONE;
  if (!fajrValid && noFajrFallback) {
    return STATUS_OUT_OF_RANGE;
  }
  int32_t safeFajrSeconds;
  if (moonSighting) {
    safeFajrSeconds = detail::seasonAdjustedMorningTwilight(
        latitude, dayOfYearValue, date.year, sunriseSeconds);
  } else {
    detail::Real portion;
    switch (params.highLatitudeRule) {
      case ADHAN_MIDDLE_OF_THE_NIGHT:
        portion = detail::Real(0.5);
        break;
      case ADHAN_SEVENTH_OF_THE_NIGHT:
        portion = detail::Real(1) / detail::Real(7);
        break;
      case ADHAN_TWILIGHT_ANGLE:
      default:
        portion = detail::Real(params.fajrAngle) / detail::Real(60);
        break;
    }
    safeFajrSeconds =
        sunriseSeconds - (int32_t)(portion * detail::Real(nightSeconds));
  }
  if (!noFajrFallback &&
      (!fajrValid || safeFajrSeconds > fajrSeconds)) {
    fajrSeconds = safeFajrSeconds;
  }

  // Isha: fixed interval after Maghrib, or sun-angle with safe fallback.
  int32_t ishaSeconds = 0;
  if (params.ishaIntervalMinutes > 0) {
    ishaSeconds = maghribSeconds +
                  (int32_t)params.ishaIntervalMinutes * 60;
  } else {
    detail::Real ishaHours = 0;
    bool ishaValid = detail::hourAngleHours(solar, coordinates,
                                            -detail::Real(params.ishaAngle),
                                            true, ishaHours);
    if (ishaValid) {
      ishaValid = detail::secondsFromHours(ishaHours, ishaSeconds);
    }
    if (moonSighting && latitude >= 55) {
      ishaSeconds = sunsetSeconds + nightSeconds / 7;
      ishaValid = true;
    }
    const bool noIshaFallback = !moonSighting &&
                                params.highLatitudeRule == ADHAN_NONE;
    if (!ishaValid && noIshaFallback) {
      return STATUS_OUT_OF_RANGE;
    }
    int32_t safeIshaSeconds;
    if (moonSighting) {
      safeIshaSeconds = detail::seasonAdjustedEveningTwilight(
          latitude, dayOfYearValue, date.year, sunsetSeconds);
    } else {
      detail::Real portion;
      switch (params.highLatitudeRule) {
        case ADHAN_MIDDLE_OF_THE_NIGHT:
          portion = detail::Real(0.5);
          break;
        case ADHAN_SEVENTH_OF_THE_NIGHT:
          portion = detail::Real(1) / detail::Real(7);
          break;
        case ADHAN_TWILIGHT_ANGLE:
        default:
          portion = detail::Real(params.ishaAngle) / detail::Real(60);
          break;
      }
      safeIshaSeconds =
          sunsetSeconds + (int32_t)(portion * detail::Real(nightSeconds));
    }
    if (!noIshaFallback &&
        (!ishaValid || safeIshaSeconds < ishaSeconds)) {
      ishaSeconds = safeIshaSeconds;
    }
  }

  const int32_t dhuhrOffsetMinutes = moonSighting ? 5
      : (params.method == ADHAN_UMM_AL_QURA || params.method == ADHAN_GULF ||
             params.method == ADHAN_QATAR
         ? 0
         : 1);
  const int32_t maghribOffsetMinutes = moonSighting ? 3 : 0;

  const int32_t tzSeconds = timezoneOffsetMinutes * 60;
  result.fajr = detail::roundToMinute(
      fajrSeconds + ((int32_t)params.adjustments.fajr) * 60 + tzSeconds);
  result.sunrise = detail::roundToMinute(
      sunriseSeconds + ((int32_t)params.adjustments.sunrise) * 60 +
      tzSeconds);
  result.dhuhr = detail::roundToMinute(
      transitSeconds +
      ((int32_t)params.adjustments.dhuhr + dhuhrOffsetMinutes) * 60 +
      tzSeconds);
  result.asr = detail::roundToMinute(
      asrSeconds + ((int32_t)params.adjustments.asr) * 60 + tzSeconds);
  result.maghrib = detail::roundToMinute(
      maghribSeconds +
      ((int32_t)params.adjustments.maghrib + maghribOffsetMinutes) * 60 +
      tzSeconds);
  result.isha = detail::roundToMinute(
      ishaSeconds + ((int32_t)params.adjustments.isha) * 60 + tzSeconds);
  // Imsak follows the Fajr adjustment; Duha follows the Sunrise adjustment.
  result.imsak = detail::roundToMinute(
      fajrSeconds + ((int32_t)params.adjustments.fajr) * 60 + tzSeconds -
      (int32_t)params.imsakOffsetMinutes * 60);
  result.duha = detail::roundToMinute(
      duhaSeconds + ((int32_t)params.adjustments.sunrise) * 60 + tzSeconds);
  return STATUS_OK;
}

inline int32_t timeForPrayer(const PrayerTimes& times, Prayer prayer) {
  switch (prayer) {
    case PRAYER_FAJR:
      return times.fajr;
    case PRAYER_SUNRISE:
      return times.sunrise;
    case PRAYER_DHUHR:
      return times.dhuhr;
    case PRAYER_ASR:
      return times.asr;
    case PRAYER_MAGHRIB:
      return times.maghrib;
    case PRAYER_ISHA:
      return times.isha;
    case PRAYER_IMSAK:
      return times.imsak;
    case PRAYER_DUHA:
      return times.duha;
    case PRAYER_NONE:
    default:
      return -1;
  }
}

inline Prayer currentPrayer(const PrayerTimes& times,
                            int32_t secondsOfDay) {
  if (secondsOfDay < 0 || secondsOfDay >= 86400) {
    return PRAYER_NONE;
  }
  if (secondsOfDay >= times.isha) {
    return PRAYER_ISHA;
  }
  if (secondsOfDay >= times.maghrib) {
    return PRAYER_MAGHRIB;
  }
  if (secondsOfDay >= times.asr) {
    return PRAYER_ASR;
  }
  if (secondsOfDay >= times.dhuhr) {
    return PRAYER_DHUHR;
  }
  if (secondsOfDay >= times.sunrise) {
    return PRAYER_SUNRISE;
  }
  if (secondsOfDay >= times.fajr) {
    return PRAYER_FAJR;
  }
  return PRAYER_NONE;
}

inline Prayer nextPrayer(const PrayerTimes& times, int32_t secondsOfDay) {
  if (secondsOfDay < 0 || secondsOfDay >= 86400) {
    return PRAYER_NONE;
  }
  if (secondsOfDay >= times.isha) {
    return PRAYER_NONE;
  }
  if (secondsOfDay >= times.maghrib) {
    return PRAYER_ISHA;
  }
  if (secondsOfDay >= times.asr) {
    return PRAYER_MAGHRIB;
  }
  if (secondsOfDay >= times.dhuhr) {
    return PRAYER_ASR;
  }
  if (secondsOfDay >= times.sunrise) {
    return PRAYER_DHUHR;
  }
  if (secondsOfDay >= times.fajr) {
    return PRAYER_SUNRISE;
  }
  return PRAYER_FAJR;
}

// Imsak and Duha are returned by timeForPrayer() but intentionally not part
// of currentPrayer()/nextPrayer(): those keep the six upstream events
// (Fajr..Isha) so existing behaviour is unchanged.

// Beyond the Arctic/Antarctic circles twilight may not occur at all; the
// high-latitude rules below only provide a fallback for Fajr/Isha.
inline bool isHighLatitude(float latitude) {
  return latitude > 66.5f || latitude < -66.5f;
}

inline HighLatitudeRule recommendedHighLatitudeRule(float latitude) {
  return isHighLatitude(latitude) ? ADHAN_MIDDLE_OF_THE_NIGHT
                                  : ADHAN_TWILIGHT_ANGLE;
}

// Convenience wrapper for the DST case of the explicit-offset API:
// standard offset plus the DST delta (typically 0 or +60), validated by
// createPrayerTimes() like any other offset.
inline Status createPrayerTimesWithDstOffset(
    const GregorianDate& date, const Coordinates& coordinates,
    const CalculationParameters& params, int32_t standardOffsetMinutes,
    int32_t dstOffsetMinutes, PrayerTimes& result) {
  // Validate before summing so extreme inputs cannot overflow int32_t.
  if (standardOffsetMinutes < -840 || standardOffsetMinutes > 840 ||
      dstOffsetMinutes < -840 || dstOffsetMinutes > 840) {
    return STATUS_INVALID_DATE;
  }
  return createPrayerTimes(date, coordinates, params,
                           standardOffsetMinutes + dstOffsetMinutes, result);
}

// Format seconds-of-day (wrapped modulo 86400) without Arduino String or
// snprintf: "HH:MM" for 24-hour, "h:MM AM/PM" for 12-hour. The buffer must
// hold at least 6 chars (24-hour) or 9 chars (12-hour) including the NUL;
// too-small buffers yield an empty string.
inline void formatTimeOfDay(int32_t seconds, bool twelveHour, char* buffer,
                            uint8_t bufferLength) {
  if (buffer == 0 || bufferLength == 0) return;
  buffer[0] = '\0';
  int32_t s = seconds % 86400;
  if (s < 0) s += 86400;
  int32_t hour = s / 3600;
  int32_t minute = (s % 3600) / 60;
  if (twelveHour) {
    if (bufferLength < 9) return;
    bool pm = hour >= 12;
    int32_t h12 = hour % 12;
    if (h12 == 0) h12 = 12;
    uint8_t pos = 0;
    if (h12 >= 10) buffer[pos++] = (char)('0' + h12 / 10);
    buffer[pos++] = (char)('0' + h12 % 10);
    buffer[pos++] = ':';
    buffer[pos++] = (char)('0' + minute / 10);
    buffer[pos++] = (char)('0' + minute % 10);
    buffer[pos++] = ' ';
    buffer[pos++] = pm ? 'P' : 'A';
    buffer[pos++] = 'M';
    buffer[pos] = '\0';
  } else {
    if (bufferLength < 6) return;
    buffer[0] = (char)('0' + hour / 10);
    buffer[1] = (char)('0' + hour % 10);
    buffer[2] = ':';
    buffer[3] = (char)('0' + minute / 10);
    buffer[4] = (char)('0' + minute % 10);
    buffer[5] = '\0';
  }
}

}  // namespace adhan
}  // namespace islamictool

#endif  // ISLAMICTOOL_HAS_ADHAN

#endif  // ISLAMICTOOL_ADHAN_CALENDAR_H
