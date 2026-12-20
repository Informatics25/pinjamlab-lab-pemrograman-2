# Rangkuman Praktikum — Modul 3: Penanganan Eksepsi & Pemrograman Modular

**Repositori Kode:** [`code/Module3/`](../code/Module3/)  
**Toolchain Terverifikasi:** MinGW `g++ (GCC) 13.1.0` (`-std=c++20 -Wall -Wextra -Werror`) · Python `3.13.0` (`pytest 9.1.1`)

---

## Lab 1: Analisis Mode Kegagalan, `my-bad-requests.csv` & Refleksi Ariane 5

### 1.1 Perluasan Tabel Mode Kegagalan (Termasuk 3+ Mode Baru)

| Guard / Kondisi | Tipe Kegagalan | Exception / `Result<T>` | Lapisan Penangkap | Pesan Persis |
|---|---|---|---|---|
| Format CSV (`tag`/`member` kosong, `days` non-angka / `<= 0` / desimal `7.5`) | Input boundary invalid | **`Result<LoanRequest>`** | `app/runner` | `days is not a number: 7.5` |
| Tag tidak ditemukan / case tidak cocok (`lp-001`) | `UnknownAssetTag(tag)` | Exception | `app/runner` | `Unknown asset tag: lp-001` |
| Durasi melebihi batas kebijakan (`> 90`, mis. `91`) | `InvalidLoanDuration(days, 90)` | Exception | `app/runner` | `Loan duration exceeds maximum: 91 > 90` |
| Alat sedang dipinjam (`LP-002`) | `EquipmentUnavailable(tag)` | **`Result<Loan>`** via `tryBorrow()` (Lab 3.1) | `service` / `app/runner` | `Equipment already on loan: LP-002` |
| **Baru 1:** Alat sedang direservasi anggota lain | **`ReservationConflict(tag, reservedBy, untilDate)`** | Exception | `app/runner` | `Reservation conflict on LP-001: reserved by M-103 until 2026-12-31` |
| **Baru 2:** Denda tertunggak mencapai plafon Rp 200.000 | **`FineCapReached(currentFine, maxCap)`** | Exception | `app/runner` | `Fine cap reached: Rp 250000 >= max Rp 200000` |
| **Baru 3:** Kuota peminjaman aktif terlampaui | `QuotaExceeded(active, limit)` | Exception | `app/runner` | `Loan quota exceeded: 2 active, limit 2` |

### 1.2 Bring-Your-Own-Input (`my-bad-requests.csv`)

5 baris baru di [`code/Module3/sample-data/my-bad-requests.csv`](../code/Module3/sample-data/my-bad-requests.csv) + [`my-expected-output.txt`](../code/Module3/sample-data/my-expected-output.txt) terbukti cocok byte-per-byte di C++20 (`test_errors`) maupun Python (`test_errors.py`) dengan exit code `1`.

### 1.3 Refleksi Insiden Ariane 5 Flight 501 (4 Juni 1996)

Berdasarkan laporan **ESA Inquiry Board (Lions et al., 19 Juli 1996)**, perubahan tunggal yang paling mungkin menyelamatkan Flight 501 adalah **menonaktifkan fungsi alignment SRI segera setelah lepas landas** (karena fungsi itu sudah menjadi *dead code* pasca-peluncuran dan hanya dipertahankan demi kenyamanan operasional Ariane 4), dibandingkan dua alternatif lainnya (sekadar menambah `try/catch` yang menelan *Operand Error* atau memperlebar integer ke 32-bit tanpa meninjau ulang asumsi pemakaian ulang). Analogi langsungnya di kode kami adalah larangan `catch (...) {}` kosong atau menangkap error di lapisan `io`/`service` yang tidak mampu menindaklanjutinya — setiap kegagalan wajib menjalar hingga `app/runner` yang mencetak baris buruk ke `stderr` dan mengembalikan exit code `1`.

---

## Lab 2: Subclass Orisinal, `Result<T>`, `TxnGuard` & Diagnosis Defect A/B

- **2 Subclass `LoanError` Orisinal:** `ReservationConflict(tag, reservedBy, untilDate)` dan `FineCapReached(currentFine, maxCap)` di [`loan_error.hpp`](../code/Module3/cpp/include/pinjamlab/domain/loan_error.hpp) & [`loan_error.py`](../code/Module3/py/pinjamlab/domain/loan_error.py).
- **Primitif `Result<T>` & `TxnGuard`/`@contextmanager`:** Terverifikasi **6/6 PASS** (`test_result`), **4/4 PASS** (`test_raii` / `test_cleanup`) bahwa `TxnGuard` dan `txn_guard` me-rollback transaksi pada jalur normal tanpa commit maupun jalur exception.
- **Defect A (Error Ditelan) & Defect B (Leak Error Path):**
  - Golden-file `bad-requests.csv` (10 baris) menghasilkan keluaran identik byte-per-byte dengan `expected-output.txt` dan **exit code `1`** di kedua bahasa.
  - *Catatan ASan Toolchain:* MinGW GCC 13.1.0 tidak menyertakan `libasan` (`ld.exe: cannot find -lasan`); sesuai `AGENTS.md` §2 dan fallback resmi Modul 3, kebebasan leak jalur error dibuktikan melalui `TxnGuard` rollback & `std::unique_ptr` RAII live-object trace (**0 leak**).

