/* SCHALT - Schaltungsrechner fuer den Casio fx-CG50
 * Schaltung auf einem Punkteraster zeichnen, dann mit Rechenweg loesen
 * (Maschensatz, Teiler, Ersatzquelle, Unbekannte, Tabelle, 2 Messungen).
 * Rechnungen in score.c (am PC testbar), Zahlen/Ausgabe aus ETLF1 und MESSAB. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "score.h"
#include "geraet.h"     /* ../common: Tasten (MENU, Aus), Gedaechtnis, Datei */
#include "mathe.h"      /* ../common: Brueche im Rechenweg */

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(4, 6, 16)
#define COL_HEAD   C_RGB(4, 6, 16)
#define COL_RES    C_RGB(22, 3, 3)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(2, 9, 22)
#define COL_HL     C_RGB(25, 26, 31)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_FON    C_RGB(30, 23, 0)
#define COL_GRID   C_RGB(27, 28, 29)
#define COL_DOT    C_RGB(20, 21, 24)
#define COL_WIRE   C_BLACK
#define COL_COMP   C_RGB(2, 8, 19)
#define COL_CUR    C_RGB(28, 2, 3)
#define COL_PEN    C_RGB(28, 15, 0)
#define COL_PFEIL  C_RGB(1, 17, 6)
#define COL_MASCHE C_RGB(26, 11, 1)
#define COL_X      C_RGB(27, 3, 3)
#define COL_VORG   C_RGB(26, 13, 0)

static const int KURVE[3] = { C_RGB(26, 4, 2), C_RGB(2, 8, 28), C_RGB(2, 18, 4) };

static int LH = 14, FH = 11;
static int GX0 = 18, GY0 = 36;
#define SP 24
static out_t OUT;
static int CX = 4, CY = 6, STIFT = 0;
static char MSG[64];
static int MSGON = 0;

static void meldung(const char *s) { MSG[0] = 0; strncat(MSG, s, sizeof MSG - 1); MSGON = 1; }
static int px_(int i) { return GX0 + i * SP; }
static int py_(int j) { return GY0 + j * SP; }

static void title(const char *t, const char *rechts)
{
    drect(0, 0, DWIDTH - 1, LH + 3, COL_BAR);
    dtext(5, 2 + (LH - FH) / 2, C_WHITE, t);
    if (rechts) dtext_opt(DWIDTH - 5, 2 + (LH - FH) / 2, C_WHITE, C_NONE, DTEXT_RIGHT, DTEXT_TOP, rechts, -1);
}
static void fkey_c(int i, const char *label, int an)
{
    if (!label || !label[0]) return;
    int y = DHEIGHT - LH - 4, x0 = i * 66;
    drect(x0 + 1, y, x0 + 64, DHEIGHT - 1, an ? COL_FON : COL_FKEY);
    dtext_opt(x0 + 33, y + 2, an ? C_BLACK : C_WHITE, C_NONE, DTEXT_CENTER, DTEXT_TOP, label, -1);
}
static void fkey(int i, const char *label) { fkey_c(i, label, 0); }
static void fleiste(const char *const *l, int an) { for (int i = 0; i < 6; i++) fkey_c(i, l[i], i == an); }
static void infozeile(const char *s, int col)
{
    int y = DHEIGHT - 2 * LH - 5;
    drect(0, y - 2, DWIDTH - 1, y + LH - 3, C_RGB(30, 30, 31));
    dtext(4, y, col, s);
}
static const char *dcac(void)
{
    static char t[24];
    if (!SC.ac) return "DC";
    char z[16];
    gfmt(SC.f, z, 0);
    strcpy(t, "AC "); strcat(t, z); strcat(t, " Hz");
    return t;
}

static int keydigit(int key)
{
    switch (key) {
    case KEY_0: return 0; case KEY_1: return 1; case KEY_2: return 2; case KEY_3: return 3;
    case KEY_4: return 4; case KEY_5: return 5; case KEY_6: return 6; case KEY_7: return 7;
    case KEY_8: return 8; case KEY_9: return 9;
    }
    return -1;
}

/* ---------------- Zeichnen der Bauteile ---------------- */
static const signed char CO24[24] = { 100, 97, 87, 71, 50, 26, 0, -26, -50, -71, -87, -97, -100, -97, -87, -71, -50, -26, 0, 26, 50, 71, 87, 97 };
#define SI24(i) CO24[((i) + 18) % 24]

static void kreis(int x, int y, int r, int col)
{
    for (int i = 0; i < 24; i++) {
        int j = (i + 1) % 24;
        dline(x + CO24[i] * r / 100, y + SI24(i) * r / 100, x + CO24[j] * r / 100, y + SI24(j) * r / 100, col);
    }
}
static void dreieck(int x1, int y1, int x2, int y2, int x3, int y3, int col)   /* gefuellt (klein) */
{
    for (int t = 0; t <= 12; t++) {
        int bx = x2 + (x3 - x2) * t / 12, by = y2 + (y3 - y2) * t / 12;
        dline(x1, y1, bx, by, col);
    }
}

typedef struct { int mx, my, ux, uy, qx, qy; } achse_t;
static int AX(const achse_t *a, int u, int v) { return a->mx + a->ux * u + a->qx * v; }
static int AY(const achse_t *a, int u, int v) { return a->my + a->uy * u + a->qy * v; }
static void seg(const achse_t *a, int u1, int v1, int u2, int v2, int col) { dline(AX(a, u1, v1), AY(a, u1, v1), AX(a, u2, v2), AY(a, u2, v2), col); }
static void box(const achse_t *a, int u1, int u2, int h, int col, int fill)
{
    if (fill) for (int v = -h; v <= h; v++) seg(a, u1, v, u2, v, col);
    seg(a, u1, -h, u2, -h, col); seg(a, u1, h, u2, h, col); seg(a, u1, -h, u1, h, col); seg(a, u2, -h, u2, h, col);
}

