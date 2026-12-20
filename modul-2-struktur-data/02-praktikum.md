# Rangkuman Praktikum — Modul 2: Struktur Data, Container & Template

**Repositori Kode:** [`code/Module2/`](../code/Module2/)  
**Mesin Pengukuran:** Windows 11 (`win32`) · MinGW `g++ (GCC) 13.1.0` (`-std=c++20 -O2`) · Python `3.13.0` (`pytest 9.1.1`)

---

## Praktikum 1: Pola Akses, `my-catalog.csv` & Insiden GTA Online

### 1.1 Pemetaan Container Starter & Tabel Pola Akses 5 Operasi `CatalogService`

| Operasi `CatalogService` | Frekuensi Panggilan | Kompleksitas | Container Pilihan | Pengorbanan (*Trade-Off*) |
|---|---|---|---|---|
| `load(path)` (tolak duplikat) | 1× saat startup ($n$ baris) | $O(n)$ rata-rata | `std::vector<Item>` + `HashMap<string, size_t>` (`dict` Python) | Memori tambahan untuk indeks hash ~2× jumlah elemen |
| `contains(tag)` / `byTag(tag)` | Sangat tinggi (setiap transaksi) | **$O(1)$ rata-rata** | Indeks `HashMap` / `dict` di dalam `Repository<Item, string>` | Urutan iterasi tidak terurut alfabetis |
| `search(query, category, exact)` | Tinggi (interaktif user) | $O(1)$ exact tag; $O(n)$ substring | Indeks hash untuk `exactTag=true`; `vector`/`list` untuk substring | Substring *case-insensitive* tetap memindai $O(n)$ karena hash tidak mendukung substring |
| `byCategory(category)` | Sedang | $O(n)$ scan (atau $O(1)$ jika ditambah indeks sekunder) | `vector` / `list` | Tidak menambah biaya sinkronisasi indeks sekunder saat mutasi |
| `CategoryTree::dfs()/bfs()` | Rendah (menu/laporan hierarki) | $O(V + E)$ | `CategoryTree` + `Stack<Node*>` (DFS) / `Queue<Node*>` (BFS) | Alokasi node heap per kategori; tidak mendukung akses acak `[i]` |

### 1.2 Dataset Orisinal `my-catalog.csv`

[`code/Module2/sample-data/my-catalog.csv`](../code/Module2/sample-data/my-catalog.csv) berisi **54 baris** (**50 tag unik + 4 tag duplikat**: `OS-101`, `RB-101`, `LP-101`, `OS-102`) dan menambahkan **2 kategori baru** selaras Modul 1: `Oscilloscopes` (10 unit, Rp 60.000/hari) dan `RoboticArms` (10 unit, Rp 75.000/hari).

### 1.3 Refleksi Insiden GTA Online (Februari 2021)

Insiden waktu muat 6 menit GTA Online yang dibongkar peneliti **t0st** (28 Februari 2021) dan diperbaiki Rockstar Games (15 Maret 2021, pangkas ~70%) adalah kegagalan **praktik rekayasa**, bukan sekadar salah tulis kode. Cacat $O(n^2)$ pada pengecekan duplikat ~63.000 item bertahan tujuh tahun karena setiap unit test hanya memeriksa katalog kecil di mana ratusan perbandingan selesai dalam mikrodetik dan menghasilkan keluaran fungsional yang 100% benar. Orang luar dengan *profiler* menemukannya dalam sehari karena ia mengukur di skala produksi. Agar cacat serupa tertangkap dalam sepekan, tim wajib memasang *performance regression benchmark* berskala produksi di CI dan mewajibkan review pola akses sebelum menulis loop. Pada rancangan kami, titik paling berisiko mengalami cacat serupa adalah memanggil `CatalogService::search()` (yang $O(n)$) di dalam loop atas seluruh permintaan peminjaman — yang dicegah dengan menyediakan `contains(tag)` / `byTag(tag)` berindeks $O(1)$.

---

## Praktikum 2: Primitif Template dari Nol, `LinkedList` Python & Diagnosis Cacat

### 2.1 Primitif C++20 dari Nol & Kesesuaian

Seluruh primitif (`Stack<T>`, `Queue<T>`, `LinkedList<T>` Rule of Five, `HashMap<K, V>` separate chaining + `kMaxLoad = 0.75` + `rehash()`, dan `CategoryTree` DFS/BFS) lulus **14/14 test C++20** (`-Wall -Wextra -Werror`) dan **19/19 test Python**, terbukti menghasilkan himpunan key dan nilai identik dengan `std::unordered_map` (50 unik) serta `std::vector` (54 baris) pada `my-catalog.csv`.

### 2.2 Porting `LinkedList` ke Python ($N = 10.000$ elemen)

- `list.__contains__` bawaan Python: **`374.16 µs/lookup`**
- `LinkedList.contains` buatan tangan di Python: **`1892.43 µs/lookup`**
- **Rasio:** **`5.06× lebih lambat`** — karena `list` Python adalah array pointer C yang diiterasi oleh loop C internal (`list_contains`), sedangkan `LinkedList` Python harus melompat antar-objek heap Python (`_Node`) melalui bytecode interpreter yang diinterpretasi pada setiap iterasi.

### 2.3 Diagnosis & Perbaikan Cacat A ($O(n^2)$ Dedupe) & Cacat B (Iterator Invalidation)

