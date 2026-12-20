# Laporan Analisis Formal — Modul 2: Struktur Data, Container & Template

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (`CatalogService`, `Repository<T, ID>`, `HashMap`, `LinkedList`, `CategoryTree`)

---

## 1. Ringkasan Implementasi & Verifikasi Otomatis

- **C++20 (`g++ 13.1.0 -std=c++20 -Wall -Wextra -Werror`):** `test_structures` (**8/8 PASS**) + `test_catalog` (**6/6 PASS**) = **14/14 PASS**, 0 warning.
- **Python 3.13 (`pytest 9.1.1`):** **19/19 PASS** dalam 0.14s.
- **Benchmark Empat Arah (`-O2`):** Tersimpan di [`code/Module2/sample-data/bench-results.csv`](../code/Module2/sample-data/bench-results.csv), direkonsiliasi terhadap [`PREDICTION.md`](PREDICTION.md) yang di-commit sebelumnya (`58605db`).

---

## 2. Analisis Tugas (A1–A5)

### A1. Hitung Manual Dedupe (54 Baris `my-catalog.csv`) & Keadaan `HashMap` Setelah 8 Tag Pertama

- **Perbandingan Dedupe pada `my-catalog.csv` (50 tag unik + 4 duplikat di baris 51–54):**
  - **Versi $O(n^2)$:** Baris 1–50 melakukan $0 + 1 + \dots + 49 = \frac{50 \times 49}{2} = 1.225$ perbandingan; baris 51 (`OS-101`, indeks 0) = 1; baris 52 (`RB-101`, indeks 10) = 11; baris 53 (`LP-101`, indeks 20) = 21; baris 54 (`OS-102`, indeks 1) = 2 → **Total = `1.260` perbandingan**.
  - **Versi Hash Set $O(n)$:** Setiap baris melakukan tepat 1 lookup hash ($O(1)$ rata-rata) → **Total = `54` operasi lookup** (23,3× lebih sedikit bahkan pada skala 54 baris!).

- **Keadaan Kotak-dan-Pointer `HashMap<std::string, int>(8)` Setelah 8 Tag Pertama (`OS-101..OS-108`) — Sesuai Output Nyata Kode:**

| Sisip # | Tag | `size` | `buckets (m)` | `rehashes` | Load Factor $\lambda = n/m$ | `bucketOf(tag)` | Peristiwa |
|---:|---|---:|---:|---:|---:|---:|---|
| 1 | `OS-101` | 1 | 8 | 0 | `0.1250` | `1` | Sisip ke `bucket[1]` |
| 2 | `OS-102` | 2 | 8 | 0 | `0.2500` | `2` | Sisip ke `bucket[2]` |
| 3 | `OS-103` | 3 | 8 | 0 | `0.3750` | `3` | Sisip ke `bucket[3]` |
| 4 | `OS-104` | 4 | 8 | 0 | `0.5000` | `5` | Sisip ke `bucket[5]` |
| 5 | `OS-105` | 5 | 8 | 0 | `0.6250` | `1` | Collision di `bucket[1]` (`OS-105 -> OS-101`) |
| 6 | `OS-106` | 6 | 8 | 0 | `0.7500` | `6` | Tepat di batas `kMaxLoad = 0.75` |
| 7 | `OS-107` | 7 | 8 | 0 | `0.8750` | `0` | Melampaui `0.75`! |
| 8 | `OS-108` | 8 | **16** | **1** | **`0.5000`** | `0` | **`rehash(8 -> 16)` terpicu sebelum sisip!** |

```text
Keadaan Akhir HashMap (m = 16, n = 8, λ = 0.5000, rehashes = 1):
bucket[ 0] -> [OS-108] -> [OS-107] -> ∅   (chain panjang 2)
bucket[ 1] -> [OS-105] -> [OS-101] -> ∅   (chain panjang 2)
bucket[ 3] -> [OS-103] -> ∅
bucket[10] -> [OS-102] -> ∅
bucket[13] -> [OS-104] -> ∅
bucket[14] -> [OS-106] -> ∅
(bucket lainnya: ∅)
```

### A2. Bukti Kesesuaian dari Nol & Satu Perilaku Tidak Identik

- **Bukti Kesesuaian:** Test `From-scratch match on my-catalog.csv` membuktikan `HashMap` dan `std::unordered_map` menyimpan 50 key dan nilai denda yang persis sama, dan `LinkedList::toVector()` sama persis dengan `std::vector` pada 54 baris.
- **Satu Perilaku yang Tidak Identik:** **Urutan iterasi & jaminan referensi/pointer saat `rehash()`** — `HashMap::find()` mengembalikan `std::optional<V>` (salinan nilai), bukan iterator stabil seperti `std::unordered_map::find()`. Untuk tipe `Item` kecil di Modul 2 perbedaan ini **dapat diterima** karena mencegah *dangling pointer*, namun untuk objek besar non-copyable (seperti `std::unique_ptr<Equipment>`), `HashMap` perlu mengembalikan `V*` atau iterator agar tidak menyalin nilai.

