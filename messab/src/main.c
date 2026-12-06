/* ETLF2 (frueher MESSAB) - Messabweichung und Messunsicherheit, Add-in fuer Casio fx-CG50 (gint / fxSDK)
 * Deckt das ganze Skript "3 Messabweichung und Messunsicherheit" ab:
 * Rechnungen mit Rechenweg, Grafiken (Histogramm, Normalverteilung) und Theorie.
 * Die Rechnungen stehen in mcore.c (am PC testbar), out_t kommt aus ../src/core.c. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "mcore.h"
#include "geraet.h"     /* ../common: Tasten (MENU, Aus), Gedaechtnis, Datei */
#include "mathe.h"      /* ../common: Brueche, Hochzahlen, Wurzeln im Rechenweg */

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(18, 6, 2)
#define COL_HEAD   C_RGB(18, 6, 2)
#define COL_RES    C_RGB(2, 9, 22)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(0, 13, 6)
#define COL_HL     C_RGB(31, 26, 22)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)
#define COL_SAEULE C_RGB(21, 26, 29)     /* Histogramm-Balken hellblau */
#define COL_RAND   C_RGB(4, 10, 16)
#define COL_KURVE  C_RGB(26, 4, 2)
#define COL_FLAECHE C_RGB(31, 22, 17)

static int LH = 14;     /* Zeilenhoehe, wird aus der Schrift berechnet */
static int FH = 11;     /* Schrifthoehe */

static out_t OUT;

/* Welche Grafik gehoert zum aktuellen Rechenweg (F1) */
enum { GR_KEINE = 0, GR_HIST, GR_NORMAL };
static int GR = GR_KEINE;
static hist_t HIST;
static struct { double mu, sig, a, b; } NV;   /* Normalverteilung: mu, sigma, Bereich a..b */
#define NMU NV.mu
#define NSIG NV.sig
#define NA NV.a
#define NB NV.b   /* Normalverteilung: mu, sigma, Bereich a..b */

static int textw(const char *s)
{
    int w, h;
    dsize(s, NULL, &w, &h);
    return w;
}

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

