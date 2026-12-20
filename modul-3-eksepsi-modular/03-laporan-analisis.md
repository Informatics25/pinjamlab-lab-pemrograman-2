# Laporan Analisis Formal — Modul 3: Penanganan Eksepsi & Pemrograman Modular

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (Arsitektur 4 Layer: `app -> service -> io -> domain`)

---

## 1. Ringkasan Verifikasi Otomatis (100% PASS)

- **Gerbang Kemurnian `domain/`:** C++20 = **0 pelanggaran** · Python 3.13 = **0 pelanggaran**.
- **C++20 (`g++ 13.1.0 -std=c++20 -Wall -Wextra -Werror`):** `test_errors` (**11/11**) + `test_raii` (**4/4**) + `test_result` (**6/6**) + `test_app` (**1/1** golden-file `expected-output.txt` byte-for-byte) = **22/22 PASS**, 0 warning, CLI exit code **`1`**.
- **Python 3.13 (`pytest 9.1.1`):** **24/24 PASS** dalam 0.23s.

---

## 2. Analisis Tugas (A1–A5)

### A1. Telusur Manual Satu Baris `bad-requests.csv` (Baris 9: `LP-003,M-102,7`) & Stack Unwinding

1. **`io/CsvReader::read()`** membaca baris 9 → `RawRow{lineNumber=9, tag="LP-003", memberId="M-102", daysRaw="7"}`.
2. **`io/Validator::validate()`** memeriksa format (`tag` & `memberId` tidak kosong, `7` adalah integer positif) → mengembalikan `Result<LoanRequest>::success(...)`.
3. **`app/runCatalogue()`** memanggil `svc.tryBorrow("LP-003", "M-102", 7)` → memanggil `svc.borrow(...)`.
4. **`service/LoanService::borrow()`** melewati guard tag (`LP-003` ada), member (`M-102` ada), durasi (`7 <= 90`), ketersediaan (`LP-003` available), lalu gagal pada guard kuota (`M-102` sudah 2/2) → **`throw QuotaExceeded(2, 2);`**.
5. **Stack Unwinding:**
   - Frame `borrow()` ditinggalkan (tidak ada mutasi yang terjadi).
   - Frame `tryBorrow()` hanya menangkap `EquipmentUnavailable` → `QuotaExceeded` melintas tak tersentuh.
   - Frame `runCatalogue()` menangkap `catch (const LoanError& e)` → `e.what()` menghasilkan `"Loan quota exceeded: 2 active, limit 2"`.
6. **`io/ReportWriter::rejectedLine(9, e.what())`** mencetak ke `stderr`:
   ```text
   row 9: Loan quota exceeded: 2 active, limit 2
   ```
   (Identik 100% dengan baris 9 pada `sample-data/expected-output.txt`, exit code `1`).

### A2. Bukti Kecocokan `Result<T>` vs Throwing & Status Defect B (Memori Jalur Error)

- `test_result.cpp` (6/6 PASS) & `test_result.py` (8/8 PASS) membuktikan `Validator` (`Result`) dan `parseDaysOrThrow` menghasilkan hasil identik pada semua input valid maupun invalid (`abc`, `-3`, `0`), serta `tryBorrow()` menghasilkan hasil identik dengan `borrow()` untuk `EquipmentUnavailable`.
- `test_raii.cpp` (4/4 PASS) & `test_cleanup.py` (4/4 PASS) membuktikan `TxnGuard` dan `@contextmanager txn_guard` otomatis me-rollback transaksi saat exception menjalar. *(Catatan toolchain: MinGW GCC 13.1.0 tidak menyertakan `libasan`, sehingga kebebasan leak jalur error diverifikasi dengan `TxnGuard` rollback & RAII destructor trace).*

### A3. Pembelaan Satu Node Hirarki (`ReservationConflict`) — Pro & Kontra

