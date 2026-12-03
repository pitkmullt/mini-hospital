#!/bin/bash
# =====================================================================
# run_tests.sh - Uji otomatis Mini Hospital (T01-T08 + uji tambahan)
# Cara pakai (dari folder test):  bash run_tests.sh
# Setiap uji berjalan di folder sementara yang bersih, sehingga file
# data (.txt) program asli tidak tersentuh.
# =====================================================================
SRC="$(cd "$(dirname "$0")/../src" && pwd)"
BIN="$SRC/minihospital_test"
LULUS=0; GAGAL=0

echo "== Kompilasi (-Wall -Wextra -pedantic + AddressSanitizer) =="
gcc -std=c99 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
    -o "$BIN" "$SRC"/*.c || { echo "Kompilasi GAGAL"; exit 1; }

LOGIN_P=$'1\npetugas\npetugas123\n'
LOGIN_A=$'1\nadmin\nadmin123\n'
KELUAR=$'7\n2\nY\n'

# jalankan <nama_uji> <input> -> menaruh output di $OUT, folder kerja di $DIR
jalankan() {
    DIR="$(mktemp -d)"
    OUT="$(cd "$DIR" && printf '%s' "$2" | "$BIN" 2>&1)"
    KODE=$?
}
cek() {  # cek <deskripsi> <kondisi: 0 = benar>
    if [ "$2" -eq 0 ]; then echo "  [LULUS] $1"; LULUS=$((LULUS+1));
    else echo "  [GAGAL] $1"; GAGAL=$((GAGAL+1)); fi
}
ada()   { grep -qF -- "$1" <<< "$OUT"; }
adaf()  { grep -qF -- "$2" "$DIR/$1" 2>/dev/null; }
# menu pasien->tambah->kembali. Diakhiri spasi karena $(...) membuang newline di ujung;
# spasi diabaikan oleh trim() sehingga input berikutnya tetap terbaca benar.
TAMBAH() { printf '1\n1\n%s\n%s\n%s\n%s\n0\n \n' "$1" "$2" "$3" "$4"; }

echo; echo "T01 Login gagal 3 kali berturut-turut"
jalankan T01 $'1\npetugas\nsalah\nadmin\nsalah\nx\nx\n'
cek "Akses ditolak setelah 3x gagal" $(ada "Akses ditolak"; echo $?)
cek "Program berhenti tanpa crash (exit 0)" $([ $KODE -eq 0 ]; echo $?)
cek "Tidak masuk menu petugas/admin" $(! ada "MENU PETUGAS" && ! ada "MENU ADMIN"; echo $?)

echo; echo "T02 Tambah pasien Umur=200 / JK='X'"
jalankan T02 "${LOGIN_P}"$'1\n1\nAndi\n200\n0\n999\n1\n1\nBudi\n30\nX\nZ\nQ\n0\n'"${KELUAR}"
cek "Umur 200 ditolak dengan pesan" $(ada "Umur harus lebih dari 0 dan maksimal 150"; echo $?)
cek "JK 'X' ditolak dengan pesan" $(ada "hanya boleh 'L'"; echo $?)
cek "pasien.txt tetap kosong" $([ ! -s "$DIR/pasien.txt" ]; echo $?)

echo; echo "T03 Daftarkan 3 pasien berturut-turut ke Poli Umum"
IN="${LOGIN_P}$(TAMBAH Andi 30 L 0811)$(TAMBAH Budi 25 L 0812)$(TAMBAH Cici 40 P 0813)"
IN+=$'2\nP001\n1\n2\nP002\n1\n2\nP003\n1\n'"${KELUAR}"
jalankan T03 "$IN"
cek "Nomor U-001" $(ada "Nomor Antrean : U-001"; echo $?)
cek "Nomor U-002" $(ada "Nomor Antrean : U-002"; echo $?)
cek "Nomor U-003" $(ada "Nomor Antrean : U-003"; echo $?)
cek "antrean.txt berisi 3 baris" $([ "$(wc -l < "$DIR/antrean.txt")" -eq 3 ]; echo $?)

echo; echo "T04 Panggil antrean Poli Gigi yang kosong"
jalankan T04 "${LOGIN_P}"$'3\n2\n'"${KELUAR}"
cek "Pesan '[ERROR] Antrean poli Gigi kosong'" $(ada "[ERROR] Antrean poli Gigi kosong"; echo $?)

echo; echo "T05 Selesaikan kunjungan antrean U-001"
IN="${LOGIN_P}$(TAMBAH Andi 30 L 0811)"$'2\nP001\n1\n3\n1\n4\nU-001\nDemam Berdarah\n150000\n'"${KELUAR}"
jalankan T05 "$IN"
cek "Pesan sukses K001" $(ada "Kunjungan K001 tersimpan"; echo $?)
cek "kunjungan.txt memuat K001|P001|Umum" $(adaf kunjungan.txt "K001|P001|Umum|"; echo $?)
cek "kunjungan.txt memuat diagnosis & biaya" $(adaf kunjungan.txt "|Demam Berdarah|150000"; echo $?)
cek "antrean.txt kosong (node dihapus)" $([ ! -s "$DIR/antrean.txt" ]; echo $?)
cek "dilayani.txt kosong" $([ ! -s "$DIR/dilayani.txt" ]; echo $?)

echo; echo "T06 Hapus pasien yang memiliki antrean aktif"
IN="${LOGIN_P}$(TAMBAH Andi 30 L 0811)"$'2\nP001\n1\n1\n5\nP001\nY\n0\n'"${KELUAR}"
jalankan T06 "$IN"
cek "Penghapusan ditolak" $(ada "Penghapusan ditolak"; echo $?)
cek "Pasien masih ada di pasien.txt" $(adaf pasien.txt "P001|Andi|30|L|0811"; echo $?)

echo; echo "T07 Restart aplikasi: data dimuat ulang"
IN="${LOGIN_P}$(TAMBAH 'Siti Aminah' 27 P 081298765432)"$'2\nP001\n2\n'"${KELUAR}"
jalankan T07 "$IN"
OUT2="$(cd "$DIR" && printf '%s' "${LOGIN_P}"$'5\n1\n2\n'"${KELUAR}" | "$BIN" 2>&1)"
cek "Pasien muncul setelah restart" $(grep -qF "Siti Aminah" <<< "$OUT2"; echo $?)
cek "Antrean G-001 dimuat ulang" $(grep -qF "G-001" <<< "$OUT2"; echo $?)

echo; echo "T08 Jalankan saat file .txt belum ada"
DIR="$(mktemp -d)"
OUT="$(cd "$DIR" && printf '2\nY\n' | "$BIN" 2>&1)"; KODE=$?
cek "Tidak crash (exit 0)" $([ $KODE -eq 0 ]; echo $?)
for f in pasien.txt antrean.txt kunjungan.txt counter.txt; do
    cek "File $f dibuat otomatis" $([ -f "$DIR/$f" ]; echo $?)
done

echo; echo "Uji tambahan"
IN="${LOGIN_P}$(TAMBAH Andi 30 L 0811)"$'1\n5\nP001\nY\n0\n'"$(TAMBAH Budi 22 L 0812)"
jalankan X1 "${IN}${KELUAR}"
cek "F13: ID tidak dipakai ulang setelah hapus (Budi = P002)" $(adaf pasien.txt "P002|Budi|22|L|0812"; echo $?)
cek "F13: counter.txt menyimpan last_pasien=2" $(adaf counter.txt "last_pasien=2"; echo $?)

IN="${LOGIN_P}$(TAMBAH 'Siti Aminah' 27 P 0812)"$'1\n3\nAMIN\n0\n'"${KELUAR}"
jalankan X2 "$IN"
cek "F08: cari substring case-insensitive 'AMIN'" $(ada "Ditemukan: 1 pasien"; echo $?)

IN="${LOGIN_P}$(TAMBAH Andi 30 L 0811)"$'2\nP001\n1\n3\n1\n4\nU-001\nFlu\n100000\n'
IN+=$'2\nP001\n3\n3\n3\n4\nA-001\nBatuk\n50000\n7\n'"${LOGIN_A}"$'4\n\n6\n2\nY\n'
jalankan X3 "$IN"
cek "F07: total pemasukan Rp 150.000" $(ada "Total pemasukan             : Rp 150.000"; echo $?)
cek "F07: rata-rata Rp 75.000" $(ada "Rata-rata biaya kunjungan   : Rp 75.000"; echo $?)

IN="${LOGIN_P}$(TAMBAH A 20 L 1)$(TAMBAH B 20 L 2)"$'2\nP001\n1\n2\nP002\n1\n3\n1\n'
IN+=$'4\nU-001\nX\n1000\n'"${KELUAR}"
jalankan X4 "$IN"
cek "F04: FIFO - yang dipanggil pertama adalah U-001" $(ada "Memanggil nomor U-001: A"; echo $?)

jalankan X5 "${LOGIN_P}"$'abc\n99\n\n1\n0\nzzz\n0\n'"${KELUAR}"
cek "F15: input huruf/kosong tidak membuat loop tak berujung" $([ $KODE -eq 0 ]; echo $?)

jalankan X6 "${LOGIN_P}"$'1\n'
cek "EOF mendadak tidak membuat hang/crash" $([ $KODE -eq 0 ]; echo $?)

echo; echo "== Ringkasan: $LULUS lulus, $GAGAL gagal =="
rm -f "$BIN"
[ $GAGAL -eq 0 ]
