/* QUADFKT - Add-in fuer Casio fx-CG50 (gint / fxSDK)
 * Oberflaeche: Menue, Eingabemasken, Rechenweg zum Scrollen, Graph mit Trace.
 * Die Rechnungen stehen in core.c (am PC testbar). */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "core.h"

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR    C_RGB(2, 9, 21)
#define COL_HEAD   C_RGB(2, 9, 22)
#define COL_RES    C_RGB(23, 3, 3)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(0, 13, 6)
#define COL_HL     C_RGB(24, 27, 31)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)
#define COL_AXIS   C_RGB(6, 6, 6)
#define COL_CURVE  C_RGB(2, 8, 28)
#define COL_LINE   C_RGB(26, 4, 4)

static int LH = 14;     /* Zeilenhoehe, wird aus der Schrift berechnet */
static int FH = 11;     /* Schrifthoehe */

static out_t OUT;
static func_t FN;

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

/* F-Tasten-Leiste wie bei den Casio-Apps. labels[i] == NULL oder "" -> leer */
static void fkeys(const char *labels[6])
{
    int y = DHEIGHT - LH - 4;
    for (int i = 0; i < 6; i++) {
        if (!labels[i] || !labels[i][0]) continue;
        int x0 = i * 66;
        drect(x0 + 1, y, x0 + 64, DHEIGHT - 1, COL_FKEY);
        dtext_opt(x0 + 33, y + 2, C_WHITE, C_NONE, DTEXT_CENTER, DTEXT_TOP, labels[i], -1);
    }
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

static int keyfunc(int key)
{
    switch (key) {
    case KEY_F1: return 1; case KEY_F2: return 2; case KEY_F3: return 3;
    case KEY_F4: return 4; case KEY_F5: return 5; case KEY_F6: return 6;
    }
    return 0;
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
            itoa_s(i + 1 == 10 ? 0 : i + 1, num);    /* Punkt 10 hat die Taste 0 */
            strcat(num, ":");
            dtext(10, y + 1, COL_HEAD, num);
            dtext(34, y + 1, C_BLACK, items[i]);
        }
        if (off > 0) dtext(DWIDTH - 14, top, COL_INFO, "^");
        if (off + vis < n) dtext(DWIDTH - 14, top + (vis - 1) * rowh, COL_INFO, "v");
        hint("Pfeile+EXE oder Ziffer waehlen   EXIT: Ende");
        dupdate();

        key_event_t e = getkey();
        int d = keydigit(e.key);
        if (d >= 1 && d <= n) return d - 1;
        if (d == 0 && n >= 10) return 9;    /* Taste 0 = Punkt 10 */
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
    int term;           /* 1 = Term mit x erlaubt, 0 = Zahl */
    char buf[48];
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
    case KEY_XOT: return "x";
    case KEY_SQUARE: return "^2";
    case KEY_POWER: return "^";
    }
    return NULL;
}

/* Rueckgabe 1 = bestaetigt, 0 = abgebrochen.
 * pre: Text, der im ersten Feld schon vorbelegt ist (oder NULL) */
