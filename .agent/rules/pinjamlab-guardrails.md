# PinjamLab Always-On Guardrails

Aturan ringkas yang wajib ditegakkan di setiap sesi praktikum PinjamLab (`AGENTS.md`):

1. **Standar Toolchain**:
   - C++20: wajib `-std=c++20 -Wall -Wextra`; uji kebocoran memori/UB dengan `-fsanitize=address,undefined` (atau bukti destructor-trace ekuivalen bila toolchain Windows tidak menyertakan `libasan`).
   - Python 3.12+: patuh PEP 8, type hints modern (`list[str]`, `T | None`), dilarang mutable default arguments, wajib `encoding="utf-8"` pada setiap `open()`.
2. **Gerbang Arsitektur**:
   - Modul 1: kelas dasar polimorfik wajib `virtual ~Class() = default;`, hindari *object slicing*, `AssetTag` immutable & patuh `a == b => hash(a) == hash(b)`.
   - Modul 2: `LinkedList<T>` (Rule of Five) & `HashMap<K,V>` dari nol; benchmark terpisah `-O2`.
   - Modul 3: `domain/` murni (bebas `fstream`, `iostream`, `cout`, `csv`, `print`, `open(`); dilarang `catch (...) {}` kosong atau bare `except: pass`.
   - Modul 4: `tkinter` terisolasi hanya di `app/`; worker thread (`daemon=True`) hanya lewat `queue.Queue` + `after()`; CSV C++ byte-identical (`diff`) dengan `csv` Python.
   - Modul 5: wajib `PRAGMA foreign_keys = ON;`, seluruh SQL parameterized (`?` / `sqlite3_bind_*`), wrapper RAII `Db` & `Stmt`.
3. **Integritas & Verifikasi**:
   - Dilarang memodifikasi `PREDICTION.md` setelah benchmark/eksekusi berjalan (Modul 2–5).
   - Dilarang commit `*.db`, `.env`, biner, rahasia, atau penanda merge conflict (`<<<<<<<`).
   - Wajib menjalankan `./run_tests.sh` hingga 100% PASS sebelum menyatakan modul selesai, tanpa pernah melemahkan assertion test bawaan.
