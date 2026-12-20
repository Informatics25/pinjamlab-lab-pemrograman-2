# Studi Pendahuluan — Modul 4: GUI, Pemrograman Berbasis Event & File I/O

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (Desktop GUI `tkinter`, Worker Thread + `queue.Queue`, & File I/O C++20 ↔ Python 3.12)  
**Sub-CPMK-5:** Mampu membangun antarmuka (*GUI/event-driven*) & penanganan berkas (*file I/O*).

---

## Q1. Model Berbasis Event (*Event-Driven Programming*)

### (a) Apa yang Dilakukan `mainloop()`?

`mainloop()` adalah **event loop tak terbatas** milik framework GUI (`tkinter` / Tcl) yang mengambil kendali alur eksekusi (*Inversion of Control*). Selama window masih terbuka, `mainloop()` tidur di dalam OS menunggu event, mengambil satu event dari *event queue*, mencari handler terdaftar, menjalankannya, lalu menggambar ulang (*redraw*) layar. Baris kode setelah `mainloop()` **tidak pernah dieksekusi sampai window utama ditutup**, karena `mainloop()` hanya mengembalikan kontrol saat event keluar (*window destroy*) diproses.

### (b) Definisi & Siklus Event Loop (Kode Framework vs Kode Anda)

- **Event:** Pesan masukan dari OS atau timer (mis. `<Button-1>`, `<KeyPress>`, `<Expose>`, `<Configure>`).
- **Event Queue:** Antrean FIFO di dalam OS/framework yang menampung event masuk secara berurutan.
- **Handler (Callback):** Fungsi/metode yang Anda daftarkan (via `command=` atau `bind()`) untuk merespons event tertentu.
- **Dispatch:** Proses framework mencocokkan event terdepan dengan widget target dan memanggil handler-nya.

```mermaid
flowchart LR
    S1["1. Tunggu\n(Framework: tidur di OS)"] --> S2["2. Ambil 1 Event\n(Framework: pop Event Queue)"]
    S2 --> S3["3. Dispatch\n(Framework: cari widget & handler)"]
    S3 --> S4["4. Jalankan Handler\n(KODE ANDA: _on_borrow / _on_summary)\nLoop terblokir sampai return!"]
    S4 --> S5["5. Redraw Layar\n(Framework: cat ulang piksel)"]
    S5 --> S1
```

### (c) Dampak Handler yang Memakan Waktu 11 Detik (Perspektif Event Queue)

Selama 11 detik handler berjalan pada Langkah 4, loop **berhenti berputar di Langkah 4** dan tidak pernah kembali ke Langkah 2 atau Langkah 5:
- Semua event baru (`<Button-1>`, `<KeyPress>`, `<Configure>` resize, `<Expose>` redraw, klik tombol tutup `X`) **terus menumpuk di Event Queue** tanpa pernah diambil.
- Pengguna melihat tombol tetap tertekan, window berubah putih/kosong saat digeser, tidak bisa ditutup, dan OS menampilkan status **"Not Responding"** (setara dialog **ANR 5 detik** di Android).

---

## Q2. Thread dan UI

### (a) Aturan UI Thread & Kelas Bug Jika Dilanggar

**Aturan Universal GUI:** *Hanya UI thread (main thread yang menciptakan widget) yang boleh membaca atau memodifikasi widget.*

Melanggarnya (worker thread memanggil `self._table.insert(...)` langsung) adalah **data race / race condition** pada struktur memori internal widget (Tcl/Tk bukan *thread-safe*). Saat pengujian singkat sering "tampak berhasil" karena jendela tabrakan *timing* antar-thread sempit, namun di produksi memicu tampilan korup acak atau *segmentation fault* tanpa stack trace yang jelas.

### (b) Pola `queue.Queue` + `after()`

```text
[Worker Thread (daemon=True)]              [UI / Main Thread (mainloop)]
  baca & parse 5.000 baris CSV               tetap bebas menangani klik & redraw!
       │                                            │
       ▼                                            │ setiap 100 ms:
  queue.put(("done", loans)) ──▶ [queue.Queue] ◀─── self.after(100, self._poll_import)
                                 (thread-safe)      queue.get_nowait() -> update Treeview!
```

**Thread yang membaca queue:** **UI thread** (melalui callback `after(100, self._poll_import)` yang dijadwalkan di event loop), karena hanya UI thread yang legal menyentuh widget `Treeview` dan `Label`.

