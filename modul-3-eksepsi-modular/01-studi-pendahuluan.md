# Studi Pendahuluan — Modul 3: Penanganan Eksepsi & Pemrograman Modular

**Mata Kuliah:** Laboratorium Pemrograman II (`25MP7716G014`)  
**Program Studi:** S1 Informatika, Fakultas Teknik, Universitas Muhammadiyah Surabaya  
**Domain:** PinjamLab (Hirarki `LoanError`, `Result<T>`, `TxnGuard`, & Arsitektur 4 Layer)  
**Sub-CPMK-3:** Mampu menerapkan penanganan eksepsi & pemrograman modular (`domain / service / io / app`).

---

## Q1. Exception versus Kegagalan yang Diharapkan

### (a) Definisi & Uji Klasifikasi 2 Pertanyaan pada 4 Guard `borrow()`

- **Kegagalan yang Diharapkan (*Expected Failure / Outcome*):** Kondisi gagal yang secara rutin ditemui program yang benar pada operasi normal (mis. laptop populer sedang dipinjam, input CSV kosong). Idealnya direpresentasikan sebagai nilai kembali (`Result<T>`).
- **Exception:** Kondisi yang mencegah fungsi memenuhi kontraknya dan tidak dapat diselesaikan secara lokal sehingga harus menjalar ke lapisan pemanggil yang mampu bertindak `[U1, Bab 4 & 13]`.

**Uji Klasifikasi 2 Pertanyaan:**
1. *Apakah kegagalan ini rutin terjadi pada operasi normal?* (Ya → cenderung `Result<T>`; Tidak → cenderung `exception`).
2. *Bisakah pemanggil langsung bertindak atasnya?* (Ya → `Result<T>` agar keputusan tetap lokal & wajib diperiksa; Tidak, hanya lapisan jauh yang bisa bertindak → `throw`/`raise`).

```mermaid
flowchart TD
    A["borrow(tag, memberId, days)"] --> G1{"1. tag ada di katalog?"}
    G1 -- "Tidak" --> E1["UnknownAssetTag -> app (tampilkan error, input ulang)"]
    G1 -- "Ya" --> G2{"2. 0 < days <= 90?"}
    G2 -- "Tidak" --> E2["InvalidLoanDuration -> io/validator atau app"]
    G2 -- "Ya" --> G3{"3. equipment tersedia?"}
    G3 -- "Tidak" --> E3["EquipmentUnavailable -> service (waiting list: Exception vs Result?)"]
    G3 -- "Ya" --> G4{"4. member di bawah kuota?"}
    G4 -- "Tidak" --> E4["QuotaExceeded -> app (minta kembalikan item dulu)"]
    G4 -- "Ya" --> OK["TxnGuard: buat Loan + markLoaned + recordLoan"]
```

| Guard `borrow()` | Rutin di Operasi Normal? | Pemanggil Langsung Bisa Bertindak? | Klasifikasi & Justifikasi |
|---|---|---|---|
| 1. `UnknownAssetTag` | Tidak (input salah/usang) | Tidak (`app` yang memberi tahu user) | **Exception** — melanggar referensi katalog; menjalar ke `app`. |
| 2. `InvalidLoanDuration` | Tidak (input cacat/melebihi batas 90 hari) | Validator `io` untuk format (`<= 0`, non-angka); `app` untuk batas kebijakan (`> 90`) | **`Result<T>` di `io/Validator`** untuk format, **Exception di `domain`** untuk pelanggaran kebijakan. |
| 3. `EquipmentUnavailable` | **Ya** (alat populer wajar sedang dipinjam) | **Ya** (`service` dapat menawarkan *waiting list*) | **Kandidat kuat `Result<T>`** (subjek prediksi Lab 3.1). |
| 4. `QuotaExceeded` | Tidak (pelanggaran aturan bisnis kuota) | Tidak (`app` memberi tahu daftar pinjaman aktif) | **Exception** membawa `(active, limit)` hingga `app`. |

### (b) Kontras "Input Negatif" vs "Disk Penuh"

- **"Pengguna mengetik angka negatif (`days = -3`)":** Kegagalan input boundary yang **diharapkan** setiap kali menerima data eksternal (CSV/form). Validator `io` menolaknya segera lewat `Result<LoanRequest>::failure(...)` sebelum menyentuh `domain`.
- **"Disk penuh (*ENOSPC*)":** Kegagalan infrastruktur yang **tidak dapat diprediksi** pada operasi normal dan tidak bisa diselesaikan di lapisan penyimpanan — harus menjadi **exception** agar menjalar ke lapisan atas untuk abort/logging/peringatan operator.

### (c) Risiko *Unchecked Exception* dan Peran `Result<T>`

