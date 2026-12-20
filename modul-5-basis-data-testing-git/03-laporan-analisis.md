# Laporan Capstone — Modul 5: Basis Data, Unit Testing & Version Control

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab Capstone (Integrasi Modul 1–5)

---

## 1. Konteks, Skema, Arsitektur & Verifikasi

PinjamLab menyatukan lima modul dalam satu arsitektur berlapis yang bersih (`app -> service -> io -> domain`):
- **`domain/` (Modul 1 & 3):** Murni bebas SQLite, I/O, dan UI (`0 violations` pada gerbang kemurnian).
- **`io/` (Modul 4 & 5):** `Db` & `Stmt` (RAII C++20) dan `LoanDao` (C++20 & Python 3.13) dengan 100% *parameterized query* (`?`), `PRAGMA foreign_keys = ON;`, dan batas transaksi eksplisit (`BEGIN/COMMIT/ROLLBACK` & `with self._db:`).
- **`service/` (Modul 2, 3, 5):** `LoanService` hanya terhubung ke `LoanDao`, mengecek kuota langsung dari `COUNT(*)` DB pada setiap transaksi.
- **Verifikasi Otomatis:** Python `pytest` **21/21 PASS** (0.16s), `minirunner.py` **3/3 PASS** pada `test_runner_compat.py`, DB rebuild **30 loans / 12 members / 18 equipment** (0 FK violations), dan C++20 kompilasi bersih `-Wall -Wextra -Werror` (0 warning).

---

## 2. Analisis Capstone (A1–A5)

### A1. Template & Panduan Commit Graph 6-Commit + Merge Base

```text
C1 (m5-start) ── C2 (PREDICTION.md — MERGE BASE) ── C4 (rekan: update main) ── C6 (merge commit + resolusi)
                          \                                                    /
                           └── C3 (feat: totalFinesForMember) ── C5 (review) ─┘
                                [branch: feat/dao-total-fines]
```

- **Justifikasi cakupan 1 commit (`C3`):** Fokus hanya pada penambahan query `totalFinesForMember()` + 3 unit test AAA agar diff ringkas, mudah direview, dan tidak bercampur dengan perubahan dokumentasi atau UI.
- **Slot Lampiran `git log --graph --oneline`:** *(Tempelkan keluaran `git log --graph --oneline -n 10` Anda di sini setelah menyelesaikan siklus PR, review 2 arah, dan merge conflict bersama rekan praktikum di GitHub).*

### A2. Kesesuaian `minirunner.py` vs `pytest` & Titik Perbedaan Pertama

- **Kecocokan:** Pada `py/tests/test_runner_compat.py`, keduanya melaporkan hasil identik: **`3 passed, 0 failed`**.
- **Kasus pertama yang membuat keduanya berbeda:** File `py/tests/test_dao.py` (dan `test_injection.py` / `test_service_rules.py`) karena setiap fungsi test menerima parameter fixture `db` (`@pytest.fixture` di `conftest.py`). `minirunner.py` memanggil `obj()` tanpa argumen sehingga langsung gagal dengan `TypeError: missing 1 required positional argument: 'db'`, sedangkan `pytest` menginjeksikan koneksi `:memory:` segar ke tiap test.

### A3. Perbaikan Keamanan SQLi & Argumen Struktural Anti-Escaping

- **Bukti Eksploit Sebelum Perbaikan:** `find_by_member_vulnerable("M-101' OR '1'='1")` mengembalikan **30 baris** (seluruh data 12 anggota), bukan 2 baris milik `M-101`.
- **Perbaikan & Regression Test:** Mengganti interpolasi string dengan bound parameter `?` (`find_by_member` & `total_fines_for_member`). Regression test di `test_injection.py` (4/4 PASS) dan `test_dao.py` (`test_total_fines_for_member_is_immune_to_sql_injection`) menjamin payload eksploit selalu mengembalikan `[]` / `0` dan tabel `loans` tetap utuh.
- **Mengapa escaping tidak dapat diterima (berdasarkan waktu parsing):** Escaping mencoba menebak karakter berbahaya **sebelum** SQL diurai (*blocklist* yang rapuh pada angka tanpa kutip `7 OR 1=1` dan perbedaan *charset*). Parameterized query mengurai & mengompilasi SQL **terlebih dahulu** pada fase `prepare` sebelum data tiba di fase `bind`, sehingga tidak ada jalur bagi data untuk pernah dibaca oleh parser SQL.

### A4. Dua Keterbatasan Realistis Sistem Capstone

1. **Penulisan Konkuren (*Concurrent Writers*) pada SQLite:** SQLite menerapkan penguncian tingkat berkas (*database-level write lock*) sehingga dua asisten lab yang mencatat peminjaman bersamaan akan saling menunggu atau terkena `SQLITE_BUSY`. Untuk server multi-pengguna berskala kampus penuh, lapisan `io/` perlu dipindahkan ke RDBMS client-server (PostgreSQL) dengan *row-level locking* — untungnya berkat pola DAO, `domain/` dan `service/` tidak perlu diubah.
2. **Migrasi Skema Produksi (`schema.sql` vs `ALTER TABLE`):** Saat ini `schema.sql` membangun ulang tabel dari nol (`CREATE TABLE`). Ketika basis data sudah menyimpan ribuan transaksi nyata dan dibutuhkan kolom baru (mis. `returned_at`), menjalankan `schema.sql` akan menghancurkan data; sistem produksi membutuhkan skrip migrasi berversi (seperti Alembic / Flyway).

### A5. Panduan Q&A Langsung Demo Lab 3 (10–12 Menit)

1. **Urutan Demo:** (1) Jalankan aplikasi meminjam 1 alat ujung-ke-ujung; (2) Jalankan `./run_tests.sh` dari clone bersih sampai 100% hijau; (3) Tunjukkan payload SQLi `M-101' OR '1'='1` mengembalikan 0 baris pada DAO aman vs 30 baris pada method rentan; (4) Buka `git log --graph` & jelaskan resolusi conflict.
2. **Poin Siap Jawab:** Tunjuk baris `sqlite3_bind_text(st.get(), 1, ...)` / `execute("... ?", (member_id,))`, jelaskan mengapa `PRAGMA foreign_keys = ON;` wajib per koneksi, tunjuk `~Stmt() noexcept`, dan sebutkan 1 masukan konkret dari review rekan Anda.

---

## 3. Rubrik Penilaian Modul 5 (Verbatim RPS)

| Kriteria Penilaian | Bobot | Deskripsi Capaian Maksimal (Skor 4) |
|---|---:|---|
| Konektivitas & operasi basis data | **25%** | DAO lengkap dengan prepared statement berparameter, transaksi benar, RAII `Db`/`Stmt`, skema berisi kunci & constraint. |
| Pengujian unit | **25%** | Test bermakna (AAA, 1 perilaku/test, `:memory:` terisolasi), regression test SQLi, `minirunner.py` cocok dengan `pytest`. |
| Penggunaan version control (Git) | **20%** | Riwayat commit rapi, feature branch + PR + review 2 arah, conflict diselesaikan & dijelaskan, nol secrets/biner. |
| Kebenaran & kualitas kode | **20%** | Berjalan dari clean clone, seluruh suite lulus di kedua bahasa, eksploit gagal setelah perbaikan, C++20 & PEP 8 bersih. |
| Laporan/demo & ketepatan waktu | **10%** | Laporan capstone terstruktur, demo 10–12 menit lancar, analisis A1–A5 mendalam, `PREDICTION.md` sebelum run, Q&A terjawab. |
