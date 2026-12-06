/* MYTHOS - ASCII-Art-Kampfspiel fuer Casio fx-CG50 (gint)
 * Kaempfe gegen Monster der griechischen Mythologie. Jede Faehigkeit ist ein
 * Thema der Checkliste "Quadratische Funktionen": richtig rechnen = treffen.
 * Die Aufgaben kommen aus dem Generator von PARABEL (../parabel/src/mathcore.c). */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/timer.h>
#include <gint/clock.h>
#include <gint/gint.h>
#include <gint/bfile.h>
#include <stdint.h>
#include <string.h>
#include "mathcore.h"
#include "geraet.h"     /* ../common: Tasten (MENU, SHIFT+AC, Auto-Aus) */

/* ---------------- Farben ---------------- */
#define COL_BG    C_RGB(1, 2, 6)
#define COL_TEXT  C_RGB(28, 28, 26)
#define COL_DIM   C_RGB(14, 15, 18)
#define COL_GOLD  C_RGB(31, 25, 6)
#define COL_RED   C_RGB(30, 6, 5)
#define COL_GREEN C_RGB(8, 26, 8)
#define COL_BLUE  C_RGB(10, 18, 31)
#define COL_PANEL C_RGB(4, 5, 10)
#define CW 7      /* Zeichenbreite fuer ASCII-Art (feste Breite) */
#define CH 11     /* Zeilenhoehe fuer ASCII-Art */

static int LH = 14, FH = 11;
static volatile int TICKS;   /* alle 10 ms +1 */
static int tick_cb(void) { TICKS++; return TIMER_CONTINUE; }

/* ---------------- Monster ---------------- */
typedef struct {
    const char *name;
    const char *art[8];
    int hp, dmg, diff;
    const char *intro;
    const char *special;
} mon_t;

enum { M_HARPYIE, M_ZYKLOP, M_MEDUSA, M_MINO, M_SPHINX, M_HYDRA, M_ZERBERUS, M_CHIMAERE, M_TYPHON, NMON };

static const mon_t MON[NMON] = {
    { "Harpyie", {
        "  __        __",
        " /  \\_/\\_/  \\",
        "/  /( o.o )\\  \\",
        "\\_/  > ^ <  \\_/",
        "     /| |\\",
        "     ^^ ^^", 0 },
      8, 2, 0, "Kreischend stuerzt eine Harpyie herab!", "flink, aber schwach" },
    { "Zyklop", {
        "    _______",
        "   /       \\",
        "  |  (( O )) |",
        "  |    __    |",
        "   \\ \\____/ /",
        "  __|______|__",
        " /  |      |  \\", 0 },
      12, 3, 0, "Ein Zyklop versperrt den Hoehlenausgang!", "ein Auge, viel Kraft" },
    { "Medusa", {
        " ~S~  ~S~  ~S~",
        "S~  .----.  ~S",
        "~S /  o  o \\ S~",
        "  |   __   |",
        "   \\ \\__/ /",
        "    '----'", 0 },
      12, 3, 0, "Medusa! Schau ihr nicht in die Augen...", "Schild spiegelt Blick" },
    { "Minotaurus", {
        "\\_          _/",
        "  \\__.--.__/",
        "   / o  o \\",
        "  |  (__)  |",
        "   \\ /..\\ /",
        "    '----'",
        "   /|    |\\", 0 },
      16, 3, 1, "Im Labyrinth schnaubt der Minotaurus!", "3. Angriff doppelt" },
    { "Sphinx", {
        "      ___",
        "     /o o\\",
        "    |  ^  |",
        "   _ \\ = /___",
        "  /  /'-'    \\___",
        " |__|__________|_\\", 0 },
      16, 3, 1, "Die Sphinx stellt dir ihr Raetsel!", "Orakel trifft sie auch" },
    { "Hydra", {
        " S    S    S",
        " \\\\   ||   //",
        "  \\\\  ||  //",
        "   \\\\ || //",
        "    (oooo)",
        "   /  ||  \\",
        "  /__/  \\__\\", 0 },
      18, 3, 1, "Die Hydra! Fuer jeden Kopf waechst einer nach.", "heilt, ausser Klinge" },
    { "Zerberus", {
        "/\\_/\\ /\\_/\\ /\\_/\\",
        "(o.o) (o.o) (o.o)",
        " >^<   >^<   >^<",
        "  \\\\___||___//",
        "   |        |",
        "   |_|    |_|", 0 },
      20, 2, 2, "Zerberus bewacht das Tor zur Unterwelt!", "drei Koepfe, drei Bisse" },
    { "Chimaere", {
        "  /\\_/\\     ~~>",
        " ( o.o )__/ \\",
        "  > ^ <     /S",
        "  /|   |__ /",
        " /_|   |  |", 0 },
      22, 4, 2, "Die Chimaere speit Feuer!", "jeder 2. Angriff Feuer" },
    { "Typhon", {
        " \\\\  /\\  /\\  //",
        "  \\\\/  \\/  \\//",
        "  (  O    O  )",
        "   \\  /\\/\\  /",
        " ~~~|~~~~~~|~~~",
        " SS |      | SS", 0 },
      30, 5, 2, "TYPHON, der Vater aller Monster, erhebt sich!", "der Endgegner" },
};

