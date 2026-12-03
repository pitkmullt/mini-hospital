/*
 * klinik.c - Implementasi logika bisnis Mini Hospital
 * Semua data struct dioper lewat pointer; node antrean dialokasikan dengan
 * malloc() saat tambah_antrean dan dibebaskan dengan free() saat hapus_antrean/hapus.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "klinik.h"
#include "utility.h"

static const char *const NAMA_POLI[JML_POLI] = {"Umum", "Gigi", "Anak"};
static const char KODE_POLI[JML_POLI] = {'U', 'G', 'A'};

#define BATAS_COUNTER 9999   /* ID maksimal P9999 / K9999 / U-9999 agar muat di buffer */

/* ====================== SIKLUS HIDUP ====================== */

static void bebas_list(NodeAntrean *n)
{
    NodeAntrean *next;

    while (n != NULL) {
        next = n->next;
        free(n);
        n = next;
    }
}

static void unit_Antrean(AntreanPoli *q)
{
    q->head = NULL;
    q->tail = NULL;
}

void unit_klinik(Klinik *k)
{
    unit_Antrean(&k->status.q_umum);
    unit_Antrean(&k->status.q_gigi);
    unit_Antrean(&k->status.q_anak);
    k->status.last_pasien_id = 0;
    k->status.last_kunjungan_id = 0;
    k->status.last_antrean_u = 0;
    k->status.last_antrean_g = 0;
    k->status.last_antrean_a = 0;

    k->pasien = NULL;
    k->jml_pasien = 0;
    k->kap_pasien = 0;
    k->kunjungan = NULL;
    k->jml_kunjungan = 0;
    k->kap_kunjungan = 0;
    k->dilayani = NULL;
}

void bebas_klinik(Klinik *k)
{
    int i;

    for (i = 0; i < JML_POLI; i++) {
        AntreanPoli *q = antrean_poli(&k->status, i);
        while (hapus_antrean(q, NULL))
            ;
    }
    bebas_list(k->dilayani);
    k->dilayani = NULL;
    free(k->pasien);
    k->pasien = NULL;
    k->jml_pasien = k->kap_pasien = 0;
    free(k->kunjungan);
    k->kunjungan = NULL;
    k->jml_kunjungan = k->kap_kunjungan = 0;
}

/* Mengambil bagian angka dari ID, contoh "P012" (awal=1) atau "U-005" (awal=2) */
static int angka_dari(const char *s, size_t awal)
{
    if (strlen(s) <= awal)
        return 0;
    return atoi(s + awal);
}

static void naikkan(int *counter, int nilai)
{
    if (nilai > *counter)
        *counter = nilai;
}

static void sinkron_list(Klinik *k, const NodeAntrean *n)
{
    for (; n != NULL; n = n->next) {
        int p = poli_dari_nama(n->data.poli);
        if (p >= 0)
            naikkan(penghitung_poli(&k->status, p), angka_dari(n->data.no_antrean, 2));
    }
}

void sinkron_counter(Klinik *k)
{
    int i;

    for (i = 0; i < k->jml_pasien; i++)
        naikkan(&k->status.last_pasien_id, angka_dari(k->pasien[i].id, 1));
    for (i = 0; i < k->jml_kunjungan; i++)
        naikkan(&k->status.last_kunjungan_id, angka_dari(k->kunjungan[i].id_kunjungan, 1));
    for (i = 0; i < JML_POLI; i++)
        sinkron_list(k, antrean_poli(&k->status, i)->head);
    sinkron_list(k, k->dilayani);
}

/* ====================== POLI ====================== */

const char *nama_poli(int poli)
{
    return (poli >= 0 && poli < JML_POLI) ? NAMA_POLI[poli] : "?";
}

char kode_poli(int poli)
{
    return (poli >= 0 && poli < JML_POLI) ? KODE_POLI[poli] : '?';
}

int poli_dari_nama(const char *nama)
{
    int i;

    for (i = 0; i < JML_POLI; i++) {
        if (str_sama_ci(nama, NAMA_POLI[i]))
            return i;
    }
    return -1;
}

AntreanPoli *antrean_poli(Status *s, int poli)
{
    switch (poli) {
    case POLI_UMUM: return &s->q_umum;
    case POLI_GIGI: return &s->q_gigi;
    case POLI_ANAK: return &s->q_anak;
    default:        return NULL;
    }
}

const AntreanPoli *antrean_poli_const(const Status *s, int poli)
{
    switch (poli) {
    case POLI_UMUM: return &s->q_umum;
    case POLI_GIGI: return &s->q_gigi;
    case POLI_ANAK: return &s->q_anak;
    default:        return NULL;
    }
}

int *penghitung_poli(Status *s, int poli)
{
    switch (poli) {
    case POLI_UMUM: return &s->last_antrean_u;
    case POLI_GIGI: return &s->last_antrean_g;
    case POLI_ANAK: return &s->last_antrean_a;
    default:        return NULL;
    }
}

