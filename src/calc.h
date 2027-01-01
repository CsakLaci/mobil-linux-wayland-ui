#ifndef CALC_H
#define CALC_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "font.h"
#include "gfx.h"

struct Szamologep {
    long elso_szam;
    long aktualis_szam;
    char muvelet;     /* 0 = nincs, '+', '-', '*', '/' */
    int uj_bevitel;   /* 1, ha a következő számjegy új számot kezd */
    char kijelzo[32];
};

static inline void calc_frissit_kijelzo(struct Szamologep *c) {
    if (c->muvelet == 0) {
        snprintf(c->kijelzo, sizeof(c->kijelzo), "%ld", c->aktualis_szam);
    } else if (c->uj_bevitel) {
        snprintf(c->kijelzo, sizeof(c->kijelzo), "%ld %c", c->elso_szam, c->muvelet);
    } else {
        snprintf(c->kijelzo, sizeof(c->kijelzo), "%ld %c %ld", c->elso_szam, c->muvelet, c->aktualis_szam);
    }
}

static inline void calc_alaphelyzet(struct Szamologep *c) {
    c->elso_szam = 0;
    c->aktualis_szam = 0;
    c->muvelet = 0;
    c->uj_bevitel = 1;
    calc_frissit_kijelzo(c);
}

static inline void calc_szamol(struct Szamologep *c) {
    if (c->muvelet == '+') c->aktualis_szam = c->elso_szam + c->aktualis_szam;
    else if (c->muvelet == '-') c->aktualis_szam = c->elso_szam - c->aktualis_szam;
    else if (c->muvelet == '*') c->aktualis_szam = c->elso_szam * c->aktualis_szam;
    else if (c->muvelet == '/') {
        if (c->aktualis_szam != 0) c->aktualis_szam = c->elso_szam / c->aktualis_szam;
        else {
            snprintf(c->kijelzo, sizeof(c->kijelzo), "HIBA: 0-VAL");
            c->muvelet = 0;
            c->uj_bevitel = 1;
            return;
        }
    }
    c->muvelet = 0;
    c->uj_bevitel = 1;
    calc_frissit_kijelzo(c);
}

static inline void calc_gombnyomas(struct Szamologep *c, char gomb) {
    if (gomb >= '0' && gomb <= '9') {
        int szamjegy = gomb - '0';
        if (c->uj_bevitel) {
            c->aktualis_szam = szamjegy;
            c->uj_bevitel = 0;
        } else if (c->aktualis_szam < 99999999L) {
            c->aktualis_szam = c->aktualis_szam * 10 + szamjegy;
        }
        calc_frissit_kijelzo(c);
    } else if (gomb == 'C') {
        calc_alaphelyzet(c);
    } else if (gomb == '=') {
        calc_szamol(c);
    } else {
        if (c->muvelet != 0 && !c->uj_bevitel) calc_szamol(c);
        c->elso_szam = c->aktualis_szam;
        c->muvelet = gomb;
        c->uj_bevitel = 1;
        calc_frissit_kijelzo(c);
    }
}

static const char CALC_GOMBOK[4][4] = {
    {'7', '8', '9', '/'},
    {'4', '5', '6', '*'},
    {'1', '2', '3', '-'},
    {'C', '0', '=', '+'}
};

static inline void calc_kattintas(struct Szamologep *c, int x, int y, int szel, int mag, int sav_mag, int dokk_mag) {
    int kijelzo_y = sav_mag + 15;
    int kijelzo_mag = 65;
    int racs_y = kijelzo_y + kijelzo_mag + 15;
    int racs_mag = mag - dokk_mag - racs_y - 15;

    int gomb_szel = (szel - 50) / 4;
    int gomb_mag = (racs_mag - 30) / 4;

    for (int sor = 0; sor < 4; sor++) {
        for (int oszlop = 0; oszlop < 4; oszlop++) {
            int gx = 10 + oszlop * (gomb_szel + 10);
            int gy = racs_y + sor * (gomb_mag + 10);
            if (x >= gx && x < gx + gomb_szel && y >= gy && y < gy + gomb_mag) {
                calc_gombnyomas(c, CALC_GOMBOK[sor][oszlop]);
                return;
            }
        }
    }
}

static inline void calc_rajzol(struct Szamologep *c, uint32_t *pixelek, int szel, int mag, int sav_mag, int dokk_mag) {
    int kijelzo_y = sav_mag + 15;
    int kijelzo_mag = 65;

    rajzol_lekerekitett_teglalap(pixelek, szel, mag, 10, kijelzo_y, szel - 20, kijelzo_mag, 12, 0xFF1E293B);
    rajzol_szoveg(pixelek, szel, mag, 25, kijelzo_y + 20, c->kijelzo, 0xFF38BDF8, 3);

    int racs_y = kijelzo_y + kijelzo_mag + 15;
    int racs_mag = mag - dokk_mag - racs_y - 15;
    int gomb_szel = (szel - 50) / 4;
    int gomb_mag = (racs_mag - 30) / 4;

    for (int sor = 0; sor < 4; sor++) {
        for (int oszlop = 0; oszlop < 4; oszlop++) {
            char jel = CALC_GOMBOK[sor][oszlop];
            int gx = 10 + oszlop * (gomb_szel + 10);
            int gy = racs_y + sor * (gomb_mag + 10);

            uint32_t szin = 0xFF334155;
            if (jel == 'C') szin = 0xFFDC2626;
            else if (jel == '=') szin = 0xFF16A34A;
            else if (oszlop == 3) szin = 0xFFD97706;

            rajzol_lekerekitett_teglalap(pixelek, szel, mag, gx, gy, gomb_szel, gomb_mag, 12, szin);
            char str[2] = {jel, '\0'};
            rajzol_szoveg(pixelek, szel, mag, gx + gomb_szel / 2 - 8, gy + gomb_mag / 2 - 12, str, 0xFFFFFFFF, 3);
        }
    }
}

#endif
