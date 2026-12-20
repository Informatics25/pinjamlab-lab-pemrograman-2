# Studi Pendahuluan — Modul 2: Struktur Data, Container & Template

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (`CatalogService`, `Repository<T, ID>`, & Primitif Struktur Data)  
**Sub-CPMK-2:** Mampu mengimplementasikan struktur data & koleksi (*list, stack, queue, map, tree*) dengan *generics* (template C++20 & duck typing + type hints Python 3.12).

---

## Q1. Cost Model dan Big-O

### (a) Lima Kelas Pertumbuhan Big-O pada Domain PinjamLab

Secara formal, $f(n) = O(g(n))$ berarti terdapat konstanta $c > 0$ dan $n_0$ sehingga $f(n) \le c \cdot g(n)$ untuk semua $n \ge n_0$ `[U4, Bab 1.4]`.

| Kelas Big-O | Definisi Intuitif | Contoh Operasi PinjamLab | Dampak Jika $n$ Digandakan ($n \to 2n$) |
|---|---|---|---|
| **$O(1)$** | Waktu konstan, tidak bergantung ukuran data $n$ | `CatalogService::contains(tag)` via `HashMap` / `dict` (`index.contains(tag)`) | Waktu jalan $\times 1$ (tetap) |
| **$O(\log n)$** | Ruang pencarian dibelah dua setiap langkah | Pencarian tag pada `std::map<std::string, Item>` (Red-Black Tree) | Bertambah tepat $+1$ langkah perbandingan |
| **$O(n)$** | Memeriksa setiap elemen secara linear satu kali | `CatalogService::search(substring)` (pencocokan substring model *case-insensitive*) | Waktu jalan $\times 2$ |
| **$O(n \log n)$** | Mengurutkan seluruh katalog (*divide & conquer*) | `std::sort` seluruh katalog berdasarkan `dailyFine` atau `tag` | Waktu jalan sedikit di atas $\times 2$ ($2n(\log n + 1)$) |
| **$O(n^2)$** | Loop bersarang membandingkan setiap pasangan elemen | Deduplikasi naif: memeriksa `tag in seen_list` di dalam loop pemuatan $n$ baris | Waktu jalan $\times 4$ |

### (b) Analisis *Amortised* $O(1)$ pada `std::vector::push_back`

Meskipun satu pemanggilan `std::vector::push_back` dapat memicu realokasi berbiaya $O(n)$ (menyalin seluruh elemen lama ke buffer baru), `std::vector` menumbuhkan kapasitas secara **geometris** (faktor pertumbuhan $\approx 2\times$ di GCC `libstdc++`). Untuk menyisipkan $n$ elemen dari kosong, realokasi terjadi pada kapasitas $1, 2, 4, 8, \dots, n$, sehingga total penyalinan adalah:
$$1 + 2 + 4 + \dots + n = \sum_{i=0}^{\log_2 n} 2^i = 2n - 1 < 2n$$
Total biaya $n$ operasi `push_back` adalah $< 3n$ operasi dasar, sehingga rata-rata per operasi adalah $\frac{3n}{n} = O(1)$ *amortised* `[U1, Bab 11]`, `[U4, Bab 1.3]`. Syarat mutlaknya adalah pertumbuhan **multiplikatif**; jika kapasitas ditambah konstanta tetap $+k$, total salinan menjadi $O(n^2/k)$ (*kuadratik*).

### (c) Kasus Realistis Saat $O(n)$ Mengalahkan $O(1)$

Big-O sengaja membuang faktor konstanta. Pada katalog kecil ($n = 8$ elemen `std::vector<int>` atau `std::vector<std::string>` pendek), pemindaian linear $O(n)$ sering **mengalahkan** lookup $O(1)$ pada `std::unordered_map` karena:
1. **CPU Cache Line (64 byte) & Hardware Prefetcher:** Seluruh 8 elemen contiguous di `std::vector` muat dalam 1–2 *cache line* L1 (~1 ns), tanpa *cache miss* (~100 ns ke RAM).
2. **Overhead Konstanta Hash Map:** `unordered_map` harus menghitung fungsi hash, modulo jumlah bucket, mengindeks array bucket, lalu *pointer-chasing* ke node heap yang tersebar di memori. Pemindaian linear baru kalah setelah melewati **titik persilangan (*crossover point*)**, biasanya pada puluhan elemen.

---

## Q2. Sequence Container dan Tata Letak Memori

### (a) Diagram Tata Letak Memori `std::vector` vs `std::list` (5 Elemen)