static const char *HERO[] = { "  O  ", " /|\\/", " / \\ ", 0 };
static const char *HERO_SH[] = { "  O  ", "[]|\\/", " / \\ ", 0 };

/* ---------------- Faehigkeiten = Themen der Checkliste ---------------- */
enum { SK_SPEER, SK_PFEIL, SK_KLINGE, SK_SCHILD, SK_ORAKEL, NSK };
static const char *SK_KEY[NSK] = { "SPEER", "PFEIL", "KLINGE", "SCHILD", "ORAKEL" };
static const char *SK_NAME[NSK] = { "Speer des Scheitels", "Pfeil der Nullstellen", "Klinge der Schnittpunkte",
                                    "Schild der Formen", "Orakel von Delphi" };
static const char *SK_INFO[NSK] = { "Scheitelpunkt/Graph: 3 Schaden", "Nullstellen: 4 Schaden",
                                    "Gerade+Parabel: 5 Schaden", "Formen: blockt + 1 Schaden",
                                    "Funktion bestimmen: +6 Leben" };

static int skill_topic(int sk)
{
    switch (sk) {
    case SK_SPEER:  return (mq_rand() & 1) ? TP_A2S : TP_GRAPH;
    case SK_PFEIL:  return TP_NULL;
    case SK_KLINGE: return TP_LAGE;
    case SK_SCHILD: return (mq_rand() & 1) ? TP_DARST : TP_S2A;
    default:        return TP_BEST;
    }
}

/* ---------------- Spielstand ---------------- */
typedef struct {
    int magic, version;
    int active, mon, hp, maxhp, mhp, dmgb, timeb;
    int best, wins, runs;
} save_t;
#define SAVE_MAGIC 0x4d595448
static save_t S;

static void savepath(uint16_t *p)
{
    const char *s = "\\\\fls0\\MYTHOS.sav";
    int i = 0;
    for (; s[i]; i++) p[i] = (uint16_t)s[i];
    p[i] = 0;
}
static int do_save(void)
{
    uint16_t p[40];
    int size = sizeof S;
    savepath(p);
    BFile_Remove(p);
    if (BFile_Create(p, 1, &size) < 0) return -1;
    int fd = BFile_Open(p, 2);
    if (fd < 0) return -2;
    BFile_Write(fd, &S, sizeof S);
    BFile_Close(fd);
    return 0;
}
static int do_load(void)
{
    uint16_t p[40];
    save_t t;
    savepath(p);
    int fd = BFile_Open(p, 1);
    if (fd < 0) return -1;
    int r = BFile_Read(fd, &t, sizeof t, 0);
    BFile_Close(fd);
    if (r != (int)sizeof t || t.magic != SAVE_MAGIC || t.version != 1) return -2;
    S = t;
    return 0;
}
static void save_game(void) { gint_world_switch(GINT_CALL(do_save)); }

