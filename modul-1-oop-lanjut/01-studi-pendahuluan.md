# Studi Pendahuluan — Modul 1: Pemrograman Berorientasi Objek Lanjut

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (Platform Peminjaman Peralatan Laboratorium)  
**Sub-CPMK-1:** Mampu menerapkan pemrograman berorientasi objek lanjut (*inheritance, polymorphism, interface, encapsulation*).

---

## Q1. Enkapsulasi dan Perlindungan Invariant

### (a) Invariant Kelas & Dinding Enkapsulasi pada PinjamLab

**Invariant kelas** (*class invariant*) adalah syarat logis yang **wajib selalu bernilai benar** sepanjang masa hidup setiap objek yang valid — mulai tepat setelah konstruktor selesai hingga destruktor dijalankan `[U1, Bab 2]`. Enkapsulasi bukan sekadar menyembunyikan data, melainkan membangun **batas kepercayaan** (*trust boundary*) sehingga perubahan state hanya bisa terjadi melalui metode publik yang menjaga prasyarat invariant.

Pada domain **PinjamLab**, ambil entitas `Member` dengan invariant:
$$0 \le \text{activeLoans\_} \le \text{maxLoans()}$$
di mana `Role::STUDENT = 2`, `Role::STAFF = 3`, dan `Role::FACULTY = 5`, serta `memberId_` dan `name_` tidak pernah kosong.

- **Jika field bersifat publik (`public`):** pemanggil dapat menulis `m.activeLoans_ = 10;` atau `m.activeLoans_ = -3;` secara langsung. Invariant langsung rusak, sistem mengizinkan mahasiswa meminjam melebihi kuota, dan bug menjalar ke lapisan pelaporan atau basis data.
- **Jika field bersifat privat (`private`) dengan metode tervalidasi:** setiap mutasi melewati `recordLoan()` dan `recordReturn()` yang memeriksa prasyarat (`canBorrow()`, `activeLoans_ > 0`) dan melempar eksepsi sebelum state diubah.

#### Diagram Batas Enkapsulasi (Reproduksi Gambar 3 untuk Entitas `Oscilloscope` & `Member`)

```mermaid
flowchart LR
    subgraph Legal["Jalur Legal (Metode Publik = Pintu Terjaga)"]
        A["Pemanggil: m.recordLoan()"] --> B{"Guard: activeLoans_ < maxLoans()?"}
        B -- "Ya (1 < 2)" --> C["State Privat: activeLoans_ : 1 -> 2\nInvariant 0 <= 2 <= 2 TERJAGA"]
        B -- "Tidak (2 < 2)" --> D["throw runtime_error\nState tetap 2"]
    end

    subgraph Illegal["Jalur Ilegal (Akses Langsung)"]
        E["Pemanggil: m.activeLoans_ = 10"] --> F["Dinding Akses\nC++: Compile Error\nPython: @property tanpa setter"]
        F --> G["State Privat tetap 1\nKorupsi DICEGAH"]
    end
```

### (b) Penegakan Akses: C++20 (`private`/`protected`) vs Python 3.12 (`_name`, `__name`, `@property`)

| Aspek | C++20 | Python 3.12 |
|---|---|---|
| **Mekanisme** | `private:` / `protected:` ditegakkan **compiler** saat compile time | Konvensi `_name` (*internal*), *name mangling* `__name` (`_Class__name`), dan `@property` tanpa setter |
| **Percobaan tulis langsung** | `m.activeLoans_ = 10;` → **gagal kompilasi** (`error: 'int Member::activeLoans_' is private`) | `m.active_loans = 10` → **`AttributeError: property 'active_loans' has no setter`**; namun `m._active_loans = 10` masih bisa secara teknis |
| **Filosofi** | Dinding fisik keras — program tidak pernah menghasilkan biner | *"We are all consenting adults"* `[U3, Bab 11]` — mencegah kecelakaan & menjaga API bersih |

```cpp
// C++20: Compiler menolak penulisan langsung ke state privat
class Member {
private:
    int activeLoans_{0}; // Invariant: 0 <= activeLoans_ <= getMaxLoans()
    Role role_;
public:
    [[nodiscard]] int getMaxLoans() const noexcept { return static_cast<int>(role_); }
    void recordLoan() {
        if (activeLoans_ >= getMaxLoans())
            throw std::runtime_error("Loan quota exceeded");
        ++activeLoans_;
    }
};
```

