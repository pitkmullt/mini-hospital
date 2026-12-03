Data uji siap pakai (sesuai format pipe pada soal).
Cara pakai: salin kelima file .txt di folder ini ke folder tempat minihospital dijalankan.

Skenario yang bisa dicoba dengan data ini:
- Admin > Laporan Harian, tanggal 14-06-2025  -> 3 pasien (Umum 1, Gigi 1, Anak 1),
  total pemasukan Rp 425.000, rata-rata Rp 141.666.
- Admin > Laporan Harian, tanggal 15-06-2025  -> 1 pasien, Rp 50.000.
- Petugas > Cari pasien "SITI" / "aminah" / "p00"  (substring, tidak peka huruf besar-kecil).
- Petugas > Riwayat Kunjungan "budi" -> K001 dan K004.
- Petugas > Hapus P003 atau P004 -> ditolak (masih berantrean) [T06].
- Petugas > Panggil Antrean Poli Anak -> error kosong (A-001 sudah tidak ada di antrean).
- Pendaftaran baru Poli Umum akan bernomor U-003 (counter tersimpan) [F13].