/* ---------------- Helfer ---------------- */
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
static int wait_key(void) { key_event_t e = taste(); return e.key; }
static void center(int y, int col, const char *s) { dtext_opt(DWIDTH / 2, y, col, C_NONE, DTEXT_CENTER, DTEXT_TOP, s, -1); }
static int textw(const char *s) { int w, h; dsize(s, NULL, &w, &h); return w; }
static void pause_ms(int ms) { int t0 = TICKS; while ((TICKS - t0) * 10 < ms) sleep_us(5000); }

/* ASCII-Art Zeichen fuer Zeichen in festem Raster (die Schrift selbst ist nicht gleich breit) */
static void art(int x, int y, const char *const *lines, int col)
{
    char s[2] = { 0, 0 };
    for (int r = 0; lines[r]; r++)
        for (int c = 0; lines[r][c]; c++) {
            if (lines[r][c] == ' ') continue;
            s[0] = lines[r][c];
            dtext(x + c * CW, y + r * CH, col, s);
        }
}

static void bar(int x, int y, int w, int val, int max, int col)
{
    drect(x, y, x + w, y + 6, C_RGB(6, 6, 8));
    if (max > 0 && val > 0) drect(x, y, x + w * (val > max ? max : val) / max, y + 6, col);
}

/* Kampf-Nachrichten */
#define NLOG 4
static char LOG[NLOG][64];
static void log_add(const char *s)
{
    memmove(LOG[0], LOG[1], (NLOG - 1) * 64);
    strncpy(LOG[NLOG - 1], s, 63);
    LOG[NLOG - 1][63] = 0;
}
static void log_clear(void) { memset(LOG, 0, sizeof LOG); }

static int digit(int k)
{
    switch (k) {
    case KEY_0: return 0; case KEY_1: return 1; case KEY_2: return 2; case KEY_3: return 3; case KEY_4: return 4;
    case KEY_5: return 5; case KEY_6: return 6; case KEY_7: return 7; case KEY_8: return 8; case KEY_9: return 9;
    }
    return -1;
}

/* ---------------- Kampfbild ---------------- */
static void draw_battle(int mcol, int shield, int hero_hit)
{
    const mon_t *m = &MON[S.mon];
    char s[64];
    dclear(COL_BG);
    drect(0, 0, DWIDTH - 1, LH + 3, COL_PANEL);
    s[0] = 0; strcat(s, "Kampf "); cat_i(s, S.mon + 1); strcat(s, "/"); cat_i(s, NMON); strcat(s, ": "); strcat(s, m->name);
    dtext(5, 2, COL_GOLD, s);

    art(14, LH + 10, m->art, mcol);

    int rx = 214;
    dtext(rx, LH + 10, COL_TEXT, m->name);
    bar(rx, LH + 26, 160, S.mhp, m->hp, COL_RED);
    s[0] = 0; cat_i(s, S.mhp); strcat(s, "/"); cat_i(s, m->hp);
    dtext(rx, LH + 36, COL_DIM, s);
    dtext(rx, LH + 50, COL_DIM, m->special);

    art(rx + 10, LH + 70, shield ? HERO_SH : HERO, hero_hit ? COL_RED : COL_BLUE);
    dtext(rx + 60, LH + 74, COL_TEXT, "Du");
    bar(rx + 60, LH + 90, 100, S.hp, S.maxhp, COL_GREEN);
    s[0] = 0; cat_i(s, S.hp); strcat(s, "/"); cat_i(s, S.maxhp); strcat(s, " LP");
    dtext(rx + 60, LH + 100, COL_DIM, s);

    int ly = 128;
    drect(0, ly - 3, DWIDTH - 1, ly + NLOG * 12, COL_PANEL);
    for (int i = 0; i < NLOG; i++) dtext(6, ly + i * 12, i == NLOG - 1 ? COL_TEXT : COL_DIM, LOG[i]);

    int y = DHEIGHT - LH - 4;
    for (int i = 0; i < 6; i++) {
        int x0 = i * 66;
        drect(x0 + 1, y, x0 + 64, DHEIGHT - 1, i < NSK ? C_RGB(6, 8, 16) : C_RGB(8, 4, 4));
        dtext_opt(x0 + 33, y + 2, i < NSK ? COL_GOLD : COL_TEXT, C_NONE, DTEXT_CENTER, DTEXT_TOP,
                  i < NSK ? SK_KEY[i] : "PAUSE", -1);
    }
}

