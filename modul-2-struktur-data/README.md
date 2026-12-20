# Modul 2 — Struktur Data, Container & Template

**Sub-CPMK-2:** Mampu mengimplementasikan struktur data & koleksi (*list, stack, queue, map, tree*) dengan *generics*.  
**Mindset Modul 2:** *"Sebelum menulis loop, tanyakan struktur mana yang membuat pencarian ini O(1)."*

## 4 Layer Modul 2

1. **Layer 1 — Pilih:** Pola akses, Big-O, & trade-off container.
2. **Layer 2 — Bangun:** Tata letak memori contiguous vs linked, Template C++20 (`Stack`, `Queue`, `LinkedList`, `HashMap`, `CategoryTree`).
3. **Layer 3 — Rusak:** $O(n^2)$ tak sengaja (insiden GTA Online 2021) & *iterator invalidation*.
4. **Layer 4 — Ukur:** Prediksi tertulis (`PREDICTION.md`) → Benchmark 4 arah `-O2` → Pencocokan jujur & *crossover point*.

## Ringkasan Hasil Nyata

- **Dataset Orisinal:** `my-catalog.csv` (54 baris: 50 unik + 4 duplikat; kategori baru `Oscilloscopes` & `RoboticArms`).
- **Status Test:** C++20 **14/14 PASS** (`-Wall -Wextra -Werror`) · Python 3.13 **19/19 PASS**.
- **Benchmark $n = 10^6$:** C++ `HashMap` **`160.6 ns`** vs `std::unordered_map` `339.3 ns` vs Python `dict` `669.8 ns` vs Python `list` **`40.13 ms`** (**249.890×** selisih).

## Navigasi Folder

- [01-studi-pendahuluan.md](01-studi-pendahuluan.md) — Pembahasan Q1–Q5 & insiden GTA Online 2021
- [PREDICTION.md](PREDICTION.md) — Prediksi benchmark 4 arah (di-commit sebelum run)
- [02-praktikum.md](02-praktikum.md) — Rangkuman Praktikum 1–3, benchmark, crossover point, & pencocokan jujur
- [03-laporan-analisis.md](03-laporan-analisis.md) — Laporan formal, Analisis A1–A5, & rubrik penilaian
- [presentasi-modul-2.html](presentasi-modul-2.html) — Presentasi HTML interaktif khusus Modul 2 (offline-ready)
- [`code/Module2/`](../code/Module2/) — Kode sumber C++20 & Python 3.13
