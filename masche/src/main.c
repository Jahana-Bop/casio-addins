/* MASCHE - Maschenstromanalyse als Add-in fuer den Casio fx-CG50 (gint / fxSDK)
 * Ablauf wie im Heft: Schritt 3 (Verknuepfungen), Bauteile-Tabelle, Schritt 4
 * (Maschensaetze), dann Loesungsweg 4 bis 7. Rechnungen in mcore.c. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <string.h>
#include "mcore.h"
#include "geraet.h"     /* ../common: Tasten (MENU, SHIFT+AC, Auto-Aus) */

#define COL_BAR    C_RGB(2, 9, 21)
#define COL_HEAD   C_RGB(2, 9, 22)
#define COL_RES    C_RGB(23, 3, 3)
#define COL_INFO   C_RGB(11, 11, 12)
#define COL_FORM   C_RGB(0, 13, 6)
#define COL_HL     C_RGB(24, 27, 31)
#define COL_FKEY   C_RGB(3, 3, 4)
#define COL_GRID   C_RGB(27, 28, 29)
#define COL_PEND   C_RGB(26, 12, 0)

static int LH = 14, FH = 11;
static circuit_t CIR;
static out_t OUT;
static result_t RES;
static const char *MSG = NULL;   /* Meldung fuer die naechste Bildschirmausgabe */

/* Reihenfolge der Eingaben in Schritt 3 (fuer DEL = letztes weg) */
static signed char ORD[MAXI][MAXM];
static int ORDN[MAXI];

/* ---------------- kleine Helfer ---------------- */
static int textw(const char *s) { int w, h; dsize(s, NULL, &w, &h); return w; }

static void itoa_s(int v, char *b)
{
    char t[12]; int k = 0, p = 0;
    if (v < 0) { b[p++] = '-'; v = -v; }
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[p++] = t[--k];
    b[p] = 0;
}

static void title(const char *t)
{
    drect(0, 0, DWIDTH - 1, LH + 3, COL_BAR);
    dtext(5, 2 + (LH - FH) / 2, C_WHITE, t);
}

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

