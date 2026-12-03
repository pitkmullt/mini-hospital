/*
 * menu.c - Seluruh antarmuka konsol Mini Hospital
 * Tiap aksi adalah fungsi terpisah; data dioper lewat pointer Klinik*.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "menu.h"
#include "klinik.h"
#include "storage.h"
#include "utility.h"

/* ====================== AKUN (F01) ====================== */

typedef struct {
    const char *username;
    const char *password;
    Role role;
} Akun;

static const Akun DAFTAR_AKUN[] = {
    {"petugas", "petugas123", ROLE_PETUGAS},
    {"admin",   "admin123",   ROLE_ADMIN}
};
#define JML_AKUN ((int)(sizeof DAFTAR_AKUN / sizeof DAFTAR_AKUN[0]))

/* ====================== BANTUAN TAMPILAN ====================== */

static void garis(void)
{
    puts("--------------------------------------------------------------------------");
}

static void simpan(const Klinik *k)
{
    save_data(k);
}

static const char *nama_dari_id(const Klinik *k, const char *id)
{
    const Pasien *p = cari_pasien_id(k, id);

    return p != NULL ? p->nama : "(data pasien dihapus)";
}

/* Mengembalikan indeks poli 0..2, atau -1 bila pengguna memilih Kembali / input habis */
static int pilih_poli(const char *judul)
{
    int pilih;

    printf("\n%s\n", judul);
    puts("  1. Umum");
    puts("  2. Gigi");
    puts("  3. Anak");
    puts("  0. Kembali");
    pilih = baca_menu("Pilih poli [0-3]: ", 0, 3);
    if (pilih == INPUT_EOF || pilih == 0)
        return -1;
    return pilih - 1;
}

static void cetak_header_pasien(void)
{
    printf("%-6s %-26s %-5s %-3s %-16s\n", "ID", "Nama", "Umur", "JK", "Telepon");
    garis();
}

static void cetak_pasien(const Pasien *p)
{
    printf("%-6s %-26.26s %-5d %-3c %-16s\n", p->id, p->nama, p->umur,
           jk_get_kode(&p->jk), p->telepon);
}

/* ====================== MANAJEMEN PASIEN (F02, F08, F14) ====================== */

static void aksi_tambah_pasien(Klinik *k)
{
    Pasien p;
    char umur[16], jk[4];

    memset(&p, 0, sizeof p);
    puts("\n--- Tambah Pasien ---");
    if (!minta_input("Nama                  : ", p.nama, sizeof p.nama, val_nama, 0))
        return;
    if (!minta_input("Umur (1-150)          : ", umur, sizeof umur, val_umur, 0))
        return;
    if (!minta_input("Jenis Kelamin (L/P)   : ", jk, sizeof jk, val_jk, 0))
        return;
    if (!minta_input("No. Telepon           : ", p.telepon, sizeof p.telepon, val_telepon, 0))
        return;

    p.umur = atoi(umur);
    jk_set_kode(&p.jk, jk[0]);
    if (!tambah_pasien(k, &p)) {
        puts("[ERROR] Gagal menyimpan pasien (memori tidak cukup).");
        return;
    }
    printf("[OK] Pasien berhasil ditambahkan dengan ID %s.\n", p.id);
    simpan(k);
}

static void aksi_lihat_pasien(const Klinik *k)
{
    int i;

    puts("\n--- Daftar Seluruh Pasien ---");
    if (k->jml_pasien == 0) {
        puts("(Belum ada data pasien)");
        return;
    }
    cetak_header_pasien();
    for (i = 0; i < k->jml_pasien; i++)
        cetak_pasien(&k->pasien[i]);
    printf("Total: %d pasien\n", k->jml_pasien);
}

