// Author: Andri Setianabrata. Based on go-hijri by Radhi Fadlillah (MIT).
// See README "Credits and authorship".

#include <IslamicTool.h>

using namespace islamictool;

void setup() {
  Serial.begin(115200);
  delay(200);

  GregorianDate today = {2026, 12, 7};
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
}

void loop() {}
