/*
 * utility.c - Implementasi fungsi bantu (input aman, validasi, waktu)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#include "utility.h"
#include "types.h"

/* ====================== INPUT AMAN ====================== */

/*
 * Membaca satu baris dari stdin dengan fgets. Jika baris lebih panjang dari
 * buffer, sisa baris dibuang sehingga tidak "bocor" ke input berikutnya
 * (mencegah loop tak berujung - F15).
 */
int baca_baris(char *buf, size_t n)
{
    size_t len;
    int ch;

    if (fgets(buf, (int)n, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }
    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[--len] = '\0';
        if (len > 0 && buf[len - 1] == '\r')
            buf[len - 1] = '\0';
        return 1;
    }
    if (len + 1 < n)            /* baris terakhir tanpa newline (EOF) */
        return 1;

    /* buffer penuh tanpa newline: cek apakah benar-benar kepanjangan */
    ch = getchar();
    if (ch == EOF || ch == '\n')
        return 1;
    while (ch != '\n' && ch != EOF)
        ch = getchar();
    return -1;
}

void trim(char *s)
{
    size_t len = strlen(s);
    size_t awal = 0;

    while (len > 0 && isspace((unsigned char)s[len - 1]))
        s[--len] = '\0';
    while (s[awal] != '\0' && isspace((unsigned char)s[awal]))
        awal++;
    if (awal > 0)
        memmove(s, s + awal, strlen(s + awal) + 1);
}

/* Membaca pilihan menu angka dalam rentang [min,max]; mengulang jika salah. */
int baca_menu(const char *prompt, int min, int max)
{
    char buf[64];
    long nilai;
    int st;

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        st = baca_baris(buf, sizeof buf);
        if (st == 0) {
            printf("\n");
            return INPUT_EOF;
        }
        if (st < 0) {
            printf("[ERROR] Input terlalu panjang. Masukkan angka %d-%d.\n", min, max);
            continue;
        }
        trim(buf);
        if (!parse_long(buf, &nilai)) {
            printf("[ERROR] Pilihan harus berupa angka %d-%d.\n", min, max);
            continue;
        }
        if (nilai < min || nilai > max) {
            printf("[ERROR] Pilihan di luar rentang. Masukkan angka %d-%d.\n", min, max);
            continue;
        }
        return (int)nilai;
    }
}

/*
 * Meminta input teks dan memvalidasinya dengan fungsi validator (pointer ke
 * fungsi). Maksimal MAX_PERCOBAAN_INPUT kali. Return 1 bila berhasil.
 * Jika boleh_kosong dan pengguna menekan Enter, out menjadi string kosong.
 */
int minta_input(const char *prompt, char *out, size_t n, Validator v, int boleh_kosong)
{
    char buf[256];
    const char *pesan = "Input tidak valid.";
    int percobaan, st;

    for (percobaan = 0; percobaan < MAX_PERCOBAAN_INPUT; percobaan++) {
        printf("%s", prompt);
        fflush(stdout);
        st = baca_baris(buf, sizeof buf);
        if (st == 0) {
            printf("\n[ERROR] Input terputus. Proses dibatalkan.\n");
            return 0;
        }
        if (st < 0) {
            printf("[ERROR] Input terlalu panjang.\n");
            continue;
        }
        trim(buf);
        if (buf[0] == '\0' && boleh_kosong) {
            out[0] = '\0';
            return 1;
        }
        if (v(buf, &pesan)) {
            if (!salin_str(out, n, buf)) {
                printf("[ERROR] Input terlalu panjang.\n");
                continue;
            }
            return 1;
        }
        printf("[ERROR] %s\n", pesan);
    }
    printf("[ERROR] Terlalu banyak input salah. Proses dibatalkan.\n");
    return 0;
}

/* Konfirmasi Y/T (F14). EOF atau jawaban tak jelas 3x dianggap Tidak. */
int konfirmasi(const char *pesan)
{
    char buf[32];
    int percobaan, st;

    for (percobaan = 0; percobaan < MAX_PERCOBAAN_INPUT; percobaan++) {
        printf("%s (Y/T): ", pesan);
        fflush(stdout);
        st = baca_baris(buf, sizeof buf);
        if (st == 0) {
            printf("\n");
            return 0;
        }
        if (st > 0) {
            trim(buf);
            if (strlen(buf) == 1) {
                if (buf[0] == 'Y' || buf[0] == 'y')
                    return 1;
                if (buf[0] == 'T' || buf[0] == 't' || buf[0] == 'N' || buf[0] == 'n')
                    return 0;
            }
        }
        printf("[ERROR] Jawab dengan Y (ya) atau T (tidak).\n");
    }
    return 0;
}

/* ====================== VALIDATOR ====================== */

static int teks_aman(const char *s)
{
    for (; *s != '\0'; s++) {
        if (*s == '|' || iscntrl((unsigned char)*s))
            return 0;
    }
    return 1;
}

int val_nama(const char *s, const char **pesan)
{
    if (s[0] == '\0') {
        *pesan = "Nama tidak boleh kosong.";
        return 0;
    }
    if (strlen(s) > 50) {
        *pesan = "Nama maksimal 50 karakter.";
        return 0;
    }
    if (!teks_aman(s)) {
        *pesan = "Nama tidak boleh mengandung karakter '|' atau karakter kontrol.";
        return 0;
    }
    return 1;
}

int val_umur(const char *s, const char **pesan)
{
    long u;

    if (!parse_long(s, &u)) {
        *pesan = "Umur harus berupa angka bulat.";
        return 0;
    }
    if (u <= 0 || u > 150) {
        *pesan = "Umur harus lebih dari 0 dan maksimal 150 tahun.";
        return 0;
    }
    return 1;
}

