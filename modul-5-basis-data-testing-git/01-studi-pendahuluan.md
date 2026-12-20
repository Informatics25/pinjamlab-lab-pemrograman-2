# Preliminary Study — Modul 5: Akses Basis Data, Unit Testing & Version Control (Capstone)

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab Capstone (SQLite C API + `sqlite3` Python, Anti-SQLi, Unit Testing, & Git Workflow)  
**Sub-CPMK-6:** Mampu mengakses basis data & menerapkan pengujian unit.

---

## Q1. Akses Basis Data dan Pola DAO

### (a) Skema Relasional 3 Tabel PinjamLab (`schema.sql`)

```mermaid
erDiagram
    MEMBERS {
        TEXT member_id PK
        TEXT name "NOT NULL"
        INTEGER max_loans "NOT NULL CHECK (max_loans > 0)"
    }
    EQUIPMENT {
        TEXT tag PK
        TEXT model "NOT NULL"
        INTEGER daily_fine "NOT NULL CHECK (daily_fine >= 0)"
        TEXT state "NOT NULL CHECK (state IN ('AVAILABLE','LOANED','REPAIR'))"
    }
    LOANS {
        TEXT loan_id PK
        TEXT tag FK "NOT NULL REFERENCES equipment(tag)"
        TEXT member_id FK "NOT NULL REFERENCES members(member_id)"
        INTEGER days "NOT NULL CHECK (days > 0)"
    }
    MEMBERS ||--o{ LOANS : "borrows (idx_loans_member)"
    EQUIPMENT ||--o{ LOANS : "loaned_in"
```

- **Aturan yang ditegakkan baik oleh skema DB maupun validator Modul 3:** `days > 0` (`CHECK (days > 0)` di `loans` dan `Validator::validate()` di Modul 3) serta eksistensi `tag` & `member_id` (`REFERENCES` dengan `PRAGMA foreign_keys = ON;`).
- **Mana yang dipertahankan jika harus memilih:** **Skema basis data**, karena constraint di skema melindungi integritas data terhadap **setiap** klien, skrip migrasi, atau aplikasi baru yang mengakses DB di masa depan — bukan hanya satu aplikasi yang kebetulan memanggil validator. Namun di produksi, **keduanya** dipertahankan (validator untuk *fast feedback* ramah pengguna di boundary, skema sebagai garis pertahanan terakhir).

### (b) Peran Pola DAO terhadap Dependency Rule & Unit Testing

**Data Access Object (DAO)** menyembunyikan seluruh SQL dan driver basis data di lapisan `io/` di balik kontrak sempit (`save()`, `findByMember()`, `totalFinesForMember()`). Ini melayani **Dependency Rule Modul 3** (`[P2, Bab 30–31]`): `domain/` dan `service/` tidak pernah meng-`#include <sqlite3.h>` atau `import sqlite3`. Dampaknya bagi pengujian: `LoanService` dapat diuji langsung terhadap SQLite in-memory (`:memory:`) yang segar dan cepat, atau terhadap DAO tiruan (*mock/stub*), tanpa menyentuh file disk.

### (c) Empat Langkah SQLite C API & Jaminan RAII

```text
C++20 (SQLite C API — 4 langkah eksplisit)           Python 3.12 (sqlite3 — 1 panggilan)
1. sqlite3_prepare_v2(db, sql, ...)  [urai SQL]  ──┐
2. sqlite3_bind_text/int(st, ...)    [ikat data] ──┼──▶ cur.execute(sql, (member_id,))
3. while (sqlite3_step(st) == ROW)   [baca baris]──┘──▶ for row in cur:
4. sqlite3_finalize(st)              [wajib!]    ─────▶ otomatis oleh GC / with db:
```

- **Langkah yang WAJIB tetap berjalan meski langkah sebelumnya gagal:** **`sqlite3_finalize(st)`** (dan `sqlite3_close(db)` pada koneksi). Jika terlewat saat terjadi exception, handle statement bocor dan SQLite menolak menutup koneksi DB.
- **Sebutannya di C++:** **RAII (*Resource Acquisition Is Initialization*)** `[U1, Bab 13]` — dibungkus dalam kelas `Db` dan `Stmt` dengan destructor `noexcept` dan copy constructor dihapus (`= delete`).

---

## Q2. SQL Injection

### (a) Perakitan Manual Payload Eksploit

Diberikan query rentan:
```sql
SELECT loan_id, tag, member_id, days FROM loans WHERE member_id = '<memberId>'
```

1. **Payload membaca seluruh baris (30 loan semua anggota):**
   - Input `memberId`: `M-101' OR '1'='1`
   - SQL akhir yang dieksekusi:
     ```sql
     SELECT loan_id, tag, member_id, days FROM loans WHERE member_id = 'M-101' OR '1'='1'
     ```
2. **Payload menghapus tabel `loans` (pada eksekusi multi-statement seperti `sqlite3_exec` / `executescript`):**
   - Input `memberId`: `M-101'; DROP TABLE loans; --`
   - SQL akhir yang dieksekusi:
     ```sql
     SELECT loan_id, tag, member_id, days FROM loans WHERE member_id = 'M-101'; DROP TABLE loans; --'
     ```

