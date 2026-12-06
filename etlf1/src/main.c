/* ETLF1 - ET Grundlagen (Lernfeld 1), Add-in fuer Casio fx-CG50 (gint / fxSDK)
 * Widerstaende, Teiler, Quellen, Leistung, Bruecke, Transistor und ein Netzwerk-Loeser.
 * Oberflaeche wie QUADFKT/MESSAB: Menue, Eingabemaske, Rechenweg, Grafik (F1).
 * Rechnungen in ecore.c (am PC testbar). */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "ecore.h"
#include "geraet.h"     /* ../common: Tasten (MENU, Aus), Gedaechtnis, Datei */
#include "mathe.h"      /* ../common: Brueche, Hochzahlen, Wurzeln im Rechenweg */

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(3, 12, 6)
#define COL_HEAD   C_RGB(3, 12, 6)
#define COL_RES    C_RGB(22, 3, 3)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(2, 9, 22)
#define COL_HL     C_RGB(24, 30, 24)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)

static const int KURVE[3] = { C_RGB(2, 8, 28), C_RGB(26, 4, 2), C_RGB(2, 18, 4) };

static int LH = 14;
static int FH = 11;
static out_t OUT;
static netz_t NZ;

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
        if (d >= 1 && d <= n) return d - 1;
        switch (e.key) {
        case KEY_UP: sel = (sel + n - 1) % n; break;
        case KEY_DOWN: sel = (sel + 1) % n; break;
        case KEY_EXE: return sel;
        case KEY_EXIT: return -1;
        }
    }
}
static int menu(const char *ttl, const char **items, int n, int sel) { return menu_d(ttl, items, NULL, n, sel); }

/* ---------------- Eingabemaske mit Einheiten-Tasten ---------------- */
typedef struct {
    const char *label;
    char buf[40];
    double val;
    int istG;
    int formel;         /* 0 = Zahl, 1 = Formel R1||R2+R3, 2 = Formel C1||C2+C3, 3 = Kapazitaet (p n u) */
} field_t;

static int FORMEL_NR = FMAXR;   /* Anzahl R fuer die Formelpruefung */

/* Gedaechtnis: letzte Eingabe je Maske und Feld (siehe geraet.h, wird mit gespeichert) */
static void mem_laden(const char *ttl, field_t *f, int n)
{
    for (int i = 0; i < n; i++) mem_holen(ttl, f[i].label, f[i].buf, sizeof f[i].buf);
}
static void mem_speichern(const char *ttl, field_t *f, int n)
{
    for (int i = 0; i < n; i++) mem_merken(ttl, f[i].label, f[i].buf);
}

static const char *keytext(key_event_t e, int formel)
{
    if (formel == 1 || formel == 2) {
        if (e.key == KEY_F1 || e.key == KEY_XOT) return formel == 1 ? "R" : "C";
        if (e.key == KEY_F2) return "||";
    }
    if (formel == 3) {          /* Kondensatorwerte: Piko, Nano, Mikro, Milli */
        if (e.key == KEY_F1) return "p";
        if (e.key == KEY_F2) return "n";
        if (e.key == KEY_F3) return "u";
        if (e.key == KEY_F4) return "m";
        if (e.key == KEY_F5) return NULL;
    }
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
    case KEY_F5: return "S";
    }
    return NULL;
}

/* Feld pruefen, NULL = ok */
static const char *pruefe(field_t *f)
{
    if (f->formel == 1 || f->formel == 2) {
        f_modus(f->formel == 2);
        int r = f_pruefe(f->buf, FORMEL_NR);
        f_modus(0);
        if (r == 1) return f->formel == 2 ? "Formel pruefen, z.B. C1||C2+C3" : "Formel pruefen, z.B. R1||R2+R3";
        if (r == 2) return f->formel == 2 ? "C-Nummer groesser als Anzahl der C" : "R-Nummer groesser als Anzahl der R";
        return NULL;
    }
    if (e_wert(f->buf, &f->val, &f->istG)) return "Zahl pruefen (z.B. 2.2k, 0.8mS, 1/3)";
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
            int yy = y + (i - off) * rowh, bx = 160;
            dtext(5, yy + 3, C_BLACK, f[i].label);
            drect_border(bx, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE, 1, i == cur ? COL_HEAD : COL_INFO);
            dtext(bx + 4, yy + 3, C_BLACK, f[i].buf);
            if (i == cur) { int cx = bx + 4 + g_cursor_x(f[i].buf, pos); drect(cx, yy + 2, cx + 1, yy + rowh - 5, C_BLACK); }
        }
        if (n > maxrows) {
            char pos[16], t[8];
            itoa_s(cur + 1, pos); strcat(pos, "/"); itoa_s(n, t); strcat(pos, t);
            dtext_opt(DWIDTH - 6, LH + 8, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, pos, -1);
        }
        if (err) dtext(5, DHEIGHT - 2 * LH - 6, COL_RES, err);
        else dtext(5, DHEIGHT - 2 * LH - 6, COL_INFO, "EXE weiter  <- -> Cursor  DEL  AC leeren");
        if (f[cur].formel == 1 || f[cur].formel == 2) { fkey(0, f[cur].formel == 1 ? "R" : "C"); fkey(1, "||"); }
        else if (f[cur].formel == 3) { fkey(0, "p"); fkey(1, "n"); fkey(2, "u"); fkey(3, "m"); }
        else { fkey(0, "k"); fkey(1, "M"); fkey(2, "m"); fkey(3, "u"); fkey(4, "S"); }
        dupdate();

        key_event_t e = taste();
        err = NULL;
        const char *t = keytext(e, f[cur].formel);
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
                if (pruefe(&f[i])) { cur = i; pos = (int)strlen(f[cur].buf); err = "Feld ist leer oder falsch."; break; }
            if (!err) { mem_speichern(ttl, f, n); return 1; }
            break;
        }
    }
}