static void aksi_cari_pasien(const Klinik *k)
{
    char kata[64];
    int i, ketemu = 0;

    puts("\n--- Cari Pasien (ID atau sebagian Nama) ---");
    if (!minta_input("Kata kunci: ", kata, sizeof kata, val_kata_kunci, 0))
        return;
    for (i = 0; i < k->jml_pasien; i++) {
        if (cocok_pasien(&k->pasien[i], kata)) {
            if (ketemu == 0)
                cetak_header_pasien();
            cetak_pasien(&k->pasien[i]);
            ketemu++;
        }
    }
    if (ketemu == 0)
        printf("[ERROR] Tidak ada pasien yang cocok dengan \"%s\".\n", kata);
    else
        printf("Ditemukan: %d pasien\n", ketemu);
}

static void aksi_ubah_pasien(Klinik *k)
{
    char id[64], nama[51], umur[16], jk[4], tel[16];
    Pasien *p;

    puts("\n--- Ubah Data Pasien ---");
    if (!minta_input("ID Pasien yang diubah: ", id, sizeof id, val_kata_kunci, 0))
        return;
    p = cari_pasien_id(k, id);
    if (p == NULL) {
        printf("[ERROR] Pasien dengan ID \"%s\" tidak ditemukan.\n", id);
        return;
    }
    puts("Data saat ini:");
    cetak_header_pasien();
    cetak_pasien(p);
    puts("(Tekan Enter tanpa mengetik untuk mempertahankan nilai lama)");

    if (!minta_input("Nama baru              : ", nama, sizeof nama, val_nama, 1)) return;
    if (!minta_input("Umur baru (1-150)      : ", umur, sizeof umur, val_umur, 1)) return;
    if (!minta_input("Jenis Kelamin baru L/P : ", jk, sizeof jk, val_jk, 1)) return;
    if (!minta_input("Telepon baru           : ", tel, sizeof tel, val_telepon, 1)) return;

    if (nama[0] != '\0') strcpy(p->nama, nama);
    if (umur[0] != '\0') p->umur = atoi(umur);
    if (jk[0] != '\0')   jk_set_kode(&p->jk, jk[0]);
    if (tel[0] != '\0')  strcpy(p->telepon, tel);
    puts("[OK] Data pasien berhasil diubah.");
    simpan(k);
}

static void aksi_hapus_pasien(Klinik *k)
{
    char id[64];
    Pasien *p;
    char pesan[96];
    int hasil;

    puts("\n--- Hapus Data Pasien ---");
    if (!minta_input("ID Pasien yang dihapus: ", id, sizeof id, val_kata_kunci, 0))
        return;
    p = cari_pasien_id(k, id);
    if (p == NULL) {
        printf("[ERROR] Pasien dengan ID \"%s\" tidak ditemukan.\n", id);
        return;
    }
    if (pasien_aktif_di_poli(k, p->id, -1)) {
        printf("[ERROR] Pasien %s (%s) masih berada dalam antrean/sedang dilayani. "
               "Penghapusan ditolak.\n", p->id, p->nama);
        return;
    }
    snprintf(pesan, sizeof pesan, "Yakin menghapus pasien %s - %s?", p->id, p->nama);
    if (!konfirmasi(pesan)) {
        puts("Penghapusan dibatalkan.");
        return;
    }
    hasil = hapus_pasien(k, id);
    if (hasil == 1) {
        puts("[OK] Data pasien berhasil dihapus (ID tidak akan dipakai ulang).");
        simpan(k);
    } else {
        puts("[ERROR] Gagal menghapus pasien.");
    }
}

static void submenu_pasien(Klinik *k)
{
    int pilih;

    for (;;) {
        puts("\n=== MANAJEMEN DATA PASIEN ===");
        puts("1. Tambah Pasien");
        puts("2. Lihat Semua Pasien");
        puts("3. Cari Pasien");
        puts("4. Ubah Data Pasien");
        puts("5. Hapus Pasien");
        puts("0. Kembali");
        pilih = baca_menu("Pilih menu [0-5]: ", 0, 5);
        if (pilih == INPUT_EOF || pilih == 0)
            return;
        switch (pilih) {
        case 1: aksi_tambah_pasien(k); break;
        case 2: aksi_lihat_pasien(k);  break;
        case 3: aksi_cari_pasien(k);   break;
        case 4: aksi_ubah_pasien(k);   break;
        case 5: aksi_hapus_pasien(k);  break;
        default: break;
        }
    }
}

