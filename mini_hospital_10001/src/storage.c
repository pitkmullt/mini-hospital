/*
 * storage.c - load_data() dan save_data()
 * Memakai fopen(), fprintf(), fgets(), strtok(), fclose().
 * Format: 1 record per baris, dipisahkan '|'.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "storage.h"
#include "klinik.h"
#include "utility.h"

#define PANJANG_BARIS 512

/* ====================== PARSER BARIS ====================== */

static int parse_pasien(char *line, Pasien *p)
{
    char *id = strtok(line, "|");
    char *nama = strtok(NULL, "|");
    char *umur = strtok(NULL, "|");
    char *jk = strtok(NULL, "|");
    char *tel = strtok(NULL, "|");
    long u;

    if (!id || !nama || !umur || !jk || !tel)
        return 0;
    if (!parse_long(umur, &u) || strlen(jk) != 1 || (jk[0] != 'L' && jk[0] != 'P'))
        return 0;
    memset(p, 0, sizeof *p);
    if (!salin_str(p->id, sizeof p->id, id) || !salin_str(p->nama, sizeof p->nama, nama)
        || !salin_str(p->telepon, sizeof p->telepon, tel))
        return 0;
    p->umur = (int)u;
    jk_set_kode(&p->jk, jk[0]);
    return 1;
}

static int parse_antrean(char *line, Antrean *a)
{
    char *no = strtok(line, "|");
    char *id = strtok(NULL, "|");
    char *poli = strtok(NULL, "|");
    char *tgl = strtok(NULL, "|");
    char *jam = strtok(NULL, "|");

    if (!no || !id || !poli || !tgl || !jam || poli_dari_nama(poli) < 0)
        return 0;
    memset(a, 0, sizeof *a);
    return salin_str(a->no_antrean, sizeof a->no_antrean, no)
           && salin_str(a->id_pasien, sizeof a->id_pasien, id)
           && salin_str(a->poli, sizeof a->poli, nama_poli(poli_dari_nama(poli)))
           && salin_str(a->tanggal, sizeof a->tanggal, tgl)
           && salin_str(a->jam, sizeof a->jam, jam);
}

static int parse_kunjungan(char *line, Kunjungan *kj)
{
    char *idk = strtok(line, "|");
    char *idp = strtok(NULL, "|");
    char *poli = strtok(NULL, "|");
    char *tgl = strtok(NULL, "|");
    char *diag = strtok(NULL, "|");
    char *biaya = strtok(NULL, "|");
    long b;

    if (!idk || !idp || !poli || !tgl || !diag || !biaya || !parse_long(biaya, &b))
        return 0;
    memset(kj, 0, sizeof *kj);
    if (!salin_str(kj->id_kunjungan, sizeof kj->id_kunjungan, idk)
        || !salin_str(kj->id_pasien, sizeof kj->id_pasien, idp)
        || !salin_str(kj->poli, sizeof kj->poli, poli)
        || !salin_str(kj->tanggal, sizeof kj->tanggal, tgl)
        || !salin_str(kj->diagnosis, sizeof kj->diagnosis, diag))
        return 0;
    kj->biaya = b;
    return 1;
}

/* ====================== LOAD ====================== */

/* Pastikan file ada; bila belum, buat file kosong (T08). 1 = file baru dibuat. */
static int pastikan_file(const char *nama, int *dibuat)
{
    FILE *f = fopen(nama, "r");

    if (f != NULL) {
        fclose(f);
        return 1;
    }
    f = fopen(nama, "w");
    if (f == NULL)
        return 0;
    fclose(f);
    *dibuat = 1;
    return 1;
}

/* Membaca satu baris tanpa newline; skip baris kosong. Return 0 bila EOF. */
static int baca_record(FILE *f, char *line, size_t n)
{
    while (fgets(line, (int)n, f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] != '\0')
            return 1;
    }
    return 0;
}

static void load_pasien(Klinik *k, int *rusak)
{
    FILE *f = fopen(FILE_PASIEN, "r");
    char line[PANJANG_BARIS];
    Pasien p;

    if (f == NULL)
        return;
    while (baca_record(f, line, sizeof line)) {
        if (!parse_pasien(line, &p) || !sisip_pasien(k, &p))
            (*rusak)++;
    }
    fclose(f);
}

static void load_kunjungan(Klinik *k, int *rusak)
{
    FILE *f = fopen(FILE_KUNJUNGAN, "r");
    char line[PANJANG_BARIS];
    Kunjungan kj;

    if (f == NULL)
        return;
    while (baca_record(f, line, sizeof line)) {
        if (!parse_kunjungan(line, &kj) || !sisip_kunjungan(k, &kj))
            (*rusak)++;
    }
    fclose(f);
}

static void load_antrean(Klinik *k, int *rusak)
{
    FILE *f = fopen(FILE_ANTREAN, "r");
    char line[PANJANG_BARIS];
    Antrean a;

    if (f == NULL)
        return;
    while (baca_record(f, line, sizeof line)) {
        if (!parse_antrean(line, &a)
            || !tambah_antrean(antrean_poli(&k->status, poli_dari_nama(a.poli)), &a))
            (*rusak)++;
    }
    fclose(f);
}

static void load_dilayani(Klinik *k, int *rusak)
{
    FILE *f = fopen(FILE_DILAYANI, "r");
    char line[PANJANG_BARIS];
    Antrean a;

    if (f == NULL)
        return;
    while (baca_record(f, line, sizeof line)) {
        if (!parse_antrean(line, &a) || !tambah_dilayani(k, &a))
            (*rusak)++;
    }
    fclose(f);
}