/* Bauteil t zwischen (ax,ay) und (bx,by), Laenge SP */
static void bauteil(int t, int dir, int part, int ax, int ay, int bx, int by, int col, const char *lab, int lcol)
{
    achse_t a;
    a.mx = (ax + bx) / 2; a.my = (ay + by) / 2;
    a.ux = (bx - ax) / SP; a.uy = (by - ay) / SP;
    if (a.ux == 0 && a.uy == 0) { a.ux = 1; }
    a.qx = -a.uy; a.qy = a.ux;
    int d = dir < 0 ? -1 : 1, hor = a.ux != 0, h = (bx - ax + by - ay) / 2;
    if (h < 0) h = -h;
    switch (t) {
    case T_W: dline(ax, ay, bx, by, col); break;
    case T_R: seg(&a, -h, 0, -7, 0, col); seg(&a, 7, 0, h, 0, col); box(&a, -7, 7, 3, col, 0); break;
    case T_L: seg(&a, -h, 0, -7, 0, col); seg(&a, 7, 0, h, 0, col); box(&a, -7, 7, 3, col, 1); break;
    case T_C: seg(&a, -h, 0, -2, 0, col); seg(&a, 2, 0, h, 0, col); seg(&a, -2, -6, -2, 6, col); seg(&a, 2, -6, 2, 6, col); break;
    case T_D:
        seg(&a, -h, 0, -4, 0, col); seg(&a, 4, 0, h, 0, col);
        dreieck(AX(&a, 4 * d, 0), AY(&a, 4 * d, 0), AX(&a, -4 * d, -5), AY(&a, -4 * d, -5), AX(&a, -4 * d, 5), AY(&a, -4 * d, 5), col);
        seg(&a, 4 * d, -5, 4 * d, 5, col);
        break;
    case T_U:
        seg(&a, -h, 0, h, 0, col); kreis(a.mx, a.my, 7, col);
        { int x = AX(&a, 10 * d, 7), y = AY(&a, 10 * d, 7); dline(x - 2, y, x + 2, y, col); dline(x, y - 2, x, y + 2, col); }
        break;
    case T_I:
        seg(&a, -h, 0, -7, 0, col); seg(&a, 7, 0, h, 0, col); kreis(a.mx, a.my, 7, col); seg(&a, 0, -7, 0, 7, col);
        dreieck(AX(&a, 11 * d, 0), AY(&a, 11 * d, 0), AX(&a, 8 * d, -2), AY(&a, 8 * d, -2), AX(&a, 8 * d, 2), AY(&a, 8 * d, 2), col);
        break;
    case T_P:
        if (!part) { seg(&a, -h, 0, -6, 0, col); seg(&a, -6, -3, h, -3, col); seg(&a, -6, 3, h, 3, col); seg(&a, -6, -3, -6, 3, col);
            dreieck(AX(&a, h, -4), AY(&a, h, -4), AX(&a, h - 2, -7), AY(&a, h - 2, -7), AX(&a, h + 2, -7), AY(&a, h + 2, -7), col);
            seg(&a, h, -11, h, -5, col); }
        else { seg(&a, 6, 0, h, 0, col); seg(&a, -h, -3, 6, -3, col); seg(&a, -h, 3, 6, 3, col); seg(&a, 6, -3, 6, 3, col); }
        break;
    }
    if (lab && lab[0]) {
        if (hor) dtext_opt(a.mx, a.my - 5, lcol, C_NONE, DTEXT_CENTER, DTEXT_BOTTOM, lab, -1);
        else dtext_opt(a.mx + 9, a.my, lcol, C_NONE, DTEXT_LEFT, DTEXT_MIDDLE, lab, -1);
    }
}

static void kante_xy(int k, int *ax, int *ay, int *bx, int *by)
{
    int a, b;
    sc_enden(k, &a, &b);
    *ax = px_(a % SC_COLS); *ay = py_(a / SC_COLS); *bx = px_(b % SC_COLS); *by = py_(b / SC_COLS);
}

static int cursor_kante(void)
{
    if (CX % 2 == 1 && CY % 2 == 0) return sc_kante_h((CX - 1) / 2, CY / 2);
    if (CX % 2 == 0 && CY % 2 == 1) return sc_kante_v(CX / 2, (CY - 1) / 2);
    return -1;
}
static int cursor_punkt(void) { return (CX % 2 == 0 && CY % 2 == 0) ? (CY / 2) * SC_COLS + CX / 2 : -1; }

/* Bild-Optionen */
enum { B_CURSOR = 1, B_PFEILE = 2, B_MASCHEN = 4 };

static void pfeile(void)
{
    for (int k = 0; k < SC_NE; k++) {
        if (SC.e[k].t <= T_W) continue;
        cx_t I = RES.I[k];
        if (I.re * I.re + I.im * I.im < 1e-24) continue;
        int s = SC.ac ? 1 : (I.re > 0 ? 1 : -1), ax, ay, bx, by;
        kante_xy(k, &ax, &ay, &bx, &by);
        achse_t a = { (ax + bx) / 2, (ay + by) / 2, (bx - ax) / SP, (by - ay) / SP, 0, 0 };
        a.qx = -a.uy; a.qy = a.ux;
        seg(&a, -5 * s, 12, 5 * s, 12, COL_PFEIL);
        dreieck(AX(&a, 5 * s, 12), AY(&a, 5 * s, 12), AX(&a, 2 * s, 9), AY(&a, 2 * s, 9), AX(&a, 2 * s, 15), AY(&a, 2 * s, 15), COL_PFEIL);
    }
}
static int belegt(int c)
{
    int i = c % SC_NCX, j = c / SC_NCX, k4[4] = { sc_kante_h(i, j), sc_kante_h(i, j + 1), sc_kante_v(i, j), sc_kante_v(i + 1, j) }, n = 0;
    for (int t = 0; t < 4; t++) if (SC.e[k4[t]].t > T_W) n++;
    return n;
}
static void maschen(void)
{
    for (int m = 0; m < RES.M; m++) {
        int cnt = 0;
        long sx = 0, sy = 0;
        for (int c = 0; c < SC_NC; c++) if (RES.reg[c] == m) { sx += c % SC_NCX; sy += c / SC_NCX; cnt++; }
        if (!cnt) continue;
        int best = -1;
        long bd = 0;
        for (int c = 0; c < SC_NC; c++) if (RES.reg[c] == m) {
            long dx = (c % SC_NCX) * cnt - sx, dy = (c / SC_NCX) * cnt - sy;
            long d = dx * dx + dy * dy + (long)cnt * cnt * 3 * belegt(c) / 2;
            if (best < 0 || d < bd) { bd = d; best = c; }
        }
        int x = px_(best % SC_NCX) + SP / 2, y = py_(best / SC_NCX) + SP / 2;
        for (int i = 20; i < 20 + 18; i++) {     /* Bogen im Uhrzeigersinn */
            int p = i % 24, q = (i + 1) % 24;
            dline(x + CO24[p] * 8 / 100, y + SI24(p) * 8 / 100, x + CO24[q] * 8 / 100, y + SI24(q) * 8 / 100, COL_MASCHE);
        }
        int e = (20 + 18) % 24, ex = x + CO24[e] * 8 / 100, ey = y + SI24(e) * 8 / 100;
        int tx = -SI24(e), ty = CO24[e];
        dreieck(ex + tx * 4 / 100, ey + ty * 4 / 100, ex + CO24[e] * 3 / 100, ey + SI24(e) * 3 / 100, ex - CO24[e] * 3 / 100, ey - SI24(e) * 3 / 100, COL_MASCHE);
        char t[8];
        if (m < 20) { static const char *R[20] = { "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII", "XIII", "XIV", "XV", "XVI", "XVII", "XVIII", "XIX", "XX" }; strcpy(t, R[m]); }
        else strcpy(t, "M");
        dtext_opt(x, y, COL_MASCHE, C_NONE, DTEXT_CENTER, DTEXT_MIDDLE, t, -1);
    }
}

