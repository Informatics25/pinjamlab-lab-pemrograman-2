# Laporan Analisis Formal — Modul 1: Pemrograman Berorientasi Objek Lanjut

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (C++20 & Python 3.12)

---

## 1. Konteks Domain & Invariant

**PinjamLab** mengelola siklus peminjaman peralatan laboratorium lintas departemen. Batas domain Modul 1 mencakup lima entitas inti (`AssetTag`, `Equipment` + turunan `Laptop`/`Oscilloscope`/`RoboticArm`/`EquipmentBundle`, `Member`, dan `Loan`) dengan invariant wajib berikut:

1. **`AssetTag`:** `code_` tidak pernah kosong, selalu ter-normalisasi (*trimmed* + huruf kapital), immutable, dan memenuhi 4 aksioma ekuivalensi + konsistensi hash FNV-1a (`a == b => hash(a) == hash(b)`).
2. **`Equipment`:** `model_` tidak kosong; transisi state hanya mengikuti mesin state sah (`AVAILABLE <-> LOANED` dan `AVAILABLE <-> MAINTENANCE`); destruktor wajib `virtual`.
3. **`Oscilloscope` & `RoboticArm`:** `bandwidthMHz > 0`, `channels > 0`, `dof > 0`, `payloadGrams > 0`.
4. **`Member`:** `0 <= activeLoans_ <= maxLoans()` (`STUDENT = 2`, `STAFF = 3`, `FACULTY = 5`).
5. **`Loan`:** `loanId_` tidak kosong, pointer `equipment_` dan `member_` non-null, `daysLoaned_ > 0`, `overdueDays_ >= 0`, dan `calculateFine() = overdueDays_ * equipment_->dailyFine()`.

---

## 2. Rancangan Arsitektur (UML Spine Vertikal)

