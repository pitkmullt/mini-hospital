/*
 * klinik.h - Logika bisnis: pasien, antrean (linked list FIFO), kunjungan, laporan
 */
#ifndef KLINIK_H
#define KLINIK_H

#include "types.h"

/* ---- Siklus hidup ---- */
void unit_klinik(Klinik *k);
void bebas_klinik(Klinik *k);            /* free() semua node & array */
void sinkron_counter(Klinik *k);         /* pastikan counter >= ID terbesar yang ada */

/* ---- Poli ---- */
const char *nama_poli(int poli);
char kode_poli(int poli);
int  poli_dari_nama(const char *nama);   /* -1 bila tidak dikenal */
AntreanPoli *antrean_poli(Status *s, int poli);
const AntreanPoli *antrean_poli_const(const Status *s, int poli);
int *penghitung_poli(Status *s, int poli);

/* ---- Union JenisKelamin ---- */
void jk_set_kode(JenisKelamin *jk, char kode);
char jk_get_kode(const JenisKelamin *jk);
void jk_set_numerik(JenisKelamin *jk, int numerik);
int  jk_get_numerik(const JenisKelamin *jk);

/* ---- Pasien (CRUD) ---- */
int  sisip_pasien(Klinik *k, const Pasien *p);        /* tanpa membuat ID (dipakai load) */
int  tambah_pasien(Klinik *k, Pasien *p);             /* membuat ID otomatis */
Pasien *cari_pasien_id(const Klinik *k, const char *id);
int  cocok_pasien(const Pasien *p, const char *kata); /* ID/Nama, substring, case-insensitive */
int  hapus_pasien(Klinik *k, const char *id);         /* 1=ok, 0=tidak ada, -1=masih antre/dilayani */

/* ---- Antrean (Singly Linked List dengan head & tail) ---- */
int  tambah_antrean(AntreanPoli *q, const Antrean *a);         /* malloc node baru di tail */
int  hapus_antrean(AntreanPoli *q, Antrean *out);             /* ambil dari head + free node */
int  jumlah_antrean(const AntreanPoli *q);
int  pasien_aktif_di_poli(const Klinik *k, const char *id, int poli); /* poli<0: semua poli */
int  daftar_antrean(Klinik *k, const char *id_pasien, int poli, Antrean *hasil);
int  tambah_dilayani(Klinik *k, const Antrean *a);    /* tambah ke list 'sedang dilayani' */
int  panggil_antrean(Klinik *k, int poli, Antrean *out); /* 1=ok, 0=kosong, -1=gagal memori */
const NodeAntrean *cari_dilayani(const Klinik *k, const char *no_antrean);

/* ---- Kunjungan ---- */
int  sisip_kunjungan(Klinik *k, const Kunjungan *kj); /* tanpa membuat ID (dipakai load) */
int  selesaikan_kunjungan(Klinik *k, const char *no_antrean, const char *diagnosis,
                          long biaya, Kunjungan *hasil); /* 1=ok, 0=tidak ditemukan, -1=gagal memori */

/* ---- Laporan ---- */
void hitung_laporan(const Klinik *k, const char *tanggal, int jumlah[JML_POLI],
                    long *total, int *jml_total);

#endif /* KLINIK_H */