/* Hinweiszeile ueber der F-Tasten-Leiste (oder Meldung in Rot) */
static void hintline(const char *s)
{
    int y = DHEIGHT - 2 * LH - 7;
    if (MSG) { dtext(5, y, COL_RES, MSG); MSG = NULL; }
    else if (s) dtext(5, y, COL_INFO, s);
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

/* sichtbaren Bereich einer Liste so verschieben, dass cur sichtbar ist */
static int scroll_to(int cur, int off, int vis)
{
    if (cur < off) off = cur;
    if (cur >= off + vis) off = cur - vis + 1;
    if (off < 0) off = 0;
    return off;
}

/* ---------------- Auswahlmenue ---------------- */
static int menu(const char *ttl, const char **items, int n, int sel)
{
    int rowh = LH + 6, top = LH + 8;
    int vis = (DHEIGHT - top - LH - 6) / rowh, off = 0;
    for (;;) {
        off = scroll_to(sel, off, vis);
        dclear(C_WHITE);
        title(ttl);
        for (int i = off; i < n && i < off + vis; i++) {
            int y = top + (i - off) * rowh;
            if (i == sel) drect(0, y - 2, DWIDTH - 1, y + rowh - 3, COL_HL);
            char num[8];
            itoa_s(i + 1, num); strcat(num, ":");
            dtext(10, y + 1, COL_HEAD, num);
            dtext(34, y + 1, C_BLACK, items[i]);
        }
        dtext(5, DHEIGHT - LH - 1, COL_INFO, "Pfeile+EXE oder Ziffer waehlen   EXIT: Ende");
        dupdate();
        key_event_t e = taste();
        int d = keydigit(e.key);
        if (d >= 1 && d <= n) return d - 1;
        if (e.key == KEY_UP) sel = (sel + n - 1) % n;
        else if (e.key == KEY_DOWN) sel = (sel + 1) % n;
        else if (e.key == KEY_EXE) return sel;
        else if (e.key == KEY_EXIT) return -1;
    }
}

/* ---------------- Zahleneingabe (Maske) ---------------- */
typedef struct { const char *label; char buf[24]; double val; } field_t;

static const char *numkey(int key)
{
    static char d[2];
    int k = keydigit(key);
    if (k >= 0) { d[0] = (char)('0' + k); d[1] = 0; return d; }
    switch (key) {
    case KEY_DOT: return ".";
    case KEY_NEG: case KEY_MINUS: return "-";
    case KEY_PLUS: return "+";
    case KEY_MUL: return "*";
    case KEY_DIV: return "/";
    case KEY_LEFTP: return "(";
    case KEY_RIGHTP: return ")";
    }
    return NULL;
}

/* Rueckgabe 1 = bestaetigt, 0 = abgebrochen. Felder mit Startwert vorbelegen. */
static int form(const char *ttl, const char *h1, field_t *f, int n)
{
    int cur = 0;
    for (;;) {
        dclear(C_WHITE);
        title(ttl);
        int y = LH + 8;
        if (h1) { dtext(5, y, COL_INFO, h1); y += LH + 4; }
        int rowh = LH + 7;
        for (int i = 0; i < n; i++) {
            int yy = y + i * rowh;
            dtext(5, yy + 3, C_BLACK, f[i].label);
            drect_border(200, yy, DWIDTH - 6, yy + rowh - 3, i == cur ? COL_HL : C_WHITE, 1,
                         i == cur ? COL_HEAD : COL_INFO);
            dtext(204, yy + 3, C_BLACK, f[i].buf);
            if (i == cur) {
                int cx = 204 + textw(f[i].buf);
                drect(cx + 1, yy + 2, cx + 2, yy + rowh - 5, C_BLACK);
            }
        }
        hintline("EXE: weiter   DEL: loeschen   EXIT: zurueck");
        dupdate();
        key_event_t e = taste();
        size_t len = strlen(f[cur].buf);
        const char *t = numkey(e.key);
        if (t) { if (len + 1 < sizeof f[cur].buf) strcat(f[cur].buf, t); continue; }
        if (e.key == KEY_DEL) { if (len) f[cur].buf[len - 1] = 0; }
        else if (e.key == KEY_ACON) f[cur].buf[0] = 0;
        else if (e.key == KEY_UP && cur > 0) cur--;
        else if (e.key == KEY_DOWN && cur < n - 1) cur++;
        else if (e.key == KEY_EXIT) return 0;
        else if (e.key == KEY_EXE) {
            if (num_eval(f[cur].buf, &f[cur].val)) { MSG = "Bitte eine Zahl eingeben."; continue; }
            if (cur < n - 1) { cur++; continue; }
            int bad = -1;
            for (int i = 0; i < n; i++) if (num_eval(f[i].buf, &f[i].val)) { bad = i; break; }
            if (bad < 0) return 1;
            cur = bad;
            MSG = "Feld ist leer oder falsch.";
        }
    }
}

/* ---------------- Schritt 3: Verknuepfungen ---------------- */
static void link_row_text(int k, char *buf, int pend)
{
    char t[64];
    strcpy(buf, "I"); itoa_s(k + 1, t); strcat(buf, t); strcat(buf, " = ");
    str_link(&CIR, k, t); strcat(buf, t);
    if (pend) strcat(buf, pend > 0 ? (ORDN[k] ? "+IM_" : "IM_") : "-IM_");
    else if (!t[0]) strcat(buf, "?");
}

/* Rueckgabe 1 = fertig, 0 = EXIT */
static int edit_links(void)
{
    int cur = 0, off = 0, pend = 0;
    int top = LH + 8, rowh = LH + 5;
    int vis = (DHEIGHT - top - 2 * LH - 12) / rowh;
    for (;;) {
        off = scroll_to(cur, off, vis);
        dclear(C_WHITE);
        title("Schritt 3: Stroeme verknuepfen");
        for (int k = off; k < CIR.n && k < off + vis; k++) {
            int y = top + (k - off) * rowh;
            char buf[96];
            link_row_text(k, buf, k == cur ? pend : 0);
            if (k == cur) drect(0, y - 2, DWIDTH - 1, y + rowh - 3, COL_HL);
            dtext(10, y, k == cur && pend ? COL_PEND : C_BLACK, buf);
        }
        if (pend) hintline("Nummer der Masche druecken (DEL: zurueck)");
        else hintline("+/-: Masche dazu  DEL: letztes weg  EXE: naechster");
        const char *fk[6] = { "", "", "", "", "", "FERTIG" };
        fkeys(fk);
        dupdate();

        key_event_t e = taste();
        int d = keydigit(e.key);
        if (e.key == KEY_EXIT) return 0;
        if (pend) {
            if (d >= 1 && d <= CIR.m) {
                int j = d - 1;
                if (!CIR.link[cur][j] && ORDN[cur] < MAXM) ORD[cur][ORDN[cur]++] = (signed char)j;
                CIR.link[cur][j] = (signed char)pend;
                pend = 0;
            } else if (e.key == KEY_DEL) pend = 0;
            else if (d >= 0) MSG = "Diese Masche gibt es nicht.";
            continue;
        }
        if (e.key == KEY_PLUS) pend = 1;
        else if (e.key == KEY_MINUS || e.key == KEY_NEG) pend = -1;
        else if (e.key == KEY_DEL) {
            if (ORDN[cur]) CIR.link[cur][ORD[cur][--ORDN[cur]]] = 0;
        }
        else if (e.key == KEY_UP && cur > 0) cur--;
        else if (e.key == KEY_DOWN && cur < CIR.n - 1) cur++;
        else if (e.key == KEY_EXE || keyfunc(e.key) == 6) {
            int empty = -1;
            for (int k = 0; k < CIR.n; k++) if (!ORDN[k]) { empty = k; break; }
            if (e.key == KEY_EXE && cur < CIR.n - 1) {
                if (!ORDN[cur]) { MSG = "Erst eine Masche eintragen (+ oder -)."; continue; }
                cur++;
                continue;
            }
            if (empty >= 0) { cur = empty; MSG = "Dieser Strom hat noch keine Masche."; continue; }
            return 1;
        }
    }
}

/* ---------------- Bauteile-Tabelle ---------------- */
/* Zeilen: R1..Rnr, dann U1..Unu. Spalten: 0 = Wert, 1 = Strom (nur bei R) */
static int edit_table(void)
{
    int row = 0, col = 0, off = 0;
    char buf[24] = "";
    int editing = 0;
    int top = 2 * LH + 12, rowh = LH + 5;
    int vis = (DHEIGHT - top - 2 * LH - 12) / rowh;
    for (;;) {
        int rows = CIR.nr + CIR.nu;
        if (rows == 0) { CIR.nr = 1; CIR.rval[0] = 0; CIR.rcur[0] = 1; rows = 1; }
        if (row >= rows) row = rows - 1;
        int isR = row < CIR.nr;
        if (!isR) col = 0;
        off = scroll_to(row, off, vis);

        dclear(C_WHITE);
        title("Bauteile-Tabelle (Ohm, V)");
        int x0 = 10, x1 = 120, x2 = 260;
        dtext(x0, LH + 8, COL_HEAD, "Bauteil");
        dtext(x1, LH + 8, COL_HEAD, "Wert");
        dtext(x2, LH + 8, COL_HEAD, "Strom");
        dline(5, top - 4, DWIDTH - 6, top - 4, COL_HEAD);
        for (int r = off; r < rows && r < off + vis; r++) {
            int y = top + (r - off) * rowh;
            int rr = r < CIR.nr;
            char name[8], v[32], s[16];
            int idx = rr ? r : r - CIR.nr;
            strcpy(name, rr ? "R" : "U");
            itoa_s(idx + 1, v); strcat(name, v);
            fmtsig(rr ? CIR.rval[idx] : CIR.uval[idx], v, 0);
            strcat(v, rr ? " Ohm" : " V");
            if (rr) { strcpy(s, "I"); char t[8]; itoa_s(CIR.rcur[idx], t); strcat(s, t); }
            else strcpy(s, "-");
            if (r == row) {
                int cx = col == 0 ? x1 - 4 : x2 - 4, cw = col == 0 ? x2 - x1 - 8 : 90;
                drect(cx, y - 2, cx + cw, y + rowh - 3, COL_HL);
                if (editing) {
                    if (col == 0) strcpy(v, buf); else { strcpy(s, "I"); strcat(s, buf); }
                    strcat(col == 0 ? v : s, "_");
                }
            }
            dtext(x0, y, C_BLACK, name);
            dtext(x1, y, C_BLACK, v);
            dtext(x2, y, rr ? C_BLACK : COL_INFO, s);
        }
        hintline("Zahl tippen, EXE: uebernehmen  Pfeile: wechseln");
        const char *fk[6] = { "+R", "+U", "-R", "-U", "", "FERTIG" };
        fkeys(fk);
        dupdate();

        key_event_t e = taste();
        int fk_ = keyfunc(e.key);
        const char *t = numkey(e.key);
        if (t && !(col == 1 && t[0] != '-' && (t[0] < '0' || t[0] > '9'))) {
            if (!editing) { buf[0] = 0; editing = 1; }
            if (strlen(buf) + 1 < sizeof buf) strcat(buf, t);
            continue;
        }
        if (e.key == KEY_DEL) {
            if (editing && buf[0]) buf[strlen(buf) - 1] = 0;
            else editing = 0;
            continue;
        }
        if (e.key == KEY_EXIT) { if (editing) { editing = 0; continue; } return 0; }
        /* Eingabe uebernehmen, bevor sich etwas anderes aendert */
        if (editing && (e.key == KEY_EXE || e.key == KEY_UP || e.key == KEY_DOWN || e.key == KEY_LEFT
                        || e.key == KEY_RIGHT || fk_)) {
            double v;
            if (num_eval(buf, &v)) { MSG = "Keine gueltige Zahl."; editing = 0; continue; }
            if (isR && col == 0) CIR.rval[row] = v;
            else if (isR && col == 1) {
                int k = (int)v;
                if ((double)k != v || k < 1 || k > CIR.n) { MSG = "Diesen Strom gibt es nicht."; editing = 0; continue; }
                CIR.rcur[row] = k;
            } else CIR.uval[row - CIR.nr] = v;
            editing = 0;
            if (e.key == KEY_EXE) {
                if (isR && col == 0) col = 1;
                else { col = 0; if (row < rows - 1) row++; }
                continue;
            }
        }
        switch (e.key) {
        case KEY_UP: if (row > 0) row--; break;
        case KEY_DOWN: if (row < rows - 1) row++; break;
        case KEY_LEFT: col = 0; break;
        case KEY_RIGHT: if (isR) col = 1; break;
        case KEY_EXE:
            if (isR && col == 0) col = 1;
            else { col = 0; if (row < rows - 1) row++; else MSG = "Fertig? Dann F6."; }
            break;
        }
        if (fk_ == 1 && CIR.nr < MAXR) {             /* +R: neue Zeile am Ende der R */
            CIR.rval[CIR.nr] = 0; CIR.rcur[CIR.nr] = 1; CIR.nr++;
            row = CIR.nr - 1; col = 0;
        } else if (fk_ == 2 && CIR.nu < MAXU) {      /* +U */
            CIR.uval[CIR.nu++] = 0;
            row = CIR.nr + CIR.nu - 1; col = 0;
        } else if (fk_ == 3 && CIR.nr > 1) {         /* letzten R entfernen */
            CIR.nr--;
        } else if (fk_ == 4 && CIR.nu > 0) {         /* letzte U entfernen (auch aus den Maschensaetzen) */
            int q = 100 + CIR.nu;
            for (int m = 0; m < MAXM; m++) {
                int w = 0;
                for (int v = 0; v < CIR.cnt[m]; v++)
                    if (CIR.ent[m][v] != q && CIR.ent[m][v] != -q) CIR.ent[m][w++] = CIR.ent[m][v];
                CIR.cnt[m] = w;
            }
            CIR.nu--;
        } else if (fk_ == 6) return 1;
    }
}

/* ---------------- Schritt 4: Maschensaetze ---------------- */
static int edit_meshes(void)
{
    int cur = 0, off = 0, pend = 0;   /* pend: +-1 = I, +-2 = U */
    int top = LH + 8, rowh = LH + 5;
    int vis = (DHEIGHT - top - 2 * LH - 12) / rowh;
    for (;;) {
        off = scroll_to(cur, off, vis);
        dclear(C_WHITE);
        title("Schritt 4: Maschensaetze (...=0)");
        for (int e = off; e < CIR.m && e < off + vis; e++) {
            int y = top + (e - off) * rowh;
            char buf[200], t[8];
            strcpy(buf, "M"); itoa_s(e + 1, t); strcat(buf, t); strcat(buf, ": ");
            if (e == cur && pend) {
                char s[180];
                str_mesh(&CIR, e, s);
                if (CIR.cnt[e] == 0) s[0] = 0; else s[strlen(s) - 2] = 0;   /* "=0" weg */
                strcat(buf, s);
                if (pend < 0) strcat(buf, "-"); else if (CIR.cnt[e]) strcat(buf, "+");
                strcat(buf, (pend == 1 || pend == -1) ? "I_" : "U_");
            } else {
                char s[180];
                str_mesh(&CIR, e, s);
                strcat(buf, s);
            }
            if (e == cur) drect(0, y - 2, DWIDTH - 1, y + rowh - 3, COL_HL);
            dtext(10, y, e == cur && pend ? COL_PEND : C_BLACK, buf);
        }
        if (pend) hintline("Nummer druecken (0 = 10)   DEL: zurueck");
        else hintline("+/-: Strom  DEL: letztes weg  EXE: naechste");
        const char *fk[6] = { "+I", "-I", "+U", "-U", "", "RECHNEN" };
        fkeys(fk);
        dupdate();

        key_event_t ev = taste();
        int d = keydigit(ev.key), f = keyfunc(ev.key);
        if (ev.key == KEY_EXIT) return 0;
        if (pend) {
            if (ev.key == KEY_DEL) { pend = 0; continue; }
            if (d < 0) continue;
            int nr = d == 0 ? 10 : d, s = pend < 0 ? -1 : 1, isU = pend == 2 || pend == -2;
            if (isU) {
                if (nr > CIR.nu) { MSG = "Diese Quelle gibt es nicht."; pend = 0; continue; }
            } else {
                if (nr > CIR.n) { MSG = "Diesen Strom gibt es nicht."; pend = 0; continue; }
                if (!CIR.link[nr - 1][cur]) { MSG = "Strom liegt laut Schritt 3 nicht in dieser Masche!"; pend = 0; continue; }
            }
            if (CIR.cnt[cur] < MAXE) CIR.ent[cur][CIR.cnt[cur]++] = s * (isU ? 100 + nr : nr);
            pend = 0;
            continue;
        }
        if (ev.key == KEY_PLUS || f == 1) pend = 1;
        else if (ev.key == KEY_MINUS || ev.key == KEY_NEG || f == 2) pend = -1;
        else if (f == 3 || f == 4) {
            if (CIR.nu == 0) MSG = "Keine Quellen in der Tabelle.";
            else pend = f == 3 ? 2 : -2;
        }
        else if (ev.key == KEY_DEL) { if (CIR.cnt[cur]) CIR.cnt[cur]--; }
        else if (ev.key == KEY_UP && cur > 0) cur--;
        else if (ev.key == KEY_DOWN && cur < CIR.m - 1) cur++;
        else if (ev.key == KEY_EXE && cur < CIR.m - 1) {
            if (!CIR.cnt[cur]) MSG = "Dieser Maschensatz ist noch leer.";
            else cur++;
        }
        else if (ev.key == KEY_EXE || f == 6) {
            for (int e = 0; e < CIR.m; e++)
                if (!CIR.cnt[e]) { cur = e; MSG = "Dieser Maschensatz ist noch leer."; goto again; }
            return 1;
        }
    again:;
    }
}

/* ---------------- Text-Ansicht (Loesungsweg, Anleitung) ---------------- */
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
        if (!len) { ROWS[NROWS++] = (row_t){ (short)i, 0, 0 }; continue; }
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

/* Rueckgabe: gedrueckte F-Taste (1..6) oder 6 bei EXIT */
static int textview(const char *ttl, const char *fk[6])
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
            memcpy(tmp, l->t + ROWS[r].off, ROWS[r].len); tmp[ROWS[r].len] = 0;
            int y = y0 + (r - top) * rowh, col = C_BLACK, x = 12;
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
        if (NROWS > vis) {
            int h = DHEIGHT - y0 - LH - 8, bh = h * vis / NROWS;
            if (bh < 8) bh = 8;
            int by = y0 + (h - bh) * top / (NROWS - vis);
            drect(DWIDTH - 4, y0, DWIDTH - 2, y0 + h, COL_GRID);
            drect(DWIDTH - 4, by, DWIDTH - 2, by + bh, COL_HEAD);
        }
        fkeys(fk);
        dupdate();
        key_event_t e = taste();
        int f = keyfunc(e.key);
        if (e.key == KEY_UP) top--;
        else if (e.key == KEY_DOWN) top++;
        else if (e.key == KEY_LEFT) top -= vis - 1;
        else if (e.key == KEY_RIGHT) top += vis - 1;
        else if (e.key == KEY_EXIT) return 6;
        else if (f && fk[f - 1] && fk[f - 1][0]) return f;
    }
}