Hierarki domain disusun dalam satu *spine* vertikal (`Role -> Member <- Loan -> Equipment <- {Laptop, Oscilloscope, RoboticArm, EquipmentBundle}` dengan `EquipmentBundle` mengagregasi `1..* Equipment`). Diagram lengkap tersaji pada [`02-praktikum.md`](02-praktikum.md#12-uml-class-diagram-format-spine-vertikal).

Keputusan arsitektur utama:
- `Loan` hanya bergantung pada antarmuka abstrak `Equipment` (*Dependency Inversion*), sehingga penambahan `Oscilloscope`, `RoboticArm`, maupun `EquipmentBundle` tidak mengubah satu baris pun kode `Loan`.
- `EquipmentBundle` menerapkan **Composite Pattern** untuk peminjaman paket multi-alat dengan diskon 10%.

---

## 3. Implementasi & Pemetaan Bahasa (C++20 ↔ Python 3.12)

| Mekanisme C++20 | Idiom Python 3.12 | File Pasangan |
|---|---|---|
| Pure virtual (`= 0`) + `virtual ~Equipment() = default;` | `abc.ABC` + `@abstractmethod` | `equipment.hpp` ↔ `equipment.py` |
| `private:` + `[[nodiscard]] const noexcept` getter | `_attr` + `@property` read-only | `oscilloscope.hpp` ↔ `oscilloscope.py`, `robotic_arm.hpp` ↔ `robotic_arm.py` |
| `operator==` + `std::hash<AssetTag>` (FNV-1a) | `__eq__` + `__hash__` (`custom_hash()` FNV-1a) | `asset_tag.hpp` ↔ `asset_tag.py` |
| `std::vector<std::shared_ptr<Equipment>>` | `list[Equipment]` (default `None`, bukan `[]`) | `bundle.hpp` ↔ `bundle.py` |
| `operator<` untuk urutan `Loan` | `@total_ordering` (`__lt__`, `__eq__`) | `loan.hpp` ↔ `loan.py` |

---

## 4. Verifikasi Test Otomatis & Pemeriksaan Memori

### Transkrip Aktual Eksekusi Test Suite (100% PASS)

```text
=== C++20: g++ (GCC 13.1.0 MinGW) -std=c++20 -Wall -Wextra (0 warnings) ===
===============================================================================
Running test suite (4 test cases)...
===============================================================================
PASSED: AssetTag: Normalization and validation
PASSED: AssetTag: 5-Case Mathematical Equality Contract
PASSED: AssetTag: Hash Consistency and std::unordered_set Deduplication
PASSED: AssetTag: Custom 5-element FNV-1a deduplication for original tags
===============================================================================
All tests finished: 4 passed, 0 failed.
===============================================================================
===============================================================================
Running test suite (7 test cases)...
===============================================================================
PASSED: Polymorphism: Dynamic dispatch across Equipment hierarchy
PASSED: Equipment: State transitions and exception guards
PASSED: Member: Encapsulation and quota limits
PASSED: Loan: Overdue fine calculation and ordering
PASSED: Composition over inheritance: EquipmentBundle
PASSED: Original Subclasses: Oscilloscope and RoboticArm dispatch and invariants
PASSED: Composition Lab 3.1: Third bundle variant (MechatronicsKit) with zero new classes
===============================================================================
All tests finished: 7 passed, 0 failed.
===============================================================================

=== Python 3.13.0 / pytest 9.1.1 ===
code/Module1/py/tests/test_asset_tag.py::test_asset_tag_creation_and_normalization PASSED [  8%]
code/Module1/py/tests/test_asset_tag.py::test_equality_contract PASSED                    [ 16%]
code/Module1/py/tests/test_asset_tag.py::test_hash_consistency_and_deduplication PASSED   [ 25%]
code/Module1/py/tests/test_asset_tag.py::test_custom_fnv1a_deduplication_original_tags PASSED [ 33%]
code/Module1/py/tests/test_domain.py::test_abstract_class_cannot_be_instantiated PASSED   [ 41%]
code/Module1/py/tests/test_domain.py::test_polymorphic_daily_fine_and_dispatch PASSED     [ 50%]
code/Module1/py/tests/test_domain.py::test_equipment_state_transitions PASSED             [ 58%]
code/Module1/py/tests/test_domain.py::test_member_quota_encapsulation PASSED              [ 66%]
code/Module1/py/tests/test_domain.py::test_loan_fine_calculation_and_ordering PASSED      [ 75%]
code/Module1/py/tests/test_domain.py::test_composition_over_inheritance_bundle PASSED     [ 83%]
code/Module1/py/tests/test_domain.py::test_original_subclasses_oscilloscope_and_robotic_arm PASSED [ 91%]
code/Module1/py/tests/test_domain.py::test_composition_lab3_third_bundle_variant_mechatronics_kit PASSED [100%]
============================= 12 passed in 0.24s ==============================
```

### Status AddressSanitizer & Bukti Kebocoran Memori (Defect B)

```text
$ g++ -std=c++20 -fsanitize=address ...
ld.exe: cannot find -lasan: No such file or directory
collect2.exe: error: ld returned 1 exit status

=== Bukti Ekuivalen Live-Object Destructor Trace (MinGW GCC 13.1.0) ===
Warning saat non-virtual dtor: -Wdelete-non-virtual-dtor
Before fix (non-virtual ~Equipment): leaked TrackedBuffer count = 1
After fix (virtual ~Equipment + unique_ptr): leaked TrackedBuffer count = 0
```

---

## 5. Analisis Tugas (A1–A4)

### A1. Tabel Dynamic Dispatch Manual (Eksekusi Nyata GCC 13.1.0 x86_64)

Iterasi atas `std::vector<std::unique_ptr<Equipment>>` berisi 3 item (`Laptop`, `Oscilloscope`, `RoboticArm`). Pada Itanium C++ ABI (GCC), slot 0 & slot 1 ditempati oleh *complete/deleting virtual destructor*, slot 2 oleh `dailyFine()`, dan slot 3 oleh `categoryName()`:

| Indeks `i` | Kelas Konkret | Alamat Heap Objek | Nilai `vptr` (`+0x00`) | Slot Vtable `dailyFine()` | Alamat Fungsi Diresolusi (`dailyFine`) | Alamat Slot 0 (`~dtor`) | Return `dailyFine()` | Akumulasi Denda (Rp) |
|---:|---|---|---|---|---|---|---:|---:|
| `0` | `Laptop` | `0x1e8581c7ef0` | `0x7ff75bc70d90` | Slot `2` | `0x7ff75bc65270` | `0x7ff75bc64b00` | `50.000` | `50.000` |
| `1` | `Oscilloscope` | `0x1e8581c2270` | `0x7ff75bc70d60` | Slot `2` | `0x7ff75bc65220` | `0x7ff75bc64930` | `60.000` | `110.000` |
| `2` | `RoboticArm` | `0x1e8581c22d0` | `0x7ff75bc70d30` | Slot `2` | `0x7ff75bc651d0` | `0x7ff75bc64730` | `75.000` | `185.000` |

**Analisis:** Kode mesin di dalam loop (`item->dailyFine()`) identik pada ketiga iterasi; perbedaan perilaku 100% ditentukan oleh alamat `vptr` berbeda di `+0x00` tiap objek heap yang mengarah ke tabel vtable masing-masing kelas di segmen read-only.

### A2. Verifikasi Kecocokan Hash FNV-1a dari Nol (C++20 vs Python 3.13)

| Elemen | Input Mentah | Normalisasi | Hash FNV-1a 64-bit C++20 | Hash FNV-1a 64-bit Python | `hash % 8` | Bucket `std::unordered_set` (`mod 11`) | Status |
|---:|---|---|---|---|---:|---:|---|
| 1 | `"OS-001"` | `OS-001` | `0x1fccb9a602633e1d` | `0x1fccb9a602633e1d` | `5` | `7` | Disisipkan |
| 2 | `"RB-001"` | `RB-001` | `0x45530a4dd6c3e15b` | `0x45530a4dd6c3e15b` | `3` | `5` | Disisipkan |
| 3 | `"  os-001 "` | `OS-001` | `0x1fccb9a602633e1d` | `0x1fccb9a602633e1d` | `5` | `7` | Duplikat ditolak (`==`) |
| 4 | `"LP-001"` | `LP-001` | `0x8e2588f145a7180f` | `0x8e2588f145a7180f` | `7` | `2` | Disisipkan |
| 5 | `"rb-001"` | `RB-001` | `0x45530a4dd6c3e15b` | `0x45530a4dd6c3e15b` | `3` | `5` | Duplikat ditolak (`==`) |

Kedua bahasa menghasilkan nilai hash 64-bit **identik bit-per-bit** dan mendeduplikasi 5 masukan menjadi **3 anggota unik** (`OS-001`, `RB-001`, `LP-001`).

### A3. Keterbatasan Operasional Realistis yang Memerlukan Redesign

1. **Skema Denda Progresif Non-Linear & Batas Plafon (*Fine Cap*):** Saat ini `Loan::calculateFine()` mengasumsikan formula linear sederhana `overdueDays_ * equipment_->dailyFine()`. Di operasional laboratorium nyata, denda sering bertingkat (hari 1–3 tarif normal, hari >3 naik 1,5×, lalu berhenti di batas plafon harga penggantian alat). Solusinya memerlukan pemisahan strategi perhitungan denda (*Strategy Pattern*: `FinePolicy`) keluar dari `Equipment::dailyFine()`.
2. **Alat dengan Kepemilikan Multi-Laboratorium & Peminjaman Parsial Bundel:** Saat ini `EquipmentBundle` mengasumsikan seluruh item dalam paket selalu dipinjam dan dikembalikan bersamaan dengan satu state tunggal. Jika satu `Oscilloscope` di dalam `MechatronicsKit` rusak di tengah peminjaman dan masuk `MAINTENANCE`, model saat ini belum menyinkronkan state agregat bundel secara otomatis dengan state masing-masing komponennya — memerlukan *Observer/Domain Event* atau pemisahan entitas `BundleReservation` dari `Equipment`.

### A4. Panduan Persiapan Pertahanan Lisan (Viva)

- **Menjelaskan `git diff` subclass orisinal:** Tunjukkan commit `feat(m1): add Oscilloscope, RoboticArm, FNV-1a hash, and state machine` — soroti validasi invariant di konstruktor (`bandwidthMHz > 0`, `dof > 0`), `override` pada `dailyFine()`/`categoryName()`, serta commit Lab 3.1 yang hanya menyentuh 32 baris test (0 kelas baru) saat menambah `MechatronicsKit`.
- **Justifikasi `virtual ~Equipment() = default;`:** Menempatkan destruktor di **slot 0** vtable sehingga `delete basePtr` (atau `~unique_ptr<Equipment>()`) melakukan *indirect jump* ke `~Oscilloscope()` / `~RoboticArm()` terlebih dahulu sebelum `~Equipment()`, mencegah kebocoran sumber daya turunan dan UB.
- **Menjawab *"Siapa yang memiliki objek ini, dan kapan ia dihancurkan?"*:**
  - Di `test_domain.cpp` (`std::vector<std::unique_ptr<Equipment>> labInventory`): vector `labInventory` memiliki setiap `unique_ptr<Equipment>` secara eksklusif; seluruh objek heap `Laptop`, `Oscilloscope`, dan `RoboticArm` dihancurkan deterministik tepat pada tanda kurung kurawal penutup `}` fungsi `TEST_CASE`.
  - Di `Loan` & `EquipmentBundle`: kepemilikan bersama dikelola oleh `std::shared_ptr<Equipment>`; objek dibebaskan saat pemilik terakhir keluar dari scope dan reference count menyentuh 0.

---

## 6. Rubrik Penilaian Modul 1 (Verbatim RPS)

| Kriteria Penilaian | Bobot | Deskripsi Capaian Maksimal (Skor 4) |
|---|---:|---|
| Perancangan class & enkapsulasi | **25%** | Invariant terlindungi sempurna, konstruktor memvalidasi input, pemisahan private/public tepat di kedua bahasa. |
| Inheritance & polymorphism | **25%** | Hierarki class logis, pure virtual interface diimplementasikan benar, dynamic dispatch terbukti di C++ & Python. |
| Kebenaran & keberjalanan program | **25%** | Seluruh unit test Catch2 & pytest lulus 100%, bebas leak, script `./run_tests.sh` berjalan lancar. |
| Gaya & kerapian kode | **15%** | Mengikuti pedoman modern C++20 dan PEP 8 Python, penamaan bermakna, tidak ada kode duplikat. |
| Laporan/demo & ketepatan waktu | **10%** | Laporan terstruktur rapi, analisis A1–A4 mendalam, viva terjawab dengan pemahaman mendalam. |

*Nilai Akhir = $\sum (\text{Bobot \%} \times \text{Skor}/4)$.*
