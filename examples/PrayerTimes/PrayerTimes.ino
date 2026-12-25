// Prayer times (jadwal sholat) example (Uno / ESP32 / ESP8266).
// Author: Andri Setianabrata. Based on Adhan by Batoul Apps (MIT).
// See README "Credits and authorship".
//
// The Adhan module is opt-in: define ADHAN_CALENDAR before including
// <AdhanCalendar.h>. Without the define the header is empty and this
// sketch would not compile its prayer-time calls. With PlatformIO you
// can also pass -DADHAN_CALENDAR=1 via build_flags (see
// platformio-adhan.ini).

#define ADHAN_CALENDAR 1

#include <IslamicTool.h>
#include <AdhanCalendar.h>

using namespace islamictool;
using namespace islamictool::adhan;

void printTime(const char* label, int32_t seconds) {
  // Prayer seconds are relative to local midnight and can fall outside
  // [0, 86400) when the timezone offset moves them across midnight;
  // wrap for clock display.
  int32_t wrapped = seconds % 86400;
  if (wrapped < 0) {
    wrapped += 86400;
  }
  Serial.print(label);
  Serial.print(": ");
  if (wrapped / 3600 < 10) {
    Serial.print('0');
  }
  Serial.print(wrapped / 3600);
  Serial.print(':');
  int32_t minutes = (wrapped % 3600) / 60;
  if (minutes < 10) {
    Serial.print('0');
  }
  Serial.print(minutes);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Jakarta, Indonesia. Replace with your RTC/GPS date and coordinates.
  Coordinates jakarta = {-6.2088f, 106.8456f};
  GregorianDate today = {2026, 12, 7};

  // Custom angles commonly used in Indonesia (Fajr 20, Isha 18), Shafi
  // madhab (the default), WIB timezone offset UTC+7 = 420 minutes.
  CalculationParameters params = customParameters(20, 18);

  PrayerTimes times;
  if (createPrayerTimes(today, jakarta, params, 420, times) == STATUS_OK) {
    printTime("Fajr   ", times.fajr);
    printTime("Sunrise", times.sunrise);
    printTime("Dhuhr  ", times.dhuhr);
    printTime("Asr    ", times.asr);
    printTime("Maghrib", times.maghrib);
    printTime("Isha   ", times.isha);

    // Prayer in effect at 12:00 local time (43200 seconds; note 12 * 3600
    // would overflow AVR's 16-bit int).
    Prayer current = currentPrayer(times, 12L * 3600L);
    Serial.print("At 12:00 current prayer index: ");
    Serial.println((int)current);
  } else {
    Serial.println("Prayer times: could not be computed for this date/location");
  }
}

void loop() {}
