/*
 * menu.h - Antarmuka konsol: login, menu Petugas, menu Admin/Dokter
 */
#ifndef MENU_H
#define MENU_H

#include "types.h"

void jalankan_aplikasi(Klinik *k);   /* loop utama: login -> menu sesuai role */

#endif /* MENU_H */
