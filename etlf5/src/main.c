/* ETLF5 - ET Lernfeld 5 (Magnetisches Feld, Arbeit, Energie, Leistung), Add-in fuer Casio fx-CG50
 * Oberflaeche wie ETLF1: Menue, Eingabemaske, Rechenweg, Grafik (F1).
 * Rechnungen in e5core.c (am PC testbar), Zahlen/Ausgabe aus ETLF1 (ecore.c). */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "e5core.h"
#include "geraet.h"     /* ../common: Tasten (MENU, Aus), Gedaechtnis, Datei */
#include "mathe.h"      /* ../common: Brueche, Hochzahlen, Wurzeln im Rechenweg */

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(4, 6, 16)
#define COL_HEAD   C_RGB(4, 6, 16)
#define COL_RES    C_RGB(22, 3, 3)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(2, 9, 22)
#define COL_HL     C_RGB(25, 26, 31)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)

static const int KURVE[3] = { C_RGB(26, 4, 2), C_RGB(2, 8, 28), C_RGB(2, 18, 4) };

static int LH = 14;
static int FH = 11;
static out_t OUT;

static void title(const char *t)
{
    drect(0, 0, DWIDTH - 1, LH + 3, COL_BAR);
    dtext(5, 2 + (LH - FH) / 2, C_WHITE, t);
}

static void fkey(int i, const char *label)
{
    int y = DHEIGHT - LH - 4, x0 = i * 66;
    drect(x0 + 1, y, x0 + 64, DHEIGHT - 1, COL_FKEY);
    dtext_opt(x0 + 33, y + 2, C_WHITE, C_NONE, DTEXT_CENTER, DTEXT_TOP, label, -1);
}

static void hint(const char *s) { dtext(5, DHEIGHT - LH - 1, COL_INFO, s); }

static int keydigit(int key)
{
    switch (key) {
    case KEY_0: return 0; case KEY_1: return 1; case KEY_2: return 2; case KEY_3: return 3;
    case KEY_4: return 4; case KEY_5: return 5; case KEY_6: return 6; case KEY_7: return 7;
    case KEY_8: return 8; case KEY_9: return 9;
    }
    return -1;
}

static void itoa_s(int v, char *b)
{
    char t[12];
    int k = 0, neg = v < 0;
    if (neg) v = -v;
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    int p = 0;
    if (neg) b[p++] = '-';
    while (k) b[p++] = t[--k];
    b[p] = 0;
}

/* WIEDER = 1: im Ergebnis wurde F2 (EINGABE) gedrueckt -> das naechste Menue waehlt
 * sofort wieder denselben Punkt, die Eingaben sind noch gespeichert */
static int WIEDER = 0;

/* ---------------- Auswahlmenue ---------------- */
static int menu_d(const char *ttl, const char **items, const char **desc, int n, int sel)
{
    if (WIEDER) { WIEDER = 0; return sel; }
    int rowh = LH + 6, top = LH + 8;
    int vis = (DHEIGHT - top - LH - 6) / rowh;
    int off = 0;
    for (;;) {
        if (sel < off) off = sel;
        if (sel >= off + vis) off = sel - vis + 1;
        dclear(C_WHITE);
        title(ttl);
        for (int i = off; i < n && i < off + vis; i++) {
            int y = top + (i - off) * rowh;
            if (i == sel) drect(0, y - 2, DWIDTH - 1, y + rowh - 3, COL_HL);
            char num[8];
            itoa_s(i + 1, num);
            strcat(num, ":");
            dtext(10, y + 1, COL_HEAD, num);
            dtext(34, y + 1, C_BLACK, items[i]);
        }
        if (off > 0) dtext(DWIDTH - 14, top, COL_INFO, "^");
        if (off + vis < n) dtext(DWIDTH - 14, top + (vis - 1) * rowh, COL_INFO, "v");
        if (desc && desc[sel]) {
            drect(0, DHEIGHT - LH - 4, DWIDTH - 1, DHEIGHT - 1, COL_HL);
            dtext(5, DHEIGHT - LH - 1, COL_HEAD, desc[sel]);
        } else hint("Pfeile+EXE oder Ziffer waehlen   EXIT: zurueck");
        dupdate();
        key_event_t e = taste();
        int d = keydigit(e.key);
        if (d >= 1 && d <= n && d <= 9) return d - 1;
        switch (e.key) {
        case KEY_UP: sel = (sel + n - 1) % n; break;
        case KEY_DOWN: sel = (sel + 1) % n; break;
        case KEY_EXE: return sel;
        case KEY_EXIT: return -1;
        }
    }
}
static int menu(const char *ttl, const char **items, int n, int sel) { return menu_d(ttl, items, NULL, n, sel); }

