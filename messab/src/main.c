/* MESSAB - Messabweichung und Messunsicherheit, Add-in fuer Casio fx-CG50 (gint / fxSDK)
 * Oberflaeche wie QUADFKT: Menue, Eingabemaske, Rechenweg zum Scrollen.
 * Die Rechnungen stehen in mcore.c (am PC testbar), der Zahlen-Leser expr_eval in ../src/core.c. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "mcore.h"

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(18, 6, 2)
#define COL_HEAD   C_RGB(18, 6, 2)
#define COL_RES    C_RGB(2, 9, 22)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(0, 13, 6)
#define COL_HL     C_RGB(31, 26, 22)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)

static int LH = 14;     /* Zeilenhoehe, wird aus der Schrift berechnet */
static int FH = 11;     /* Schrifthoehe */

static out_t OUT;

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

static void fkey6(const char *label)
{
    int y = DHEIGHT - LH - 4, x0 = 5 * 66;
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

        key_event_t e = getkey();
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
    char buf[32];
    double val;
} field_t;

static const char *keytext(int key)
{
    static char d[2];
    int k = keydigit(key);
    if (k >= 0) { d[0] = (char)('0' + k); d[1] = 0; return d; }
    switch (key) {
    case KEY_DOT: return ".";
    case KEY_NEG: return "-";
    case KEY_MINUS: return "-";
    case KEY_PLUS: return "+";
    case KEY_MUL: return "*";
    case KEY_DIV: return "/";
    case KEY_LEFTP: return "(";
    case KEY_RIGHTP: return ")";
    case KEY_SQUARE: return "^2";
    case KEY_POWER: return "^";
    }
    return NULL;
}

/* Alle Felder sind Zahlen (auch Rechnungen wie 1/3 oder 2.5*4 erlaubt).
 * Rueckgabe 1 = bestaetigt, 0 = abgebrochen */
static int form(const char *ttl, const char *h1, const char *h2, field_t *f, int n)
{
    int cur = 0;
    const char *err = NULL;
    for (int i = 0; i < n; i++) f[i].buf[0] = 0;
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
            dtext(5, yy + 3, C_BLACK, f[i].label);
            int bx = 150;
            drect_border(bx, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE,
                         1, i == cur ? COL_HEAD : COL_INFO);
            dtext(bx + 4, yy + 3, C_BLACK, f[i].buf);
            if (i == cur) {
                int cx = bx + 4 + textw(f[i].buf);
                drect(cx + 1, yy + 2, cx + 2, yy + rowh - 5, C_BLACK);
            }
        }
        if (n > maxrows) {
            char pos[16];
            itoa_s(cur + 1, pos); strcat(pos, "/");
            char t[8]; itoa_s(n, t); strcat(pos, t);
            dtext_opt(DWIDTH - 6, LH + 8, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, pos, -1);
        }
        if (err) dtext(5, DHEIGHT - LH - 1, COL_RES, err);
        else hint("EXE: weiter  DEL/AC: loeschen  EXIT: zurueck");
        dupdate();

        key_event_t e = getkey();
        err = NULL;
        size_t len = strlen(f[cur].buf);
        const char *t = keytext(e.key);
        if (t) {
            if (len + strlen(t) < sizeof(f[cur].buf)) strcat(f[cur].buf, t);
            continue;
        }
        switch (e.key) {
        case KEY_DEL:
            if (len >= 2 && f[cur].buf[len - 2] == '^' && f[cur].buf[len - 1] == '2') f[cur].buf[len - 2] = 0;
            else if (len) f[cur].buf[len - 1] = 0;
            break;
        case KEY_ACON: f[cur].buf[0] = 0; break;
        case KEY_UP: if (cur > 0) cur--; break;
        case KEY_DOWN: if (cur < n - 1) cur++; break;
        case KEY_EXIT: return 0;
        case KEY_EXE:
            if (expr_eval(f[cur].buf, 0, &f[cur].val)) { err = "Bitte eine Zahl eingeben (z.B. -2.5 oder 1/3)."; break; }
            if (cur < n - 1) { cur++; break; }
            for (int i = 0; i < n; i++)
                if (expr_eval(f[i].buf, 0, &f[i].val)) { cur = i; err = "Feld ist leer oder falsch."; break; }
            if (!err) return 1;
            break;
        }
    }
}

/* ---------------- Rechenweg anzeigen ---------------- */
typedef struct { short li, off, len; } row_t;
static row_t ROWS[MAXLINES * 2];
static int NROWS;

