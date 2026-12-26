// Frontend IslamicTool: HANYA menampilkan JSON dari backend C++.
// Tidak ada rumus konversi Hijriah/Jawa/Adhan di file ini — semua nilai
// tanggal dan waktu sholat berasal dari library C++ (lihat backend/main.cpp).
// JS di sini hanya: navigasi bulan Gregorian, pemilih tanggal, dan
// hitung mundur tampilan dari jam browser terhadap waktu backend.

(function () {
  'use strict';

  var MONTHS_ID = ['Januari', 'Februari', 'Maret', 'April', 'Mei', 'Juni',
    'Juli', 'Agustus', 'September', 'Oktober', 'November', 'Desember'];
  // Indeks 0 = Minggu (mengikuti weekday dari backend).
  var WEEKDAYS_ID = ['Minggu', 'Senin', 'Selasa', 'Rabu', 'Kamis', 'Jumat', 'Sabtu'];
  var WEEKDAYS_SHORT = ['Min', 'Sen', 'Sel', 'Rab', 'Kam', 'Jum', 'Sab'];
  var PRAYERS = [
    ['imsak', 'Imsak'],
    ['fajr', 'Subuh'],
    ['sunrise', 'Terbit'],
    ['duha', 'Duha'],
    ['dhuhr', 'Dzuhur'],
    ['asr', 'Ashar'],
    ['maghrib', 'Maghrib'],
    ['isha', 'Isya']
  ];
  var HIJRI_MONTH_SHORT = ['Muh.', 'Saf.', 'Rab. Awal', 'Rab. Akhir',
    'Jum. Awal', 'Jum. Akhir', 'Rajab', 'Sya.', 'Ram.', 'Syawal',
    'Zulkai.', 'Zulhij.'];
  var CITIES = [
    ['Balikpapan', -1.24025, 116.87376, 480],
    ['Bandung', -6.9175, 107.6191, 420],
    ['Semarang', -6.9667, 110.4167, 420],
    ['Yogyakarta', -7.7956, 110.3695, 420],
    ['Surabaya', -7.2492, 112.7508, 420],
    ['Denpasar', -8.6705, 115.2126, 480],
    ['Makassar', -5.1477, 119.4327, 480],
    ['Medan', 3.5952, 98.6722, 420],
    ['Jayapura', -2.5338, 140.7181, 540]
  ];
  var YEAR_MIN = 1936;
  var YEAR_MAX = 2106;

  function $(id) { return document.getElementById(id); }
  function esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, function (c) {
      return { '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c];
    });
  }
  function cap(s) {
    s = String(s || '');
    return s ? s.charAt(0).toUpperCase() + s.slice(1) : s;
  }
  function pad2(n) { return (n < 10 ? '0' : '') + n; }
  function isoOf(date) {
    return date.getFullYear() + '-' + pad2(date.getMonth() + 1) + '-' + pad2(date.getDate());
  }
  function todayISO() { return isoOf(new Date()); }
  function nowSeconds() {
    var d = new Date();
    return d.getHours() * 3600 + d.getMinutes() * 60 + d.getSeconds();
  }

  // ---------- Tema (Chakra color mode) ----------
  function applyTheme(dark) {
    document.documentElement.classList.toggle('dark', dark);
    $('icon-moon').classList.toggle('hidden', dark);
    $('icon-sun').classList.toggle('hidden', !dark);
  }
  var storedTheme = null;
  try { storedTheme = localStorage.getItem('islamictool-theme'); } catch (e) { /* abaikan */ }
  var startDark = storedTheme ? storedTheme === 'dark'
    : window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches;
  applyTheme(startDark);
  $('theme-toggle').addEventListener('click', function () {
    var dark = !document.documentElement.classList.contains('dark');
    applyTheme(dark);
    try { localStorage.setItem('islamictool-theme', dark ? 'dark' : 'light'); } catch (e) { /* abaikan */ }
  });

  // ---------- Isi kontrol ----------
  var monthSelect = $('month-select');
  MONTHS_ID.forEach(function (name, i) {
    var opt = document.createElement('option');
    opt.value = String(i + 1);
    opt.textContent = name;
    monthSelect.appendChild(opt);
  });
  var yearSelect = $('year-select');
  for (var y = YEAR_MIN; y <= YEAR_MAX; y++) {
    var yopt = document.createElement('option');
    yopt.value = String(y);
    yopt.textContent = String(y);
    yearSelect.appendChild(yopt);
  }
  var citySelect = $('city-select');
  CITIES.forEach(function (c, i) {
    var opt = document.createElement('option');
    opt.value = String(i);
    opt.textContent = c[0];
    citySelect.appendChild(opt);
  });
  var customCity = document.createElement('option');
  customCity.value = 'custom';
  customCity.textContent = 'Kustom (koordinat di bawah)';
  citySelect.appendChild(customCity);

  var latInput = $('lat-input');
  var lngInput = $('lng-input');
  var tzSelect = $('tz-select');
  var tzInput = $('tz-input');

  function setCity(i) {
    var c = CITIES[i];
    latInput.value = String(c[1]);
    lngInput.value = String(c[2]);
    tzInput.value = String(c[3]);
    var preset = [420, 480, 540].indexOf(c[3]) >= 0 ? String(c[3]) : 'custom';
    tzSelect.value = preset;
    tzInput.disabled = preset !== 'custom';
  }
  setCity(0);

  // ---------- State ----------
  var nowDate = new Date();
  var state = {
    year: nowDate.getFullYear(),
    month: nowDate.getMonth() + 1,
    selectedISO: todayISO(),
    madhab: 0,
    data: null,
    selectedDay: null,
    backendMode: 'loading', // 'live' | 'static' | 'error'
    tomorrowFajr: null,
    todayPrayerDay: null,
    stripTomorrowFajr: null,
    lastMinute: -1
  };
  var cache = new Map();

  function readParams() {
    var lat = parseFloat(latInput.value);
    var lng = parseFloat(lngInput.value);
    var tz = tzSelect.value === 'custom'
      ? parseInt(tzInput.value, 10)
      : parseInt(tzSelect.value, 10);
    return {
      lat: isNaN(lat) ? -1.24025 : lat,
      lng: isNaN(lng) ? 116.87376 : lng,
      tz: isNaN(tz) ? 480 : tz,
      method: parseInt($('method-select').value, 10),
      madhab: state.madhab
    };
  }
  function cacheKey(year, month, p) {
    return [year, month, p.lat, p.lng, p.tz, p.method, p.madhab].join('|');
  }

  // ---------- Ambil data dari backend C++ ----------
  function fetchMonth(year, month, p) {
    var key = cacheKey(year, month, p);
    if (cache.has(key)) return cache.get(key);
    var url = '/api/month?year=' + year + '&month=' + month +
      '&lat=' + p.lat + '&lng=' + p.lng + '&tz=' + p.tz +
      '&method=' + p.method + '&madhab=' + p.madhab;
    var promise = fetch(url, { headers: { 'Accept': 'application/json' } })
      .then(function (res) {
        if (!res.ok) throw new Error('HTTP ' + res.status);
        return res.json();
      })
      .then(function (data) {
        state.backendMode = 'live';
        return data;
      })
      .catch(function () {
        // Fallback statis: hanya cocok bila bulan & parameternya sama persis.
        return fetch('./data.json').then(function (res) {
          if (!res.ok) throw new Error('data.json HTTP ' + res.status);
          return res.json();
        }).then(function (data) {
          var matches = data.year === year && data.month === month &&
            Math.abs(data.lat - p.lat) < 1e-4 && Math.abs(data.lng - p.lng) < 1e-4 &&
            data.tzMinutes === p.tz && data.method === p.method && data.madhab === p.madhab;
          if (!matches) {
            throw new Error('data.json statis tidak cocok dengan bulan/lokasi pilihan. Jalankan backend C++ (web/README.md) untuk bulan/lokasi ini.');
          }
          state.backendMode = 'static';
          return data;
        });
      });
    promise.catch(function () { cache.delete(key); });
    cache.set(key, promise);
    return promise;
  }

  function setBackendStatus(mode) {
    var dot = $('backend-dot');
    var text = $('backend-text');
    var colors = { live: '#38a169', static: '#dd6b20', error: '#e53e3e', loading: '' };
    if (mode === 'loading') {
      dot.style.backgroundColor = 'var(--chakra-text-muted)';
      text.textContent = 'Menghubungi backend…';
    } else if (mode === 'live') {
      dot.style.backgroundColor = colors.live;
      text.textContent = 'Backend C++ terhubung';
    } else if (mode === 'static') {
      dot.style.backgroundColor = colors.static;
      text.textContent = 'Data statis (backend mati)';
    } else {
      dot.style.backgroundColor = colors.error;
      text.textContent = 'Backend tidak terjangkau';
    }
  }

  function showError(message) {
    $('error-detail').textContent = message;
    var box = $('error-alert');
    box.classList.remove('hidden');
    box.classList.add('flex');
  }
  function hideError() {
    var box = $('error-alert');
    box.classList.add('hidden');
    box.classList.remove('flex');
  }

  // ---------- Label turunan tampilan (bukan perhitungan kalender) ----------
  function hijriPrimary(day) {
    if (day.ummAlQura) return { value: day.ummAlQura, source: 'Umm Al-Qura' };
    if (day.hijri) return { value: day.hijri, source: 'aritmetik' };
    return null;
  }
  function hijriText(h) {
    return h.day + ' ' + h.monthName + ' ' + h.year + ' H';
  }
  function javaneseText(j) {
    return cap(j.dintenName) + ' ' + cap(j.pasaranName) + ', ' +
      j.day + ' ' + cap(j.monthName) + ' ' + j.year + ' AJ';
  }
  function gregorianLong(day) {
    return WEEKDAYS_ID[day.weekday] + ', ' + day.gregorian.day + ' ' +
      MONTHS_ID[day.gregorian.month - 1] + ' ' + day.gregorian.year;
  }

  // ---------- Render kalender ----------
  function renderSkeleton() {
    var grid = $('calendar-grid');
    grid.setAttribute('aria-busy', 'true');
    grid.innerHTML = '';
    for (var i = 0; i < 28; i++) {
      var cell = document.createElement('div');
      cell.className = 'skeleton min-h-[4.5rem] rounded-card sm:min-h-[6.75rem]';
      cell.setAttribute('aria-hidden', 'true');
      grid.appendChild(cell);
    }
  }

  function renderCalendar(data) {
    $('calendar-title').textContent = MONTHS_ID[data.month - 1] + ' ' + data.year;
    var first = data.days[0];
    var last = data.days[data.days.length - 1];
    var hp = first && hijriPrimary(first);
    $('calendar-subtitle').textContent =
      (hp ? 'Mulai ' + hijriText(hp.value) + (hp.source === 'Umm Al-Qura' ? ' (Umm Al-Qura)' : '') : '') +
      (first && first.javanese ? ' · ' + cap(first.javanese.dintenName) + ' ' + cap(first.javanese.pasaranName) : '');

    var grid = $('calendar-grid');
    grid.setAttribute('aria-busy', 'false');
    grid.innerHTML = '';

    var blanks = (data.firstWeekday + 6) % 7; // grid mulai Senin
    for (var b = 0; b < blanks; b++) {
      var blank = document.createElement('div');
      blank.setAttribute('aria-hidden', 'true');
      blank.className = 'min-h-[4.5rem] sm:min-h-[6.75rem]';
      grid.appendChild(blank);
    }

    var today = todayISO();
    data.days.forEach(function (day) {
      var h = hijriPrimary(day);
      var btn = document.createElement('button');
      btn.type = 'button';
      btn.className = 'day-tile flex flex-col rounded-card border border-line bg-surface p-2 sm:p-2.5';
      var isSelected = day.date === state.selectedISO;
      var isToday = day.date === today;
      btn.setAttribute('aria-pressed', isSelected ? 'true' : 'false');
      var aria = gregorianLong(day) +
        (h ? ', ' + hijriText(h.value) + ' Hijriah' : '') +
        (day.javanese ? ', ' + javaneseText(day.javanese) : '');
      btn.setAttribute('aria-label', aria);

      var todayMarker = isToday
        ? '<span class="inline-flex items-center gap-1 text-[10px] font-bold text-accent-strong">' +
          '<span class="h-1.5 w-1.5 shrink-0 rounded-full bg-accent"></span>' +
          '<span class="hidden sm:inline">Hari ini</span></span>'
        : '';
      var pasaranBadge = day.javanese
        ? '<span class="hidden rounded bg-subtle px-1.5 py-0.5 text-[10px] font-semibold text-faint sm:inline-block">' +
          esc(cap(day.javanese.pasaranName)) + '</span>'
        : '';
      var topRow = '<span class="flex items-center justify-between gap-1">' +
        '<span class="text-[11px] font-medium ' + (day.weekday === 5 ? 'text-accent-strong' : 'text-faint') + '">' +
        esc(WEEKDAYS_SHORT[day.weekday]) + '</span>' +
        '<span class="flex items-center gap-1.5">' + todayMarker + pasaranBadge + '</span>' +
        '</span>';
      var bigDay = '<span class="mt-0.5 text-[22px] font-bold leading-6 sm:text-[26px] sm:leading-7 ' +
        (day.weekday === 5 ? 'text-accent-strong' : '') + '">' + day.gregorian.day + '</span>';
      // Hirarki tile: Hijriah tanpa tahun (tahun ada di subjudul + rincian)
      // supaya muat; mobile memakai singkatan bulan, teks dibiarkan wrap.
      var hijriLine = '<span class="text-[11px] font-semibold leading-tight text-accent-strong sm:text-xs">' +
        (h
          ? '<span class="sm:hidden">' + h.value.day + ' ' + esc(HIJRI_MONTH_SHORT[h.value.month - 1] || h.value.monthName) + '</span>' +
            '<span class="hidden sm:inline">' + esc(h.value.day + ' ' + h.value.monthName) + '</span>'
          : '—') +
        '</span>';
      var jawaLine = '<span class="mt-auto hidden pt-1 text-[10px] leading-tight text-faint sm:block sm:text-[11px]">' +
        esc(day.javanese ? (day.javanese.day + ' ' + cap(day.javanese.monthName) + ' ' + day.javanese.year + ' AJ') : 'Jawa —') +
        '</span>';
      btn.innerHTML = topRow + bigDay + hijriLine + jawaLine;
      btn.addEventListener('click', function () {
        state.selectedISO = day.date;
        renderCalendar(state.data);
        renderDetail(day);
      });
      grid.appendChild(btn);
    });
    void last;
  }

  // ---------- Render rincian + jadwal ----------
  function prayerStatus(day, key) {
    // Status hanya bermakna untuk hari ini (jam browser vs waktu backend).
    if (day.date !== todayISO() || !day.prayer) return { passed: false, next: false };
    var now = nowSeconds();
    var sec = day.prayer[key].seconds;
    return { passed: sec <= now, next: false };
  }

  function nextPrayerInfo(day) {
    if (!day || !day.prayer) return null;
    var now = nowSeconds();
    for (var i = 0; i < PRAYERS.length; i++) {
      var key = PRAYERS[i][0];
      if (key === 'sunrise') continue; // Terbit bukan sholat wajib berikutnya.
      var sec = day.prayer[key].seconds;
      if (sec > now) return { key: key, label: PRAYERS[i][1], secondsToday: sec, remaining: sec - now };
    }
    return null;
  }

  function renderPrayerList(day) {
    var list = $('prayer-list');
    list.innerHTML = '';
    $('prayer-empty').classList.toggle('hidden', !!day.prayer);
    if (!day.prayer) return;
    var next = day.date === todayISO() ? nextPrayerInfo(day) : null;
    var nextKey = next ? next.key : null;
    // Setelah Isya: berikutnya Subuh besok (diambil dari backend bila bisa).
    if (day.date === todayISO() && !next && state.tomorrowFajr) nextKey = '__tomorrow__';

    PRAYERS.forEach(function (entry) {
      var key = entry[0];
      var p = day.prayer[key];
      var st = prayerStatus(day, key);
      var isNext = key === nextKey;
      var li = document.createElement('li');
      li.className = 'flex items-center gap-3 py-2 ' + (isNext ? '-mx-2 rounded-chakra bg-accent-soft px-2' : '');
      var statusChip = isNext
        ? '<span class="rounded bg-accent px-1.5 py-0.5 text-[10px] font-bold text-accent-on">Berikutnya</span>'
        : '';
      li.innerHTML =
        '<span class="flex-1 text-sm ' + (st.passed && !isNext ? 'text-faint' : 'font-medium') + '">' + esc(entry[1]) + '</span>' +
        statusChip +
        '<span class="text-sm font-semibold tabular-nums ' + (st.passed && !isNext ? 'text-faint' : '') + '">' + esc(p.time) + '</span>';
      list.appendChild(li);
    });
  }

  function renderDetail(day) {
    state.selectedDay = day;
    state.tomorrowFajr = null;
    $('detail-gregorian').textContent = gregorianLong(day);

    var h = hijriPrimary(day);
    if (h) {
      $('detail-hijri').textContent = hijriText(h.value) + ' (' + h.source + ')';
      var alt = null;
      if (day.ummAlQura && day.hijri && day.hijri.day !== day.ummAlQura.day) alt = day.hijri;
      $('detail-hijri-alt').textContent = alt ? 'Hijriah aritmetik: ' + hijriText(alt) : '';
    } else {
      $('detail-hijri').textContent = 'Di luar rentang Hijriah';
      $('detail-hijri-alt').textContent = '';
    }

    if (day.javanese) {
      var j = day.javanese;
      $('detail-javanese').textContent = javaneseText(j);
      $('detail-javanese-alt').textContent =
        'Tahun ' + cap(j.yearName) + ' (windu ke-' + j.winduYear + ') · kurup ' +
        j.kurup + ' · neptu tahun ' + j.yearNeptu;
    } else {
      $('detail-javanese').textContent = 'Di luar rentang Jawa (1867–2106 AJ)';
      $('detail-javanese-alt').textContent = '';
    }

    $('detail-meta').textContent = state.data
      ? state.data.methodName + ' · ' + (state.data.madhab === 1 ? 'Hanafi' : "Syafi'i") +
        ' · ' + state.data.lat + ', ' + state.data.lng + ' · UTC' +
        (state.data.tzMinutes >= 0 ? '+' : '') + (state.data.tzMinutes / 60)
      : '';

    renderPrayerList(day);
    updateCountdown();

    // Bila sudah lewat Isya hari ini, ambil Subuh besok dari backend.
    if (day.date === todayISO() && day.prayer && !nextPrayerInfo(day)) {
      var t = new Date();
      t.setDate(t.getDate() + 1);
      var p = readParams();
      fetchMonth(t.getFullYear(), t.getMonth() + 1, p).then(function (data) {
        var target = isoOf(t);
        var found = null;
        data.days.forEach(function (d) { if (d.date === target) found = d; });
        if (found && found.prayer && state.selectedDay === day) {
          state.tomorrowFajr = found.prayer.fajr;
          renderPrayerList(day);
          updateCountdown();
        }
      }).catch(function () { /* hitung mundur besok tetap ditampilkan tanpa jam */ });
    }
  }

  function fmtCountdown(totalSeconds) {
    var s = Math.max(0, Math.floor(totalSeconds));
    return pad2(Math.floor(s / 3600)) + ':' + pad2(Math.floor((s % 3600) / 60)) + ':' + pad2(s % 60);
  }

  function updateCountdown() {
    var box = $('countdown-box');
    var day = state.selectedDay;
    if (!day || day.date !== todayISO() || !day.prayer) {
      box.classList.add('hidden');
      return;
    }
    box.classList.remove('hidden');
    var next = nextPrayerInfo(day);
    var label, timeStr, remaining;
    if (next) {
      label = next.label;
      timeStr = day.prayer[next.key].time;
      remaining = next.remaining;
    } else if (state.tomorrowFajr) {
      label = 'Subuh (besok)';
      timeStr = state.tomorrowFajr.time + ' besok';
      remaining = (86400 - nowSeconds()) + state.tomorrowFajr.seconds;
    } else {
      label = 'Subuh (besok)';
      timeStr = '—';
      remaining = 86400 - nowSeconds();
    }
    $('countdown-label').textContent = label;
    $('countdown-time').textContent = timeStr;
    $('countdown-value').textContent = fmtCountdown(remaining);
  }

  // Strip "berikutnya hari ini" di bawah kontrol (terlihat tanpa scroll
  // melewati kalender di mobile). Datanya hari ini dari backend yang sama.
  function updateTodayStrip() {
    var strip = $('today-strip');
    var day = state.todayPrayerDay;
    if (!day || !day.prayer) { strip.classList.add('hidden'); strip.classList.remove('flex'); return; }
    strip.classList.remove('hidden');
    strip.classList.add('flex');
    var next = nextPrayerInfo(day);
    var label, timeStr, remaining;
    if (next) {
      label = next.label;
      timeStr = day.prayer[next.key].time;
      remaining = next.remaining;
    } else if (state.stripTomorrowFajr) {
      label = 'Subuh (besok)';
      timeStr = state.stripTomorrowFajr.time;
      remaining = (86400 - nowSeconds()) + state.stripTomorrowFajr.seconds;
    } else {
      label = 'Subuh (besok)';
      timeStr = '—';
      remaining = 86400 - nowSeconds();
    }
    $('today-strip-label').textContent = label;
    $('today-strip-time').textContent = timeStr;
    $('today-strip-countdown').textContent = fmtCountdown(remaining);
  }

  function loadTodayStrip() {
    var p = readParams();
    var t = new Date();
    var target = isoOf(t);
    fetchMonth(t.getFullYear(), t.getMonth() + 1, p).then(function (data) {
      var found = null;
      data.days.forEach(function (d) { if (d.date === target) found = d; });
      state.todayPrayerDay = found;
      state.stripTomorrowFajr = null;
      updateTodayStrip();
      if (found && found.prayer && !nextPrayerInfo(found)) {
        var tomorrow = new Date();
        tomorrow.setDate(tomorrow.getDate() + 1);
        var tid = isoOf(tomorrow);
        fetchMonth(tomorrow.getFullYear(), tomorrow.getMonth() + 1, p).then(function (m2) {
          var f2 = null;
          m2.days.forEach(function (d) { if (d.date === tid) f2 = d; });
          if (f2 && f2.prayer && state.todayPrayerDay === found) {
            state.stripTomorrowFajr = f2.prayer.fajr;
            updateTodayStrip();
          }
        }).catch(function () { /* abaikan: strip tetap tampil tanpa jam besok */ });
      }
    }).catch(function () {
      state.todayPrayerDay = null;
      updateTodayStrip();
    });
  }

  // Tick 1 detik: perbarui hitung mundur; render ulang status tiap menit.
  setInterval(function () {
    updateTodayStrip();
    if (!state.selectedDay || state.selectedDay.date !== todayISO()) return;
    updateCountdown();
    var minute = Math.floor(nowSeconds() / 60);
    if (minute !== state.lastMinute) {
      state.lastMinute = minute;
      renderPrayerList(state.selectedDay);
    }
  }, 1000);

  // ---------- Muat bulan ----------
  function loadCurrentMonth() {
    var p = readParams();
    monthSelect.value = String(state.month);
    yearSelect.value = String(state.year);
    if (!state.data) renderSkeleton();
    setBackendStatus('loading');
    hideError();
    return fetchMonth(state.year, state.month, p).then(function (data) {
      state.data = data;
      setBackendStatus(state.backendMode);
      var found = null;
      data.days.forEach(function (d) { if (d.date === state.selectedISO) found = d; });
      if (!found) {
        found = data.days[0];
        state.selectedISO = found.date;
      }
      renderCalendar(data);
      renderDetail(found);
      loadTodayStrip();
    }).catch(function (err) {
      setBackendStatus('error');
      showError('Tidak bisa memuat data bulan ' + MONTHS_ID[state.month - 1] + ' ' + state.year +
        '. Jalankan backend C++ dari folder web/ (lihat web/README.md), lalu coba lagi. Rincian: ' + err.message);
      if (!state.data) {
        $('calendar-title').textContent = MONTHS_ID[state.month - 1] + ' ' + state.year;
        $('calendar-grid').setAttribute('aria-busy', 'false');
        $('calendar-grid').innerHTML = '';
      }
    });
  }

  function setView(year, month) {
    if (month < 1) { month = 12; year -= 1; }
    if (month > 12) { month = 1; year += 1; }
    if (year < YEAR_MIN || year > YEAR_MAX) return;
    state.year = year;
    state.month = month;
    loadCurrentMonth();
  }

  // ---------- Wiring kontrol ----------
  monthSelect.addEventListener('change', function () {
    setView(state.year, parseInt(monthSelect.value, 10));
  });
  yearSelect.addEventListener('change', function () {
    setView(parseInt(yearSelect.value, 10), state.month);
  });
  $('prev-month').addEventListener('click', function () { setView(state.year, state.month - 1); });
  $('next-month').addEventListener('click', function () { setView(state.year, state.month + 1); });
  $('today-btn').addEventListener('click', function () {
    var t = new Date();
    state.selectedISO = isoOf(t);
    setView(t.getFullYear(), t.getMonth() + 1);
  });
  $('retry-btn').addEventListener('click', function () {
    cache.clear();
    loadCurrentMonth();
  });

  citySelect.addEventListener('change', function () {
    if (citySelect.value !== 'custom') setCity(parseInt(citySelect.value, 10));
    loadCurrentMonth();
  });
  [latInput, lngInput].forEach(function (input) {
    input.addEventListener('change', function () {
      citySelect.value = 'custom';
      loadCurrentMonth();
    });
  });
  tzSelect.addEventListener('change', function () {
    var custom = tzSelect.value === 'custom';
    tzInput.disabled = !custom;
    if (!custom) {
      tzInput.value = tzSelect.value; // sinkron: jangan tampilkan offset lama
      loadCurrentMonth();
    }
  });
  tzInput.addEventListener('change', function () { loadCurrentMonth(); });
  $('method-select').addEventListener('change', function () { loadCurrentMonth(); });

  function paintMadhab() {
    var pairs = [[$('madhab-shafi'), 0], [$('madhab-hanafi'), 1]];
    pairs.forEach(function (pair) {
      var active = state.madhab === pair[1];
      pair[0].setAttribute('aria-checked', active ? 'true' : 'false');
      pair[0].className = 'h-9 flex-1 px-3 text-sm font-medium sm:flex-none ' +
        (active ? 'bg-accent text-accent-on' : 'bg-surface text-ink hover:bg-subtle');
    });
  }
  $('madhab-shafi').addEventListener('click', function () {
    if (state.madhab !== 0) { state.madhab = 0; paintMadhab(); loadCurrentMonth(); }
  });
  $('madhab-hanafi').addEventListener('click', function () {
    if (state.madhab !== 1) { state.madhab = 1; paintMadhab(); loadCurrentMonth(); }
  });
  paintMadhab();

  // Init
  monthSelect.value = String(state.month);
  yearSelect.value = String(state.year);
  citySelect.value = '0';
  loadCurrentMonth();
})();