static void load_counter(Klinik *k)
{
    FILE *f = fopen(FILE_COUNTER, "r");
    char line[PANJANG_BARIS];

    if (f == NULL)
        return;
    while (baca_record(f, line, sizeof line)) {
        char *key = strtok(line, "=");
        char *val = strtok(NULL, "=");
        long v;

        if (!key || !val || !parse_long(val, &v) || v < 0)
            continue;
        if (strcmp(key, "last_pasien") == 0)         k->status.last_pasien_id = (int)v;
        else if (strcmp(key, "last_kunjungan") == 0) k->status.last_kunjungan_id = (int)v;
        else if (strcmp(key, "last_antrean_U") == 0) k->status.last_antrean_u = (int)v;
        else if (strcmp(key, "last_antrean_G") == 0) k->status.last_antrean_g = (int)v;
        else if (strcmp(key, "last_antrean_A") == 0) k->status.last_antrean_a = (int)v;
    }
    fclose(f);
}

int load_data(Klinik *k)
{
    int dibuat = 0, rusak = 0;

    if (!pastikan_file(FILE_PASIEN, &dibuat) || !pastikan_file(FILE_ANTREAN, &dibuat)
        || !pastikan_file(FILE_DILAYANI, &dibuat) || !pastikan_file(FILE_KUNJUNGAN, &dibuat)
        || !pastikan_file(FILE_COUNTER, &dibuat)) {
        printf("[ERROR] Tidak dapat membuat/membuka file data. Periksa izin folder.\n");
        return 0;
    }
    if (dibuat)
        printf("[INFO] File data belum lengkap, file baru dibuat otomatis.\n");

    load_pasien(k, &rusak);
    load_kunjungan(k, &rusak);
    load_antrean(k, &rusak);
    load_dilayani(k, &rusak);
    load_counter(k);
    sinkron_counter(k);

    if (rusak > 0)
        printf("[PERINGATAN] %d baris data rusak dilewati saat memuat file.\n", rusak);
    if (dibuat)
        return save_data(k);            /* tulis counter awal yang rapi */
    return 1;
}

/* ====================== SAVE ====================== */

static int save_antrean_list(FILE *f, const NodeAntrean *n)
{
    for (; n != NULL; n = n->next) {
        if (fprintf(f, "%s|%s|%s|%s|%s\n", n->data.no_antrean, n->data.id_pasien,
                    n->data.poli, n->data.tanggal, n->data.jam) < 0)
            return 0;
    }
    return 1;
}

static int save_pasien(const Klinik *k)
{
    FILE *f = fopen(FILE_PASIEN, "w");
    int i, ok = 1;

    if (f == NULL)
        return 0;
    for (i = 0; i < k->jml_pasien && ok; i++) {
        const Pasien *p = &k->pasien[i];
        ok = fprintf(f, "%s|%s|%d|%c|%s\n", p->id, p->nama, p->umur,
                     jk_get_kode(&p->jk), p->telepon) >= 0;
    }
    return fclose(f) == 0 && ok;
}

static int save_antrean(const Klinik *k)
{
    FILE *f = fopen(FILE_ANTREAN, "w");
    int i, ok = 1;

    if (f == NULL)
        return 0;
    for (i = 0; i < JML_POLI && ok; i++)
        ok = save_antrean_list(f, antrean_poli_const(&k->status, i)->head);
    return fclose(f) == 0 && ok;
}

static int save_dilayani(const Klinik *k)
{
    FILE *f = fopen(FILE_DILAYANI, "w");
    int ok;

    if (f == NULL)
        return 0;
    ok = save_antrean_list(f, k->dilayani);
    return fclose(f) == 0 && ok;
}

static int save_kunjungan(const Klinik *k)
{
    FILE *f = fopen(FILE_KUNJUNGAN, "w");
    int i, ok = 1;

    if (f == NULL)
        return 0;
    for (i = 0; i < k->jml_kunjungan && ok; i++) {
        const Kunjungan *kj = &k->kunjungan[i];
        ok = fprintf(f, "%s|%s|%s|%s|%s|%ld\n", kj->id_kunjungan, kj->id_pasien,
                     kj->poli, kj->tanggal, kj->diagnosis, kj->biaya) >= 0;
    }
    return fclose(f) == 0 && ok;
}

static int save_counter(const Klinik *k)
{
    FILE *f = fopen(FILE_COUNTER, "w");
    int ok;

    if (f == NULL)
        return 0;
    ok = fprintf(f, "last_pasien=%d\nlast_kunjungan=%d\nlast_antrean_U=%d\n"
                    "last_antrean_G=%d\nlast_antrean_A=%d\n",
                 k->status.last_pasien_id, k->status.last_kunjungan_id,
                 k->status.last_antrean_u, k->status.last_antrean_g,
                 k->status.last_antrean_a) >= 0;
    return fclose(f) == 0 && ok;
}

int save_data(const Klinik *k)
{
    int ok = save_pasien(k);

    ok = save_antrean(k) && ok;
    ok = save_dilayani(k) && ok;
    ok = save_kunjungan(k) && ok;
    ok = save_counter(k) && ok;
    if (!ok)
        printf("[ERROR] Gagal menyimpan sebagian/seluruh data ke file!\n");
    return ok;
}
