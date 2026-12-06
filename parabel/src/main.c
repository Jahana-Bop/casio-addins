/* PARABEL - Mathe-Trainingsspiel "Quadratische Funktionen" fuer Casio fx-CG50 (gint)
 * Hier: Menues, Aufgabenanzeige mit Zeit, Eingabe, Loesungsweg, Bestenliste.
 * Die Aufgaben selbst erzeugt mathcore.c. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/timer.h>
#include <gint/clock.h>
#include <gint/gint.h>
#include <gint/bfile.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "mathcore.h"
#include "geraet.h"     /* ../common: Tasten (MENU, SHIFT+AC, Auto-Aus) */

/* ---------------- Farben & Layout ---------------- */
#define COL_BAR   C_RGB(2, 9, 21)
#define COL_HEAD  C_RGB(2, 9, 22)
#define COL_RES   C_RGB(23, 3, 3)
#define COL_OK    C_RGB(0, 16, 4)
#define COL_INFO  C_RGB(11, 11, 12)
#define COL_HL    C_RGB(24, 27, 31)
#define COL_GRID  C_RGB(27, 28, 29)
#define COL_AXIS  C_RGB(6, 6, 6)
#define COL_CURVE C_RGB(2, 8, 28)
#define COL_LINE  C_RGB(26, 4, 4)
#define COL_FKEY  C_RGB(3, 3, 4)

static int LH = 14, FH = 11;
static volatile int TICKS;                        /* alle 10 ms +1 */
static const char *DIFF_NAME[3] = { "Leicht", "Mittel", "Schwer" };
static const int QTIME[3] = { 9000, 6000, 4000 }; /* Zeit pro Frage in 1/100 s */
#define SPRINT_TIME 18000                         /* 3 Minuten */
#define NQ 10                                     /* Fragen im Training */

static int tick_cb(void)
{
    TICKS++;
    return TIMER_CONTINUE;
}

/* ---------------- Bestenliste speichern ---------------- */
typedef struct {
    int magic, version;
    int hs[2][3];         /* [Modus][Schwierigkeit] */
    int played, solved;
    int stars[NLESSON];   /* beste Sterne je Lektion (ab Version 2) */
} msave_t;
#define MSAVE_MAGIC 0x50415242
#define MSAVE_V1_SIZE ((int)offsetof(msave_t, stars))
static msave_t SAV;

static void savepath(uint16_t *p)
{
    const char *s = "\\\\fls0\\PARABEL.sav";
    int i = 0;
    for (; s[i]; i++) p[i] = (uint16_t)s[i];
    p[i] = 0;
}
static int do_save(void)
{
    uint16_t p[40];
    int size = sizeof SAV;
    savepath(p);
    BFile_Remove(p);
    if (BFile_Create(p, 1 /* Datei */, &size) < 0) return -1;
    int fd = BFile_Open(p, 2 /* nur schreiben */);
    if (fd < 0) return -2;
    BFile_Write(fd, &SAV, sizeof SAV);
    BFile_Close(fd);
    return 0;
}
static int do_load(void)
{
    uint16_t p[40];
    msave_t t;
    savepath(p);
    int fd = BFile_Open(p, 1 /* nur lesen */);
    if (fd < 0) return -1;
    memset(&t, 0, sizeof t);
    int r = BFile_Read(fd, &t, sizeof t, 0);
    BFile_Close(fd);
    if (t.magic != MSAVE_MAGIC) return -2;
    if (t.version == 1 && r >= MSAVE_V1_SIZE) {          /* alter Spielstand ohne Sterne */
        memset(t.stars, 0, sizeof t.stars);
        t.version = 2;
    } else if (t.version != 2 || r != (int)sizeof t) return -2;
    SAV = t;
    return 0;
}
static void save_scores(void) { gint_world_switch(GINT_CALL(do_save)); }
static void load_scores(void)
{
    memset(&SAV, 0, sizeof SAV);
    SAV.magic = MSAVE_MAGIC;
    SAV.version = 2;
    gint_world_switch(GINT_CALL(do_load));
}

/* ---------------- kleine Helfer ---------------- */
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
static void cat_i(char *s, int v) { char t[12]; itoa_s(v, t); strcat(s, t); }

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

static int wait_key(void)
{
    key_event_t e = taste();
    return e.key;
}

/* Auswahlmenue. Rueckgabe: Index oder -1 (EXIT) */
static int menu(const char *ttl, const char **items, int n, int sel, const char *foot)
{
    int rowh = LH + 6, top = LH + 10;
    int vis = (DHEIGHT - top - LH - 8) / rowh;
    int off = 0;
    for (;;) {
        if (sel < off) off = sel;
        if (sel >= off + vis) off = sel - vis + 1;
        dclear(C_WHITE);
        title(ttl);
        for (int i = off; i < n && i < off + vis; i++) {
            int y = top + (i - off) * rowh;
            char num[8];
            if (i == sel) drect(0, y - 2, DWIDTH - 1, y + rowh - 3, COL_HL);
            itoa_s(i + 1, num);
            strcat(num, ":");
            dtext(10, y + 1, COL_HEAD, num);
            dtext(34, y + 1, C_BLACK, items[i]);
        }
        if (off > 0) dtext(DWIDTH - 14, top, COL_INFO, "^");
        if (off + vis < n) dtext(DWIDTH - 14, top + (vis - 1) * rowh, COL_INFO, "v");
        hint(foot ? foot : "Pfeile+EXE oder Ziffer   EXIT: zurueck");
        dupdate();

        int k = wait_key();
        int d = keydigit(k);
        if (d >= 1 && d <= n) return d - 1;
        if (k == KEY_UP) sel = (sel + n - 1) % n;
        else if (k == KEY_DOWN) sel = (sel + 1) % n;
        else if (k == KEY_EXE) return sel;
        else if (k == KEY_EXIT) return -1;
    }
}