/* ---------------- Rechenaufgabe ---------------- */
typedef struct { char buf[3][16]; int cur; } inp_t;

static void draw_question(const question_t *q, int sk, const inp_t *in, int left, int total, const char *err)
{
    char s[64];
    dclear(COL_BG);
    drect(0, 0, DWIDTH - 1, LH + 3, COL_PANEL);
    dtext(5, 2, COL_GOLD, SK_NAME[sk]);
    s[0] = 0; cat_i(s, (left + 99) / 100); strcat(s, " s");
    dtext_opt(DWIDTH - 5, 2, left * 3 > total * 2 ? COL_GOLD : COL_TEXT, C_NONE, DTEXT_RIGHT, DTEXT_TOP, s, -1);
    int bw = (DWIDTH - 1) * left / total;
    drect(0, LH + 4, DWIDTH - 1, LH + 7, C_RGB(6, 6, 8));
    drect(0, LH + 4, bw, LH + 7, left * 3 > total * 2 ? COL_GOLD : (left * 4 < total ? COL_RED : COL_GREEN));

    int y = LH + 12;
    dtext(5, y, COL_DIM, TOPIC_NAME[q->topic]);
    y += LH;
    for (int i = 0; i < q->nlines; i++) { dtext(5, y, COL_TEXT, q->line[i]); y += LH; }
    y += 6;
    if (q->type == Q_MC) {
        for (int i = 0; i < q->nchoice; i++) {
            drect(4, y, 24, y + LH, C_RGB(6, 8, 16));
            s[0] = 'F'; s[1] = (char)('1' + i); s[2] = 0;
            dtext(7, y + 2, COL_GOLD, s);
            dtext(32, y + 2, COL_TEXT, q->choice[i]);
            y += LH + 4;
        }
    } else {
        int fw = (DWIDTH - 6) / q->nans;
        for (int i = 0; i < q->nans; i++) {
            int x = 4 + i * fw;
            s[0] = 0; strcat(s, q->lab[i]); strcat(s, "=");
            dtext(x, y + 5, COL_TEXT, s);
            int bx = x + textw(s) + 3, bx2 = x + fw - 10;
            drect_border(bx, y, bx2, y + LH + 6, i == in->cur ? C_RGB(6, 8, 16) : COL_BG, 1, i == in->cur ? COL_GOLD : COL_DIM);
            dtext(bx + 3, y + 5, COL_TEXT, in->buf[i]);
            if (i == in->cur) {
                int cx = bx + 3 + textw(in->buf[i]);
                drect(cx + 1, y + 3, cx + 2, y + LH + 3, COL_GOLD);
            }
        }
    }
    if (err) dtext(5, DHEIGHT - 2 * LH - 2, COL_RED, err);
    dtext(5, DHEIGHT - LH - 1, COL_DIM, q->type == Q_MC ? "F1-F4 waehlen   Schnell = kritischer Treffer!"
                                                         : "Zahl + EXE   (-) Minus   Schnell = kritisch!");
    dupdate();
}