int val_jk(const char *s, const char **pesan)
{
    if (strlen(s) == 1 && (s[0] == 'L' || s[0] == 'l' || s[0] == 'P' || s[0] == 'p'))
        return 1;
    *pesan = "Jenis kelamin hanya boleh 'L' (laki-laki) atau 'P' (perempuan).";
    return 0;
}

int val_telepon(const char *s, const char **pesan)
{
    size_t i, len = strlen(s);

    if (len == 0) {
        *pesan = "Nomor telepon tidak boleh kosong.";
        return 0;
    }
    if (len > 15) {
        *pesan = "Nomor telepon maksimal 15 karakter.";
        return 0;
    }
    for (i = 0; i < len; i++) {
        if (!isdigit((unsigned char)s[i]) && !(i == 0 && s[i] == '+')) {
            *pesan = "Nomor telepon hanya boleh berisi angka (boleh diawali '+').";
            return 0;
        }
    }
    if (len == 1 && s[0] == '+') {
        *pesan = "Nomor telepon tidak valid.";
        return 0;
    }
    return 1;
}

int val_diagnosis(const char *s, const char **pesan)
{
    if (s[0] == '\0') {
        *pesan = "Diagnosis tidak boleh kosong.";
        return 0;
    }
    if (strlen(s) > 100) {
        *pesan = "Diagnosis maksimal 100 karakter.";
        return 0;
    }
    if (!teks_aman(s)) {
        *pesan = "Diagnosis tidak boleh mengandung karakter '|' atau karakter kontrol.";
        return 0;
    }
    return 1;
}

int val_biaya(const char *s, const char **pesan)
{
    long b;

    if (!parse_long(s, &b)) {
        *pesan = "Biaya harus berupa angka bulat Rupiah (tanpa titik/koma).";
        return 0;
    }
    if (b < 0 || b > 1000000000L) {
        *pesan = "Biaya harus antara 0 dan 1.000.000.000 Rupiah.";
        return 0;
    }
    return 1;
}

int val_tanggal(const char *s, const char **pesan)
{
    static const int hari_bulan[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int d, m, y, maks, i;

    *pesan = "Format tanggal harus DD-MM-YYYY (contoh: 14-06-2026) dan tanggalnya valid.";
    if (strlen(s) != 10 || s[2] != '-' || s[5] != '-')
        return 0;
    for (i = 0; i < 10; i++) {
        if (i != 2 && i != 5 && !isdigit((unsigned char)s[i]))
            return 0;
    }
    d = atoi(s);
    m = atoi(s + 3);
    y = atoi(s + 6);
    if (m < 1 || m > 12 || y < 1900 || y > 2100)
        return 0;
    maks = hari_bulan[m - 1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        maks = 29;
    if (d < 1 || d > maks)
        return 0;
    return 1;
}

int val_kata_kunci(const char *s, const char **pesan)
{
    if (s[0] == '\0') {
        *pesan = "Kata kunci / ID tidak boleh kosong.";
        return 0;
    }
    if (strlen(s) > 50) {
        *pesan = "Kata kunci maksimal 50 karakter.";
        return 0;
    }
    return 1;
}

int val_no_antrean(const char *s, const char **pesan)
{
    if (s[0] == '\0') {
        *pesan = "Nomor antrean tidak boleh kosong.";
        return 0;
    }
    if (strlen(s) > 9) {
        *pesan = "Nomor antrean tidak valid (contoh: U-001).";
        return 0;
    }
    return 1;
}

/* ====================== STRING ====================== */

int parse_long(const char *s, long *out)
{
    char *end;
    long v;

    if (s == NULL || *s == '\0')
        return 0;
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || *end != '\0')
        return 0;
    *out = v;
    return 1;
}

int salin_str(char *dst, size_t n, const char *src)
{
    if (strlen(src) >= n)
        return 0;
    strcpy(dst, src);
    return 1;
}

int str_sama_ci(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* Substring match case-insensitive (F08) */
int str_mengandung_ci(const char *teks, const char *kata)
{
    size_t i, j, lt = strlen(teks), lk = strlen(kata);

    if (lk == 0)
        return 1;
    if (lk > lt)
        return 0;
    for (i = 0; i + lk <= lt; i++) {
        for (j = 0; j < lk; j++) {
            if (tolower((unsigned char)teks[i + j]) != tolower((unsigned char)kata[j]))
                break;
        }
        if (j == lk)
            return 1;
    }
    return 0;
}

/* ====================== WAKTU & FORMAT ====================== */

void waktu_sekarang(char *tanggal, char *jam)
{
    time_t t = time(NULL);
    struct tm *lt = localtime(&t);

    if (lt == NULL) {
        strcpy(tanggal, "01-01-1970");
        strcpy(jam, "00:00");
        return;
    }
    strftime(tanggal, 11, "%d-%m-%Y", lt);
    strftime(jam, 6, "%H:%M", lt);
}

void format_rupiah(long nilai, char *buf, size_t n)
{
    char tmp[32];
    char hasil[48];
    int len, i, j = 0;

    snprintf(tmp, sizeof tmp, "%ld", nilai < 0 ? -nilai : nilai);
    len = (int)strlen(tmp);
    if (nilai < 0)
        hasil[j++] = '-';
    for (i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0)
            hasil[j++] = '.';
        hasil[j++] = tmp[i];
    }
    hasil[j] = '\0';
    snprintf(buf, n, "Rp %s", hasil);
}