/* ---------------- Graph ---------------- */
static double gfun(const question_t *q, int line, double x)
{
    return line ? q->gm * x + q->gn : q->fa * x * x + q->fb * x + q->fc;
}

static void draw_graph(const question_t *q, int x0, int y0, int x1, int y1)
{
    const int XR = 8, YR = 5;
    int W = x1 - x0, H = y1 - y0;
#define GX(x) (x0 + (int)(((x) + XR) * W / (2.0 * XR) + 0.5))
#define GY(y) (y0 + (int)((YR - (y)) * H / (2.0 * YR) + 0.5))
    drect(x0, y0, x1, y1, C_WHITE);
    for (int k = -XR; k <= XR; k++) dline(GX(k), y0, GX(k), y1, COL_GRID);
    for (int k = -YR; k <= YR; k++) dline(x0, GY(k), x1, GY(k), COL_GRID);
    dline(x0, GY(0), x1, GY(0), COL_AXIS);
    dline(GX(0), y0, GX(0), y1, COL_AXIS);
    for (int k = -6; k <= 6; k += 2) {
        if (!k) continue;
        char t[6];
        itoa_s(k, t);
        dtext(GX(k) - 3, GY(0) + 2, COL_INFO, t);
    }
    for (int k = -4; k <= 4; k += 2) {
        if (!k) continue;
        char t[6];
        itoa_s(k, t);
        dtext(GX(0) + 3, GY(k) - FH / 2, COL_INFO, t);
    }
    for (int line = 0; line <= (q->hasline ? 1 : 0); line++) {
        int prev = 0, have = 0;
        for (int px = x0; px <= x1; px++) {
            double x = -XR + 2.0 * XR * (px - x0) / W;
            double y = gfun(q, line, x);
            if (y > YR + 3 || y < -YR - 3) { have = 0; continue; }
            int py = GY(y);
            if (py < y0) py = y0;
            if (py > y1) py = y1;
            if (have) {
                dline(px - 1, prev, px, py, line ? COL_LINE : COL_CURVE);
                dline(px - 1, prev + 1, px, py + 1, line ? COL_LINE : COL_CURVE);
            }
            prev = py;
            have = 1;
        }
    }
    dline(x0, y0, x1, y0, COL_AXIS);
    dline(x0, y1, x1, y1, COL_AXIS);
    dline(x0, y0, x0, y1, COL_AXIS);
    dline(x1, y0, x1, y1, COL_AXIS);
#undef GX
#undef GY
}

/* ---------------- Aufgabe anzeigen ---------------- */
typedef struct { char buf[3][16]; int cur; } inp_t;

static void time_text(char *s, int cs)
{
    int sec = (cs + 99) / 100;
    s[0] = 0;
    cat_i(s, sec / 60);
    strcat(s, ":");
    if (sec % 60 < 10) strcat(s, "0");
    cat_i(s, sec % 60);
}

static void draw_q(const question_t *q, const inp_t *in, int left, int total,
                   const char *head, int score, const char *err)
{
    char s[64];
    dclear(C_WHITE);
    title(head);
    s[0] = 0; strcat(s, "Punkte "); cat_i(s, score); strcat(s, "   ");
    time_text(s + strlen(s), left);
    dtext_opt(DWIDTH - 5, 2 + (LH - FH) / 2, C_WHITE, C_NONE, DTEXT_RIGHT, DTEXT_TOP, s, -1);

    /* Zeitbalken */
    int bw = total > 0 ? (DWIDTH - 1) * left / total : 0;
    drect(0, LH + 4, DWIDTH - 1, LH + 7, COL_GRID);
    if (bw > 0) drect(0, LH + 4, bw, LH + 7, left * 4 < total ? COL_RES : COL_OK);

    int y = LH + 11;
    dtext(5, y, COL_INFO, TOPIC_NAME[q->topic]);
    y += LH;
    for (int i = 0; i < q->nlines; i++) { dtext(5, y, C_BLACK, q->line[i]); y += LH; }

    /* Antwortbereich unten */
    int rowh = LH + 6;
    int ah = q->type == Q_MC ? q->nchoice * rowh : rowh + 4;
    int ay = DHEIGHT - LH - 4 - ah;

    if (q->graph) draw_graph(q, 2, y + 2, DWIDTH - 3, ay - 4);

    if (q->type == Q_MC) {
        for (int i = 0; i < q->nchoice; i++) {
            int yy = ay + i * rowh;
            drect(4, yy, 30, yy + rowh - 4, COL_FKEY);
            s[0] = 'F'; s[1] = (char)('1' + i); s[2] = 0;
            dtext(10, yy + 2, C_WHITE, s);
            dtext(38, yy + 2, C_BLACK, q->choice[i]);
        }
    } else {
        int x = 5;
        for (int i = 0; i < q->nans; i++) {
            s[0] = 0; strcat(s, q->lab[i]); strcat(s, "=");
            dtext(x, ay + 5, C_BLACK, s);
            int bx = x + textw(s) + 4, bx2 = bx + 110;
            drect_border(bx, ay, bx2, ay + rowh, i == in->cur ? COL_HL : C_WHITE, 1, i == in->cur ? COL_HEAD : COL_INFO);
            dtext(bx + 4, ay + 5, C_BLACK, in->buf[i]);
            if (i == in->cur) {
                int cx = bx + 4 + textw(in->buf[i]);
                drect(cx + 1, ay + 3, cx + 2, ay + rowh - 3, C_BLACK);
            }
            x = bx2 + 16;
        }
    }
    if (err) dtext(5, DHEIGHT - LH - 1, COL_RES, err);
    else if (q->type == Q_MC) hint("F1-F4 waehlen          EXIT: Abbruch");
    else if (q->nans > 1) hint("EXE: weiter/fertig  Pfeile: Feld  (-): Minus");
    else hint("EXE: fertig  DEL: loeschen  (-): Minus");
    dupdate();
}

