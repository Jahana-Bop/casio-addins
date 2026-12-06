/* Mathe-Darstellung fuer den Rechenweg (nur in main.c einbinden, braucht core.h):
 *   Bruch:      FR_AUF Zaehler FR_STRICH Nenner FR_ZU  -> echter Bruchstrich
 *   Hochzahl:   x^2, x^-1, x^(n-1)                       -> hochgestellt
 *   Wurzel:     sqrt(...)                                -> Wurzelzeichen mit Strich
 * Zeilen werden als Bloecke gemessen und gezeichnet. Passt eine Zeile nicht auf den
 * Bildschirm, wird sie in normale Schreibweise umgewandelt und umgebrochen. */
#pragma once
#include <gint/display.h>
#include <string.h>
#include "core.h"

static int g_fh = 11;            /* Schrifthoehe, setzt das Add-in beim Start */

typedef struct { int w, up, dn; } g_box_t;

static __attribute__((unused)) int g_tw(const char *s, int n)
{
    char t[LINELEN + 1];
    if (n > LINELEN) n = LINELEN;
    memcpy(t, s, n);
    t[n] = 0;
    int w, h;
    dsize(t, NULL, &w, &h);
    return w;
}

/* p zeigt hinter '(' -> passende ')' oder e */
static __attribute__((unused)) const char *g_klammer(const char *p, const char *e)
{
    int d = 1;
    for (; p < e; p++) {
        if (*p == '(') d++;
        else if (*p == ')' && --d == 0) return p;
    }
    return e;
}

/* p zeigt hinter FR_AUF -> *mitte = FR_STRICH, Rueckgabe = FR_ZU (verschachtelt moeglich) */
static __attribute__((unused)) const char *g_bruch_ende(const char *p, const char *e, const char **mitte)
{
    int d = 1;
    *mitte = NULL;
    for (; p < e; p++) {
        if (*p == FR_AUF[0]) d++;
        else if (*p == FR_STRICH[0] && d == 1) *mitte = p;
        else if (*p == FR_ZU[0] && --d == 0) return p;
    }
    return e;
}

static __attribute__((unused)) int g_ist_hoch(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '.'; }

/* Abschnitt [s,e) messen (zeichnen = 0) oder zeichnen; ym = Mittellinie */
static __attribute__((unused)) g_box_t g_satz(const char *s, const char *e, int x, int ym, int col, int zeichnen)
{
    g_box_t b = { 0, g_fh / 2, g_fh - g_fh / 2 };
    const char *p = s;
    while (p < e) {
        g_box_t k;
        if (*p == FR_AUF[0]) {                                     /* Bruch */
            const char *m, *z = g_bruch_ende(p + 1, e, &m);
            if (!m) m = z;
            g_box_t n = g_satz(p + 1, m, 0, 0, col, 0);
            g_box_t d = g_satz(m < z ? m + 1 : z, z, 0, 0, col, 0);
            k.w = (n.w > d.w ? n.w : d.w) + 6;
            k.up = n.up + n.dn + 2;
            k.dn = d.up + d.dn + 2;
            if (zeichnen) {
                g_satz(p + 1, m, x + b.w + (k.w - n.w) / 2, ym - 2 - n.dn, col, 1);
                g_satz(m < z ? m + 1 : z, z, x + b.w + (k.w - d.w) / 2, ym + 2 + d.up, col, 1);
                dline(x + b.w + 1, ym, x + b.w + k.w - 2, ym, col);
            }
            p = z < e ? z + 1 : e;
        } else if (e - p >= 5 && !strncmp(p, "sqrt(", 5)) {        /* Wurzel */
            const char *z = g_klammer(p + 5, e);
            g_box_t i = g_satz(p + 5, z, 0, 0, col, 0);
            k.w = i.w + 9;
            k.up = i.up + 3;
            k.dn = i.dn;
            if (zeichnen) {
                int x0 = x + b.w;
                dline(x0, ym, x0 + 2, ym + k.dn, col);
                dline(x0 + 2, ym + k.dn, x0 + 5, ym - k.up, col);
                dline(x0 + 5, ym - k.up, x0 + k.w - 1, ym - k.up, col);
                g_satz(p + 5, z, x0 + 7, ym, col, 1);
            }
            p = z < e ? z + 1 : e;
        } else if (*p == '^' && p + 1 < e && (p[1] == '(' || p[1] == '-' || g_ist_hoch(p[1]))) {   /* Hochzahl */
            const char *a = p + 1, *z;
            if (*a == '(') { z = g_klammer(a + 1, e); a++; }
            else { z = a; if (*z == '-') z++; while (z < e && g_ist_hoch(*z)) z++; }
            g_box_t i = g_satz(a, z, 0, 0, col, 0);
            int hub = g_fh / 2;
            k.w = i.w + 1;
            k.up = hub + i.up;
            k.dn = i.dn > hub ? i.dn - hub : 0;
            if (zeichnen) g_satz(a, z, x + b.w, ym - hub, col, 1);
            p = (*(p + 1) == '(' && z < e) ? z + 1 : z;
        } else {                                                    /* normaler Text */
            const char *z = p + 1;
            while (z < e && *z != FR_AUF[0] && *z != '^' && !(e - z >= 5 && !strncmp(z, "sqrt(", 5))
                   && *z != FR_STRICH[0] && *z != FR_ZU[0]) z++;
            if (*p == FR_STRICH[0] || *p == FR_ZU[0]) { p++; continue; }
            k.w = g_tw(p, (int)(z - p));
            k.up = g_fh / 2;
            k.dn = g_fh - g_fh / 2;
            if (zeichnen) {
                char t[LINELEN + 1];
                int n = (int)(z - p) > LINELEN ? LINELEN : (int)(z - p);
                memcpy(t, p, n); t[n] = 0;
                dtext(x + b.w, ym - g_fh / 2, col, t);
            }
            p = z;
        }
        b.w += k.w;
        if (k.up > b.up) b.up = k.up;
        if (k.dn > b.dn) b.dn = k.dn;
    }
    return b;
}