static void hint(const char *s)
{
    dtext(5, DHEIGHT - LH - 1, COL_INFO, s);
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

/* ---------------- Auswahlmenue ---------------- */
/* Rueckgabe: Index 0..n-1 oder -1 (EXIT) */
static int menu(const char *ttl, const char **items, int n, int sel)
{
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
        hint("Pfeile+EXE oder Ziffer waehlen   EXIT: zurueck");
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

/* ---------------- Eingabemaske ---------------- */
typedef struct {
    const char *label;
    char buf[48];
    double val;
    int term;           /* 1 = Formel mit x1..x4 erlaubt */
} field_t;

/* Text, den eine Taste in ein Feld schreibt */
static const char *keytext(key_event_t e, int term)
{
    static char d[2];
    int k = keydigit(e.key);
    if (k >= 0) { d[0] = (char)('0' + k); d[1] = 0; return d; }
    switch (e.key) {
    case KEY_DOT: return ".";
    case KEY_NEG: return "-";
    case KEY_MINUS: return "-";
    case KEY_PLUS: return "+";
    case KEY_MUL: return "*";
    case KEY_DIV: return "/";
    case KEY_LEFTP: return "(";
    case KEY_RIGHTP: return ")";
    case KEY_POWER: return "^";
    case KEY_SQUARE: return e.shift ? "sqrt(" : "^2";
    case KEY_EXP: return e.shift ? "pi" : "E";
    case KEY_SIN: return "sin(";
    case KEY_COS: return "cos(";
    case KEY_TAN: return "tan(";
    case KEY_LN: return e.shift ? "exp(" : "ln(";
    case KEY_LOG: return "log(";
    case KEY_XOT: return term ? "x" : NULL;
    }
    return NULL;
}

/* Feld pruefen. Rueckgabe NULL = ok, sonst Fehlertext */
static const char *check_field(field_t *f)
{
    if (f->term) {
        static const double probe[4] = { 1.1, 1.2, 1.3, 1.4 };
        double y;
        if (m_vars(f->buf) < 1) return "Formel braucht x1 (Taste X,T dann 1).";
        if (m_eval(f->buf, probe, &y) == 1) return "Formel nicht lesbar - bitte pruefen.";
        return NULL;
    }
    int r = m_eval(f->buf, NULL, &f->val);
    if (r == 1) return "Bitte eine Zahl eingeben (z.B. -2.5 oder 1/3).";
    if (r == 2) return "Rechenfehler in diesem Feld.";
    if (r == 3) return "Hier keine Variable x eingeben.";
    return NULL;
}

/* Rueckgabe 1 = bestaetigt, 0 = abgebrochen. Felder werden vorher geleert. */
static int form(const char *ttl, const char *h1, const char *h2, field_t *f, int n)
{
    int cur = 0, pos;
    const char *err = NULL;
    for (int i = 0; i < n; i++) { f[i].buf[0] = 0; mem_holen(ttl, f[i].label, f[i].buf, sizeof f[i].buf); }
    pos = (int)strlen(f[0].buf);
    for (;;) {
        dclear(C_WHITE);
        title(ttl);
        int y = LH + 8;
        if (h1) { dtext(5, y, COL_INFO, h1); y += LH; }
        if (h2) { dtext(5, y, COL_INFO, h2); y += LH; }
        y += 3;
        int rowh = LH + 7;
        int maxrows = (DHEIGHT - y - LH - 8) / rowh;
        int off = cur >= maxrows ? cur - maxrows + 1 : 0;
        for (int i = off; i < n && i < off + maxrows; i++) {
            int yy = y + (i - off) * rowh;
            int bx = f[i].term ? 40 : 150;
            dtext(5, yy + 3, C_BLACK, f[i].label);
            drect_border(bx, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE,
                         1, i == cur ? COL_HEAD : COL_INFO);
            /* zu langen Text vorne abschneiden, damit der Cursor sichtbar bleibt */
            int p0 = 0, cp = i == cur ? pos : (int)strlen(f[i].buf);
            while (p0 < cp && g_cursor_x(f[i].buf + p0, cp - p0) > DWIDTH - 6 - bx - 10) p0++;
            dtext(bx + 4, yy + 3, C_BLACK, f[i].buf + p0);
            if (i == cur) {
                int cx = bx + 4 + g_cursor_x(f[i].buf + p0, pos - p0);
                drect(cx, yy + 2, cx + 1, yy + rowh - 5, C_BLACK);
            }
        }
        if (n > maxrows) {
            char pos[16], t[8];
            itoa_s(cur + 1, pos); strcat(pos, "/");
            itoa_s(n, t); strcat(pos, t);
            dtext_opt(DWIDTH - 6, LH + 8, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, pos, -1);
        }
        if (err) dtext(5, DHEIGHT - LH - 1, COL_RES, err);
        else hint("EXE weiter  <- -> Cursor  DEL  AC leeren");
        dupdate();

        key_event_t e = taste();
        err = NULL;
        const char *t = keytext(e, f[cur].term);
        if (t) { g_einfuegen(f[cur].buf, sizeof f[cur].buf, &pos, t); continue; }
        if (g_feld_taste(f[cur].buf, &pos, e.key)) continue;
        switch (e.key) {
        case KEY_XOT: err = "Hier keine Variable x eingeben."; break;
        case KEY_UP: if (cur > 0) { cur--; pos = (int)strlen(f[cur].buf); } break;
        case KEY_DOWN: if (cur < n - 1) { cur++; pos = (int)strlen(f[cur].buf); } break;
        case KEY_EXIT: return 0;
        case KEY_EXE:
            if ((err = check_field(&f[cur]))) break;
            if (cur < n - 1) { cur++; pos = (int)strlen(f[cur].buf); break; }
            for (int i = 0; i < n; i++)
                if (check_field(&f[i])) { cur = i; pos = (int)strlen(f[cur].buf); err = "Feld ist leer oder falsch."; break; }
            if (!err) { for (int i = 0; i < n; i++) mem_merken(ttl, f[i].label, f[i].buf); return 1; }
            break;
        }
    }
}

/* ---------------- Grafik-Helfer ---------------- */
static void zahl(double v, char *b) { gfmt(v, b, 0); }

/* Histogramm (Folie 14/15), optional mit Normalverteilungskurve (Folie 16) */
static void grafik_hist(void)
{
    hist_t *h = &HIST;
    int kurve = h->normal, absolut = 0;
    for (;;) {
        double xmin = h->lo[0], xmax = h->hi[h->k - 1];
        if (kurve && h->normal) {
            if (h->mu - 3 * h->s < xmin) xmin = h->mu - 3 * h->s;
            if (h->mu + 3 * h->s > xmax) xmax = h->mu + 3 * h->s;
        }
        double ymax = 0;
        for (int i = 0; i < h->k; i++) {
            double v = absolut ? h->habs[i] : h->hrel[i];
            if (v > ymax) ymax = v;
        }
        double peak = 0;
        if (kurve && h->normal) {
            peak = 1 / (m_sqrt(2 * 3.14159265358979) * h->s);
            if (absolut) peak *= h->n;
            if (peak > ymax) ymax = peak;
        }
        if (ymax <= 0) ymax = 1;
        ymax *= 1.12;

        int gx0 = 8, gx1 = DWIDTH - 8, gy0 = LH + 22, gy1 = DHEIGHT - LH - 22;
        #define GX(x) (gx0 + (int)(((x) - xmin) / (xmax - xmin) * (gx1 - gx0)))
        #define GY(y) (gy1 - (int)((y) / ymax * (gy1 - gy0)))
        dclear(C_WHITE);
        title(absolut ? "Histogramm: h_abs = nk / b" : "Histogramm: h_rel = nk / (n*b)");
        /* Balken */
        for (int i = 0; i < h->k; i++) {
            double v = absolut ? h->habs[i] : h->hrel[i];
            int x0 = GX(h->lo[i]), x1 = GX(h->hi[i]), y = GY(v);
            if (v > 0) drect_border(x0, y, x1, gy1, COL_SAEULE, 1, COL_RAND);
            char t[8];
            itoa_s(h->cnt[i], t);       /* Anzahl ueber dem Balken */
            if (x1 - x0 > textw(t) + 1) dtext_opt((x0 + x1) / 2, y - FH - 1, COL_RAND, C_NONE, DTEXT_CENTER, DTEXT_TOP, t, -1);
        }
        /* Grundlinie */
        dline(gx0, gy1, gx1, gy1, C_BLACK);
        /* Normalverteilungskurve */
        if (kurve && h->normal) {
            int last = -1;
            for (int px = gx0; px <= gx1; px++) {
                double x = xmin + (xmax - xmin) * (px - gx0) / (gx1 - gx0);
                double z = (x - h->mu) / h->s;
                double f = m_exp(-0.5 * z * z) / (m_sqrt(2 * 3.14159265358979) * h->s);
                if (absolut) f *= h->n;
                int py = GY(f);
                if (last >= 0) { dline(px - 1, last, px, py, COL_KURVE); dline(px - 1, last + 1, px, py + 1, COL_KURVE); }
                last = py;
            }
            int xm = GX(h->mu);
            for (int y = gy0; y < gy1; y += 4) dline(xm, y, xm, y + 1, COL_KURVE);
            dtext_opt(xm, gy0 - FH - 1, COL_KURVE, C_NONE, DTEXT_CENTER, DTEXT_TOP, "mu", -1);
            int xs1 = GX(h->mu - h->s), xs2 = GX(h->mu + h->s);
            dline(xs1, gy1 - 4, xs1, gy1 + 4, COL_KURVE);
            dline(xs2, gy1 - 4, xs2, gy1 + 4, COL_KURVE);
        }
        /* x-Beschriftung: Klassengrenzen, solange Platz ist */
        int lastx = -1000;
        for (int i = 0; i <= h->k; i++) {
            double xv = i < h->k ? h->lo[i] : h->hi[h->k - 1];
            int px = GX(xv);
            char t[24];
            zahl(xv, t);
            int w = textw(t);
            dline(px, gy1, px, gy1 + 2, C_BLACK);
            if (px - w / 2 > lastx + 4 && px + w / 2 < DWIDTH) {
                dtext_opt(px, gy1 + 4, C_BLACK, C_NONE, DTEXT_CENTER, DTEXT_TOP, t, -1);
                lastx = px + w / 2;
            }
        }
        /* y-Maximum */
        {
            char t[24], l[32];
            zahl(ymax / 1.12, t);
            strcpy(l, "max "); strcat(l, t);
            dtext(gx0, LH + 6, COL_INFO, l);
        }
        #undef GX
        #undef GY
        if (h->normal) fkey(0, kurve ? "KURVE-" : "KURVE+");
        fkey(1, absolut ? "h_rel" : "h_abs");
        fkey(5, "ZURUECK");
        dupdate();

        key_event_t e = taste();
        if (e.key == KEY_F1 && h->normal) kurve = !kurve;
        else if (e.key == KEY_F2) absolut = !absolut;
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

/* Glockenkurve mit ausgefuellter Flaeche P(a < x <= b) (Folie 20) */
static void grafik_normal(void)
{
    const double PI = 3.14159265358979;
    double xmin = NMU - 4 * NSIG, xmax = NMU + 4 * NSIG;
    double peak = 1 / (m_sqrt(2 * PI) * NSIG), ymax = peak * 1.2;
    int gx0 = 8, gx1 = DWIDTH - 8, gy0 = LH + 22, gy1 = DHEIGHT - LH - 24;
    #define GX(x) (gx0 + (int)(((x) - xmin) / (xmax - xmin) * (gx1 - gx0)))
    #define GY(y) (gy1 - (int)((y) / ymax * (gy1 - gy0)))
    dclear(C_WHITE);
    title("Normalverteilung f(x)");
    /* Flaeche zwischen a und b ausfuellen */
    for (int px = gx0; px <= gx1; px++) {
        double x = xmin + (xmax - xmin) * (px - gx0) / (gx1 - gx0);
        if (x <= NA || x > NB) continue;
        double z = (x - NMU) / NSIG;
        dline(px, GY(m_exp(-0.5 * z * z) / (m_sqrt(2 * PI) * NSIG)), px, gy1, COL_FLAECHE);
    }
    /* Kurve */
    int last = -1;
    for (int px = gx0; px <= gx1; px++) {
        double x = xmin + (xmax - xmin) * (px - gx0) / (gx1 - gx0);
        double z = (x - NMU) / NSIG;
        int py = GY(m_exp(-0.5 * z * z) / (m_sqrt(2 * PI) * NSIG));
        if (last >= 0) { dline(px - 1, last, px, py, COL_KURVE); dline(px - 1, last + 1, px, py + 1, COL_KURVE); }
        last = py;
    }
    dline(gx0, gy1, gx1, gy1, C_BLACK);
    /* Markierungen mu, +-1..3 sigma */
    static const char *LAB[7] = { "-3s", "-2s", "-s", "mu", "+s", "+2s", "+3s" };
    for (int k = -3; k <= 3; k++) {
        int px = GX(NMU + k * NSIG);
        dline(px, gy1, px, gy1 + 3, C_BLACK);
        dtext_opt(px, gy1 + 5, k ? C_BLACK : COL_KURVE, C_NONE, DTEXT_CENTER, DTEXT_TOP, LAB[k + 3], -1);
    }
    for (int y = GY(peak); y < gy1; y += 4) dline(GX(NMU), y, GX(NMU), y + 1, COL_INFO);
    /* Grenzen a und b */
    if (NA > xmin) { int px = GX(NA); dline(px, gy0, px, gy1, COL_RES); dtext(px + 2, gy0, COL_RES, "a"); }
    if (NB < xmax) { int px = GX(NB); dline(px, gy0, px, gy1, COL_RES); dtext(px - 8, gy0, COL_RES, "b"); }
    /* Wahrscheinlichkeit */
    {
        double p = m_phi((NB - NMU) / NSIG) - m_phi((NA - NMU) / NSIG);
        char t[24], l[48];
        zahl(p * 100, t);
        strcpy(l, "P(a < x <= b) = "); strcat(l, t); strcat(l, " %");
        dtext(gx0, LH + 6, COL_RES, l);
        char m[24], s[24];
        zahl(NMU, m); zahl(NSIG, s);
        strcpy(l, "mu="); strcat(l, m); strcat(l, "  s="); strcat(l, s);
        dtext_opt(gx1, LH + 6, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, l, -1);
    }
    #undef GX
    #undef GY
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

static void results(const char *ttl)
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
        int grafik = (GR == GR_HIST && HIST.k > 0) || GR == GR_NORMAL;
        if (grafik) fkey(0, "GRAFIK");
        fkey(5, "MENUE");
        dupdate();

        key_event_t e = taste();
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) { if (top + vis < nrows) top++; }
        else if (e.key == KEY_LEFT) top -= vis > 1 ? vis - 1 : 1;
        else if (e.key == KEY_RIGHT) { if (top + vis < nrows) top += vis > 1 ? vis - 1 : 1; }
        else if (e.key == KEY_F1 && grafik) { if (GR == GR_HIST) grafik_hist(); else grafik_normal(); }
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

/* ---------------- Messwerte abfragen ---------------- */
/* Fragt die Anzahl n ab. Rueckgabe n (2..MAXWERTE), 0 = abgebrochen, -1 = ungueltig */
static int ask_n(const char *ttl)
{
    field_t fn[1] = { { "Anzahl n (2-40)", "", 0, 0 } };
    if (!form(ttl, "Wie viele Messwerte?", "z.B. 4 Werte: 20.9 24.4 18.7 22.4", fn, 1)) return 0;
    int n = (int)(fn[0].val + 0.5);
    if (n < 2 || n > MAXWERTE) {
        out_clear(&OUT);
        mt_statistik(&OUT, NULL, 0);   /* zeigt nur die Fehlermeldung */
        results(ttl);
        return -1;
    }
    return n;
}

static int ask_werte(int n, double *v)
{
    static char lab[MAXWERTE][8];
    static field_t f[MAXWERTE];
    for (int i = 0; i < n; i++) {
        strcpy(lab[i], "x");
        char t[6]; itoa_s(i + 1, t); strcat(lab[i], t);
        f[i].label = lab[i];
        f[i].term = 0;
    }
    if (!form("Messwerte eingeben", "Alle Werte in derselben Einheit,", "Pfeile: Feld wechseln", f, n)) return 0;
    for (int i = 0; i < n; i++) v[i] = f[i].val;
    return 1;
}

static int ask_niveau(void)
{
    static const char *vitems[VN_ANZAHL] = { "68.26 % (Standardunsicherheit)", "90 %", "95 % (Technik meist)",
                                             "98 %", "99 %", "99.5 %", "99.73 %" };
    return menu("Vertrauensniveau 1-alpha", vitems, VN_ANZAHL, VN_95);
}

/* ---------------- 1: Messabweichung ---------------- */
static void bereich_abweichung(void)
{
    static const char *it[] = { "Abs./rel. Messabweichung", "Vollstaendiges Messergebnis",
                                "Laborkabel (Leitungswiderstand)", "Strom-/spannungsrichtig messen",
                                "Laengenausdehnung (Massband)", "Kalibrierung mit 2 Punkten" };
    int sel = 0;
    for (;;) {
        sel = menu("Messabweichung", it, 6, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        if (sel == 0) {
            field_t f[2] = { { "Messwert x", "", 0, 0 }, { "richtiger Wert xR", "", 0, 0 } };
            if (!form("Abs./rel. Messabweichung", "z.B. Shunt: Messgeraet 0.212 Ohm,", "Kalibrierlabor 0.207 Ohm", f, 2)) continue;
            mt_abweichung(&OUT, f[0].val, f[1].val);
            results("Messabweichung");
        } else if (sel == 1) {
            field_t f[3] = { { "Messwert x", "", 0, 0 }, { "bek. syst. Abw.", "", 0, 0 }, { "Unsicherheit u", "", 0, 0 } };
            if (!form("Vollstaendiges Messergebnis", "korrigiert +- Messunsicherheit", "syst. Abw. mit Vorzeichen (0 = keine)", f, 3)) continue;
            mt_vollstaendig(&OUT, f[0].val, f[1].val, f[2].val);
            results("Vollstaendiges Messergebnis");
        } else if (sel == 2) {
            field_t f[6] = { { "Spannung U (V)", "", 0, 0 }, { "Strom I (A)", "", 0, 0 }, { "Kabellaenge je (m)", "", 0, 0 },
                             { "Querschnitt (mm^2)", "", 0, 0 }, { "rho (0=Kupfer)", "", 0, 0 }, { "Anzahl Kabel (0=2)", "", 0, 0 } };
            if (!form(it[2], "Uebung Aufg. 1: 3.378 V, 0.1 A,", "2 m, 0.5 mm^2, rho 0.0175, 2 Kabel", f, 6)) continue;
            mt_leitung(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
            results(it[2]);
        } else if (sel == 3) {
            static const char *art[] = { "stromrichtig (A direkt vor R)", "spannungsrichtig (V direkt an R)" };
            int a = menu("Welche Schaltung?", art, 2, 0);
            if (a < 0) continue;
            field_t f[4] = { { "Spannung U (V)", "", 0, 0 }, { "Strom I (A)", "", 0, 0 }, { "RA Amperemeter", "", 0, 0 }, { "RV Voltmeter", "", 0, 0 } };
            if (!form(art[a], "Uebung Aufg. 2: 1.25 V, 0.2 A,", "RA = 0.5 Ohm, RV = 150 Ohm", f, 4)) continue;
            mt_schaltung(&OUT, a, f[0].val, f[1].val, f[2].val, f[3].val);
            results(art[a]);
        } else if (sel == 4) {
            field_t f[4] = { { "Laenge L0", "", 0, 0 }, { "alpha (1/K)", "", 0, 0 }, { "Temperatur T", "", 0, 0 }, { "Bezug T0", "", 0, 0 } };
            if (!form(it[4], "Uebung Aufg. 3: 15 m, 16E-6,", "40 C, T0 = 20 C", f, 4)) continue;
            mt_laenge(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            results(it[4]);
        } else {
            field_t f[5] = { { "Referenz 1 (wahr)", "", 0, 0 }, { "Anzeige 1", "", 0, 0 }, { "Referenz 2 (wahr)", "", 0, 0 },
                             { "Anzeige 2", "", 0, 0 }, { "Messwert (Anzeige)", "", 0, 0 } };
            if (!form(it[5], "Uebung Aufg. 4: 0 -> -0.8, 100 -> 98.2,", "Messwert 52", f, 5)) continue;
            mt_kalib(&OUT, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val);
            results(it[5]);
        }
    }
}

/* ---------------- 2: Statistik ---------------- */
static void bereich_statistik(void)
{
    static const char *it[] = { "Mittelwert mu, sigma und s", "Vertrauensbereich aus Messwerten",
                                "Vertrauensbereich aus x_quer, s, n", "Histogramm aus Messwerten",
                                "Histogramm mit eigenen Klassen", "Histogramm: Werte + Grenzen",
                                "Wahrscheinlichkeit aus Histogramm", "Zentraler Grenzwertsatz (Wuerfel)" };
    int sel = 0;
    double v[MAXWERTE];
    for (;;) {
        sel = menu("Statistik + Messreihe", it, 8, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        if (sel == 0) {
            int n = ask_n("Mittelwert, sigma, s");
            if (n <= 0 || !ask_werte(n, v)) continue;
            mt_statistik(&OUT, v, n);
            results("mu, sigma und s");
        } else if (sel == 1) {
            int n = ask_n("Messreihe");
            if (n <= 0) continue;
            int vn = ask_niveau();
            if (vn < 0 || !ask_werte(n, v)) continue;
            mt_messreihe(&OUT, v, n, vn, &HIST);
            GR = GR_HIST;
            results("Messreihe");
        } else if (sel == 2) {
            field_t f[3] = { { "Mittelwert x_quer", "", 0, 0 }, { "Standardabw. s", "", 0, 0 }, { "Anzahl n", "", 0, 0 } };
            if (!form("Vertrauensbereich", "aus bekannten Kennwerten", "u = t/sqrt(n) * s", f, 3)) continue;
            int vn = ask_niveau();
            if (vn < 0) continue;
            mt_vertrauen(&OUT, f[0].val, f[1].val, (int)(f[2].val + 0.5), vn);
            results("Vertrauensbereich");
        } else if (sel == 3) {
            int n = ask_n("Histogramm");
            if (n <= 0 || !ask_werte(n, v)) continue;
            mt_histogramm(&OUT, v, n, &HIST);
            GR = GR_HIST;
            results("Histogramm (Folie 14)");
        } else if (sel == 5) {
            int n = ask_n("Histogramm mit Grenzen");
            if (n <= 0 || !ask_werte(n, v)) continue;
            field_t fk[2] = { { "Anzahl Klassen", "", 0, 0 }, { "Regel 0/1/2", "", 0, 0 } };
            if (!form("Klassen", "Regel: 0 = [a,b)  1 = (a,b]", "2 = zur Mitte hin geschlossen (Uebung)", fk, 2)) continue;
            int k = (int)(fk[0].val + 0.5);
            if (k < 1 || k > 12) continue;
            static char lg[13][12];
            static field_t g[13];
            for (int i = 0; i <= k; i++) {
                char t[6]; strcpy(lg[i], "Grenze "); itoa_s(i + 1, t); strcat(lg[i], t);
                g[i].label = lg[i]; g[i].term = 0;
            }
            if (!form("Klassengrenzen", "aufsteigend, k Klassen = k+1 Grenzen", "z.B. 9.6 9.8 9.95 10.05 10.2 10.4", g, k + 1)) continue;
            double gr[13];
            for (int i = 0; i <= k; i++) gr[i] = g[i].val;
            mt_klassen_werte(&OUT, v, n, k, gr, (int)(fk[1].val + 0.5), &HIST);
            GR = GR_HIST;
            results("Histogramm mit Grenzen");
        } else if (sel == 6) {
            field_t f[2] = { { "von a", "", 0, 0 }, { "bis b", "", 0, 0 } };
            if (!form(it[6], "nutzt das letzte Histogramm", "z.B. 9.8 bis 10.2", f, 2)) continue;
            mt_hist_p(&OUT, &HIST, f[0].val, f[1].val);
            results(it[6]);
        } else if (sel == 7) {
            field_t f[1] = { { "Anzahl Wuerfel (1-6)", "", 0, 0 } };
            if (!form(it[7], "Augensumme von n Wuerfeln", "F1 im Ergebnis: Histogramm", f, 1)) continue;
            mt_wuerfel(&OUT, (int)(f[0].val + 0.5), &HIST);
            GR = GR_HIST;
            results(it[7]);
        } else {
            field_t fk[1] = { { "Anzahl Klassen", "", 0, 0 } };
            if (!form("Eigene Klassen (Folie 15)", "Klassen duerfen verschieden breit sein", "z.B. 3 Klassen", fk, 1)) continue;
            int k = (int)(fk[0].val + 0.5);
            if (k < 1 || k > MAXKLASSEN) {
                mt_klassen(&OUT, k, NULL, NULL, NULL, NULL);
                results("Histogramm");
                continue;
            }
            static char lab[3 * MAXKLASSEN][16];
            static field_t f[3 * MAXKLASSEN];
            static const char *SUF[3] = { " von", " bis", " Anzahl" };
            for (int i = 0; i < 3 * k; i++) {
                char t[6];
                strcpy(lab[i], "K");
                itoa_s(i / 3 + 1, t); strcat(lab[i], t); strcat(lab[i], SUF[i % 3]);
                f[i].label = lab[i];
                f[i].term = 0;
            }
            if (!form("Eigene Klassen (Folie 15)", "je Klasse: untere, obere Grenze, Anzahl",
                      "z.B. 1955 1970 3 / 1970 1980 7 / ...", f, 3 * k)) continue;
            double lo[MAXKLASSEN], hi[MAXKLASSEN], cnt[MAXKLASSEN];
            for (int i = 0; i < k; i++) { lo[i] = f[3 * i].val; hi[i] = f[3 * i + 1].val; cnt[i] = f[3 * i + 2].val; }
            mt_klassen(&OUT, k, lo, hi, cnt, &HIST);
            GR = GR_HIST;
            results("Haeufigkeitsdichte");
        }
    }
}

/* ---------------- 3: Normalverteilung ---------------- */
static void bereich_normal(void)
{
    static const char *it[] = { "Wahrscheinlichkeit P(a<x<=b)", "Bereich zu einer Wahrscheinlichkeit" };
    int sel = 0;
    for (;;) {
        sel = menu("Normalverteilung (Folie 19-20)", it, 2, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        if (sel == 0) {
            field_t f[4] = { { "mu", "", 0, 0 }, { "sigma", "", 0, 0 }, { "a (untere Grenze)", "", 0, 0 }, { "b (obere Grenze)", "", 0, 0 } };
            if (!form("P(a < x <= b)", "z.B. mu=21.6, sigma=2.4, a=19.2, b=24", "'kleiner als b': a = -1E99 (EXP-Taste)", f, 4)) continue;
            if (!mt_normal_p(&OUT, f[0].val, f[1].val, f[2].val, f[3].val)) {
                NMU = f[0].val; NSIG = f[1].val; NA = f[2].val; NB = f[3].val; GR = GR_NORMAL;
            }
            results("Normalverteilung");
        } else {
            field_t f[3] = { { "mu", "", 0, 0 }, { "sigma", "", 0, 0 }, { "Anteil in %", "", 0, 0 } };
            if (!form("Bereich mu +- k*sigma", "In welchem Bereich liegen", "z.B. 95 % der Werte?", f, 3)) continue;
            if (!mt_normal_bereich(&OUT, f[0].val, f[1].val, f[2].val)) {
                double k = m_phi_inv(0.5 + f[2].val / 200);
                NMU = f[0].val; NSIG = f[1].val; NA = NMU - k * NSIG; NB = NMU + k * NSIG; GR = GR_NORMAL;
            }
            results("Normalverteilung");
        }
    }
}

/* ---------------- 4: Fehlerfortpflanzung ---------------- */
static void fort_formel(void)
{
    field_t ff[1] = { { "y =", "", 0, 1 } };
    if (!form("Eigene Formel y = f(x1..x4)", "x1..x4: Taste X,T dann Ziffer. sin cos tan ln",
              "SHIFT x^2 = sqrt(  SHIFT EXP = pi  Grad!", ff, 1)) return;
    int nv = m_vars(ff[0].buf);
    static char lab[8][16];
    field_t f[8];
    for (int i = 0; i < 2 * nv; i++) {
        char t[4];
        itoa_s(i / 2 + 1, t);
        strcpy(lab[i], i % 2 ? "dx" : "x");
        strcat(lab[i], t);
        if (i % 2) { strcat(lab[i], " bzw. u"); strcat(lab[i], t); }
        f[i].label = lab[i];
        f[i].term = 0;
    }
    if (!form("Werte und Abweichungen", "dx mit Vorzeichen (syst.),", "fuer u wird der Betrag genommen", f, 2 * nv)) return;
    double x[4] = { 0, 0, 0, 0 }, d[4] = { 0, 0, 0, 0 };
    for (int i = 0; i < nv; i++) { x[i] = f[2 * i].val; d[i] = f[2 * i + 1].val; }
    mt_formel(&OUT, ff[0].buf, x, d);
    results("Fehlerfortpflanzung");
}

static void bereich_fort(void)
{
    static const char *it[] = { "Eigene Formel y=f(x1..x4)", "Summe y = x1 + x2", "Differenz y = x1 - x2",
                                "Produkt y = x1 * x2", "Quotient y = x1 / x2", "Potenz y = x^n",
                                "Sinus y = sin x", "Kosinus y = cos x", "Totales Differential (Steigungen)" };
    int sel = 0;
    for (;;) {
        sel = menu("Fehlerfortpflanzung (Folie 10-26)", it, 9, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        if (sel == 0) { fort_formel(); continue; }
        if (sel == 8) {
            field_t f[6] = { { "Steigung 1 (25%=0.25)", "", 0, 0 }, { "dx1", "", 0, 0 }, { "Steigung 2", "", 0, 0 },
                             { "dx2", "", 0, 0 }, { "Steigung 3 (0=ohne)", "", 0, 0 }, { "dx3", "", 0, 0 } };
            if (!form(it[8], "dz = Summe Steigung * dx", "z.B. 0.25, 10 und 0.1, 5", f, 6)) continue;
            double g[3], d[3];
            for (int i = 0; i < 3; i++) { g[i] = f[2 * i].val; d[i] = f[2 * i + 1].val; }
            mt_totdiff(&OUT, (g[2] != 0 || d[2] != 0) ? 3 : 2, g, d);
            results(it[8]);
            continue;
        }
        int op = sel - 1;
        const char *h1 = "dx = Abweichung mit Vorzeichen";
        const char *h2 = "(fuer u wird der Betrag genommen)";
        if (op <= OP_QUOT) {
            field_t f[4] = { { "x1", "", 0, 0 }, { "dx1 bzw. u1", "", 0, 0 }, { "x2", "", 0, 0 }, { "dx2 bzw. u2", "", 0, 0 } };
            if (!form(it[sel], h1, h2, f, 4)) continue;
            mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, f[2].val, f[3].val, 0);
        } else if (op == OP_POT) {
            field_t f[3] = { { "x", "", 0, 0 }, { "dx bzw. u", "", 0, 0 }, { "Exponent n", "", 0, 0 } };
            if (!form(it[sel], h1, "z.B. P = U^2/R: n = 2", f, 3)) continue;
            mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, 0, 0, f[2].val);
        } else {
            field_t f[2] = { { "x in Grad", "", 0, 0 }, { "dx in Grad", "", 0, 0 } };
            if (!form(it[sel], "Winkel und Abweichung in Grad", "(wird ins Bogenmass umgerechnet)", f, 2)) continue;
            mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, 0, 0, 0);
        }
        results(OP_NAME[op]);
    }
}

/* ---------------- 5: Messgeraete ---------------- */
static void bereich_geraete(void)
{
    static const char *it[] = { "Genauigkeitsklasse", "Fehlergrenze G (auch unsymm.)", "Digitalanzeige (Stellen)" };
    int sel = 0;
    for (;;) {
        sel = menu("Messgeraete (Folie 28-32)", it, 3, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        if (sel == 0) {
            field_t f[4] = { { "Klasse (z.B. 1.5)", "", 0, 0 }, { "Endwert oben", "", 0, 0 },
                             { "Endwert unten", "", 0, 0 }, { "Messwert (0=ohne)", "", 0, 0 } };
            if (!form("Genauigkeitsklasse", "Endwert unten = 0, wenn der Nullpunkt", "am Rand liegt (z.B. 0...10 V)", f, 4)) continue;
            mt_klasse(&OUT, f[0].val, f[1].val, f[2].val, f[3].val);
            results("Genauigkeitsklasse");
        } else if (sel == 1) {
            field_t f[3] = { { "Messwert x_m", "", 0, 0 }, { "G_U (unten)", "", 0, 0 }, { "G_O (oben)", "", 0, 0 } };
            if (!form("Fehlergrenze", "symmetrisch: G_U = G_O = G", NULL, f, 3)) continue;
            mt_grenze(&OUT, f[0].val, f[1].val, f[2].val);
            results("Fehlergrenze");
        } else {
            field_t f[2] = { { "ganze Stellen", "", 0, 0 }, { "Zusatz (0/1/2)", "", 0, 0 } };
            if (!form("Digitalanzeige", "Zusatz: 0 = keiner, 1 = 1/2, 2 = 3/4", "z.B. 3 1/2 Stellen: 3 und 1", f, 2)) continue;
            mt_anzeige(&OUT, (int)(f[0].val + 0.5), (int)(f[1].val + 0.5));
            results("Digitalanzeige");
        }
    }
}

/* ---------------- 6: Theorie ---------------- */
static void bereich_theorie(void)
{
    int sel = 0;
    for (;;) {
        sel = menu("Theorie aus den Folien", THEORIE_NAME, THEORIE_SEITEN, sel);
        if (sel < 0) return;
        out_clear(&OUT); GR = GR_KEINE;
        mt_theorie(&OUT, sel);
        results(THEORIE_NAME[sel]);
    }
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;
    g_fh = h;
    /* gespeichert: Gedaechtnis, letztes Ergebnis mit Grafikdaten und Titel */
    g_block(&OUT, sizeof OUT);
    g_block(&HIST, sizeof HIST);
    g_block(&NV, sizeof NV);
    g_block(&GR, sizeof GR);
    g_block(LETZT, sizeof LETZT);
    g_start("\\\\fls0\\MESSAB.sav", 0x4D455342);
    g_out_pruefen(&OUT);

    static const char *items[] = {
        "Messabweichung", "Statistik + Messreihe", "Normalverteilung", "Fehlerfortpflanzung",
        "Messgeraete", "Theorie (Folien)", "Formelsammlung", "Letztes Ergebnis anzeigen",
    };
    int sel = 0;
    for (;;) {
        sel = menu("ETLF2 - Messabweichung", items, 8, sel);
        if (sel < 0) { g_speichern(); return 1; }
        switch (sel) {
        case 0: bereich_abweichung(); break;
        case 1: bereich_statistik(); break;
        case 2: bereich_normal(); break;
        case 3: bereich_fort(); break;
        case 4: bereich_geraete(); break;
        case 5: bereich_theorie(); break;
        case 6: out_clear(&OUT); GR = GR_KEINE; mt_formeln(&OUT); results("Formelsammlung"); break;
        case 7:
            if (OUT.n == 0) { GR = GR_KEINE; mt_formeln(&OUT); results("Noch kein Ergebnis - Formeln"); }
            else results(LETZT[0] ? LETZT : "Letztes Ergebnis");
            break;
        }
    }
}