```text
std::vector<int> (5 elemen) — SATU BLOK CONTIGUOUS (alamat dijamin berdampingan +4 byte)
┌────────┬────────┬────────┬────────┬────────┬────────┬────────┬────────┐
│   50   │   60   │   75   │   35   │   40   │ [cap]  │ [cap]  │ [cap]  │
└────────┴────────┴────────┴────────┴────────┴────────┴────────┴────────┘
 0x1000   0x1004   0x1008   0x100C   0x1010   (cadangan kapasitas, capacity = 8)
 └─ 1 cache line (64B) langsung menarik semua elemen sekaligus!

std::list<int> (5 elemen) — 5 ALOKASI HEAP TERPISAH (alamat TERSEBAR, tidak berdampingan)
head ──▶ [prev=∅ | 50 | next] ──▶ [prev | 60 | next] ──▶ [prev | 75 | next] ──▶ ... ──▶ [prev | 40 | ∅]
          @0x7A10                  @0x3C88                @0xB204                        @0x5F40
          (setiap node +16 byte pointer prev/next + rawan cache miss di setiap hop!)
```

### (b) Mekanisme Realokasi `std::vector` & Verifikasi Eksperimental Growth Factor

Ketika `size() == capacity()` lalu `push_back()` dipanggil: (1) mengalokasikan blok heap baru sebesar `capacity * growth_factor`, (2) memindahkan/menyalin seluruh elemen lama ke blok baru, (3) membebaskan blok lama — **seluruh iterator, pointer, dan referensi ke elemen lama menjadi invalid**.

Cara memverifikasi *growth factor* secara eksperimental (bukan sekadar membaca dokumentasi): jalankan loop `push_back` dari 0 hingga 100 dan cetak `v.capacity()` setiap kali berubah. Pada GCC `libstdc++` (MinGW), deret yang tercetak adalah `1, 2, 4, 8, 16, 32, 64, 128` (faktor pertumbuhan **2.0×**); pada MSVC `1.5×`.

### (c) `list` Python (Array Pointer) vs `std::vector<int>` C++

```text
Python list [50, 60, 75]: Array contiguous berisi POINTER (PyObject*) — bukan nilai langsung!
┌─────────┬─────────┬─────────┐
│ 0x90A0  │ 0x90C0  │ 0x90E0  │   (8 byte per pointer pada 64-bit)
└────┬────┴────┬────┴────┬────┘
     ▼         ▼         ▼
  PyLong(50) PyLong(60) PyLong(75)  (masing-masing ~28 byte objek heap PyObject!)
```

- **Mengapa `lst[i]` cepat ($O(1)$):** Menghitung alamat pointer tetap `base + i * 8` (satu operasi aritmetika + satu dereference).
- **Mengapa 1 juta integer jauh lebih boros di Python:** `std::vector<int>` berukuran $10^6 \times 4\text{ B} \approx 4\text{ MB}$. Sebaliknya, `list[int]` Python menyimpan $10^6 \times 8\text{ B}$ array pointer ($\approx 8\text{ MB}$) **ditambah** $10^6 \times 28\text{ B}$ objek `PyLong` ($\approx 28\text{ MB}$), total **$\approx 36\text{ MB}$** (9× lebih besar) `[U3, Bab 2]`.

---

## Q3. Generisitas: Template versus Duck Typing

### (a) Instansiasi Template C++ (*Monomorphization*)

Saat compiler C++ menemui `Stack<int>` dan `Stack<std::string>` dalam program yang sama, compiler melakukan **instansiasi template pada waktu kompilasi**: ia menyalin cetak biru `template<typename T> class Stack` dan menghasilkan **dua kelas konkret terpisah** dengan kode mesin masing-masing di dalam biner `[U1, Bab 12]`. Keunggulannya: kecepatan penuh (*zero-cost abstraction*, tanpa *boxing* atau *virtual dispatch*) dan pengecekan tipe ketat saat kompilasi; biayanya: ukuran biner lebih besar (*code bloat*) dan pesan error template lebih panjang.

### (b) Duck Typing Python vs Template C++

Python hanya memiliki **satu objek kelas** `Stack` saat runtime tanpa instansiasi per tipe. Selama objek yang di-push mendukung operasi yang dipanggil (prinsip *"if it walks like a duck..."*), kode berjalan `[U3, Bab 3]`.
- **Kapan type error ditemukan:** Di **C++20** saat **compile time** sebelum program ter-link. Di **Python 3.12** baru saat **runtime** ketika baris yang memanggil operasi tidak kompatibel benar-benar tereksekusi.

### (c) Type Hints *Erased* di Python & Peran `mypy`

