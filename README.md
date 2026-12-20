# PinjamLab — Praktikum Laboratorium Pemrograman II

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Bahasa Berpasangan:** C++20 & Python 3.12

**PinjamLab** adalah sistem peminjaman peralatan laboratorium yang dikembangkan secara bertahap dari Modul 1 hingga Modul 5 untuk membandingkan arsitektur, memori, performa, penanganan error, GUI/I/O, serta persistensi SQLite secara berdampingan antara C++20 dan Python 3.12.

## Struktur Folder

```text
pinjamlab-lab-pemrograman-2/
├── AGENTS.md                        # Panduan aturan global & invariant lintas modul
├── .gitignore                       # Pengecualian biner, cache, *.db, dan .env
├── .agent/
│   ├── rules/pinjamlab-guardrails.md
│   └── workflows/run-module-phase.md
├── .github/profile/README.md        # Profil GitHub Organization
├── materials/                       # PDF Modul 1–5 & arsip zip starter
├── code/Module1..5/                 # Implementasi C++20 & Python 3.12 per modul
├── modul-1-oop-lanjut/              # Studi pendahuluan, praktikum, laporan & PPT M1
├── modul-2-struktur-data/           # Dokumentasi, PREDICTION.md & laporan M2
├── modul-3-eksepsi-modular/         # Dokumentasi, PREDICTION.md & laporan M3
├── modul-4-gui-file-io/             # Dokumentasi, PREDICTION.md & laporan M4
├── modul-5-basis-data-testing-git/  # Dokumentasi, PREDICTION.md & laporan M5
└── docs/index.html                  # Portal GitHub Pages & tautan presentasi
```

## Verifikasi Cepat per Modul

```bash
# Masuk ke direktori modul (contoh: Modul 1)
cd code/Module1
./run_tests.sh

# Benchmark Modul 2 (-O2)
cd code/Module2
./run_bench.sh

# Aplikasi GUI / CLI Modul 4 & 5
cd code/Module4
./run_app.sh
```

## Publikasi GitHub & Integritas Akademik

- **GitHub Pages (Monorepo):** Aktifkan GitHub Pages pada branch `main` dengan folder `/docs` agar `docs/index.html` dan presentasi tiap modul dapat diakses langsung.
- **Disiplin `PREDICTION.md`:** Khusus Modul 2–5, prediksi wajib di-commit *sebelum* menjalankan benchmark/eksekusi target dan tidak dimodifikasi sesudahnya.
- **Keaslian Karya & Viva:** Setiap modul memuat artefak orisinal mahasiswa serta transkrip verifikasi nyata dari eksekusi lokal.