/* ---------------- Eingabemaske ---------------- */
/* Leere Felder sind erlaubt: leer = 0 bzw. im Formel-Rechner "gesucht" */
typedef struct {
    const char *label;
    char buf[40];
    double val;
    int leer;
} field_t;

static void mem_laden(const char *ttl, field_t *f, int n)
{
    for (int i = 0; i < n; i++) mem_holen(ttl, f[i].label, f[i].buf, sizeof f[i].buf);
}
static void mem_speichern(const char *ttl, field_t *f, int n)
{
    for (int i = 0; i < n; i++) mem_merken(ttl, f[i].label, f[i].buf);
}

static const char *keytext(key_event_t e)
{
    static char d[2];
    int k = keydigit(e.key);
    if (k >= 0) { d[0] = (char)('0' + k); d[1] = 0; return d; }
    switch (e.key) {
    case KEY_DOT: return ".";
    case KEY_NEG: case KEY_MINUS: return "-";
    case KEY_PLUS: return "+";
    case KEY_MUL: return "*";
    case KEY_DIV: return "/";
    case KEY_LEFTP: return "(";
    case KEY_RIGHTP: return ")";
    case KEY_POWER: return "^";
    case KEY_SQUARE: return e.shift ? "sqrt(" : "^2";
    case KEY_EXP: return "E";
    case KEY_F1: return "k";
    case KEY_F2: return "M";
    case KEY_F3: return "m";
    case KEY_F4: return "u";
    case KEY_F5: return "c";
    case KEY_F6: return "n";
    }
    return NULL;
}

static const char *pruefe(field_t *f)
{
    const char *p = f->buf;
    while (*p == ' ') p++;
    f->leer = *p == 0;
    if (f->leer) { f->val = 0; return NULL; }
    if (e_wert(f->buf, &f->val, NULL)) return "Zahl pruefen (z.B. 30c = 30 cm, 4m)";
    return NULL;
}

/* behalten = 1: Felder so lassen (zum Aendern), sonst letzte Eingaben laden */
static int form(const char *ttl, const char *h1, const char *h2, field_t *f, int n, int behalten)
{
    int cur = 0, pos;
    const char *err = NULL;
    if (!behalten) { for (int i = 0; i < n; i++) f[i].buf[0] = 0; mem_laden(ttl, f, n); }
    pos = (int)strlen(f[0].buf);
    for (;;) {
        dclear(C_WHITE);
        title(ttl);
        int y = LH + 8;
        if (h1) { dtext(5, y, COL_INFO, h1); y += LH; }
        if (h2) { dtext(5, y, COL_INFO, h2); y += LH; }
        y += 3;
        int rowh = LH + 7;
        int maxrows = (DHEIGHT - y - 2 * LH - 10) / rowh;
        int off = cur >= maxrows ? cur - maxrows + 1 : 0;
        for (int i = off; i < n && i < off + maxrows; i++) {
            int yy = y + (i - off) * rowh, bx = 176;
            dtext(5, yy + 3, C_BLACK, f[i].label);
            drect_border(bx, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE, 1, i == cur ? COL_HEAD : COL_INFO);
            dtext(bx + 4, yy + 3, C_BLACK, f[i].buf);
            if (i == cur) { int cx = bx + 4 + g_cursor_x(f[i].buf, pos); drect(cx, yy + 2, cx + 1, yy + rowh - 5, C_BLACK); }
        }
        if (n > maxrows) {
            char ps[16], t[8];
            itoa_s(cur + 1, ps); strcat(ps, "/"); itoa_s(n, t); strcat(ps, t);
            dtext_opt(DWIDTH - 6, LH + 8, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, ps, -1);
        }
        if (err) dtext(5, DHEIGHT - 2 * LH - 6, COL_RES, err);
        else dtext(5, DHEIGHT - 2 * LH - 6, COL_INFO, "EXE weiter  <- -> Cursor  DEL  AC leeren");
        fkey(0, "k"); fkey(1, "M"); fkey(2, "m"); fkey(3, "u"); fkey(4, "c"); fkey(5, "n");
        dupdate();

        key_event_t e = taste();
        err = NULL;
        const char *t = keytext(e);
        if (t) { g_einfuegen(f[cur].buf, sizeof f[cur].buf, &pos, t); continue; }
        if (g_feld_taste(f[cur].buf, &pos, e.key)) continue;
        switch (e.key) {
        case KEY_UP: if (cur > 0) { cur--; pos = (int)strlen(f[cur].buf); } break;
        case KEY_DOWN: if (cur < n - 1) { cur++; pos = (int)strlen(f[cur].buf); } break;
        case KEY_EXIT: return 0;
        case KEY_EXE:
            if ((err = pruefe(&f[cur]))) break;
            if (cur < n - 1) { cur++; pos = (int)strlen(f[cur].buf); break; }
            for (int i = 0; i < n; i++)
                if (pruefe(&f[i])) { cur = i; pos = (int)strlen(f[cur].buf); err = "Feld ist falsch."; break; }
            if (!err) { mem_speichern(ttl, f, n); return 1; }
            break;
        }
    }
}

