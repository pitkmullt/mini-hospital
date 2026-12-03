/*
 * utility.h - Fungsi bantu: input aman, validasi, string, waktu, format Rupiah
 */
#ifndef UTILITY_H
#define UTILITY_H

#include <stddef.h>

#define INPUT_EOF (-9999)   /* dikembalikan baca_menu() bila input habis */

/* Validator: kembalikan 1 bila valid, 0 bila tidak (isi *pesan dengan alasan) */
typedef int (*Validator)(const char *input, const char **pesan);

/* ---- Input aman (F09, F15) ---- */
int  baca_baris(char *buf, size_t n);   /* 1=ok, 0=EOF, -1=terlalu panjang (sisa buffer dibuang) */
void trim(char *s);
int  baca_menu(const char *prompt, int min, int max);
int  minta_input(const char *prompt, char *out, size_t n, Validator v, int boleh_kosong);
int  konfirmasi(const char *pesan);     /* Y/T -> 1 bila Y */

/* ---- Validator ---- */
int val_nama(const char *s, const char **pesan);
int val_umur(const char *s, const char **pesan);
int val_jk(const char *s, const char **pesan);
int val_telepon(const char *s, const char **pesan);
int val_diagnosis(const char *s, const char **pesan);
int val_biaya(const char *s, const char **pesan);
int val_tanggal(const char *s, const char **pesan);
int val_kata_kunci(const char *s, const char **pesan);
int val_no_antrean(const char *s, const char **pesan);

/* ---- String ---- */
int parse_long(const char *s, long *out);
int salin_str(char *dst, size_t n, const char *src);  /* 1=ok, 0=terlalu panjang */
int str_sama_ci(const char *a, const char *b);
int str_mengandung_ci(const char *teks, const char *kata);

/* ---- Waktu & format ---- */
void waktu_sekarang(char *tanggal, char *jam);        /* tanggal[11], jam[6] */
void format_rupiah(long nilai, char *buf, size_t n);

#endif /* UTILITY_H */
