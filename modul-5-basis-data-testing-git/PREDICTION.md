# PREDICTION.md — Prediksi Lab 1 Modul 5 (Capstone: SQLite, SQLi & Test Runner)

> **DISIPLIN INTEGRITAS AKADEMIK (`AGENTS.md` §4):**
> Berkas ini **WAJIB di-commit ke Git SEBELUM** menjalankan eksploit SQL Injection, suite unit test Modul 5, maupun perbandingan `minirunner.py` vs `pytest`, dan **DILARANG diubah** sesudahnya. Timestamp commit menjadi bukti kronologis prediksi.

---

## 1. Prediksi Audit Method `LoanDao` & Perilaku `active_loan_count` / Kuota

- **Audit `LoanDao` starter (`loan_dao.hpp` & `loan_dao.py`):**
  - `save(loan)`: **Parameterized** (`VALUES (?, ?, ?, ?)`), berjalan di dalam **transaction** (`BEGIN/COMMIT/ROLLBACK` di C++, `with self._db:` di Python).
  - `findByMember(memberId)` / `find_by_member(member_id)`: **Parameterized** (`WHERE member_id = ?`).
  - `findByMemberVulnerable(memberId)` / `find_by_member_vulnerable(member_id)`: **RENTAN SQL INJECTION** (menggabungkan string `' + memberId + '` / f-string langsung ke SQL).
- **Prediksi perilaku `active_loan_count` / Rule 4 kuota:**
  - Jika sebuah implementasi menghitung kuota aktif dari counter in-memory (atau menyimpan counter terpisah yang tidak sinkron dengan isi tabel `loans`), test Rule 4 terhadap `sample-data.sql` **akan GAGAL**, karena `sample-data.sql` sengaja memuat 30 loan yang disisipkan langsung via SQL sehingga beberapa anggota (`M-102`, `M-104`, `M-106`, `M-107`, `M-111`) sudah berada pada atau melampaui `max_loans`. Implementasi yang benar wajib membaca ulang `COUNT(*)` dari tabel `loans` melalui DAO pada setiap panggilan `borrow()`.

---

## 2. Prediksi Output Eksploit SQL Injection (Sebelum vs Sesudah Perbaikan)

- **Payload uji 1 (Bypass `WHERE`):** `M-101' OR '1'='1`
  - **Sebelum perbaikan (`findByMemberVulnerable` / `find_by_member_vulnerable`):** Mengembalikan **seluruh 30 baris** di tabel `loans` (milik semua 12 anggota), bukan hanya 2 baris milik `M-101` (`L-012`, `L-024`).
  - **Sesudah perbaikan (`findByMember` / `find_by_member` dengan bound parameter `?`):** Mengembalikan **0 baris (`[]`)** tanpa error, karena seluruh string payload diperlakukan sebagai ID anggota harfiah yang tidak ada di tabel.
- **Payload uji 2 (Skema / `DROP TABLE`):** `M-101'; DROP TABLE loans; --`
  - **Sebelum perbaikan (pada `sqlite3_exec` / `executescript`):** Menghapus tabel `loans` atau memicu error skema; pada `sqlite3_prepare_v2` / `db.execute()` (single-statement) tetap gagal/rentan memanipulasi klausa `WHERE`.
  - **Sesudah perbaikan (bound parameter `?`):** Mengembalikan **0 baris**, tabel `loans` tetap utuh 100% berisi 30 baris.

---

## 3. Prediksi Kecocokan `tools/minirunner.py` vs `pytest`

- **Prediksi pada `py/tests/test_runner_compat.py` (tanpa fixture):** `minirunner.py` dan `pytest` akan melaporkan hitungan pass/fail yang **100% identik** (`3 passed, 0 failed`), karena setiap fungsi `test_*` di file tersebut tidak memerlukan parameter fixture dan membangun DB `:memory:` sendiri di dalam body test.
- **Prediksi titik perbedaan pertama:** Begitu `minirunner.py` dijalankan pada `test_dao.py`, `test_injection.py`, atau `test_service_rules.py`, **`minirunner.py` akan gagal dengan `ERROR` (`TypeError: ... missing 1 required positional argument: 'db'`)** sementara `pytest` tetap **PASS**, karena runner ~30 baris memanggil `obj()` tanpa argumen dan tidak memiliki sistem *dependency injection* untuk `@pytest.fixture`.

---

## 4. Spesifikasi Query DAO Orisinal & 3 Test Hitungan Tangan (Lab 1.3–1.4)

- **Query DAO Orisinal:** `totalFinesForMember(memberId)` / `total_fines_for_member(member_id)`
  ```sql
  SELECT COALESCE(SUM(l.days * e.daily_fine), 0)
  FROM loans l
  JOIN equipment e ON l.tag = e.tag
  WHERE l.member_id = ?
  ```
- **3 Test Hitungan Tangan (pada `sample-data.sql` / `:memory:`):**
  1. `M-101` memiliki `L-012` (`MC-009`, `7 hari × Rp 75.000 = Rp 525.000`) + `L-024` (`PR-015`, `13 hari × Rp 35.000 = Rp 455.000`) → **Ekspektasi = `Rp 980.000`**.
  2. Anggota tanpa pinjaman (`M-999` atau anggota baru tanpa baris di `loans`) → **Ekspektasi = `0`** (berkat `COALESCE(..., 0)`, bukan `NULL`).
  3. Payload SQLi `"M-101' OR '1'='1"` pada `totalFinesForMember()` → **Ekspektasi = `0`** (bukan total denda seluruh 30 loan).