/* Felder schnell anlegen: F(f, 0, "Masse m (kg)") */
static void F(field_t *f, int i, const char *label) { memset(&f[i], 0, sizeof f[i]); f[i].label = label; }

/* ---------------- Grafik (Kurven aus GRAF, auch negative Werte) ---------------- */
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
    for (int k = 0; k < g->nk; k++) for (int i = 0; i < g->np; i++) {
        if (g->y[k][i] > ymax) ymax = g->y[k][i];
        if (g->y[k][i] < ymin) ymin = g->y[k][i];
    }
    if (g->apx >= 0 && g->apy > ymax) ymax = g->apy;
    if (ymax <= ymin) ymax = ymin + 1;
    double r = ymax - ymin;
    ymax += r * 0.1;
    if (ymin < 0) ymin -= r * 0.1;
    if (xmax <= xmin) xmax = xmin + 1;
    int gx0 = 40, gx1 = DWIDTH - 8, gy0 = LH + 10, gy1 = DHEIGHT - LH - 22;
    #define GX(x) (gx0 + (int)(((x) - xmin) / (xmax - xmin) * (gx1 - gx0)))
    #define GY(y) (gy1 - (int)(((y) - ymin) / (ymax - ymin) * (gy1 - gy0)))
    dclear(C_WHITE);
    title(g->titel);
    char t[24];
    double sx = schritt(xmax - xmin), sy = schritt(ymax - ymin);
    for (double v = (double)(long long)(ymin / sy) * sy; v <= ymax; v += sy) {
        if (v < ymin) continue;
        int py = GY(v);
        dline(gx0, py, gx1, py, COL_GRID);
        gfmt(v, t, 0);
        dtext_opt(gx0 - 2, py - FH / 2, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, t, -1);
    }
    for (double v = (double)(long long)(xmin / sx) * sx; v <= xmax + sx / 1000; v += sx) {
        if (v < xmin - sx / 1000) continue;
        int px = GX(v);
        dline(px, gy0, px, gy1, COL_GRID);
        gfmt(v, t, 0);
        dtext_opt(px, gy1 + 3, COL_INFO, C_NONE, DTEXT_CENTER, DTEXT_TOP, t, -1);
    }
    dline(gx0, gy1, gx1, gy1, C_BLACK);
    dline(gx0, gy0, gx0, gy1, C_BLACK);
    if (ymin < 0) dline(gx0, GY(0), gx1, GY(0), C_BLACK);   /* Nulllinie */
    for (int k = 0; k < g->nk; k++) {
        int lx = -1, ly = -1;
        for (int i = 0; i < g->np; i++) {
            int px = GX(g->x[i]), py = GY(g->y[k][i]);
            if (lx >= 0) { dline(lx, ly, px, py, KURVE[k]); dline(lx, ly + 1, px, py + 1, KURVE[k]); }
            lx = px; ly = py;
        }
        if (g->kname[k][0]) dtext_opt(gx1, gy0 + k * (FH + 2), KURVE[k], C_NONE, DTEXT_RIGHT, DTEXT_TOP, g->kname[k], -1);
    }
    if (g->apx >= 0) { int px = GX(g->apx), py = GY(g->apy); drect(px - 3, py - 3, px + 3, py + 3, C_BLACK); dtext(px + 5, py + 4, C_BLACK, "P"); }
    if (g->apx2 >= 0) { int px = GX(g->apx2), py = GY(g->apy2); drect(px - 3, py - 3, px + 3, py + 3, C_BLACK); dtext(px + 5, py + 4, C_BLACK, "P1"); }
    #undef GX
    #undef GY
    dtext(gx0 + 4, gy0, COL_INFO, g->yname);
    dtext_opt(gx1, DHEIGHT - LH - 2, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, g->xname, -1);
    fkey(5, "ZURUECK");
    dupdate();
    for (;;) {
        key_event_t e = taste();
        if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

/* ---------------- Rechenweg anzeigen ---------------- */
static g_row_t ROWS[MAXLINES * 2];
static char LETZT[40] = "";      /* Titel des letzten Ergebnisses (wird gespeichert) */

static int results(const char *ttl)
{
    static const int FARBE[5] = { C_BLACK, COL_HEAD, COL_RES, COL_INFO, COL_FORM };
    static const int EINR[5] = { 12, 4, 12, 12, 12 };
    int nrows = g_rows_bauen(&OUT, ROWS, MAXLINES * 2, DWIDTH - 16, LH);
    if (ttl != LETZT) { LETZT[0] = 0; strncat(LETZT, ttl, sizeof LETZT - 1); }
    int top = 0, y0 = LH + 7, ybot = DHEIGHT - LH - 6;
    for (;;) {
        if (top > nrows - 1) top = nrows - 1;
        if (top < 0) top = 0;
        dclear(C_WHITE);
        title(ttl);
        int vis = g_rows_zeichnen(&OUT, ROWS, nrows, top, y0, ybot, FARBE, EINR);
        if (nrows > vis) {   /* Scrollbalken */
            int h = ybot - y0 - 2;
            int bh = h * vis / nrows; if (bh < 8) bh = 8;
            int by = y0 + (h - bh) * top / (nrows > 1 ? nrows - 1 : 1);
            drect(DWIDTH - 4, y0, DWIDTH - 2, y0 + h, COL_GRID);
            drect(DWIDTH - 4, by, DWIDTH - 2, by + bh, COL_HEAD);
        }
        if (GRAF.art) fkey(0, "GRAFIK");
        fkey(1, "EINGABE");
        fkey(5, "MENUE");
        dupdate();
        key_event_t e = taste();
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) { if (top + vis < nrows) top++; }
        else if (e.key == KEY_LEFT) top -= vis > 1 ? vis - 1 : 1;
        else if (e.key == KEY_RIGHT) { if (top + vis < nrows) top += vis > 1 ? vis - 1 : 1; }
        else if (e.key == KEY_F1 && GRAF.art) grafik();
        else if (e.key == KEY_F2) { WIEDER = 1; return 2; }
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return 1;
    }
}

