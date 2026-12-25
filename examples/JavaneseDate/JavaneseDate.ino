// Javanese calendar example. Author: Andri Setianabrata.
// Based on kalenderjawa/pustaka by KalenderJawa.Dev (MIT).

#define JAVANESE_CALENDAR 1  // Enable the Javanese module (opt-in).
#include <JavaneseCalendar.h>

using namespace islamictool;
using namespace islamictool::javanese;

void setup() {
  Serial.begin(115200);
  delay(200);

  GregorianDate today = {2026, 12, 7};

  JavaneseDate javanese;
  if (createJavaneseDate(today, javanese) != STATUS_OK) {
    Serial.println("Outside supported range (1867..2106 Jawa)");
    return;
  }

  JavaneseDayInfo info;
  javaneseDayInfo(javanese, info);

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

void loop() {}
