# AGENTS.md — Panduan Aturan Global PinjamLab

Panduan wajib yang harus diikuti agent di setiap sesi pengembangan **PinjamLab — Praktikum Laboratorium Pemrograman II (`25MP7716G014`)**, S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya.

## 1. Peta Struktur Workspace Baku

```text
pinjamlab-lab-pemrograman-2/
├── AGENTS.md                        # Aturan global wajib lintas sesi
├── PROMPT.md                        # Playbook eksekusi Fase 0–6
├── README.md                        # Dokumentasi utama repositori
├── .gitignore                       # Blokir biner, cache, *.db, dan .env
├── .agent/
│   ├── rules/
│   │   └── pinjamlab-guardrails.md  # Always-On guardrails
│   └── workflows/
│       └── run-module-phase.md      # Alur standar pengerjaan 1 modul
├── .github/
│   └── profile/
│       └── README.md                # Halaman profil GitHub Organization
├── materials/                       # PDF Modul 1–5 & arsip zip starter
├── code/
│   ├── Module1/                     # Kode C++20 & Python 3.12 Modul 1
│   ├── Module2/                     # Kode C++20 & Python 3.12 Modul 2
│   ├── Module3/                     # Kode C++20 & Python 3.12 Modul 3
│   ├── Module4/                     # Kode C++20 & Python 3.12 Modul 4
│   └── Module5/                     # Kode C++20 & Python 3.12 Modul 5
├── modul-1-oop-lanjut/              # Studi pendahuluan, praktikum, laporan, PPT M1
├── modul-2-struktur-data/           # Dokumentasi, PREDICTION.md, laporan M2
├── modul-3-eksepsi-modular/         # Dokumentasi, PREDICTION.md, laporan M3
├── modul-4-gui-file-io/             # Dokumentasi, PREDICTION.md, laporan M4
├── modul-5-basis-data-testing-git/  # Dokumentasi, PREDICTION.md, laporan M5
└── docs/
    └── index.html                   # Portal GitHub Pages & tautan presentasi
```

## 2. Standar Toolchain

- **C++20**:
  - Kompilasi wajib dengan `-std=c++20 -Wall -Wextra` (dan `-Werror` bila didukung starter modul).
  - Uji memori dan UB menggunakan `-fsanitize=address,undefined` (ASan/UBSan). Apabila toolchain lokal (mis. MinGW Windows) tidak menyertakan `libasan`, catat kondisi toolchain secara jujur dan sertakan bukti ekuivalen (mis. destructor-trace / live-object counter) atau uji dengan Clang/WSL bila tersedia.
  - Target benchmark Modul 2 wajib terpisah dan dikompilasi dengan `-O2`.
- **Python 3.12**:
  - Patuh PEP 8 dan type hints modern (`list[str]`, `T | None`, `dict[str, int]`).
  - Dilarang menggunakan mutable default arguments (`def f(x=[])`).
  - Setiap `open()` wajib eksplisit menyertakan `encoding="utf-8"`.
- **Verifikasi Satu Perintah**:
  - Setiap modul wajib diverifikasi menggunakan `./run_tests.sh` (Catch2 / `mini_catch.hpp` + `pytest`).
  - **Dilarang keras** menghapus, mengomentari, atau melemahkan assertion test bawaan agar lulus.

## 3. Invariant Arsitektur Lintas Modul (Dilarang Dilanggar)

- **Modul 1 (OOP Lanjut)**:
  - Kelas dasar polimorfik wajib memiliki `virtual ~Class() = default;`.
  - Hindari *object slicing* (gunakan pointer pintar `std::unique_ptr<Equipment>` atau referensi `const Equipment&`).
  - `AssetTag` wajib immutable (ter-normalisasi) dan mematuhi kontrak hash: `a == b => hash(a) == hash(b)`.
- **Modul 2 (Struktur Data & Template)**:
  - `LinkedList<T>` (Rule of Five) dan `HashMap<K, V>` (separate chaining, load factor, `rehash()`) dibangun dari nol.
  - Dilarang mengarang angka benchmark atau mengubah `PREDICTION.md` setelah benchmark/eksekusi dijalankan.
- **Modul 3 (Eksepsi & Pemrograman Modular)**:
  - Arsitektur 4 layer wajib: `app -> service -> io -> domain`.
  - Gerbang `grep` kemurnian `domain/`: bebas `fstream`, `iostream`, `cout`, `csv`, `print`, `open(`.
  - Dilarang `catch (...) {}` kosong atau bare `except: pass`.
- **Modul 4 (GUI & File I/O)**:
  - Gerbang `grep` isolasi `tkinter`: hanya boleh muncul di `app/`.
  - Worker thread (`daemon=True`) dilarang menyentuh widget secara langsung — wajib lewat `queue.Queue` + polling `after()`.
  - Parser CSV C++ wajib *byte-identical* (`diff`) dengan modul `csv` Python.
- **Modul 5 (Basis Data, Testing & Git — Capstone)**:
  - Wajib `PRAGMA foreign_keys = ON;`.
  - Seluruh kueri SQL wajib *parameterized query* (`?` / `sqlite3_bind_*`), dilarang string concatenation.
  - Wrapper RAII `Db` & `Stmt` di C++.
  - Dilarang commit `*.db`, `.env`, rahasia/API key, atau penanda merge conflict (`<<<<<<<`).

## 4. Protokol Kerja Berurutan & Integritas Akademik

1. Kerjakan **1 fase per sesi** secara berurutan (Fase 0 → Fase 1 → ... → Fase 6).
2. Wajib **100% PASS** `./run_tests.sh` (C++20 dan Python 3.12) sebelum pindah ke modul berikutnya.
3. Pada Modul 2–5, wajib **commit `PREDICTION.md` sebelum** menjalankan benchmark atau eksperimen target, dan tidak boleh diubah pasca-eksekusi.
4. Konfirmasi terlebih dahulu pilihan karya orisinal mahasiswa sebelum menulis implementasi *bring-your-own-input*.
5. Seluruh angka pengukuran, nilai hash, diff, dan transkrip terminal wajib berasal dari eksekusi nyata — dilarang memalsukan keluaran.