static void schaltung(int opt, int hi, int A, int B)
{
    drect(0, LH + 4, DWIDTH - 1, DHEIGHT - 2 * LH - 8, C_WHITE);
    for (int i = 0; i < SC_COLS; i++) for (int j = 0; j < SC_ROWS; j++) dpixel(px_(i), py_(j), COL_DOT);
    if (opt & B_MASCHEN) maschen();
    char grad[SC_NN];
    memset(grad, 0, sizeof grad);
    for (int k = 0; k < SC_NE; k++) {
        const sel_t *e = &SC.e[k];
        if (e->t == T_LEER) continue;
        int a, b, ax, ay, bx, by;
        sc_enden(k, &a, &b); grad[a]++; grad[b]++;
        kante_xy(k, &ax, &ay, &bx, &by);
        int col = k == hi ? COL_CUR : e->t == T_W ? COL_WIRE : COL_COMP, lcol = col;
        if (k == SC.last && k != hi) col = lcol = COL_RES;
        char lab[24] = "", t[16];
        if (e->t > T_W && !(e->t == T_P && e->part)) {
            if (e->t == T_P) sc_name_basis(&SC, k, lab); else sc_name(&SC, k, lab);
            if (e->x) { strcat(lab, e->x == 2 ? " k=?" : "=?"); lcol = COL_X; }
        }
        if (e->gq) {
            if (!lab[0]) sc_name(&SC, k, lab);
            char q[3] = { ' ', (char)e->gq, 0 };
            strcat(lab, q); strcat(lab, "=");
            efmt(e->gv, e->gq == 'U' ? "V" : e->gq == 'I' ? "A" : "W", t);
            char *sp = strchr(t, ' ');
            if (sp) memmove(sp, sp + 1, strlen(sp));
            strcat(lab, t);
            lcol = COL_VORG;
        }
        bauteil(e->t, e->dir, e->part, ax, ay, bx, by, col, lab, lcol);
    }
    for (int p = 0; p < SC_NN; p++) if (grad[p] >= 3) drect(px_(p % SC_COLS) - 1, py_(p / SC_COLS) - 1, px_(p % SC_COLS) + 1, py_(p / SC_COLS) + 1, COL_WIRE);
    if (SC.gnd >= 0) {
        int x = px_(SC.gnd % SC_COLS), y = py_(SC.gnd / SC_COLS);
        dline(x, y, x, y + 4, COL_WIRE); dline(x - 5, y + 4, x + 5, y + 4, COL_WIRE); dline(x - 3, y + 6, x + 3, y + 6, COL_WIRE); dline(x - 1, y + 8, x + 1, y + 8, COL_WIRE);
    }
    int kl[2] = { A >= -1 ? A : SC.kla, B >= -1 ? B : SC.klb };
    if (A == -2) { kl[0] = SC.kla; kl[1] = SC.klb; }
    for (int t = 0; t < 2; t++) {
        if (kl[t] < 0) continue;
        int x = px_(kl[t] % SC_COLS), y = py_(kl[t] / SC_COLS);
        drect(x - 2, y - 2, x + 2, y + 2, C_WHITE); kreis(x, y, 3, COL_WIRE);
        dtext(x + 4, y - FH - 1, COL_CUR, t ? "B" : "A");
    }
    if (opt & B_PFEILE) pfeile();
    if (opt & B_CURSOR) {
        int c = STIFT ? COL_PEN : COL_CUR, x1, y1, x2, y2;
        if (CX % 2 == 0 && CY % 2 == 0) { x1 = px_(CX / 2) - 4; y1 = py_(CY / 2) - 4; x2 = x1 + 8; y2 = y1 + 8; }
        else if (CX % 2 == 1) { x1 = px_((CX - 1) / 2) + 4; x2 = x1 + SP - 8; y1 = py_(CY / 2) - 8; y2 = y1 + 16; }
        else { x1 = px_(CX / 2) - 8; x2 = x1 + 16; y1 = py_((CY - 1) / 2) + 4; y2 = y1 + SP - 8; }
        dline(x1, y1, x2, y1, c); dline(x1, y2, x2, y2, c); dline(x1, y1, x1, y2, c); dline(x2, y1, x2, y2, c);
        if (STIFT) { dline(x1 + 1, y1 + 1, x2 - 1, y1 + 1, c); dline(x1 + 1, y2 - 1, x2 - 1, y2 - 1, c); }
    }
}

static void bewege(int key)
{
    int dx = key == KEY_LEFT ? -1 : key == KEY_RIGHT ? 1 : 0, dy = key == KEY_UP ? -1 : key == KEY_DOWN ? 1 : 0;
    if (dx) { int st = CY % 2 ? 2 : 1, n = CX + dx * st; if (n < 0 || n > 2 * (SC_COLS - 1)) return; CX = n; }
    if (dy) { int st = CX % 2 ? 2 : 1, n = CY + dy * st; if (n < 0 || n > 2 * (SC_ROWS - 1)) return; CY = n; }
    if (STIFT) {
        int k = cursor_kante();
        if (k >= 0 && SC.e[k].t == T_LEER && ((dx && k < SC_NH) || (dy && k >= SC_NH))) sc_setze(&SC, k, T_W);
    }
}

/* ---------------- Eingabe eines Wertes ---------------- */
static void kompakt(double v, char *b)
{
    static const double F[8] = { 1e9, 1e6, 1e3, 1, 1e-3, 1e-6, 1e-9, 1e-12 };
    static const char *P[8] = { "G", "M", "k", "", "m", "u", "n", "p" };
    double a = v < 0 ? -v : v;
    int i = 3;
    if (a > 0) for (i = 0; i < 7; i++) if (a >= F[i] * 0.999995) break;
    gfmt(v / F[i], b, 0);
    strcat(b, P[i]);
}
/* Rueckgabe 1 = Wert in *w */
static int eingabe(const char *ttl, const char *lab, const char *einheit, double *w, int vorbelegt)
{
    char buf[24] = "";
    int pos, frisch = 1;
    const char *err = NULL;
    if (vorbelegt) kompakt(*w, buf);
    pos = (int)strlen(buf);
    for (;;) {
        int x0 = 20, y0 = 52, x1 = DWIDTH - 21, y1 = y0 + 4 * LH + 10;
        drect(x0, y0, x1, y1, C_WHITE);
        dline(x0, y0, x1, y0, COL_BAR); dline(x0, y1, x1, y1, COL_BAR); dline(x0, y0, x0, y1, COL_BAR); dline(x1, y0, x1, y1, COL_BAR);
        drect(x0, y0, x1, y0 + LH, COL_BAR);
        dtext(x0 + 5, y0 + 2, C_WHITE, ttl);
        char t[64];
        strcpy(t, lab); strcat(t, " = ");
        int yy = y0 + LH + 6, wl, hl;
        dsize(t, NULL, &wl, &hl);
        dtext(x0 + 8, yy, C_BLACK, t);
        dtext(x0 + 8 + wl, yy, C_BLACK, buf);
        int cx = x0 + 8 + wl + g_cursor_x(buf, pos);
        drect(cx, yy - 1, cx + 1, yy + FH, C_BLACK);
        dtext(x0 + 8 + wl + g_cursor_x(buf, (int)strlen(buf)) + 8, yy, COL_INFO, einheit);
        dtext(x0 + 8, yy + LH + 2, COL_INFO, "Vorsatz: F1 k  F2 M  F3 m  F4 u  F5 n  F6 p");
        dtext(x0 + 8, yy + 2 * LH + 2, err ? COL_RES : COL_INFO, err ? err : "EXE uebernehmen   EXIT abbrechen");
        static const char *const PF[6] = { "k", "M", "m", "u", "n", "p" };
        fleiste(PF, -1);
        dupdate();
        key_event_t e = taste();
        if (!e.key) continue;
        err = NULL;
        int d = keydigit(e.key);
        const char *ins = NULL;
        if (d >= 0) { static char z[2]; z[0] = (char)('0' + d); z[1] = 0; ins = z; }
        else if (e.key == KEY_DOT) ins = ".";
        else if (e.key == KEY_EXP) ins = "E";
        else if (e.key == KEY_NEG || e.key == KEY_MINUS) ins = "-";
        if (ins) { if (frisch) { buf[0] = 0; pos = 0; } frisch = 0; g_einfuegen(buf, sizeof buf, &pos, ins); continue; }
        if (e.key >= KEY_F1 && e.key <= KEY_F6) {
            int l = (int)strlen(buf);
            if (l && pos == l && strchr("kMmunpcG", buf[l - 1])) { buf[--l] = 0; pos = l; }
            g_einfuegen(buf, sizeof buf, &pos, PF[e.key - KEY_F1]);
            frisch = 0;
            continue;
        }
        if (g_feld_taste(buf, &pos, e.key)) { frisch = 0; continue; }
        if (e.key == KEY_EXIT) return 0;
        if (e.key == KEY_EXE) {
            double v;
            if (!buf[0] || e_wert(buf, &v, NULL)) { err = "Zahl pruefen, z.B. 4.7k oder 100u"; continue; }
            *w = v;
            return 1;
        }
    }
}