static void neu(void) { out_clear(&OUT); GRAF.art = 0; }

static int ask_anzahl(const char *ttl, const char *was, int mn, int mx)
{
    field_t f[1];
    F(f, 0, was);
    if (!form(ttl, "Wie viele?", NULL, f, 1, 0)) return 0;
    int n = (int)(f[0].val + 0.5);
    return (n >= mn && n <= mx) ? n : 0;
}

static int ask_werkstoff(const char *ttl, int mitKeiner)
{
    static const char *it[WS_ANZAHL];
    static int sel = 0;
    for (int i = 0; i < WS_ANZAHL; i++) it[i] = i ? ws_name(i) : "keine (mu_r selbst eingeben)";
    int n = WS_ANZAHL - (mitKeiner ? 0 : 1);
    if (sel >= n) sel = 0;          /* Menues mit und ohne "keine" sind verschieden lang */
    int s = menu(ttl, it + (mitKeiner ? 0 : 1), n, sel);
    if (s < 0) return -1;
    sel = s;
    return mitKeiner ? s : s + 1;
}

/* ---------------- Formel-Rechner (allgemein) ---------------- */
static void rechner(int nr)
{
    const lsys_t *S = l_system(nr);
    int ws = 0;
    if (S->kennlinie) {
        ws = ask_werkstoff("B/H aus Kennlinie?", 1);
        if (ws < 0) return;
    }
    field_t f[LMAXV];
    int idx[LMAXV], n = 0;
    for (int i = 0; i < S->nv; i++) {
        if (S->var[i].art == LV_KONST || S->var[i].art == LV_HILFE) continue;
        F(f, n, S->var[i].label);
        idx[n++] = i;
    }
    if (!form(S->titel, S->h1, S->h2, f, n, 0)) return;
    double w[LMAXV];
    int b[LMAXV];
    memset(w, 0, sizeof w); memset(b, 0, sizeof b);
    for (int j = 0; j < n; j++) {
        const lvar_t *v = &S->var[idx[j]];
        b[idx[j]] = !f[j].leer;
        w[idx[j]] = f[j].val * (v->faktor != 0 ? v->faktor : 1);
    }
    neu();
    l_rechne(&OUT, nr, w, b, ws);
    results(S->titel);
}

/* ---------------- Bereiche ---------------- */
static void bereich_spulen(void)
{
    static const char *it[] = { "Zylinderspule", "Zylinderspule + Luftspalt", "Ringspule (Toroid)", "Ringspule + Luftspalt",
                                "Eisenkern quadr. Querschnitt", "Eisenkern quadr. + Luftspalt", "Doppelleitung (2 Leiter)",
                                "Koaxialkabel" };
    static const char *ds[] = { "L = N^2*mu0*mur*A/l, Luft oder Eisen", "Kern lFe + Spalt s, L/L0, mu_eff",
                                "lm = pi*dm aus Da, Di; Kern rund/eckig", "Toroid: s fuer L/L0 = 0.5 (Aufgabe 2)",
                                "A = a^2, l direkt oder aus Aussenmassen", "Rm = RmFe + RmL, L = N^2/Rm",
                                "L = mu0*l/pi*(mur*ln(a/r) + 1/4)", "L = mu0*l/(2pi)*(mur*ln(D/d) + 1/4)" };
    static const int NR[] = { LS_ZYL, LS_ZYL_SPALT, LS_RING, LS_RING_SPALT, LS_KERN, LS_KERN_SPALT, LS_DOPPEL, LS_KOAX };
    int sel = 0;
    for (;;) {
        sel = menu_d("Spulen: Induktivitaet L", it, ds, 8, sel);
        if (sel < 0) return;
        rechner(NR[sel]);
    }
}