```python
# Python 3.12: @property read-only + atribut internal _active_loans
class Member:
    def __init__(self, role: Role) -> None:
        self._role = role
        self._active_loans = 0

    @property
    def active_loans(self) -> int:
        return self._active_loans  # Tanpa setter -> AttributeError jika di-assign
```

### (c) Alasan Perancangan `@property` di Python

Sesuai **Uniform Access Principle** (`[U3, Bab 11 & 14]`, `[P2, Bab 5]`), Python mendorong kelas dimulai dengan atribut publik sederhana (mis. `eq.bandwidth_mhz`) tanpa getter/setter boilerplate seperti Java/C++. Jika suatu saat kebutuhan berubah — misalnya perlu validasi bahwa `bandwidth_mhz > 0` atau dihitung secara dinamis — pengembang cukup mengubah atribut tersebut menjadi `@property` + `@bandwidth_mhz.setter` **tanpa mengubah satu baris pun kode pemanggil** yang tetap menulis `osc.bandwidth_mhz`.

---

## Q2. Polimorfisme dan Runtime Dispatch

### (a) Polimorfisme Compile-Time (Statis) vs Runtime (Dinamis)

- **Polimorfisme Statis (Compile-Time):** Resolusi fungsi terjadi saat kompilasi melalui *function overloading*, *operator overloading*, atau *templates*. Tidak ada overhead *indirect jump* dan compiler dapat melakukan *inlining* `[U1, Bab 4]`.
- **Polimorfisme Dinamis (Runtime):** Resolusi metode terjadi saat runtime melalui fungsi `virtual` dan pointer/referensi ke kelas dasar (`Equipment*` / `const Equipment&`). Memungkinkan koleksi heterogen (`std::vector<std::unique_ptr<Equipment>>`) dan penambahan subclass baru tanpa mengompilasi ulang pemanggil `[P2, Bab 5 — Open-Closed & Dependency Inversion]`.

```cpp
// Polimorfisme Statis (Compile-Time Template)
template <typename T>
int computeFineStatic(const T& item, int days) {
    return days * item.dailyFine(); // Diselesaikan saat compile time
}

// Polimorfisme Dinamis (Runtime Virtual Dispatch)
int computeFineDynamic(const pinjamlab::Equipment& item, int days) {
    return days * item.dailyFine(); // Diselesaikan lewat vptr -> vtable saat runtime
}
```

### (b) Mekanisme `vtable` dan `vptr` (Telusur `Equipment*` → `Projector::dailyFine()`)

Setiap kelas C++ yang memiliki minimal satu fungsi `virtual` dibuatkan satu **vtable** (*virtual method table*) statis di segmen read-only (`.rodata`) berisi array pointer fungsi. Setiap objek dari kelas tersebut menyimpan pointer tersembunyi **vptr** (8 byte pada sistem 64-bit) di offset `+0x00` yang menunjuk ke vtable kelas konkretnya.

```text
Stack Frame main()
┌───────────────────────────────────────────┐
│ Equipment* ptr = 0x55a4f02040             │
│ (static type: Equipment*, dynamic: Proj.) │
└────────────────────┬──────────────────────┘
                     │ 1. Dereference ptr
                     ▼
Heap Object @ 0x55a4f02040 (Projector)
┌────────┬──────────────────────────────────┐
│ +0x00  │ vptr ──────────┐ (= 0x402140)    │
│ +0x08  │ tag_           │ "PJ-001"        │
│ +0x28  │ model_         │ "Epson EB-X51"  │
│ +0x48  │ state_         │ AVAILABLE       │
│ +0x4C  │ lumens_        │ 3600            │
└────────┴────────────────┼─────────────────┘
                          │ 2. Load vptr (+0x00)
                          ▼
vtable[Projector] @ 0x402140 (.rodata)
┌────────┬──────────────────────────────────┐
│ slot 0 │ &Projector::~Projector()         │
│ slot 1 │ &Projector::dailyFine() ───────┐ │
│ slot 2 │ &Projector::categoryName()     │ │
└────────┴────────────────────────────────┼─┘
                                          │ 3. Index slot 1 & indirect call [rax+8]
                                          ▼
Kode Mesin (.text) — Projector::dailyFine():
    mov eax, 35000
    ret                  ; mengembalikan Rp 35.000
```