/* Eine Aufgabe bearbeiten.
 * Rueckgabe: 1 richtig, 0 falsch, 2 Zeit um, -1 abgebrochen */
static int ask(const question_t *q, int deadline, int total, const char *head, int score,
               int *choice, double *given)
{
    inp_t in;
    const char *err = NULL;
    int dirty = 1, lastdraw = -1000;
    memset(&in, 0, sizeof in);
    clearevents();

    for (;;) {
        int left = deadline - TICKS;
        if (left <= 0) return 2;
        if (dirty || TICKS - lastdraw >= 10) {
            draw_q(q, &in, left, total, head, score, err);
            lastdraw = TICKS;
            dirty = 0;
        }
        key_event_t e = pollevent();
        if (e.type == KEYEV_NONE) { sleep_us(5000); continue; }
        if (e.type != KEYEV_DOWN) continue;
        int k = e.key;
        dirty = 1;
        if (g_menu_taste(k)) continue;      /* MENU: Hauptmenue, danach neu zeichnen */
        err = NULL;
        if (k == KEY_EXIT) return -1;

        if (q->type == Q_MC) {
            int c = -1;
            if (k == KEY_F1 || k == KEY_1) c = 0;
            else if (k == KEY_F2 || k == KEY_2) c = 1;
            else if (k == KEY_F3 || k == KEY_3) c = 2;
            else if (k == KEY_F4 || k == KEY_4) c = 3;
            if (c >= 0 && c < q->nchoice) { *choice = c; return c == q->correct; }
            continue;
        }

        char *b = in.buf[in.cur];
        size_t l = strlen(b);
        int dg = keydigit(k);
        if (dg >= 0) { if (l < 12) { b[l] = (char)('0' + dg); b[l + 1] = 0; } }
        else if (k == KEY_DOT) { if (l < 12 && !strchr(b, '.')) strcat(b, "."); }
        else if (k == KEY_NEG || k == KEY_MINUS) {
            if (b[0] == '-') memmove(b, b + 1, l);
            else if (l < 12) { memmove(b + 1, b, l + 1); b[0] = '-'; }
        }
        else if (k == KEY_DEL) { if (l) b[l - 1] = 0; }
        else if (k == KEY_ACON) { b[0] = 0; }
        else if (k == KEY_UP || k == KEY_LEFT) { if (in.cur > 0) in.cur--; }
        else if (k == KEY_DOWN || k == KEY_RIGHT) { if (in.cur < q->nans - 1) in.cur++; }
        else if (k == KEY_EXE) {
            double v;
            if (mq_parse(b, &v)) { err = "Bitte eine Zahl eingeben (z.B. -2.5)"; continue; }
            if (in.cur < q->nans - 1) { in.cur++; continue; }
            for (int i = 0; i < q->nans; i++)
                if (mq_parse(in.buf[i], &given[i])) { in.cur = i; err = "Ein Feld ist noch leer."; break; }
            if (err) continue;
            return mq_check(q, given);
        }
    }
}

/* Rueckmeldung mit Loesungsweg */
static void feedback(const question_t *q, int res, int choice, const double *given, int pts)
{
    char s[64], t[24];
    dclear(C_WHITE);
    title(res == 1 ? "Richtig!" : (res == 2 ? "Zeit abgelaufen" : "Leider falsch"));
    int y = LH + 8;
    if (res == 1) {
        s[0] = 0; strcat(s, "+"); cat_i(s, pts); strcat(s, " Punkte");
        dtext(5, y, COL_OK, s);
        y += LH;
    } else {
        s[0] = 0; strcat(s, "Richtig: ");
        if (q->type == Q_MC) strcat(s, q->choice[q->correct]);
        else for (int i = 0; i < q->nans; i++) {
            if (i) strcat(s, "   ");
            strcat(s, q->lab[i]); strcat(s, "="); mq_fmt(q->ans[i], t); strcat(s, t);
        }
        dtext(5, y, COL_RES, s);
        y += LH;
        if (res == 0) {
            s[0] = 0; strcat(s, "Deine Antwort: ");
            if (q->type == Q_MC) { if (choice >= 0) strcat(s, q->choice[choice]); }
            else for (int i = 0; i < q->nans; i++) {
                if (i) strcat(s, "   ");
                mq_fmt(given[i], t); strcat(s, t);
            }
            dtext(5, y, COL_INFO, s);
            y += LH;
        }
    }
    y += 3;
    dtext(5, y, COL_HEAD, "Loesungsweg:");
    y += LH;
    for (int i = 0; i < q->nexpl && y < DHEIGHT - 2 * LH; i++) {
        dtext(12, y, C_BLACK, q->expl[i]);
        y += LH;
    }
    hint("EXE: weiter");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE || k == KEY_EXIT) return;
    }
}

