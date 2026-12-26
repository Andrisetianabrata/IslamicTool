# Web Jadwal Sholat & Kalender — IslamicTool (backend C++)

Halaman kalender dengan **daftar jam sholat** dan tile berhirarki tiga kalender
per tanggal: **Masehi (Gregorian) → Hijriah → Jawa**.

| Lapisan | Isi |
| --- | --- |
| Frontend | HTML + Tailwind CSS (CDN) + vanilla JS (`index.html`, `css/app.css`, `js/app.js`) |
| Design rule | Token & anatomi ala **Chakra UI**: semantic variables (`bg.canvas/surface/subtle`, `border`, `text`, `accent`), radius `lg/xl`, spacing 4px, focus ring 2px, Button/Select/SegmentedControl/Badge/Skeleton, color mode terang/gelap |
| Backend hitung | **Library C++ di `../src` apa adanya** (`IslamicTool.cpp`, `JavaneseCalendar.h`, `AdhanCalendar.h`) — tidak ditulis ulang, tidak diubah |
| Browser | Hanya menampilkan JSON backend + hitung mundur dari jam lokal. **Tidak ada rumus Hijriah/Jawa/Adhan di JavaScript.** |

## Jalankan

Butuh compiler C++ (`g++`/`clang++`). Dari folder `web/`:

```sh
./build.sh                              # build backend/islamictool-server
./backend/islamictool-server 8080       # server di http://127.0.0.1:8080/
```

Lalu buka `http://127.0.0.1:8080/` di browser. Server hanya listen di
`127.0.0.1`. Hentikan dengan `Ctrl+C`.

Kota default: **Balikpapan** (−1.24025, 116.87376; WITA) — dari link Google Maps
yang diberikan pengguna. Koordinat lain tersedia sebagai preset dan tetap bisa
diubah manual lewat isian lintang/bujur.

Tanpa backend, halaman tetap bisa dibuka dari file/`python3 -m http.server`,
tetapi hanya bulan + parameter yang sama persis dengan `data.json` statis
(Desember 2026, Balikpapan -1.24025, 116.87376 WITA, metode Kustom 20°/18°, Syafi'i) yang terisi; selain itu
halaman menampilkan pesan menjalankan backend.

## Backend (`backend/main.cpp`)

Satu file glue: memanggil API library lalu memformat JSON. Seluruh rumus
tetap hidup di library.

```sh
# mode server (terminal lain untuk curl):
curl 'http://127.0.0.1:8080/api/month?year=2026&month=12&lat=-1.24025&lng=116.87376&tz=480&method=9&madhab=0'

# mode export JSON statis:
./backend/islamictool-server --export 2026-12 data.json
./backend/islamictool-server --export 2027-01 data.json -7.7956 110.3695 420 9 0
```

Parameter API:

| Param | Arti |
| --- | --- |
| `year`, `month` | Bulan Masehi yang diminta (grid selalu bulan Masehi) |
| `lat`, `lng` | Koordinat derajat (−90..90, −180..180) |
| `tz` | Offset menit dari UTC (WIB 420, WITA 480, WIT 540) |
| `method` | Enum Adhan library: `0` MWL, `1` Egyptian, `2` Karachi, `3` Umm Al-Qura, `4` Gulf, `5` Moon Sighting, `6` North America, `7` Kuwait, `8` Qatar, `9` Kustom Fajr 20°/Isya 18° (contoh `examples/PrayerTimes`) |
| `madhab` | `0` Syafi'i, `1` Hanafi |

Respons per hari: `gregorian`, `hijri` (aritmetik), `ummAlQura`,
`javanese` (termasuk dinten, pasaran, windu/kurup), dan `prayer`
(`fajr/sunrise/dhuhr/asr/maghrib/isha`, masing-masing `seconds` + `time`
`"HH:MM"`). Field bernilai `null` bila tanggal di luar rentang kalendernya.

## Hirarki tile

Angka besar = tanggal Masehi; baris teal = Hijriah (Umm Al-Qura bila tersedia,
selainnya aritmetik); baris kecil abu = Jawa (`dinten · tanggal bulan Jawa tahun AJ`),
plus badge pasaran. Panel rincian menampilkan ketiga kalender lengkap:
Hijriah aritmetik ditulis sebagai baris tambahan bila berbeda dari Umm Al-Qura,
dan Jawa lengkap dengan tahun windu, kurup, dan neptu tahun.

## Catatan

- Tile memerlukan Tailwind dari CDN (`cdn.tailwindcss.com`) — perlu internet
  saat pertama dibuka, seperti contoh Tailwind CDN pada umumnya.
- `pasaranNeptu`/`dintenBobot` dari `javaneseDayInfo()` **sengaja tidak
  ditampilkan**: nilainya di library tidak diperbarui untuk hari > 1
  (masih nilai hari ke-1 bulan Jawa ybs), jadi akan menyesatkan. Nama dinten,
  pasaran, dan neptu tahun yang ditampilkan berasal dari panggilan library
  yang terpisah dan sudah benar. Library tidak diubah oleh web ini.
- Rentang UI: tahun 1936–2106 (rentang kalender Jawa), rentang prayer library
  1600–2400 tetap divalidasi backend.