Karena destruktor `~Equipment()` wajib `virtual`, ia menempati **slot 0** pada vtable `[U2, Item 7]`.

### (c) Object Slicing di C++

**Object slicing** terjadi saat objek kelas turunan (mis. `Laptop` berukuran 80 byte) disalin atau diteruskan *by value* ke variabel/parameter bertipe kelas dasar konkret (`void f(EquipmentBase e)` berukuran 72 byte). Compiler hanya menyalin sub-objek kelas dasar dan menimpa `vptr` salinan menjadi `vtable[EquipmentBase]`. Seluruh field turunan (`ramGb_`, `bandwidthMHz_`) terpotong hilang secara senyap dan panggilan virtual di dalam `f()` tidak lagi memanggil override turunan.

```text
Objek Oscilloscope asli (80 byte)         Parameter by-value (72 byte — TERPOTONG!)
+0x00 vptr -> vtable[Oscilloscope]  ───▶  +0x00 vptr -> vtable[EquipmentBase]
+0x08 tag_   = "OS-001"                   +0x08 tag_   = "OS-001"
+0x28 model_ = "Rigol DS1054Z"            +0x28 model_ = "Rigol DS1054Z"
+0x48 bandwidthMHz_ = 100                 (HILANG / SLICED!)
+0x4C channels_     = 4                   (HILANG / SLICED!)
```

**Mitigasi:** Jadikan kelas dasar abstrak (`= 0`) dan selalu lewatkan objek polimorfik melalui referensi (`const Equipment&`) atau smart pointer (`std::unique_ptr<Equipment>` / `std::shared_ptr<Equipment>`).

---

## Q3. Kontrak Kesetaraan dan Hashing

### (a) Empat Aksioma Relasi Ekuivalensi

Operator `==` pada objek nilai seperti `AssetTag` wajib memenuhi relasi ekuivalensi matematis:
1. **Refleksivitas:** $\forall a,\; a == a$ selalu `true`.
2. **Simetri:** $\forall a, b,\; (a == b) \iff (b == a)$.
3. **Transitivitas:** $\forall a, b, c,\; (a == b \land b == c) \implies (a == c)$.
4. **Konsistensi:** Evaluasi berulang $a == b$ selalu memberi hasil sama selama state tidak berubah.

Jika salah satu aksioma dilanggar (mis. simetri gagal antara tipe campuran), algoritma pencarian, pengurutan, dan deduplikasi pada container standar menjadi tidak terprediksi.

### (b) Kontrak Hashing ($a == b \implies h(a) == h(b)$) dan Dampak Pelanggaran

Kontrak wajib antara kesetaraan dan hashing adalah implikasi satu arah:
$$\forall a, b \in S : (a == b) \implies (h(a) == h(b))$$
Sebaliknya **tidak wajib** ($h(a) == h(b) \not\implies a == b$ — inilah *hash collision* yang diselesaikan lewat *separate chaining* atau *open addressing*).

Jika kontrak dilanggar (mis. `operator==` membandingkan `code_`, tetapi `hash` memakai alamat memori objek):

```text
[KONTRAK TERPENUHI]                        [KONTRAK DILANGGAR]
a = AssetTag("OS-001") -> h = 0x9C.. -> B3  a = AssetTag("OS-001") @0x10 -> B2
b = AssetTag("OS-001") -> h = 0x9C.. -> B3  b = AssetTag("OS-001") @0x80 -> B5

Bucket 3: [OS-001] -> cek operator== ->     Bucket 2: [OS-001]
          duplikat ditolak! size = 1        Bucket 5: [OS-001] (operator== TAK PERNAH
                                            DIPANGGIL!) -> size = 2 (korupsi senyap!)
```

Di Python, mendefinisikan `__eq__` tanpa `__hash__` otomatis menetapkan `__hash__ = None` sehingga memicu `TypeError: unhashable type` lebih awal demi mencegah korupsi senyap ini `[U3, Bab 11]`.

### (c) Mengapa Key Hash Harus Immutable?

