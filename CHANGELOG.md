# Changelog

All notable changes to this library are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/).

## [Unreleased]

## [2.3.0] - 2026-12-26

### Added

- Adhan module: PrayTimes-style calculation presets appended without
  renumbering existing methods — Tehran and Jafari (with a real Maghrib
  sun-depression angle via the new `CalculationParameters.maghribAngle`),
  Singapore, France, Turkey, Russia, Dubai, JAKIM, Tunisia, Algeria,
  Indonesia, Morocco, Portugal and Jordan — plus `ADHAN_ISNA` and
  `ADHAN_MAKKAH` aliases.
- `PrayerTimes.imsak` and `PrayerTimes.duha` outputs with
  `imsakOffsetMinutes` (default 10) and `duhaAngle` (default 4.5°,
  sunrise fallback) parameters, `PRAYER_IMSAK`/`PRAYER_DUHA` for
  `timeForPrayer()`, the `ADHAN_NONE` high-latitude rule (no safe
  fallback), and helpers `isHighLatitude()`,
  `recommendedHighLatitudeRule()`, `createPrayerTimesWithDstOffset()` and
  `formatTimeOfDay()`. The web backend/UI expose the new methods and the
  Imsak/Duha rows. Existing method parameters and upstream vectors are
  unchanged (native suite: 130 checks, 0 failures).
- README (EN/ID) honest-differences section: how results can differ from
  reference schedules and upstream modules, and the mitigations. The web
  demo (`web/`, excluded from the package) carries the same note.

### Fixed

- `createPrayerTimesWithDstOffset()` guarded against int32 overflow when
  applying the DST offset; AVR size measurements refreshed.

## [2.2.0] - 2026-12-26

### Added

- Web demo in `web/`: prayer-times and multi-calendar (Gregorian/Hijri/
  Javanese) page driven by a small C++ backend that calls this library
  as-is. Not part of the Arduino/PlatformIO package (excluded in
  `library.json`). Default location Balikpapan, Indonesia (WITA).

### Changed

- Library descriptions and tags no longer describe IslamicTool as
  Hijri-only: `library.json` description/keywords, `library.properties`
  sentence/paragraph, the README tagline/introduction/features/calendar
  table, and the GitHub repository description/topics now also cover the
  Javanese calendar, Adhan prayer times and the web demo. README gains a
  repository-structure section. No `src/` code or API changes.

## [2.1.0] - 2026-12-25

### Changed

- AVR flash optimizations (full three-module example: 15022 → 13748 bytes
  on ATmega328P): JDN conversions deduplicated into shared
  `gregorianToJdn()`/`jdnToGregorian()` in the core module (new public
  API that the Javanese/Adhan modules now call instead of carrying inline
  copies); Adhan right ascension via `atan()` instead of `atan2()` and
  hour angle via `asin()` instead of `acos()` (dropping `atan2`/`acos`
  from the link), trig identities for sin(2x)/sin(3x) and combined
  nutation terms; on AVR only, the nutation and aberration terms
  (worth < ~2 seconds of time) are skipped, marked with `shortcut:`
  comments. Native results are unchanged.
- Examples simplified to straight-line sketches with named variables
  (plus a new `FullExample` combining all three modules).

## [2.0.0] - 2026-12-25

### Changed (breaking rename)

- **Library renamed from GoHijri to IslamicTool.** Header
  `GoHijri.h` → `IslamicTool.h`, namespace `gohijri` → `islamictool`,
  macros `GOHIJRI_*` → `ISLAMICTOOL_*`, Arduino/Pio library name
  `GoHijri` → `IslamicTool`, repository renamed accordingly.
  Deprecated aliases kept for the macro switches:
  `ISLAMICTOOL_NO_UMMALQURA`/`ISLAMICTOOL_NO_NAMES` still work, as do the
  `GOHIJRI_HAS_JAVANESE`/`GOHIJRI_HAS_ADHAN` status macros.

### Fixed

- **AVR RAM overflow.** `UmmAlQuraData.h` defined `PROGMEM` as empty when
  included before `<avr/pgmspace.h>`, so the 3482-byte Umm al-Qura table was
  copied into RAM on AVR (Uno reported 3510 of 2048 RAM bytes used). The
  platform pgmspace header is now included first, in both the data header
  and `IslamicTool.cpp`.

### Changed

- Authorship updated: Andri Setianabrata is now the sole listed author and
  maintainer in `library.json`/`library.properties`, the README header, and
  the `LICENSE` copyright line. The original owners of each reused codebase
  remain credited in `LICENSE`, the README Credits, and the top of each
  module: Radhi Fadlillah (go-hijri), KalenderJawa.Dev (pustaka Jawa), and
  Batoul Apps (Adhan).
- Umm al-Qura table packed at 1 bit per lunation (29/30 days) plus a small
  exception entry for the one 28-day lunation: 218 bytes instead of 3482.
  `tools/generate_umm_al_qura_table.py` emits the packed form and verifies
  the reconstruction inputs.
- `isLeapYear()` uses one 32-bit mask per pattern instead of four 11-case
  switches; `daysInGregorianMonth()` computes the 31/30 pattern instead of
  a RAM table.
