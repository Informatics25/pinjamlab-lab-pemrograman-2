---
description: Alur standar pengerjaan satu fase modul PinjamLab (C++20 & Python 3.12)
---

# Workflow: `/run-module-phase`

1. **Audit Referensi & Starter**: Baca PDF modul terkait di `materials/` dan audit starter code di `code/ModuleN/`.
2. **Konfirmasi Karya Orisinal & Prediksi**: Konfirmasi input/artefak orisinal mahasiswa; khusus Modul 2–5, commit `PREDICTION.md` sebelum menjalankan eksekusi/benchmark.
3. **Implementasi Berpasangan**: Implementasikan solusi C++20 & Python 3.12 beserta unit test dan perbaikan defect bawaan.
4. **Verifikasi Penuh**: Jalankan `./run_tests.sh` (serta `./run_bench.sh` / ASan / `diff` sesuai modul) sampai 100% PASS tanpa warning/leak.
5. **Sinkronisasi Dokumentasi**: Tulis hasil nyata, transkrip terminal, dan tabel analisis ke folder `modul-N-.../`.
6. **Audit Git**: Periksa `git status` agar bersih dari biner, `*.db`, `.env`, dan secrets, lalu siapkan pesan commit kecil yang bermakna.
