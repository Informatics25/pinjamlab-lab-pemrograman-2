# PinjamLab — Laboratorium Pemrograman II (`25MP7716G014`)

Repositori praktikum berpasangan **C++20** & **Python 3.12** untuk mata kuliah **Laboratorium Pemrograman II**, Program Studi S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya.

## Peta Jalan Modul 1–5

| Modul | Folder | Topik Utama | Sub-CPMK | Pertanyaan Mindset |
|---|---|---|---|---|
| **Modul 1** | `modul-1-oop-lanjut/` (`code/Module1/`) | OOP Lanjut: Enkapsulasi, Polimorfisme, Hashing, RAII | Sub-CPMK 1 | *Bagaimana objek hidup di memori fisik, bagaimana `vtable` men-dispatch metode, dan siapa pemilik memorinya?* |
| **Modul 2** | `modul-2-struktur-data/` (`code/Module2/`) | Struktur Data dari Nol, STL/Collections, Template & Benchmark | Sub-CPMK 2 | *Mengapa `O(1)` vs `O(n²)` mengubah waktu eksekusi dari milidetik menjadi menit pada skala nyata?* |
| **Modul 3** | `modul-3-eksepsi-modular/` (`code/Module3/`) | Penanganan Error, `Result<T>`, RAII Cleanup & Arsitektur 4 Layer | Sub-CPMK 3 | *Bagaimana sistem gagal secara terkendali tanpa kebocoran sumber daya dan tanpa mencemari domain murni?* |
| **Modul 4** | `modul-4-gui-file-io/` (`code/Module4/`) | Event-Driven GUI (`tkinter`), Threading `Queue`, CSV/JSON I/O | Sub-CPMK 5 | *Bagaimana menjaga UI tetap responsif saat I/O berat dan menjamin kesetaraan byte-level lintas bahasa?* |
| **Modul 5** | `modul-5-basis-data-testing-git/` (`code/Module5/`) | SQLite, Anti-SQLi, RAII `Db`/`Stmt`, Unit Testing & Git Workflow | Sub-CPMK 6 | *Bagaimana mempertahankan integritas data, keamanan kueri, dan rekam jejak pengujian secara otomatis?* |

## Standar Kualitas Repositori

- **ASan/UBSan & Zero-Warning**: Kompilasi C++20 dengan `-std=c++20 -Wall -Wextra` dan pemeriksaan memori/lifetime.
- **Dependency Rule**: `domain/` murni bebas I/O & UI; `tkinter` terisolasi hanya di `app/`.
- **Keamanan & Anti-Secrets**: SQL wajib parameterized, `PRAGMA foreign_keys = ON`, bebas `*.db`, `.env`, atau biner terkompilasi di Git.
- **Presentasi Interaktif**: Tersedia melalui [`docs/index.html`](../../docs/index.html) (GitHub Pages).
