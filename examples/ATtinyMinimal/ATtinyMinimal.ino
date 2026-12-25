// Author: Andri Setianabrata.
// Minimal example for ATtiny85/ATtiny84-class boards:
// no Serial (ATtiny85 has no hardware UART) and no month/weekday names,
// so the sketch stays small enough for 8 KB flash / 512 B RAM. The
// conversion result is shown by blinking the LED: once per Hijri month,
// then once per weekday (Sunday = 1 blink ... Saturday = 7 blinks).

#include <IslamicTool.h>
// Optional Javanese module: empty unless JAVANESE_CALENDAR is defined
// (e.g. PlatformIO build_flags = -DJAVANESE_CALENDAR=1, see the
// attiny85-javanese env in platformio-tiny.ini).
#include <JavaneseCalendar.h>

using namespace islamictool;

#ifndef LED_BUILTIN
#define LED_BUILTIN 1  // PB1 on most ATtiny85/84 boards
#endif

void blink(uint8_t count) {
  for (uint8_t i = 0; i < count; ++i) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(150);
    digitalWrite(LED_BUILTIN, LOW);
    delay(150);
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);

  // Replace this with a date from an RTC or another sensor.
  GregorianDate today = {2026, 12, 7};

  HijriDate hijri;
  if (createHijriDate(today, hijri) == STATUS_OK) {
    blink(hijri.month);  // e.g. 6 blinks for June (Jumadil Akhir)
  }

#ifndef ISLAMICTOOL_NO_UMMALQURA
  delay(1000);

  UmmAlQuraDate ummAlQura;
  if (createUmmAlQuraDate(today, ummAlQura) == STATUS_OK) {
    blink((uint8_t)(ummAlQura.weekday + 1));
  }
#endif  // ISLAMICTOOL_NO_UMMALQURA

#if ISLAMICTOOL_HAS_JAVANESE
  delay(1000);

  islamictool::javanese::JavaneseDate javanese;
  if (islamictool::javanese::createJavaneseDate(today, javanese) == STATUS_OK) {
    blink(javanese.month);  // e.g. 6 blinks for Jumadilakir
  }
#endif  // ISLAMICTOOL_HAS_JAVANESE
}

void loop() {}