/* ====================== ANTREAN (F03, F04, F05, F11, F12) ====================== */

static void aksi_daftar_antrean(Klinik *k)
{
    char id[64];
    Pasien *p;
    Antrean a;
    int poli;

    puts("\n--- Pendaftaran Antrean Poli ---");
    if (k->jml_pasien == 0) {
        puts("[ERROR] Belum ada data pasien. Tambahkan pasien terlebih dahulu.");
        return;
    }
    if (!minta_input("ID Pasien (contoh P001): ", id, sizeof id, val_kata_kunci, 0))
        return;
    p = cari_pasien_id(k, id);
    if (p == NULL) {
        printf("[ERROR] Pasien dengan ID \"%s\" tidak ditemukan. Daftarkan di Manajemen Data Pasien.\n", id);
        return;
    }
    poli = pilih_poli("Pilih Poli tujuan:");
    if (poli < 0)
        return;
    if (pasien_aktif_di_poli(k, p->id, poli)) {
        printf("[ERROR] Pasien %s sudah berada dalam antrean/sedang dilayani di Poli %s.\n",
               p->id, nama_poli(poli));
        return;
    }
    if (!daftar_antrean(k, p->id, poli, &a)) {
        puts("[ERROR] Gagal mendaftarkan antrean (memori tidak cukup).");
        return;
    }
    puts("[OK] Pendaftaran antrean berhasil.");
    printf("     Nomor Antrean : %s\n", a.no_antrean);
    printf("     Pasien        : %s - %s\n", p->id, p->nama);
    printf("     Poli          : %s\n", a.poli);
    printf("     Waktu Masuk   : %s %s\n", a.tanggal, a.jam);
    simpan(k);
}

static void aksi_panggil_antrean(Klinik *k)
{
    Antrean a;
    int poli, hasil;

    puts("\n--- Panggil Antrean Berikutnya (FIFO) ---");
    poli = pilih_poli("Pilih Poli yang dipanggil:");
    if (poli < 0)
        return;
    hasil = panggil_antrean(k, poli, &a);
    if (hasil == 0) {
        printf("[ERROR] Antrean poli %s kosong\n", nama_poli(poli));
        return;
    }
    if (hasil < 0) {
        puts("[ERROR] Gagal memanggil antrean (memori tidak cukup).");
        return;
    }
    printf("[OK] Memanggil nomor %s: %s (%s)\n", a.no_antrean,
           nama_dari_id(k, a.id_pasien), a.id_pasien);
    printf("     Status: sedang dilayani di Poli %s\n", a.poli);
    simpan(k);
}

static void aksi_selesaikan_kunjungan(Klinik *k)
{
    char no[16], diagnosis[101], biaya_txt[16], rp[32];
    const NodeAntrean *n;
    Kunjungan kj;
    long biaya = 0;
    int hasil;

    puts("\n--- Selesaikan Kunjungan ---");
    if (k->dilayani == NULL) {
        puts("[ERROR] Tidak ada pasien yang sedang dilayani. Panggil antrean terlebih dahulu.");
        return;
    }
    puts("Pasien yang sedang dilayani:");
    printf("%-8s %-6s %-26s %-6s\n", "No.", "ID", "Nama", "Poli");
    garis();
    for (n = k->dilayani; n != NULL; n = n->next)
        printf("%-8s %-6s %-26.26s %-6s\n", n->data.no_antrean, n->data.id_pasien,
               nama_dari_id(k, n->data.id_pasien), n->data.poli);

    if (!minta_input("Nomor antrean yang diselesaikan (contoh U-001): ", no, sizeof no,
                     val_no_antrean, 0))
        return;
    if (cari_dilayani(k, no) == NULL) {
        printf("[ERROR] Nomor antrean \"%s\" tidak ada dalam daftar sedang dilayani.\n", no);
        return;
    }
    if (!minta_input("Diagnosis medis        : ", diagnosis, sizeof diagnosis, val_diagnosis, 0))
        return;
    if (!minta_input("Biaya kunjungan (Rp)   : ", biaya_txt, sizeof biaya_txt, val_biaya, 0))
        return;
    parse_long(biaya_txt, &biaya);

    hasil = selesaikan_kunjungan(k, no, diagnosis, biaya, &kj);
    if (hasil != 1) {
        puts("[ERROR] Gagal menyimpan rekam kunjungan.");
        return;
    }
    format_rupiah(kj.biaya, rp, sizeof rp);
    printf("[OK] Kunjungan %s tersimpan: %s | Poli %s | %s | %s\n", kj.id_kunjungan,
           kj.id_pasien, kj.poli, kj.diagnosis, rp);
    puts("     Antrean telah dihapus dari daftar.");
    simpan(k);
}