static void build_rows(void)
{
    int maxw = DWIDTH - 16;
    NROWS = 0;
    for (int i = 0; i < OUT.n && NROWS < MAXLINES * 2; i++) {
        const char *s = OUT.l[i].t;
        int ind = OUT.l[i].kind == L_HEAD ? 0 : 6;
        int len = (int)strlen(s), pos = 0;
        if (len == 0) { ROWS[NROWS++] = (row_t){ (short)i, 0, 0 }; continue; }
        while (pos < len && NROWS < MAXLINES * 2) {
            char tmp[LINELEN];
            int take = len - pos;
            for (;;) {
                memcpy(tmp, s + pos, take); tmp[take] = 0;
                if (textw(tmp) <= maxw - ind || take <= 1) break;
                take--;
            }
            ROWS[NROWS++] = (row_t){ (short)i, (short)pos, (short)take };
            pos += take;
        }
    }
}

static void results(const char *ttl)
{
    build_rows();
    int top = 0;
    for (;;) {
        int y0 = LH + 7, rowh = LH;
        int vis = (DHEIGHT - y0 - LH - 6) / rowh;
        if (top > NROWS - vis) top = NROWS - vis;
        if (top < 0) top = 0;
        dclear(C_WHITE);
        title(ttl);
        for (int r = top; r < NROWS && r < top + vis; r++) {
            line_t *l = &OUT.l[ROWS[r].li];
            char tmp[LINELEN];
            memcpy(tmp, l->t + ROWS[r].off, ROWS[r].len);
            tmp[ROWS[r].len] = 0;
            int y = y0 + (r - top) * rowh;
            int col = C_BLACK, x = 12;
            switch (l->kind) {
            case L_HEAD:
                col = COL_HEAD; x = 4;
                if (ROWS[r].off == 0) drect(4, y + FH + 1, 4 + textw(tmp), y + FH + 1, COL_HEAD);
                break;
            case L_RESULT: col = COL_RES; break;
            case L_INFO: col = COL_INFO; break;
            case L_FORMULA: col = COL_FORM; break;
            }
            dtext(x, y, col, tmp);
        }
        if (NROWS > vis) {   /* Scrollbalken */
            int h = DHEIGHT - y0 - LH - 8;
            int bh = h * vis / NROWS; if (bh < 8) bh = 8;
            int by = y0 + (h - bh) * top / (NROWS - vis);
            drect(DWIDTH - 4, y0, DWIDTH - 2, y0 + h, COL_GRID);
            drect(DWIDTH - 4, by, DWIDTH - 2, by + bh, COL_HEAD);
        }
        hint("Pfeile: blaettern");
        fkey6("MENUE");
        dupdate();

        key_event_t e = getkey();
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) top++;
        else if (e.key == KEY_LEFT) top -= vis - 1;
        else if (e.key == KEY_RIGHT) top += vis - 1;
        else if (e.key == KEY_EXIT || e.key == KEY_F6 || e.key == KEY_EXE) return;
    }
}

/* ---------------- Aufgaben ---------------- */
static void do_abweichung(void)
{
    field_t f[2] = { { "Messwert x", "", 0 }, { "richtiger Wert xR", "", 0 } };
    if (!form("Abs./rel. Messabweichung", "z.B. Shunt: Messgeraet 0.212 Ohm,", "Kalibrierlabor 0.207 Ohm", f, 2)) return;
    mt_abweichung(&OUT, f[0].val, f[1].val);
    results("Messabweichung");
}