/* ====================== UNION JENIS KELAMIN ====================== */

void jk_set_kode(JenisKelamin *jk, char kode)
{
    jk->numerik = 0;                    /* bersihkan seluruh byte union */
    jk->kode = (kode == 'p' || kode == 'P') ? 'P' : 'L';
}

char jk_get_kode(const JenisKelamin *jk)
{
    return jk->kode;
}

void jk_set_numerik(JenisKelamin *jk, int numerik)
{
    jk_set_kode(jk, numerik == 1 ? 'P' : 'L');
}

int jk_get_numerik(const JenisKelamin *jk)
{
    return jk->kode == 'P' ? 1 : 0;
}

/* ====================== PASIEN ====================== */

int sisip_pasien(Klinik *k, const Pasien *p)
{
    if (k->jml_pasien >= k->kap_pasien) {
        int kapbaru = k->kap_pasien > 0 ? k->kap_pasien * 2 : 16;
        Pasien *baru = realloc(k->pasien, (size_t)kapbaru * sizeof *baru);

        if (baru == NULL)
            return 0;
        k->pasien = baru;
        k->kap_pasien = kapbaru;
    }
    k->pasien[k->jml_pasien++] = *p;
    return 1;
}

int tambah_pasien(Klinik *k, Pasien *p)
{
    if (k->status.last_pasien_id >= BATAS_COUNTER)
        return 0;
    snprintf(p->id, sizeof p->id, "P%03u", (unsigned)(k->status.last_pasien_id + 1) % 10000u);
    if (!sisip_pasien(k, p))
        return 0;
    k->status.last_pasien_id++;          /* counter tidak pernah turun (F13) */
    return 1;
}

Pasien *cari_pasien_id(const Klinik *k, const char *id)
{
    int i;

    for (i = 0; i < k->jml_pasien; i++) {
        if (str_sama_ci(k->pasien[i].id, id))
            return &k->pasien[i];
    }
    return NULL;
}

int cocok_pasien(const Pasien *p, const char *kata)
{
    return str_sama_ci(p->id, kata) || str_mengandung_ci(p->nama, kata)
           || str_mengandung_ci(p->id, kata);
}

int hapus_pasien(Klinik *k, const char *id)
{
    int i, idx = -1;

    for (i = 0; i < k->jml_pasien; i++) {
        if (str_sama_ci(k->pasien[i].id, id)) {
            idx = i;
            break;
        }
    }
    if (idx < 0)
        return 0;
    if (pasien_aktif_di_poli(k, k->pasien[idx].id, -1))
        return -1;                      /* relasi: masih berantrean (T06) */
    memmove(&k->pasien[idx], &k->pasien[idx + 1],
            (size_t)(k->jml_pasien - idx - 1) * sizeof k->pasien[0]);
    k->jml_pasien--;
    return 1;
}

/* ====================== ANTREAN ====================== */

int tambah_antrean(AntreanPoli *q, const Antrean *a)
{
    NodeAntrean *n = malloc(sizeof *n);

    if (n == NULL)
        return 0;
    n->data = *a;
    n->next = NULL;
    if (q->tail != NULL)
        q->tail->next = n;
    else
        q->head = n;
    q->tail = n;
    return 1;
}

int hapus_antrean(AntreanPoli *q, Antrean *out)
{
    NodeAntrean *n = q->head;

    if (n == NULL)
        return 0;
    if (out != NULL)
        *out = n->data;
    q->head = n->next;
    if (q->head == NULL)
        q->tail = NULL;
    free(n);
    return 1;
}

int jumlah_antrean(const AntreanPoli *q)
{
    int c = 0;
    const NodeAntrean *n;

    for (n = q->head; n != NULL; n = n->next)
        c++;
    return c;
}

static int ada_di_list(const NodeAntrean *n, const char *id, int poli)
{
    for (; n != NULL; n = n->next) {
        if (str_sama_ci(n->data.id_pasien, id)
            && (poli < 0 || str_sama_ci(n->data.poli, nama_poli(poli))))
            return 1;
    }
    return 0;
}

int pasien_aktif_di_poli(const Klinik *k, const char *id, int poli)
{
    int i;

    for (i = 0; i < JML_POLI; i++) {
        if (poli >= 0 && poli != i)
            continue;
        if (ada_di_list(antrean_poli_const(&k->status, i)->head, id, poli))
            return 1;
    }
    return ada_di_list(k->dilayani, id, poli);
}

