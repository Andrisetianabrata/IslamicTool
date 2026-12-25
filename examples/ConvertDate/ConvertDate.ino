// Author: Andri Setianabrata. Hijri/Umm al-Qura conversions based on
// go-hijri by Radhi Fadlillah (MIT). See README "Credits and authorship".
#include <IslamicTool.h>

using namespace islamictool;

void printTwoDigits(uint8_t value) {
  if (value < 10) {
    Serial.print('0');
  }
  Serial.print(value);
}

void printGregorian(const GregorianDate& date) {
  Serial.print(date.year);
  Serial.print('-');
  printTwoDigits(date.month);
  Serial.print('-');
  printTwoDigits(date.day);
}

void printHijri(const HijriDate& date) {
  Serial.print(date.year);
  Serial.print('-');
  printTwoDigits(date.month);
  Serial.print('-');
  printTwoDigits(date.day);
  Serial.print(' ');
  Serial.print(hijriMonthName(date.month));
}

void printUmmAlQura(const UmmAlQuraDate& date) {
  Serial.print(weekdayName(date.weekday));
  Serial.print(", ");
  Serial.print(date.day);
  Serial.print(' ');
  Serial.print(hijriMonthName(date.month));
  Serial.print(' ');
  Serial.print(date.year);
  Serial.print(" H");
}

void setup() {
  Serial.begin(115200);
  delay(200);

  // Replace this with a date from an RTC, GPS, or the ESP32 system clock.
  GregorianDate today = {2026, 12, 7};

  Serial.print("Gregorian: ");
  printGregorian(today);
  Serial.println();

  HijriDate hijri;
  if (createHijriDate(today, hijri) == STATUS_OK) {
    Serial.print("Arithmetic Hijri: ");
    printHijri(hijri);
    Serial.println();
  } else {
    Serial.println("Arithmetic Hijri: conversion failed");
  }

  UmmAlQuraDate ummAlQura;
  if (createUmmAlQuraDate(today, ummAlQura) == STATUS_OK) {
    Serial.print("Umm al-Qura: ");
    printUmmAlQura(ummAlQura);
    Serial.println();

    GregorianDate back;
    if (ummAlQuraToGregorian(ummAlQura, back) == STATUS_OK) {
      Serial.print("Round trip: ");
      printGregorian(back);
      Serial.println();
    }
  } else {
    Serial.println("Umm al-Qura: outside supported range");
  }

  // 1448-06-27 H Umm al-Qura should print 2026-12-07.
  UmmAlQuraDate sample = {1448, 6, 27, WEEKDAY_MONDAY};
  GregorianDate sampleGregorian;
  if (ummAlQuraToGregorian(sample, sampleGregorian) == STATUS_OK) {
    Serial.print("1448-06-27 Umm al-Qura -> ");
    printGregorian(sampleGregorian);
    Serial.println();
  }
}

void loop() {}
