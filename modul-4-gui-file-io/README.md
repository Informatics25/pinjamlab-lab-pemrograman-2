# Modul 4 — GUI, Pemrograman Berbasis Event & File I/O

**Sub-CPMK-5:** Mampu membangun antarmuka (*GUI/event-driven*) & penanganan berkas (*file I/O*).  
**Mindset Modul 4:** *"Apakah ini berjalan pada UI thread?"*

## 4 Lapisan Konsep Modul 4

1. **Lapisan 1 — Bangun Permukaan:** Widget `tkinter`, container `grid()`, widget tree, & view state machine (`IDLE`, `WORKING`, `FILTERING`, `ERROR`, `DONE`).
2. **Lapisan 2 — Rangkai Perilaku:** Event loop `mainloop()`, event queue, dispatch, & pemisahan View vs Service.
3. **Lapisan 3 — Jangan Blokir:** Worker thread (`daemon=True`) + `queue.Queue` + `after()` (max gap `2199.2 ms → 139.9 ms`).
4. **Lapisan 4 — Persisten:** Path portabel (`pathlib`/`std::filesystem`), UTF-8 vs Latin-1 mojibake, parser CSV C++20 byte-identical, & round-trip CSV vs JSON.

## Artefak Orisinal & Hasil Verifikasi

- **Fitur GUI Orisinal:** Tombol & handler `_on_member_summary()` (*Member Summary*) + state `STATE_FILTERING` di [`view.py`](../code/Module4/py/pinjamlab/app/view.py).
- **Status Test:** C++20 `test_csv` **9/9 PASS** (0 warning) · Cross-language CSV SHA-256 **100% Byte-Identical** · `tkinter`-only-in-`app/` **CLEAN** · Python `pytest` **13/13 PASS**.

## Navigasi Folder

- [01-studi-pendahuluan.md](01-studi-pendahuluan.md) — Pembahasan Q1–Q5, diagram event loop/encoding, & Python 2→3
- [PREDICTION.md](PREDICTION.md) — Prediksi round-trip CSV vs JSON & responsiveness (di-commit sebelum run)
- [02-praktikum.md](02-praktikum.md) — Rangkuman Praktikum 1–3, tabel binding, tabel responsiveness & parser, & pencocokan
- [03-laporan-analisis.md](03-laporan-analisis.md) — Laporan formal, Analisis A1–A5, & rubrik penilaian
- [presentasi-modul-4.html](presentasi-modul-4.html) — Presentasi HTML interaktif khusus Modul 4 (offline-ready)
- [`code/Module4/`](../code/Module4/) — Kode sumber GUI Python 3.13 & Parser CSV C++20
