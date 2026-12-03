/*
 * storage.h - Persistensi data berbasis file teks dengan pemisah pipe '|'
 */
#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

int load_data(Klinik *k);        /* dipanggil saat startup; membuat file bila belum ada */
int save_data(const Klinik *k);  /* dipanggil saat ada perubahan & saat keluar */

#endif /* STORAGE_H */