int daftar_antrean(Klinik *k, const char *id_pasien, int poli, Antrean *hasil)
{
    AntreanPoli *q = antrean_poli(&k->status, poli);
    int *counter = penghitung_poli(&k->status, poli);
    Antrean a;

    if (q == NULL || counter == NULL || *counter >= BATAS_COUNTER)
        return 0;
    memset(&a, 0, sizeof a);
    snprintf(a.no_antrean, sizeof a.no_antrean, "%c-%03u", kode_poli(poli),
             (unsigned)(*counter + 1) % 10000u);
    snprintf(a.id_pasien, sizeof a.id_pasien, "%s", id_pasien);
    snprintf(a.poli, sizeof a.poli, "%s", nama_poli(poli));
    waktu_sekarang(a.tanggal, a.jam);
    if (!tambah_antrean(q, &a))
        return 0;
    (*counter)++;
    *hasil = a;
    return 1;
}

static void sambung_dilayani(Klinik *k, NodeAntrean *n)
{
    NodeAntrean *p;

    n->next = NULL;
    if (k->dilayani == NULL) {
        k->dilayani = n;
        return;
    }
    for (p = k->dilayani; p->next != NULL; p = p->next)
        ;
    p->next = n;
}

int tambah_dilayani(Klinik *k, const Antrean *a)
{
    NodeAntrean *n = malloc(sizeof *n);

    if (n == NULL)
        return 0;
    n->data = *a;
    sambung_dilayani(k, n);
    return 1;
}

int panggil_antrean(Klinik *k, int poli, Antrean *out)
{
    AntreanPoli *q = antrean_poli(&k->status, poli);
    NodeAntrean *baru;

    if (q == NULL || q->head == NULL)
        return 0;
    baru = malloc(sizeof *baru);        /* alokasi dulu agar data tidak hilang bila gagal */
    if (baru == NULL)
        return -1;
    hapus_antrean(q, &baru->data);            /* keluar dari antrean (FIFO) */
    *out = baru->data;
    sambung_dilayani(k, baru);          /* status: sedang dilayani */
    return 1;
}

const NodeAntrean *cari_dilayani(const Klinik *k, const char *no_antrean)
{
    const NodeAntrean *n;

    for (n = k->dilayani; n != NULL; n = n->next) {
        if (str_sama_ci(n->data.no_antrean, no_antrean))
            return n;
    }
    return NULL;
}

/* ====================== KUNJUNGAN ====================== */

int sisip_kunjungan(Klinik *k, const Kunjungan *kj)
{
    if (k->jml_kunjungan >= k->kap_kunjungan) {
        int kapbaru = k->kap_kunjungan > 0 ? k->kap_kunjungan * 2 : 16;
        Kunjungan *baru = realloc(k->kunjungan, (size_t)kapbaru * sizeof *baru);

        if (baru == NULL)
            return 0;
        k->kunjungan = baru;
        k->kap_kunjungan = kapbaru;
    }
    k->kunjungan[k->jml_kunjungan++] = *kj;
    return 1;
}

int selesaikan_kunjungan(Klinik *k, const char *no_antrean, const char *diagnosis,
                         long biaya, Kunjungan *hasil)
{
    NodeAntrean *n, *prev = NULL;
    Kunjungan kj;
    char jam[6];

    for (n = k->dilayani; n != NULL; prev = n, n = n->next) {
        if (str_sama_ci(n->data.no_antrean, no_antrean))
            break;
    }
    if (n == NULL)
        return 0;

    if (k->status.last_kunjungan_id >= BATAS_COUNTER)
        return -1;
    memset(&kj, 0, sizeof kj);
    snprintf(kj.id_kunjungan, sizeof kj.id_kunjungan, "K%03u",
             (unsigned)(k->status.last_kunjungan_id + 1) % 10000u);
    snprintf(kj.id_pasien, sizeof kj.id_pasien, "%s", n->data.id_pasien);
    snprintf(kj.poli, sizeof kj.poli, "%s", n->data.poli);
    waktu_sekarang(kj.tanggal, jam);
    snprintf(kj.diagnosis, sizeof kj.diagnosis, "%s", diagnosis);
    kj.biaya = biaya;

    if (!sisip_kunjungan(k, &kj))
        return -1;
    k->status.last_kunjungan_id++;

    if (prev == NULL)                   /* lepas node dari list lalu free */
        k->dilayani = n->next;
    else
        prev->next = n->next;
    free(n);

    *hasil = kj;
    return 1;
}

/* ====================== LAPORAN ====================== */

void hitung_laporan(const Klinik *k, const char *tanggal, int jumlah[JML_POLI],
                    long *total, int *jml_total)
{
    int i, p;

    for (i = 0; i < JML_POLI; i++)
        jumlah[i] = 0;
    *total = 0;
    *jml_total = 0;
    for (i = 0; i < k->jml_kunjungan; i++) {
        const Kunjungan *kj = &k->kunjungan[i];

        if (strcmp(kj->tanggal, tanggal) != 0)
            continue;
        p = poli_dari_nama(kj->poli);
        if (p >= 0)
            jumlah[p]++;
        *total += kj->biaya;
        (*jml_total)++;
    }
}
