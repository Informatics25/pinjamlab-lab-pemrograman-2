# Rangkuman Praktikum Capstone — Modul 5: Basis Data, Unit Testing & Git

**Repositori Kode:** [`code/Module5/`](../code/Module5/)  
**Lingkungan Terverifikasi:** Windows 11 (`win32`) · MinGW `g++ (GCC) 13.1.0` (`-std=c++20 -Wall -Wextra -Werror`) · Python `3.13.0` (`sqlite3` + `pytest 9.1.1`)

---

## Lab 1: Audit Starter, Skema 3 Tabel & Refleksi TalkTalk

### 1.1 Pemetaan Method `LoanDao` Starter

| Method `LoanDao` | SQL Utama | Parameterized? | Dalam Transaction? | Status Keamanan |
|---|---|---|---|---|
| `save(loan)` | `INSERT INTO loans (loan_id, tag, member_id, days) VALUES (?, ?, ?, ?)` | **Ya (`?`)** | **Ya** (`BEGIN/COMMIT/ROLLBACK` / `with self._db:`) | Aman |
| `findByMember(id)` | `SELECT ... FROM loans WHERE member_id = ?` | **Ya (`?`)** | Read-only | Aman |
| **`findByMemberVulnerable(id)`** | `"SELECT ... WHERE member_id = '" + id + "'"` | **TIDAK!** | Read-only | **RENTAN SQLi** |
| **`totalFinesForMember(id)` (Orisinal)** | `SELECT COALESCE(SUM(l.days * e.daily_fine), 0) FROM loans l JOIN equipment e ON l.tag = e.tag WHERE l.member_id = ?` | **Ya (`?`)** | Read-only | Aman |

### 1.2 Pemetaan Constraint `schema.sql` ke Invariant Modul 1 & 3

- `PRAGMA foreign_keys = ON;` (wajib per koneksi) + `REFERENCES equipment(tag)` & `REFERENCES members(member_id)` → menegakkan invariant `UnknownAssetTag` & `UnknownMember` Modul 3 di level engine DB.
- `CHECK (days > 0)` pada `loans` → menegakkan invariant durasi positif `Loan` Modul 1 & `Validator` Modul 3.
- `CHECK (max_loans > 0)` pada `members`, `CHECK (daily_fine >= 0)` & `CHECK (state IN ('AVAILABLE','LOANED','REPAIR'))` pada `equipment` → menegakkan invariant domain Modul 1.
- `CREATE INDEX idx_loans_member ON loans(member_id);` → indeks B-tree di disk untuk `findByMember()` & `totalFinesForMember()`.

### 1.3 Refleksi Insiden TalkTalk (Oktober 2015)

Dari tiga kegagalan TalkTalk (adanya celah SQLi, penundaan perbaikan >3 tahun, dan ketidaktahuan bahwa halaman warisan itu masih aktif), kegagalan yang paling konsekuensial adalah **ketidaktahuan atas aset/kode warisan yang aktif di produksi** — karena kode yang tidak diinventarisasi tidak pernah masuk radar audit keamanan, *patch management*, maupun *regression test*. Padanan langsung di repositori kami adalah keberadaan method lama seperti `findByMemberVulnerable()`: ia tidak pernah dipanggil oleh `service/` sehingga tampak "aman" hingga seseorang sengaja mengaudit atau menyerangnya. Solusinya adalah menghapus jalur rentan di produksi dan menguncinya dengan *regression test* otomatis di CI.

---

## Lab 2: Full Build, Eksploit SQLi, `minirunner.py` & Panduan Kolaborasi Git

### 2.1 Bukti Reproduksi Eksploit SQL Injection & Perbaikan

Payload tersimpan di [`code/Module5/sample-data/exploit-inputs.txt`](../code/Module5/sample-data/exploit-inputs.txt):
- **Sebelum perbaikan (`find_by_member_vulnerable`):**
  - `M-101` → **2 baris**
  - `M-101' OR '1'='1` → **30 baris** *(seluruh tabel `loans` milik semua 12 anggota bocor!)*
- **Sesudah perbaikan (`find_by_member` & `total_fines_for_member` dengan bound parameter `?`):**
  - `M-101` → **2 baris** · `total_fines_for_member("M-101")` = **`Rp 980.000`** (`7×75.000 + 13×35.000`)
  - `M-101' OR '1'='1` → **0 baris** · `total_fines_for_member("M-101' OR '1'='1")` = **`0`**

### 2.2 Analisis 2 Paragraf: Mengapa `minirunner.py` ~30 Baris di Python, Namun Butuh Macro di C++

Di Python, setiap modul yang dimuat saat runtime adalah objek hidup yang mendukung **introspeksi runtime (*reflection*)** penuh. `tools/minirunner.py` cukup memuat file lewat `importlib.util`, membaca kamus `vars(module).items()`, memilih setiap objek yang namanya diawali `"test_"` dan `callable(obj)`, lalu memanggilnya di dalam blok `try/except AssertionError`. Seluruh siklus *discovery* dan *execution* selesai dalam ~30 baris kode Python murni tanpa satu pun konfigurasi registrasi manual.

Sebaliknya, C++ membuang nama fungsi lokal dan metadata refleksi pada saat kompilasi menjadi alamat mesin di biner — tidak ada `vars(module)` saat runtime. Akibatnya, framework uji C++ seperti Catch2 maupun `mini_catch.hpp` wajib memanfaatkan **macro praprosesor (`TEST_CASE(...)`)** yang membangkitkan objek statis global; konstruktor objek statis tersebut mendaftarkan pointer fungsi test ke sebuah `std::vector` global **sebelum `main()` berjalan** (*static initialization*). Perbedaan ini bukan soal usaha penulisan, melainkan konsekuensi langsung dari ada atau tidaknya introspeksi runtime.