static void solve_and_show(void)
{
    static const char *fk[6] = { "VERKN.", "TABELLE", "MASCHEN", "", "", "MENUE" };
    for (;;) {
        out_clear(&OUT);
        solve_circuit(&CIR, &OUT, &RES);
        int f = textview("Loesungsweg (Ohm, V, A)", fk);
        if (f == 1) edit_links();
        else if (f == 2) edit_table();
        else if (f == 3) edit_meshes();
        else return;
    }
}

static void help(void)
{
    static const char *t[] = {
        "#So gehst du vor",
        "1+2) Auf Papier Stroeme I1, I2, ... und",
        "Maschenstroeme IM1, IM2, ... einzeichnen.",
        "#Schritt 3: Verknuepfungen",
        "+ oder -, dann die Nummer der Masche.",
        "Beispiel I3=IM1-IM2:  + 1  - 2",
        "DEL nimmt das letzte weg, EXE: naechster Strom.",
        "#Bauteile-Tabelle",
        "Jeder Widerstand: Wert in Ohm und der Strom,",
        "der durch ihn fliesst. Quellen U in Volt.",
        "F1/F2: Zeile R/U dazu, F3/F4: letzte weg.",
        "#Schritt 4: Maschensaetze (...=0)",
        "+/- oder F1/F2: Strom, F3/F4: Quelle U,",
        "dann die Nummer (0 = 10). Die Widerstaende",
        "holt das Programm aus der Tabelle:",
        "+I1 wird zu I1(R1+R2).",
        "#Loesungsweg",
        "Schritt 4 bis 7 wie im Heft, alle Werte in",
        "Ohm, V und A. F1-F3 aendern die Eingaben.",
        "#Dioden",
        "Durchlassspannung als Quelle U eintragen,",
        "rF als Widerstand. Negativer Diodenstrom:",
        "die Diode sperrt (I=0).",
    };
    out_clear(&OUT);
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) {
        line_t *l = &OUT.l[OUT.n++];
        const char *s = t[i];
        l->kind = L_TEXT;
        if (s[0] == '#') { l->kind = L_HEAD; s++; }
        strncpy(l->t, s, LINELEN - 1); l->t[LINELEN - 1] = 0;
    }
    static const char *fk[6] = { "", "", "", "", "", "ZURUECK" };
    textview("Anleitung", fk);
}