### (c) Kesamaan dengan Web Worker pada Peramban

JavaScript di tab browser juga berjalan pada satu event loop di main thread; **Web Worker** dilarang keras menyentuh DOM dan wajib mengirim pesan lewat `postMessage()`. Alasan fundamentalnya identik dengan `tkinter`, Qt, Swing, dan Android: membuat seluruh struktur pohon widget/DOM menjadi *lock-free/thread-safe* dari banyak thread secara bersamaan akan menambah kompleksitas, overhead lock di setiap render frame, dan risiko *deadlock* — sehingga arsitektur *single-threaded UI + message queue* menjadi standar industri.

---

## Q3. File, Path, dan Encoding Karakter

### (a) Perbedaan Byte vs Karakter — Representasi `"Müller"` dalam UTF-8

- **Karakter:** Simbol abstrak dengan **Unicode Code Point** (mis. `ü` = `U+00FC`).
- **Byte:** Angka 8-bit (`0x00`–`0xFF`) di disk/memori; **encoding** (UTF-8, Latin-1, UTF-16) adalah aturan pemetaan code point ↔ byte `[U3, Bab 4]`.

| Karakter | `M` | `ü` (`U+00FC`) | `l` | `l` | `e` | `r` | **Total** |
|---|---|---|---|---|---|---|---|
| **Byte UTF-8 (Hex)** | `4D` | `C3 BC` (2 byte) | `6C` | `6C` | `65` | `72` | **7 byte, 6 karakter** |

Di Python, `len("Müller") == 6` (karakter), sedangkan di C++ `std::string("Müller").size() == 7` (byte).

### (b) Dekode UTF-8 sebagai Latin-1 (Mojibake Tanpa Exception)

Latin-1 (ISO-8859-1) memetakan setiap nilai byte tunggal `0x00–0xFF` secara langsung ke code point `U+0000–U+00FF`:
- `4D` → `M`
- `C3` → `Ã` (`U+00C3`)
- `BC` → `¼` (`U+00BC`)
- `6C 6C 65 72` → `ller`

Hasilnya: **`"MÃ¼ller"`** (*mojibake*). **Tidak ada exception yang dilempar** karena Latin-1 menerima seluruh 256 kemungkinan byte sebagai karakter valid — menghasilkan korupsi data yang senyap!

### (c) Mengapa `open(path)` Tanpa `encoding=` adalah Bug Portabilitas & Perilaku `std::ifstream`

Di Python, `open(path)` tanpa `encoding="utf-8"` memakai *default* sistem operasi (`cp1252` di Windows, `utf-8` di Linux/macOS), sehingga file yang sama rusak saat dibuka di OS berbeda. Sementara itu, `std::ifstream` C++ **tidak mengetahui apa pun soal encoding** — ia hanya membaca aliran byte mentah (`char`), sehingga UTF-8 ditegakkan lewat konvensi & fungsi parser `[U1, Bab 11]`.

### (d) Dua Alasan Memakai `pathlib.Path` / `std::filesystem::path`

1. **Portabilitas Separator OS:** Operator `/` pada `Path` dan `std::filesystem::path` otomatis menyesuaikan `\` (Windows) vs `/` (POSIX) tanpa menghasilkan separator ganda atau rusak lintas OS.
2. **Normalisasi & Resolusi Relatif Aman:** Memudahkan resolusi relatif terhadap akar proyek (`Path(__file__).resolve().parents[2]`) sehingga bebas dari *hardcoded absolute path* (`C:\Users\...`) yang gagal di mesin rekan praktikum.

---

## Q4. Serialisasi dan Round-Trip

### (a) Definisi Round-Trip Tanpa Kehilangan (*Lossless Round-Trip*)

**Lossless round-trip** terjadi jika objek yang diserialisasi ke file lalu dideserialisasi kembali menghasilkan objek yang **sama persis baik nilai maupun tipenya**:
```python
save_loans(path, original_loans)
reloaded_loans = load_loans(path)
assert reloaded_loans == original_loans
assert all(type(a.days) is type(b.days) and type(a.due_date) is type(b.due_date)
           for a, b in zip(original_loans, reloaded_loans))