Baik C++ maupun Python **tidak memiliki *checked exception*** — signature `Loan borrow(tag, id, days);` tidak memberi tahu pemanggil apakah fungsi bisa melempar `EquipmentUnavailable`. Akibatnya, pemanggil yang lupa menulis `try/catch` tetap terkompilasi tanpa peringatan dan kegagalan bocor tak tertangani ke lapisan atas. Dengan mengembalikan **`[[nodiscard]] Result<Loan>`**, kemungkinan gagal tertulis eksplisit di *return type*: compiler memberi peringatan bila nilai kembali diabaikan, dan pemanggil dipaksa memeriksa `r.ok()` sebelum mengakses `r.value()`.

---

## Q2. Stack Unwinding dan Pembersihan Deterministik

### (a) Mekanisme Stack Unwinding (Diagram 3 Frame & Urutan Destructor)

**Stack unwinding** adalah proses saat runtime menyusuri call stack ke atas setelah `throw` untuk mencari `catch` yang cocok, sambil memanggil destructor seluruh objek lokal (*automatic storage*) pada setiap frame yang ditinggalkan dalam urutan **LIFO (kebalikan konstruksi)** `[U1, Bab 13]`.

```text
Saat throw terjadi (3 frame aktif):            Proses Stack Unwinding (dari terdalam):
┌────────────────────────────────────┐
│ Frame 1: main() / runCatalogue()   │  ◀──── 3. catch (const LoanError& e) COCOK! Unwind berhenti.
│   lokal: (tidak ada resource)      │
├────────────────────────────────────┤
│ Frame 2: LoanService::borrow()     │  ────▶ 2. ~TxnGuard() (rollback db_)
│   lokal 1: TxnGuard txn(db_)       │           ~unique_ptr<Loan>() (bebaskan heap Loan)
│   lokal 2: unique_ptr<Loan> tmp    │           (urutan terbalik: tmp dulu, lalu txn!)
├────────────────────────────────────┤
│ Frame 3: Member::recordLoan()      │  ────▶ 1. ~lock_guard() (lepas mutex)
│   lokal: std::lock_guard lk(mtx)   │           frame recordLoan() dihancurkan
│   >>> throw QuotaExceeded(2, 2);   │
└────────────────────────────────────┘
```

### (b) Raw Pointer `new`/`delete` vs `std::unique_ptr` pada Jalur Exception

Jika frame `borrow()` menulis `Loan* p = new Loan(...); mem.recordLoan(); delete p;`, dan `recordLoan()` melempar exception, baris `delete p;` **tidak pernah tercapai**. Stack unwinding hanya menghancurkan variabel pointer `p` (8 byte di stack), **bukan** objek `Loan` di heap → **memory leak senyap pada error path**. Dengan `std::unique_ptr<Loan>` (`[U2, Item 18 & 21]` — konsep **RAII** dari Modul 1), destructor `~unique_ptr()` pasti dieksekusi saat unwinding sehingga `Loan` dibebaskan otomatis.

### (c) Bahaya `throw` di Dalam Destructor (`std::terminate`)

Jika sebuah destructor melempar exception **sementara stack unwinding dari exception lain sedang berlangsung**, ada dua exception aktif bersamaan; C++ tidak dapat memilih mana yang dilanjutkan sehingga langsung memanggil **`std::terminate()`** (crash seketika). **Aturan wajib:** setiap destructor secara implisit `noexcept` sejak C++11 (`[U2, Item 14]`); semua operasi berisiko (seperti `db_.rollback()` di `~TxnGuard()`) wajib dibungkus `try { ... } catch (...) {}` secara internal di dalam destructor.

### (d) RAII C++ (Melekat pada Objek) vs `with` Python (Melekat pada Blok)

- **C++20 RAII:** Jaminan pelepasan melekat pada **tipe objek** (`TxnGuard`). Pemanggil tidak bisa lupa memicu cleanup — begitu objek keluar scope `}`, destructor pasti berjalan.
- **Python 3.12 `with`:** Jaminan pelepasan melekat pada **blok `with`** (`__enter__`/`__exit__`, `[U3, Bab 18]`). Pemanggil **bisa lupa** menulis `with`:

```python
# Python: pemanggil LUPA menulis `with` -> generator tidak pernah masuk __exit__ -> LEAK!
cm = txn_guard(db)          # hanya membuat objek context manager, rollback tidak dijamin
# Harus selalu: with txn_guard(db) as txn: ...
```

```cpp
// C++20: mustahil lupa — cukup deklarasikan objek di stack
{
    TxnGuard txn(db);       // ~TxnGuard() PASTI berjalan saat '}' tercapai
    member.recordLoan();    // meski throw di sini, db.rollback() tetap jalan
    txn.commit();
}
```