/* Hanya membaca data - tidak mengubah status (F12) */
static void aksi_lihat_antrean(const Klinik *k)
{
    int i, no;
    const NodeAntrean *n;

    puts("\n=== ANTREAN AKTIF SAAT INI ===");
    for (i = 0; i < JML_POLI; i++) {
        const AntreanPoli *q = antrean_poli_const(&k->status, i);

        printf("\nPoli %s (%d menunggu)\n", nama_poli(i), jumlah_antrean(q));
        if (q->head == NULL) {
            puts("  (kosong)");
            continue;
        }
        printf("  %-4s %-8s %-26s %s\n", "No", "Nomor", "Nama", "Waktu Daftar");
        no = 1;
        for (n = q->head; n != NULL; n = n->next, no++)
            printf("  %-4d %-8s %-26.26s %s %s\n", no, n->data.no_antrean,
                   nama_dari_id(k, n->data.id_pasien), n->data.tanggal, n->data.jam);
    }
    if (k->dilayani != NULL) {
        puts("\nSedang dilayani:");
        for (n = k->dilayani; n != NULL; n = n->next)
            printf("  %-8s %-26.26s Poli %s\n", n->data.no_antrean,
                   nama_dari_id(k, n->data.id_pasien), n->data.poli);
    }
}

/* ====================== KUNJUNGAN & LAPORAN (F06, F07) ====================== */

static void cetak_header_riwayat(void)
{
    printf("%-6s %-11s %-6s %-34s %s\n", "ID", "Tanggal", "Poli", "Diagnosis", "Biaya");
    garis();
}

static void cetak_riwayat(const Kunjungan *kj)
{
    char rp[32];

    format_rupiah(kj->biaya, rp, sizeof rp);
    printf("%-6s %-11s %-6s %-34.34s %s\n", kj->id_kunjungan, kj->tanggal, kj->poli,
           kj->diagnosis, rp);
}

/* Tampilkan seluruh kunjungan milik satu ID pasien; return jumlah baris */
static int tampil_riwayat_id(const Klinik *k, const char *id)
{
    int i, c = 0;

    for (i = 0; i < k->jml_kunjungan; i++) {
        if (str_sama_ci(k->kunjungan[i].id_pasien, id)) {
            if (c == 0)
                cetak_header_riwayat();
            cetak_riwayat(&k->kunjungan[i]);
            c++;
        }
    }
    return c;
}