/* ---------------- Neue Aufgabe ---------------- */
static void new_task(void)
{
    field_t f[4] = { { "Anzahl Stroeme I", "", 0 }, { "Anzahl Maschen", "", 0 },
                     { "Anzahl Widerstaende", "", 0 }, { "Anzahl Quellen U", "", 0 } };
    for (;;) {
        if (!form("Neue Aufgabe", "Schritt 1+2 vorher auf Papier einzeichnen.", f, 4)) return;
        int n = (int)f[0].val, m = (int)f[1].val, nr = (int)f[2].val, nu = (int)f[3].val;
        if (n < 1 || n > MAXI || (double)n != f[0].val) { MSG = "Stroeme: 1 bis 10."; continue; }
        if (m < 1 || m > MAXM || (double)m != f[1].val) { MSG = "Maschen: 1 bis 6."; continue; }
        if (nr < 0 || nr > MAXR || (double)nr != f[2].val) { MSG = "Widerstaende: 0 bis 20."; continue; }
        if (nu < 0 || nu > MAXU || (double)nu != f[3].val) { MSG = "Quellen: 0 bis 10."; continue; }
        memset(&CIR, 0, sizeof CIR);
        memset(ORDN, 0, sizeof ORDN);
        CIR.n = n; CIR.m = m; CIR.nr = nr; CIR.nu = nu;
        for (int i = 0; i < nr; i++) CIR.rcur[i] = 1;
        break;
    }
    if (!edit_links()) return;
    if (!edit_table()) return;
    if (!edit_meshes()) return;
    solve_and_show();
}