/* ---------------- Spielrunde ---------------- */
static void play(int mode, int diff, int topic)
{
    int score = 0, solved = 0, done = 0, aborted = 0;
    int sprint_end = TICKS + SPRINT_TIME;
    mq_seed((unsigned int)TICKS * 2654435761u ^ 0x9e3779b9u);

    for (int qi = 0;; qi++) {
        if (mode == 0 && qi >= NQ) break;
        if (mode == 1 && TICKS >= sprint_end) break;
        question_t q;
        int tp = topic < 0 ? (int)(mq_rand() % TP_COUNT) : topic;
        mq_make(&q, tp, diff);

        char head[40];
        head[0] = 0;
        if (mode == 0) { strcat(head, "Frage "); cat_i(head, qi + 1); strcat(head, "/"); cat_i(head, NQ); }
        else { strcat(head, "Sprint  geloest: "); cat_i(head, solved); }

        int start = TICKS;
        int deadline = mode == 0 ? start + QTIME[diff] : sprint_end;
        int total = mode == 0 ? QTIME[diff] : SPRINT_TIME;
        double given[3] = { 0, 0, 0 };
        int choice = -1;
        int r = ask(&q, deadline, total, head, score, &choice, given);
        if (r == -1) { aborted = 1; break; }
        if (mode == 1 && r == 2) break;   /* Sprint-Zeit vorbei */

        int pts = 0;
        done++;
        if (r == 1) {
            solved++;
            pts = 50 * (diff + 2);
            if (mode == 0) pts += (deadline - TICKS) / 100;   /* Schnelligkeitsbonus */
            score += pts;
        }
        int fb = TICKS;
        feedback(&q, r, choice, given, pts);
        if (mode == 1) sprint_end += TICKS - fb;   /* Erklaerung zaehlt nicht zur Zeit */
    }

    /* Ergebnis */
    char s[64];
    int record = 0;
    if (!aborted && done > 0) {
        SAV.played++;
        SAV.solved += solved;
        if (score > SAV.hs[mode][diff]) { SAV.hs[mode][diff] = score; record = 1; }
        save_scores();
    }
    dclear(C_WHITE);
    title(aborted ? "Abgebrochen" : "Ergebnis");
    s[0] = 0; strcat(s, mode == 0 ? "Training, " : "Sprint, "); strcat(s, DIFF_NAME[diff]);
    dtext(10, LH + 14, COL_INFO, s);
    s[0] = 0; strcat(s, "Richtig: "); cat_i(s, solved); strcat(s, " von "); cat_i(s, done);
    dtext(10, LH + 40, C_BLACK, s);
    s[0] = 0; strcat(s, "Punkte: "); cat_i(s, score);
    dtext(10, LH + 60, C_BLACK, s);
    if (record) dtext(10, LH + 86, COL_OK, "Neuer Rekord! (gespeichert)");
    else if (!aborted) {
        s[0] = 0; strcat(s, "Rekord: "); cat_i(s, SAV.hs[mode][diff]);
        dtext(10, LH + 86, COL_INFO, s);
    } else dtext(10, LH + 86, COL_INFO, "Abgebrochene Runden zaehlen nicht.");
    hint("EXE: weiter");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE || k == KEY_EXIT) return;
    }
}

/* =====================================================================
 * Lernmodus: Schritt fuer Schritt selbst rechnen, mit Tipps und Merkkasten
 * ===================================================================== */
static lesson_t LES;
#define MAXWAY 40
static char WAY[MAXWAY][QL];   /* bisheriger Rechenweg */
static int NWAY;

static void way_add(const char *s)
{
    if (NWAY == MAXWAY) { memmove(WAY[0], WAY[1], (MAXWAY - 1) * QL); NWAY--; }
    strncpy(WAY[NWAY], s, QL - 1);
    WAY[NWAY][QL - 1] = 0;
    NWAY++;
}

/* Textseite zum Blaettern (Merkkasten, Rechenweg) */
static void text_screen(const char *ttl, char (*lines)[QL], int n, const char *foot)
{
    int top = 0;
    for (;;) {
        int y0 = LH + 8;
        int vis = (DHEIGHT - y0 - LH - 4) / LH;
        if (top > n - vis) top = n - vis;
        if (top < 0) top = 0;
        dclear(C_WHITE);
        title(ttl);
        for (int i = top; i < n && i < top + vis; i++) dtext(8, y0 + (i - top) * LH, C_BLACK, lines[i]);
        if (top > 0) dtext(DWIDTH - 14, y0, COL_INFO, "^");
        if (top + vis < n) dtext(DWIDTH - 14, y0 + (vis - 1) * LH, COL_INFO, "v");
        hint(foot);
        dupdate();
        int k = wait_key();
        if (k == KEY_UP) top--;
        else if (k == KEY_DOWN) top++;
        else if (k == KEY_EXE || k == KEY_EXIT || k == KEY_F3) return;
    }
}

