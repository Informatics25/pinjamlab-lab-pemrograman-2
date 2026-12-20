# Rangkuman Praktikum — Modul 4: GUI, Pemrograman Berbasis Event & File I/O

**Repositori Kode:** [`code/Module4/`](../code/Module4/)  
**Lingkungan Terverifikasi:** Windows 11 (`win32`) · MinGW `g++ (GCC) 13.1.0` (`-std=c++20 -Wall -Wextra -Werror`) · Python `3.13.0` (`pytest 9.1.1`)

---

## Praktikum 1: Rancangan Layar, Data Seed & Refleksi Python 2 → 3

### 1.1 Tabel Binding Widget & Handler (`LoanDeskView`)

| Widget | Induk (`master`) | Posisi `grid()` | Ikatan Data (`StringVar` / State) | Handler / Aksi | Aturan Bisnis di View? |
|---|---|---|---|---|---|
| `Entry` Member ID | `form` (`ttk.Frame`) | `row=0, col=1` | `self._member` | Input teks | Tidak |
| `Entry` Asset Tag | `form` (`ttk.Frame`) | `row=1, col=1` | `self._tag` | Input teks | Tidak |
| `Entry` Days | `form` (`ttk.Frame`) | `row=2, col=1` | `self._days` (`"7"`) | Input teks | Tidak |
| `Button` Borrow | `form` (`ttk.Frame`) | `row=0..2, col=2` | — | `command=self._on_borrow` | Tidak (delegasi ke `CatalogService.borrow`) |
| `Button` Import | `form` (`ttk.Frame`) | `row=3, col=0` | — | `command=self._on_import` | Tidak (worker thread `ImportWorker`) |
| **`Button` Member Summary (Orisinal)** | `form` (`ttk.Frame`) | `row=3, col=1..2` | `self._member` | `command=self._on_member_summary` | Tidak (delegasi ke `CatalogService.find_member`) |
| `Entry` Filter | `filter_row` | `row=0, col=1` | `self._filter` (`trace_add`) | `self._on_filter_changed` | Tidak (delegasi ke `CatalogService.search`) |
| `Label` Status | `LoanDeskView` | `row=2, col=0` | `self._status` | Output pesan ok/error | Tidak |
| `Treeview` Loans | `LoanDeskView` | `row=3, col=0` | `("tag","member","days")` | Output tabel pinjaman | Tidak |
| `Listbox` Catalog | `LoanDeskView` | `row=4, col=0` | `self._catalog_box` | Output daftar filter | Tidak |

### 1.2 Mesin State View (Mencakup State Baru `STATE_FILTERING`)

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> DONE : _on_borrow() / _on_member_summary() sukses
    IDLE --> ERROR : validasi / CatalogService gagal
    IDLE --> WORKING : _on_import() mulai ImportWorker
    WORKING --> DONE : _poll_import() queue="done"
    WORKING --> ERROR : _poll_import() queue="error"
    DONE --> IDLE : selesai / reset
    IDLE --> FILTERING : _on_filter_changed() query tidak kosong
    FILTERING --> IDLE : _on_filter_changed() query dikosongkan
    FILTERING --> DONE : _on_borrow() / _on_member_summary() sukses