static __attribute__((unused)) int g_hat_mathe(const char *s)
{
    return strchr(s, FR_AUF[0]) || strchr(s, '^') || strstr(s, "sqrt(");
}

/* Geladenes Ergebnis pruefen (Datei koennte alt oder beschaedigt sein) */
static __attribute__((unused)) void g_out_pruefen(out_t *o)
{
    if (o->n < 0 || o->n > MAXLINES) o->n = 0;
    for (int i = 0; i < o->n; i++) {
        o->l[i].t[LINELEN - 1] = 0;
        if (o->l[i].kind > L_FORMULA) o->l[i].kind = L_TEXT;
    }
}

/* ---------------- Zeilen fuer den Rechenweg ---------------- */
typedef struct { short li, off, len, h, up; char mathe; } g_row_t;
static char G_LIN[MAXLINES][LINELEN];     /* umgewandelte Zeilen (normale Schreibweise) */

/* Zeilen aufteilen: Mathe-Zeilen als Block, zu breite in normale Schreibweise umbrechen */
static __attribute__((unused)) int g_rows_bauen(const out_t *o, g_row_t *rows, int maxrows, int maxw, int lh)
{
    int n = 0;
    for (int i = 0; i < o->n && n < maxrows; i++) {
        const char *s = o->l[i].t;
        int ind = o->l[i].kind == L_HEAD ? 0 : 6;
        if (g_hat_mathe(s)) {
            g_box_t b = g_satz(s, s + strlen(s), 0, 0, 0, 0);
            if (b.w <= maxw - ind) {
                int h = b.up + b.dn + 3;
                if (h < lh) h = lh;
                rows[n++] = (g_row_t){ (short)i, 0, (short)strlen(s), (short)h, (short)(b.up + (h - b.up - b.dn) / 2), 1 };
                continue;
            }
        }
        linear(s, G_LIN[i], LINELEN);
        const char *t = G_LIN[i];
        int len = (int)strlen(t), pos = 0;
        if (len == 0) { rows[n++] = (g_row_t){ (short)i, 0, 0, (short)lh, 0, 0 }; continue; }
        while (pos < len && n < maxrows) {
            int take = len - pos;
            while (take > 1 && g_tw(t + pos, take) > maxw - ind) take--;
            rows[n++] = (g_row_t){ (short)i, (short)pos, (short)take, (short)lh, 0, 0 };
            pos += take;
        }
    }
    return n;
}

/* Zeilen ab top zeichnen bis ybot. farbe[] und einr[] je Zeilenart (L_TEXT..L_FORMULA).
 * Rueckgabe: Anzahl gezeichneter Zeilen */
static __attribute__((unused)) int g_rows_zeichnen(const out_t *o, const g_row_t *rows, int nrows, int top, int y0, int ybot,
                           const int *farbe, const int *einr)
{
    int y = y0, k = 0;
    for (int r = top; r < nrows; r++) {
        const g_row_t *w = &rows[r];
        if (y + w->h > ybot && k > 0) break;
        const line_t *l = &o->l[w->li];
        int col = farbe[l->kind], x = einr[l->kind];
        if (w->mathe) {
            g_satz(l->t, l->t + strlen(l->t), x, y + w->up, col, 1);
        } else {
            char t[LINELEN + 1];
            memcpy(t, G_LIN[w->li] + w->off, w->len);
            t[w->len] = 0;
            dtext(x, y + (w->h - g_fh) / 2, col, t);
            if (l->kind == L_HEAD && w->off == 0) drect(x, y + g_fh + 1, x + g_tw(t, w->len), y + g_fh + 1, col);
        }
        y += w->h;
        k++;
    }
    return k;
}