Hash container menempatkan elemen di bucket `h(obj) % num_buckets` **pada saat penyisipan**. Jika atribut penentu hash diubah setelah objek masuk ke `set` (mis. `tag._code = "OS-002"`):
1. Objek tetap berada di bucket lama (bucket milik `"OS-001"`).
2. Saat `tag in s` dijalankan, `set` menghitung ulang hash `"OS-002"` dan mencari di bucket baru yang kosong → mengembalikan `False`!
3. Akibatnya muncul anomali **key terdampar** (*stranded key*): `len(s) == 1`, `tag` masih muncul saat `list(s)`, tetapi `tag in s` bernilai `False` tanpa error apa pun. Solusinya: jadikan objek nilai immutable (field `private` tanpa setter di C++ / `@property` read-only atau `@dataclass(frozen=True)` di Python).

---

## Q4. Manajemen Sumber Daya: RAII versus Garbage Collection

### (a) RAII Deterministik (C++20) vs Garbage Collection (Python 3.12)

**RAII (*Resource Acquisition Is Initialization*)** mengikat siklus hidup sumber daya (memori heap, file descriptor, lock, transaksi DB) langsung pada siklus hidup objek stack: sumber daya diakuisisi di konstruktor dan **pasti dilepaskan di destruktor** tepat saat scope berakhir (`}`), baik pada jalur normal maupun saat terjadi exception `[U1, Bab 4]`, `[U2, Item 18 & 21]`.

```text
Timeline C++20 (RAII — Deterministik):
{ masuk scope
  ├── auto p = std::make_unique<Oscilloscope>(...);  // heap dialokasikan
  ├── p->dailyFine();                                // objek aktif (1 pemilik)
} // <--- TITIK PELEPASAN PASTI: ~unique_ptr() -> ~Oscilloscope() -> free()

Timeline Python 3.12 (Refcount + Generational GC — Non-deterministik):
  ├── item = Oscilloscope(...)      # ob_refcnt = 1
  ├── inv.append(item)              # ob_refcnt = 2
  ├── del item                      # ob_refcnt = 1 (BELUM dibebaskan!)
  ├── inv.clear()                   # ob_refcnt = 0 -> bebas (kecuali ada reference cycle)
  └── [jika ada cycle]              # baru dibebaskan saat cycle GC berjalan nanti
```

### (b) Rule of Zero, Rule of Three, dan Rule of Five

- **Rule of Zero:** Jika kelas tidak mengelola sumber daya mentah secara langsung (hanya memakai `std::string`, `std::vector`, `std::unique_ptr`), **jangan tulis** destruktor, copy/move constructor, atau copy/move assignment khusus — biarkan compiler men-generate semuanya dengan aman `[U2, Item 18]`.
- **Rule of Three (C++98):** Jika kelas memerlukan salah satu dari (1) Destruktor, (2) Copy Constructor, atau (3) Copy Assignment Operator (karena mengelola raw pointer/handle), maka hampir pasti ia memerlukan ketiganya agar tidak terjadi *double-free* atau *shallow copy*.
- **Rule of Five (C++11+):** Memperluas Rule of Three dengan (4) Move Constructor dan (5) Move Assignment Operator agar kepemilikan dapat dipindahkan secara efisien tanpa salinan dalam.
- **Kapan destruktor khusus diperlukan?** Saat kelas secara langsung memiliki raw resource (`new`/`malloc`, `FILE*`, `sqlite3*`, socket) atau menjadi kelas dasar polimorfik (wajib `virtual ~Class() = default;`).

### (c) Mengapa `__del__` Bukan RAII, dan Padanan Deterministiknya di Python

Metode `__del__` di Python **bukan** RAII karena: (1) waktu pemanggilannya bergantung pada semua referensi lain dan cycle collector, (2) tidak dijamin berjalan saat interpreter shutdown, dan (3) pengecualian di dalam `__del__` diabaikan.

Padanan RAII yang deterministik di Python adalah **Context Manager** (`with ... as ...:`) yang mengimplementasikan protokol `__enter__()` dan `__exit__()` (atau `@contextlib.contextmanager`), yang menjamin pembersihan segera saat keluar blok `with` meski terjadi exception `[U3, Bab 13]`.

---

## Q5. Insiden Rekayasa Nyata: *Billion-Dollar Mistake* Tony Hoare

