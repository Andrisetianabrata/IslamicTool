// Javanese calendar example (Uno / ESP32 / ESP8266).
// Author: Andri Setianabrata. Based on kalenderjawa/pustaka by
// KalenderJawa.Dev (MIT). See README "Credits and authorship".
//
// The Javanese module is opt-in: define JAVANESE_CALENDAR before including
// <JavaneseCalendar.h>. Without the define the header is empty and this
// sketch would not compile its Javanese calls. With PlatformIO you can
// also pass -DJAVANESE_CALENDAR=1 via build_flags (see
// platformio-javanese.ini).

#define JAVANESE_CALENDAR 1

#include <IslamicTool.h>
#include <JavaneseCalendar.h>

using namespace islamictool;
using namespace islamictool::javanese;

void printJavanese(const JavaneseDate& date) {
  Serial.print(date.day);
  Serial.print(' ');
  Serial.print(javaneseMonthName(date.month));
  Serial.print(' ');
  Serial.print(date.year);
  Serial.print(" Jawa");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Replace this with a date from an RTC, a GPS, or the ESP32 system clock.
  GregorianDate today = {2026, 12, 7};

  JavaneseDate javanese;
  if (createJavaneseDate(today, javanese) == STATUS_OK) {
    Serial.print("Javanese: ");
    printJavanese(javanese);
    Serial.println();

    JavaneseDayInfo info;
    if (javaneseDayInfo(javanese, info) == STATUS_OK) {
      Serial.print("Day: ");
      Serial.print(dintenName(info.dinten));
      Serial.print(", ");
      Serial.print(pasaranName(info.pasaran));
      Serial.print(" (neptu pasaran ");
      Serial.print(info.pasaranNeptu);
      Serial.print(", bobot dinten ");
      Serial.print(info.dintenBobot);
      Serial.println(')');
    }

    GregorianDate back;
    if (javaneseToGregorian(javanese, back) == STATUS_OK) {
      Serial.print("Round trip: ");
      Serial.print(back.year);
      Serial.print('-');
      Serial.print(back.month);
      Serial.print('-');
      Serial.print(back.day);
      Serial.println();
    }
  } else {
    Serial.println("Javanese: outside supported range (1867..2106 Jawa)");
  }

  // 1 Mukarom 1959 Jawa starts on Jemah Kliwon.
  JavaneseDayInfo first;
  if (firstDayInfo(1959, JAVANESE_MUKAROM, first) == STATUS_OK) {
    Serial.print("1 Mukarom 1959 Jawa starts on ");
    Serial.print(dintenName(first.dinten));
    Serial.print(' ');
    Serial.println(pasaranName(first.pasaran));
  }

  JavaneseYearInfo yearInfo;
  if (javaneseYearInfo(1959, yearInfo) == STATUS_OK) {
    Serial.print("1959 Jawa: year ");
    Serial.print(javaneseYearName(yearInfo.year));
    Serial.print(", ");
    Serial.print(yearInfo.days);
    Serial.print(" days, kurup ");
    Serial.println(yearInfo.kurup == KURUP_ASAPON ? "Asapon" : "Anenhing");
  }
}

void loop() {}