static int frage(const char *q)
{
    for (;;) {
        int x0 = 60, y0 = 78, x1 = DWIDTH - 61, y1 = y0 + 2 * LH + 14;
        drect(x0, y0, x1, y1, C_WHITE);
        dline(x0, y0, x1, y0, COL_BAR); dline(x0, y1, x1, y1, COL_BAR); dline(x0, y0, x0, y1, COL_BAR); dline(x1, y0, x1, y1, COL_BAR);
        dtext_opt(DWIDTH / 2, y0 + 6, C_BLACK, C_NONE, DTEXT_CENTER, DTEXT_TOP, q, -1);
        dtext_opt(DWIDTH / 2, y0 + 8 + LH, COL_INFO, C_NONE, DTEXT_CENTER, DTEXT_TOP, "EXE = Ja    EXIT = Nein", -1);
        dupdate();
        key_event_t e = taste();
        if (e.key == KEY_EXE || e.key == KEY_F1) return 1;
        if (e.key == KEY_EXIT || e.key == KEY_F6) return 0;
    }
}

/* ---------------- Grafik, Ersatzschaltbild ---------------- */
static double schritt(double r)
{
    double s = r / 5, p = 1;
    if (s <= 0) return 1;
    while (p * 10 <= s) p *= 10;
    while (p > s) p /= 10;
    if (s / p >= 5) return 5 * p;
    if (s / p >= 2) return 2 * p;
    return p;
}
static void grafik(void)
{
    egraf_t *g = &GRAF;
    double xmin = g->x[0], xmax = g->x[g->np - 1], ymin = 0, ymax = 0;
    for (int i = 0; i < g->np; i++) { if (g->x[i] < xmin) xmin = g->x[i]; if (g->x[i] > xmax) xmax = g->x[i]; }
    for (int k = 0; k < g->nk; k++) for (int i = 0; i < g->np; i++) { if (g->y[k][i] > ymax) ymax = g->y[k][i]; if (g->y[k][i] < ymin) ymin = g->y[k][i]; }
    if (g->apx >= 0 && g->apy > ymax) ymax = g->apy;
    if (ymax <= ymin) ymax = ymin + 1;
    double r = ymax - ymin;
    ymax += r * 0.1;
    if (ymin < 0) ymin -= r * 0.1;
    if (xmax <= xmin) xmax = xmin + 1;
    int gx0 = 44, gx1 = DWIDTH - 8, gy0 = LH + 10, gy1 = DHEIGHT - LH - 22;
    #define GX(x) (gx0 + (int)(((x) - xmin) / (xmax - xmin) * (gx1 - gx0)))
    #define GY(y) (gy1 - (int)(((y) - ymin) / (ymax - ymin) * (gy1 - gy0)))
    dclear(C_WHITE);
    title(g->titel, NULL);
    char t[24];
    double sx = schritt(xmax - xmin), sy = schritt(ymax - ymin);
    for (double v = (double)(long long)(ymin / sy) * sy; v <= ymax; v += sy) {
        if (v < ymin) continue;
        int p = GY(v);
        dline(gx0, p, gx1, p, COL_GRID);
        gfmt(v, t, 0);
        dtext_opt(gx0 - 2, p - FH / 2, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, t, -1);
    }
    for (double v = (double)(long long)(xmin / sx) * sx; v <= xmax + sx / 1000; v += sx) {
        if (v < xmin - sx / 1000) continue;
        int p = GX(v);
        dline(p, gy0, p, gy1, COL_GRID);
        gfmt(v, t, 0);
        dtext_opt(p, gy1 + 3, COL_INFO, C_NONE, DTEXT_CENTER, DTEXT_TOP, t, -1);
    }
    dline(gx0, gy1, gx1, gy1, C_BLACK);
    dline(gx0, gy0, gx0, gy1, C_BLACK);
    for (int k = 0; k < g->nk; k++) {
        int lx = -1, ly = -1;
        for (int i = 0; i < g->np; i++) {
            int x = GX(g->x[i]), y = GY(g->y[k][i]);
            if (lx >= 0) { dline(lx, ly, x, y, KURVE[k]); dline(lx, ly + 1, x, y + 1, KURVE[k]); }
            lx = x; ly = y;
        }
        if (g->kname[k][0]) dtext_opt(gx1, gy0 + k * (FH + 2), KURVE[k], C_NONE, DTEXT_RIGHT, DTEXT_TOP, g->kname[k], -1);
    }
    if (g->apx >= 0) { int x = GX(g->apx), y = GY(g->apy); drect(x - 3, y - 3, x + 3, y + 3, C_BLACK); dtext(x + 5, y + 4, C_BLACK, "M1"); }
    if (g->apx2 >= 0) { int x = GX(g->apx2), y = GY(g->apy2); drect(x - 3, y - 3, x + 3, y + 3, C_BLACK); dtext(x + 5, y + 4, C_BLACK, "M2"); }
    #undef GX
    #undef GY
    dtext(gx0 + 4, gy0, COL_INFO, g->yname);
    dtext_opt(gx1, DHEIGHT - LH - 2, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, g->xname, -1);
    fkey(5, "ZURUECK");
    dupdate();
    for (;;) { key_event_t e = taste(); if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return; }
}

