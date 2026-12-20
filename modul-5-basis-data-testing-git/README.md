# Modul 5 (Capstone) — Basis Data SQLite, Unit Testing & Version Control

**Sub-CPMK-6:** Mampu mengakses basis data & menerapkan pengujian unit.  
**Mindset Modul 5:** *"Bisakah orang asing meng-clone ini dan menjalankannya hanya berbekal README?"*

## Instruksi Reproduksi dari Clean Clone

```bash
cd code/Module5
# 1. Verifikasi Python (pytest + minirunner + rebuild DB + domain purity)
PYTHONPATH=py python -m pytest py/tests -v
PYTHONPATH=py python tools/minirunner.py py/tests/test_runner_compat.py

# 2. Verifikasi penuh satu perintah (memerlukan third_party/sqlite3/{sqlite3.c,sqlite3.h} untuk biner C++)
./run_tests.sh

# 3. Menjalankan aplikasi CLI / GUI
./run_app.sh
```

## Artefak Orisinal & Hasil Verifikasi

- **Query DAO Orisinal:** `totalFinesForMember(memberId)` / `total_fines_for_member(member_id)` (`JOIN equipment` + `WHERE l.member_id = ?` + `COALESCE(SUM(l.days * e.daily_fine), 0)`).
- **Status Verifikasi:** Domain purity **0 violations** · DB rebuild **30 loans / 12 members / 18 equipment (0 FK violations)** · Python `pytest` **21/21 PASS** · `minirunner.py` **3/3 PASS** (`test_runner_compat.py`) · C++20 kompilasi bersih `-Wall -Wextra -Werror`.

## Navigasi Folder

- [01-studi-pendahuluan.md](01-studi-pendahuluan.md) — Preliminary Study Q1–Q5, TalkTalk (2015) & Uber (2016)
- [PREDICTION.md](PREDICTION.md) — Prediksi Lab 1 (di-commit sebelum eksekusi)
- [02-praktikum.md](02-praktikum.md) — Rangkuman Lab 1–3, bukti SQLi, `minirunner.py`, panduan PR/conflict, & 2 tabel pembanding
- [03-laporan-analisis.md](03-laporan-analisis.md) — Laporan Capstone A1–A5 & rubrik penilaian
- [presentasi-modul-5.html](presentasi-modul-5.html) — Presentasi HTML interaktif khusus Modul 5 (offline-ready)
- [`code/Module5/`](../code/Module5/) — Kode sumber C++20 & Python 3.13
