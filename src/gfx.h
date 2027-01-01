#ifndef GFX_H
#define GFX_H

#include <stdint.h>

/* Lekerekített sarkú téglalap kirajzolása 'r' sugarú sarkokkal */
static inline void rajzol_lekerekitett_teglalap(uint32_t *pixelek, int k_szel, int k_mag,
                                                int x0, int y0, int szel, int mag,
                                                int r, uint32_t szin) {
    for (int y = y0; y < y0 + mag; y++) {
        if (y < 0 || y >= k_mag) continue;
        for (int x = x0; x < x0 + szel; x++) {
            if (x < 0 || x >= k_szel) continue;

            int rajzol = 1;
            int dx = 0, dy = 0;

            /* A négy sarok negyedkörének ellenőrzése */
            if (x < x0 + r && y < y0 + r) {
                dx = (x0 + r) - x;
                dy = (y0 + r) - y;
                if (dx * dx + dy * dy > r * r) rajzol = 0;
            } else if (x >= x0 + szel - r && y < y0 + r) {
                dx = x - (x0 + szel - r - 1);
                dy = (y0 + r) - y;
                if (dx * dx + dy * dy > r * r) rajzol = 0;
            } else if (x < x0 + r && y >= y0 + mag - r) {
                dx = (x0 + r) - x;
                dy = y - (y0 + mag - r - 1);
                if (dx * dx + dy * dy > r * r) rajzol = 0;
            } else if (x >= x0 + szel - r && y >= y0 + mag - r) {
                dx = x - (x0 + szel - r - 1);
                dy = y - (y0 + mag - r - 1);
                if (dx * dx + dy * dy > r * r) rajzol = 0;
            }

            if (rajzol) {
                pixelek[y * k_szel + x] = szin;
            }
        }
    }
}

/* Vizuális folyamatjelző csík (progress bar) kirajzolása 0..100% között */
static inline void rajzol_folyamatjelzo(uint32_t *pixelek, int k_szel, int k_mag,
                                        int x0, int y0, int szel, int mag,
                                        int szazalek, uint32_t hatter_szin, uint32_t tolto_szin) {
    if (szazalek < 0) szazalek = 0;
    if (szazalek > 100) szazalek = 100;

    /* Háttérsáv */
    rajzol_lekerekitett_teglalap(pixelek, k_szel, k_mag, x0, y0, szel, mag, mag / 2, hatter_szin);

    /* Kitöltött sáv */
    int kitoltott_szel = (szel * szazalek) / 100;
    if (kitoltott_szel > mag) {
        rajzol_lekerekitett_teglalap(pixelek, k_szel, k_mag, x0, y0, kitoltott_szel, mag, mag / 2, tolto_szin);
    }
}

#endif