/* Rueckgabe: 1 richtig, 0 falsch, 2 Zeit um. *fast = in erstem Drittel der Zeit */
static int ask(const question_t *q, int sk, int total, int *fast, int *choice, double *given)
{
    inp_t in;
    const char *err = NULL;
    int start = TICKS, dirty = 1, lastdraw = -1000;
    memset(&in, 0, sizeof in);
    clearevents();
    for (;;) {
        int left = start + total - TICKS;
        if (left <= 0) return 2;
        *fast = left * 3 > total * 2;
        if (dirty || TICKS - lastdraw >= 20) { draw_question(q, sk, &in, left, total, err); lastdraw = TICKS; dirty = 0; }
        key_event_t e = pollevent();
        if (e.type == KEYEV_NONE) { sleep_us(5000); continue; }
        if (e.type != KEYEV_DOWN) continue;
        int k = e.key;
        dirty = 1;
        if (g_menu_taste(k)) continue;      /* MENU: Spiel sichern, Hauptmenue, danach neu zeichnen */
        err = NULL;
        if (q->type == Q_MC) {
            int c = k == KEY_F1 || k == KEY_1 ? 0 : k == KEY_F2 || k == KEY_2 ? 1 : k == KEY_F3 || k == KEY_3 ? 2
                  : k == KEY_F4 || k == KEY_4 ? 3 : -1;
            if (c >= 0 && c < q->nchoice) { *choice = c; return c == q->correct; }
            continue;
        }
        char *b = in.buf[in.cur];
        size_t l = strlen(b);
        int dg = digit(k);
        if (dg >= 0) { if (l < 12) { b[l] = (char)('0' + dg); b[l + 1] = 0; } }
        else if (k == KEY_DOT) { if (l < 12 && !strchr(b, '.')) strcat(b, "."); }
        else if (k == KEY_NEG || k == KEY_MINUS) {
            if (b[0] == '-') memmove(b, b + 1, l);
            else if (l < 12) { memmove(b + 1, b, l + 1); b[0] = '-'; }
        }
        else if (k == KEY_DEL) { if (l) b[l - 1] = 0; }
        else if (k == KEY_UP || k == KEY_LEFT) { if (in.cur > 0) in.cur--; }
        else if (k == KEY_DOWN || k == KEY_RIGHT) { if (in.cur < q->nans - 1) in.cur++; }
        else if (k == KEY_EXE) {
            double v;
            if (mq_parse(b, &v)) { err = "Bitte eine Zahl eingeben."; continue; }
            if (in.cur < q->nans - 1) { in.cur++; continue; }
            int bad = 0;
            for (int i = 0; i < q->nans; i++) if (mq_parse(in.buf[i], &given[i])) { in.cur = i; bad = 1; }
            if (bad) { err = "Ein Feld ist noch leer."; continue; }
            return mq_check(q, given);
        }
    }
}

/* kurze Lerneinheit nach der Antwort */
static void explain(const question_t *q, int res, const char *head)
{
    char s[64], t[24];
    dclear(COL_BG);
    drect(0, 0, DWIDTH - 1, LH + 3, COL_PANEL);
    dtext(5, 2, res == 1 ? COL_GREEN : COL_RED, head);
    int y = LH + 10;
    s[0] = 0; strcat(s, "Richtig: ");
    if (q->type == Q_MC) strcat(s, q->choice[q->correct]);
    else for (int i = 0; i < q->nans; i++) {
        if (i) strcat(s, "   ");
        strcat(s, q->lab[i]); strcat(s, "="); mq_fmt(q->ans[i], t); strcat(s, t);
    }
    dtext(5, y, COL_GOLD, s);
    y += LH + 4;
    dtext(5, y, COL_DIM, "So geht's:");
    y += LH;
    for (int i = 0; i < q->nexpl && y < DHEIGHT - 2 * LH; i++) { dtext(12, y, COL_TEXT, q->expl[i]); y += LH; }
    dtext(5, DHEIGHT - LH - 1, COL_DIM, "EXE: zurueck in den Kampf");
    dupdate();
    for (;;) { int k = wait_key(); if (k == KEY_EXE || k == KEY_EXIT) return; }
}

/* ---------------- Kampf ---------------- */
static void flash_monster(void)
{
    for (int i = 0; i < 3; i++) {
        draw_battle(COL_RED, 0, 0); dupdate(); pause_ms(90);
        draw_battle(COL_TEXT, 0, 0); dupdate(); pause_ms(90);
    }
}