static void esb_zeile(int x, int y, int col, const char *a, cx_t z, const char *e, int polar)
{
    char t[64];
    strcpy(t, a); sc_cfmt(z, e, polar, t + strlen(t)); dtext(x, y, col, t);
}
/* Ersatzschaltbild: F1 Spannungsquelle, F2 Stromquelle, jeweils mit Last und Formeln */
static void esb_bild(void)
{
    cx_t U0 = { ESB.U0r, ESB.U0i }, Ri = { ESB.Rir, ESB.Rii }, IK = { ESB.IKr, ESB.IKi };
    cx_t RL = { ESB.RL, 0 }, IL = { ESB.IL, 0 }, UL = { ESB.UL, 0 };
    int art = 0;
    for (;;) {
        dclear(C_WHITE);
        title(art ? "Ersatzstromquelle" : "Ersatzspannungsquelle", dcac());
        int t_ = LH + 22, b_ = t_ + 66, X = 40;
        if (!art) {
            dline(X, t_, X, t_ + 21, COL_WIRE); bauteil(T_U, -1, 0, X, t_ + 21, X, t_ + 45, COL_COMP, "U0", COL_COMP); dline(X, t_ + 45, X, b_, COL_WIRE);
            dline(X, t_, X + 30, t_, COL_WIRE); bauteil(T_R, 1, 0, X + 30, t_, X + 54, t_, COL_COMP, "Ri", COL_COMP); dline(X + 54, t_, X + 110, t_, COL_WIRE);
        } else {
            dline(X, t_, X, t_ + 21, COL_WIRE); bauteil(T_I, -1, 0, X, t_ + 21, X, t_ + 45, COL_COMP, "IK", COL_COMP); dline(X, t_ + 45, X, b_, COL_WIRE);
            dline(X + 45, t_, X + 45, t_ + 21, COL_WIRE); bauteil(T_R, 1, 0, X + 45, t_ + 21, X + 45, t_ + 45, COL_COMP, "Ri", COL_COMP); dline(X + 45, t_ + 45, X + 45, b_, COL_WIRE);
            dline(X, t_, X + 110, t_, COL_WIRE);
            drect(X + 44, t_ - 1, X + 46, t_ + 1, COL_WIRE); drect(X + 44, b_ - 1, X + 46, b_ + 1, COL_WIRE);
        }
        dline(X, b_, X + 110, b_, COL_WIRE);
        kreis(X + 80, t_, 3, COL_WIRE); kreis(X + 80, b_, 3, COL_WIRE);
        dtext(X + 72, t_ + 5, COL_CUR, "A"); dtext(X + 72, b_ - FH - 4, COL_CUR, "B");
        if (ESB.hatRL) {
            dline(X + 110, t_, X + 110, t_ + 21, COL_WIRE); bauteil(T_R, 1, 0, X + 110, t_ + 21, X + 110, t_ + 45, COL_RES, "RL", COL_RES); dline(X + 110, t_ + 45, X + 110, b_, COL_WIRE);
            drect(X + 109, t_ - 1, X + 111, t_ + 1, COL_WIRE);
        }
        int x2 = 190, y = t_ - 6;
        if (!art) {
            esb_zeile(x2, y, C_BLACK, "U0 = ", U0, "V", 1); y += LH;
            esb_zeile(x2, y, C_BLACK, "Ri = ", Ri, "Ohm", 0); y += LH;
            esb_zeile(x2, y, COL_INFO, "(IK = U0/Ri = ", IK, "A)", 1); y += LH + 4;
        } else {
            esb_zeile(x2, y, C_BLACK, "IK = ", IK, "A", 1); y += LH;
            esb_zeile(x2, y, C_BLACK, "Ri = ", Ri, "Ohm", 0); y += LH;
            esb_zeile(x2, y, COL_INFO, "(U0 = IK*Ri = ", U0, "V)", 1); y += LH + 4;
        }
        if (ESB.hatRL) {
            esb_zeile(x2, y, COL_RES, "RL = ", RL, "Ohm", 0); y += LH;
            esb_zeile(x2, y, COL_RES, "I = ", IL, "A", 0); y += LH;
            esb_zeile(x2, y, COL_RES, "U = ", UL, "V", 0);
        }
        int yf = b_ + 12;
        if (!art) {
            dtext(10, yf, COL_FORM, "Grundstromkreis:  I = U0/(Ri + RL)");
            dtext(10, yf + LH, COL_FORM, "Spannungsteiler:  U = U0*RL/(Ri + RL)");
        } else {
            dtext(10, yf, COL_FORM, "Stromteiler:  I = IK*Ri/(Ri + RL)");
            dtext(10, yf + LH, COL_FORM, "U = I*RL = IK*(Ri||RL)");
        }
        dtext(10, yf + 2 * LH, COL_INFO, "Umrechnen: U0 = IK*Ri,  IK = U0/Ri");
        fkey_c(0, "U-QUELLE", !art); fkey_c(1, "I-QUELLE", art);
        fkey(5, "ZURUECK");
        dupdate();
        key_event_t e = taste();
        if (e.key == KEY_F1) art = 0;
        else if (e.key == KEY_F2) art = 1;
        else if (e.key == KEY_LEFT || e.key == KEY_RIGHT) art = !art;
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

/* ---------------- Rechenweg anzeigen ---------------- */
static g_row_t ROWS[MAXLINES * 2];
static int BILD_OPT = 0, BILD_HI = -1, BILD_A = -2, BILD_B = -2, TABELLE = 0;

static void bild(void)
{
    for (;;) {
        dclear(C_WHITE);
        title("Bild zum Rechenweg", dcac());
        schaltung(BILD_OPT, BILD_HI, BILD_A, BILD_B);
        infozeile(BILD_OPT & B_MASCHEN ? "Maschen I, II, ... im Uhrzeigersinn, gruen = Strom"
                  : BILD_HI >= 0 ? "Rot = Last, A und B = Klemmen" : "Gruen = Stromrichtung", COL_INFO);
        fkey(5, "ZURUECK");
        dupdate();
        key_event_t e = taste();
        if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE || e.key == KEY_F1) return;
    }
}

static void results(const char *ttl, int mitbild)
{
    static const int FARBE[5] = { C_BLACK, COL_HEAD, COL_RES, COL_INFO, COL_FORM };
    static const int EINR[5] = { 10, 4, 10, 10, 10 };
    int spalte = 2;
    int nrows = g_rows_bauen(&OUT, ROWS, MAXLINES * 2, DWIDTH - 16, LH);
    int top = 0, y0 = LH + 7, ybot = DHEIGHT - LH - 6;
    for (;;) {
        if (top > nrows - 1) top = nrows - 1;
        if (top < 0) top = 0;
        dclear(C_WHITE);
        title(ttl, dcac());
        int vis = g_rows_zeichnen(&OUT, ROWS, nrows, top, y0, ybot, FARBE, EINR);
        if (nrows > vis) {
            int h = ybot - y0 - 2, bh = h * vis / nrows;
            if (bh < 8) bh = 8;
            int by = y0 + (h - bh) * top / (nrows > 1 ? nrows - 1 : 1);
            drect(DWIDTH - 4, y0, DWIDTH - 2, y0 + h, COL_GRID);
            drect(DWIDTH - 4, by, DWIDTH - 2, by + bh, COL_HEAD);
        }
        if (mitbild) fkey(0, "BILD"); else if (GRAF.art) fkey(0, "GRAFIK");
        if (GRAF.art) fkey(1, "GRAFIK");
        if (ESB.ok) fkey(2, "ESB");
        if (TABELLE) fkey(3, "SPALTE");
        fkey(5, "ZURUECK");
        dupdate();
        key_event_t e = taste();
        if (!e.key) continue;
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) { if (top + vis < nrows) top++; }
        else if (e.key == KEY_LEFT) top -= vis > 1 ? vis - 1 : 1;
        else if (e.key == KEY_RIGHT) { if (top + vis < nrows) top += vis > 1 ? vis - 1 : 1; }
        else if (e.key == KEY_F1 && mitbild) bild();
        else if (e.key == KEY_F1 && GRAF.art) grafik();
        else if (e.key == KEY_F2 && GRAF.art) grafik();
        else if (e.key == KEY_F3 && ESB.ok) esb_bild();
        else if (e.key == KEY_F4 && TABELLE) { spalte = (spalte + 1) % 4; sc_tabelle_graf(spalte); grafik(); }
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

static void neu_out(void) { out_clear(&OUT); GRAF.art = 0; ESB.ok = 0; TABELLE = 0; BILD_OPT = 0; BILD_HI = -1; BILD_A = BILD_B = -2; }

/* ---------------- Rechnen ---------------- */
static int pruefe_leer(void)
{
    if (sc_leer(&SC)) { meldung("Erst eine Schaltung zeichnen (F6 > F4 Beispiele)"); return 1; }
    return 0;
}

static void werte_modus(void);
static void rechne(int art)
{
    if (pruefe_leer()) return;
    neu_out();
    int cur = cursor_kante();
    switch (art) {
    case 1: werte_modus(); return;
    case 2: sc_masche(&OUT, &SC); BILD_OPT = B_MASCHEN | B_PFEILE; results("Maschensatz", RES.M >= 0); break;
    case 3: sc_teiler(&OUT, &SC); BILD_OPT = B_PFEILE; results("Teiler", 1); break;
    case 4: {
        int k = cur;
        if (!(k >= 0 && (SC.e[k].t == T_R || SC.e[k].t == T_L || SC.e[k].t == T_C))) k = -1;
        if (k < 0 && (SC.kla < 0 || SC.klb < 0)) { meldung("Cursor auf die Last stellen oder Klemmen A, B setzen"); return; }
        sc_ersatz(&OUT, &SC, k);
        BILD_OPT = 0; BILD_HI = k;
        if (k >= 0) { int a, b; sc_enden(k, &a, &b); BILD_A = a; BILD_B = b; } else { BILD_A = BILD_B = -2; }
        results("Ersatzquelle", 1);
        break; }
    }
}

static void werte_modus(void)
{
    out_clear(&OUT);
    int u = sc_unbekannte(&OUT, &SC);
    if (u == 1) { results("Unbekannte", 0); return; }
    if (sc_loese(&SC, &RES)) { meldung(sc_fehler()); return; }
    if (u == 0) for (int i = 0; i < OUT.n; i++) if (!strncmp(OUT.l[i].t, "=> ", 3)) { meldung(OUT.l[i].t + 3); break; }
    static const char *const FL[6] = { "LISTE", "MASCHE", "TEILER", "ERSATZ", "", "ZURUECK" };
    for (;;) {
        dclear(C_WHITE);
        title("Werte (Pfeile = Stromrichtung)", dcac());
        schaltung(B_CURSOR | B_PFEILE, -1, -2, -2);
        char t[64], z[40];
        int k = cursor_kante(), p = cursor_punkt();
        t[0] = 0;
        if (k >= 0 && SC.e[k].t > T_W) {
            sc_name(&SC, k, t); strcat(t, ": U = ");
            cx_t U = RES.U[k], I = RES.I[k];
            if (!SC.ac) {
                if (RES.Uok[k]) { efmt(U.re < 0 ? -U.re : U.re, "V", z); strcat(t, z); } else strcat(t, "?");
                strcat(t, "  I = "); efmt(I.re < 0 ? -I.re : I.re, "A", z); strcat(t, z);
                double P = sc_leistung(&RES, k);
                strcat(t, "  P = "); efmt(P < 0 ? -P : P, "W", z); strcat(t, z);
            } else {
                if (RES.Uok[k]) { sc_cfmt(U, "V", 1, z); strcat(t, z); } else strcat(t, "?");
                strcat(t, "  I = "); sc_cfmt(I, "A", 1, z); strcat(t, z);
            }
        } else if (k >= 0 && SC.e[k].t == T_W) { strcpy(t, "Draht: I = "); sc_cfmt(RES.I[k], "A", 1, z); strcat(t, z); }
        else if (p >= 0) {
            strcpy(t, "Punkt: phi = ");
            if (RES.comp[p] >= 0 && RES.csize[(int)RES.comp[p]] > 1) { sc_cfmt(RES.pot[p], "V", 1, z); strcat(t, z); } else strcat(t, "(nicht angeschlossen)");
        }
        infozeile(MSGON ? MSG : t, MSGON ? COL_RES : C_BLACK);
        fleiste(FL, -1);
        dupdate();
        key_event_t e = taste();
        if (!e.key) continue;
        MSGON = 0;
        if (e.key == KEY_UP || e.key == KEY_DOWN || e.key == KEY_LEFT || e.key == KEY_RIGHT) { int s = STIFT; STIFT = 0; bewege(e.key); STIFT = s; continue; }
        if (e.key == KEY_F1) { neu_out(); sc_werte(&OUT, &SC, cursor_kante()); BILD_OPT = B_PFEILE; results("Alle Werte", 1); }
        else if (e.key == KEY_F2) rechne(2);
        else if (e.key == KEY_F3) rechne(3);
        else if (e.key == KEY_F4) rechne(4);
        else if (e.key == KEY_F6 || e.key == KEY_EXIT) return;
        if (sc_loese(&SC, &RES)) return;
    }
}

/* Bauteil fuer die Tabellen-Ausgabe waehlen */
static int waehle_bauteil(void)
{
    static const char *const FL[6] = { "", "", "", "", "", "ABBRUCH" };
    for (;;) {
        dclear(C_WHITE);
        title("Ausgabe: Bauteil waehlen + EXE", NULL);
        schaltung(B_CURSOR, -1, -2, -2);
        char t[64];
        int k = cursor_kante();
        if (k >= 0) sc_beschreibung(&SC, k, t); else strcpy(t, "Cursor auf ein Bauteil");
        infozeile(t, C_BLACK);
        fleiste(FL, -1);
        dupdate();
        key_event_t e = taste();
        if (e.key == KEY_UP || e.key == KEY_DOWN || e.key == KEY_LEFT || e.key == KEY_RIGHT) { int s = STIFT; STIFT = 0; bewege(e.key); STIFT = s; }
        else if (e.key == KEY_EXE) { if (k >= 0 && SC.e[k].t > T_W) return k; }
        else if (e.key == KEY_EXIT || e.key == KEY_F6) return -1;
    }
}

static void tabelle(void)
{
    if (pruefe_leer()) return;
    int k = cursor_kante();
    if (k < 0 || SC.e[k].t <= T_W || SC.e[k].t == T_D) { meldung("Cursor auf das Bauteil, das sich aendern soll"); return; }
    int fld = SC.e[k].t == T_P;
    const char *u = fld ? "" : sc_einheit(SC.e[k].t);
    double a = 0, b = fld ? 1 : SC.e[k].v * 5, st;
    if (!eingabe("Tabelle: von", "von", u, &a, 1)) return;
    if (!eingabe("Tabelle: bis", "bis", u, &b, 1)) return;
    st = (b - a) / 10;
    if (!eingabe("Tabelle: Schritt", "Schritt", u, &st, 1)) return;
    meldung("Jetzt das Bauteil fuer U, I, P waehlen + EXE");
    int ko = waehle_bauteil();
    MSGON = 0;
    if (ko < 0) return;
    neu_out();
    if (sc_tabelle(&OUT, &SC, k, fld, a, b, st, ko) == 0) TABELLE = 1;
    results("Wertetabelle", 0);
}

static void zwei_messungen(void)
{
    double U1 = 0, I1 = 0, U2 = 0, I2 = 0;
    if (!eingabe("Messung 1", "U1", "V", &U1, 0)) return;
    if (!eingabe("Messung 1", "I1", "A", &I1, 0)) return;
    if (!eingabe("Messung 2", "U2", "V", &U2, 0)) return;
    if (!eingabe("Messung 2", "I2", "A", &I2, 0)) return;
    neu_out();
    sc_zwei_messungen(&OUT, U1, I1, U2, I2);
    results("Quelle aus 2 Messungen", 0);
}

/* ---------------- Werte, Unbekannte, Vorgabe ---------------- */
static void wert_aendern(void)
{
    int k = cursor_kante();
    if (k < 0 || SC.e[k].t == T_LEER) { meldung("Cursor auf ein Bauteil stellen"); return; }
    sel_t *e = &SC.e[k];
    if (e->t == T_W) { meldung("Ein Draht hat keinen Wert"); return; }
    char n[12], ttl[32];
    sc_name_basis(&SC, k, n);
    if (e->t == T_P) {
        double v = e->v, kk = e->k;
        strcpy(ttl, "Poti "); strcat(ttl, n); strcat(ttl, ": Nennwert R");
        if (!eingabe(ttl, "R", "Ohm", &v, 1)) return;
        if (!(v > 0)) { meldung("Wert muss groesser 0 sein"); return; }
        sc_wert(&SC, k, 0, v);
        strcpy(ttl, "Poti "); strcat(ttl, n); strcat(ttl, ": k = R(unten)/R");
        if (!eingabe(ttl, "k", "(0 bis 1)", &kk, 1)) return;
        if (kk < 0 || kk > 1) { meldung("k muss zwischen 0 und 1 liegen"); return; }
        sc_wert(&SC, k, 1, kk);
        return;
    }
    double v = e->v;
    sc_name(&SC, k, n);
    strcpy(ttl, "Wert fuer "); strcat(ttl, n);
    if (!eingabe(ttl, e->t == T_D ? "U_F" : n, sc_einheit(e->t), &v, 1)) return;
    if ((e->t == T_R || e->t == T_C || e->t == T_L) && !(v > 0)) { meldung("Wert muss groesser 0 sein"); return; }
    if (e->t == T_D && v < 0) { meldung("U_F darf nicht negativ sein"); return; }
    e->v = v;
}
static void unbekannt_umschalten(void)
{
    int k = cursor_kante();
    if (k < 0) { meldung("Cursor auf R, Poti oder Quelle"); return; }
    sel_t *e = &SC.e[k];
    if (!(e->t == T_R || e->t == T_P || e->t == T_U || e->t == T_I)) { meldung("Unbekannte geht fuer R, Poti und Quellen"); return; }
    int nx = e->t == T_P ? (e->x == 0 ? 1 : e->x == 1 ? 2 : 0) : (e->x ? 0 : 1);
    for (int i = 0; i < SC_NE; i++) SC.e[i].x = 0;
    e->x = (signed char)nx;
    if (e->t == T_P && e->pk >= 0) SC.e[e->pk].x = (signed char)nx;
    meldung(nx ? (nx == 2 ? "k gesucht. Jetzt Vorgabe setzen (F3 > F3)" : "Wert gesucht. Jetzt Vorgabe setzen (F3 > F3)") : "Keine Unbekannte mehr");
}
static void vorgabe(int q)
{
    int k = cursor_kante();
    if (k < 0 || SC.e[k].t <= T_W) { meldung("Cursor auf ein Bauteil stellen"); return; }
    char n[12], lab[16], ttl[32];
    sc_name(&SC, k, n);
    lab[0] = (char)q; lab[1] = '('; lab[2] = 0; strcat(lab, n); strcat(lab, ")");
    strcpy(ttl, "Vorgabe fuer "); strcat(ttl, n);
    double v = SC.e[k].gq == q ? SC.e[k].gv : 0;
    if (!eingabe(ttl, lab, q == 'U' ? "V" : q == 'I' ? "A" : "W", &v, SC.e[k].gq == q)) return;
    if (!(v > 0)) { meldung("Wert muss groesser 0 sein"); return; }
    for (int i = 0; i < SC_NE; i++) SC.e[i].gq = 0;
    SC.e[k].gq = (signed char)q;
    SC.e[k].gv = v;
}

/* ---------------- Beispiele ---------------- */
static int beispiele(void)
{
    int sel = 0, rowh = LH + 1, top = LH + 8, vis = (DHEIGHT - top - LH - 8) / rowh, off = 0;
    for (;;) {
        if (sel < off) off = sel;
        if (sel >= off + vis) off = sel - vis + 1;
        dclear(C_WHITE);
        title("Beispiele (ersetzt die Zeichnung)", NULL);
        for (int i = off; i < SC_NBSP && i < off + vis; i++) {
            int y = top + (i - off) * rowh;
            if (i == sel) drect(0, y - 1, DWIDTH - 1, y + rowh - 2, COL_HL);
            char num[8];
            num[0] = (char)(i < 9 ? '1' + i : i == 9 ? '0' : ' '); num[1] = ':'; num[2] = 0;
            dtext(8, y, COL_HEAD, num);
            dtext(26, y, C_BLACK, SC_BSP_NAME[i]);
        }
        drect(0, DHEIGHT - LH - 4, DWIDTH - 1, DHEIGHT - 1, COL_HL);
        dtext(5, DHEIGHT - LH - 1, COL_HEAD, SC_BSP_TIPP[sel]);
        dupdate();
        key_event_t e = taste();
        int d = keydigit(e.key);
        if (d >= 0) { int i = d == 0 ? 9 : d - 1; if (i < SC_NBSP) return i; }
        switch (e.key) {
        case KEY_UP: sel = (sel + SC_NBSP - 1) % SC_NBSP; break;
        case KEY_DOWN: sel = (sel + 1) % SC_NBSP; break;
        case KEY_EXE: return sel;
        case KEY_EXIT: return -1;
        }
    }
}
static void lade_beispiel(int i)
{
    int c = sc_beispiel(&SC, i);
    CX = c >> 8; CY = c & 255;
    STIFT = 0;
    meldung(SC_BSP_TIPP[i]);
}

/* ---------------- Hauptschleife ---------------- */
enum { M_HAUPT, M_TEIL, M_QUELLE, M_WERT, M_VORG, M_RECHNEN, M_MEHR };
static const char *const MENUE[7][6] = {
    { "DRAHT", "BAUTEIL", "WERT", "DREHEN", "RECHNEN", "MEHR" },
    { "R", "POTI", "C", "L", "DIODE", "QUELLE" },
    { "U-QUELLE", "I-QUELLE", "", "", "", "" },
    { "WERT", "X ?", "VORGABE", "LAST", "", "" },
    { "U", "I", "P", "", "", "LOESCH" },
    { "WERTE", "MASCHE", "TEILER", "ERSATZ", "TABELLE", "2 MESS." },
    { "MASSE", "KLEMME", "DC/AC", "BEISP.", "NEU", "HILFE" },
};
static const char *const MNAME[7] = { "Schaltung", "Schaltung > Bauteil", "Schaltung > Quelle", "Schaltung > Wert",
                                      "Schaltung > Vorgabe", "Schaltung > Rechnen", "Schaltung > Mehr" };

static void setze(int t)
{
    int k = cursor_kante();
    if (k < 0) { meldung("Erst auf eine Verbindung zwischen 2 Punkten gehen"); return; }
    if (t == T_P) { if (sc_poti(&SC, k)) { meldung("Poti braucht 2 Verbindungen, rechts/unten frei"); return; } wert_aendern(); return; }
    if (SC.e[k].t != t) sc_setze(&SC, k, t);
    wert_aendern();
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;
    g_fh = h;
    GY0 = LH + 3 + FH + 6;
    static int gestartet = 0;          /* in LN2 eingebettet: kann mehrmals aufgerufen werden */
    if (!gestartet) {
        gestartet = 1;
        g_block(&SC, sizeof SC);
        g_start("\\\\fls0\\SCHALT.sav", 0x5343484C);
    }
    if (!(SC.f > 0)) lade_beispiel(2);
    MSGON = 0;
    int menue = M_HAUPT;
    for (;;) {
        dclear(C_WHITE);
        title(MNAME[menue], dcac());
        if (STIFT && menue == M_HAUPT) dtext_opt(DWIDTH - 60, 2 + (LH - FH) / 2, COL_FON, C_NONE, DTEXT_RIGHT, DTEXT_TOP, "[Stift]", -1);
        schaltung(B_CURSOR, -1, -2, -2);
        char t[72];
        int k = cursor_kante(), p = cursor_punkt();
        if (k >= 0) sc_beschreibung(&SC, k, t);
        else if (p >= 0) {
            strcpy(t, "Punkt");
            if (p == SC.gnd) strcat(t, "  Masse");
            if (p == SC.kla) strcat(t, "  Klemme A");
            if (p == SC.klb) strcat(t, "  Klemme B");
        } else t[0] = 0;
        infozeile(MSGON ? MSG : t, MSGON ? COL_RES : C_BLACK);
        fleiste(MENUE[menue], menue == M_HAUPT && STIFT ? 0 : -1);
        dupdate();
        key_event_t e = taste();
        if (!e.key) continue;
        MSGON = 0;
        int key = e.key, d = keydigit(key);
        if (key == KEY_UP || key == KEY_DOWN || key == KEY_LEFT || key == KEY_RIGHT) { bewege(key); continue; }
        if (key == KEY_EXIT) { if (menue != M_HAUPT) menue = M_HAUPT; else if (STIFT) STIFT = 0; else if (frage("Schaltungsrechner beenden?")) { g_speichern(); return 1; } continue; }
        if (key == KEY_DEL) {
            if (k >= 0) sc_loesche(&SC, k);
            else if (p >= 0) { if (SC.gnd == p) SC.gnd = -1; if (SC.kla == p) SC.kla = -1; if (SC.klb == p) SC.klb = -1; }
            continue;
        }
        if (key == KEY_EXE) { wert_aendern(); continue; }
        if (d >= 0 && menue == M_HAUPT) {
            static const int TD[10] = { T_W, T_R, T_C, T_L, T_D, T_U, T_I, T_P, -1, -1 };
            if (d == 0) { if (k >= 0) { sc_loesche(&SC, k); sc_setze(&SC, k, T_W); } else STIFT = !STIFT; }
            else if (TD[d] >= 0) setze(TD[d]);
            continue;
        }
        if (key < KEY_F1 || key > KEY_F6) continue;
        int f = key - KEY_F1 + 1, m = menue;
        menue = M_HAUPT;
        switch (m) {
        case M_HAUPT:
            if (f == 1) { STIFT = !STIFT; meldung(STIFT ? "Stift an: Pfeiltasten ziehen Draht" : "Stift aus"); }
            else if (f == 2) menue = M_TEIL;
            else if (f == 3) menue = M_WERT;
            else if (f == 4) {
                if (k >= 0 && (SC.e[k].t == T_D || SC.e[k].t == T_U || SC.e[k].t == T_I)) SC.e[k].dir = (signed char)-SC.e[k].dir;
                else meldung("Nur Diode und Quellen haben eine Richtung");
            }
            else if (f == 5) menue = M_RECHNEN;
            else menue = M_MEHR;
            break;
        case M_TEIL:
            if (f == 6) menue = M_QUELLE;
            else { static const int TT[5] = { T_R, T_P, T_C, T_L, T_D }; setze(TT[f - 1]); }
            break;
        case M_QUELLE: if (f <= 2) setze(f == 1 ? T_U : T_I); break;
        case M_WERT:
            if (f == 1) wert_aendern();
            else if (f == 2) unbekannt_umschalten();
            else if (f == 3) { if (k >= 0 && SC.e[k].t > T_W) menue = M_VORG; else meldung("Cursor auf ein Bauteil stellen"); }
            else if (f == 4) {
                if (k < 0 || !(SC.e[k].t == T_R || SC.e[k].t == T_L || SC.e[k].t == T_C)) meldung("Cursor auf einen Widerstand (R, L, C) stellen");
                else meldung(sc_last(&SC, k) ? "Als Last RL markiert: F5 > F4 Ersatz" : "Last-Markierung entfernt");
            }
            break;
        case M_VORG:
            if (f <= 3) vorgabe(f == 1 ? 'U' : f == 2 ? 'I' : 'P');
            else if (f == 6 && k >= 0) { SC.e[k].gq = 0; meldung("Vorgabe geloescht"); }
            break;
        case M_RECHNEN:
            if (f <= 4) rechne(f);
            else if (f == 5) tabelle();
            else zwei_messungen();
            break;
        case M_MEHR:
            if (f == 1 || f == 2) {
                if (p < 0) { meldung("Cursor auf einen Punkt stellen"); break; }
                if (f == 1) { SC.gnd = (short)(SC.gnd == p ? -1 : p); meldung(SC.gnd >= 0 ? "Masse gesetzt (0 V)" : "Masse entfernt"); }
                else {
                    if (SC.kla == p) SC.kla = -1;
                    else if (SC.klb == p) SC.klb = -1;
                    else if (SC.kla < 0) SC.kla = (short)p;
                    else SC.klb = (short)p;
                    meldung(SC.kla >= 0 && SC.klb >= 0 ? "Klemmen A und B gesetzt" : "Klemme gesetzt/entfernt");
                }
            } else if (f == 3) {
                if (SC.ac) { SC.ac = 0; meldung("Gleichstrom (DC)"); }
                else { double fr = SC.f > 0 ? SC.f : 50; if (eingabe("Wechselstrom (AC)", "f", "Hz", &fr, 1) && fr > 0) { SC.f = fr; SC.ac = 1; } }
            } else if (f == 4) { int i = beispiele(); if (i >= 0) lade_beispiel(i); }
            else if (f == 5) { if (frage("Ganze Schaltung loeschen?")) { double fr = SC.f; sc_neu(&SC); SC.f = fr; } }
            else { neu_out(); sc_hilfe(&OUT); results("Hilfe", 0); }
            break;
        }
    }
}