### (a) Retrospektif Sir Tony Hoare (1965 / 2009)

Pada tahun 1965, saat merancang sistem tipe untuk bahasa **ALGOL W**, Sir Tony Hoare memperkenalkan **null reference** semata-mata karena sangat mudah diimplementasikan. Dalam presentasi QCon London 2009 (*"Null References: The Billion-Dollar Mistake"*), Hoare meminta maaf karena keputusan itu telah menyebabkan ribuan bug, crash sistem, dan kerentanan keamanan bernilai miliaran dolar selama empat dekade — karena setiap tipe referensi diam-diam mengizinkan nilai "tidak ada objek" tanpa paksaan pemeriksaan dari sistem tipe.

### (b) Dereference Null/Dangling, Undefined Behaviour (UB), dan Use-After-Free (UAF) di C++

Di C++, melakukan dereference pada `nullptr` atau *dangling pointer* (pointer ke memori yang sudah `delete`) memicu **Undefined Behaviour (UB)**. Standar C++ tidak mewajibkan program crash secara bersih; program bisa terus berjalan sambil membaca/menulis memori milik objek lain.

**Use-After-Free (UAF)** terjadi saat memori heap dibebaskan (`delete p`), lalu dialokasikan ulang oleh objek lain, namun pointer lama `p` masih dipakai untuk memanggil metode virtual (`p->dailyFine()`). Jika penyerang berhasil mengisi ulang blok heap tersebut dengan *fake vtable pointer*, panggilan virtual `call [rax + 8]` melompat ke kode penyerang (*Arbitrary Code Execution / ACE*). Karena itulah UAF mendominasi kategori CVE kritikal di browser (Chromium, Firefox), kernel OS, dan engine PDF.

### (c) Perilaku Python (`None` / `AttributeError`) vs UB C++

Saat kode Python mengakses atribut pada `None` (`eq.daily_fine()`), runtime CPython mendeteksi tipe `NoneType` dan langsung melempar **`AttributeError: 'NoneType' object has no attribute 'daily_fine'`** secara terdefinisi dan aman. Risiko operasionalnya jauh lebih rendah dibanding UB C++ karena kegagalan bersifat *fail-fast*, menghasilkan *stack trace* jelas, dan **tidak** mengizinkan korupsi memori atau eksekusi kode arbitrer.

### (d) Mitigasi Modern C++ (`std::unique_ptr`, `std::shared_ptr`, `T&`)

1. **Reference (`T&` / `const T&`):** Secara sintaksis harus selalu diikat ke objek valid dan tidak boleh di-rebind ke `nullptr` — menghilangkan pemeriksaan null di antarmuka fungsi yang mewajibkan objek ada.
2. **`std::unique_ptr<T>` + `std::make_unique<T>` (`[U2, Item 18 & 21]`):** Menegakkan kepemilikan tunggal eksklusif; memindahkan kepemilikan via `std::move` otomatis mengosongkan pointer sumber, dan memori dibebaskan tepat sekali saat keluar scope (menghapus *double-free* dan *memory leak*).
3. **`std::shared_ptr<T>` + `std::make_shared<T>`:** Mempertahankan *control block* dengan reference count sehingga objek tidak pernah dihapus selama masih ada pemilik aktif (menghilangkan UAF pada objek berbagi seperti `Equipment` di dalam `Loan` dan `EquipmentBundle`).

---

## Daftar Pustaka Wajib

- **[U1]** Stroustrup, B. (2022). *A Tour of C++* (3rd ed.), Bab 2–4 (User-Defined Types, Modularity, Classes).
- **[U2]** Meyers, S. (2014). *Effective Modern C++*, Items 7, 8, 18 (`std::unique_ptr`), dan 21 (`std::make_unique` / `std::make_shared`).
- **[U3]** Ramalho, L. (2022). *Fluent Python* (2nd ed.), Bab 11 (A Pythonic Object), Bab 13 (Interfaces, Protocols, and ABCs), dan Bab 14 (Inheritance: For Better or for Worse).
- **[P2]** Martin, R. C. (2017). *Clean Architecture*, Bab 5 (Object-Oriented Programming: Encapsulation, Inheritance, Polymorphism & Dependency Inversion).