/* Fragt die Anzahl n ab. Rueckgabe n (2..MAXWERTE), 0 = abgebrochen, -1 = ungueltig */
static int ask_n(const char *ttl)
{
    field_t fn[1] = { { "Anzahl n (2-40)", "", 0 } };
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

/* Fragt n Messwerte ab. Rueckgabe 1 = ok */
static int ask_werte(int n, double *v)
{
    static char lab[MAXWERTE][8];
    static field_t f[MAXWERTE];
    for (int i = 0; i < n; i++) {
        strcpy(lab[i], "x");
        char t[6]; itoa_s(i + 1, t); strcat(lab[i], t);
        f[i].label = lab[i];
    }
    if (!form("Messwerte eingeben", "Alle Werte in derselben Einheit,", "Pfeile: Feld wechseln", f, n)) return 0;
    for (int i = 0; i < n; i++) v[i] = f[i].val;
    return 1;
}

static void do_statistik(void)
{
    int n = ask_n("Mittelwert, sigma, s");
    if (n <= 0) return;
    double v[MAXWERTE];
    if (!ask_werte(n, v)) return;
    mt_statistik(&OUT, v, n);
    results("mu, sigma und s");
}

static void do_messreihe(void)
{
    int n = ask_n("Messreihe");
    if (n <= 0) return;
    static const char *vitems[VN_ANZAHL] = { "68.3 %", "95 % (Technik meist)", "99 %", "99.73 %" };
    int vn = menu("Vertrauensniveau 1-alpha", vitems, VN_ANZAHL, VN_95);
    if (vn < 0) return;
    double v[MAXWERTE];
    if (!ask_werte(n, v)) return;
    mt_messreihe(&OUT, v, n, vn);
    results("Messreihe");
}

static void do_fortpflanzung(void)
{
    static const char *items[OP_ANZAHL] = { "Summe y = x1 + x2", "Differenz y = x1 - x2", "Produkt y = x1 * x2",
                                            "Quotient y = x1 / x2", "Potenz y = x^n", "Sinus y = sin x",
                                            "Kosinus y = cos x" };
    int op = menu("Fehlerfortpflanzung", items, OP_ANZAHL, 0);
    if (op < 0) return;
    const char *h1 = "dx = Abweichung mit Vorzeichen";
    const char *h2 = "(fuer u wird der Betrag genommen)";
    if (op <= OP_QUOT) {
        field_t f[4] = { { "x1", "", 0 }, { "dx1 bzw. u1", "", 0 }, { "x2", "", 0 }, { "dx2 bzw. u2", "", 0 } };
        if (!form(items[op], h1, h2, f, 4)) return;
        mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, f[2].val, f[3].val, 0);
    } else if (op == OP_POT) {
        field_t f[3] = { { "x", "", 0 }, { "dx bzw. u", "", 0 }, { "Exponent n", "", 0 } };
        if (!form(items[op], h1, "z.B. P = U^2/R: n = 2", f, 3)) return;
        mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, 0, 0, f[2].val);
    } else {
        field_t f[2] = { { "x in Grad", "", 0 }, { "dx in Grad", "", 0 } };
        if (!form(items[op], "Winkel und Abweichung in Grad", "(wird ins Bogenmass umgerechnet)", f, 2)) return;
        mt_fortpflanzung(&OUT, op, f[0].val, f[1].val, 0, 0, 0);
    }
    results(OP_NAME[op]);
}

static void do_klasse(void)
{
    field_t f[3] = { { "Klasse (z.B. 1.5)", "", 0 }, { "Messbereichsende", "", 0 }, { "Messwert (0=ohne)", "", 0 } };
    if (!form("Genauigkeitsklasse", "Fehlergrenze eines Zeigermessgeraets", "z.B. Klasse 1.5, Bereich 10 V, 4 V", f, 3)) return;
    mt_klasse(&OUT, f[0].val, f[1].val, f[2].val);
    results("Genauigkeitsklasse");
}

static void do_anzeige(void)
{
    field_t f[2] = { { "ganze Stellen", "", 0 }, { "Zusatz (0/1/2)", "", 0 } };
    if (!form("Digitalanzeige", "Zusatz: 0 = keiner, 1 = 1/2, 2 = 3/4", "z.B. 3 1/2 Stellen: 3 und 1", f, 2)) return;
    mt_anzeige(&OUT, (int)(f[0].val + 0.5), (int)(f[1].val + 0.5));
    results("Digitalanzeige");
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;

    static const char *items[] = {
        "Abs./rel. Messabweichung", "Mittelwert mu, sigma und s", "Messreihe + Vertrauensbereich",
        "Fehlerfortpflanzung", "Genauigkeitsklasse", "Digitalanzeige (Stellen)", "Formelsammlung",
    };
    int sel = 0;
    for (;;) {
        sel = menu("MESSAB - Messabweichung", items, 7, sel);
        if (sel < 0) return 1;
        out_clear(&OUT);
        switch (sel) {
        case 0: do_abweichung(); break;
        case 1: do_statistik(); break;
        case 2: do_messreihe(); break;
        case 3: do_fortpflanzung(); break;
        case 4: do_klasse(); break;
        case 5: do_anzeige(); break;
        case 6: mt_formeln(&OUT); results("Formelsammlung"); break;
        }
    }
}
