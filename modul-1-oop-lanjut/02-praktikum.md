# Rangkuman Praktikum — Modul 1: Pemrograman Berorientasi Objek Lanjut

**Repositori Kode:** [`code/Module1/`](../code/Module1/)  
**Toolchain Terverifikasi:** MinGW GCC 13.1.0 (`g++ -std=c++20 -Wall -Wextra`) & Python 3.13.0 (`pytest 9.1.1`)

---

## Lab 1: Arsitektur Domain, Pemodelan UML & Refleksi Insiden

### 1.1 Dua Kategori Peralatan Orisinal & Dataset Sampel

Dua subclass orisinal `Equipment` yang dirancang dan diimplementasikan:

| Subclass | Tarif Denda Harian | Spesifikasi Unik | Validasi Invariant Konstruktor |
|---|---|---|---|
| **`Oscilloscope`** | `Rp 60.000 / hari` | `bandwidthMHz` (int), `channels` (int) | `bandwidthMHz > 0`, `channels > 0` |
| **`RoboticArm`** | `Rp 75.000 / hari` | `dof` (int), `payloadGrams` (int) | `dof > 0`, `payloadGrams > 0` |

Empat record sampel baru telah ditambahkan ke [`code/Module1/sample-data/equipment.csv`](../code/Module1/sample-data/equipment.csv):
```csv
OS-002,Tektronix TBS1102C,Oscilloscope,60000,AVAILABLE
OS-003,Keysight DSOX1204G,Oscilloscope,60000,MAINTENANCE
RB-001,Dobot Magician Lite,RoboticArm,75000,AVAILABLE
RB-002,Niryo Ned2 6-DOF,RoboticArm,75000,AVAILABLE
```

### 1.2 UML Class Diagram (Format Spine Vertikal)

```mermaid
classDiagram
    direction TB

    class Role {
        <<enumeration>>
        STUDENT = 2
        STAFF = 3
        FACULTY = 5
    }

    class Member {
        -memberId_ : string
        -name_ : string
        -role_ : Role
        -activeLoans_ : int
        +canBorrow() bool
        +recordLoan() void
        +recordReturn() void
    }

    class Loan {
        -loanId_ : string
        -daysLoaned_ : int
        -overdueDays_ : int
        +calculateFine() int
        +operator<(other) bool
    }

    class AssetTag {
        <<value>>
        -code_ : string
        +getCode() string
        +operator==(other) bool
        +customHash() size_t
    }

    class Equipment {
        <<abstract>>
        #tag_ : AssetTag
        #model_ : string
        #state_ : EquipmentState
        +dailyFine()* int
        +categoryName()* string
        +markLoaned() void
        +markReturned() void
        +sendToRepair() void
        +repaired() void
        +~Equipment() virtual
    }

    class Laptop {
        -ramGb_ : int
        -processor_ : string
        +dailyFine() int
        +categoryName() string
    }

    class Oscilloscope {
        -bandwidthMHz_ : int
        -channels_ : int
        +dailyFine() int
        +categoryName() string
    }

    class RoboticArm {
        -dof_ : int
        -payloadGrams_ : int
        +dailyFine() int
        +categoryName() string
    }

    class EquipmentBundle {
        -items_ : vector~shared_ptr~Equipment~~
        +addItem(item) void
        +dailyFine() int
        +categoryName() string
    }

    Role <-- Member : uses
    Member "1" <-- "0..*" Loan : borrower
    Loan "0..*" --> "1" Equipment : polymorphic item
    AssetTag <-- Equipment : identity
    Equipment <|-- Laptop
    Equipment <|-- Oscilloscope
    Equipment <|-- RoboticArm
    Equipment <|-- EquipmentBundle
    EquipmentBundle o--> "1..*" Equipment : composes
```

### 1.3 Tabel State Machine `Equipment` (`Oscilloscope` & `RoboticArm`)