### (b) Mengapa Bound Parameter (`?`) Kebal secara Struktural

Pada *prepared statement*, **SQL diurai (*parsed*) dan dikompilasi menjadi rencana eksekusi pada langkah 1 (`prepare`) SEBELUM nilai pengguna tiba pada langkah 2 (`bind`)**. Saat `M-101' OR '1'='1` di-bind ke placeholder `?`, tidak ada lagi fase parsing SQL — nilai tersebut diperlakukan murni sebagai string literal sehingga DB hanya mencari anggota dengan ID harfiah `"M-101' OR '1'='1"` (hasil: **0 baris**, tanpa error, tanpa eksploit).

### (c) Dua Kelemahan Strategi *Escaping* Tanda Kutip

1. **Gagal pada konteks non-string (numerik):** Pada `WHERE days = ` + input, penyerang cukup mengirim `7 OR 1=1` tanpa satu pun tanda kutip sehingga filter escape kutip tidak berguna.
2. **Bergantung pada *character set* & *blocklist*:** Perbedaan encoding multi-byte (seperti GBK/Shift-JIS) pernah membypass fungsi escape di DB produksi; *escaping* adalah daftar hitam yang selalu tertinggal, sedangkan *parameterization* menghilangkan parser dari jalur input.

### (d) Bahaya `execute(f"...")` vs `execute("... ?", (value,))` di Python

Keduanya sama-sama satu baris singkat dan menghasilkan tipe kembalian yang sama pada input normal. Namun `execute(f"... WHERE id = '{value}'")` menggabungkan teks **sebelum** dikirim ke SQLite, sedangkan `execute("... WHERE id = ?", (value,))` mengirim template SQL terpisah dari tuple data. Dalam *code review*, perbedaan ini mudah luput kecuali reviewer secara eksplisit mencari `f"..."`, `.format()`, atau `+` di dekat `.execute()`.

---

## Q3. Unit Testing

### (a) Arrange–Act–Assert (AAA) & Satu Perilaku per Test

- **Arrange:** Menyiapkan state awal & fixture terisolasi.
- **Act:** Menjalankan **tepat satu** operasi yang diuji.
- **Assert:** Memverifikasi klaim hasil dari operasi tersebut.

Memecah test monolitik menjadi 3 test independen:
```python
def test_member_quota_rejects_third_loan(member_factory):
    m = member_factory(max_loans=2)       # Arrange
    m.record_loan(); m.record_loan()
    with pytest.raises(QuotaExceeded):    # Act + Assert
        m.record_loan()

def test_member_return_decrements_active_loans(member_factory):
    m = member_factory(max_loans=2)       # Arrange
    m.record_loan()
    m.record_return()                     # Act
    assert m.active_loans == 0            # Assert

def test_overdue_loan_calculates_daily_fine(laptop):
    loan = Loan("L-1", laptop, overdue_days=3)  # Arrange
    fine = loan.calculate_fine()                # Act
    assert fine == 150000                       # Assert
```

### (b) Test Fixture & Bahaya Shared Mutable DB

**Test fixture** (`@pytest.fixture` / `freshDb()`) membangun lingkungan uji yang bersih dan deterministik (mis. `sqlite3.connect(":memory:")`) untuk setiap test. Jika dua test berbagi satu DB mutable, muncul **order-dependent / flaky tests** — suite lulus saat dijalankan berurutan tetapi gagal acak saat dijalankan tunggal atau paralel, yang lebih buruk dari bug biasa karena menghancurkan kepercayaan tim terhadap test suite.

### (c) Tiga Sifat Test Layak Dipertahankan & Dua Kebiasaan Merugikan

- **3 Sifat Baik:** (1) **Terisolasi & deterministik** (`:memory:`, tanpa RNG/jam sistem), (2) **Cepat & fokus satu perilaku** (nama test langsung menjelaskan bug saat merah), (3) **Menguji kontrak perilaku & regresi** (gagal bila kode dirusak).
- **2 Kebiasaan Merugikan:** (1) Meng-assert representasi string rapuh (`assert str(obj) == "..."`) yang pecah saat format log berubah, (2) Menulis test yang **tidak pernah gagal** bahkan ketika implementasinya sengaja dirusak.

---

## Q4. Version Control Git

### (a) Definisi & Diagram Commit Graph 6-Commit

- **Commit:** Snapshot lengkap repositori beserta metadata penulis dan pointer ke commit induk (*parent*).
- **Branch:** Pointer ringan yang bergerak menunjuk ke satu commit.
- **Merge:** Menggabungkan riwayat dua branch menjadi satu *merge commit* dengan dua parent.
- **Merge Base:** Leluhur bersama terdekat (*lowest common ancestor*) dari dua branch yang akan di-merge `[Pro Git, Bab 3]`.
- **Conflict:** Kondisi saat dua branch mengubah baris yang sama secara berbeda sejak *merge base* sehingga Git meminta keputusan manusia.