static void bereich_kennlinien(void)
{
    static const char *it[] = { "B oder H aus Kennlinie", "Blechsorten vergleichen", "Eisenverluste PFe = p*m",
                                "Spule auf Blech, Strom * Faktor", "Hystereseverluste (Schleife)" };
    static const char *ds[] = { "Werkstoff waehlen, H -> B oder B -> H, mu_r", "M800 / M330: H und PFe bei gleichem B",
                                "Verlustziffer aus Diagramm mal Masse", "H, B, mu_r; mehr Strom -> B, PFe-Verhaeltnis",
                                "W = V * Flaeche, P = W * f" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Kennlinien + Eisenverluste", it, ds, 5, sel);
        if (sel < 0) return;
        if (sel == 0) {
            int ws = ask_werkstoff("Werkstoff", 0);
            if (ws < 0) continue;
            field_t f[2]; F(f, 0, "H (A/m) oder leer"); F(f, 1, "B (T) oder leer");
            if (!form(it[0], "Eines von beiden eingeben", "z.B. H = 120 oder B = 1.2", f, 2, 0)) continue;
            neu(); et5_kennlinie(&OUT, ws, f[0].val, f[1].val);
        } else if (sel == 1) {
            field_t f[1]; F(f, 0, "Flussdichte B (T)");
            if (!form(it[1], "z.B. 1.5 und 1.0 (Ummag. Aufg. 1)", NULL, f, 1, 0)) continue;
            neu(); et5_blechvergleich(&OUT, f[0].val);
        } else if (sel == 2) {
            static const char *so[NSORTEN];
            for (int i = 0; i < NSORTEN; i++) so[i] = sorte_name(i);
            int s = menu("Blechsorte", so, NSORTEN, 0);
            if (s < 0) continue;
            field_t f[3]; F(f, 0, "Flussdichte B (T)"); F(f, 1, "Masse m (kg)"); F(f, 2, "oder Volumen (dm^3)");
            if (!form(it[2], "Masse oder Volumen (leer = nur p)", NULL, f, 3, 0)) continue;
            neu(); et5_eisenverlust(&OUT, s, f[0].val, f[1].val, f[2].val * 1e-3);
        } else if (sel == 3) {
            int ws = ask_werkstoff("Werkstoff (M330 = Aufg. 2)", 0);
            if (ws < 0) continue;
            field_t f[4]; F(f, 0, "Windungszahl N"); F(f, 1, "Eisenlaenge lFe (m)"); F(f, 2, "Strom I (A)"); F(f, 3, "Strom-Faktor (z.B. 10)");
            if (!form(it[3], "z.B. N=100, lFe=50c, I=0.6, 10", NULL, f, 4, 0)) continue;
            neu(); et5_spule_blech(&OUT, ws, f[0].val, f[1].val, f[2].val, f[3].val);
        } else {
            field_t f[3]; F(f, 0, "Kernvolumen (dm^3)"); F(f, 1, "Flaeche (Ws/m^3)"); F(f, 2, "Frequenz f (Hz)");
            if (!form(it[4], "Flaeche der Schleife: Kaestchen", "zaehlen, je Kaestchen B*H", f, 3, 0)) continue;
            neu(); et5_hysterese(&OUT, f[0].val * 1e-3, f[1].val, f[2].val);
        }
        results(it[sel]);
    }
}