```

### 1.3 Dataset `my-loans.csv` (16 Baris Kasus Tepi)

Berkas [`code/Module4/sample-data/my-loans.csv`](../code/Module4/sample-data/my-loans.csv) berisi 16 baris yang mencakup:
- **Nama Unicode multi-byte:** `"Niño García, Unicode name"` (`L-106`), `"Müller, multi-byte name"` (`L-114`).
- **Pinjaman nol hari:** `L-103` (`days = 0`, *same-day return*).
- **Denda/durasi batas:** `L-105` (`days = 90`, `rate = 60000`).
- **Koma tersemat, tanda kutip ganda, & newline tersemat:** `"Chan, Wei Ling"` (`L-104`), `"Note with ""doubled quotes"" inside"` (`L-111`), dan `"Line one\nLine two embedded newline"` (`L-116`).

### 1.4 Refleksi Singkat Pemisahan `str`/`bytes` Python 2 → 3

Migrasi 12 tahun Python 2 → 3 tidak dapat diotomatiskan sepenuhnya oleh alat seperti `2to3` karena **tidak ada penganalisis statis yang bisa menebak niat pengembang** pada setiap literal `str` lama: apakah ia payload biner jaringan, path sistem berkas, atau teks manusia yang butuh `encoding="utf-8"`. Investasi 12 tahun itu memberi ekosistem Python jaminan tipe tegas (*"Unicode sandwich"*): byte mentah hanya hidup di batas I/O dan segala teks internal adalah Unicode valid, sehingga mojibake atau `UnicodeDecodeError` tidak lagi meledak acak jauh dari sumbernya. Pada kode Modul 1–3 kami, konversi implisit `int -> double -> int` pada `static_cast<int>(sum * 0.9)` di `EquipmentBundle::dailyFine()` berisiko memotong pecahan rupiah tanpa kebijakan pembulatan eksplisit; membuatnya eksplisit (mis. `(sum * 9) / 10` atau tipe `Money`) menambah sedikit kode namun menghilangkan ambiguitas presisi.

---

## Praktikum 2: Fitur Orisinal, Parser CSV C++20 & Isolasi `tkinter`

- **Fitur Orisinal (`app/view.py`):** Handler `_on_member_summary()` menampilkan ringkasan kuota anggota langsung dari `CatalogService.find_member()`, plus state `STATE_FILTERING` saat filter aktif. Diuji langsung tanpa membuka window pada `test_original_member_summary_handler_without_window` (`test_view_logic.py`).
- **Gerbang Kemurnian `tkinter`:** `test_purity.py::test_tkinter_appears_only_in_app` **PASS** (0 kemunculan `tkinter` di `domain/`, `service/`, maupun `io/`).
- **Parser & Writer CSV C++20 (`csv_parser.hpp`, `csv_writer.hpp`):** `test_csv` **9/9 PASS** tanpa warning; `csv_dump` C++20 dan modul `csv` Python menghasilkan keluaran **byte-identical** (SHA-256 cocok 100%) pada `pathological.csv` (`D9ED7FC5...3588E838`) maupun `my-loans.csv` (`AC16B71F...2B11A6CC`).

---

## Praktikum 3: Perbandingan Wajib & Pencocokan `PREDICTION.md`

### Tabel 1 — Responsiveness: Blocking vs Threaded (`measure_freeze`, 300.000 baris)

**Spesifikasi Mesin:** Windows 11 (`win32`) · Python `3.13.0` · `tkinter` Tcl/Tk · MinGW `g++ 13.1.0`.

| Metrik Responsiveness | Blocking (di UI Thread) | Threaded (`daemon=True` + `Queue` + `after`) | Selisih / Makna |
|---|---:|---:|---|
| **1. Total waktu `load_loans()`** | `2070.0 ms` | `~2070.0 ms` (pekerjaan sama) | Total waktu I/O **tidak berubah** — thread membebaskan UI, bukan mempercepat disk. |
| **2. Jeda terpanjang antar-tick (*max gap*)** | **`2199.2 ms`** | **`139.9 ms`** | Turun **15,7×**; freeze >2 detik hilang total. |
| **3. Jumlah tick UI tercatat** | **`6 ticks`** | **`35 ticks`** | Event loop tetap berputar **5,8× lebih banyak** selama impor berjalan. |
| **4. Status respons window** | Membeku ("Not Responding") | Responsif (redraw & klik tetap berjalan) | Aturan *"Jangan blokir UI thread"* terbukti terukur. |

### Tabel 2 — Parser CSV C++20 Buatan Tangan vs Modul `csv` Python (`pathological.csv`)

| Dimensi Perbandingan | Parser CSV C++20 (`csv_parser.hpp`) | Modul `csv` Python (`csv.reader` / `_csv`) |
|---|---|---|
| **Baris kode logika** | ~85 baris state machine 4 state | 1 baris `import csv` (implementasi CPython `_csv` ~1.700 baris C) |
| **Field di-parsing benar (`pathological.csv`)** | 100% (identik byte-per-byte, SHA-256 `D9ED7FC5...`) | 100% (identik byte-per-byte, SHA-256 `D9ED7FC5...`) |
| **Kasus tepi ditangani** | Koma tersemat, `""` escaped quote, newline tersemat, CRLF `\r\n`, UTF-8 pass-through | Seluruh RFC 4180 + banyak dialek (`excel`, `unix`, delimiter kustom) |
| **Titik lebih mudah salah** | Rawannya lupa strip `\r` sebelum `\n`, salah handle EOF di dalam kutip, atau UTF-8 BOM | Lupa `newline=""` saat `open()` di Windows (menambah baris kosong ganda) & lupa `encoding="utf-8"` |

### Pencocokan Jujur terhadap `PREDICTION.md`

- **Fidelitas Round-Trip (`test_roundtrip.py` 5/5 PASS):** Prediksi **100% cocok** — CSV mentah mengubah `days=7` menjadi `"7"` (`str`) dan `True`/`None` menjadi `"True"`/`""`; JSON mempertahankan `int`, `bool`, dan `None`, namun langsung melempar `TypeError` saat mencoba men-serialisasi `datetime.date(2026, 3, 1)` tanpa konverter ISO 8601 eksplisit.
- **Responsiveness:** Prediksi bahwa total waktu impor tidak membaik (tetap ~2 detik) dan *max gap* anjlok drastis (`2199.2 ms → 139.9 ms`) **terbukti tepat**. Transkrip lengkap tersimpan di [`code/Module4/figures/m4_roundtrip_transcript.txt`](../code/Module4/figures/m4_roundtrip_transcript.txt).
