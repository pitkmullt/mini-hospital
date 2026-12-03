# Mini Hospital – Sistem Antrean dan Rekam Kunjungan Klinik

Mata Kuliah: Konsep Pemrograman (Kelas A) – Project Based Learning, Semester Ganjil 2026-2027
Bahasa: C (standar C99). Aplikasi konsol untuk Klinik Sehat Sentosa.

## 1. Struktur Folder

```
mini_hospital_NNNNN/        (NNNNN = lima digit terakhir NIM anggota terkecil)
├── src/    kode sumber C + Makefile
├── test/   run_tests.sh (uji otomatis T01–T08) dan data_uji/ (data contoh)
└── doc/    README.md (file ini)
```

## 2. Cara Kompilasi dan Menjalankan

Linux / macOS / Windows (MinGW atau MSYS2), dari folder `src`:

```
make
./minihospital          (Windows: minihospital.exe)
```

Tanpa `make`:

```
gcc -std=c99 -Wall -Wextra -pedantic -o minihospital main.c menu.c klinik.c storage.c utility.c
```

Hasil kompilasi: **0 warning**. Program membuat file data (`pasien.txt`, `antrean.txt`,
`dilayani.txt`, `kunjungan.txt`, `counter.txt`) di folder tempat program dijalankan.
Jika file belum ada, dibuat otomatis (T08).

Akun bawaan: `petugas / petugas123` (Petugas) dan `admin / admin123` (Admin/Dokter).
Login maksimal 3 kali; setelah gagal 3 kali program menolak akses dan berhenti.

Menjalankan uji otomatis: `cd test && bash run_tests.sh`
(dikompilasi dengan AddressSanitizer + UBSanitizer untuk mendeteksi memory leak dan akses memori ilegal).

## 3. Penjelasan File Source Code

| File | Peran |
|------|-------|
| `types.h` | Definisi `union JenisKelamin`, `struct Pasien`, `Antrean`, `NodeAntrean`, `AntreanPoli`, `Kunjungan`, `Status`, serta `Klinik` (pembungkus seluruh data; dibuat lokal di `main`, jadi tanpa variabel global). |
| `utility.h/.c` | Input aman (`fgets` + pembuangan sisa buffer), validator, konfirmasi Y/T, pencarian substring tanpa peka huruf besar-kecil, waktu `<time.h>`, format Rupiah. |
| `klinik.h/.c` | Logika bisnis: CRUD pasien, `enantrean`/`deantrean` linked list, pendaftaran & pemanggilan antrean, penyelesaian kunjungan, perhitungan laporan, penomoran ID otomatis. |
| `storage.h/.c` | `load_data()` dan `save_data()` dengan `fopen`, `fgets`, `strtok`, `fprintf`, `fclose`; format pipe `|`. |
| `menu.h/.c` | Seluruh tampilan menu, login multi-role, dan pemanggilan fungsi logika. |
| `main.c` | Hanya inisialisasi, `load_data`, `jalankan_aplikasi` (loop menu), `save_data`, dan pembebasan memori. |

## 4. Pemetaan Persyaratan Fungsional

| Kode | Implementasi |
|------|--------------|
| F01 | `proses_login()` di `menu.c` – 2 akun bawaan, maksimal 3 percobaan |
| F02 | `aksi_tambah/lihat/ubah/hapus_pasien()`; ID otomatis `P001, P002, …` |
| F03 | `daftar_antrean()` – nomor `U-001/G-001/A-001`, waktu masuk dari `<time.h>` |
| F04 | `panggil_antrean()` – ambil dari head (FIFO), pindah ke daftar "sedang dilayani" |
| F05 | `selesaikan_kunjungan()` – input diagnosis & biaya, simpan ke rekam kunjungan |
| F06 | `aksi_riwayat_pasien()` – cari ID/nama, tampilkan Tanggal, Poli, Diagnosis, Biaya |
| F07 | `aksi_laporan_harian()` + `hitung_laporan()` – per poli, total pemasukan, rata-rata |
| F08 | `cocok_pasien()` + `str_mengandung_ci()` – substring, tidak peka huruf besar-kecil |
| F09 | Validator `val_*()` di `util.c` – umur 1–150, JK L/P, telepon wajib, dll. |
| F10 | `storage.c` – 5 file pipe-delimited, dimuat saat start, disimpan setiap perubahan & saat keluar |
| F11 | Tiga `AntreanPoli` terpisah dengan counter masing-masing |
| F12 | `aksi_lihat_antrean()` – hanya membaca (parameter `const Klinik *`) |
| F13 | Counter di `counter.txt`; ID tidak pernah dipakai ulang walau data dihapus |
| F14 | `konfirmasi()` Y/T untuk hapus pasien dan keluar aplikasi |
| F15 | Setiap menu punya opsi `0`; `baca_baris()` membuang sisa buffer sehingga tidak ada loop tak berujung; input habis (EOF) ditangani |

