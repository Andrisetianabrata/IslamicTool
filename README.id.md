# IslamicTool

[![MIT License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
[![Arduino Lint](https://github.com/Andrisetianabrata/IslamicTool/actions/workflows/lint.yml/badge.svg)](https://github.com/Andrisetianabrata/IslamicTool/actions/workflows/lint.yml)
[![Compile examples](https://github.com/Andrisetianabrata/IslamicTool/actions/workflows/compile.yml/badge.svg)](https://github.com/Andrisetianabrata/IslamicTool/actions/workflows/compile.yml)

**Bahasa / Language:** [English](README.md) · **Bahasa Indonesia**

Konversi tanggal Gregorian, Hijriah (aritmetik dan Umm al-Qura), dan Jawa,
plus perhitungan waktu sholat Adhan, untuk Arduino, ESP32, dan ESP8266.

**Penulis dan pengelola:** [Andri Setianabrata](https://github.com/Andrisetianabrata)

Inti Hijriah/Umm al-Qura adalah port C++ dari paket Go
[**go-hijri**](https://github.com/hablullah/go-hijri) karya Radhi Fadlillah.
Kalendernya sama, konversinya sama, tetapi dengan aritmetika Julian Day Number
integer biasa sebagai pengganti paket `time` dan `juliandays` milik Go, sehingga
tidak butuh jam dan tidak butuh dukungan waktu dari pustaka standar. Di atas inti
itu library ini menambahkan dua modul opsional header-only — kalender Jawa dan
waktu sholat Adhan, yang dikreditkan secara rinci di bawah — dan demo `web/` yang
menyajikan perhitungan C++ yang sama dari backend lokal kecil.

> **Proyek asli (modul inti):** <https://github.com/hablullah/go-hijri> (Go, MIT).
> Logika konversi Hijriah/Umm al-Qura, tabel Umm al-Qura, dan data uji untuk modul
> inti semuanya berasal dari sana. Repositori ini menambahkan implementasi C++,
> pengemasan Arduino/PlatformIO, modul Jawa dan Adhan, dan demo web.

## Fitur

- Tiga kalender: Hijriah aritmetik (empat pola tahun kabisat 30 tahun), Umm
  al-Qura, dan kalender Jawa opsional.
- Dua arah: Gregorian ke Hijriah/Jawa dan sebaliknya.
- Modul waktu sholat Adhan opsional (`AdhanCalendar.h`, opt-in): semua metode
  perhitungan upstream, madhab, aturan lintang tinggi, dan penyesuaian.
- Demo web (`web/`, bukan bagian dari paket library Arduino): halaman waktu
  sholat dan multi-kalender yang backend-nya adalah library C++ ini juga —
  lihat [Demo web](#demo-web) di bawah.
- Tanpa alokasi dinamis, tanpa dependensi eksternal. Satu-satunya state yang
  berubah adalah buffer nama 14 byte di AVR (lihat di bawah); sisanya `const`.
- Tanpa `Arduino.h`, tanpa `time.h`, tanpa syarat RTC: isikan sendiri field
  tanggalnya.
- Tabel Umm al-Qura dikemas 1 bit per lunasi (218 byte) di `PROGMEM` pada AVR
  dan ESP8266, dibaca langsung pada ESP32 dan target memory-mapped lainnya.
  Muat di ATtiny85 (flash 8 KB / RAM 512 B) maupun ATmega328P.
- Bekerja juga sebagai library C++11 biasa di luar Arduino.
- Modul kalender Jawa opsional (`JavaneseCalendar.h`, 1867–2106 Jawa, termasuk
  konversi Gregorian), hanya dikompilasi bila `JAVANESE_CALENDAR` didefinisikan
  sebelum meng-includenya.

## Kalender yang didukung

| Kalender | Rentang | Cara dihitung |
| --- | --- | --- |
| Hijriah aritmetik | 1 Muharram 1 H (16 Juli 622) dan seterusnya | Siklus 30 tahun sebanyak 10.631 hari |
| Umm al-Qura | 14 Maret 1937 – 16 November 2077 | Tabel 1741 hari awal lunasi |
| Jawa (opsional) | 1867–2106 AJ (24 Maret 1936 dan seterusnya) | Hitungan hari kurup/windu (Asapon/Anenhing), tahun 354/355 hari |

Waktu sholat bukan konversi kalender: modul Adhan opsional menerima tanggal
Gregorian, koordinat, dan offset UTC, lalu mengembalikan waktu sholat hari itu
(tahun Gregorian yang didukung 1600–2400).

Pola tahun kabisat untuk kalender aritmetik:

| Konstanta | Tahun kabisat dalam siklus 30 tahun |
| --- | --- |
| `LEAP_YEARS_DEFAULT` | 2, 5, 7, 10, 13, 16, 18, 21, 24, 26, 29 |
| `LEAP_YEARS_BASE15` | 2, 5, 7, 10, 13, 15, 18, 21, 24, 26, 29 (algoritma "Kuwaiti" Microsoft) |
| `LEAP_YEARS_FATTIMID` | 2, 5, 8, 10, 13, 16, 19, 21, 24, 27, 29 (kekaisaran Fatimiyah) |
| `LEAP_YEARS_HABASH_AL_HASIB` | 2, 5, 8, 11, 13, 16, 19, 21, 24, 27, 30 (Habash al-Hasib) |

## Struktur repositori

```text
src/                    Library C++ (produk utamanya)
  IslamicTool.h/.cpp    Inti Gregorian, Hijriah aritmetik, Umm al-Qura
  UmmAlQuraData.h       Tabel lunasi Umm al-Qura hasil generate (terkemas)
  JavaneseCalendar.h    Kalender Jawa opsional (opt-in, header-only)
  JavaneseData.h        Tabel awal bulan Jawa hasil generate (96 byte)
  AdhanCalendar.h       Waktu sholat Adhan opsional (opt-in, header-only)
examples/               Sketsa Arduino: ConvertDate, FullExample (ketiga
                        modul), JavaneseDate, PrayerTimes, ATtinyMinimal
test/                   hijri.csv / ummalqura.csv (data upstream) dan
                        native/ suite C++ (inti, Jawa, Adhan)
tools/                  Generator untuk kedua header data terkemas
web/                    Demo web waktu sholat & multi-kalender; backend
                        C++-nya memanggil library ini juga (tidak
                        dikemas untuk Arduino/PlatformIO — lihat
                        library.json export.exclude)
platformio*.ini         Proyek dev PlatformIO (varian full/tiny/jawa/
                        adhan)
library.json            Metadata PlatformIO Registry (deskripsi/tag)
library.properties      Metadata Arduino Library Manager
```

### Demo web

`web/` adalah halaman statis Tailwind/JS plus backend C++ tanpa dependensi
(`web/backend/main.cpp`) yang meng-include `src/` apa adanya dan menyajikan
hasilnya sebagai JSON — browser tidak menulis ulang rumus kalender atau waktu
sholat apa pun. Tile menampilkan hirarki Gregorian → Hijriah → Jawa untuk
setiap hari, dengan jadwal sholat hari terpilih di sampingnya. Lokasi default
adalah Balikpapan, Indonesia (WITA). Build dan jalankan dari `web/`:

```sh
./build.sh                              # build backend/islamictool-server
./backend/islamictool-server 8080       # http://127.0.0.1:8080/
```

Lihat [`web/README.md`](web/README.md) untuk API dan fallback `data.json` statis.

## Instalasi

### Arduino Library Manager

IslamicTool terdaftar di Arduino Library Manager. Pasang dari
**Sketch → Include Library → Manage Libraries…** dengan mencari `IslamicTool`.
Bila belum muncul, pengindeks belum mengambil rilis terbaru; biasanya memakan
waktu kurang dari satu jam dan tidak lebih dari sehari.

### Instalasi manual

Unduh rilis terbaru dan ekstrak ke folder sketchbook `libraries` Anda, sehingga
menjadi `libraries/IslamicTool/`, atau clone langsung:

```sh
cd <sketchbook>/libraries
git clone https://github.com/Andrisetianabrata/IslamicTool.git
```

Restart IDE setelahnya.

### PlatformIO

Langsung dari repositori ini:

```ini
lib_deps = https://github.com/Andrisetianabrata/IslamicTool.git
```

Rilis yang sama juga diterbitkan ke
[PlatformIO Registry](https://registry.platformio.org/libraries/bratas/IslamicTool)
sebagai `bratas/IslamicTool@^2.2.0` (terbitkan dari repositori ini dengan
`pio pkg publish` setelah `pio login`).

## Mulai cepat

```cpp
#include <IslamicTool.h>

using namespace islamictool;

void setup() {
  Serial.begin(115200);

  // Ganti dengan tanggal dari RTC, GPS, atau jam sistem.
  GregorianDate today = {2026, 12, 7};

  char line[48];

  HijriDate hijri;
  if (createHijriDate(today, hijri) == STATUS_OK) {
    snprintf(line, sizeof(line), "%04ld-%02u-%02u H",
             (long)hijri.year, hijri.month, hijri.day);
    Serial.println(line);  // 1448-06-26 H
  }

  UmmAlQuraDate ummAlQura;
  if (createUmmAlQuraDate(today, ummAlQura) == STATUS_OK) {
    snprintf(line, sizeof(line), "%s, %u %s %d H",
             weekdayName(ummAlQura.weekday), ummAlQura.day,
             hijriMonthName(ummAlQura.month), ummAlQura.year);
    Serial.println(line);  // Monday, 27 Jumadil Akhir 1448 H
  }
}

void loop() {}
```

Contoh lengkapnya ada di [`examples/ConvertDate`](examples/ConvertDate/ConvertDate.ino).
Di sana juga ditunjukkan konversi balik dan round trip Hijriah ke Gregorian.

Kedua kalender bisa berbeda sehari. Umm al-Qura mengikuti kalender yang
diumumkan Saudi, sedangkan kalender aritmetik mengikuti siklus tetap, jadi
pilih satu dan konsisten untuk tampilan.

## Membaca tanggal dari jam papan

Library ini hanya mengonversi angka, jadi sumber "hari ini" dan zona waktunya
adalah tanggung jawab Anda.

**ESP32 / ESP8266**, memakai jam sistem dan string zona waktu POSIX untuk
UTC+7 (`WIB-7`, tandanya terbalik dibandingkan offset biasanya):

```cpp
#include <time.h>

configTzTime("WIB-7", "pool.ntp.org");

time_t now = time(nullptr);
struct tm local = *localtime(&now);

GregorianDate today = {
    local.tm_year + 1900,
    (uint8_t)(local.tm_mon + 1),
    (uint8_t)local.tm_mday,
};
```

Gunakan `localtime`, bukan `gmtime`, agar tanggalnya cocok dengan hari kalender
pengguna. Untuk DS3231 atau RTC lain, baca registernya dan isi `GregorianDate`
langsung.

## API

Semua fungsi berada di namespace `islamictool` dan mengembalikan `Status`.

```cpp
int32_t gregorianToJdn(const GregorianDate& date);
GregorianDate jdnToGregorian(int32_t jdn);

bool isGregorianDateValid(const GregorianDate& date);
bool isHijriDateValid(const HijriDate& date);
bool isUmmAlQuraDateValid(const UmmAlQuraDate& date);

Status createHijriDate(const GregorianDate& date, HijriDate& result,
                       LeapYearsPattern pattern = LEAP_YEARS_DEFAULT);
Status createUmmAlQuraDate(const GregorianDate& date, UmmAlQuraDate& result);

Status hijriToGregorian(const HijriDate& date, GregorianDate& result);
Status ummAlQuraToGregorian(const UmmAlQuraDate& date, GregorianDate& result);

const char* hijriMonthName(uint8_t month);
const char* weekdayName(uint8_t weekday);
```

| Status | Arti |
| --- | --- |
| `STATUS_OK` | Konversi berhasil |
| `STATUS_INVALID_DATE` | Sebuah field di luar rentang, atau tanggalnya salah satu dari sepuluh hari reformasi Gregorian yang dilewati (5–14 Oktober 1582) |
| `STATUS_BEFORE_HIJRI` | Tanggal Gregorian lebih awal dari 1 Muharram 1 H |
| `STATUS_OUTSIDE_UMM_AL_QURA` | Tanggal Gregorian di luar 14 Maret 1937 – 16 November 2077 |
| `STATUS_OUT_OF_RANGE` | Penjaga internal untuk lookup tabel di luar lunasi yang tercakup; tidak tercapai dengan input valid di dalam rentang yang didukung |

### Tipe

```cpp
struct GregorianDate { int32_t year; uint8_t month; uint8_t day; };
struct HijriDate     { int32_t year; uint8_t month; uint8_t day; LeapYearsPattern pattern; };
struct UmmAlQuraDate { int32_t year; uint8_t month; uint8_t day; uint8_t weekday; };
```

`weekday` memakai konvensi `struct tm`: 0 = Minggu sampai 6 = Sabtu, jadi
`WEEKDAY_SUNDAY` … `WEEKDAY_SATURDAY` bisa dibandingkan langsung dengan
`tm_wday`.

`hijriMonthName()` mengembalikan nama bahasa Inggris (`Muharram`, `Safar`, …
`Zulhijah`) dan string kosong untuk bulan yang tidak valid. `weekdayName()`
melakukan hal yang sama untuk hari dalam seminggu. Jangan bebaskan pointer yang
dikembalikan. Di AVR pointer itu menunjuk ke buffer bersama di RAM (namanya
sendiri tetap di `PROGMEM`), jadi konsumsi setiap hasil sebelum memanggil salah
satu fungsi itu lagi; di platform lain pointer itu menunjuk ke literal string.

## Perilaku

- Tanggal Gregorian sebelum 15 Oktober 1582 ditafsirkan dengan kalender Julian,
  mengikuti sumber Go dan titik potong historisnya. Sepuluh hari yang dilewati
  reformasi Gregorian ditolak.
- `HijriDate::pattern` adalah bagian dari tanggal untuk kalender aritmetik:
  hari yang sama bisa memetakan ke tanggal Gregorian yang berbeda di bawah pola
  kabisat yang berbeda.
- Rentang Umm al-Qura tetap dan diperiksa sebelum tabel dibaca.

## Memori dan ukuran kode

- Tabel Umm al-Qura dikemas **1 bit per lunasi**: setiap lunasi berdurasi 29
  atau 30 hari, jadi satu bit menentukan mana. Awal lunasi dibangun ulang dengan
  menjumlahkan panjangnya dari lunasi pertama (`28607`), dan satu-satunya
  lunasi 28 hari dalam data upstream disimpan sebagai entri pengecualian kecil.
  Total: **218 byte** flash, bukan 3482 byte offset `uint16_t`.
- Di AVR dan ESP8266 tabel terkemas berada di `PROGMEM` dan dibaca dengan
  `pgm_read_byte` / `pgm_read_word`. Di ESP32 dan target memory-mapped lain
  tabel dibaca langsung, tanpa `memcpy` ke RAM.
- Nama bulan dan hari adalah string terkemas di `PROGMEM` pada AVR. Kode AVR
  tidak bisa men-dereferensi flash sebagai RAM, jadi `hijriMonthName()` /
  `weekdayName()` menyalin nama yang dipilih ke buffer bersama 14 byte di AVR:
  gunakan setiap hasil sebelum memanggil lagi (mencetak satu per satu dengan
  `Serial.print()` tidak masalah). Di platform lain keduanya mengembalikan
  pointer ke literal string.
- Tanpa heap sama sekali. Fungsi yang tidak dipakai (dan tabel, bila tidak ada
  fungsi Umm al-Qura yang dipanggil) dibuang oleh linker.

Terukur dengan PlatformIO (`-Os`, framework Arduino), contoh apa adanya:

| Papan | Contoh | Flash | RAM |
| --- | --- | --- | --- |
| Arduino Uno (ATmega328P) | `ConvertDate` (Serial, kedua kalender, nama) | 4474 / 32256 B | 248 / 2048 B |
| Arduino Uno (ATmega328P) | `FullExample` (ketiga modul) | 13748 / 32256 B | 320 / 2048 B |
| Arduino Nano (ATmega328P) | `ConvertDate` | 4474 / 30720 B | 248 / 2048 B |
| ATtiny85 | `ATtinyMinimal` (kedua kalender, tanpa Serial) | 2402 / 8192 B | 15 / 512 B |
| ATtiny84 | `ATtinyMinimal` | 2400 / 8192 B | 15 / 512 B |
| ATtiny85 | `ATtinyMinimal`, aritmetik saja (`-DISLAMICTOOL_NO_UMMALQURA -DISLAMICTOOL_NO_NAMES`) | 826 / 8192 B | 9 / 512 B |

### Catatan ATtiny

- ATtiny85/84 tidak punya serial hardware dan di sebagian besar core tidak punya
  objek `Serial`, jadi gunakan [`examples/ATtinyMinimal`](examples/ATtinyMinimal/ATtinyMinimal.ino),
  yang melaporkan hasil dengan kedipan LED alih-alih mencetak.
- Untuk build terkecil, definisikan `ISLAMICTOOL_NO_UMMALQURA` (membuang fungsi
  dan tabel Umm al-Qura) dan/atau `ISLAMICTOOL_NO_NAMES` (membuang fungsi nama)
  di **build flags** — PlatformIO `build_flags`, atau
  `arduino-cli compile --build-property
  compiler.cpp.extra_flags=-DISLAMICTOOL_NO_UMMALQURA`. Mendefinisikannya hanya
  di sketsa tidak mencapainya ke library bila dikompilasi dari Arduino IDE.
- ATtiny13 (flash 1 KB) berada di bawah build terkecil yang terukur dan secara
  praktis tidak didukung.

### Pengembangan PlatformIO

Repositori ini adalah proyek PlatformIO-nya sendiri; library ditarik dari
checkout yang sama dengan `lib_deps = symlink://.`, jadi editan pada `src/`
langsung berlaku. Satu-satunya syarat adalah PlatformIO Core.

```sh
pio run                                   # Uno + Nano ATmega328P (ConvertDate)
pio run -e uno -t upload                  # flash an Uno
pio run -c platformio-tiny.ini            # ATtiny85 + ATtiny84 (ATtinyMinimal)
pio run -c platformio-tiny.ini -e attiny85-arith   # arithmetic-only ATtiny85
pio run -c platformio-javanese.ini -e uno         # Javanese example (Uno)
pio run -e esp32dev                       # ESP32 regression build (downloads platform)
```

File konfigurasi itu ada karena PlatformIO hanya mengizinkan `src_dir` di bagian
`[platformio]`: `platformio.ini` membangun `examples/ConvertDate` untuk papan
ATmega328P/ESP, `platformio-tiny.ini` membangun `examples/ATtinyMinimal` untuk
papan ATtiny, dan `platformio-javanese.ini` membangun `examples/JavaneseDate`.

Header-only `UmmAlQuraData.h` dan `JavaneseData.h` adalah hasil generate, jadi
perlakukan sebagai artefak build dan jangan edit dengan tangan.

## Kalender Jawa (opsional)

Penulisan ulang C++ dari perhitungan *kalender jawa abadi* di
[pustaka-javanese-calendar](https://github.com/Andrisetianabrata/pustaka-javanese-calendar)
(MIT) tinggal di `src/JavaneseCalendar.h`, dioptimalkan seperti sisa library
ini: tanpa heap, tanpa map berkunci string, dan 12 bulan × 8 tahun windu rumus
awal bulannya dikemas menjadi **96 byte** flash.

Modul ini **opt-in** dan header-only, jadi define preprocessor di sketsa Anda
cukup untuk memasukkan atau mengeluarkannya — di Arduino IDE maupun PlatformIO
sama saja:

```cpp
#define JAVANESE_CALENDAR 1   // atau: true
#include <JavaneseCalendar.h>
```

Nilai yang diterima: `1` dan `true` mengaktifkan modul; `0` dan `false` (atau
tidak mendefinisikannya sama sekali) membuat header kosong kecuali makro
`ISLAMICTOOL_HAS_JAVANESE` (`1`/`0`), sehingga `#include <JavaneseCalendar.h>`
di mana-mana tidak berbiaya apa pun selagi fitur mati. Dengan PlatformIO,
`build_flags = -DJAVANESE_CALENDAR=1` melakukan hal yang sama untuk satu
proyek. Bila tidak dipakai, tabel 96 byte-nya tidak pernah mencapai firmware.

API (namespace `islamictool::javanese`, tahun **1867–2106 Jawa**):

```cpp
bool isJavaneseDateValid(const JavaneseDate& date);
Status javaneseYearInfo(int32_t year, JavaneseYearInfo& result);
uint16_t daysInJavaneseYear(int32_t year);    // 0 bila di luar rentang
uint8_t daysInJavaneseMonth(int32_t year, uint8_t month);

Status createJavaneseDate(const GregorianDate& date, JavaneseDate& result);
Status javaneseToGregorian(const JavaneseDate& date, GregorianDate& result);

Status firstDayInfo(int32_t year, uint8_t month, JavaneseDayInfo& result);
Status javaneseDayInfo(const JavaneseDate& date, JavaneseDayInfo& result);

const char* javaneseMonthName(uint8_t month);  // mukarom..dulkijah
const char* javaneseYearName(uint8_t year);    // alip..jimakir (windu 1..8)
const char* dintenName(uint8_t dinten);        // senen..akad (1..7)
const char* pasaranName(uint8_t pasaran);      // legi..kliwon (1..5)
```

- Dua era kurup: **Asapon** 1867–1986 (jangkar Alip Selasa Pon) dan
  **Anenhing** 1987–2106 (jangkar Alip Senen Pahing).
- `JavaneseDayInfo` membawa dinten, pasaran, neptu pasaran, dan bobot dinten
  hari itu, plus weekday yang sama seperti `islamictool::Weekday`.
- Konversi Gregorian menghitung hari dari 1 Mukarom 1867 AJ
  (= 24 Maret 1936) per segmen kurup. Pada pergantian kurup satu hari dibuang —
  **30 Dulkijah 1986 AJ tidak terjadi**, `javaneseToGregorian()` menolaknya —
  jadi 1 Mukarom 1987 AJ adalah 26 Agustus 2052. Weekday/pasaran awal bulan
  hasilnya cocok dengan semua 2880 rumus upstream (terverifikasi menyeluruh di
  `test/native/test_javanese.cpp`).
- Terukur: contoh Uno `JavaneseDate` 4366 B flash / 340 B RAM; ATtiny85 dengan
  Jawa aktif (`attiny85-javanese` env) 2908 B flash / 15 B RAM, versus 2402 B
  bila dinonaktifkan.
- Fungsi nama mengikuti `ISLAMICTOOL_NO_NAMES` dan, di AVR, mengembalikan salinan
  buffer bersama seperti nama Hijriah.

## Waktu sholat (opsional)

Penulisan ulang C++ dari perhitungan Adhan C
([radcheb/Adhan](https://github.com/radcheb/Adhan/tree/master/C/adhan), MIT,
Batoul Apps) tinggal di `src/AdhanCalendar.h`, dioptimalkan untuk kelas AVR:
tanpa `time_t`/`mktime`/`localtime`, aritmetika `float` di AVR (double di
tempat lain), tanpa `pow()`, dan hitungan hari dijaga sebagai integer alih-alih
float Julian Day yang besar. Modul ini juga opt-in dan header-only:

```cpp
#define ADHAN_CALENDAR 1   // atau: true   (yang lebih pendek ADHAN juga bisa)
#include <AdhanCalendar.h>
```

Tanpa define, header ini kosong kecuali makro `ISLAMICTOOL_HAS_ADHAN` (1/0),
jadi meng-includenya di mana-mana tidak berbiaya apa pun selagi mati. Parameter
perhitungan mengikuti kode C upstream secara persis, termasuk tabel metodenya
(mis. Egyptian fajr 20 / isha 18 sesuai assertion test upstream, bukan 19.5/17.5
yang disebut komentar headernya).

```cpp
CalculationParameters params = parametersForMethod(ADHAN_MUSLIM_WORLD_LEAGUE);
// atau: customParameters(fajrAngle, ishaAngle),
//     customParametersWithInterval(fajrAngle, ishaIntervalMinutes)
params.madhab = ADHAN_HANAFI;
params.adjustments.isha = 2;  // minutes

PrayerTimes times;
Status status = createPrayerTimes(today, Coordinates{-6.2088f, 106.8456f},
                                  params, /*UTC offset minutes*/ 420, times);
Prayer current = currentPrayer(times, secondsOfDayNow);
Prayer next = nextPrayer(times, secondsOfDayNow);
```

- Hasilnya adalah **detik relatif terhadap tengah malam lokal** dari tanggal yang
  diminta. Offset zona waktu eksplisit (DST adalah tanggung jawab pemanggil,
  seperti upstream menyerahkannya ke zona waktu sistem); bila offset memindahkan
  sholat melewati tengah malam nilainya negatif atau melewati 86400, dengan
  urutan fajr < … < isha tetap terjaga — lakukan wrap modulo 86400 untuk tampilan
  jam.
- Tahun Gregorian yang didukung 1600–2400. Siang/malam polar (sunrise atau
  sunset tidak terdefinisi) mengembalikan `STATUS_OUT_OF_RANGE` dengan hasil
  yang di-nol-kan, meniru upstream yang mengembalikan semua waktu nol.
- Terukur (sebelum preset/ekstra tambahan di atas — ukur ulang sebelum
  mengandalkannya): contoh Uno `PrayerTimes` 11030 B flash / 334 B RAM (trig
  mendominasi); sketsa ATtiny85 yang hanya melakukan Adhan sebelumnya muat
  pada 8108 / 8192 B flash (99%) dengan 17 B RAM — praktis sendirian, jadi
  sketsa kalender gabungan sebaiknya menarget ATmega328P atau yang lebih besar.
- Preset tambahan gaya PrayTimes ditambahkan tanpa menomori ulang metode
  upstream: Tehran dan Jafari (dengan sudut depresi matahari Maghrib yang
  sebenarnya lewat `maghribAngle` — 4,5°/4° — tidak seperti port yang tetap
  memakai sunset), Singapore, France, Turkey, Russia, Dubai, JAKIM, Tunisia,
  Algeria, Indonesia, Morocco, Portugal, dan Jordan, plus alias
  `ADHAN_ISNA` dan `ADHAN_MAKKAH`. `PrayerTimes` kini juga mengembalikan
  `imsak` (Fajr dikurangi `imsakOffsetMinutes`, default 10) dan `duha`
  (matahari pada `duhaAngle`, default 4,5° di atas horizon, dengan cadangan
  sunrise). Helper: `isHighLatitude()`, `recommendedHighLatitudeRule()`,
  aturan `ADHAN_NONE` (tanpa cadangan aman), `createPrayerTimesWithDstOffset()`,
  dan `formatTimeOfDay()` (12/24 jam ke buffer pemanggil — tanpa `String`
  Arduino). Catatan: port lama memakai sudut Egyptian PrayTimes 19,5°/17,5°;
  modul ini mempertahankan 20°/18° dari Adhan C (di atas).
- Hasil native cocok dengan vektor uji upstream sampai menit
  (`test/native/test_adhan.cpp`); di AVR (presisi tunggal, dengan suku
  nutasi/aberasi dilewati — bernilai < ~2 detik waktu) contoh Jakarta tetap
  cocok dengan hasil double native sampai menit di simavr. Contoh tiga modul
  penuh sebelumnya terukur 13748 B flash di ATmega328P setelah optimasi ini
  (sebelumnya 15022 B); preset/ekstra tambahan menaikkannya, jadi ukur ulang
  di toolchain Anda.

## Perbedaan, batasan, dan mitigasi

Section ini sengaja jujur tentang di mana hasil library ini bisa berbeda
dari jadwal resmi, aplikasi lain, atau ekspektasi Anda — dan apa yang harus
dilakukan untuk setiap kasus. Library ini mengikuti sumber asalnya
(go-hijri, pustaka KalenderJawa, Adhan C) apa adanya; bila perilaku
*upstream* terasa mengejutkan, perilaku itu dipertahankan dan didokumentasikan
di sini, bukan diam-diam "diperbaiki".

- **Waktu sholat adalah hitungan astronomi, bukan pengumuman resmi.**
  Dibandingkan dengan jadwal Balikpapan yang terbit (WITA, 25 Des 2026 –
  20 Jan 2027, kustom 20°/18°, Syafi'i), 120 dari 162 waktu cocok persis dan
  sisanya berbeda 1 menit (Dzuhur sampai 2 menit; lihat poin berikutnya).
  Jadwal resmi (mis. Kemenag di Indonesia, atau masjid setempat) juga bisa
  berbeda 0–2 menit karena alasan lain: titik acuan berbeda di dalam kota,
  margin pengaman (*ihtiyat*) dari penerbit, atau pembulatan (di bawah).
  *Mitigasi:* perlakukan hasil sebagai sinyal awal dengan margin beberapa
  menit, dan konfirmasi waktu yang berdampak ibadah ke jadwal resmi
  setempat. Untuk menyamakan dengan satu jadwal acuan tertentu, gunakan
  `CalculationParameters.adjustments` (menit per sholat), bukan mengedit
  library.
- **Dzuhur membawa +1 menit dari upstream.** Mengikuti Adhan C,
  `createPrayerTimes()` menambahkan 1 menit ke Dzuhur untuk sebagian besar
  metode (5 menit untuk Moon Sighting Committee; 0 untuk Umm Al-Qura/Gulf/
  Qatar), konsisten dengan margin pengaman upstream. Jadwal yang diterbitkan
  tanpa buffer itu karena itu menunjukkan Dzuhur 1 menit lebih awal daripada
  library ini. *Mitigasi:* tidak perlu tindakan bila Anda menerima perilaku
  upstream; atur `adjustments.dhuhr = -1` hanya bila memang ingin menyamakan
  dengan satu jadwal acuan tertentu.
- **Pembulatan ke menit terdekat.** Hasil library dibulatkan ke menit
  terdekat (dari detik). Aplikasi yang memotong (truncation) bisa berbeda
  1 menit setiap kali detiknya dekat batas menit, ke dua arah sekaligus.
  *Mitigasi:* perlakukan menit batas sebagai "sudah masuk waktu".
- **Pilihan metode dan madhab sangat mengubah hasil.** Sudut Fajr/Isya (atau
  interval tetap Isya setelah Maghrib) berbeda per metode perhitungan, dan
  pengali bayangan Ashar (1 untuk Syafi'i, 2 untuk Hanafi) bisa menggeser
  Ashar sampai belasan menit tergantung lintang dan musim. Dua aplikasi bisa
  sama-sama "benar" tetapi tidak sama hanya karena memilih parameter berbeda.
  *Mitigasi:* pilih metode/madhab yang dipakai otoritas setempat Anda, dan
  jangan bandingkan waktu yang dihitung dengan parameter berbeda.
- **Koordinat dan zona waktu adalah input — dan tanggung jawab — pemanggil.**
  Library ini tidak punya jam dan tidak punya basis data zona waktu: DST
  (perubahan jam musim panas), bila berlaku, Anda yang menangani, dan waktu
  dikembalikan tanpa wrap relatif terhadap tengah malam lokal (negatif atau
  ≥ 86400 bila offset mendorong sholat melewati tengah malam; lakukan wrap
  modulo 86400 untuk tampilan). Kesalahan bujur 0,1° menggeser waktu sekitar
  24 detik; offset UTC yang salah menggeser semuanya berjam-jam.
  *Mitigasi:* verifikasi lintang/bujur dan offset menit UTC yang Anda
  berikan, terutama di sekitar pergantian DST.
- **Lintang tinggi dan malam/siang polar.** Bila sunrise atau sunset tidak
  terdefinisi, `createPrayerTimes()` mengembalikan `STATUS_OUT_OF_RANGE`
  dengan hasil nol (mengikuti upstream). Aturan lintang tinggi hanya
  menyediakan cadangan untuk fajar/senja Isya. *Mitigasi:* perkirakan tidak
  ada jadwal di sana dan gunakan jadwal resmi setempat; selalu periksa
  `Status` yang dikembalikan sebelum menampilkan waktu.
- **Dua kalender Hijriah bisa berbeda sehari.** Kalender aritmetik adalah
  siklus tetap 30 tahun; Umm al-Qura mengikuti kalender resmi Saudi.
  Keduanya tidak sama selama satu hari pada beberapa tanggal, dan keputusan
  resmi nasional (mis. *sidang isbat* Indonesia / observasi *hilal*) bisa
  berbeda lagi dari keduanya di sekitar awal bulan. *Mitigasi:* pilih satu
  kalender dan konsisten untuk tampilan (seperti contoh di repo ini), dan
  verifikasi tanggal keagamaan ke pengumuman resmi.
- **Batasan kalender Jawa dan satu isu nilai basi yang diketahui.** Rentang
  yang didukung hanya 1867–2106 AJ, dan pada pergantian kurup satu hari
  dilewati berdasarkan desain (30 Dulkijah 1986 AJ tidak terjadi dan ditolak).
  Terpisah dari itu, `javaneseDayInfo()` **tidak** menghitung ulang
  `pasaranNeptu` dan `dintenBobot` untuk hari setelah tanggal 1: kedua field
  itu mempertahankan nilai hari pertama bulan ybs (nama `dinten`/`pasaran`
  pada hari itu selalu benar). *Mitigasi:* jangan gunakan kedua field itu
  untuk hari tertentu selain tanggal 1 — hitung ulang dari dinten/pasaran
  yang dikembalikan bila Anda membutuhkannya (tabelnya didokumentasikan di
  `JavaneseDayInfo`); demo web memang menghilangkannya karena alasan ini.
  Di AVR, ingat fungsi nama mengembalikan buffer bersama: konsumsi setiap
  nama sebelum panggilan berikutnya.
- **Presisi berbeda per platform, tetapi tipis.** Build native/ESP32 memakai
  `double`; AVR memakai `float` dan melewati suku nutasi/aberasi (bernilai
  < ~2 detik waktu). Ini tidak bisa mengubah menit yang ditampilkan kecuali
  persis di batas pembulatan. *Mitigasi:* tidak perlu tindakan praktis;
  gunakan build double bila Anda harus mereproduksi hasil secara persis.
- **Kasus tepi Gregorian historis.** Sebelum 15 Oktober 1582 library ini
  mengikuti kalender Julian dan menolak sepuluh hari yang dilewati reformasi
  (5–14 Oktober 1582), mengikuti sumber Go — tidak relevan untuk jadwal
  kontemporer, hanya mengejutkan untuk konversi historis. Rentang yang
  didukung secara keseluruhan: Hijriah aritmetik sejak 622 M, Umm al-Qura
  1937–2077, Jawa 24 Maret 1936 – 2106 AJ dalam istilah Gregorian, waktu
  sholat 1600–2400; di luar itu fungsi mengembalikan `Status` non-OK daripada
  menebak.

Singkatnya: selalu periksa `Status` yang dikembalikan, beri waktu sholat
margin kecil, pertahankan satu kalender Hijriah per tampilan, dan konfirmasi
tanggal serta waktu yang berdampak ibadah ke sumber resmi setempat.

## Perbedaan dari paket Go

Konversinya cocok dengan implementasi Go untuk 51.383 tanggal berurutan
(1937-03-14 sampai 2077-11-16). Tiga bug diperbaiki saat porting:

1. **Weekday.** Kode Go membangun weekday berbasis-1 dan langsung meng-cast-nya
   ke `time.Weekday`, yang menggeser setiap weekday satu hari. IslamicTool
   mengembalikan 0 = Sunday, cocok dengan `struct tm`.
2. **Hari sebelum epoch.** Kode Go mengembalikan tahun Hijriah 0 untuk
   15 Juli 622, sehari sebelum 1 Muharram 1 H. IslamicTool menolaknya dengan
   `STATUS_BEFORE_HIJRI`.
3. **Tahun ke-30 Habash al-Hasib.** Pola yang didokumentasikan menandai tahun
   ke-30 dari siklus 30 tahun sebagai kabisat, tetapi `year % 30` mengubahnya
   menjadi 0, jadi `case 30` di Go tidak tercapai. IslamicTool memperlakukan 0
   sebagai tahun kabisat.

## Verifikasi

Repositori ini menyediakan dataset CSV dari proyek Go
(`test/hijri.csv`, `test/ummalqura.csv`, masing-masing 22.280 baris) dan harness
C++ native yang memeriksanya plus round trip menyeluruh:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Werror -pedantic \
  -I src src/IslamicTool.cpp test/native/test.cpp -o islamictool_test
./islamictool_test
```

Output yang diharapkan:

```
Hijri CSV: 22280 rows
Umm al-Qura CSV: 22280 rows
7136272 checks, 0 failures
```

Jalankan dari root repositori, karena harness membuka `test/*.csv` relatif
terhadap direktori kerja.

Perbandingan terpisah terhadap implementasi Go selama 51.383 tanggal melaporkan
0 ketidakcocokan untuk kedua kalender, termasuk weekday.

### Pemeriksaan statis

```sh
arduino-lint --compliance strict --recursive .
```

GitHub Actions menjalankan `arduino-lint` dan mengompilasi contoh untuk
`arduino:avr:uno`, `esp32:esp32`, dan `esp8266:esp8266` pada setiap push.

## Membuat ulang tabel Umm al-Qura

`src/UmmAlQuraData.h` dihasilkan dari sumber Go upstream. Generator membaca
`ummalqura.go` dari checkout saudara `go-hijri` bila ada, jika tidak ia mengunduh
sumber upstream yang dipin:

```sh
python tools/generate_umm_al_qura_table.py
```

Gunakan `--source` untuk menunjuk ke `ummalqura.go` tertentu dan `--output`
untuk mengubah tujuan output.

## Rilis

Pengindeks Library Manager mengambil tag anotasi, jadi rilis adalah:

1. Bump `version` di `library.properties` dan `library.json`.
2. Perbarui `CHANGELOG.md`.
3. Commit, lalu `git tag 1.0.0 && git push origin main --tags`.
4. Opsional buat GitHub release dari tag itu.

## Kredit dan kepenulisan

- **[Andri Setianabrata](https://github.com/Andrisetianabrata)** — penulis dan
  pengelola library C++ ini: port IslamicTool itu sendiri dan modul Jawa serta
  Adhan yang ditulis ulang, plus pengemasan Arduino/PlatformIO dan optimasi AVR.
- **Modul Hijriah / Umm al-Qura** (`IslamicTool.h`, `IslamicTool.cpp`,
  `UmmAlQuraData.h`): berdasarkan implementasi Go asli
  [go-hijri](https://github.com/hablullah/go-hijri) karya
  **[Radhi Fadlillah](https://github.com/hablullah)** (MIT), yang logika
  konversi, tabel Umm al-Qura, dan data ujinya dipakai ulang di sini.
- **Modul Jawa** (`JavaneseCalendar.h`, `JavaneseData.h`): berdasarkan
  [kalenderjawa/pustaka](https://github.com/kalenderjawa/pustaka) oleh
  **KalenderJawa.Dev** (MIT, termasuk data `@kalenderjawa/saptawara` dan
  `@kalenderjawa/pancawara`), melalui fork
  [Andrisetianabrata/pustaka-javanese-calendar](https://github.com/Andrisetianabrata/pustaka-javanese-calendar).
- **Modul waktu sholat** (`AdhanCalendar.h`): berdasarkan perhitungan Adhan asli
  oleh **[Batoul Apps](https://github.com/batoulapps/Adhan)** (MIT), melalui fork
  [radcheb/Adhan](https://github.com/radcheb/Adhan).
- Tanggal Umm al-Qura mengikuti kalender yang diumumkan Saudi; kalender
  aritmetik mengikuti aturan siklus 30 tahun yang dijelaskan di atas.

## Lisensi

MIT. Lihat [LICENSE](LICENSE), yang membawa pemberitahuan hak cipta dari
Andri Setianabrata dan setiap pemilik asli yang dikreditkan di atas.
