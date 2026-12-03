/*
 * types.h - Definisi seluruh tipe data Mini Hospital
 * Mata Kuliah : Konsep Pemrograman (Project Based Learning)
 * Isi         : union JenisKelamin, struct Pasien, Antrean, Kunjungan,
 *               node linked list antrean, AntreanPoli, Status, dan Klinik.
 */
#ifndef TYPES_H
#define TYPES_H

/* ---------- Konstanta aplikasi ---------- */
#define FILE_PASIEN     "pasien.txt"
#define FILE_ANTREAN    "antrean.txt"
#define FILE_DILAYANI   "dilayani.txt"   /* pasien berstatus 'sedang dilayani' */
#define FILE_KUNJUNGAN  "kunjungan.txt"
#define FILE_COUNTER    "counter.txt"

#define JML_POLI                3
#define MAX_PERCOBAAN_LOGIN     3
#define MAX_PERCOBAAN_INPUT     3

typedef enum { POLI_UMUM = 0, POLI_GIGI = 1, POLI_ANAK = 2 } Poli;
typedef enum { ROLE_NONE = 0, ROLE_PETUGAS = 1, ROLE_ADMIN = 2 } Role;

/* === UNION & STRUCT PASIEN === */
typedef union {
    char kode;      /* 'L' atau 'P' */
    int  numerik;   /* 0 = L, 1 = P */
} JenisKelamin;

typedef struct {
    char id[10];        /* Format: P001, P002, ... */
    char nama[51];
    int  umur;
    JenisKelamin jk;    /* Gunakan jk.kode saat simpan/tampil */
    char telepon[16];
} Pasien;

/* === STRUCT ANTREAN & LINKED LIST Antrean === */
typedef struct {
    char no_antrean[10];    /* Format: U-001, G-001, A-001 */
    char id_pasien[10];
    char poli[15];          /* Umum, Gigi, Anak */
    char tanggal[11];       /* DD-MM-YYYY */
    char jam[6];            /* HH:MM */
} Antrean;

typedef struct NodeAntrean {
    Antrean data;
    struct NodeAntrean *next;
} NodeAntrean;

typedef struct {
    NodeAntrean *head;      /* DeAntrean di head */
    NodeAntrean *tail;      /* EnAntrean di tail */
} AntreanPoli;

/* === STRUCT REKAM KUNJUNGAN === */
typedef struct {
    char id_kunjungan[10];  /* Format: K001, K002 */
    char id_pasien[10];
    char poli[15];
    char tanggal[11];
    char diagnosis[101];
    long biaya;             /* Nilai Rupiah utuh */
} Kunjungan;

/* === STRUCT STATUS APLIKASI === */
typedef struct {
    AntreanPoli q_umum;
    AntreanPoli q_gigi;
    AntreanPoli q_anak;
    int last_pasien_id;
    int last_kunjungan_id;
    int last_antrean_u;
    int last_antrean_g;
    int last_antrean_a;
} Status;

/*
 * Klinik: pembungkus seluruh data aplikasi. Dibuat di main() (variabel lokal)
 * dan dioper ke semua fungsi lewat pointer, sehingga TIDAK ada variabel global.
 */
typedef struct {
    Status status;

    Pasien *pasien;             /* array dinamis pasien */
    int jml_pasien;
    int kap_pasien;

    Kunjungan *kunjungan;       /* array dinamis rekam kunjungan */
    int jml_kunjungan;
    int kap_kunjungan;

    NodeAntrean *dilayani;      /* linked list pasien 'sedang dilayani' */
} Klinik;

#endif /* TYPES_H */