| Skala $n$ | Sebelum (`O(n^2)` Dedupe) | Sesudah (`O(n)` HashSet) | Percepatan |
|---:|---:|---:|---:|
| `100` | `0.1199 ms` | `0.0952 ms` | `1.26×` |
| `10.000` | `356.4067 ms` | `4.1392 ms` | **`86.11×`** |
| `1.000.000` | **DNF** (>5×10¹¹ perbandingan, ~10⁴ detik) | **`914.2513 ms`** | **>10.000×** |

- **Cacat B (Iterator Invalidation):** Menghapus elemen `std::vector` sambil iterasi membatalkan iterator; diperbaiki dengan dua cara terverifikasi identik: (1) menangkap return iterator `it = v.erase(it);` dan (2) `std::erase_if(v, pred);` (C++20). *(Catatan toolchain: MinGW GCC 13.1.0 tidak menyertakan `libasan`, dicatat jujur sesuai `AGENTS.md` §2).*

---

## Praktikum 3: Benchmark Empat Arah (`-O2`), Crossover Point & Pencocokan Jujur

### 3.1 Hasil Nyata Benchmark Empat Arah ([`sample-data/bench-results.csv`](../code/Module2/sample-data/bench-results.csv))

**Mesin:** Windows 11 (`win32`) · MinGW `g++ (GCC) 13.1.0` (`-std=c++20 -O2`) · Python `3.13.0` · Median 7 run setelah warm-up, akumulator mencegah *dead-code elimination*.

| Implementasi | Prediksi (`PREDICTION.md`) | $n = 10^2$ (ns) | $n = 10^4$ (ns) | $n = 10^6$ (ns) |
|---|---|---:|---:|---:|
| **C++20 hand-built `HashMap`** | Peringkat 2 (~150–400 ns @ $10^6$) | **`17.2`** | **`46.0`** | **`160.6`** |
| **C++20 `std::unordered_map`** | Peringkat 1 (~100–250 ns @ $10^6$) | `21.4` | `79.1` | `339.3` |
| **Python 3.13 `dict`** | Peringkat 3 (~250–800 ns @ $10^6$) | `111.5` | `201.1` | `669.8` |
| **C++20 `std::vector` linear scan** | Peringkat 4 (~1–3 ms @ $10^6$) | `297.5` | `30,365.0` | `2,853,922.0` |
| **Python 3.13 `list` linear scan** | Peringkat 5 (~8–20 ms @ $10^6$) | `3,283.5` | `447,003.0` | `40,132,414.5` |
| **Slowest ÷ Fastest** | ~50.000×–100.000× | **190.9×** | **9,717.5×** | **249,890.5×** |

### 3.2 Titik Persilangan (*Crossover Point*) Terukur

- **C++20 (`std::vector` vs `std::unordered_map`, `-O2`):** `n=16` → `vector` menang (`42.6 ns` vs `68.0 ns`); mulai **`n=32`** `unordered_map` unggul telak (`35.9 ns` vs `113.2 ns`). Titik persilangan: **$n \approx 16\text{–}32$**.
- **Python 3.13 (`list` vs `dict`):** `n=2` hampir seri (`188.3 ns` vs `182.6 ns`); mulai **`n=4`** `dict` unggul konsisten (`181.0 ns` vs `222.4 ns`). Titik persilangan: **$n \approx 2\text{–}4$**.
- **Implikasi katalog ≤ 30 item:** Di C++, `std::vector` masih sangat kompetitif bahkan bisa lebih cepat dari hash map; namun di Python, `dict` sudah menang sejak 4 item.

### 3.3 Paragraf Pencocokan Jujur terhadap `PREDICTION.md`

1. **Prediksi yang benar:** Bentuk kurva kompleksitas 100% sesuai teori — pemindaian linear tumbuh linear 100× setiap $n$ naik 100× (`297.5 ns → 30.3 µs → 2.85 ms` di C++ dan `3.28 µs → 447 µs → 40.1 ms` di Python), sementara seluruh struktur hash naik perlahan ~9–15× dari $10^2$ ke $10^6$ akibat melebihi kapasitas cache L2/L3. Python `dict` (`669.8 ns`) juga tepat berada di dalam rentang prediksi (`250–800 ns`).
2. **Prediksi yang meleset (temuan mengejutkan):** Saya memprediksi `std::unordered_map` akan mengalahkan `HashMap` buatan tangan, tetapi faktanya **`HashMap` buatan tangan justru menang 2,1× lebih cepat (`160.6 ns` vs `339.3 ns` di $n = 10^6$)**, dan rasio `Slowest ÷ Fastest` mencapai **`249.890×`** (lebih tinggi dari prediksi `50.000–100.000×` karena `py_list` di $10^6$ mencapai `40.1 ms`).
3. **Mengapa kita tetap patut curiga pada kemenangan `HashMap` buatan tangan:** (a) Harness benchmark melakukan *pre-sizing* bucket `HashMap` sehingga tidak pernah mengalami *rehash* di tengah pengukuran, dan (b) benchmark hanya menguji *hit-only lookup* (semua key pasti ada) tanpa *erase* atau *collision* adversarial; selain itu `std::unordered_map` di `libstdc++` menanggung *modulo bilangan prima* per lookup dan struktur *forward-list* umum untuk menjaga kompatibilitas standar iterator C++.
