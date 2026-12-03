/*
 * main.c - Titik masuk program Mini Hospital
 * main() hanya menyiapkan data, memuat file, lalu menjalankan loop menu.
 * Seluruh data disimpan di variabel lokal 'klinik' (tanpa variabel global).
 */
#include <stdio.h>

#include "types.h"
#include "klinik.h"
#include "storage.h"
#include "menu.h"

int main(void)
{
    Klinik klinik;

    unit_klinik(&klinik);
    if (!load_data(&klinik)) {
        bebas_klinik(&klinik);
        return 1;
    }
    jalankan_aplikasi(&klinik);
    save_data(&klinik);
    bebas_klinik(&klinik);
    return 0;
}