---

## Q3. Modularitas, SRP, dan Dependency Rule

### (a) Single Responsibility Principle (SRP) & Dependency Inversion Principle (DIP)

- **SRP (`[P2, Bab 7]`):** Satu modul hanya boleh memiliki **satu alasan untuk berubah**. Pada *god file* monolitik, perubahan format CSV, perubahan aturan kuota peminjaman, perubahan format laporan stderr, dan perubahan argumen CLI semuanya mengedit satu file yang sama.
- **DIP (`[P2, Bab 9 & 17–22]`):** Kebijakan *high-level* (aturan bisnis peminjaman di `domain/`) **tidak boleh bergantung** pada detail *low-level* (`CsvReader`, `fstream`, `std::cout`).

### (b) Dependency Rule 4 Layer & Dampak Jika `domain/` Meng-include CSV Reader

```mermaid
flowchart TD
    APP["app/ (main, runner, seed)\nTangkap LoanError, cetak stderr, tentukan exit code"]
    SVC["service/ (LoanService, Database, TxnGuard)\nOrkestrasi domain & transaksi"]
    IO["io/ (CsvReader, Validator, ReportWriter)\nParsing file, validasi boundary, format teks"]
    DOM["domain/ (Equipment, Member, Loan, LoanError, Result)\nMURNI: bebas fstream, iostream, csv, print, open"]

    APP --> SVC
    APP --> IO
    APP --> DOM
    SVC --> DOM
    IO --> DOM
```

**Dampak konkret jika `domain/` meng-`#include "csv_reader.hpp"`:** (1) `domain/` tidak lagi dapat diuji sebagai unit murni tanpa sistem berkas; (2) setiap perubahan pemisah atau header CSV memaksa kompilasi ulang seluruh aturan bisnis; (3) mustahil menggunakan kembali `domain/` untuk GUI `tkinter` (Modul 4) atau SQLite (Modul 5) tanpa membawa ketergantungan CSV.

### (c) Menambah Input JSON: Rancangan Berlapis vs God File

- **Rancangan Berlapis (4 layer):** Hanya menambah **1 file baru** di `io/` (`json_reader.hpp`/`.py`) dan memperbarui wiring pemilihan reader di **1 file** `app/` (`runner`/`main`) → **2 file disentuh; `domain/` dan `service/` = 0 baris berubah**.
- **God File Monolitik:** Mengubah **1 file raksasa** yang sama tempat aturan bisnis, validasi, transaksi, dan CLI bercampur → berisiko tinggi menimbulkan regresi pada aturan peminjaman yang seharusnya tidak tersentuh.

---

## Q4. Jaminan Exception (*Exception Safety Guarantees*)

### (a) Tiga Tingkat Jaminan Exception

1. **No-Throw Guarantee (`noexcept`):** Operasi dijamin tidak pernah melempar exception (mis. destructor, `swap()`, getter `const noexcept`).
2. **Strong Guarantee (*Commit-or-Rollback*):** Jika exception dilempar, state objek **persis sama seperti sebelum pemanggilan** (efek *no-op*).
3. **Basic Guarantee:** Jika exception dilempar, tidak ada sumber daya yang bocor dan seluruh invariant objek tetap valid, tetapi state mungkin sudah berubah sebagian.

### (b) Urutan Operasi pada `Member::recordLoan()` (Basic vs Strong)

Misalkan `recordLoan()` harus (1) menaikkan `activeLoans_` (`noexcept`) dan (2) menyisipkan `loanId` ke `std::vector<std::string> history_` (bisa melempar `std::bad_alloc`):
- **Hanya Basic Guarantee:** `++activeLoans_; history_.push_back(id);` — jika `push_back` melempar `bad_alloc`, `activeLoans_` sudah terlanjur bertambah sementara `history_` tidak!
- **Strong Guarantee (Commit-or-Rollback / Copy-and-Swap):** `history_.push_back(id); ++activeLoans_;` (lakukan operasi yang dapat melempar **lebih dulu**, baru lakukan mutasi `noexcept` pada akhirnya, atau gunakan *copy-and-swap* pada struktur yang lebih kompleks).

### (c) Kapan Jaminan Basic Lebih Tepat dari Strong?

Untuk operasi *batch* besar seperti memuat 1.000.000 baris katalog ke `std::vector` atau memproses 500.000 transaksi, menyediakan *strong guarantee* via *copy-and-swap* mengharuskan penggandaan seluruh struktur memori (biaya RAM $2\times$ dan CPU $O(n)$). Pada kasus ini, *basic guarantee* (invariant tetap utuh, tanpa leak, mencatat baris mana yang gagal) jauh lebih tepat secara rekayasa.