static void message(const char *ttl, const char *l1, const char *l2)
{
    dclear(C_WHITE);
    title(ttl);
    if (l1) dtext(8, LH + 14, C_BLACK, l1);
    if (l2) dtext(8, LH + 30, C_BLACK, l2);
    hint("EXE: weiter");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE || k == KEY_EXIT) return;
    }
}

static int confirm(const char *q)
{
    int x0 = 40, y0 = 70, x1 = DWIDTH - 40, y1 = 140;
    drect_border(x0, y0, x1, y1, C_WHITE, 2, COL_HEAD);
    dtext(x0 + 12, y0 + 12, C_BLACK, q);
    dtext(x0 + 12, y0 + 40, COL_INFO, "EXE: ja       EXIT: nein");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE) return 1;
        if (k == KEY_EXIT) return 0;
    }
}

/* Gemeinsame Eingabe fuer Zahlenfelder. Rueckgabe 1, wenn EXE gedrueckt wurde */
static int edit_key(inp_t *in, int nfields, int k)
{
    char *b = in->buf[in->cur];
    size_t l = strlen(b);
    int dg = keydigit(k);
    if (dg >= 0) { if (l < 12) { b[l] = (char)('0' + dg); b[l + 1] = 0; } }
    else if (k == KEY_DOT) { if (l < 12 && !strchr(b, '.')) strcat(b, "."); }
    else if (k == KEY_NEG || k == KEY_MINUS) {
        if (b[0] == '-') memmove(b, b + 1, l);
        else if (l < 12) { memmove(b + 1, b, l + 1); b[0] = '-'; }
    }
    else if (k == KEY_DEL) { if (l) b[l - 1] = 0; }
    else if (k == KEY_ACON) { b[0] = 0; }
    else if (k == KEY_UP || k == KEY_LEFT) { if (in->cur > 0) in->cur--; }
    else if (k == KEY_DOWN || k == KEY_RIGHT) { if (in->cur < nfields - 1) in->cur++; }
    else if (k == KEY_EXE) return 1;
    return 0;
}

static void draw_fields(const inp_t *in, char lab[][12], int n, int y)
{
    int rowh = LH + 6, fw = (DWIDTH - 6) / n;
    char s[20];
    for (int i = 0; i < n; i++) {
        int x = 4 + i * fw;
        s[0] = 0; strcat(s, lab[i]); strcat(s, "=");
        dtext(x, y + 5, C_BLACK, s);
        int bx = x + textw(s) + 3, bx2 = x + fw - 8;
        drect_border(bx, y, bx2, y + rowh, i == in->cur ? COL_HL : C_WHITE, 1, i == in->cur ? COL_HEAD : COL_INFO);
        dtext(bx + 3, y + 5, C_BLACK, in->buf[i]);
        if (i == in->cur) {
            int cx = bx + 3 + textw(in->buf[i]);
            drect(cx + 1, y + 3, cx + 2, y + rowh - 3, C_BLACK);
        }
    }
}

static void draw_lesson(const lesson_t *L, int si, const inp_t *in, const char *msg, int msgcol, int hints)
{
    const lstep_t *s = &L->st[si];
    char t[64];
    dclear(C_WHITE);
    title(LESSON_NAME[L->id]);
    t[0] = 0; strcat(t, "Schritt "); cat_i(t, si + 1); strcat(t, "/"); cat_i(t, L->nsteps);
    dtext_opt(DWIDTH - 5, 2 + (LH - FH) / 2, C_WHITE, C_NONE, DTEXT_RIGHT, DTEXT_TOP, t, -1);

    int y = LH + 6;
    for (int i = 0; i < L->ntask; i++) { dtext(5, y, COL_HEAD, L->task[i]); y += LH; }
    y += 3;

    /* von unten nach oben aufbauen */
    int keys_y = DHEIGHT - LH - 1;
    int msg_y = keys_y - LH - 1;
    int in_h = s->type == Q_MC ? s->nchoice * (LH + 3) : LH + 6;
    int in_y = msg_y - in_h - 3;
    int nh = hints < s->nhint ? hints : s->nhint;
    int h_y = in_y - nh * LH - 2;
    int i_y = h_y - s->ninstr * LH - 4;

    /* Rechenweg (gruen hinterlegt), die letzten Zeilen */
    drect(0, y, DWIDTH - 1, i_y - 4, C_RGB(28, 31, 28));
    int wl = (i_y - 4 - y) / LH;
    int first = NWAY - wl;
    if (first < 0) first = 0;
    for (int i = first; i < NWAY; i++) dtext(8, y + 1 + (i - first) * LH, COL_OK, WAY[i]);

    for (int i = 0; i < s->ninstr; i++) dtext(5, i_y + i * LH, C_BLACK, s->instr[i]);
    for (int i = 0; i < nh; i++) {
        t[0] = 0; strcat(t, "> "); strncat(t, s->hint[i], 60);
        dtext(5, h_y + i * LH, C_RGB(18, 9, 0), t);
    }
    if (s->type == Q_MC) {
        for (int i = 0; i < s->nchoice; i++) {
            int yy = in_y + i * (LH + 3);
            drect(4, yy, 22, yy + LH, COL_FKEY);
            t[0] = (char)('1' + i); t[1] = 0;
            dtext(10, yy + 2, C_WHITE, t);
            dtext(30, yy + 2, C_BLACK, s->choice[i]);
        }
    } else {
        draw_fields(in, (char (*)[12])s->lab, s->nans, in_y);
    }
    if (msg) dtext(5, msg_y, msgcol, msg);
    hint(s->type == Q_MC ? "1-3 waehlen  F1 Tipp  F2 Loesung  F3 Regel"
                         : "EXE pruefen  F1 Tipp  F2 Loesung  F3 Regel");
    dupdate();
}