/* ---------------- Grafik (Kurven aus GRAF) ---------------- */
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
    double xmin = g->x[0], xmax = g->x[g->np - 1], ymax = 0;
    for (int k = 0; k < g->nk; k++) for (int i = 0; i < g->np; i++) if (g->y[k][i] > ymax) ymax = g->y[k][i];
    if (g->apx >= 0 && g->apy > ymax) ymax = g->apy;
    if (ymax <= 0) ymax = 1;
    ymax *= 1.1;
    if (xmax <= xmin) xmax = xmin + 1;
    int gx0 = 36, gx1 = DWIDTH - 8, gy0 = LH + 10, gy1 = DHEIGHT - LH - 22;
    #define GX(x) (gx0 + (int)(((x) - xmin) / (xmax - xmin) * (gx1 - gx0)))
    #define GY(y) (gy1 - (int)((y) / ymax * (gy1 - gy0)))
    dclear(C_WHITE);
    title(g->titel);
    char t[24];
    /* Gitter + Beschriftung */
    double sx = schritt(xmax - xmin), sy = schritt(ymax);
    for (double v = 0; v <= ymax; v += sy) {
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
    /* Kurven */
    for (int k = 0; k < g->nk; k++) {
        int lx = -1, ly = -1;
        for (int i = 0; i < g->np; i++) {
            if (g->y[k][i] < 0) { lx = -1; continue; }
            int px = GX(g->x[i]), py = GY(g->y[k][i]);
            if (py < gy0) py = gy0;
            if (lx >= 0) { dline(lx, ly, px, py, KURVE[k]); dline(lx, ly + 1, px, py + 1, KURVE[k]); }
            lx = px; ly = py;
        }
        if (g->kname[k][0]) dtext_opt(gx1, gy0 + k * (FH + 2), KURVE[k], C_NONE, DTEXT_RIGHT, DTEXT_TOP, g->kname[k], -1);
    }
    /* Arbeitspunkte */
    if (g->apx >= 0) { int px = GX(g->apx), py = GY(g->apy); drect(px - 3, py - 3, px + 3, py + 3, C_BLACK); dtext(px + 5, py - FH - 2, C_BLACK, "AP"); }
    if (g->apx2 >= 0) { int px = GX(g->apx2), py = GY(g->apy2); drect(px - 3, py - 3, px + 3, py + 3, C_BLACK); dtext(px + 5, py - FH - 2, C_BLACK, "AP2"); }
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

/* n Felder mit Beschriftung "praefix1".."praefixn" abfragen */
static int ask_liste(const char *ttl, const char *h1, const char *praefix, int n, double *w, int *istG)
{
    static char lab[12][16];
    field_t f[12];
    for (int i = 0; i < n; i++) {
        char t[6];
        strcpy(lab[i], praefix); itoa_s(i + 1, t); strcat(lab[i], t);
        memset(&f[i], 0, sizeof f[i]);
        f[i].label = lab[i];
    }
    if (!form(ttl, h1, "Einheit per F-Taste: k M m u, S = Leitwert", f, n, 0)) return 0;
    for (int i = 0; i < n; i++) { w[i] = f[i].val; if (istG) istG[i] = f[i].istG; }
    return 1;
}

static int ask_anzahl(const char *ttl, const char *was, int mx)
{
    field_t f[1] = { { was, "", 0, 0, 0 } };
    if (!form(ttl, "Wie viele?", NULL, f, 1, 0)) return 0;
    int n = (int)(f[0].val + 0.5);
    if (n < 1 || n > mx) return 0;
    return n;
}

/* ---------------- 1: Widerstaende ---------------- */
static void bereich_widerstand(void)
{
    static const char *it[] = { "Reihenschaltung", "Parallelschaltung" };
    int sel = 0;
    for (;;) {
        sel = menu("Widerstaende (WIDUEB 1)", it, 2, sel);
        if (sel < 0) return;
        neu();
        int n = ask_anzahl(it[sel], "Anzahl (2-12)", 12);
        if (n < 1) continue;
        double w[12]; int g[12];
        if (!ask_liste(it[sel], "Widerstand (Ohm) oder Leitwert mit S", "", n, w, g)) continue;
        if (sel == 0) et_reihe(&OUT, n, w, g); else et_parallel(&OUT, n, w, g);
        results(it[sel]);
    }
}

/* ---------------- 2: Teiler ---------------- */
static void bereich_teiler(void)
{
    static const char *it[] = { "Spannungsteiler (belastet)", "Poti (einstellbarer Teiler)", "Stromteiler (Ringregel)" };
    int sel = 0;
    for (;;) {
        sel = menu("Spannungs- und Stromteiler", it, 3, sel);
        if (sel < 0) return;
        neu();
        if (sel == 0) {
            field_t f[4] = { { "U", "", 0, 0, 0 }, { "R1 (oben)", "", 0, 0, 0 }, { "R2 (unten)", "", 0, 0, 0 }, { "RL (0 = ohne)", "", 0, 0, 0 } };
            if (!form("Spannungsteiler", "U2 an R2 abgegriffen,", "RL parallel zu R2", f, 4, 0)) continue;
            et_spannungsteiler(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            results("Spannungsteiler");
        } else if (sel == 1) {
            field_t f[6] = { { "U", "", 0, 0, 0 }, { "R Poti gesamt", "", 0, 0, 0 }, { "RL (0 = ohne)", "", 0, 0, 0 }, { "k (0...1)", "", 0, 0, 0 },
                             { "Abweichung % (0=ohne)", "", 0, 0, 0 }, { "U2' gesucht (0=ohne)", "", 0, 0, 0 } };
            if (!form("Poti", "k = R2/R (Schleifer von unten)", "Abweichung -> RL,  U2' -> k", f, 6, 0)) continue;
            et_poti(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
            results("Poti");
        } else {
            field_t f[3] = { { "Gesamtstrom I", "", 0, 0, 0 }, { "R1", "", 0, 0, 0 }, { "R2", "", 0, 0, 0 } };
            if (!form("Stromteiler", "zwei parallele Zweige R1 und R2", NULL, f, 3, 0)) continue;
            et_stromteiler(&OUT, f[0].val, f[1].val, f[2].val);
            results("Stromteiler");
        }
    }
}

/* ---------------- 3: Quellen ---------------- */
static void bereich_quellen(void)
{
    static const char *it[] = { "Kenngroessen: Leerlauf + Last", "Kenngroessen: 2 Messungen", "Quellen in Reihe",
                                "Quellen parallel", "Akku-Anlage (Anzahl)", "Arbeitspunkt + U/I-Diagramm",
                                "Belastung bis Umin" };
    int sel = 0;
    for (;;) {
        sel = menu("Quellen (UebQuellen)", it, 7, sel);
        if (sel < 0) return;
        neu();
        switch (sel) {
        case 0: {
            field_t f[3] = { { "Leerlaufspannung U0", "", 0, 0, 0 }, { "Lastwiderstand RL", "", 0, 0, 0 }, { "Strom I", "", 0, 0, 0 } };
            if (!form(it[0], "z.B. 4.5 V, 10 Ohm, 370 mA", NULL, f, 3, 0)) continue;
            et_quelle_leerlauf(&OUT, f[0].val, f[1].val, f[2].val);
            break;
        }
        case 1: {
            field_t f[4] = { { "U1", "", 0, 0, 0 }, { "I1", "", 0, 0, 0 }, { "U2", "", 0, 0, 0 }, { "I2", "", 0, 0, 0 } };
            if (!form(it[1], "z.B. 10.8 V/0.1 A und 7.2 V/0.4 A", NULL, f, 4, 0)) continue;
            et_quelle_zwei(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            break;
        }
        case 2: case 3: {
            int n = ask_anzahl(it[sel], "Anzahl Quellen (2-6)", 6);
            if (n < 1) continue;
            static char lab[12][12];
            field_t f[12];
            for (int i = 0; i < 2 * n; i++) {
                char t[4]; itoa_s(i / 2 + 1, t);
                strcpy(lab[i], i % 2 ? "Ri" : "UQ"); strcat(lab[i], t);
                memset(&f[i], 0, sizeof f[i]);
                f[i].label = lab[i];
            }
            if (!form(it[sel], "je Quelle UQ und Ri", sel == 2 ? "Gegenrichtung: UQ negativ" : NULL, f, 2 * n, 0)) continue;
            double uq[6], ri[6];
            for (int i = 0; i < n; i++) { uq[i] = f[2 * i].val; ri[i] = f[2 * i + 1].val; }
            if (sel == 2) et_quellen_reihe(&OUT, n, uq, ri); else et_quellen_parallel(&OUT, n, uq, ri);
            break;
        }
        case 4: {
            field_t f[4] = { { "U je Akku", "", 0, 0, 0 }, { "Ri je Akku", "", 0, 0, 0 }, { "U gefordert", "", 0, 0, 0 }, { "Ik gefordert", "", 0, 0, 0 } };
            if (!form(it[4], "z.B. 12 V, 2 Ohm, 48 V, 30 A", NULL, f, 4, 0)) continue;
            et_akkus(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            break;
        }
        case 5: {
            field_t f[4] = { { "UQ", "", 0, 0, 0 }, { "Ri", "", 0, 0, 0 }, { "RL", "", 0, 0, 0 }, { "RL2 parallel (0=ohne)", "", 0, 0, 0 } };
            if (!form(it[5], "Grundstromkreis mit Last", NULL, f, 4, 0)) continue;
            et_arbeitspunkt(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            break;
        }
        default: {
            field_t f[4] = { { "UQ", "", 0, 0, 0 }, { "Ri", "", 0, 0, 0 }, { "Umin", "", 0, 0, 0 }, { "R vorh. Last (0=ohne)", "", 0, 0, 0 } };
            if (!form(it[6], "Wie viel Leistung, bis U auf", "Umin sinkt?", f, 4, 0)) continue;
            et_umin(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            break;
        }
        }
        results(it[sel]);
    }
}

/* ---------------- 4: Leistung ---------------- */
static void bereich_leistung(void)
{
    static const char *it[] = { "Leistung + Wirkungsgrad", "Anpassung, RL fuer P", "Verbraucher an Akku (Lampen)",
                                "Elektrische Arbeit W = P*t" };
    int sel = 0;
    for (;;) {
        sel = menu("Leistung (UebLeistung)", it, 4, sel);
        if (sel < 0) return;
        neu();
        if (sel == 0) {
            field_t f[2] = { { "UQ", "", 0, 0, 0 }, { "Ri", "", 0, 0, 0 } };
            if (!form(it[0], "Quelle", NULL, f, 2, 0)) continue;
            int n = ask_anzahl(it[0], "Verbraucher parallel (1-6)", 6);
            if (n < 1) continue;
            double rl[12];
            if (!ask_liste(it[0], "Lastwiderstaende", "RL", n, rl, NULL)) continue;
            et_leistung(&OUT, f[0].val, f[1].val, n, rl);
        } else if (sel == 1) {
            field_t f[3] = { { "UQ", "", 0, 0, 0 }, { "Ri", "", 0, 0, 0 }, { "P gefordert (0=ohne)", "", 0, 0, 0 } };
            if (!form(it[1], "z.B. 10 V, 50 Ohm, 250 mW", NULL, f, 3, 0)) continue;
            et_anpassung(&OUT, f[0].val, f[1].val, f[2].val);
        } else if (sel == 2) {
            field_t f[6] = { { "Nennspannung UN", "", 0, 0, 0 }, { "Nennleistung PN", "", 0, 0, 0 }, { "Anzahl parallel", "", 0, 0, 0 },
                             { "UQ (Leerlauf)", "", 0, 0, 0 }, { "U im Betrieb", "", 0, 0, 0 }, { "Umin (0=ohne)", "", 0, 0, 0 } };
            if (!form(it[2], "z.B. 4 Lampen 12V/3W, 12 V,", "11.92 V, Umin 11.2 V", f, 6, 0)) continue;
            int n = (int)(f[2].val + 0.5);
            if (!et_lampen(&OUT, f[0].val, f[1].val, n, f[3].val, f[4].val) && f[5].val > 0) {
                double R = f[0].val * f[0].val / f[1].val / n, I = f[4].val / R, Ri = (f[3].val - f[4].val) / I;
                et_umin(&OUT, f[3].val, Ri, f[5].val, R);
            }
        } else {
            field_t f[3] = { { "Spannung U", "", 0, 0, 0 }, { "Intervall dt in h", "", 0, 0, 0 }, { "Anzahl Messwerte", "", 0, 0, 0 } };
            if (!form(it[3], "Strom je Intervall messen", "z.B. 230 V, 0.5 h, 10 Werte", f, 3, 0)) continue;
            int n = (int)(f[2].val + 0.5);
            if (n < 1 || n > 12) continue;
            double I[12];
            if (!ask_liste(it[3], "Stroeme (mA mit F3 = m)", "I", n, I, NULL)) continue;
            et_arbeit(&OUT, f[0].val, f[1].val, n, I);
        }
        results(it[sel]);
    }
}

/* ---------------- 5: Bruecke ---------------- */
static void bereich_bruecke(void)
{
    static const char *it[] = { "Brueckenstrom I5 (Zweipoltheorie)", "R4 fuer gefordertes I5" };
    int sel = 0;
    for (;;) {
        sel = menu("Brueckenschaltung (HA)", it, 2, sel);
        if (sel < 0) return;
        neu();
        if (sel == 0) {
            field_t f[6] = { { "UQ (links +)", "", 0, 0, 0 }, { "R1 oben links", "", 0, 0, 0 }, { "R2 oben rechts", "", 0, 0, 0 },
                             { "R3 unten links", "", 0, 0, 0 }, { "R4 unten rechts", "", 0, 0, 0 }, { "R5 quer", "", 0, 0, 0 } };
            if (!form(it[0], "UQ links, 0 V rechts", NULL, f, 6, 0)) continue;
            et_bruecke(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
        } else {
            field_t f[6] = { { "UQ (links +)", "", 0, 0, 0 }, { "R1 oben links", "", 0, 0, 0 }, { "R2 oben rechts", "", 0, 0, 0 },
                             { "R3 unten links", "", 0, 0, 0 }, { "R5 quer", "", 0, 0, 0 }, { "I5 (oben->unten +)", "", 0, 0, 0 } };
            if (!form(it[1], "I5 nach unten positiv,", "nach oben negativ (z.B. -80m)", f, 6, 0)) continue;
            et_bruecke_r4(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
        }
        results(it[sel]);
    }
}

/* ---------------- 6: Netzwerk ---------------- */
static int bauteil_form(int typ, bauteil_t *b, int aendern)
{
    static const char *TT[3] = { "Widerstand R", "Spannungsquelle U", "Stromquelle I" };
    static const char *H1[3] = { "Knoten a, b (0 = Masse/Bezug)", "a = Plus-Knoten, b = Minus-Knoten",
                                 "Strom fliesst durch die Quelle" };
    static const char *H2[3] = { "Wert z.B. 2k, 0.8mS (Leitwert)", "Wert in V", "von a nach b (Pfeil zeigt auf b)" };
    field_t f[3] = { { "Knoten a", "", 0, 0, 0 }, { "Knoten b", "", 0, 0, 0 }, { typ == B_R ? "Wert (Ohm/S)" : (typ == B_U ? "Wert in V" : "Wert in A"), "", 0, 0, 0 } };
    if (aendern) {
        itoa_s(b->a, f[0].buf);
        itoa_s(b->b, f[1].buf);
        gfmt(b->w, f[2].buf, 0);
    }
    for (;;) {
        if (!form(TT[typ], H1[typ], H2[typ], f, 3, aendern)) return 0;
        int a = (int)(f[0].val + 0.5), c = (int)(f[1].val + 0.5);
        if (a < 0 || c < 0 || a >= NMAXK || c >= NMAXK || a == c) { aendern = 1; continue; }
        b->typ = typ; b->a = a; b->b = c;
        b->w = (typ == B_R && f[2].istG) ? (f[2].val ? 1 / f[2].val : 0) : f[2].val;
        return 1;
    }
}

static void netz_rechnen(void)
{
    static const char *it[] = { "Alle U, I und P", "Ersatzquelle an einem Bauteil", "Ersatzquelle an Klemmen A-B",
                                "Widerstand zwischen 2 Knoten", "Bauteilwert fuer Zielwert", "Beispiel UebZP1 laden",
                                "Alle Bauteile loeschen" };
    int sel = menu("Netzwerk: was berechnen?", it, 7, 0);
    if (sel < 0) return;
    neu();
    switch (sel) {
    case 0: nz_alles(&OUT, &NZ); results("Netzwerk"); break;
    case 1: {
        field_t f[2] = { { "Bauteil-Nr. (RL)", "", 0, 0, 0 }, { "P gefordert (0=ohne)", "", 0, 0, 0 } };
        if (!form(it[1], "Dieses Bauteil ist der Verbraucher", NULL, f, 2, 0)) return;
        nz_zweipol_bauteil(&OUT, &NZ, (int)(f[0].val + 0.5) - 1, f[1].val);
        results("Ersatzquelle");
        break;
    }
    case 2: case 3: {
        field_t f[2] = { { "Knoten A", "", 0, 0, 0 }, { "Knoten B", "", 0, 0, 0 } };
        if (!form(it[sel], "Klemmen als Knotennummern", NULL, f, 2, 0)) return;
        int A = (int)(f[0].val + 0.5), B = (int)(f[1].val + 0.5);
        if (sel == 2) nz_zweipol_klemmen(&OUT, &NZ, A, B); else nz_widerstand(&OUT, &NZ, A, B);
        results(it[sel]);
        break;
    }
    case 4: {
        field_t f[4] = { { "gesuchtes R (Nr.)", "", 0, 0, 0 }, { "Ziel an Bauteil Nr.", "", 0, 0, 0 },
                         { "0 = Strom, 1 = Spannung", "", 0, 0, 0 }, { "Zielwert", "", 0, 0, 0 } };
        if (!form(it[4], "z.B. R5 so, dass U an R3 = 0.2 V", "(mit 1-V-Quelle = Verhaeltnis 1/5)", f, 4, 0)) return;
        nz_suche(&OUT, &NZ, (int)(f[0].val + 0.5) - 1, (int)(f[1].val + 0.5) - 1, f[2].val > 0.5, f[3].val);
        results("Bauteil suchen");
        break;
    }
    case 5: nz_beispiel(&NZ); break;
    default: NZ.n = 0; break;
    }
}

static void bereich_netz(void)
{
    int sel = 0;
    for (;;) {
        WIEDER = 0;
        int rowh = LH + 2, top = LH + 8;
        int vis = (DHEIGHT - top - 2 * LH - 8) / rowh;
        if (sel >= NZ.n) sel = NZ.n - 1;
        if (sel < 0) sel = 0;
        int off = sel >= vis ? sel - vis + 1 : 0;
        dclear(C_WHITE);
        title("Netzwerk-Kontrolle: Bauteile");
        if (NZ.n == 0) {
            dtext(8, top, C_BLACK, "Noch leer. Knoten auf Papier nummerieren");
            dtext(8, top + rowh, C_BLACK, "(0 = Masse), dann Bauteile eingeben:");
            dtext(8, top + 2 * rowh, C_BLACK, "F1 Widerstand  F2 U-Quelle  F3 I-Quelle");
            dtext(8, top + 4 * rowh, COL_INFO, "Beispiel: F6 -> 'Beispiel UebZP1 laden'");
        }
        for (int i = off; i < NZ.n && i < off + vis; i++) {
            int y = top + (i - off) * rowh;
            char t[48], l[56];
            nz_text(&NZ.b[i], t);
            strcpy(l, "B"); itoa_s(i + 1, l + 1); strcat(l, ": "); strcat(l, t);
            if (i == sel) drect(0, y - 1, DWIDTH - 1, y + rowh - 2, COL_HL);
            dtext(8, y, C_BLACK, l);
        }
        dtext(5, DHEIGHT - 2 * LH - 6, COL_INFO, "EXE aendern, DEL loeschen, EXIT zurueck");
        fkey(0, "+R"); fkey(1, "+U"); fkey(2, "+I"); fkey(5, "RECHNEN");
        dupdate();
        key_event_t e = taste();
        switch (e.key) {
        case KEY_UP: if (sel > 0) sel--; break;
        case KEY_DOWN: if (sel < NZ.n - 1) sel++; break;
        case KEY_F1: case KEY_F2: case KEY_F3: {
            if (NZ.n >= NMAXB) break;
            bauteil_t b;
            int typ = e.key == KEY_F1 ? B_R : (e.key == KEY_F2 ? B_U : B_I);
            if (bauteil_form(typ, &b, 0)) { NZ.b[NZ.n++] = b; sel = NZ.n - 1; }
            break;
        }
        case KEY_EXE: if (NZ.n) bauteil_form(NZ.b[sel].typ, &NZ.b[sel], 1); break;
        case KEY_DEL:
            if (NZ.n) { for (int i = sel; i < NZ.n - 1; i++) NZ.b[i] = NZ.b[i + 1]; NZ.n--; }
            break;
        case KEY_F6: netz_rechnen(); break;
        case KEY_EXIT: return;
        }
    }
}

/* ---------------- 0: Schaltung als Formel ---------------- */
/* Anzahl und Werte R1..Rn abfragen (gemeinsames Gedaechtnis fuer alle Formel-Module) */
static int ask_rwerte(double *R)
{
    field_t fn[1] = { { "Anzahl R (1-12)", "", 0, 0, 0 } };
    if (!form("Widerstandswerte", "Wie viele Widerstaende hat die", "Schaltung? (R1, R2, ...)", fn, 1, 0)) return 0;
    int n = (int)(fn[0].val + 0.5);
    if (n < 1 || n > FMAXR) return 0;
    static const char *LAB[FMAXR] = { "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12" };
    field_t f[FMAXR];
    for (int i = 0; i < n; i++) { memset(&f[i], 0, sizeof f[i]); f[i].label = LAB[i]; }
    if (!form("Widerstandswerte", "Werte eintippen (Leitwert mit S)", "Einheit per F-Taste: k M m u S", f, n, 0)) return 0;
    for (int i = 0; i < n; i++) R[i] = f[i].istG ? (f[i].val ? 1 / f[i].val : 0) : f[i].val;
    FORMEL_NR = n;
    return n;
}

static void formel_gesamt(void)
{
    double R[FMAXR];
    int n = ask_rwerte(R);
    if (!n) return;
    field_t ff[1] = { { "R_ges =", "", 0, 0, 1 } };
    if (!form("Schaltung als Formel", "F1 = R, F2 = || (parallel), + = Reihe", "z.B. R1||R2+R3  oder (R1+R2)||R3", ff, 1, 0)) return;
    static const char *qa[] = { "nur R_ges", "Gesamtspannung U gegeben", "Gesamtstrom I gegeben" };
    static int qsel = 0;
    int q = menu("Was ist gegeben?", qa, 3, qsel);
    if (q < 0) return;
    qsel = q;
    double w = 0;
    if (q) {
        field_t fw[1] = { { q == 1 ? "U_ges" : "I_ges", "", 0, 0, 0 } };
        if (!form(qa[q], "Wert eintippen", q == 2 ? "z.B. 100m fuer 100 mA (F3 = m)" : NULL, fw, 1, 0)) return;
        w = fw[0].val;
    }
    neu();
    et_schaltung(&OUT, ff[0].buf, R, n, q, w);
    results("Schaltung als Formel");
}

static void formel_zweipol(void)
{
    double R[FMAXR];
    int n = ask_rwerte(R);
    if (!n) return;
    field_t f[7] = { { "Leerlauf-Formel", "", 0, 0, 1 }, { "Quelle U", "", 0, 0, 0 }, { "UQErs = U an R Nr.", "", 0, 0, 0 },
                     { "minus U an R Nr.", "", 0, 0, 0 }, { "Ri-Formel", "", 0, 0, 1 }, { "RL", "", 0, 0, 0 },
                     { "P gefordert (0=ohne)", "", 0, 0, 0 } };
    if (!form("Zweipoltheorie", "Leerlauf: Schaltung ohne RL mit Quelle;", "Ri-Formel: Quelle kurzgeschlossen", f, 7, 0)) return;
    neu();
    et_zweipol_formel(&OUT, R, n, f[0].buf, f[1].val, (int)(f[2].val + 0.5), (int)(f[3].val + 0.5), f[4].buf, f[5].val, f[6].val);
    results("Zweipoltheorie");
}

static void formel_hilfe(void)
{
    neu();
    static const char *T[] = {
        "#Schaltung als Formel eingeben",
        "F1 = R, Ziffer = Nummer: R1, R2, ...",
        "F2 = || (parallel), + = Reihe, Klammern",
        "|| wird zuerst gerechnet: R1||R2+R3 = (R1||R2)+R3",
        "~Beispiele:",
        "=R1+R2||R3        R1 in Reihe zu (R2||R3)",
        "=(R1+R2)||R3      (R1+R2) parallel R3",
        "=R1||(R2+R3||R4)  verschachtelt",
        "#Zweipoltheorie (Formel)",
        "1. RL abtrennen. Leerlauf-Formel = Schaltung",
        "   ohne RL, so wie die Quelle sie sieht.",
        "   UQErs = Spannung an dem R, der an den",
        "   Klemmen liegt (bei Bruecke: U an R2 minus U an R4).",
        "2. Quelle kurzschliessen, Ri-Formel so",
        "   eingeben, wie man von den Klemmen hineinschaut.",
        "3. RL eingeben: I, U, P im Grundstromkreis.",
        "~Beispiel UebZP1: R1=200 R2=120 R3=125",
        "=Leerlauf R1+R2, U=12, UQErs = U an R2",
        "=Ri-Formel R1||R2+R3, RL = 40",
        "~Beispiel Bruecke: Leerlauf (R1+R2)||(R3+R4),",
        "=UQErs = U an R2 minus U an R4, Ri = R1||R2+R3||R4",
        "#Mehrere Quellen?",
        "Dann Netzwerk-Kontrolle im Hauptmenue nutzen.",
        NULL };
    for (int i = 0; T[i]; i++) {
        int k = L_TEXT;
        const char *t = T[i];
        if (*t == '#') { k = L_HEAD; t++; } else if (*t == '=') { k = L_FORMULA; t++; } else if (*t == '~') { k = L_INFO; t++; }
        line_t *l = &OUT.l[OUT.n++];
        strncpy(l->t, t, LINELEN - 1); l->t[LINELEN - 1] = 0; l->kind = (unsigned char)k;
    }
    results("Anleitung Formel");
}

static void bereich_formel(void)
{
    static const char *it[] = { "Gesamtwiderstand + Aufteilung", "Zweipoltheorie / Ersatzquelle", "Anleitung + Beispiele" };
    static const char *ds[] = { "R_ges, Teilstroeme, Teilspannungen, Verhaeltnisse",
                                "UQErs, RiErs, IkErs, Grundstromkreis mit RL", "So tippst du die Formeln ein" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Schaltung als Formel", it, ds, 3, sel);
        if (sel < 0) return;
        if (sel == 0) formel_gesamt(); else if (sel == 1) formel_zweipol(); else formel_hilfe();
    }
}

/* ---------------- Kondensatoren ---------------- */
static int ask_cwerte(double *C)
{
    field_t fn[1] = { { "Anzahl C (1-12)", "", 0, 0, 0 } };
    if (!form("Kapazitaetswerte", "Wie viele Kondensatoren hat die", "Schaltung? (C1, C2, ...)", fn, 1, 0)) return 0;
    int n = (int)(fn[0].val + 0.5);
    if (n < 1 || n > FMAXR) return 0;
    static const char *LAB[FMAXR] = { "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "C10", "C11", "C12" };
    field_t f[FMAXR];
    for (int i = 0; i < n; i++) { memset(&f[i], 0, sizeof f[i]); f[i].label = LAB[i]; f[i].formel = 3; }
    if (!form("Kapazitaetswerte", "Werte eintippen, z.B. 680p, 2.2n", "F1 = p  F2 = n  F3 = u  F4 = m", f, n, 0)) return 0;
    for (int i = 0; i < n; i++) C[i] = f[i].val;
    FORMEL_NR = n;
    return n;
}

static void kap_formel(void)
{
    double C[FMAXR];
    int n = ask_cwerte(C);
    if (!n) return;
    field_t ff[1] = { { "C_ges =", "", 0, 0, 2 } };
    if (!form("Kondensatoren als Formel", "F1 = C, F2 = || (parallel), + = Reihe", "z.B. (C1+C2)||C3  wie bei R", ff, 1, 0)) return;
    static const char *qa[] = { "nur C_ges", "Gesamtspannung U gegeben", "Gesamtladung Q gegeben" };
    static int qsel = 1;
    int q = menu("Was ist gegeben?", qa, 3, qsel);
    if (q < 0) return;
    qsel = q;
    double w = 0;
    if (q) {
        field_t fw[1] = { { q == 1 ? "U_ges in V" : "Q in C", "", 0, 0, q == 2 ? 3 : 0 } };
        if (!form(qa[q], "Wert eintippen", q == 2 ? "z.B. 10u fuer 10 uC (F3 = u)" : NULL, fw, 1, 0)) return;
        w = fw[0].val;
    }
    neu();
    et_kondensator(&OUT, ff[0].buf, C, n, q, w);
    results("Kondensatoren");
}

static void bereich_kondensator(void)
{
    static const char *it[] = { "Schaltung als Formel (C1||C2+C3)", "Plattenkondensator", "Doppelleitung", "Koaxialleitung" };
    static const char *ds[] = { "C_ges, Ladung Q, Teilspannungen, Energie W",
                                "C = eps0*epsr*A/d", "Kapazitaet zweier paralleler Draehte",
                                "C = 2*pi*eps0*epsr*l/ln(D/d)" };
    int sel = 0;
    for (;;) {
        sel = menu_d("Kondensatoren", it, ds, 4, sel);
        if (sel < 0) return;
        if (sel == 0) { kap_formel(); continue; }
        neu();
        if (sel == 1) {
            field_t f[3] = { { "Flaeche A in cm^2", "", 0, 0, 0 }, { "Abstand d (m)", "", 0, 0, 0 }, { "epsilon r", "", 0, 0, 0 } };
            if (!form(it[1], "Laengen in m, mm mit F3 = m", "z.B. A = 100, d = 1m, epsr = 1", f, 3, 0)) continue;
            et_kap_bauform(&OUT, 0, f[0].val, f[1].val, 0, f[2].val);
        } else {
            field_t f[4] = { { "Laenge l (m)", "", 0, 0, 0 }, { sel == 2 ? "Abstand a (m)" : "Aussen D (m)", "", 0, 0, 0 },
                             { sel == 2 ? "Draht-Durchm. d (m)" : "Innen d (m)", "", 0, 0, 0 }, { "epsilon r", "", 0, 0, 0 } };
            if (!form(it[sel], "Laengen in m, mm mit F3 = m", sel == 2 ? "z.B. l=1, a=1.2m, d=0.8m, 3.2" : "z.B. l=1, D=5.23m, d=0.9m, 2.3", f, 4, 0)) continue;
            et_kap_bauform(&OUT, sel - 1, f[0].val, f[1].val, f[2].val, f[3].val);
        }
        results(it[sel]);
    }
}

/* ---------------- 7: Transistor ---------------- */
static void bereich_transistor(void)
{
    neu();
    field_t f[7] = { { "U0", "", 0, 0, 0 }, { "R1 (oben)", "", 0, 0, 0 }, { "R2 (unten)", "", 0, 0, 0 }, { "RC", "", 0, 0, 0 },
                     { "UB (Basis gg. Masse)", "", 0, 0, 0 }, { "UC (Koll. gg. Masse)", "", 0, 0, 0 }, { "UE (Emit. gg. Masse)", "", 0, 0, 0 } };
    if (!form("Transistor-Arbeitspunkt", "Spannungsteiler an der Basis,", "z.B. 12 V, 33k, 8.2k, 1k, 1.7/6/1 V", f, 7, 0)) return;
    et_transistor(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val, f[6].val);
    results("Transistor");
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;
    g_fh = h;
    /* gespeichert werden: Gedaechtnis, letztes Ergebnis mit Grafik und Titel, Netzwerk */
    g_block(&OUT, sizeof OUT);
    g_block(&GRAF, sizeof GRAF);
    g_block(&NZ, sizeof NZ);
    g_block(LETZT, sizeof LETZT);
    g_start("\\\\fls0\\ETLF1.sav", 0x45544C31);
    g_out_pruefen(&OUT);
    static const char *items[] = {
        "Schaltung als Formel (R1||R2+R3)", "Widerstaende (Reihe/Parallel)", "Spannungs- und Stromteiler",
        "Quellen", "Leistung und Anpassung", "Brueckenschaltung", "Kondensatoren", "Transistor-Arbeitspunkt",
        "Netzwerk-Kontrolle (mehrere Quellen)", "Formelsammlung", "Letztes Ergebnis anzeigen",
    };
    static const char *desc[] = {
        "Zusammenfassen + Aufteilen, Zweipoltheorie",
        "R_ges und G_ges, auch mit Leitwerten (mS)",
        "belasteter Teiler, Poti mit Kennlinie, Ringregel",
        "Ri/UQ/Ik, Reihe/Parallel, Akkus, U/I-Diagramm",
        "P, PV, eta, Anpassung, RL fuer P, Arbeit W",
        "Brueckenstrom und R4 ueber Zweipoltheorie",
        "C als Formel (C1||C2+C3), Q, W, Leitungen",
        "Stroeme, UCE, UBE und RE aus Potenzialen",
        "Knotennummern eingeben, Rechner loest alles",
        "Die wichtigsten Formeln von LF1",
        "auch nach MENU, Ausschalten oder App-Wechsel",
    };
    int sel = 0;
    for (;;) {
        sel = menu_d("ETLF1 - ET Grundlagen", items, desc, 11, sel);
        if (sel < 0) { g_speichern(); return 1; }
        switch (sel) {
        case 0: bereich_formel(); break;
        case 1: bereich_widerstand(); break;
        case 2: bereich_teiler(); break;
        case 3: bereich_quellen(); break;
        case 4: bereich_leistung(); break;
        case 5: bereich_bruecke(); break;
        case 6: bereich_kondensator(); break;
        case 7: bereich_transistor(); break;
        case 8: bereich_netz(); break;
        case 9: neu(); et_formeln(&OUT); results("Formelsammlung"); break;
        case 10:
            if (OUT.n == 0) { neu(); et_formeln(&OUT); results("Noch kein Ergebnis - Formeln"); }
            else results(LETZT[0] ? LETZT : "Letztes Ergebnis");
            break;
        }
    }
}
