# Modul 3 — Penanganan Eksepsi & Pemrograman Modular

**Sub-CPMK-3:** Mampu menerapkan penanganan eksepsi & pemrograman modular (`domain / service / io / app`).  
**Mindset Modul 3:** *"Jika ini gagal, siapa yang seharusnya menanganinya, dan bisakah mereka melakukan sesuatu atasnya?"*

## 4 Lapisan Modul 3

1. **Lapisan 1 — Klasifikasi:** Uji 2 pertanyaan (Exception vs `Result<T>`), hirarki `LoanError` bertipe.
2. **Lapisan 2 — Unwind:** Stack unwinding LIFO, `noexcept` destructor, RAII (`TxnGuard`) vs `with` (`@contextmanager`).
3. **Lapisan 3 — Penempatan:** Arsitektur 4 layer (`app -> service -> io -> domain`), SRP, DIP, & gerbang kemurnian `domain/`.
4. **Lapisan 4 — Bertahan:** Bebas error ditelan, jaminan exception (basic/strong/no-throw), golden-file `bad-requests.csv`.

## Artefak Orisinal & Hasil Verifikasi

- **2 Subclass `LoanError` Orisinal:** `ReservationConflict(tag, reservedBy, untilDate)` & `FineCapReached(currentFine, maxCap)`.
- **Refactor Lab 3.1 (`tryBorrow`/`try_borrow`):** `7 files changed, 77 insertions(+), 5 deletions(-)` (selaras `PREDICTION.md`).
- **Status Test:** Purity `domain/` **0 violations** · C++20 **22/22 PASS** (`-Werror`, exit code `1` pada `bad-requests.csv`) · Python 3.13 **24/24 PASS**.

## Navigasi Folder

- [01-studi-pendahuluan.md](01-studi-pendahuluan.md) — Pembahasan Q1–Q5 & insiden Ariane 5 Flight 501
- [PREDICTION.md](PREDICTION.md) — Prediksi refactor `EquipmentUnavailable` (di-commit sebelum implementasi)
- [02-praktikum.md](02-praktikum.md) — Rangkuman Lab 1–3, diff refactor, & 2 tabel pembanding wajib
- [03-laporan-analisis.md](03-laporan-analisis.md) — Laporan formal, Analisis A1–A5, & rubrik penilaian
- [presentasi-modul-3.html](presentasi-modul-3.html) — Presentasi HTML interaktif khusus Modul 3 (offline-ready)
- [`code/Module3/`](../code/Module3/) — Kode sumber C++20 & Python 3.13