/* Eine Lektion durchspielen. Rueckgabe: Sterne 1-3, oder 0 bei Abbruch */
static int run_lesson(lesson_t *L)
{
    static char mbuf[QL];
    int used_hint = 0, used_reveal = 0, wrong = 0;
    const char *msg = "Los geht's! Rechne selbst, F1 gibt Tipps.";
    int msgcol = COL_HEAD;
    NWAY = 0;
    for (int i = 0; i < L->nstart; i++) way_add(L->start[i]);

    for (int si = 0; si < L->nsteps; si++) {
        const lstep_t *s = &L->st[si];
        inp_t in;
        int hints = 0, tries = 0, revealed = 0;
        memset(&in, 0, sizeof in);
        for (;;) {
            draw_lesson(L, si, &in, msg, msgcol, hints);
            int k = wait_key();
            int ok = -1;
            if (k == KEY_EXIT) {
                if (confirm("Lektion abbrechen?")) return 0;
                continue;
            }
            if (k == KEY_F1) {
                if (hints < s->nhint) { hints++; used_hint = 1; msg = NULL; }
                else { msg = "Mehr Tipps gibt es nicht - F2 zeigt die Loesung."; msgcol = COL_INFO; }
                continue;
            }
            if (k == KEY_F2) {
                revealed = 1;
                used_reveal = 1;
                if (s->type == Q_NUM) {
                    for (int i = 0; i < s->nans; i++) {
                        char tmp[40];
                        mq_fmt(s->ans[i], tmp);
                        strncpy(in.buf[i], tmp, 15);
                        in.buf[i][15] = 0;
                    }
                    msg = "Loesung eingetragen - schau sie an, dann EXE.";
                } else {
                    strcpy(mbuf, "Richtig ist ");
                    size_t l = strlen(mbuf);
                    mbuf[l] = (char)('1' + s->correct); mbuf[l + 1] = 0;
                    strcat(mbuf, " - druecke diese Taste.");
                    msg = mbuf;
                }
                msgcol = COL_HEAD;
                continue;
            }
            if (k == KEY_F3) { text_screen("Merkkasten", L->rule, L->nrule, "EXE: zurueck"); continue; }

            if (s->type == Q_MC) {
                int c = k == KEY_1 ? 0 : (k == KEY_2 ? 1 : (k == KEY_3 ? 2 : -1));
                if (c < 0 || c >= s->nchoice) continue;
                ok = c == s->correct;
            } else {
                if (!edit_key(&in, s->nans, k)) { msg = NULL; continue; }
                double v, given[3] = { 0, 0, 0 };
                if (mq_parse(in.buf[in.cur], &v)) { msg = "Bitte eine Zahl eingeben (z.B. -2.5)"; msgcol = COL_RES; continue; }
                if (in.cur < s->nans - 1) { in.cur++; msg = NULL; continue; }
                int bad = -1;
                for (int i = 0; i < s->nans; i++) if (mq_parse(in.buf[i], &given[i])) { bad = i; break; }
                if (bad >= 0) { in.cur = bad; msg = "Ein Feld ist noch leer."; msgcol = COL_RES; continue; }
                ok = ml_check(s, given);
            }

            if (ok == 1) {
                for (int i = 0; i < s->ndone; i++) way_add(s->done[i]);
                msg = revealed ? "Weiter geht's mit dem naechsten Schritt."
                               : (tries == 0 ? "Richtig!" : "Jetzt stimmt's!");
                msgcol = COL_OK;
                break;
            }
            tries++;
            wrong++;
            if (tries >= 2 && hints == 0 && s->nhint) { hints = 1; used_hint = 1; }
            msg = tries >= 2 ? "Noch nicht richtig - schau dir den Tipp an." : "Noch nicht richtig. Nochmal? (F1 = Tipp)";
            msgcol = COL_RES;
        }
    }
    int stars = 3 - used_hint - used_reveal - (wrong >= 3 ? 1 : 0);
    return stars < 1 ? 1 : stars;
}

/* Medaille fuer die Sterne */
static void medal(int cx, int cy, int r, int on)
{
    for (int dy = -r; dy <= r; dy++)
        for (int dx = -r; dx <= r; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= r * r && (on || d >= (r - 3) * (r - 3)))
                dpixel(cx + dx, cy + dy, on ? C_RGB(31, 24, 2) : COL_GRID);
        }
}

