# Laporan Analisis Formal — Modul 4: GUI, Event-Driven & File I/O

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (GUI `tkinter` Python 3.13 + Parser CSV C++20)

---

## 1. Konteks, Rancangan & Verifikasi Otomatis

Modul 4 menambahkan lapisan presentasi desktop (`py/pinjamlab/app/view.py`, `workers.py`) dan persistensi berkas (`io/csv_store.py`, `io/json_store.py`, `cpp/include/pinjamlab/io/csv_parser.hpp`) di atas `CatalogService` & `domain/` **tanpa mengubah satu baris pun kode `domain/` atau `service/`**.

- **Verifikasi C++20 (`g++ 13.1.0 -std=c++20 -Wall -Wextra -Werror`):** `test_csv` **9/9 PASS**, 0 warning.
- **Verifikasi Python 3.13 (`pytest 9.1.1`):** **13/13 PASS** dalam 2.36s (`test_purity.py` 1/1, `test_roundtrip.py` 5/5, `test_view_logic.py` 7/7).
- **Transkrip Lengkap:** [`code/Module4/figures/m4_roundtrip_transcript.txt`](../code/Module4/figures/m4_roundtrip_transcript.txt).

---

## 2. Analisis Tugas (A1–A5)

### A1. Telusur Manual Satu Klik pada Fitur Orisinal (`Member Summary`)

Pengguna mengetik `"M-101"` di kolom *Member ID* lalu mengklik tombol **Member Summary**:

| Langkah | Pelaku | Aktivitas Nyata |
|---:|---|---|
| 1 | **OS (Windows)** | Mengirim pesan klik mouse kiri (`WM_LBUTTONDOWN`/`WM_LBUTTONUP`) ke jendela proses Python. |
| 2 | **Framework (`tkinter` / Tcl)** | Memasukkan event `<Button-1>` ke *Event Queue* UI thread. |
| 3 | **Framework (`mainloop()`)** | Mengambil event terdepan, mencocokkan koordinat ke widget `ttk.Button("Member Summary")`, dan men-dispatch callback `command=self._on_member_summary`. |
| 4 | **Kode Saya (`view._on_member_summary`)** | Membaca `self._member.get().strip()` → `"M-101"` (memeriksa tidak kosong). |
| 5 | **Kode Saya (`CatalogService.find_member`)** | Mencari `"M-101"` di `self._roster` ($O(1)$ dict lookup) → mengembalikan objek `Member("M-101", "Ayu Lestari", Role.STUDENT)` dengan `active_loans=1, max_loans=2`. |
| 6 | **Kode Saya (`view._show_ok`)** | Memperbarui `self._state = STATE_DONE` dan memanggil `self._status.configure(text="M-101 - Ayu Lestari (STUDENT): 1/2 active loans", foreground="green")` di **UI thread**. |
| 7 | **Framework (`mainloop()`)** | Handler kembali (`return`) dalam <1 ms; framework memproses event `<Expose>` dan melakukan **redraw** piksel teks hijau di layar. |

### A2. Bukti Diff Byte-Identical Parser CSV C++20 vs Python & Satu Kasus Perbedaan

Bukti SHA-256 byte-identical hasil `csv_dump` C++20 vs `python -m pinjamlab.tools.csv_dump`:
- `pathological.csv`: `D9ED7FC5E6C40E65A20453C79686F666A0F65C3E56BCEB6C1B737A433588E838` (**identik 100%**).
- `my-loans.csv`: `AC16B71FE312FE22ED53D3C8E8E592A579226C20785F3E2C10CF7BBD2B11A6CC` (**identik 100%**).

**Satu contoh input di mana keduanya bisa berbeda:** Berkas CSV yang dimulai dengan **UTF-8 BOM (`0xEF 0xBB 0xBF`)** (sering dihasilkan Excel *"Save as CSV UTF-8"*). Parser C++ memperlakukan 3 byte BOM sebagai bagian dari nama kolom pertama (`"\xEF\xBB\xBFloanId"`), sedangkan Python jika dibuka dengan `encoding="utf-8-sig"` akan mengupas BOM sehingga kolom pertama bersih menjadi `"loanId"` (atau pada **tanda kutip tak tertutup di EOF**, di mana C++ bisa mengembalikan error/sisa buffer berbeda dari perilaku toleran `csv.reader` Python).

### A3. Analisis Pengukuran Freeze Sebelum vs Sesudah

