// Prayer times (jadwal sholat) example.
// Author: Andri Setianabrata. Based on Adhan by Batoul Apps (MIT).

#define ADHAN_CALENDAR 1  // Enable the Adhan module (opt-in).
#include <AdhanCalendar.h>

using namespace islamictool;
using namespace islamictool::adhan;

// Print seconds-from-midnight as HH:MM.
void printTime(const char* label, int32_t seconds) {
  const int32_t s = ((seconds % 86400) + 86400) % 86400;
  const int32_t hours = s / 3600;
  const int32_t minutes = (s % 3600) / 60;

  Serial.print(label);
  Serial.print(": ");
  if (hours < 10) Serial.print('0');
  Serial.print(hours);
  Serial.print(':');
  if (minutes < 10) Serial.print('0');
  Serial.println(minutes);
}

void setup() {
  Serial.begin(115200);
  delay(200);

  GregorianDate today = {2026, 12, 7};
  Coordinates jakarta = {-6.2088f, 106.8456f};
  // Fajr angle 20 degrees, Isha angle 18 degrees.
  CalculationParameters params = customParameters(20, 18);

  PrayerTimes times;
  // Timezone offset: WIB is UTC+7, i.e. 420 minutes.
  if (createPrayerTimes(today, jakarta, params, 420, times) == STATUS_OK) {
    printTime("Imsak", times.imsak);
    printTime("Fajr", times.fajr);
    printTime("Sunrise", times.sunrise);
    printTime("Duha", times.duha);
    printTime("Dhuhr", times.dhuhr);
    printTime("Asr", times.asr);
    printTime("Maghrib", times.maghrib);
    printTime("Isha", times.isha);
  } else {
    Serial.println("Failed to compute prayer times");
  }
}

void loop() {}
