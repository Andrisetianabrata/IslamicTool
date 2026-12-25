// Full example: Hijri, Umm al-Qura, Javanese and prayer times in one sketch.
// Author: Andri Setianabrata. Based on go-hijri by Radhi Fadlillah,
// kalenderjawa/pustaka by KalenderJawa.Dev, and Adhan by Batoul Apps (MIT).

#define JAVANESE_CALENDAR 1  // Enable the Javanese module (opt-in).
#define ADHAN_CALENDAR 1     // Enable the Adhan module (opt-in).
#include <JavaneseCalendar.h>
#include <AdhanCalendar.h>

using namespace islamictool;
using namespace islamictool::adhan;
using namespace islamictool::javanese;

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
  // Fajr angle 20 degrees, Isha angle 18 degrees, WIB is UTC+7 (420 min).
  CalculationParameters params = customParameters(20, 18);

  Serial.print("Gregorian: ");
  Serial.print(today.year);
  Serial.print('-');
  Serial.print(today.month);
  Serial.print('-');
  Serial.println(today.day);

  HijriDate hijri;
  if (createHijriDate(today, hijri) == STATUS_OK) {
    Serial.print("Hijri: ");
    Serial.print(hijri.day);
    Serial.print(' ');
    Serial.print(hijriMonthName(hijri.month));
    Serial.print(' ');
    Serial.print(hijri.year);
    Serial.println(" H");
  }

  UmmAlQuraDate ummAlQura;
  if (createUmmAlQuraDate(today, ummAlQura) == STATUS_OK) {
    Serial.print("Umm al-Qura: ");
    Serial.print(weekdayName(ummAlQura.weekday));
    Serial.print(", ");
    Serial.print(ummAlQura.day);
    Serial.print(' ');
    Serial.print(hijriMonthName(ummAlQura.month));
    Serial.print(' ');
    Serial.print(ummAlQura.year);
    Serial.println(" H");
  }

  JavaneseDate javanese;
  if (createJavaneseDate(today, javanese) == STATUS_OK) {
    JavaneseDayInfo info;
    javaneseDayInfo(javanese, info);

    Serial.print("Javanese: ");
    Serial.print(javanese.day);
    Serial.print(' ');
    Serial.print(javaneseMonthName(javanese.month));
    Serial.print(' ');
    Serial.print(javanese.year);
    Serial.print(" Jawa, ");
    Serial.print(dintenName(info.dinten));
    Serial.print(' ');
    Serial.println(pasaranName(info.pasaran));
  }

  PrayerTimes times;
  if (createPrayerTimes(today, jakarta, params, 420, times) == STATUS_OK) {
    printTime("Fajr", times.fajr);
    printTime("Sunrise", times.sunrise);
    printTime("Dhuhr", times.dhuhr);
    printTime("Asr", times.asr);
    printTime("Maghrib", times.maghrib);
    printTime("Isha", times.isha);
  }
}

void loop() {}