- **Sebelum (Blocking di UI Thread):** `load_loans()` memakan `2070.0 ms`, memblokir loop sehingga hanya **6 tick** tercatat dengan jeda maksimum **`2199.2 ms`** (UI membeku >2 detik).
- **Sesudah (Worker Thread + `queue.Queue` + `after`):** `load_loans()` tetap memakan ~`2070 ms`, namun berjalan di `daemon=True` worker thread. UI thread mencatat **35 tick** dengan jeda maksimum hanya **`139.9 ms`** (turun **15,7×**).
- **Mengapa total waktu impor tidak membaik dan mengapa itu hasil yang tepat:** Pemindahan ke worker thread bertujuan untuk **responsiveness (latensi UI)**, bukan *throughput* I/O disk (dan pada CPython, GIL tetap membatasi eksekusi bytecode paralel, sementara I/O melepas GIL). Total waktu yang tetap ~2 detik membuktikan tidak ada kerja yang dihilangkan secara curang — yang berubah adalah **UI thread tidak pernah disandera**.

### A4. Dua Kondisi Realistis yang Merusak Round-Trip

1. **Spreadsheet Menyimpan Ulang File sebagai Latin-1 / Windows-1252:** Asisten lab membuka `my-loans.csv` di Excel lalu menyimpannya kembali dalam encoding `cp1252`/Latin-1. Saat `load_loans(..., encoding="utf-8")` membacanya kembali, byte Latin-1 `0xFC` (`ü`) tidak valid di UTF-8 → memicu `UnicodeDecodeError`, atau bila dibaca sebaliknya sebagai Latin-1 menghasilkan mojibake permanen `"MÃ¼ller"`.
2. **ID Numerik Berawalan Nol atau Format Tanggal Bergantung Locale:** Jika ID anggota/aset berbentuk `"00123"` dibuka di spreadsheet atau parser yang menebak tipe otomatis, ia berubah menjadi integer `123` (kehilangan nol di depan); demikian pula tanggal `"01/03/2026"` yang tidak memakai ISO 8601 (`YYYY-MM-DD`) akan tertukar antara 1 Maret (`DD/MM/YYYY`) dan 3 Januari (`MM/DD/YYYY`) saat berpindah mesin antar-locale.

### A5. Panduan Persiapan Pertahanan Lisan (Viva)

- **Mengapa `queue.Queue` dan bukan `threading.Lock`:** `Lock` hanya melindungi data bersama, tetapi tetap tidak mengizinkan worker thread memanggil widget `tkinter` secara langsung (karena Tcl/Tk mewajibkan panggilan dari UI thread). `queue.Queue` memisahkan produsen (worker thread) dan konsumen (UI thread lewat `after(100, self._poll_import)`).
- **Baris penyentuh widget & thread-nya:** Seluruh `self._table.insert(...)` dan `self._status.configure(...)` hanya dipanggil di dalam `_on_borrow`, `_on_member_summary`, dan `_poll_import` — ketiganya dipicu oleh `mainloop()` / `after()`, sehingga **100% berjalan di UI thread**.
- **Telusur field `pathological.csv` karakter per karakter:** Pada `"Note with ""doubled quotes"" inside"`: `"` pembuka memindahkan state dari `START` → `IN_QUOTES`; setiap karakter disalin; `""` memindahkan `IN_QUOTES` → `QUOTE_IN_QUOTES` lalu bertemu `"` kedua sehingga menyisipkan satu `"` literal dan kembali ke `IN_QUOTES`; `"` penutup diikuti `,`/`\n` mengakhiri field.
- **Dampak jika `tkinter` diimpor di `service/`:** `CatalogService` tidak dapat dijalankan di server headless/CI tanpa display grafis, melanggar Dependency Rule Modul 3, dan merusak reusabilitas untuk CLI/SQLite di Modul 5.

---

## 3. Rubrik Penilaian Modul 4 (Verbatim RPS)

| Kriteria Penilaian | Bobot | Deskripsi Capaian Maksimal (Skor 4) |
|---|---:|---|
| Rancangan antarmuka (GUI) | **25%** | Tata letak rapi dengan container `grid()`, widget tree & state machine terdokumentasi, responsif saat resize. |
| Event handling | **25%** | Handler ringkas bebas logika bisnis, impor berat di worker thread + `queue`, widget hanya disentuh UI thread. |
| Penanganan berkas (file I/O) | **20%** | Parser CSV C++ benar untuk quoting/newline/CRLF, encoding eksplisit, path portabel, round-trip identik lintas bahasa. |
| Kebenaran & keberjalanan aplikasi | **20%** | Berjalan dari clone bersih, seluruh unit test lulus di kedua bahasa, freeze terbukti hilang dengan pengukuran. |
| Laporan/demo & ketepatan waktu | **10%** | Laporan terstruktur, screenshot & transkrip terlampir, analisis A1–A5 mendalam, `PREDICTION.md` sebelum run, viva terjawab. |