Catatan implementasi: state `UNDER_REPAIR` pada diagram modul dipetakan ke enum `EquipmentState::MAINTENANCE` di starter code agar kompatibel 100% dengan seluruh test bawaan, dengan metode `sendToRepair()` dan `repaired()` yang menegakkan prasyarat ketat.

| State Saat Ini | Metode Dipanggil | State Hasil / Exception | Status |
|---|---|---|---|
| `AVAILABLE` | `markLoaned()` | `LOANED` | Sah |
| `LOANED` | `markReturned()` | `AVAILABLE` | Sah |
| `AVAILABLE` | `sendToRepair()` | `MAINTENANCE` (`UNDER_REPAIR`) | Sah |
| `MAINTENANCE` (`UNDER_REPAIR`) | `repaired()` | `AVAILABLE` | Sah |
| `LOANED` | `markLoaned()` | `throw std::runtime_error` / `RuntimeError` (peminjaman ganda) | **Ditolak** |
| `MAINTENANCE` (`UNDER_REPAIR`) | `markLoaned()` | `throw std::runtime_error` / `RuntimeError` (barang sedang diperbaiki) | **Ditolak** |
| `LOANED` | `sendToRepair()` | `throw std::runtime_error` / `RuntimeError` (masih dipinjam) | **Ditolak** |
| `AVAILABLE` | `repaired()` | `throw std::runtime_error` / `RuntimeError` (tidak sedang diperbaiki) | **Ditolak** |

### 1.4 Refleksi Insiden Tony Hoare (*Billion-Dollar Mistake*)

Pada tahun 1965, Sir Tony Hoare menambahkan *null reference* ke ALGOL W semata-mata karena mudah diimplementasikan, tanpa memperkirakan bahwa selama lebih dari setengah abad keputusan tersebut melahirkan kelas kegagalan sistemik bernilai miliaran dolar. Pada bahasa berlevel sistem seperti C++, risiko *null* dan *dangling pointer* jauh melampaui sekadar program berhenti mendadak (*crash*). Ketika sebuah objek heap dibebaskan lewat `delete ptr` sementara salinan pointer lain masih hidup, pemanggilan metode virtual `ptr->dailyFine()` membaca `vptr` dari memori yang sudah bisa dialokasikan ulang oleh data tidak tepercaya (*Use-After-Free / UAF*). Penyerang yang mengendalikan isi blok heap tersebut dapat menyuntikkan alamat *fake vtable*, mengubah instruksi `call [rax + offset]` menjadi *Arbitrary Code Execution (ACE)* — pola eksploitasi yang berulang kali tercatat dalam CVE tingkat kritis pada browser dan sistem operasi.

C++20 modern menetralkan akar masalah ini di tingkat desain melalui kepemilikan eksplisit: `std::unique_ptr<Equipment>` memastikan hanya ada satu pemilik sehingga memori otomatis dibebaskan tepat saat scope berakhir, sementara `std::shared_ptr<Equipment>` menahan objek tetap hidup selama masih ada `Loan` atau `EquipmentBundle` yang merujuknya, dan referensi `const Equipment&` menolak nilai null secara sintaksis. Sementara itu, Python 3.12 menetralkan UAF melalui *reference counting* dan *garbage collector* terkelola; jika referensi bernilai `None`, runtime langsung memunculkan `AttributeError` yang *fail-fast* dan aman tanpa korupsi memori. Pelajaran utamanya bagi perekayasa perangkat lunak adalah tidak pernah membiarkan "ketiadaan objek" atau "kepemilikan memori" menjadi asumsi implisit — keduanya harus ditegakkan secara eksplisit oleh sistem tipe.

---

## Lab 2: Ekspansi Hierarki, Hashing FNV-1a dari Nol & Diagnosis Fault

### 2.1 Implementasi Berpasangan C++20 & Python 3.12

