#ifndef LOCK_H
#define LOCK_H

#include <stdio.h>
#include <time.h>
#include <stdint.h>
#include "font.h"
#include "gfx.h"

/* Képernyőzár felület kirajzolása */
static inline void lock_rajzol(uint32_t *pixelek, int szel, int mag) {
    /* Mély, elegáns éjszakai háttér */
    for (int i = 0; i < szel * mag; i++) {
        pixelek[i] = 0xFF060B14;
    }

    time_t most = time(NULL);
    struct tm *tm_info = localtime(&most);

    char nagy_ora[16];
    snprintf(nagy_ora, sizeof(nagy_ora), "%02d:%02d", tm_info->tm_hour, tm_info->tm_min);

    char mp_es_datum[32];
    snprintf(mp_es_datum, sizeof(mp_es_datum), "%04d.%02d.%02d - %02d MP",
             tm_info->tm_year + 1900, tm_info->tm_mon + 1, tm_info->tm_mday, tm_info->tm_sec);

    /* Hatalmas 5x-ös óra középen fent */
    int ora_szel = 5 * (8 * 5 + 5);
    int ora_x = (szel - ora_szel) / 2;
    if (ora_x < 10) ora_x = 10;
    rajzol_szoveg(pixelek, szel, mag, ora_x, mag / 5, nagy_ora, 0xFF38BDF8, 5);

    /* Dátum és másodperc alatta */
    int datum_x = (szel - 21 * 18) / 2;
    if (datum_x < 10) datum_x = 10;
    rajzol_szoveg(pixelek, szel, mag, datum_x, mag / 5 + 65, mp_es_datum, 0xFF94A3B8, 2);

    /* Felső állapotjelző */
    rajzol_szoveg(pixelek, szel, mag, (szel - 15 * 18) / 2, 30, "KEPERNYO ZAROLVA", 0xFFFBBF24, 2);

    /* Nagy lekerekített FELOLDAS gomb alul */
    int gomb_szel = szel - 80;
    int gomb_mag = 75;
    int gomb_x = 40;
    int gomb_y = mag - 140;

    rajzol_lekerekitett_teglalap(pixelek, szel, mag, gomb_x, gomb_y, gomb_szel, gomb_mag, 20, 0xFF2563EB);
    rajzol_szoveg(pixelek, szel, mag, (szel - 8 * 18) / 2, gomb_y + 28, "FELOLDAS", 0xFFFFFFFF, 2);
}

/* Érintés ellenőrzése a FELOLDAS gombon (1 = feloldva, 0 = marad zárolva) */
static inline int lock_kattintas(int x, int y, int szel, int mag) {
    int gomb_szel = szel - 80;
    int gomb_mag = 75;
    int gomb_x = 40;
    int gomb_y = mag - 140;

    if (x >= gomb_x && x < gomb_x + gomb_szel && y >= gomb_y && y < gomb_y + gomb_mag) {
        return 1;
    }
    return 0;
}

#endif