/* Rueckgabe: 1 gewonnen, 0 verloren, -1 gespeichert und beendet */
static int battle(void)
{
    const mon_t *m = &MON[S.mon];
    int turn = 0, shield = 0, cut_this_turn;
    char s[64];
    log_clear();
    log_add(m->intro);
    log_add("Waehle mit F1-F5 eine Faehigkeit.");
    for (;;) {
        draw_battle(COL_TEXT, shield, 0);
        dupdate();
        int k = wait_key();
        int sk = k == KEY_F1 ? 0 : k == KEY_F2 ? 1 : k == KEY_F3 ? 2 : k == KEY_F4 ? 3 : k == KEY_F5 ? 4 : -1;
        if (k == KEY_F6 || k == KEY_EXIT) {
            int x0 = 60, y0 = 60;
            drect_border(x0, y0, DWIDTH - 60, y0 + 80, COL_PANEL, 2, COL_GOLD);
            dtext(x0 + 14, y0 + 10, COL_GOLD, "Pause");
            dtext(x0 + 14, y0 + 30, COL_TEXT, "EXE  weiterkaempfen");
            dtext(x0 + 14, y0 + 46, COL_TEXT, "F1   speichern + beenden");
            dupdate();
            for (;;) {
                int k2 = wait_key();
                if (k2 == KEY_EXE || k2 == KEY_EXIT) break;
                if (k2 == KEY_F1) { save_game(); return -1; }
            }
            continue;
        }
        if (sk < 0) continue;

        /* Aufgabe holen (ohne Graph-Aufgaben, die passen hier nicht) */
        question_t q;
        int tries = 0;
        do { mq_make(&q, skill_topic(sk), m->diff); } while (q.graph && ++tries < 30);
        static const int TT[3] = { 6000, 4500, 3500 };
        int total = TT[m->diff] + S.timeb * 100;
        int fast = 0, choice = -1;
        double given[3] = { 0, 0, 0 };
        int r = ask(&q, sk, total, &fast, &choice, given);
        cut_this_turn = 0;

        if (r == 1) {
            int crit = fast ? 2 : 1;
            s[0] = 0;
            if (sk == SK_ORAKEL) {
                int heal = 6 * crit;
                S.hp += heal;
                if (S.hp > S.maxhp) S.hp = S.maxhp;
                strcat(s, crit > 1 ? "Kritisch! " : ""); strcat(s, "Das Orakel heilt dich: +"); cat_i(s, heal); strcat(s, " LP");
                log_add(s);
                if (S.mon == M_SPHINX) { S.mhp -= 4; log_add("Die Sphinx erschrickt vor der Antwort: 4 Schaden!"); flash_monster(); }
            } else {
                static const int BASE[NSK] = { 3, 4, 5, 1, 0 };
                int dmg = (BASE[sk] + (sk != SK_SCHILD ? S.dmgb : 0)) * crit;
                S.mhp -= dmg;
                if (sk == SK_SCHILD) shield = 1;
                if (sk == SK_KLINGE) cut_this_turn = 1;
                strcat(s, crit > 1 ? "KRITISCH! " : "Treffer! ");
                strcat(s, SK_KEY[sk]); strcat(s, ": "); cat_i(s, dmg); strcat(s, " Schaden");
                if (sk == SK_SCHILD) strcat(s, ", Schild bereit");
                log_add(s);
                flash_monster();
            }
            explain(&q, 1, crit > 1 ? "Richtig und schnell - kritischer Treffer!" : "Richtig!");
        } else {
            log_add(r == 2 ? "Zu langsam! Dein Angriff verpufft." : "Daneben! Die Rechnung stimmte nicht.");
            explain(&q, 0, r == 2 ? "Zeit abgelaufen" : "Leider falsch");
        }

        if (S.mhp <= 0) { S.mhp = 0; return 1; }

        /* --- das Monster greift an --- */
        turn++;
        int dmg = m->dmg + (int)(mq_rand() % 3) - 1;
        if (dmg < 1) dmg = 1;
        s[0] = 0;
        switch (S.mon) {
        case M_MINO:
            if (turn % 3 == 0) { dmg *= 2; strcat(s, "Der Minotaurus stuermt los! "); }
            else if (turn % 3 == 2) log_add("Der Minotaurus scharrt mit den Hufen...");
            break;
        case M_ZERBERUS: {
            int a = 1 + (int)(mq_rand() % 2), b = 1 + (int)(mq_rand() % 2), c = 1 + (int)(mq_rand() % 2);
            dmg = a + b + c;
            strcat(s, "Drei Bisse! ");
            break;
        }
        case M_CHIMAERE:
            if (turn % 2 == 0) { dmg += 2; strcat(s, "Feueratem! "); }
            break;
        }
        if (shield) {
            if (S.mon == M_MEDUSA) {
                S.mhp -= 3;
                log_add("Dein Schild spiegelt Medusas Blick: 3 Schaden!");
                flash_monster();
                if (S.mhp <= 0) { S.mhp = 0; return 1; }
            }
            strcat(s, "Dein Schild faengt den Angriff ab!");
            dmg = 0;
            shield = 0;
        } else {
            strcat(s, m->name); strcat(s, " trifft dich: -"); cat_i(s, dmg); strcat(s, " LP");
        }
        log_add(s);
        if (dmg > 0) {
            S.hp -= dmg;
            for (int i = 0; i < 2; i++) {
                draw_battle(COL_TEXT, shield, 1); dupdate(); pause_ms(110);
                draw_battle(COL_TEXT, shield, 0); dupdate(); pause_ms(110);
            }
        }
        if (S.hp <= 0) { S.hp = 0; return 0; }

        if (S.mon == M_HYDRA && !cut_this_turn && S.mhp < m->hp) {
            S.mhp += 2;
            if (S.mhp > m->hp) S.mhp = m->hp;
            log_add("Der Hydra wachsen Koepfe nach: +2 LP (Klinge hilft!)");
        }
    }
}