- Month/weekday names are packed `PROGMEM` strings on AVR, copied into a
  shared 14-byte buffer on return (AVR cannot dereference flash as RAM, so
  the previous build returned flash pointers as `const char*`).
- Optional build switches `ISLAMICTOOL_NO_UMMALQURA` and `ISLAMICTOOL_NO_NAMES`
  drop the Umm al-Qura functions/table and the name functions for very
  small boards.

### Added

- Optional Javanese calendar module (`src/JavaneseCalendar.h`), a rewritten
  and optimized C++ port of
  [pustaka-javanese-calendar](https://github.com/Andrisetianabrata/pustaka-javanese-calendar)
  (MIT). It is header-only and opt-in: define `JAVANESE_CALENDAR` (1 or
  true) before including it, otherwise the header is empty. Covers
  1867–2106 Jawa (Asapon/Anenhing kurup, windu years, month-start
  dinten/pasaran formulas packed into 96 bytes, per-day neptu/bobot) plus
  Gregorian ↔ Javanese conversion derived from the per-kurup day count,
  including the one-day kurup correction at 1987 AJ (30 Dulkijah 1986 AJ
  is skipped). Regenerate the table with
  `tools/generate_javanese_table.py`.
- `examples/JavaneseDate` and a `platformio-javanese.ini` project, an
  `attiny85-javanese` env in `platformio-tiny.ini`, and native tests
  (`test/native/test_javanese.cpp`): upstream vectors, all month starts
  cross-checked against the day count, and an exhaustive Gregorian
  round trip over 1867–2106.
- Optional Adhan prayer-times module (`src/AdhanCalendar.h`), a rewritten
  and optimized C++ port of the C calculations in
  [radcheb/Adhan](https://github.com/radcheb/Adhan/tree/master/C/adhan)
  (MIT). Opt-in and header-only via `ADHAN_CALENDAR` (or `ADHAN`), value
  1/true. No `time_t`/`mktime`/`localtime`: callers pass a Gregorian date,
  coordinates and a timezone offset in minutes, and get seconds relative
  to local midnight. All upstream calculation methods, madhab,
  high-latitude rules and adjustments are preserved (including the
  upstream Egyptian 20/18 angles); `float` math on AVR, `double`
  elsewhere. Native tests reproduce the upstream vectors to the minute.
- `examples/PrayerTimes` and a `platformio-adhan.ini` project.
- `examples/ATtinyMinimal`: no-Serial example for ATtiny85/84 that blinks
  the conversion result on the LED.
- `platformio.ini` (Uno/Nano/ESP, `ConvertDate`) and
  `platformio-tiny.ini` (ATtiny85/84, `ATtinyMinimal`, plus an
  arithmetic-only `attiny85-arith` env) for PlatformIO development, and a
  GitHub Actions job building them.

Measured (PlatformIO, `-Os`): Uno `ConvertDate` 5564 B flash / 378 B RAM
(was 7280 B flash / 3510 B RAM, i.e. over the 2 KB RAM limit); ATtiny85
`ATtinyMinimal` 2402 B flash / 15 B RAM; ATtiny85 arithmetic-only 826 B
flash / 9 B RAM. Conversion results are unchanged (native suite: 7 136 272
checks, 0 failures).

## [1.0.1] - 2026-12-07

Packaging only, no code change.

### Changed

- `library.json` puts Andrisetianabrata first in `authors`. The PlatformIO
  Registry shows "by" from the first entry, so 1.0.0 was credited to Radhi
  Fadlillah even though he wrote the original Go package. He stays second and
  the README, `LICENSE`, and `library.properties` still credit him.
- Added `headers` to `library.json` so the registry lists `GoHijri.h`.
- README documents the PlatformIO Registry install and drops the "once the
  registry entry is merged" wording.

## [1.0.0] - 2026-12-07

First public release of the C++ / Arduino port.

### Added

- Gregorian to arithmetic Hijri conversion with the four 30-year leap-year
  patterns of the Go package (`LEAP_YEARS_DEFAULT`, `LEAP_YEARS_BASE15`,
  `LEAP_YEARS_FATTIMID`, `LEAP_YEARS_HABASH_AL_HASIB`).
- Gregorian to Umm al-Qura conversion for 14 March 1937 through
  16 November 2077, plus the reverse conversions.
- Date validation, status codes, Hijri month names, and weekday names.
- Umm al-Qura lunation table generated from the upstream Go source, stored as
  `uint16_t` offsets (about 3.5 KB) in `PROGMEM` on AVR and ESP8266.
- Example sketch `examples/ConvertDate`.
- Native test harness with the CSV data sets from the Go repository.

### Fixed

Compared with the Go implementation:

- `weekday` is returned with the `struct tm` convention (0 = Sunday) instead of
  a 1-based value cast to the weekday type, which shifted every weekday by one
  day.
- The date one day before 1 Muharram 1 H is rejected instead of being returned
  as Hijri year 0.
- Year 30 of the `LEAP_YEARS_HABASH_AL_HASIB` cycle is treated as leap. In the
  Go code the `case 30` was unreachable after `year % 30`.