static int form_pre(const char *ttl, const char *h1, const char *h2, field_t *f, int n, const char *pre)
{
    int cur = 0;
    const char *err = NULL;
    for (int i = 0; i < n; i++) f[i].buf[0] = 0;
    if (pre) {
        strncpy(f[0].buf, pre, sizeof(f[0].buf) - 1);
        f[0].buf[sizeof(f[0].buf) - 1] = 0;
        cur = n > 1 ? 1 : 0;    /* gleich im zweiten Feld anfangen */
    }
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
            int bx = 120;
            drect_border(bx, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE,
                         1, i == cur ? COL_HEAD : COL_INFO);
            dtext(bx + 4, yy + 3, C_BLACK, f[i].buf);
            if (i == cur) {
                int cx = bx + 4 + textw(f[i].buf);
                drect(cx + 1, yy + 2, cx + 2, yy + rowh - 5, C_BLACK);
            }
        }
        if (err) dtext(5, DHEIGHT - LH - 1, COL_RES, err);
        else hint("EXE: weiter  DEL/AC: loeschen  EXIT: zurueck");
        dupdate();

        key_event_t e = getkey();
        err = NULL;
        size_t len = strlen(f[cur].buf);
        const char *t = keytext(e.key);
        if (t) {
            if (!f[cur].term && t[0] == 'x') { err = "Hier nur eine Zahl eingeben."; continue; }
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
        case KEY_EXE: {
            int r;
            if (f[cur].term) {
                double dummy;
                r = expr_eval(f[cur].buf, 1.2345, &dummy);
                if (r == 1) { err = "Term nicht lesbar - bitte pruefen."; break; }
            } else {
                r = expr_eval(f[cur].buf, 0, &f[cur].val);
                if (r) { err = "Bitte eine Zahl eingeben (z.B. -2.5 oder 1/3)."; break; }
            }
            if (cur < n - 1) { cur++; break; }
            /* alle Felder pruefen, dann fertig */
            for (int i = 0; i < n; i++) {
                if (!f[i].term && expr_eval(f[i].buf, 0, &f[i].val)) { cur = i; err = "Feld ist leer oder falsch."; break; }
            }
            if (!err) return 1;
            break;
        }
        }
    }
}

/* Eingabemaske ohne Vorbelegung */
static int form(const char *ttl, const char *h1, const char *h2, field_t *f, int n)
{
    return form_pre(ttl, h1, h2, f, n, NULL);
}

/* ---------------- Graph ---------------- */
static double nice_step(double range)
{
    double r = range / 8, p = 1;
    if (r <= 0) return 1;
    while (p * 10 <= r) p *= 10;
    while (p > r) p /= 10;
    if (r / p >= 5) return 5 * p;
    if (r / p >= 2) return 2 * p;
    return p;
}