- **Argumen Pembelaan (Mengapa Exception, bukan `Result`):** `ReservationConflict(tag, reservedBy, untilDate)` membawa 3 data konteks terstruktur (`tag`, `reservedBy`, `untilDate`) agar `app` dapat menampilkan kapan alat kembali tersedia. Ia melanggar kebijakan prioritas reservasi dan biasanya perlu menjalar melewati beberapa lapisan hingga UI/CLI (`app`) tanpa memaksa setiap fungsi perantara menyalurkan tipe error tambahan.
- **Argumen Sebaliknya (Kontra):** Jika sistem sering menerima permintaan peminjaman untuk barang yang sudah direservasi (rutin di operasi normal) dan pemanggil langsung (`service`) selalu menawarkan penjadwalan ulang otomatis, maka `ReservationConflict` juga bisa masuk akal sebagai `Result<Loan>`.
- **Alasan Penolakan Posisi Sebaliknya:** Dalam pipeline batch PinjamLab Modul 3, tidak ada mekanisme penjadwalan ulang otomatis di `service`; satu-satunya tindakan adalah melaporkan konflik beserta tanggal berakhir reservasi di lapisan `app/runner`, sehingga exception bertipe lebih bersih daripada mencampur 2 jalur error.

### A4. Dua Kondisi Realistis Saat Refactor `Result<T>` Tidak Membantu

1. **Kegagalan Jauh di Dalam *Call Chain* (5+ Frame):** Jika error terjadi di lapisan bawah tetapi hanya lapisan paling atas yang bisa menanganinya, `Result<T>` memaksa setiap fungsi perantara menulis boilerplate `if (!r.ok()) return Result::failure(r.error());` (polusi *error propagation* di seluruh call stack).
2. **Konstruktor C++ & Operator Overloading:** Konstruktor tidak memiliki *return value* sehingga tidak dapat mengembalikan `Result<T>` (memerlukan *factory method* statis tambahan); demikian pula bahasa tanpa `[[nodiscard]]` membuat `Result` mudah diabaikan secara tidak sengaja.

### A5. Panduan Persiapan Pertahanan Lisan (Viva)

- **Diff error ditelan & test-first:** Tunjukkan mengapa menulis test gagal terlebih dahulu memastikan test benar-benar menangkap bug sebelum perbaikan diterapkan.
- **Baris cleanup jalur error:** `txn_guard.hpp` (`~TxnGuard() noexcept` memanggil `db_.rollback()`) yang dijalankan otomatis oleh *stack unwinding* C++, vs blok `except Exception: db.rollback(); raise` pada `txn_guard.py` yang dijalankan oleh protokol `__exit__` blok `with`.
- **Dampak jika `domain/` meng-import `CsvReader`:** Melanggar gerbang kemurnian `run_tests.sh` (build gagal dengan exit code `3`), memutus reusabilitas `domain/` di Modul 4 (GUI) dan Modul 5 (SQLite), serta membuat unit test domain bergantung pada sistem berkas.

---

## 3. Rubrik Penilaian Modul 3 (Verbatim RPS)

| Kriteria Penilaian | Bobot | Deskripsi Capaian Maksimal (Skor 4) |
|---|---:|---|
| Strategi penanganan eksepsi (custom, resource cleanup) | **30%** | Hirarki eksepsi kustom beralasan jelas, membawa data konteks; cleanup terjamin di jalur error (RAII / `with`), nol error ditelan. |
| Modularitas & pemisahan tanggung jawab (layer, SRP) | **30%** | Pemisahan `domain/service/io/app` konsisten, dependency rule dipatuhi & diuji otomatis, SRP diterapkan. |
| Ketangguhan & kebenaran program | **20%** | Setiap baris buruk gagal dengan pesan tepat & exit code benar; semua unit test lulus di kedua bahasa; bebas leak jalur error. |
| Kualitas & kerapian kode | **10%** | Mengikuti pedoman modern C++20 dan PEP 8, penamaan bermakna, tidak ada duplikasi. |
| Laporan/demo & ketepatan waktu | **10%** | Laporan terstruktur, analisis A1–A5 mendalam, `PREDICTION.md` sebelum implementasi, viva terjawab. |