/* Rueckgabe 1 = neue Aufgabe, 0 = zurueck */
static int lesson_end(int stars, int best)
{
    for (;;) {
        char s[64];
        dclear(C_WHITE);
        title("Geschafft!");
        for (int i = 0; i < 3; i++) medal(DWIDTH / 2 - 50 + 50 * i, LH + 34, 16, i < stars);
        if (NWAY) dtext(10, LH + 62, COL_OK, WAY[NWAY - 1]);
        dtext(10, LH + 84, COL_INFO, "3 Sterne: ohne Tipp, ohne Loesung,");
        dtext(10, LH + 98, COL_INFO, "hoechstens 2 Fehler.");
        s[0] = 0; strcat(s, "Bestes Ergebnis hier: "); cat_i(s, best); strcat(s, " Sterne");
        dtext(10, LH + 120, C_BLACK, s);
        hint("EXE Rechenweg   F1 neue Aufgabe   EXIT Menue");
        dupdate();
        int k = wait_key();
        if (k == KEY_EXE) text_screen("Dein Rechenweg", WAY, NWAY, "Pfeile: blaettern   EXE: zurueck");
        else if (k == KEY_F1) return 1;
        else if (k == KEY_EXIT) return 0;
    }
}

/* Eigene Zahlen eintippen (z.B. Aufgabe aus dem Buch). Rueckgabe 1 = ok */
static int own_input(int id, double *p)
{
    char buf[6][16];      /* bis zu 6 Zahlenfelder */
    int cur = 0;
    char lab[6][12];
    const char *err = NULL;
    int n = LESSON_NPAR[id];
    memset(buf, 0, sizeof buf);
    for (int i = 0; i < n; i++) { strncpy(lab[i], LESSON_PAR[id][i], 11); lab[i][11] = 0; }
    for (;;) {
        dclear(C_WHITE);
        title("Eigene Aufgabe");
        dtext(5, LH + 8, COL_INFO, LESSON_NAME[id]);
        static const char *FORM[NLESSON] = {
            "f(x)=a(x-xs)^2+ys", "f(x)=ax^2+bx+c", "f(x)=ax^2+c", "f(x)=ax^2+bx",
            "f(x)=ax^2+bx+c", "f(x)=ax^2+bx+c und g(x)=mx+n", "Scheitel S(xs|ys), Punkt P", "Punkte A, B, C",
        };
        dtext(5, LH + 8 + LH, COL_HEAD, FORM[id]);
        int y = LH + 14 + 2 * LH;
        /* hoechstens 3 Felder pro Zeile */
        for (int row = 0; row * 3 < n; row++) {
            int m = n - row * 3 > 3 ? 3 : n - row * 3;
            inp_t part;
            memset(&part, 0, sizeof part);
            for (int i = 0; i < m; i++) strcpy(part.buf[i], buf[row * 3 + i]);
            part.cur = (cur >= row * 3 && cur < row * 3 + m) ? cur - row * 3 : -1;
            draw_fields(&part, lab + row * 3, m, y);
            y += LH + 12;
        }
        if (err) dtext(5, DHEIGHT - 2 * LH - 2, COL_RES, err);
        hint("Zahlen + EXE   (-) Minus   EXIT zurueck");
        dupdate();

        int k = wait_key();
        if (k == KEY_EXIT) return 0;
        err = NULL;
        if (k == KEY_UP || k == KEY_LEFT) { if (cur > 0) cur--; continue; }
        if (k == KEY_DOWN || k == KEY_RIGHT) { if (cur < n - 1) cur++; continue; }
        /* das aktuelle Feld mit der gemeinsamen Eingabe-Funktion bearbeiten */
        inp_t one;
        memset(&one, 0, sizeof one);
        strcpy(one.buf[0], buf[cur]);
        int exe = edit_key(&one, 1, k);
        strcpy(buf[cur], one.buf[0]);
        if (!exe) continue;
        double v;
        if (mq_parse(buf[cur], &v)) { err = "Bitte eine Zahl eingeben."; continue; }
        if (cur < n - 1) { cur++; continue; }
        int bad = -1;
        for (int i = 0; i < n; i++) if (mq_parse(buf[i], &p[i])) { bad = i; break; }
        if (bad >= 0) { cur = bad; err = "Ein Feld ist noch leer."; continue; }
        return 1;
    }
}

static void lesson_source(int id)
{
    static const char *SRC[] = { "Beispiel aus dem Buch", "Neue Aufgabe: leicht", "Neue Aufgabe: mittel",
                                 "Neue Aufgabe: schwer", "Eigene Aufgabe eintippen", "Merkkasten lesen" };
    char ttl[64];
    int sel = 0;
    strcpy(ttl, LESSON_NAME[id]);
    strcat(ttl, "  (");
    strcat(ttl, LESSON_PAGE[id]);
    strcat(ttl, ")");
    for (;;) {
        sel = menu(ttl, SRC, 6, sel, NULL);
        if (sel < 0) return;
        double p[6] = { 0, 0, 0, 0, 0, 0 };
        if (sel == 5) {
            ml_book(id, p);
            ml_build(&LES, id, p);
            text_screen("Merkkasten", LES.rule, LES.nrule, "EXE: zurueck");
            continue;
        }
        int src = sel, again;
        do {
            again = 0;
            if (src == 0) ml_book(id, p);
            else if (src <= 3) { mq_seed((unsigned int)TICKS * 2654435761u ^ 0x2545f491u); ml_random(id, src - 1, p); }
            else if (!own_input(id, p)) break;
            if (ml_build(&LES, id, p)) { message("Hinweis", "Mit diesen Zahlen geht es nicht:", LES.err); break; }
            int st = run_lesson(&LES);
            if (st == 0) break;
            if (st > SAV.stars[id]) { SAV.stars[id] = st; save_scores(); }
            if (lesson_end(st, SAV.stars[id])) {
                again = 1;
                if (src == 0) src = 2;   /* nach dem Buchbeispiel: neue Aufgabe, mittel */
            }
        } while (again);
    }
}