- **C++20:** [`oscilloscope.hpp`](../code/Module1/cpp/include/pinjamlab/oscilloscope.hpp), [`robotic_arm.hpp`](../code/Module1/cpp/include/pinjamlab/robotic_arm.hpp), pembaruan state machine di [`equipment.hpp`](../code/Module1/cpp/include/pinjamlab/equipment.hpp), unit test di [`test_domain.cpp`](../code/Module1/cpp/tests/test_domain.cpp).
- **Python 3.12:** [`oscilloscope.py`](../code/Module1/py/pinjamlab/oscilloscope.py), [`robotic_arm.py`](../code/Module1/py/pinjamlab/robotic_arm.py), ekspor di [`__init__.py`](../code/Module1/py/pinjamlab/__init__.py), unit test di [`test_domain.py`](../code/Module1/py/tests/test_domain.py).

### 2.2 Primitif Hash FNV-1a 64-bit dari Nol (`AssetTag`)

Kedua bahasa mengimplementasikan algoritma **64-bit FNV-1a** (`offset_basis = 14695981039346656037`, `prime = 1099511628211`) tanpa `std::hash<std::string>` ataupun hash bawaan teracak Python (`PYTHONHASHSEED`).

Hasil eksekusi nyata pada barisan 5 elemen `["OS-001", "RB-001", "  os-001 ", "LP-001", "rb-001"]`:

