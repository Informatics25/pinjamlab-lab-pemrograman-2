# PREDICTION.md — Prediksi Round-Trip CSV vs JSON & Responsiveness (Modul 4 Praktikum 3)

> **DISIPLIN INTEGRITAS AKADEMIK (`AGENTS.md` §4):**
> Berkas ini **WAJIB di-commit ke Git SEBELUM** menjalankan verifikasi round-trip store (`csv_store.py` & `json_store.py`) dan pengukuran responsiveness blocking vs threaded, dan **DILARANG diubah** setelah pengukuran berjalan.

---

## 1. Prediksi Fidelitas Tipe per Field `Loan` (CSV vs JSON)

Setiap objek `Loan` memiliki field: `loan_id: str`, `tag: str`, `member_id: str`, `days: int`, `rate: int`, `note: str`, `due_date: date` (ISO 8601, mis. `2026-03-01`), dan `returned: bool`.

| Field `Loan` | Tipe Asli (Python) | Prediksi CSV (mentah tanpa parser khusus) | Prediksi JSON (mentah via `json.loads`) | Penjelasan Prediksi |
|---|---|---|---|---|
| `loan_id` / `tag` / `member_id` / `note` | `str` | **Utuh (`str`)** | **Utuh (`str`)** | Keduanya mendukung string UTF-8 (CSV butuh RFC 4180 quoting untuk koma/kutip/newline). |
| `days` & `rate` | `int` | **Hilang → `str`** (`"7"`, `"50000"`) | **Utuh (`int`)** | CSV tidak punya tipe angka; JSON punya tipe number native. |
| `returned` | `bool` | **Hilang → `str`** (`"True"` / `"False"`) | **Utuh (`bool`)** | CSV menyimpan boolean sebagai teks; JSON punya literal `true`/`false`. |
| `due_date` (ISO 8601) | `datetime.date` | **Hilang → `str`** (`"2026-03-01"`) | **Hilang → `str`** (`"2026-03-01"`) | Baik CSV maupun JSON tidak memiliki tipe tanggal native; keduanya memerlukan `date.fromisoformat()` eksplisit di `io/` agar round-trip lossless. |

**Kesimpulan Prediksi Round-Trip:**
- Tanpa lapisan konversi eksplisit di `io/csv_store.py` dan `io/json_store.py`, **CSV kehilangan tipe pada 3 kategori field** (`int`, `bool`, `date`), sedangkan **JSON mempertahankan `int` & `bool` tetapi tetap kehilangan tipe `date`**.
- Dengan konversi eksplisit di `csv_store.py` dan `json_store.py` (`int()`, `date.fromisoformat()`, encoding `"utf-8"` eksplisit), **kedua format dapat mencapai round-trip 100% lossless** termasuk karakter Unicode (`"Niño García"`, `"Müller"`), koma tersemat, tanda kutip ganda, dan newline tersemat.

---

## 2. Prediksi 4 Metrik Responsiveness: Impor 5.000 Baris (Blocking vs Worker Thread + Queue)

| Metrik Responsiveness | Prediksi Blocking (di UI Thread) | Prediksi Threaded (`daemon=True` + `Queue` + `after(100)`) |
|---|---|---|
| **1. Total waktu impor selesai** | ~2–5 detik (tergantung I/O & parsing 5.000 baris) | **Sama atau sedikit lebih lama (~2–5 detik)** — memindah ke thread tidak mempercepat I/O, hanya membebaskan UI thread. |
| **2. Jeda terpanjang antar-tick `after(50)` (*max gap*)** | **Tinggi (~2.000–5.000 ms)** — event loop membeku total selama impor berlangsung. | **Rendah (~50–150 ms)** — loop tetap berputar dan melayani timer `after(50)` secara teratur. |
| **3. Jumlah tick UI tercatat selama impor** | **0–1 tick** (terhenti sampai handler selesai). | **Puluhan tick (~40–100 tick)** selama impor berjalan di latar belakang. |
| **4. Respons klik / redraw window selama impor** | **Membeku ("Not Responding")**, event menumpuk di queue. | **Tetap responsif** (dapat di-resize, diklik, dan menggambar ulang secara normal). |
