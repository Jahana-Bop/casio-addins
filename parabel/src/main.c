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
#include <string.h>
#include "mathcore.h"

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
} msave_t;
#define MSAVE_MAGIC 0x50415242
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
    int r = BFile_Read(fd, &t, sizeof t, 0);
    BFile_Close(fd);
    if (r != (int)sizeof t || t.magic != MSAVE_MAGIC || t.version != 1) return -2;
    SAV = t;
    return 0;
}
static void save_scores(void) { gint_world_switch(GINT_CALL(do_save)); }
static void load_scores(void)
{
    memset(&SAV, 0, sizeof SAV);
    SAV.magic = MSAVE_MAGIC;
    SAV.version = 1;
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
    key_event_t e = getkey();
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
    hint("EXE: zurueck");
    dupdate();
    wait_key();
}

static void help_screen(void)
{
    static const char *L[] = {
        "Training: 10 Aufgaben, jede mit Zeitlimit",
        "(Leicht 90 s, Mittel 60 s, Schwer 40 s).",
        "Schnelle Antworten geben Bonuspunkte.",
        "Sprint: 3 Minuten, so viele wie moeglich.",
        "",
        "Zahlen eintippen, (-) fuer Minus, EXE.",
        "Bei x1/x2 ist die Reihenfolge egal.",
        "Auswahlfragen: F1-F4.",
        "Nach jeder Aufgabe kommt der Loesungsweg.",
        "",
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

    static const char *MAIN[] = { "Training (10 Aufgaben)", "Sprint (3 Minuten)", "Bestenliste", "Hilfe" };
    static const char *TOPICS[TP_COUNT + 1];
    TOPICS[0] = "Alle Themen gemischt";
    for (int i = 0; i < TP_COUNT; i++) TOPICS[i + 1] = TOPIC_NAME[i];

    int sel = 0, dsel = 0, tsel = 0;
    for (;;) {
        sel = menu("PARABEL - Quadratische Funktionen", MAIN, 4, sel, "Pfeile+EXE oder Ziffer   EXIT: Ende");
        if (sel < 0) break;
        if (sel == 2) { scores_screen(); continue; }
        if (sel == 3) { help_screen(); continue; }
        int d = menu("Schwierigkeit", DIFF_NAME, 3, dsel, NULL);
        if (d < 0) continue;
        dsel = d;
        int t = menu("Thema (Checkliste)", TOPICS, TP_COUNT + 1, tsel, NULL);
        if (t < 0) continue;
        tsel = t;
        play(sel, d, t - 1);
    }
    if (tid >= 0) timer_stop(tid);
    return 1;
}