Type hint seperti `s: Stack[int] = Stack()` di Python **dihapus (*erased*) saat runtime** — interpreter tidak memverifikasinya.
- **Contoh bug konkret:** Memanggil `s.push("LP-001")` pada `Stack[int]`, lalu nanti di jalur pelaporan denda menjalankan `total += s.pop()`. Di C++, `Stack<int>::push("LP-001")` langsung ditolak compiler; di Python, bug diam-diam lolos hingga jalur `total += ...` meledak dengan `TypeError` di hadapan pengguna (kecuali proyek menjalankan *static type checker* seperti **`mypy`** di pipeline CI).

---

## Q4. Hashing, Bucket, dan Tree

### (a) Separate Chaining, Load Factor $\lambda = n/m$, dan `rehash()`

```text
HashMap (m = 8 bucket, n = 5 entri -> load factor λ = 5/8 = 0.625)
bucket[0] -> ∅
bucket[1] -> ∅
bucket[2] -> ["LP-001", ThinkPad] -> ∅
bucket[3] -> ["RB-001", Dobot] -> ["OS-002", Tektronix] -> ∅   (collision: chain panjang 2)
bucket[4] -> ∅
bucket[5] -> ["OS-001", Rigol] -> ∅
bucket[6] -> ∅
bucket[7] -> ["PR-014", Epson] -> ∅
```

- **Separate chaining:** Setiap slot array bucket menyimpan *linked list* (rantai) kecil untuk menampung seluruh key yang jatuh ke indeks `hash(key) % m` yang sama `[U4, Bab 3.4]`.
- **Load factor:** $\lambda = \frac{n}{m}$ (rata-rata panjang rantai per bucket).
- **Saat $\lambda > \text{max\_load\_factor()}$ (mis. `0.75` atau `1.0`):** `HashMap` / `std::unordered_map` memanggil `rehash(2 * m)` — mengalokasikan array bucket baru berukuran $2m$, menghitung ulang `hash(key) % (2m)` untuk setiap entri, dan memindahkan semua $n$ node. Biaya satu kali `rehash` adalah **$O(n)$**, tetapi karena terjadi secara geometris, biaya penyisipan tetap **$O(1)$ amortised**.

### (b) Mengapa Hash Lookup $O(1)$ Rata-Rata, dan Skenario *Worst-Case* $O(n)$

Pencarian memakan rata-rata $1 + \lambda/2$ perbandingan **hanya jika** fungsi hash menyebar key secara merata. Jika fungsi hash buruk (mis. `h(tag) = tag.size()`) atau penyerang sengaja mengirim $n = 10^6$ key yang semuanya memetakan ke bucket yang sama (*HashDoS*), seluruh $10^6$ entri menumpuk di **satu rantai tunggal**. Setiap lookup merosot menjadi pemindaian linear **$O(n)$** ($\approx 500.000$ perbandingan rata-rata; memasukkan $10^6$ key menjadi $O(n^2) \approx 5 \times 10^{11}$ operasi).

### (c) `std::map` (Tree) vs `std::unordered_map` (Hash Table) & Query PinjamLab

| Aspek | `std::map` (Red-Black Tree) | `std::unordered_map` (Hash Table) |
|---|---|---|
| Pencarian / Sisip / Hapus | $O(\log n)$ *worst-case* terjamin | $O(1)$ rata-rata, $O(n)$ *worst-case* |
| Urutan Iterasi | **Terurut otomatis** berdasarkan key | Tidak ditentukan (*arbitrary*) |
| Range Query (`lower_bound..upper_bound`) | **$O(\log n + k)$** sangat efisien | $O(n)$ (harus memindai semua bucket) |

- **Query PinjamLab yang membutuhkan Tree (`std::map` / `CategoryTree`):** *"Tampilkan seluruh aset dengan tag dalam rentang `LP-001` hingga `OS-999` secara alfabetis"* atau *"Cetak seluruh hierarki kategori peralatan dalam urutan kedalaman (DFS) / per level (BFS)"*. Hash map tidak dapat melayani *range query* maupun urutan hierarki tanpa menyalin dan mengurutkan ulang seluruh $n$ entri ($O(n \log n)$).

```text
CategoryTree (PinjamLab)
                Catalog (BFS:1)
       ┌───────────┼───────────┐
  Computing(2)  Optics(3)  Engineering(4)
   ┌─────┴─────┐    │       ┌──────┴──────┐
Laptops(5) Tablets(6) Proj.(7) Oscilloscopes(8) RoboticArms(9)

DFS (Stack): Catalog -> Computing -> Laptops -> Tablets -> Optics -> Proj. -> Engineering -> Oscilloscopes -> RoboticArms
BFS (Queue): Catalog -> Computing -> Optics -> Engineering -> Laptops -> Tablets -> Proj. -> Oscilloscopes -> RoboticArms
```

---