static void graph(void)
{
    func_t *f = &FN;
    double x0 = f->xs - 6, x1 = f->xs + 6;
    for (int i = 0; i < f->npts; i++) {
        if (f->px[i] - 2 < x0) x0 = f->px[i] - 2;
        if (f->px[i] + 2 > x1) x1 = f->px[i] + 2;
    }
    double y0 = 0, y1 = 0;
    double xs[4] = { x0, x1, f->xs, 0 };
    for (int i = 0; i < 4; i++) {
        double v = fval(f, xs[i]);
        if (v < y0) y0 = v;
        if (v > y1) y1 = v;
    }
    for (int i = 0; i < f->npts; i++) {
        if (f->py[i] < y0) y0 = f->py[i];
        if (f->py[i] > y1) y1 = f->py[i];
    }
    double pad = (y1 - y0) * 0.1 + 1;
    y0 -= pad; y1 += pad;

    double tx = f->xs;
    int onLine = 0, pt = 0;
    int gtop = LH + 4, gbot = DHEIGHT - LH - 6;
    for (;;) {
        int gw = DWIDTH, gh = gbot - gtop;
        #define PX(x) ((int)(((x) - x0) / (x1 - x0) * (gw - 1)))
        #define PY(y) (gtop + (int)((y1 - (y)) / (y1 - y0) * (gh - 1)))
        dclear(C_WHITE);
        title("Graph   Pfeile: Trace   +/-: Zoom");
        double sx = nice_step(x1 - x0), sy = nice_step(y1 - y0);
        for (double v = (double)(long long)(x0 / sx) * sx; v <= x1; v += sx) {
            int p = PX(v);
            if (p >= 0 && p < gw) dline(p, gtop, p, gbot, COL_GRID);
        }
        for (double v = (double)(long long)(y0 / sy) * sy; v <= y1; v += sy) {
            int p = PY(v);
            if (p >= gtop && p <= gbot) dline(0, p, gw - 1, p, COL_GRID);
        }
        if (x0 < 0 && x1 > 0) dline(PX(0), gtop, PX(0), gbot, COL_AXIS);
        if (y0 < 0 && y1 > 0) dline(0, PY(0), gw - 1, PY(0), COL_AXIS);

        int lastp = -100000;
        for (int px = 0; px < gw; px++) {
            double x = x0 + (x1 - x0) * px / (gw - 1);
            int py = PY(fval(f, x));
            if (lastp > -100000 && py > gtop - 400 && py < gbot + 400 && lastp > gtop - 400 && lastp < gbot + 400) {
                int a = lastp, b = py;
                if (a < gtop) a = gtop;
                if (a > gbot) a = gbot;
                if (b < gtop) b = gtop;
                if (b > gbot) b = gbot;
                if (!((lastp < gtop && py < gtop) || (lastp > gbot && py > gbot)))
                    dline(px - 1, a, px, b, COL_CURVE);
            }
            lastp = py;
        }
        if (f->hasline) {
            int a = PY(f->m * x0 + f->n), b = PY(f->m * x1 + f->n);
            dline(0, a, gw - 1, b, COL_LINE);
        }
        for (int i = 0; i < f->npts; i++) {
            int px = PX(f->px[i]), py = PY(f->py[i]);
            if (py >= gtop && py <= gbot) drect(px - 2, py - 2, px + 2, py + 2, C_BLACK);
        }
        /* Trace-Kreuz */
        double ty = onLine ? f->m * tx + f->n : fval(f, tx);
        int cx = PX(tx), cy = PY(ty);
        if (cy >= gtop && cy <= gbot) {
            dline(cx - 6, cy, cx + 6, cy, C_BLACK);
            dline(cx, cy - 6, cx, cy + 6, C_BLACK);
        }
        char t1[24], t2[24], line[64];
        fmtnum(tx, t1, 0); fmtnum(ty, t2, 0);
        strcpy(line, onLine ? "Gerade  x=" : "x=");
        strcat(line, t1); strcat(line, "   y="); strcat(line, t2);
        drect(0, gbot + 1, DWIDTH - 1, DHEIGHT - 1, C_WHITE);
        dtext(5, gbot + 3, C_BLACK, line);
        dtext_opt(DWIDTH - 5, gbot + 3, COL_INFO, C_NONE, DTEXT_RIGHT, DTEXT_TOP, "F1: Punkt  EXIT", -1);
        dupdate();
        #undef PX
        #undef PY

        key_event_t e = getkey();
        double step = (x1 - x0) / 100;
        switch (e.key) {
        case KEY_LEFT: tx -= step; break;
        case KEY_RIGHT: tx += step; break;
        case KEY_UP: case KEY_DOWN: if (f->hasline) onLine = !onLine; break;
        case KEY_F1:
            if (f->npts) { tx = f->px[pt % f->npts]; pt++; onLine = 0; }
            break;
        case KEY_PLUS: {
            double cxw = tx, w = (x1 - x0) / 4, cyw = (y0 + y1) / 2, h = (y1 - y0) / 4;
            x0 = cxw - w; x1 = cxw + w; y0 = cyw - h; y1 = cyw + h;
            break;
        }
        case KEY_MINUS: {
            double cxw = (x0 + x1) / 2, w = (x1 - x0), cyw = (y0 + y1) / 2, h = (y1 - y0);
            x0 = cxw - w; x1 = cxw + w; y0 = cyw - h; y1 = cyw + h;
            break;
        }
        case KEY_EXIT: case KEY_F6: case KEY_EXE: return;
        }
        if (tx < x0) tx = x0;
        if (tx > x1) tx = x1;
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

static int first_row_of_line(int li)
{
    for (int r = 0; r < NROWS; r++) if (ROWS[r].li >= li) return r;
    return NROWS ? NROWS - 1 : 0;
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
        /* Scrollbalken */
        if (NROWS > vis) {
            int h = DHEIGHT - y0 - LH - 8;
            int bh = h * vis / NROWS; if (bh < 8) bh = 8;
            int by = y0 + (h - bh) * top / (NROWS - vis);
            drect(DWIDTH - 4, y0, DWIDTH - 2, y0 + h, COL_GRID);
            drect(DWIDTH - 4, by, DWIDTH - 2, by + bh, COL_HEAD);
        }
        const char *withf[6] = { "GRAPH", "Y-WERT", "X ZU Y", "TABELLE", "", "MENUE" };
        const char *without[6] = { "", "", "", "", "", "MENUE" };
        fkeys(FN.valid ? withf : without);
        dupdate();

        key_event_t e = getkey();
        int fk = keyfunc(e.key);
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) top++;
        else if (e.key == KEY_LEFT) top -= vis - 1;
        else if (e.key == KEY_RIGHT) top += vis - 1;
        else if (e.key == KEY_EXIT || fk == 6) return;
        else if (FN.valid && fk >= 1 && fk <= 4) {
            if (fk == 1) { graph(); continue; }
            int before = OUT.n, ok = 0;
            if (fk == 2) {
                field_t f[1] = { { "x =", 0, "", 0 } };
                if (form("Y-Wert berechnen", "Gib den x-Wert ein.", NULL, f, 1))
                    ok = !task_yvalue(&OUT, &FN, f[0].val);
            } else if (fk == 3) {
                field_t f[1] = { { "y =", 0, "", 0 } };
                if (form("x-Werte zu einem y-Wert", "Gib den y-Wert ein.", NULL, f, 1))
                    ok = !task_xfory(&OUT, &FN, f[0].val);
            } else {
                field_t f[3] = { { "x von", 0, "", 0 }, { "x bis", 0, "", 0 }, { "Schritt", 0, "", 0 } };
                if (form("Wertetabelle", "Bereich und Schrittweite", NULL, f, 3))
                    ok = !task_table(&OUT, &FN, f[0].val, f[1].val, f[2].val);
            }
            build_rows();
            if (ok || OUT.n > before) top = first_row_of_line(before);
        }
    }
}

