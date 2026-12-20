# Modul 1 — Pemrograman Berorientasi Objek Lanjut

**Sub-CPMK-1:** Mampu menerapkan pemrograman berorientasi objek lanjut (*inheritance, polymorphism, interface, encapsulation*).  
**Mindset Modul 1:** *"Siapa yang memiliki objek ini, dan kapan objek ini dilepaskan?"*

## 4 Lapisan Konsep Modul 1

1. **Lapisan 1 — Rancangan:** Enkapsulasi, invariant kelas, dan kontrak abstrak (`= 0` / `abc.ABC`).
2. **Lapisan 2 — Mekanisme:** `vptr`, `vtable`, *dynamic dispatch*, tata letak memori objek, dan *object slicing*.
3. **Lapisan 3 — Kontrak:** Semantik nilai, 4 aksioma kesetaraan, dan kontrak hash FNV-1a (`a == b => h(a) == h(b)`).
4. **Lapisan 4 — Masa Hidup:** RAII deterministik (`std::unique_ptr`/`std::shared_ptr`), *reference counting*/GC Python, dan *Composite Pattern* (`EquipmentBundle`).

## Artefak Orisinal & Hasil Verifikasi

- **Subclass 1:** `Oscilloscope` (`Rp 60.000/hari`, `bandwidthMHz`, `channels`)
- **Subclass 2:** `RoboticArm` (`Rp 75.000/hari`, `dof`, `payloadGrams`)
- **Varian Bundel ke-3 (Lab 3.1):** `MechatronicsKit` via komposisi `EquipmentBundle` (`git diff --stat`: 2 file test, +32 baris, **0 kelas baru**)
- **Status Test:** C++20 **11/11 PASS** (0 warning `-Wall -Wextra`) · Python 3.13 **12/12 PASS**

## Navigasi Folder

- [01-studi-pendahuluan.md](01-studi-pendahuluan.md) — Pembahasan Q1–Q5, diagram, kode berpasangan, & pustaka wajib
- [02-praktikum.md](02-praktikum.md) — Rangkuman Lab 1–3, UML, State Machine, FNV-1a, Defect A/B, & perbandingan 5 dimensi
- [03-laporan-analisis.md](03-laporan-analisis.md) — Laporan formal, transkrip test, Analisis A1–A4, & rubrik penilaian
- [presentasi-modul-1.html](presentasi-modul-1.html) — Presentasi HTML interaktif khusus Modul 1 (offline-ready)
- [`code/Module1/`](../code/Module1/) — Kode sumber C++20 & Python 3.12