static void learn_menu(void)
{
    static char items[NLESSON][QL];
    static const char *ptr[NLESSON];
    int sel = 0;
    for (;;) {
        for (int i = 0; i < NLESSON; i++) {
            strcpy(items[i], LESSON_NAME[i]);
            strcat(items[i], "  ");
            strcat(items[i], LESSON_PAGE[i]);
            strcat(items[i], "  ");
            for (int j = 0; j < 3; j++) strcat(items[i], j < SAV.stars[i] ? "*" : "-");
            ptr[i] = items[i];
        }
        sel = menu("Lernen - Schritt fuer Schritt", ptr, NLESSON, sel, "Ziffer/EXE waehlen  * = Sterne  EXIT zurueck");
        if (sel < 0) return;
        lesson_source(sel);
    }
}

static void scores_screen(void)
{
    char s[64];
    dclear(C_WHITE);
    title("Bestenliste");
    dtext(120, LH + 12, COL_HEAD, "Leicht   Mittel   Schwer");
    for (int m = 0; m < 2; m++) {
        int y = LH + 34 + m * 22;
        dtext(10, y, C_BLACK, m == 0 ? "Training" : "Sprint");
        for (int d = 0; d < 3; d++) {
            s[0] = 0; cat_i(s, SAV.hs[m][d]);
            dtext(120 + d * 64, y, C_BLACK, s);
        }
    }
    s[0] = 0; strcat(s, "Gespielte Runden: "); cat_i(s, SAV.played);
    dtext(10, LH + 100, COL_INFO, s);
    s[0] = 0; strcat(s, "Richtig geloeste Aufgaben: "); cat_i(s, SAV.solved);
    dtext(10, LH + 116, COL_INFO, s);
    int st = 0;
    for (int i = 0; i < NLESSON; i++) st += SAV.stars[i];
    s[0] = 0; strcat(s, "Lern-Sterne: "); cat_i(s, st); strcat(s, " von "); cat_i(s, 3 * NLESSON);
    dtext(10, LH + 140, COL_HEAD, s);
    hint("EXE: zurueck");
    dupdate();
    wait_key();
}

static void help_screen(void)
{
    static const char *L[] = {
        "Lernen: Schritt fuer Schritt selbst rechnen,",
        "wie im Buch. F1 Tipp, F2 Loesung, F3 Regel.",
        "Ohne Hilfe gibt es 3 Sterne.",
        "Training: 10 Aufgaben mit Zeitlimit",
        "(90/60/40 s), schnell = Bonuspunkte.",
        "Sprint: 3 Minuten, so viele wie moeglich.",
        "",
        "Zahlen eintippen, (-) fuer Minus, EXE.",
        "Bei x1/x2 ist die Reihenfolge egal.",
        "Leicht: a=1 oder -1, kleine Zahlen",
        "Mittel: a auch 2 oder 0.5",
        "Schwer: a auch 3, 0.25, 1.5, groessere Zahlen",
    };
    dclear(C_WHITE);
    title("Hilfe");
    for (int i = 0; i < (int)(sizeof L / sizeof L[0]); i++) dtext(8, LH + 8 + 13 * i, C_BLACK, L[i]);
    hint("EXE: zurueck");
    dupdate();
    wait_key();
}

int main(void)
{
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 3;

    int tid = timer_configure(TIMER_ANY, 10000, GINT_CALL(tick_cb));
    if (tid >= 0) timer_start(tid);
    load_scores();
    g_sichern = save_scores;    /* vor MENU und Ausschalten Bestenliste sichern */
    gint_setrestart(1);         /* nach EXIT sofort wieder startbar */

    static const char *MAIN[] = { "Lernen (Schritt fuer Schritt)", "Training (10 Aufgaben)", "Sprint (3 Minuten)",
                                  "Bestenliste", "Hilfe" };
    static const char *TOPICS[TP_COUNT + 1];
    TOPICS[0] = "Alle Themen gemischt";
    for (int i = 0; i < TP_COUNT; i++) TOPICS[i + 1] = TOPIC_NAME[i];

    int sel = 0, dsel = 0, tsel = 0;
    for (;;) {
        sel = menu("PARABEL - Quadratische Funktionen", MAIN, 5, sel, "Pfeile+EXE oder Ziffer   EXIT: Ende");
        if (sel < 0) break;
        if (sel == 0) { learn_menu(); continue; }
        if (sel == 3) { scores_screen(); continue; }
        if (sel == 4) { help_screen(); continue; }
        int d = menu("Schwierigkeit", DIFF_NAME, 3, dsel, NULL);
        if (d < 0) continue;
        dsel = d;
        int t = menu("Thema (Checkliste)", TOPICS, TP_COUNT + 1, tsel, NULL);
        if (t < 0) continue;
        tsel = t;
        play(sel - 1, d, t - 1);
    }
    if (tid >= 0) timer_stop(tid);
    return 1;
}