static void bereich_luftspalt(void)
{
    static const char *it[] = { "mu_eff und Luftspalt s", "Gescherte Kennlinie ablesen" };
    static const char *ds[] = { "s -> mu_eff  oder  mu_eff/mu_r -> s (Aufg. 3, 4)", "B und H mit Luftspalt -> mu_eff, s (Aufg. 5)" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Luftspalt", it, ds, 2, sel);
        if (sel < 0) return;
        if (sel == 0) {
            int ws = ask_werkstoff("mu_r aus Kennlinie?", 1);
            if (ws < 0) continue;
            field_t f[6]; F(f, 0, "Flussdichte B (T)"); F(f, 1, "H im Eisen (A/m)"); F(f, 2, "mu_r (oder leer)");
            F(f, 3, "Eisenlaenge lFe (m)"); F(f, 4, "Luftspalt s (m)"); F(f, 5, "mu_eff/mu_r (z.B. 0.1)");
            if (!form(it[0], "mu_r: direkt, aus B und H oder Kennl.", "s ODER mu_eff/mu_r eingeben", f, 6, 0)) continue;
            neu(); et5_luftspalt(&OUT, ws, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
        } else {
            field_t f[4]; F(f, 0, "B (T) abgelesen"); F(f, 1, "H (A/m) mit Spalt"); F(f, 2, "Eisenlaenge lFe (m)"); F(f, 3, "mu_r (leer = sehr gross)");
            if (!form(it[1], "Punkt auf der Kurve MIT Luftspalt", "z.B. B = 0.8, H = 3000, lFe = 10c", f, 4, 0)) continue;
            neu(); et5_gescherte(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
        }
        results(it[sel]);
    }
}

static void bereich_kraefte(void)
{
    static const char *it[] = { "Kraft auf Leiter F = z*B*I*l", "Kraft zwischen 2 Leitern", "Lorentzkraft F = q*v*B",
                                "Haltemagnet (Polkraft)" };
    static const char *ds[] = { "auch Motor/Spule mit z Leitern, Winkel", "F = mu0*I1*I2*l/(2*pi*r)", "bewegte Ladung im Feld",
                                "im Magnetkreis-Rechner: F, B -> A, d, I" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Kraefte im Magnetfeld", it, ds, 4, sel);
        if (sel < 0) return;
        if (sel == 0) rechner(LS_LEITERKRAFT);
        else if (sel == 1) rechner(LS_ZWEILEITER);
        else if (sel == 2) rechner(LS_LORENTZ);
        else rechner(LS_MAGNET);
    }
}

static void bereich_induktion(void)
{
    static const char *it[] = { "Phi(t)-Diagramm (Abschnitte)", "u = N*dPhi/dt (Rechner)", "Generator / bewegter Leiter" };
    static const char *ds[] = { "Punkte (t, Phi) -> u je Abschnitt + Graph", "auch u = L*dI/dt", "U = z*B*l*v, v = pi*d*n/60" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Induktion", it, ds, 3, sel);
        if (sel < 0) return;
        if (sel == 1) { rechner(LS_INDUKTION); continue; }
        if (sel == 2) { rechner(LS_GENERATOR); continue; }
        field_t fn[2]; F(fn, 0, "Windungszahl N"); F(fn, 1, "Anzahl Punkte (2-8)");
        if (!form(it[0], "Eckpunkte des Phi(t)-Diagramms", "z.B. N = 100, 4 Punkte", fn, 2, 0)) continue;
        int n = (int)(fn[1].val + 0.5);
        if (n < 2 || n > 8) continue;
        static const char *LT[8] = { "t1 (s)", "t2 (s)", "t3 (s)", "t4 (s)", "t5 (s)", "t6 (s)", "t7 (s)", "t8 (s)" };
        static const char *LP[8] = { "Phi1 (Wb)", "Phi2 (Wb)", "Phi3 (Wb)", "Phi4 (Wb)", "Phi5 (Wb)", "Phi6 (Wb)", "Phi7 (Wb)", "Phi8 (Wb)" };
        field_t f[16];
        for (int i = 0; i < n; i++) { F(f, 2 * i, LT[i]); F(f, 2 * i + 1, LP[i]); }
        if (!form("Punkte t, Phi", "ms und mWb mit F3 = m:", "z.B. t = 4m, Phi = 1m", f, 2 * n, 0)) continue;
        double t[8], p[8];
        for (int i = 0; i < n; i++) { t[i] = f[2 * i].val; p[i] = f[2 * i + 1].val; }
        neu(); et5_induktion(&OUT, fn[0].val, n, t, p);
        results(it[0]);
    }
}

static void bereich_ab6(void)
{
    static const char *it[] = { "Fadenpendel", "Energieerhaltung (Fall)", "Aufzug: Hub + Beschleunigung",
                                "Ablaufberg mit Reibung", "Mechanik-Formeln (Rechner)" };
    static const char *ds[] = { "Epot am Umkehrpunkt, Ekin unten (Aufg. 1)", "Epot -> Ekin, v unten (Murmelbahn, Aufg. 2)",
                                "W, Seilkraft F, Beschleunigung a (Aufg. 3)", "v am Fuss, Auslaufstrecke (Aufg. 4)",
                                "Epot, Ekin, W, P, F = m*a: Rest leer" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Arbeit und Energie (AB6)", it, ds, 5, sel);
        if (sel < 0) return;
        if (sel == 4) { rechner(LS_MECHANIK); continue; }
        field_t f[4];
        neu();
        if (sel == 0) {
            F(f, 0, "Masse m (kg)"); F(f, 1, "Fadenlaenge l (m)"); F(f, 2, "Auslenkung dx (m)");
            if (!form(it[0], "z.B. 200m kg, 1 m, 30c", NULL, f, 3, 0)) continue;
            et5_pendel(&OUT, f[0].val, f[1].val, f[2].val);
        } else if (sel == 1) {
            F(f, 0, "Masse m (kg)"); F(f, 1, "Hoehe h (m)"); F(f, 2, "Startgeschw. v0 (m/s)");
            if (!form(it[1], "z.B. 50m kg, 80c, v0 leer", NULL, f, 3, 0)) continue;
            et5_energie(&OUT, f[0].val, f[1].val, f[2].val);
        } else if (sel == 2) {
            F(f, 0, "Masse m (kg)"); F(f, 1, "Strecke s (m)"); F(f, 2, "Endgeschw. v (m/s)");
            if (!form(it[2], "aus der Ruhe nach oben", "z.B. 2000, 50, 10", f, 3, 0)) continue;
            et5_aufzug(&OUT, f[0].val, f[1].val, f[2].val);
        } else {
            F(f, 0, "Anfangsgeschw. v0"); F(f, 1, "Hoehe h (m)"); F(f, 2, "Laenge sA (m)"); F(f, 3, "Reibungszahl mu");
            if (!form(it[3], "geneigte Ebene, dann waagerecht", "z.B. 1, 3, 60, 0.01", f, 4, 0)) continue;
            et5_ablaufberg(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
        }
        results(it[sel]);
    }
}

static void bereich_ab7(void)
{
    static const char *it[] = { "Bergfahrt: Hubarbeit, Leistung", "Wasserkraftwerk: Volumen", "Antriebsleistung P = F*v",
                                "Pumpe: Wirkungsgrad, Motor", "Lastprofil (Turbine)", "Wirkungsgrad-Kette" };
    static const char *ds[] = { "Steigung in %, Strecke, Zeit (Aufg. 1)", "Wasser je Sekunde aus P und h (Aufg. 2)",
                                "n Triebwerke, Schub, km/h (Aufg. 3)", "Liter je Zeit, Hoehe, eta1, eta2",
                                "Pab, eta, Stunden -> Wzu, Wab, eta", "eta_ges = eta1*eta2*..." };
    int sel = 0;
    for (;;) {
        sel = menu_d("Leistung + Wirkungsgrad (AB7)", it, ds, 6, sel);
        if (sel < 0) return;
        field_t f[5];
        if (sel == 0) {
            F(f, 0, "Masse m (kg)"); F(f, 1, "Strecke s (m)"); F(f, 2, "Steigung in %"); F(f, 3, "Zeit t (s)");
            if (!form(it[0], "z.B. 900, 4k, 10, 360", NULL, f, 4, 0)) continue;
            neu(); et5_steigung(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
        } else if (sel == 1) {
            F(f, 0, "Leistung P (W)"); F(f, 1, "Fallhoehe h (m)"); F(f, 2, "Zeit t (s, leer = 1)"); F(f, 3, "eta (leer = ohne)");
            if (!form(it[1], "z.B. 50M W, 3 m", NULL, f, 4, 0)) continue;
            neu(); et5_wasserkraft(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
        } else if (sel == 2) {
            F(f, 0, "Anzahl Antriebe"); F(f, 1, "Kraft je Antrieb (N)"); F(f, 2, "Geschw. v (km/h)");
            if (!form(it[2], "z.B. 2, 60k, 850", NULL, f, 3, 0)) continue;
            neu(); et5_antrieb(&OUT, (int)(f[0].val + 0.5), f[1].val, f[2].val);
        } else if (sel == 3) {
            F(f, 0, "Wasser V (Liter)"); F(f, 1, "Zeit t (s)"); F(f, 2, "Hoehe h (m)"); F(f, 3, "eta Motor"); F(f, 4, "eta Pumpe");
            if (!form(it[3], "z.B. 200 l in 60 s auf 40 m,", "eta 0.85 und 0.8", f, 5, 0)) continue;
            neu(); et5_pumpe(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val);
        } else if (sel == 4) {
            int n = ask_anzahl(it[4], "Lastfaelle (1-5)", 1, 5);
            if (!n) continue;
            static const char *LB[15] = { "Pab1 (W)", "eta1 (leer=Diagr.)", "t1 (h)", "Pab2 (W)", "eta2 (leer=Diagr.)", "t2 (h)",
                                          "Pab3 (W)", "eta3 (leer=Diagr.)", "t3 (h)", "Pab4 (W)", "eta4 (leer=Diagr.)", "t4 (h)",
                                          "Pab5 (W)", "eta5 (leer=Diagr.)", "t5 (h)" };
            field_t g[15];
            for (int i = 0; i < 3 * n; i++) F(g, i, LB[i]);
            if (!form(it[4], "je Fall Pab, eta, Stunden", "z.B. 40k, 0.7, 5 und 60k, 0.8, 3", g, 3 * n, 0)) continue;
            double P[5], e[5], t[5];
            for (int i = 0; i < n; i++) { P[i] = g[3 * i].val; e[i] = g[3 * i + 1].val; t[i] = g[3 * i + 2].val; }
            neu(); et5_lastprofil(&OUT, n, P, e, t);
        } else {
            int n = ask_anzahl(it[5], "Anzahl Stufen (2-6)", 2, 6);
            if (!n) continue;
            static const char *LE[8] = { "eta1", "eta2", "eta3", "eta4", "eta5", "eta6", "Pab (W, leer=ohne)", "Pzu (W, leer=ohne)" };
            field_t g[8];
            for (int i = 0; i < n; i++) F(g, i, LE[i]);
            F(g, n, LE[6]); F(g, n + 1, LE[7]);
            if (!form(it[5], "Wirkungsgrade als Zahl (0.9)", NULL, g, n + 2, 0)) continue;
            double e[6];
            for (int i = 0; i < n; i++) e[i] = g[i].val;
            neu(); et5_kette(&OUT, n, e, g[n].val, g[n + 1].val);
        }
        results(it[sel]);
    }
}

static void bereich_theorie(void)
{
    int n = et5_theorie(NULL, 0);
    static const char *it[12];
    for (int i = 0; i < n && i < 12; i++) it[i] = et5_theorie_titel(i);
    int sel = 0;
    for (;;) {
        sel = menu("Theorie / Fragen zum Text", it, n, sel);
        if (sel < 0) return;
        neu(); et5_theorie(&OUT, sel);
        results(it[sel]);
    }
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;
    g_fh = h;
    /* gespeichert werden: Gedaechtnis, letztes Ergebnis mit Grafik und Titel */
    g_block(&OUT, sizeof OUT);
    g_block(&GRAF, sizeof GRAF);
    g_block(LETZT, sizeof LETZT);
    g_start("\\\\fls0\\ETLF5.sav", 0x45544C35);
    g_out_pruefen(&OUT);
    static const char *items[] = {
        "Magnetkreis / Spule (Rechner)", "Spulen: Induktivitaet L", "Kennlinien + Eisenverluste", "Luftspalt / mu_eff",
        "Kraefte im Magnetfeld", "Induktion", "Arbeit und Energie (AB6)", "Leistung + Wirkungsgrad (AB7)",
        "Theorie / Fragen zum Text", "Formelsammlung", "Letztes Ergebnis anzeigen",
    };
    static const char *desc[] = {
        "Theta, H, B, Phi, L, Rm, Polkraft: Rest leer",
        "Zylinder, Ring, Eisenkern (+Spalt), Leitungen",
        "B-H-Kurven, M800/M330, PFe, Strom erhoehen",
        "mu_eff, Spaltlaenge s, gescherte Kennlinie",
        "Leiter im Feld, 2 Leiter, Lorentz, Haltemagnet",
        "Phi(t)-Diagramm, u = N*dPhi/dt, Generator",
        "Pendel, Energieerhaltung, Aufzug, Ablaufberg",
        "Bergfahrt, Wasserkraft, Pumpe, Turbine",
        "Antworten zu den Fragen, Werkstoffe",
        "Die wichtigsten Formeln von LF5",
        "auch nach MENU, Ausschalten oder App-Wechsel",
    };
    int sel = 0;
    for (;;) {
        sel = menu_d("ETLF5 - Magnetfeld + Energie", items, desc, 11, sel);
        if (sel < 0) { g_speichern(); return 1; }
        switch (sel) {
        case 0: rechner(LS_MAGNET); break;
        case 1: bereich_spulen(); break;
        case 2: bereich_kennlinien(); break;
        case 3: bereich_luftspalt(); break;
        case 4: bereich_kraefte(); break;
        case 5: bereich_induktion(); break;
        case 6: bereich_ab6(); break;
        case 7: bereich_ab7(); break;
        case 8: bereich_theorie(); break;
        case 9: neu(); et5_formeln(&OUT); results("Formelsammlung"); break;
        case 10:
            if (OUT.n == 0) { neu(); et5_formeln(&OUT); results("Noch kein Ergebnis - Formeln"); }
            else results(LETZT[0] ? LETZT : "Letztes Ergebnis");
            break;
        }
    }
}
