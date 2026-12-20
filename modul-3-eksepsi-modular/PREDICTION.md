# PREDICTION.md — Prediksi Refactor `EquipmentUnavailable` (Modul 3 Lab 3.1)

> **DISIPLIN INTEGRITAS AKADEMIK (`AGENTS.md` §4):**
> Berkas ini **WAJIB di-commit ke Git SEBELUM** melakukan refactor `EquipmentUnavailable` dari exception menjadi `Result<T>` (atau mempertahankan desainnya), dan **DILARANG diubah** setelah implementasi dilakukan. Timestamp commit menjadi bukti kronologis prediksi.

---

## 1. Keputusan Klasifikasi: Exception atau `Result<T>`?

**Prediksi Keputusan:** Untuk skenario pemanggilan langsung oleh lapisan `service` / pemanggil interaktif yang dapat menawarkan *waiting list*, **`EquipmentUnavailable` lebih tepat dimodelkan sebagai `Result<Loan>`** (melalui metode `tryBorrow()` / `try_borrow()` atau mengubah return type), **bukan** exception — berdasarkan Uji Klasifikasi 2 Pertanyaan Modul 3:

1. **Apakah ini rutin terjadi pada operasi normal?** **Ya.** Peralatan populer (seperti `ThinkPad T14` atau `Oscilloscope Rigol`) yang sedang dipinjam adalah outcome harian yang wajar pada sistem yang sehat, bukan kerusakan kontrak atau data korup.
2. **Bisakah pemanggil langsung bertindak atasnya?** **Ya.** Lapisan pemanggil langsung (`service` / UI / runner) dapat segera menawarkan *waiting list* atau menyarankan unit alternatif tanpa perlu melempar exception melintasi beberapa frame stack.
3. **Keuntungan `[[nodiscard]] Result<Loan>`:** Signature secara eksplisit menyatakan bahwa peminjaman bisa gagal karena alat tidak tersedia; compiler memperingatkan jika nilai kembali diabaikan, sehingga call site tidak bisa diam-diam melewatkan penanganannya.

*(Catatan kompatibilitas: pada `bad-requests.csv` batch pipeline, error pelanggaran aturan lain seperti `UnknownAssetTag`, `UnknownMember`, `InvalidLoanDuration`, `QuotaExceeded`, `ReservationConflict`, dan `FineCapReached` tetap menjadi `LoanError` exception karena hanya lapisan `app/runner` yang melaporkannya).*

---

## 2. Prediksi Jumlah Call Site Berubah & Kompleksitas Diff

Jika kita me-refactor jalur `EquipmentUnavailable` agar dikembalikan melalui `Result<Loan>` (mis. metode `tryBorrow()` yang menangani `EquipmentUnavailable` sebagai `Result::failure(...)` sambil tetap membiarkan `LoanError` lainnya menjalar, dan dipakai oleh `app/runner`):

| Area Kode | Prediksi File Berubah | Prediksi Call Site Berubah | Apakah Menjadi Lebih Sederhana? |
|---|---:|---:|---|
| **C++20 `service/loan_service.hpp`** | 1 | 1 method baru / diubah (`tryBorrow`) | Sedikit lebih panjang (+10–15 baris), tetapi niat *expected outcome* tertulis di signature. |
| **C++20 `app/runner.hpp`** | 1 | 1 call site (`runCatalogue`) | **Ya** untuk kasus unavailable (cabang `if (!r.ok())`), tetapi tetap butuh `try/catch (const LoanError&)` untuk 6 error lain sehingga ada 2 jalur penanganan. |
| **C++20 tests (`test_result.cpp` / `test_errors.cpp`)** | 1 | 1–2 test baru | Verifikasi perilaku identik dengan versi throwing. |
| **Python 3.12 (`loan_service.py`, `runner.py`, `test_result.py`)** | 3 | 2–3 call site | Pola identik dengan C++20 (~25–45 baris total di kedua bahasa). |
| **Total Prediksi (`git diff --stat`)** | **~4–6 file** | **~4–6 call site** | **Prediksi total churn: ~40–80 baris tambah/ubah.** |

---

## 3. Prediksi Risiko / Trade-Off yang Mungkin Muncul

- **Risiko "Dua Jalur Penanganan" (*Split Error Handling*):** Karena `borrow()` masih memiliki 6 mode kegagalan lain yang berupa exception (`UnknownAssetTag`, `QuotaExceeded`, dll.), mengubah *hanya* `EquipmentUnavailable` menjadi `Result<Loan>` membuat `runner.hpp` harus memeriksa **keduanya** (`if (!r.ok())` **dan** `catch (const LoanError&)`). Saya memprediksi inilah pelajaran utama pencocokan nanti: `Result<T>` paling menyederhanakan call site saat **seluruh** kegagalan lokal metode tersebut dikembalikan sebagai `Result` (seperti `io/Validator`), bukan dicampur sebagian dengan `throw` pada fungsi yang sama.