```

### (b) Fidelitas Tipe CSV vs JSON pada `Loan`

- **CSV:** Format teks datar tanpa skema tipe — **semua field dibaca kembali sebagai `str`**. `loan_id` (`str`) bertahan langsung, sedangkan `days` (`int`), `rate` (`int`), `due_date` (`date` ISO 8601), dan `returned` (`bool`) **hilang tipenya** bila pembaca tidak melakukan konversi eksplisit (`int()`, `date.fromisoformat()`, parsing `"true"`/`"false"`).
- **JSON:** Mempertahankan tipe primitif **`str`, `int`, dan `bool`** secara native, **tetapi tetap tidak memiliki tipe tanggal (`date`)** — tanggal ISO 8601 (`"2026-03-01"`) kembali sebagai `str` kecuali dikonversi kembali lewat `date.fromisoformat()`.

### (c) Tiga Kasus Tepi CSV yang Memaksa Aturan Quoting (RFC 4180)

| Kasus Tepi | Nilai Asli | Keluaran CSV yang Sah (RFC 4180) |
|---|---|---|
| 1. Koma tersemat | `Chan, Wei Ling` | `"Chan, Wei Ling"` |
| 2. Tanda kutip ganda tersemat | `Note with "doubled" quotes` | `"Note with ""doubled"" quotes"` |
| 3. Baris baru tersemat (`\n`) | `Line one\nLine two` | `"Line one\nLine two"` |

---

## Q5. Insiden Rekayasa Nyata: Pemisahan `str`/`bytes` Python 2 → 3 (2008–2020)

### (a) Latar Belakang Migrasi 12 Tahun

Python 3.0 dirilis **Desember 2008** dan Python 2 mencapai *End-of-Life* pada **1 Januari 2020**. Perubahan paling memecah ekosistemnya adalah memisahkan tipe **`str` (teks Unicode)** dan **`bytes` (byte mentah)**. Perubahan ini tidak bisa dibuat *backward-compatible* karena di Python 2 satu tipe `str` merangkap keduanya, sehingga setiap pustaka jaringan, file I/O, dan web harus memutuskan secara eksplisit di batas I/O (*"Unicode sandwich"*: decode di pintu masuk, proses sebagai `str`, encode di pintu keluar `[U3, Bab 4]`).

### (b) Bagaimana Konversi Implisit ASCII Memicu `UnicodeDecodeError`

Di Python 2, menggabungkan `str` (byte) dan `unicode` memicu konversi implisit memakai codec **ASCII**. Selama pengujian hanya memakai teks Inggris (ASCII 0–127), kode berjalan mulus; begitu bertemu nama pengguna non-ASCII (`"Niño"`, `"Müller"`), Python 2 meledak dengan `UnicodeDecodeError: 'ascii' codec can't decode byte 0xc3` jauh di dalam fungsi pemformatan yang tidak ada hubungannya dengan pembacaan file.

### (c) Pelajaran Rekayasa tentang Tipe (Hubungan dengan `Result<T>` Modul 3)

Membuat batas tipe eksplisit (`bytes` vs `str` di Python 3, sama seperti `Result<T>` vs `T` di Modul 3) memaksa kegagalan muncul **secara keras, lokal, dan langsung di batas (*fail-fast at the boundary*)** saat `.decode("utf-8")` dipanggil, alih-alih menjadi korupsi data senyap atau ledakan jauh di hilir `[P2, Bab 22–23]`.

### (d) Titik Konversi Implisit di Kode Modul 1–3

Pada Modul 1–2 (`EquipmentBundle::dailyFine()`), ekspresi `static_cast<int>(sum * 0.9)` melakukan konversi implisit `int -> double` lalu pemotongan (*truncation*) ke `int`. Pada tarif ganjil (mis. Rp 33.333), konversi implisit ini diam-diam membuang pecahan rupiah tanpa kebijakan pembulatan eksplisit; menggantinya dengan aritmetika integer eksplisit `(sum * 9) / 10` atau tipe `Money` menghilangkan ambiguitas *floating-point*.

---

## Daftar Pustaka Wajib

- **[U1]** Stroustrup, B. (2022). *A Tour of C++* (3rd ed.), Bab 11 (Input and Output / Filesystem).
- **[U3]** Ramalho, L. (2022). *Fluent Python* (2nd ed.), Bab 4 (*Unicode Text versus Bytes*).
- **[P2]** Martin, R. C. (2017). *Clean Architecture*, Bab 22–23 (*The Clean Architecture* & *Presenters and Humble Objects*).
- **[PYDOC]** Dokumentasi Resmi Python 3.12: `tkinter`, `queue`, `threading`, `csv`, `json`, `pathlib`, dan PEP 540.