static void aksi_riwayat_pasien(const Klinik *k)
{
    char kata[64];
    int i, cocok = 0;

    puts("\n--- Riwayat Kunjungan Pasien (ID atau Nama) ---");
    if (!minta_input("ID / Nama pasien: ", kata, sizeof kata, val_kata_kunci, 0))
        return;
    for (i = 0; i < k->jml_pasien; i++) {
        const Pasien *p = &k->pasien[i];

        if (!cocok_pasien(p, kata))
            continue;
        cocok++;
        printf("\nPasien: %s - %s (%d th, %c)\n", p->id, p->nama, p->umur, jk_get_kode(&p->jk));
        if (tampil_riwayat_id(k, p->id) == 0)
            puts("  Belum ada riwayat kunjungan.");
    }
    if (cocok == 0) {
        /* pasien mungkin sudah dihapus, tetapi rekam kunjungannya tetap tersimpan */
        printf("\nPasien: %s (data pasien tidak ada / sudah dihapus)\n", kata);
        if (tampil_riwayat_id(k, kata) == 0)
            printf("[ERROR] Pasien \"%s\" tidak ditemukan dan tidak ada rekam kunjungan.\n", kata);
    }
}

static void aksi_lihat_semua_kunjungan(const Klinik *k)
{
    int i;
    char rp[32];

    puts("\n--- Seluruh Rekam Kunjungan ---");
    if (k->jml_kunjungan == 0) {
        puts("(Belum ada rekam kunjungan)");
        return;
    }
    printf("%-6s %-6s %-20s %-11s %-6s %-24s %s\n", "ID", "Pasien", "Nama", "Tanggal",
           "Poli", "Diagnosis", "Biaya");
    garis();
    for (i = 0; i < k->jml_kunjungan; i++) {
        const Kunjungan *kj = &k->kunjungan[i];

        format_rupiah(kj->biaya, rp, sizeof rp);
        printf("%-6s %-6s %-20.20s %-11s %-6s %-24.24s %s\n", kj->id_kunjungan,
               kj->id_pasien, nama_dari_id(k, kj->id_pasien), kj->tanggal, kj->poli,
               kj->diagnosis, rp);
    }
    printf("Total: %d kunjungan\n", k->jml_kunjungan);
}

static void aksi_laporan_harian(const Klinik *k)
{
    char tanggal[16], hari_ini[11], jam[6], rp[32];
    int jumlah[JML_POLI], jml_total, i;
    long total;

    puts("\n--- Laporan Harian Klinik ---");
    waktu_sekarang(hari_ini, jam);
    if (!minta_input("Tanggal DD-MM-YYYY [Enter = hari ini]: ", tanggal, sizeof tanggal,
                     val_tanggal, 1))
        return;
    if (tanggal[0] == '\0')
        strcpy(tanggal, hari_ini);

    hitung_laporan(k, tanggal, jumlah, &total, &jml_total);
    printf("\nLAPORAN KLINIK SEHAT SENTOSA - %s\n", tanggal);
    garis();
    for (i = 0; i < JML_POLI; i++)
        printf("Pasien dilayani Poli %-5s : %d\n", nama_poli(i), jumlah[i]);
    printf("Total pasien dilayani       : %d\n", jml_total);
    format_rupiah(total, rp, sizeof rp);
    printf("Total pemasukan             : %s\n", rp);
    format_rupiah(jml_total > 0 ? total / jml_total : 0, rp, sizeof rp);
    printf("Rata-rata biaya kunjungan   : %s\n", rp);
    if (jml_total == 0)
        puts("(Tidak ada kunjungan pada tanggal tersebut)");
}

/* ====================== LOGIN (F01) ====================== */

static Role proses_login(void)
{
    char user[64], pass[64];
    int percobaan, i, st;

    for (percobaan = 1; percobaan <= MAX_PERCOBAAN_LOGIN; percobaan++) {
        printf("\nUsername : ");
        fflush(stdout);
        st = baca_baris(user, sizeof user);
        if (st == 0) {
            printf("\n");
            return ROLE_NONE;
        }
        printf("Password : ");
        fflush(stdout);
        if (baca_baris(pass, sizeof pass) == 0) {
            printf("\n");
            return ROLE_NONE;
        }
        if (st > 0) {
            for (i = 0; i < JML_AKUN; i++) {
                if (strcmp(user, DAFTAR_AKUN[i].username) == 0
                    && strcmp(pass, DAFTAR_AKUN[i].password) == 0) {
                    printf("[OK] Login berhasil sebagai %s.\n", DAFTAR_AKUN[i].username);
                    return DAFTAR_AKUN[i].role;
                }
            }
        }
        if (percobaan < MAX_PERCOBAAN_LOGIN)
            printf("[ERROR] Username atau password salah. Sisa percobaan: %d\n",
                   MAX_PERCOBAAN_LOGIN - percobaan);
    }
    printf("[ERROR] Login gagal %d kali berturut-turut. Akses ditolak.\n", MAX_PERCOBAAN_LOGIN);
    return ROLE_NONE;
}