```text
C1 ── C2 (merge base) ── C4 (rekan: ubah LoanDao di main) ── C6 (merge commit)
              \                                              /
               └── C3 (feat: query orisinal) ── C5 (review) ┘
                    [branch: feat/dao-query]
```

### (b) Mengapa Conflict Terjadi di Baris Sama & Implikasi Ukuran Commit

Git melakukan *3-way merge* (membandingkan kedua ujung branch terhadap *merge base*). Perubahan di bagian file berbeda digabung otomatis, sedangkan perubahan pada baris yang sama memicu conflict. **Implikasinya:** commit harus **kecil dan fokus satu ide** agar mudah direview, minim konflik, dan aman di-revert selektif.

### (c) Bahaya `git push --force` pada Branch Bersama / `main`

`git push --force` menimpa riwayat remote secara destruktif, menghapus atau mengubah SHA commit yang sudah di-pull rekan tim sehingga repositori mereka tidak dapat direkonsiliasi dan pekerjaan mereka berisiko hilang. Pada branch bersama/`main`, tindakan ini dilarang keras (untuk branch pribadi gunakan `--force-with-lease`).

### (d) Tiga Hal Terlarang di-Commit & Pencegahannya

1. **Secrets / Kredensial (`.env`, API key):** Dicegah dengan `.gitignore` + `.env.example` (nama key tanpa nilai) + secret scanning.
2. **Basis data biner (`*.db`, `*.sqlite`):** Dicegah dengan `.gitignore` + membangun ulang DB dari `schema.sql` & `sample-data.sql`.
3. **Artefak build & penanda conflict (`bin/`, `build/`, `*.o`, `<<<<<<<`):** Dicegah dengan `.gitignore` dan kewajiban menjalankan `./run_tests.sh` sebelum merge.

---

## Q5. Insiden Rekayasa Nyata: TalkTalk (2015) dan Uber (2016)

### (a) TalkTalk (Oktober 2015 — Denda ICO Oktober 2016)

Pada **Oktober 2015**, penyedia telekomunikasi Inggris **TalkTalk** dibobol melalui **SQL injection** pada halaman web warisan (Tiscali) sehingga mengekspose data pribadi **~157.000 pelanggan**. Pada **5 Oktober 2016**, *Information Commissioner's Office (ICO)* menjatuhkan denda rekor **£400.000**, dengan temuan bahwa serangan memakai teknik klasik pada kerentanan yang perbaikannya sudah tersedia >3 tahun dan TalkTalk bahkan tidak menyadari halaman rentan tersebut masih aktif.

### (b) Uber (2016 — Vonis Oktober 2022)

Pada **November 2016**, penyerang mencuri **~57 juta rekaman** pengguna dan pengemudi Uber setelah menemukan **kredensial AWS S3 yang di-commit ke repositori GitHub privat** milik engineer Uber. Alih-alih melapor dan merotasi segera secara transparan, manajemen membayar penyerang **$100.000** berkedok *bug bounty* untuk menyembunyikan insiden; pada **Oktober 2022**, mantan CSO Uber divonis bersalah atas *obstruction of justice*.

### (c) Akar Penyebab Bersama & Kesamaan Struktural Pertahanan

**Akar penyebab bersama:** *Menempatkan data tidak tepercaya atau rahasia di tempat yang salah batas kepercayaannya (membiarkan data diinterpretasikan sebagai kode, atau membiarkan rahasia masuk ke artefak yang dibagikan).* **Parameterized query** dan **`.gitignore` + `.env`** adalah jenis pertahanan struktural yang sama: memisahkan data/rahasia dari kode sumber secara arsitektural, bukan mengandalkan ketelitian manual manusia.

### (d) Audit Satu Titik di Kode Modul 1–4

Pada Modul 1–2 (`CatalogService::load(const std::string& path)`), parameter `path` yang berasal dari argumen eksternal langsung diteruskan ke `std::ifstream` tanpa sanitasi *path traversal* (`../../`) jika suatu saat dipakai di layanan web; pada Modul 4 & 5, seluruh path diselesaikan relatif terhadap direktori proyek melalui `pathlib.Path` / `std::filesystem::path` dan seluruh query SQL wajib memakai placeholder `?`.

---

## Daftar Pustaka Wajib

- **[U1]** Stroustrup, B. (2022). *A Tour of C++* (3rd ed.), Bab 13 (Resource Management & RAII).
- **[U3]** Ramalho, L. (2022). *Fluent Python* (2nd ed.), Bab 6 (Object References, Mutability, and Recycling).
- **[P2]** Martin, R. C. (2017). *Clean Architecture*, Bab 30–31 (*The Database is a Detail* & *The Web is a Detail*).
- **[SQLITE]** Dokumentasi Resmi SQLite C/C++ API (`sqlite3_open`, `sqlite3_prepare_v2`, `sqlite3_bind_*`, `sqlite3_step`, `sqlite3_finalize`, `PRAGMA foreign_keys`).
- **[PROGIT]** Chacon, S. & Straub, B. *Pro Git* (2nd ed.), Bab 3 (*Git Branching*).