## 5. Pemetaan Konsep Pemrograman C

- **Struct**: `Pasien`, `Antrean`, `Kunjungan`, `Status` (+ `Klinik`) di `types.h`.
- **Union**: `JenisKelamin` (`kode` char L/P vs `numerik` int 0/1) di dalam `Pasien`; akses lewat `jk_set_kode`, `jk_get_kode`, `jk_set_numerik`, `jk_get_numerik`.
- **Linked list (antrean)**: `AntreanPoli` dengan `head`/`tail`; enantrean di tail, deantrean di head. Daftar "sedang dilayani" juga singly linked list. Pasien dan kunjungan memakai array of struct dinamis (`realloc`).
- **Pointer & memori dinamis**: semua struct dioper by-pointer; `malloc()` saat node baru, `free()` saat deantrean/selesai/exit. Uji AddressSanitizer: tanpa leak.
- **Modular**: seluruh logika dalam fungsi; `main()` hanya menjalankan loop menu. Pointer ke fungsi dipakai untuk validator (`Validator`).
- **File processing**: `fopen`, `fprintf`, `fgets`, `strtok`, `fclose`.
- **`<time.h>`**: tanggal `DD-MM-YYYY` dan jam `HH:MM` otomatis dari jam sistem.

## 6. Format File Data

```
pasien.txt     id|nama|umur|L/P|telepon
antrean.txt    nomor|id_pasien|poli|tanggal|jam
dilayani.txt   (format sama dengan antrean.txt) – pasien yang sudah dipanggil, belum diselesaikan
kunjungan.txt  id_kunjungan|id_pasien|poli|tanggal|diagnosis|biaya
counter.txt    last_pasien=, last_kunjungan=, last_antrean_U=, last_antrean_G=, last_antrean_A=
```

## 7. Hasil Pengujian (run_tests.sh – 33 pemeriksaan, semua lulus)

| Kode | Skenario | Hasil |
|------|----------|-------|
| T01 | Login gagal 3 kali | Akses ditolak, program berhenti |
| T02 | Umur 200 / JK 'X' | Ditolak dengan pesan validasi; tidak ada data tersimpan |
| T03 | 3 pasien ke Poli Umum | Nomor `U-001`, `U-002`, `U-003` |
| T04 | Panggil Poli Gigi kosong | `[ERROR] Antrean poli Gigi kosong` |
| T05 | Selesaikan U-001 | Tersimpan di `kunjungan.txt`, node antrean terhapus |
| T06 | Hapus pasien berantrean | Ditolak (relasi divalidasi) |
| T07 | Restart aplikasi | Pasien, antrean, dan rekam dimuat ulang |
| T08 | File `.txt` belum ada | File dibuat otomatis, tanpa crash |

Uji tambahan: ID tidak berulang setelah hapus (F13), pencarian substring (F08), laporan harian (F07),
urutan FIFO (F04), input sembarang/kosong tidak membuat loop tak berujung (F15), input terputus (EOF).

## 8. Keputusan Desain

1. **Alur status pasien**: `Panggil` memindahkan pasien dari antrean ke daftar *sedang dilayani* (disimpan di `dilayani.txt` agar tidak hilang saat restart). `Selesaikan Kunjungan` memilih nomor antrean dari daftar tersebut.
2. **Penghapusan pasien** ditolak bila pasien masih berantrean *atau* sedang dilayani. Rekam kunjungan lama tetap disimpan sebagai arsip medis dan masih bisa dicari lewat ID.
3. **Tanggal kunjungan** diambil dari jam sistem saat kunjungan diselesaikan.
4. **Input form** diberi maksimal 3 kali percobaan per kolom; setelah itu proses dibatalkan dan kembali ke menu (tidak ada loop tanpa batas).
5. Karakter `|` ditolak pada nama/diagnosis agar tidak merusak format file.
6. Password tampil saat diketik (konsol standar C tidak punya cara portabel menyembunyikannya).
