# PREDICTION.md — Prediksi Benchmark Empat Arah Modul 2

> **DISIPLIN INTEGRITAS AKADEMIK (`AGENTS.md` §4):**
> Berkas ini **WAJIB di-commit ke Git SEBELUM** menjalankan `./run_bench.sh` atau pengukuran benchmark 4 arah apa pun, dan **DILARANG diubah** setelah benchmark dijalankan. Timestamp commit menjadi bukti kronologis prediksi.

---

## 1. Prediksi Peringkat (Tercepat → Terlambat pada $n = 10^6$)

1. **Peringkat 1 (Tercepat):** C++20 `std::unordered_map` — struktur hash standar yang telah dioptimasi di `libstdc++`, dikompilasi ke kode mesin `-O2` tanpa overhead interpreter.
2. **Peringkat 2:** C++20 `HashMap` buatan tangan (*separate chaining*, `kMaxLoad = 0.75`) — dikompilasi `-O2` dengan overhead *pointer-chasing* per node `new Node` yang lebih sederhana dibanding `std::unordered_map`.
3. **Peringkat 3:** Python 3.13 `dict` — compact hash table CPython yang sangat matang (ditulis dalam C, hash string di-cache di `PyUnicodeObject`), tetapi setiap iterasi loop pengujian di Python tetap menanggung overhead bytecode interpreter Python.
4. **Peringkat 4:** C++20 `std::vector` linear scan — kompleksitas $O(n)$, sangat cepat pada $n = 10^2$ berkat lokalitas cache L1, tetapi naik linear 100× setiap $n$ naik 100×.
5. **Peringkat 5 (Terlambat):** Python 3.13 `list` linear scan — kompleksitas $O(n)$ ditambah dereference pointer `PyObject*` + overhead perbandingan string di level Python.

---

## 2. Prediksi Orde Besaran Waktu per Lookup (nanodetik/lookup)

| Implementasi | Kompleksitas | Prediksi $n = 10^2$ | Prediksi $n = 10^4$ | Prediksi $n = 10^6$ |
|---|---|---:|---:|---:|
| **C++20 `std::unordered_map`** | $O(1)$ rata-rata | ~10–25 ns | ~20–50 ns | ~100–250 ns |
| **C++20 hand-built `HashMap`** | $O(1)$ rata-rata | ~15–40 ns | ~30–80 ns | ~150–400 ns |
| **Python 3.13 `dict`** | $O(1)$ rata-rata | ~30–80 ns | ~50–120 ns | ~250–800 ns |
| **C++20 `std::vector` linear scan** | $O(n)$ | ~100–300 ns | ~10.000–30.000 ns | ~1.000.000–3.000.000 ns (1–3 ms) |
| **Python 3.13 `list` linear scan** | $O(n)$ | ~800–2.000 ns | ~80.000–200.000 ns | ~8.000.000–20.000.000 ns (8–20 ms) |
| **Rasio Terlambat ÷ Tercepat** | — | ~100× | ~5.000× | ~50.000× – 100.000× |

*(Catatan: baris hash tidak sepenuhnya datar dari $n = 10^2$ ke $10^6$ — diperkirakan naik ~5×–15× akibat tabel hash melampaui kapasitas cache L1/L2/L3 sehingga terjadi lebih banyak cache miss ke RAM).*

---

## 3. Hipotesis Eksplisit: Custom `HashMap` C++20 vs `dict` Python 3.13

- **Hipotesis:** Saya memprediksi **C++20 hand-built `HashMap` akan mengalahkan Python `dict` pada semua skala ($10^2, 10^4, 10^6$)** dengan selisih sekitar **2×–5× lebih cepat**, **bukan** karena struktur bucket-nya lebih canggih dari *compact dict* CPython, melainkan karena harness benchmark C++ mengeksekusi loop pengujian langsung sebagai kode mesin `-O2` tanpa overhead dispatch bytecode Python per lookup.
- **Kemungkinan Prediksi Salah:** Jika `HashMap` C++ mengalami banyak *heap fragmentation* dari alokasi node `new Node` yang tersebar (sehingga kalah lokalitas cache terhadap *compact open-addressing array* milik `dict` CPython) atau `std::hash<std::string>` harus meng-hash ulang string di setiap lookup sementara `PyUnicodeObject` Python meng-cache hash-nya, maka selisihnya bisa sangat tipis atau bahkan `dict` Python bisa mendekati/mengalahkan `HashMap` buatan tangan pada sebagian ukuran $n$.

---

## 4. Prediksi Titik Persilangan (*Crossover Point*)

- **C++20 (`std::vector` linear scan vs `std::unordered_map`):** Diperkirakan berada di kisaran **$n \approx 16\text{–}64$ elemen** (karena elemen contiguous di `std::vector` muat dalam beberapa cache line L1).
- **Python 3.13 (`list` linear scan vs `dict`):** Diperkirakan lebih rendah, di kisaran **$n \approx 4\text{–}16$ elemen** (karena perbandingan objek Python di loop linear jauh lebih mahal daripada satu lookup `dict` yang dikerjakan di level C).