### 2.3 Status Verifikasi Modul 5

- **Gerbang Kemurnian `domain/`:** C++ = **0 violations**, Python = **0 violations**.
- **Rebuild DB + `PRAGMA foreign_key_check`:** `30 loans, 12 members, 18 equipment` — **0 FK violations**.
- **Python 3.13 (`pytest 9.1.1`):** **21/21 PASS** dalam 0.16s (termasuk 3 test baru `total_fines_for_member`, 4 test SQLi, 5 aturan service, 3 test `test_runner_compat.py`).
- **`tools/minirunner.py` vs `pytest`:** **3 passed, 0 failed in 0.04s** pada `test_runner_compat.py` (100% cocok!); pada `test_dao.py` muncul `TypeError: missing 1 required positional argument: 'db'` (100% sesuai `PREDICTION.md`).
- **C++20 (`g++ 13.1.0 -std=c++20 -Wall -Wextra -Werror`):** `test_dao.cpp`, `test_injection.cpp`, `test_service_rules.cpp`, dan `exploit_demo.cpp` terkompilasi **0 warning / 0 error**. *(Catatan jujur toolchain: arsip `Module5_Code.zip` tidak menyertakan file amalgamasi `third_party/sqlite3/sqlite3.c` yang dirujuk `run_tests.sh`; penautan ke DLL eksternal pada MinGW Windows mengalami ketidakcocokan CRT saat `sqlite3_open`. Menaruh amalgamasi `sqlite3.c` + `sqlite3.h` resmi dari `sqlite.org` ke `code/Module5/third_party/sqlite3/` memungkinkan `./run_tests.sh` mengompilasi `bin/sqlite3.o` dan mengeksekusi seluruh 18 test C++ secara penuh).*

### 2.4 Panduan Kolaborasi Git Berpasangan (Lab 2.5 — Untuk Dipraktikkan Bersama Rekan)

1. Buat feature branch: `git checkout -b feat/dao-total-fines` lalu commit implementasi `totalFinesForMember()`.
2. Minta rekan Anda melakukan 1 commit kecil ke `main` yang menyentuh baris berdekatan di `loan_dao.hpp`/`loan_dao.py`.
3. Push branch Anda (`git push -u origin feat/dao-total-fines`) dan buka **Pull Request** di GitHub.
4. Rekan Anda memberikan minimal **2 komentar review substantif**; Anda merespons dengan commit perbaikan baru pada branch yang sama.
5. Lakukan `git fetch origin && git merge origin/main`, selesaikan penanda `<<<<<<< / ======= / >>>>>>>` dengan mempertahankan maksud kedua sisi, jalankan `./run_tests.sh` sampai 100% PASS, lalu commit resolusi dengan pesan yang menjelaskan apa yang dipertahankan dari tiap sisi.
6. Tukar peran dan review PR rekan Anda.

---

## Lab 3: Dua Tabel Perbandingan Wajib & Pencocokan `PREDICTION.md`

### Tabel 1 — `tools/minirunner.py` vs `pytest`

| Dimensi | `tools/minirunner.py` (~30 baris) | `pytest 9.1.1` |
|---|---|---|
| Hasil pada `test_runner_compat.py` | **3 passed, 0 failed** (`0.04s`) | **3 passed, 0 failed** |
| Hasil pada `test_dao.py` (ber-fixture `db`) | **ERROR** (`TypeError: missing 'db'`) | **9 passed, 0 failed** |
| Fitur yang dimiliki `pytest` tetapi tidak ada di `minirunner` | Tidak ada | `@pytest.fixture` DI, `@pytest.mark.parametrize`, *assertion rewriting*, auto-discovery, paralelisasi |

### Tabel 2 — DAO C++20 (`sqlite3` C API) vs DAO Python 3.13 (`sqlite3`)

| Dimensi | DAO C++20 (`Db`, `Stmt`, `LoanDao`) | DAO Python 3.13 (`LoanDao`) |
|---|---|---|
| Baris kode implementasi | ~230 baris (`db.hpp` + `stmt.hpp` + `loan_dao.hpp`) | ~50 baris (`loan_dao.py`) |
| Jika `finalize` terlupa | Handle bocor; `sqlite3_close` gagal (dicegah RAII `~Stmt()`) | Dikelola otomatis oleh CPython cursor/GC & `with self._db:` |
| Error ditangkap compile vs runtime | Salah tipe bind (`bindInt` vs `bindText`), lupa `const`, salah nama kolom struct ditangkap **compile time** | Salah tuple `(member_id)` tanpa koma atau typo SQL baru gagal saat **runtime** |

### Pencocokan Jujur terhadap [`PREDICTION.md`](PREDICTION.md)

Seluruh prediksi di `PREDICTION.md` **100% cocok dengan eksekusi nyata**: (1) payload `M-101' OR '1'='1` mengembalikan **30 baris** di method rentan dan **0 baris** di method parameterized; (2) `total_fines_for_member("M-101")` tepat **`980000`**, anggota tanpa pinjaman **`0`**, dan payload SQLi **`0`**; (3) `minirunner.py` cocok `3/3` pada `test_runner_compat.py` dan langsung `ERROR` (`TypeError: missing 'db'`) pada `test_dao.py`.