static void example(void)
{
    load_example(&CIR);
    memset(ORDN, 0, sizeof ORDN);
    for (int k = 0; k < CIR.n; k++)
        for (int j = 0; j < CIR.m; j++)
            if (CIR.link[k][j]) ORD[k][ORDN[k]++] = (signed char)j;
    solve_and_show();
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h; LH = h + 4;
    memset(&CIR, 0, sizeof CIR);
    gint_setrestart(1);     /* nach EXIT laesst sich das Add-in sofort wieder starten */

    static const char *items[] = {
        "Neue Aufgabe", "Schritt 3: Verknuepfungen", "Bauteile-Tabelle",
        "Schritt 4: Maschensaetze", "Berechnen (Loesungsweg)", "Beispiel aus dem Heft",
        "Anleitung",
    };
    int sel = 0;
    for (;;) {
        sel = menu("MASCHE - Maschenstromanalyse", items, 7, sel);
        if (sel < 0) return 1;
        if (sel >= 1 && sel <= 4 && CIR.n == 0) { sel = 0; continue; }
        switch (sel) {
        case 0: new_task(); break;
        case 1: edit_links(); break;
        case 2: edit_table(); break;
        case 3: edit_meshes(); break;
        case 4: solve_and_show(); break;
        case 5: example(); break;
        case 6: help(); break;
        }
    }
}