/* ---------------- Aufgaben starten ---------------- */
static void run_task(int i)
{
    out_clear(&OUT);
    memset(&FN, 0, sizeof FN);
    switch (i) {
    case 0: {
        field_t f[1] = { { "f(x) =", 1, "", 0 } };
        if (!form("Funktion eingeben", "Term so eintippen wie im Buch,", "z.B. 2(x-3)^2+6 oder (90-x)(330+6x)", f, 1)) return;
        task_term(&OUT, &FN, f[0].buf);
        results("Funktion untersuchen");
        break;
    }
    case 1: {
        field_t f[2] = { { "links", 1, "", 0 }, { "rechts", 1, "", 0 } };
        if (!form("Gleichung loesen", "Beide Seiten eintippen,", "z.B. 4x^2  =  8(x-4)^2+12", f, 2)) return;
        task_equation(&OUT, &FN, f[0].buf, f[1].buf);
        results("Gleichung loesen");
        break;
    }
    case 2: {
        field_t f[4] = { { "xs", 0, "", 0 }, { "ys", 0, "", 0 }, { "Punkt x", 0, "", 0 }, { "Punkt y", 0, "", 0 } };
        if (!form("Scheitel + Punkt", "Scheitelpunkt S(xs|ys) und", "ein weiterer Punkt P(x|y)", f, 4)) return;
        task_vertex_point(&OUT, &FN, f[0].val, f[1].val, f[2].val, f[3].val);
        results("Scheitel + Punkt");
        break;
    }
    case 3: {
        field_t f[4] = { { "x1", 0, "", 0 }, { "x2", 0, "", 0 }, { "Punkt x", 0, "", 0 }, { "Punkt y", 0, "", 0 } };
        if (!form("Nullstellen + Punkt", "Nullstellen x1, x2 und", "ein weiterer Punkt P(x|y)", f, 4)) return;
        task_roots_point(&OUT, &FN, f[0].val, f[1].val, f[2].val, f[3].val);
        results("Nullstellen + Punkt");
        break;
    }
    case 4: {
        field_t f[6] = { { "P1 x", 0, "", 0 }, { "P1 y", 0, "", 0 }, { "P2 x", 0, "", 0 },
                         { "P2 y", 0, "", 0 }, { "P3 x", 0, "", 0 }, { "P3 y", 0, "", 0 } };
        if (!form("3 Punkte", "Drei Punkte der Parabel", NULL, f, 6)) return;
        task_3points(&OUT, &FN, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val, f[5].val);
        results("3 Punkte");
        break;
    }
    case 5: {
        /* a ist vorbelegt mit 1 (Normalparabel); fuer nach unten offen -1 eintippen */
        field_t f[5] = { { "a", 0, "", 0 }, { "P1 x", 0, "", 0 }, { "P1 y", 0, "", 0 },
                         { "P2 x", 0, "", 0 }, { "P2 y", 0, "", 0 } };
        if (!form_pre("Normalparabel + 2 Punkte", "f(x)=x^2+bx+c  (a=1, nach unten: -1)",
                      "und zwei Punkte der Parabel", f, 5, "1")) return;
        task_normal_2points(&OUT, &FN, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val);
        results("Normalparabel + 2 Punkte");
        break;
    }
    case 6: {
        field_t f[5] = { { "a", 0, "", 0 }, { "b", 0, "", 0 }, { "c", 0, "", 0 }, { "m", 0, "", 0 }, { "n", 0, "", 0 } };
        if (!form("Gerade + Parabel", "Parabel y=ax^2+bx+c", "Gerade  y=mx+n", f, 5)) return;
        task_line_parabola(&OUT, &FN, f[0].val, f[1].val, f[2].val, f[3].val, f[4].val);
        results("Gerade + Parabel");
        break;
    }
    case 7: {
        field_t f[3] = { { "a", 0, "", 0 }, { "b", 0, "", 0 }, { "c", 0, "", 0 } };
        if (!form("Allgemeine Form", "f(x)=ax^2+bx+c", NULL, f, 3)) return;
        task_general(&OUT, &FN, f[0].val, f[1].val, f[2].val);
        results("Allgemeine Form");
        break;
    }
    case 8: {
        field_t f[3] = { { "a", 0, "", 0 }, { "xs", 0, "", 0 }, { "ys", 0, "", 0 } };
        if (!form("Scheitelpunktform", "f(x)=a(x-xs)^2+ys", NULL, f, 3)) return;
        task_vertexform(&OUT, &FN, f[0].val, f[1].val, f[2].val);
        results("Scheitelpunktform");
        break;
    }
    case 9: {
        field_t f[3] = { { "a", 0, "", 0 }, { "x1", 0, "", 0 }, { "x2", 0, "", 0 } };
        if (!form("Linearfaktorform", "f(x)=a(x-x1)(x-x2)", NULL, f, 3)) return;
        task_factorform(&OUT, &FN, f[0].val, f[1].val, f[2].val);
        results("Linearfaktorform");
        break;
    }
    }
}

int main(void)
{
    /* Startanzeige zur Fehlersuche: erscheint sie, laeuft gint und unser Code wurde erreicht */
    dclear(C_WHITE);
    dtext(10, 10, C_BLACK, "QUADFKT startet...");
    dupdate();

    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 4;

    static const char *items[] = {
        "Funktion eingeben", "Gleichung loesen", "Scheitel + Punkt", "Nullstellen + Punkt",
        "3 Punkte", "Normalparabel + 2 Punkte", "Gerade + Parabel", "Allgemeine Form",
        "Scheitelpunktform", "Linearfaktorform",
    };
    int sel = 0;
    for (;;) {
        sel = menu("QUADFKT - Quadratische Funktionen", items, 10, sel);
        if (sel < 0) return 1;
        run_task(sel);
    }
}