/* ---------------- Segen der Goetter nach jedem Sieg ---------------- */
static void blessing(void)
{
    int heal = S.maxhp / 3;
    S.hp += heal;
    if (S.hp > S.maxhp) S.hp = S.maxhp;
    for (;;) {
        char s[64];
        dclear(COL_BG);
        center(8, COL_GOLD, "Sieg! Die Goetter sind dir gnaedig.");
        s[0] = 0; strcat(s, "Du rastest: +"); cat_i(s, heal); strcat(s, " LP  (jetzt "); cat_i(s, S.hp); strcat(s, "/");
        cat_i(s, S.maxhp); strcat(s, ")");
        center(28, COL_TEXT, s);
        center(54, COL_TEXT, "Waehle einen Segen:");
        dtext(30, 80, COL_GOLD, "1  Zeus:    +1 Schaden fuer alle Angriffe");
        dtext(30, 100, COL_GOLD, "2  Athene:  +10 Sekunden Bedenkzeit");
        dtext(30, 120, COL_GOLD, "3  Apollon: +6 max. Leben, voll geheilt");
        s[0] = 0; strcat(s, "Bisher: Schaden +"); cat_i(s, S.dmgb); strcat(s, ", Zeit +"); cat_i(s, S.timeb); strcat(s, " s");
        center(156, COL_DIM, s);
        dupdate();
        int k = wait_key();
        if (k == KEY_1) { S.dmgb++; return; }
        if (k == KEY_2) { S.timeb += 10; return; }
        if (k == KEY_3) { S.maxhp += 6; S.hp = S.maxhp; return; }
    }
}

static void end_screen(int won)
{
    dclear(COL_BG);
    if (won) {
        static const char *LAUREL[] = { " \\\\  ~~~~~  //", "  \\\\(     )//", "   \\\\_____//", 0 };
        art(DWIDTH / 2 - 50, 30, LAUREL, COL_GOLD);
        center(80, COL_GOLD, "Typhon ist besiegt!");
        center(100, COL_TEXT, "Du bist ein Held der Parabeln.");
        center(116, COL_TEXT, "Die Goetter nehmen dich im Olymp auf.");
    } else {
        center(60, COL_RED, "Du bist gefallen...");
        char s[64];
        s[0] = 0; strcat(s, "Besiegt von: "); strcat(s, MON[S.mon].name);
        center(84, COL_TEXT, s);
        s[0] = 0; strcat(s, "Geschafft: "); cat_i(s, S.mon); strcat(s, " von "); cat_i(s, NMON); strcat(s, " Monstern");
        center(104, COL_TEXT, s);
        center(130, COL_DIM, "Tipp: Rechenweg nach jeder Frage lesen!");
    }
    center(196, COL_DIM, "EXE: weiter");
    dupdate();
    for (;;) { int k = wait_key(); if (k == KEY_EXE || k == KEY_EXIT) return; }
}