---

## Q5. Insiden Rekayasa Nyata: Ariane 5 Flight 501 (4 Juni 1996)

### (a) Ringkasan Laporan ESA Inquiry Board (Lions et al., 19 Juli 1996)

Pada **4 Juni 1996**, roket peluncur **Ariane 5 Flight 501** hancur sendiri (*self-destruct*) pada **T+37 detik** setelah lepas landas, menyebabkan kerugian payload ilmiah senilai **~$370 juta**. Laporan resmi **ESA Inquiry Board** yang dipimpin **Prof. J. L. Lions** (*"Ariane 5 Flight 501 Failure — Report by the Inquiry Board"*, **19 Juli 1996**) menyimpulkan bahwa perangkat lunak *Inertial Reference System (SRI)* yang dipakai ulang dari Ariane 4 melakukan konversi nilai *64-bit floating-point* kecepatan horizontal (*BH — Horizontal Bias*) menjadi *16-bit signed integer*. Karena lintasan Ariane 5 jauh lebih cepat dan curam, nilainya melampaui batas `32.767` sehingga memicu *Operand Error* (Ada exception) yang tidak ditangani; unit cadangan SRI-1 mati lebih dulu lalu unit utama SRI-2 mati beberapa milidetik kemudian karena sebab identik, dan pola bit diagnostik yang dipancarkan SRI ditafsirkan komputer penerbangan utama (*OBC*) sebagai data sudut penerbangan sehingga nozzle berbelok penuh dan roket pecah.

### (b) Tiga Kegagalan Rekayasa Terpisah

1. **Keputusan Pemakaian Ulang (*Reuse*):** Kode fungsi *alignment* SRI dari Ariane 4 dipakai ulang dan dibiarkan berjalan 40 detik setelah lepas landas tanpa validasi ulang terhadap amplop penerbangan Ariane 5, padahal nilainya sudah tidak dibutuhkan pasca-peluncuran.
2. **Konversi yang Tidak Ditangani:** Pengembang secara eksplisit menonaktifkan perlindungan *overflow* pada variabel `BH` berdasarkan asumsi batas kecepatan Ariane 4 agar menghemat CPU.
3. **Kebijakan Shutdown-saat-Error:** Kebijakan mematikan seluruh prosesor SRI pada exception tak tertangani tepat untuk *random hardware fault*, tetapi menjadi bencana fatal saat diterapkan pada *software exception* di fungsi non-kritis.

### (c) Mengapa Redundansi Gagal pada *Systematic Fault*

Redundansi perangkat keras (SRI-1 dan SRI-2) melindungi dari **kegagalan perangkat keras acak** (*random hardware fault*), bukan **cacat perangkat lunak sistematis** (*systematic fault*). Karena kedua unit menjalankan biner perangkat lunak yang **identik** pada input sensor yang **identik**, keduanya mengeksekusi cabang overflow yang sama dan mati secara bersamaan.

### (d) Pemetaan ke PinjamLab & Titik Perbaikan dari Modul 1/2

Pada Modul 2, `CatalogService::load(path)` melempar `std::runtime_error` bila file tidak terbuka dan diam-diam memanggil `std::stoi(fine)` tanpa menangkap `std::invalid_argument` di lapisan `io/Validator` — sehingga baris CSV yang korup akan menghentikan seluruh pemuatan tanpa melaporkan nomor baris. Di Modul 3, validasi format dipindahkan tepat ke `io/Validator` (mengembalikan `Result<LoanRequest>`), aturan bisnis dilempar dari `domain`/`service` sebagai `LoanError` bertipe, dan hanya `app/runner` yang menangkap `const LoanError&` untuk mencetak pesan per-baris dan menetapkan *exit code* `1`.

---

## Daftar Pustaka Wajib

- **[U1]** Stroustrup, B. (2022). *A Tour of C++* (3rd ed.), Bab 4 (Error Handling) & Bab 13 (Utilities / Resource Management).
- **[U2]** Meyers, S. (2014). *Effective Modern C++*, Items 14 (`noexcept`), 18 (`std::unique_ptr`), & 21 (`std::make_unique`).
- **[U3]** Ramalho, L. (2022). *Fluent Python* (2nd ed.), Bab 18 (`with`, `match`, and `else` Blocks / Context Managers).
- **[P2]** Martin, R. C. (2017). *Clean Architecture*, Bab 7–9 (SRP, OCP, LSP/ISP/DIP) & Bab 17–22 (Boundaries & Clean Architecture).
- **[ESA96]** Lions, J. L., et al. (19 Juli 1996). *Ariane 5 Flight 501 Failure: Report by the Inquiry Board*. European Space Agency (ESA).