/* ====================== MENU PER ROLE ====================== */

static void menu_petugas(Klinik *k)
{
    int pilih;

    for (;;) {
        puts("\n=== MENU PETUGAS (Pendaftaran & Pelayanan Antrean) ===");
        puts("1. Manajemen Data Pasien");
        puts("2. Pendaftaran Antrean Poli");
        puts("3. Panggil Antrean Berikutnya");
        puts("4. Selesaikan Kunjungan");
        puts("5. Lihat Antrean Saat Ini");
        puts("6. Riwayat Kunjungan Pasien");
        puts("7. Logout (0 = Kembali ke Login)");
        pilih = baca_menu("Pilih menu [0-7]: ", 0, 7);
        if (pilih == INPUT_EOF || pilih == 0 || pilih == 7) {
            puts("Logout berhasil.");
            return;
        }
        switch (pilih) {
        case 1: submenu_pasien(k);              break;
        case 2: aksi_daftar_antrean(k);         break;
        case 3: aksi_panggil_antrean(k);        break;
        case 4: aksi_selesaikan_kunjungan(k);   break;
        case 5: aksi_lihat_antrean(k);          break;
        case 6: aksi_riwayat_pasien(k);         break;
        default: break;
        }
    }
}

static void menu_admin(Klinik *k)
{
    int pilih;

    for (;;) {
        puts("\n=== MENU ADMIN / DOKTER (Monitoring & Laporan) ===");
        puts("1. Lihat Semua Data Pasien");
        puts("2. Lihat Semua Rekam Kunjungan");
        puts("3. Cari Riwayat Kunjungan Pasien");
        puts("4. Laporan Harian Klinik");
        puts("5. Lihat Antrean Saat Ini");
        puts("6. Logout (0 = Kembali ke Login)");
        pilih = baca_menu("Pilih menu [0-6]: ", 0, 6);
        if (pilih == INPUT_EOF || pilih == 0 || pilih == 6) {
            puts("Logout berhasil.");
            return;
        }
        switch (pilih) {
        case 1: aksi_lihat_pasien(k);           break;
        case 2: aksi_lihat_semua_kunjungan(k);  break;
        case 3: aksi_riwayat_pasien(k);         break;
        case 4: aksi_laporan_harian(k);         break;
        case 5: aksi_lihat_antrean(k);          break;
        default: break;
        }
    }
}

/* ====================== LOOP UTAMA ====================== */

void jalankan_aplikasi(Klinik *k)
{
    int pilih;
    Role role;

    for (;;) {
        puts("\n==========================================");
        puts("   MINI HOSPITAL - Klinik Sehat Sentosa");
        puts("==========================================");
        puts("1. Login (Petugas / Admin)");
        puts("2. Keluar Aplikasi (0 = Keluar)");
        pilih = baca_menu("Pilih menu [0-2]: ", 0, 2);

        if (pilih == INPUT_EOF)
            return;
        if (pilih == 0 || pilih == 2) {
            if (konfirmasi("Yakin ingin keluar dari aplikasi?")) {
                puts("Data tersimpan. Terima kasih, sampai jumpa!");
                return;
            }
            continue;
        }
        role = proses_login();
        if (role == ROLE_NONE) {
            puts("Aplikasi ditutup demi keamanan.");
            return;
        }
        if (role == ROLE_PETUGAS)
            menu_petugas(k);
        else
            menu_admin(k);
    }
}