---

## Lab 3: Refactor `EquipmentUnavailable`, 4 Layer & Dua Tabel Pembanding Wajib

### 3.1 Pencocokan Refactor `EquipmentUnavailable` terhadap [`PREDICTION.md`](PREDICTION.md)

Implementasi `tryBorrow()` / `try_borrow()` (mengembalikan `Result<Loan>` untuk `EquipmentUnavailable` sambil membiarkan `LoanError` lainnya menjalar):
```text
 code/Module3/cpp/include/pinjamlab/app/runner.hpp           | 10 ++++++++--
 code/Module3/cpp/include/pinjamlab/domain/loan.hpp          |  3 ++-
 code/Module3/cpp/include/pinjamlab/service/loan_service.hpp | 13 +++++++++++++
 code/Module3/cpp/tests/test_result.cpp                      | 18 ++++++++++++++++++
 code/Module3/py/pinjamlab/app/runner.py                     |  9 +++++++--
 code/Module3/py/pinjamlab/service/loan_service.py           | 10 ++++++++++
 code/Module3/py/tests/test_result.py                        | 19 +++++++++++++++++++
 7 files changed, 77 insertions(+), 5 deletions(-)
```
- **Pencocokan:** Prediksi awal di `PREDICTION.md` (`~4–6 file`, `~40–80 baris`, risiko dua jalur penanganan di `runner`) **sangat akurat** — aktualnya **7 file, +77/-5 baris** (1 file ekstra karena `domain/loan.hpp` perlu `Loan() = default;` untuk `Result<Loan>`), dan terbukti `runner` memang harus menangani `if (!outcome.ok())` **sekaligus** `catch (const LoanError&)`.

### 3.2 Arsitektur 4 Layer & Gerbang Kemurnian `domain/`

- **Graf `#include` / `import` Sesudah Refactor:** `app/ -> {service/, io/, domain/}`, `service/ -> domain/`, `io/ -> domain/`, dan **`domain/ -> ∅` (0 ketergantungan ke luar)**.
- **Gerbang Kemurnian `domain/`:** `C++ = 0 violations`, `Python = 0 violations` (bebas `fstream`, `iostream`, `cout`, `csv`, `print(`, `open(`).

### 3.3 Dua Tabel Pembanding Wajib

#### Tabel 1 — Strategi Penanganan: Catch-All Tunggal vs Berlapis & Bertipe

| Mode Kegagalan | Satu `catch (...) {}` / `except: pass` | Penanganan Berlapis & Bertipe (`io` `Result` + `domain` `LoanError`) |
|---|---|---|
| Format CSV invalid (`7.5`, `-3`) | Menangkap tapi membungkam; tidak lapor baris; exit `0` (salah) | Ditolak di `io/Validator` via `Result`; lapor nomor baris; exit `1` |
| `EquipmentUnavailable` (`LP-002`) | Tidak bisa tawarkan *waiting list*; informasi hilang | Dikembalikan via `tryBorrow()` `Result<Loan>`; pesan persis; exit `1` |
| `ReservationConflict` & `FineCapReached` | Kehilangan data `reservedBy`/`untilDate`/`currentFine` | Ditangkap spesifik sebagai `LoanError` di `app/runner`; bebas leak; exit `1` |

#### Tabel 2 — Mekanisme Cleanup: RAII C++ (`TxnGuard`) vs `with` Python (`@contextmanager`)

| Dimensi Perbandingan | RAII C++20 (`TxnGuard`) | Context Manager Python 3.12 (`with txn_guard(db):`) |
|---|---|---|
| Jumlah baris definisi | ~25 baris kelas (`ctor`, deleted copy, `noexcept ~TxnGuard`) | ~12 baris fungsi generator `@contextmanager` |
| Baris per call site | 1 baris deklarasi objek (`TxnGuard txn(db);`) | 1 baris blok `with txn_guard(db) as db:` + indentasi body |
| Jika pemanggil lupa | **Mustahil lupa** — jaminan melekat pada tipe objek | **Diam-diam bocor** (`test_forgetting_with_silently_loses_the_guarantee`) |
| Reaksi compiler / interpreter | Compiler menjamin `~TxnGuard()` pada setiap exit path | Interpreter tidak memberi warning bila `with` dilewatkan |