| # | Masukan Mentah | Normalisasi | Nilai Hash FNV-1a 64-bit (C++20 = Python) | `hash % 8` | Bucket `std::unordered_set` (11 bucket) |
|---|---|---|---|---|---|
| 1 | `"OS-001"` | `OS-001` | `0x1fccb9a602633e1d` | `5` | `7` |
| 2 | `"RB-001"` | `RB-001` | `0x45530a4dd6c3e15b` | `3` | `5` |
| 3 | `"  os-001 "` | `OS-001` | `0x1fccb9a602633e1d` | `5` *(tabrakan tepat dgn #1 → `operator==` dipanggil → duplikat ditolak)* | `7` |
| 4 | `"LP-001"` | `LP-001` | `0x8e2588f145a7180f` | `7` | `2` |
| 5 | `"rb-001"` | `RB-001` | `0x45530a4dd6c3e15b` | `3` *(tabrakan tepat dgn #2 → `operator==` dipanggil → duplikat ditolak)* | `5` |

Hasil deduplikasi: **5 elemen → 3 elemen unik** (`OS-001`, `RB-001`, `LP-001`) identik di `std::unordered_set<AssetTag>` C++20 maupun `set[AssetTag]` Python 3.13.

### 2.3 Investigasi Diagnosa-dan-Perbaikan (Defect A & Defect B)

- **Defect A (Hash tidak konsisten / hilang — diprediksi oleh Gambar 8B):**
  - *Reproduksi:* `BrokenHash` yang meng-hash alamat objek (`&t`) alih-alih `code_` memasukkan dua `OS-001` ke bucket berbeda sehingga `operator==` tidak pernah dipanggil → `BrokenHash set size for 2x OS-001: 2 (BUG: expected 1)`.
  - *Perbaikan:* Spesialisasi `std::hash<pinjamlab::AssetTag>` dan `__hash__` Python memakai FNV-1a atas `code_` yang ter-normalisasi → ukuran set menjadi **1** (dan **3** pada urutan 5 elemen).
- **Defect B (Destruktor dasar non-virtual — diprediksi oleh Gambar 6 slot 0):**
  - *Reproduksi:* Saat menghapus `BuggyOscilloscope` melalui `BuggyEquipmentBase*` tanpa `virtual ~BuggyEquipmentBase()`, GCC memunculkan warning `-Wdelete-non-virtual-dtor` dan destructor turunan dilewati (`Before fix: leaked TrackedBuffer count = 1`).
  - *Catatan Toolchain ASan:* Toolchain MinGW GCC 13.1.0 (bundel CLion Windows) tidak menyertakan pustaka `libasan` (`ld.exe: cannot find -lasan: No such file or directory`). Sesuai panduan `AGENTS.md` §2 dan fallback resmi modul, verifikasi ekuivalen dilakukan menggunakan **live-object destructor-trace counter** (`TrackedBuffer`).
  - *Perbaikan:* `virtual ~Equipment() = default;` (slot 0 vtable) + `std::unique_ptr<Equipment>` → `After fix: leaked TrackedBuffer count = 0`, 0 compiler warning pada `-Wall -Wextra`.

---

## Lab 3: Keputusan Arsitektur, Perbandingan Baseline & Verifikasi Bersih

### 3.1 Prediksi vs Pengukuran `git diff --stat` (Pewarisan vs Komposisi)

- **Prediksi (ditulis sebelum implementasi):** Penambahan varian bundel ke-3 (*Mechatronics Prototyping Kit*: `Laptop + Oscilloscope + RoboticArm`) melalui **Komposisi (`EquipmentBundle`)** akan memerlukan **0 kelas baru** dan hanya ~15–20 baris instansiasi/test per bahasa, jauh lebih kecil dibandingkan **Pewarisan** yang membutuhkan kelas turunan baru (`MechatronicsBundle`) + header/file baru di kedua bahasa.
- **Hasil Pengukuran Nyata (`git diff --stat`):**
```text
 code/Module1/cpp/tests/test_domain.cpp | 16 ++++++++++++++++
 code/Module1/py/tests/test_domain.py   | 16 ++++++++++++++++
 2 files changed, 32 insertions(+)
```
- **Kesimpulan:** Prediksi **terbukti tepat**. Nol file domain berubah dan nol kelas baru dibuat; denda otomatis terhitung `(50.000 + 60.000 + 75.000) × 0,9 = Rp 166.500`.

### 3.2 Tabel Perbandingan 5 Dimensi (C++20 vs Python 3.12)

| Dimensi Perbandingan | Implementasi C++20 | Implementasi Python 3.12 |
|---|---|---|
| **Baris Kode Boilerplate** | Lebih tinggi (~40–45 baris/kelas: header guard, `private:`/`public:`, `[[nodiscard]]`, `const noexcept`, `override`) | Lebih ringkas (~35–40 baris/kelas: `@property`, `__init__`, tanpa header terpisah) |
| **Deteksi Error Compile vs Runtime** | Kelas abstrak, salah tipe argumen, akses `private:`, dan lupa `override` gagal di **compile time** | Kelas abstrak (`TypeError`) & salah tipe baru terdeteksi saat **runtime** (kecuali dicek `mypy`) |
| **Penanganan Typo Nama Metode** | Kata kunci `override` langsung menggagalkan kompilasi bila signature/nama metode salah ketik | Typo di subclass (mis. `def daily_fines`) tidak dicegah sintaksis, baru gagal saat instansiasi ABC atau runtime |
| **Mekanisme Pembersihan Memori** | **RAII deterministik** via `std::unique_ptr`/`std::shared_ptr` dan `virtual ~Equipment()` pada batas `}` | **Reference counting + Generational GC** (non-deterministik untuk siklus; pembersihan pasti butuh `with`) |
| **Menambah State Tanpa Mengubah Caller** | Memerlukan getter publik sejak awal agar enkapsulasi tidak memecah kode pemanggil | `@property` memungkinkan transisi mulus dari atribut publik biasa menjadi properti tervalidasi tanpa ubah pemanggil |

### 3.3 Status Verifikasi Akhir

- **C++20 (`g++ -std=c++20 -Wall -Wextra`):** `test_asset_tag` (**4/4 PASS**) + `test_domain` (**7/7 PASS**) = **11/11 PASS**, 0 warning.
- **Python 3.13 (`pytest`):** `test_asset_tag.py` (**4/4 PASS**) + `test_domain.py` (**8/8 PASS**) = **12/12 PASS**.
