# PinjamLab — Laboratorium Pemrograman II (`25MP7716G014`)

Repositori praktikum berpasangan **C++20** & **Python 3.13** untuk mata kuliah **Laboratorium Pemrograman II**, Program Studi S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya.

## Peta Jalan & Dokumentasi Modul 1–5

| Modul | Dokumentasi Modul | Kode Sumber | Topik Utama | Sub-CPMK | Status Verifikasi |
|---|---|---|---|---|---|
| **Modul 1** | [modul-1-oop-lanjut](../../modul-1-oop-lanjut/README.md) | [code/Module1](../../code/Module1/) | OOP Lanjut: Enkapsulasi, `vtable`, FNV-1a, RAII | Sub-CPMK 1 | C++ 11/11 · Py 12/12 PASS |
| **Modul 2** | [modul-2-struktur-data](../../modul-2-struktur-data/README.md) | [code/Module2](../../code/Module2/) | Struktur Data dari Nol, Template & Benchmark `-O2` | Sub-CPMK 2 | C++ 14/14 · Py 19/19 PASS |
| **Modul 3** | [modul-3-eksepsi-modular](../../modul-3-eksepsi-modular/README.md) | [code/Module3](../../code/Module3/) | `LoanError`, `Result<T>`, RAII `TxnGuard` & 4 Layer | Sub-CPMK 3 | C++ 22/22 · Py 24/24 PASS |
| **Modul 4** | [modul-4-gui-file-io](../../modul-4-gui-file-io/README.md) | [code/Module4](../../code/Module4/) | GUI `tkinter`, Worker `Queue` & CSV Byte-Identical | Sub-CPMK 5 | C++ 9/9 · Py 13/13 PASS |
| **Modul 5** | [modul-5-basis-data-testing-git](../../modul-5-basis-data-testing-git/README.md) | [code/Module5](../../code/Module5/) | SQLite, Anti-SQLi, RAII `Db`/`Stmt`, Testing & Git | Sub-CPMK 6 | Py 21/21 · Minirunner 3/3 · C++ 0-warn |

## Portal Presentasi Interaktif (GitHub Pages)

- **Portal Utama:** [docs/index.html](../../docs/index.html)
- **Presentasi per Modul:** [Modul 1](../../docs/presentasi-modul-1.html) · [Modul 2](../../docs/presentasi-modul-2.html) · [Modul 3](../../docs/presentasi-modul-3.html) · [Modul 4](../../docs/presentasi-modul-4.html) · [Modul 5](../../docs/presentasi-modul-5.html)

## Standar Kualitas Repositori

- **Zero-Warning & Memori:** Kompilasi C++20 `-std=c++20 -Wall -Wextra` (`-Werror` di M2–M5) dengan RAII.
- **Dependency Rule:** `domain/` murni bebas I/O/SQLite (`0 violations`); `tkinter` terisolasi di `app/` (`0 leaks`).
- **Integritas & Anti-Secrets:** `PREDICTION.md` M2–M5 di-commit sebelum eksekusi; bebas `*.db`, `.env`, biner, & `*.zip` di Git.