### A3. Ringkasan Benchmark 4 Arah, Spesifikasi Mesin, Pencocokan & Crossover Point

- **Mesin:** Windows 11 (`win32`) · MinGW `g++ (GCC) 13.1.0 -std=c++20 -O2` · Python `3.13.0`.
- **Hasil Kunci ($n = 10^6$):** C++ `HashMap` (`160.6 ns`) < C++ `std::unordered_map` (`339.3 ns`) < Python `dict` (`669.8 ns`) << C++ `vector` (`2.85 ms`) << Python `list` (`40.13 ms`). Rasio terlambat ÷ tercepat = **`249.890×`**.
- **Crossover Point:** C++20 di **$n \approx 16\text{–}32$**; Python 3.13 di **$n \approx 2\text{–}4$**.
- **Pencocokan lengkap:** Tercatat rinci pada [`02-praktikum.md`](02-praktikum.md#33-paragraf-pencocokan-jujur-terhadap-predictionmd) melawan [`PREDICTION.md`](PREDICTION.md) tanpa suntingan pasca-eksekusi.

### A4. Dua Kondisi Realistis Saat Struktur Pilihan (`HashMap`) Berhenti Menang

1. **Query Rentang (*Range Query*) & Iterasi Terurut Alfabetis:** Permintaan seperti *"tampilkan seluruh tag dari `OS-101` sampai `OS-110` urut alfabetis"* tidak bisa dilayani $O(\log n + k)$ oleh `HashMap` karena fungsi hash mengacak urutan bucket; ia terpaksa menyalin seluruh $n$ elemen dan mengurutkannya ($O(n \log n)$). Di sini `std::map` (Red-Black Tree) menang.
2. **Beban Kerja Didominasi Iterasi Penuh / Tekanan Memori atau Serangan *HashDoS*:** Array bucket + alokasi node terpisah pada `HashMap` menyebabkan *cache miss* berulang saat iterasi penuh dibandingkan `std::vector` contiguous; dan jika penyerang mengirim key adversarial yang seluruhnya jatuh ke satu bucket, pencarian merosot dari $O(1)$ ke $O(n)$.

### A5. Panduan Persiapan Pertahanan Lisan (Viva)

- **Diff perbaikan $O(n^2)$:** Menunjukkan penggantian nested loop pemindaian array (`356.4 ms` @ $10^4$, DNF @ $10^6$) dengan `std::unordered_set` (`4.14 ms` @ $10^4$, `914.25 ms` @ $10^6$).
- **Justifikasi `search()`:** Exact tag memakai `repo_.findById(tag)` ($O(1)$ hash index), sedangkan substring model *case-insensitive* memindai `repo_.all()` ($O(n)$) karena hash tidak mendukung pencocokan substring; trade-off: memori tambahan untuk indeks tag.
- **Baris `loadFactor()` & `rehash()`:** `hash_map.hpp` baris 62 (`if (loadFactor() > kMaxLoad) rehash(buckets_.size() * 2);`) — mengalokasikan array bucket $2\times$, memindahkan seluruh node tanpa `new`/`delete` baru, dan menaikkan `rehashes_`.
- **Satu angka benchmark tak terduga:** `HashMap` buatan tangan (`160.6 ns`) mengalahkan `std::unordered_map` (`339.3 ns`) di $n = 10^6$ — dijelaskan jujur karena *pre-sizing* bucket, hit-only workload, dan ketiadaan overhead modulo prima.

---

## 3. Rubrik Penilaian Modul 2 (Verbatim RPS)

| Kriteria Penilaian | Bobot | Deskripsi Capaian Maksimal (Skor 4) |
|---|---:|---|
| Pemilihan struktur data (justifikasi & Big-O) | **25%** | Setiap struktur dipilih berdasarkan pola akses yang dinyatakan, disertai analisis Big-O dan trade-off eksplisit. |
| Implementasi struktur data/koleksi dengan templates/generics | **30%** | `LinkedList` & `HashMap` dari nol dengan template C++20, benar dan bebas leak; hasil identik container standar. |
| Kebenaran & efisiensi program | **25%** | Seluruh unit test lulus di kedua bahasa, bebas sanitizer report, $O(n^2)$ ditemukan dan diperbaiki dengan bukti pengukuran. |
| Kualitas & kerapian kode | **10%** | Mengikuti pedoman modern C++20 dan PEP 8, penamaan bermakna, tidak ada duplikasi. |
| Laporan/demo & ketepatan waktu | **10%** | Laporan terstruktur, analisis A1–A5 mendalam, prediksi terdokumentasi sebelum pengukuran, viva terjawab. |