## Q5. Insiden Teknik Nyata: Waktu Muat Enam Menit GTA Online (2021)

### (a) Ringkasan Kronologis Insiden

Selama ~7 tahun, pemain *Grand Theft Auto Online* (PC) mengalami waktu muat ~6 menit. Pada **28 Februari 2021**, peneliti independen bernama **t0st** memublikasikan analisis profiling biner ritelnya (*"How I cut GTA Online loading times by 70%"*, `nee.lv/2021/02/28/How-I-cut-GTA-Online-loading-times-by-70/`). Ia menemukan bottleneck tunggal pada pemrosesan berkas JSON katalog item sebesar ~10 MB (~63.000 item) yang terdiri dari dua cacat: (1) panggilan `strlen()` berulang pada buffer JSON saat parsing karakter demi karakter, dan (2) pemeriksaan duplikat item berulang $O(n^2)$ sebelum memasukkan ke array. Pada **15 Maret 2021**, **Rockstar Games** secara resmi mengonfirmasi temuan t0st, memberikan *bug bounty* sebesar **$10.000**, dan merilis patch resmi (Title Update 1.53) yang memangkas waktu muat hingga **~70%**.

### (b) Pseudokode Cacat $O(n^2)$ & Perbandingan Jumlah Operasi ($n = 63.000$)

```cpp
// Cacat O(n^2): memindai seluruh array yang sudah ada untuk setiap item baru
for (const auto& item : json_items) {          // n = 63.000 iterasi
    bool exists = false;
    for (const auto& saved : catalog_array) {  // hingga i perbandingan
        if (saved.hash == item.hash) { exists = true; break; }
    }
    if (!exists) catalog_array.push_back(item);
}
```

- **Versi $O(n^2)$ pada $n = 63.000$ item unik:**
  $$\frac{n(n-1)}{2} = \frac{63.000 \times 62.999}{2} \approx \mathbf{1{,}984{,}468{,}500} \approx \mathbf{1{,}98 \times 10^9\text{ perbandingan!}}$$
- **Versi Hash Set $O(n)$ (`std::unordered_set`):**
  $$\approx n = \mathbf{63.000\text{ lookup}}\quad (\text{pengurangan } \sim \mathbf{31.500\times}\text{ lebih sedikit operasi!})$$

### (c) Mengapa Cacat Ini Bukan Soal "C++ Lambat" dan Lolos dari Unit Test

Kode yang lambat maupun kode perbaikannya sama-sama ditulis dalam C++; cacatnya adalah **pilihan struktur data** (array + pemindaian linear alih-alih hash set). Unit test tidak menangkapnya karena unit test memverifikasi **kebenaran fungsional** pada input kecil ($n = 5$ atau $n = 20$), di mana 190 perbandingan hanya memakan mikrodetik dan menghasilkan himpunan unik yang persis sama dengan hash set. Tanpa *performance test* berskala produksi atau *profiling* berkala, cacat kuadratik tetap tak terlihat hingga konten game membengkak selama bertahun-tahun `[P2, Bab 5]`.

### (d) Titik Berisiko Serupa di Modul 1 & Pencegahannya

Pada Modul 1, `EquipmentBundle::addItem(std::shared_ptr<Equipment> item)` menyimpan item dalam `std::vector<std::shared_ptr<Equipment>> items_`. Jika kita menambahkan pemeriksaan duplikat tag dengan memindai `items_` secara linear di dalam loop pemuatan ribuan komponen, operasi tersebut langsung menjadi $O(n^2)$. Pencegahannya adalah mendampingi `items_` dengan indeks `std::unordered_set<AssetTag>` (memanfaatkan FNV-1a Modul 1) sehingga pemeriksaan duplikat selalu $O(1)$ rata-rata `[U2, Item 13 & 18]`.

---

## Daftar Pustaka Wajib

- **[U1]** Stroustrup, B. (2022). *A Tour of C++* (3rd ed.), Bab 11–13 (Containers, Algorithms, Utilities).
- **[U2]** Meyers, S. (2014). *Effective Modern C++*, Items 13 (Prefer `const_iterator`s) & 18 (`std::unique_ptr`).
- **[U3]** Ramalho, L. (2022). *Fluent Python* (2nd ed.), Bab 2 (An Array of Sequences) & Bab 3 (Dictionaries and Sets).
- **[U4]** Sedgewick, R. & Wayne, K. (2011). *Algorithms* (4th ed.), Bab 1.3–1.4 (Bags, Queues, Stacks, Analysis of Algorithms) & Bab 3.1–3.4 (Symbol Tables, BST, Hash Tables).
- **[P2]** Martin, R. C. (2017). *Clean Architecture*, Bab 5 (Programming Paradigms & Design Boundaries).