static void help_screen(void)
{
    dclear(COL_BG);
    center(4, COL_GOLD, "So kaempfst du");
    int y = 22;
    for (int i = 0; i < NSK; i++) {
        char s[64];
        s[0] = 'F'; s[1] = (char)('1' + i); s[2] = ' '; s[3] = 0; strcat(s, SK_NAME[i]);
        dtext(8, y, COL_GOLD, s);
        dtext(30, y + 12, COL_TEXT, SK_INFO[i]);
        y += 27;
    }
    dtext(8, y + 2, COL_TEXT, "Richtig = Treffer, im 1. Drittel der Zeit");
    dtext(8, y + 15, COL_TEXT, "= KRITISCH (doppelt). Falsch = du verfehlst.");
    dtext(8, y + 28, COL_TEXT, "Danach greift das Monster an.");
    dupdate();
    wait_key();
}

static void new_run(void)
{
    S.active = 1; S.mon = 0; S.maxhp = 30; S.hp = 30; S.dmgb = 0; S.timeb = 0;
    S.mhp = MON[0].hp;
    S.runs++;
}

int main(void)
{
    static const char *TEMPLE[] = {
        "      _____________",
        "     /_____________\\",
        "      | |  | |  | |",
        "      | |  | |  | |",
        "     _|_|__|_|__|_|_",
        "    |_______________|", 0 };
    int w, h;
    dsize("Ag", NULL, &w, &h);
    FH = h;
    LH = h + 3;
    int tid = timer_configure(TIMER_ANY, 10000, GINT_CALL(tick_cb));
    if (tid >= 0) timer_start(tid);

    memset(&S, 0, sizeof S);
    S.magic = SAVE_MAGIC;
    S.version = 1;
    gint_world_switch(GINT_CALL(do_load));
    g_sichern = save_game;      /* vor MENU und Ausschalten Spielstand sichern */
    gint_setrestart(1);         /* nach EXIT sofort wieder startbar */

    for (;;) {
        char s[64];
        dclear(COL_BG);
        art(DWIDTH / 2 - 80, 10, TEMPLE, COL_GOLD);
        center(84, COL_GOLD, "M Y T H O S");
        center(100, COL_DIM, "Besiege die Monster mit der Kraft der Parabeln");
        if (S.active) {
            s[0] = 0; strcat(s, "EXE   weiterkaempfen (Kampf "); cat_i(s, S.mon + 1); strcat(s, ": ");
            strcat(s, MON[S.mon].name); strcat(s, ")");
            dtext(50, 124, COL_TEXT, s);
            dtext(50, 140, COL_TEXT, "F6    neue Reise beginnen");
        } else dtext(50, 124, COL_TEXT, "EXE   Reise beginnen");
        dtext(50, 156, COL_TEXT, "F1    So kaempfst du");
        dtext(50, 172, COL_TEXT, "EXIT  beenden");
        s[0] = 0; strcat(s, "Bester Lauf: "); cat_i(s, S.best); strcat(s, "/"); cat_i(s, NMON);
        strcat(s, " Monster    Siege: "); cat_i(s, S.wins);
        center(200, COL_DIM, s);
        dupdate();

        int k = wait_key();
        mq_seed((unsigned int)TICKS * 2654435761u ^ 0x1b873593u);
        if (k == KEY_EXIT) break;
        if (k == KEY_F1) { help_screen(); continue; }
        if (k == KEY_F6 && S.active) new_run();
        else if (k != KEY_EXE) continue;
        else if (!S.active) new_run();

        save_game();
        for (;;) {
            int r = battle();
            if (r < 0) break;
            if (r == 0) {
                if (S.mon > S.best) S.best = S.mon;
                S.active = 0;
                save_game();
                end_screen(0);
                break;
            }
            S.mon++;
            if (S.mon > S.best) S.best = S.mon;
            if (S.mon >= NMON) {
                S.wins++;
                S.active = 0;
                S.mon = NMON - 1;
                save_game();
                end_screen(1);
                break;
            }
            blessing();
            S.mhp = MON[S.mon].hp;
            save_game();
        }
    }
    if (tid >= 0) timer_stop(tid);
    return 1;
}
