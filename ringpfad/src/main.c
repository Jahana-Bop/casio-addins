/* RINGPFAD - Action-Roguelite fuer Casio fx-CG50 (gint)
 * Hier: Zeichnen, Tasten, Menues, Speichern. Die Spielregeln stehen in rpgcore.c. */
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/timer.h>
#include <gint/clock.h>
#include <gint/gint.h>
#include <gint/bfile.h>
#include <stdint.h>
#include <string.h>
#include "rpgcore.h"

#define TS 16                        /* Kachelgroesse in Pixeln */
#define OY 28                        /* Hoehe der Statusleiste */
#define OX ((DWIDTH - MW * TS) / 2)  /* Karte waagerecht mittig */
#define TICK 4                       /* Spieltakt: 4 x 10 ms = 40 ms */

static game_t G;
static volatile int TICKS;           /* zaehlt alle 10 ms hoch (Timer) */

static int tick_cb(void)
{
    TICKS++;
    return TIMER_CONTINUE;
}

/* ---------------- Farben ---------------- */
static const int WALLC[5]  = { C_RGB(12, 9, 4), C_RGB(9, 9, 10), C_RGB(3, 9, 3), C_RGB(7, 8, 10), C_RGB(10, 3, 2) };
static const int WALLD[5]  = { C_RGB(7, 5, 2), C_RGB(5, 5, 6), C_RGB(1, 5, 1), C_RGB(4, 5, 6), C_RGB(6, 1, 1) };
static const int FLOORC[5] = { C_RGB(14, 20, 9), C_RGB(16, 15, 14), C_RGB(8, 13, 7), C_RGB(13, 14, 15), C_RGB(16, 9, 6) };
static const int ECOL[E_NTYPES] = { C_RGB(14, 14, 14), C_RGB(5, 13, 4), C_RGB(12, 12, 3), C_RGB(12, 3, 14),
                                    C_RGB(24, 28, 31), C_RGB(13, 8, 4), C_RGB(24, 2, 2) };
#define COL_BAR   C_RGB(3, 3, 5)
#define COL_GOLD  C_RGB(31, 26, 4)
#define COL_HP    C_RGB(28, 3, 3)
#define COL_RING  C_RGB(20, 4, 24)
#define COL_TEXT  C_RGB(28, 28, 28)
#define COL_DIM   C_RGB(16, 16, 18)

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

static void cat_i(char *s, int v)
{
    char t[12];
    itoa_s(v, t);
    strcat(s, t);
}

static void center(int y, int col, const char *s)
{
    dtext_opt(DWIDTH / 2, y, col, C_NONE, DTEXT_CENTER, DTEXT_TOP, s, -1);
}

/* Ring als Bild (Kreis aus Punkten) */
static void ring_pic(int cx, int cy, int r, int w, int col)
{
    int ro = (r + w) * (r + w), ri = r * r;
    for (int dy = -r - w; dy <= r + w; dy++)
        for (int dx = -r - w; dx <= r + w; dx++) {
            int d = dx * dx + dy * dy;
            if (d <= ro && d >= ri) dpixel(cx + dx, cy + dy, col);
        }
}

/* ---------------- Speichern ----------------
 * Dateizugriffe gehen nur ueber das Casio-Betriebssystem. Darum wird mit
 * gint_world_switch() kurz zum OS gewechselt und danach zurueck. */
static void savepath(uint16_t *p)
{
    const char *s = "\\\\fls0\\RINGPFAD.sav";
    int i = 0;
    for (; s[i]; i++) p[i] = (uint16_t)s[i];
    p[i] = 0;
}

static int do_save(void)
{
    uint16_t p[40];
    int size = sizeof(persist_t);
    savepath(p);
    BFile_Remove(p);
    if (BFile_Create(p, 1 /* Datei */, &size) < 0) return -1;
    int fd = BFile_Open(p, 2 /* nur schreiben */);
    if (fd < 0) return -2;
    BFile_Write(fd, &G.P, sizeof(persist_t));
    BFile_Close(fd);
    return 0;
}

static int do_load(void)
{
    uint16_t p[40];
    persist_t tmp;
    savepath(p);
    int fd = BFile_Open(p, 1 /* nur lesen */);
    if (fd < 0) return -1;
    int r = BFile_Read(fd, &tmp, sizeof tmp, 0);
    BFile_Close(fd);
    if (r != (int)sizeof tmp || tmp.magic != SAVE_MAGIC || tmp.version != SAVE_VERSION) return -2;
    G.P = tmp;
    return 0;
}

static int save_game(void) { return gint_world_switch(GINT_CALL(do_save)); }
static int load_game(void) { return gint_world_switch(GINT_CALL(do_load)); }

/* ---------------- Spielfeld zeichnen ---------------- */
static void draw_ent(int x, int y, int col, char letter, int tcol)
{
    int px = OX + x * TS, py = OY + y * TS;
    char s[2] = { letter, 0 };
    drect(px + 1, py + 1, px + TS - 2, py + TS - 2, col);
    dtext(px + 5, py + 3, tcol, s);
}

static void bar(int x, int y, int w, int h, int val, int max, int col)
{
    drect(x, y, x + w, y + h, C_RGB(8, 8, 9));
    if (max > 0 && val > 0) {
        int f = w * (val > max ? max : val) / max;
        drect(x, y, x + f, y + h, col);
    }
}

static void draw_status(void)
{
    game_t *g = &G;
    persist_t *P = &g->P;
    char s[48];
    drect(0, 0, DWIDTH - 1, OY - 1, COL_BAR);

    dtext(4, 2, COL_TEXT, "LP");
    bar(20, 4, 60, 7, P->hp, P->maxhp, COL_HP);
    s[0] = 0; cat_i(s, P->hp); strcat(s, "/"); cat_i(s, P->maxhp);
    dtext(86, 2, COL_TEXT, s);

    s[0] = 0; strcat(s, "Gold "); cat_i(s, P->gold);
    dtext(146, 2, COL_GOLD, s);
    s[0] = 0; strcat(s, "Trank "); cat_i(s, P->potions);
    dtext(214, 2, C_RGB(31, 12, 12), s);
    s[0] = 0; strcat(s, "Phiole "); cat_i(s, P->phials);
    dtext(290, 2, C_RGB(18, 24, 31), s);

    if (g->msgt > 0) {
        dtext(4, 15, C_WHITE, g->msg);
    } else {
        strcpy(s, AREA_NAME[g_area(g)]);
        strcat(s, " ");
        cat_i(s, g->P.floor % 3 + 1);
        strcat(s, "/3");
        if (g->invis > 0) strcat(s, "   (unsichtbar)");
        dtext(4, 15, COL_DIM, s);
    }
    dtext(266, 15, COL_TEXT, "Ring");
    bar(298, 17, 92, 7, P->corrupt, 100, COL_RING);
}

static void draw_game(void)
{
    game_t *g = &G;
    int a = g_area(g);
    dclear(C_BLACK);
    drect(OX, OY, OX + MW * TS - 1, OY + MH * TS - 1, FLOORC[a]);

    for (int y = 0; y < MH; y++)
        for (int x = 0; x < MW; x++) {
            int px = OX + x * TS, py = OY + y * TS;
            switch (g->map[y][x]) {
            case T_WALL:
                drect(px, py, px + TS - 1, py + TS - 1, WALLC[a]);
                drect(px, py + TS - 4, px + TS - 1, py + TS - 1, WALLD[a]);
                break;
            case T_STAIRS:
                drect(px + 2, py + 2, px + 13, py + 13, C_RGB(8, 5, 2));
                for (int i = 0; i < 3; i++) dline(px + 3, py + 4 + 4 * i, px + 12, py + 4 + 4 * i, C_RGB(22, 16, 8));
                break;
            case T_CHEST:
                drect(px + 2, py + 5, px + 13, py + 13, C_RGB(18, 10, 2));
                drect(px + 2, py + 8, px + 13, py + 9, COL_GOLD);
                break;
            case T_POTION:
                drect(px + 6, py + 2, px + 9, py + 5, C_RGB(22, 22, 22));
                drect(px + 4, py + 6, px + 11, py + 13, C_RGB(28, 2, 4));
                break;
            case T_GOLD:
                drect(px + 5, py + 6, px + 10, py + 11, COL_GOLD);
                break;
            case T_RIFT:
                drect(px + 1, py + 1, px + 14, py + 14, (g->tick / 4) % 2 ? C_RGB(31, 12, 0) : C_RGB(31, 22, 0));
                break;
            }
        }

    /* Pfeile / Feuerbaelle */
    for (int i = 0; i < MAXP; i++) {
        proj_t *p = &g->pr[i];
        if (!p->alive) continue;
        int px = OX + p->x * TS + 8, py = OY + p->y * TS + 8;
        if (p->dx) drect(px - 5, py - 1, px + 5, py + 1, C_RGB(31, 20, 4));
        else drect(px - 1, py - 5, px + 1, py + 5, C_RGB(31, 20, 4));
    }

    /* Gegner */
    for (int i = 0; i < MAXE; i++) {
        ent_t *e = &g->e[i];
        if (!e->alive) continue;
        int col = e->flash ? C_WHITE : ECOL[e->type];
        int tcol = (e->type == E_GHOST || e->flash) ? C_BLACK : C_WHITE;
        char letter = EDEF[e->type].letter;
        if (e->type == E_BOSS) letter = BOSS_NAME[g_area(g)][0];
        draw_ent(e->x, e->y, col, letter, tcol);
        if (e->stun) dline(OX + e->x * TS + 2, OY + e->y * TS + 2, OX + e->x * TS + 13, OY + e->y * TS + 2, C_RGB(18, 24, 31));
        if (e->type == E_BOSS || e->hp < e->maxhp) {
            int px = OX + e->x * TS;
            int py = OY + e->y * TS;
            int w = 13 * e->hp / e->maxhp;
            drect(px + 1, py, px + 14, py, C_BLACK);
            if (w > 0) drect(px + 1, py, px + w, py, COL_HP);
        }
    }

    /* Spieler */
    {
        int px = OX + g->px * TS, py = OY + g->py * TS;
        int blink = g->phit > 0 && (g->phit / 2) % 2;
        if (g->invis > 0) {
            int c = C_RGB(24, 24, 28);
            dline(px + 1, py + 1, px + 14, py + 1, c);
            dline(px + 1, py + 14, px + 14, py + 14, c);
            dline(px + 1, py + 1, px + 1, py + 14, c);
            dline(px + 14, py + 1, px + 14, py + 14, c);
        } else {
            draw_ent(g->px, g->py, blink ? C_WHITE : C_RGB(4, 10, 24), '@', blink ? C_BLACK : COL_GOLD);
        }
        /* Blickrichtung */
        static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
        int cx = px + 7 + dx[g->pdir] * 7, cy = py + 7 + dy[g->pdir] * 7;
        drect(cx - 1, cy - 1, cx + 1, cy + 1, COL_GOLD);
    }

    /* Schwerthieb */
    if (g->slash > 0) {
        int px = OX + g->slx * TS, py = OY + g->sly * TS;
        dline(px + 2, py + 2, px + 13, py + 13, C_WHITE);
        dline(px + 13, py + 2, px + 2, py + 13, C_WHITE);
    }

    draw_status();
}

/* ---------------- Bildschirme ---------------- */
static int wait_key(void)
{
    key_event_t e = getkey();
    return e.key;
}

static void help_screen(void)
{
    static const char *L[] = {
        "Ein verfluchter Ring ist dir in die Haende",
        "gefallen. Bringe ihn durch fuenf Gebiete",
        "zum Feuerberg und wirf ihn dort in den",
        "Flammenschlund. Jedes Gebiet hat 3 Ebenen,",
        "auf der dritten wartet ein Boss.",
        "",
        "Pfeile: laufen       SHIFT oder EXE: Schwert",
        "ALPHA: Heiltrank     F1: Ring (unsichtbar)",
        "F2: Phiole (Feinde kurz starr)",
        "EXIT: Pause, Speichern",
        "",
        "Der Ring hilft, erhoeht aber die Verderbnis.",
        "Bei 100 hat er dich verschlungen.",
        "Nach dem Lauf wird Gold zu Splittern. Damit",
        "kaufst du im Lager dauerhafte Staerke.",
    };
    dclear(C_BLACK);
    center(2, COL_GOLD, "Hilfe");
    for (int i = 0; i < (int)(sizeof L / sizeof L[0]); i++) dtext(8, 18 + 13 * i, COL_TEXT, L[i]);
    dupdate();
    wait_key();
}

static void camp_screen(void)
{
    persist_t *P = &G.P;
    const char *note = NULL;
    for (;;) {
        char s[64];
        dclear(C_BLACK);
        ring_pic(DWIDTH - 40, 36, 16, 3, COL_GOLD);
        dtext(10, 6, COL_GOLD, "Lager");
        s[0] = 0; strcat(s, "Splitter: "); cat_i(s, P->shards);
        dtext(10, 22, COL_TEXT, s);
        for (int i = 0; i < 4; i++) {
            int y = 50 + 26 * i;
            s[0] = 0; cat_i(s, i + 1); strcat(s, ": "); strcat(s, UPG_NAME[i]);
            dtext(10, y, C_WHITE, s);
            s[0] = 0; strcat(s, "Stufe "); cat_i(s, P->lv[i]); strcat(s, "/5");
            if (P->lv[i] < UPG_MAX) { strcat(s, "   Kosten "); cat_i(s, g_upg_cost(P, i)); }
            else strcat(s, "   (voll)");
            dtext(28, y + 12, COL_DIM, s);
        }
        if (note) dtext(10, 160, COL_GOLD, note);
        dtext(10, 180, COL_DIM, "Gilt ab dem naechsten neuen Lauf.");
        dtext(10, 196, COL_DIM, "1-4: kaufen      EXIT: zurueck");
        dupdate();

        int k = wait_key();
        int i = -1;
        if (k == KEY_1) i = 0;
        else if (k == KEY_2) i = 1;
        else if (k == KEY_3) i = 2;
        else if (k == KEY_4) i = 3;
        else if (k == KEY_EXIT || k == KEY_EXE) return;
        if (i < 0) continue;
        if (P->lv[i] >= UPG_MAX) note = "Schon ganz ausgebaut.";
        else if (P->shards < g_upg_cost(P, i)) note = "Nicht genug Splitter.";
        else {
            P->shards -= g_upg_cost(P, i);
            P->lv[i]++;
            save_game();
            note = "Gekauft und gespeichert!";
        }
    }
}

static void end_screen(int won, int shards)
{
    char s[64];
    dclear(C_BLACK);
    if (won) {
        ring_pic(DWIDTH / 2, 60, 22, 4, C_RGB(31, 14, 0));
        center(100, COL_GOLD, "Der Ring ist vernichtet!");
        center(116, COL_TEXT, "Du hast den Feuerberg bezwungen.");
    } else {
        center(50, COL_HP, "Ende des Laufs");
        center(70, COL_TEXT, G.msg);
        s[0] = 0; strcat(s, "Erreicht: "); strcat(s, AREA_NAME[g_area(&G)]);
        strcat(s, " "); cat_i(s, G.P.floor % 3 + 1); strcat(s, "/3");
        center(96, COL_TEXT, s);
    }
    s[0] = 0; strcat(s, "+"); cat_i(s, shards); strcat(s, " Splitter (jetzt "); cat_i(s, G.P.shards); strcat(s, ")");
    center(140, COL_GOLD, s);
    center(190, COL_DIM, "EXE: weiter");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE || k == KEY_EXIT) return;
    }
}

/* Rueckgabe: 0 weiter, 1 speichern und beenden, 2 aufgeben */
static int pause_menu(void)
{
    int x0 = 70, y0 = 60, x1 = DWIDTH - 70, y1 = 170;
    drect_border(x0, y0, x1, y1, COL_BAR, 2, COL_GOLD);
    center(y0 + 8, COL_GOLD, "Pause");
    dtext(x0 + 14, y0 + 32, COL_TEXT, "EXE   weiterspielen");
    dtext(x0 + 14, y0 + 50, COL_TEXT, "F1    speichern + beenden");
    dtext(x0 + 14, y0 + 68, COL_TEXT, "F6    Lauf aufgeben");
    dtext(x0 + 14, y0 + 90, COL_DIM, "(beim Weiterspielen beginnt");
    dtext(x0 + 14, y0 + 100, COL_DIM, " diese Ebene neu)");
    dupdate();
    for (;;) {
        int k = wait_key();
        if (k == KEY_EXE || k == KEY_EXIT) return 0;
        if (k == KEY_F1) return 1;
        if (k == KEY_F6) return 2;
    }
}

/* ---------------- Spielschleife ---------------- */
static void run_game(void)
{
    /* "gedrueckt"-Merker, damit Tasten aus dem Menue nicht sofort ausloesen */
    int pA = 1, pF1 = 1, pF2 = 1, pX = 1;
    int last = TICKS;
    clearevents();

    for (;;) {
        while (TICKS - last < TICK) sleep_us(2000);
        last += TICK;
        if (TICKS - last > 4 * TICK) last = TICKS;

        clearevents();
        input_t in;
        memset(&in, 0, sizeof in);
        in.dx = (keydown(KEY_RIGHT) ? 1 : 0) - (keydown(KEY_LEFT) ? 1 : 0);
        in.dy = (keydown(KEY_DOWN) ? 1 : 0) - (keydown(KEY_UP) ? 1 : 0);
        in.attack = keydown(KEY_SHIFT) || keydown(KEY_EXE);
        int a = keydown(KEY_ALPHA) != 0, f1 = keydown(KEY_F1) != 0, f2 = keydown(KEY_F2) != 0;
        int x = keydown(KEY_EXIT) != 0;
        in.potion = a && !pA;
        in.ring = f1 && !pF1;
        in.phial = f2 && !pF2;
        pA = a; pF1 = f1; pF2 = f2;

        if (x && !pX) {
            draw_game();
            int r = pause_menu();
            if (r == 1) { save_game(); return; }
            if (r == 2) {
                strcpy(G.msg, "Du hast aufgegeben.");
                int s = g_end_run(&G, 0);
                save_game();
                end_screen(0, s);
                return;
            }
            last = TICKS;
            clearevents();
            pA = pF1 = pF2 = 1;
            x = 1;
        }
        pX = x;

        g_tick(&G, &in);
        draw_game();
        dupdate();

        if (G.state == ST_NEXT) {
            G.P.floor++;
            g_start_floor(&G);
            save_game();
            last = TICKS;
        } else if (G.state == ST_DEAD) {
            int s = g_end_run(&G, 0);
            save_game();
            end_screen(0, s);
            return;
        } else if (G.state == ST_WON) {
            int s = g_end_run(&G, 1);
            save_game();
            end_screen(1, s);
            return;
        }
    }
}

/* ---------------- Titelbild ---------------- */
int main(void)
{
    int tid = timer_configure(TIMER_ANY, 10000, GINT_CALL(tick_cb));
    if (tid >= 0) timer_start(tid);

    g_init_persist(&G.P);
    if (load_game() != 0) g_init_persist(&G.P);

    for (;;) {
        char s[64];
        persist_t *P = &G.P;
        dclear(C_BLACK);
        ring_pic(DWIDTH / 2, 40, 20, 4, COL_GOLD);
        center(74, COL_GOLD, "R I N G P F A D");
        center(90, COL_DIM, "Ein Ring. Fuenf Gebiete. Ein Feuerberg.");
        if (P->active) {
            s[0] = 0; strcat(s, "EXE   weiterspielen ("); strcat(s, AREA_NAME[P->floor / 3 > 4 ? 4 : P->floor / 3]);
            strcat(s, " "); cat_i(s, P->floor % 3 + 1); strcat(s, "/3)");
            dtext(60, 116, C_WHITE, s);
            dtext(60, 132, C_WHITE, "F6    neuer Lauf");
        } else {
            dtext(60, 116, C_WHITE, "EXE   neuer Lauf");
        }
        s[0] = 0; strcat(s, "F1    Lager (Splitter: "); cat_i(s, P->shards); strcat(s, ")");
        dtext(60, 148, C_WHITE, s);
        dtext(60, 164, C_WHITE, "F2    Hilfe");
        dtext(60, 180, C_WHITE, "EXIT  beenden");
        s[0] = 0; strcat(s, "Siege: "); cat_i(s, P->wins); strcat(s, "   Bester Lauf: Ebene "); cat_i(s, P->best);
        center(204, COL_DIM, s);
        dupdate();

        int k = wait_key();
        unsigned int seed = (unsigned int)TICKS * 2654435761u ^ 0x5bd1e995u;
        if (k == KEY_EXE) {
            if (!P->active) g_new_run(&G, seed);
            else g_start_floor(&G);
            save_game();
            run_game();
        } else if (k == KEY_F6 && P->active) {
            g_end_run(&G, 0);
            g_new_run(&G, seed);
            save_game();
            run_game();
        } else if (k == KEY_F1) {
            camp_screen();
        } else if (k == KEY_F2) {
            help_screen();
        } else if (k == KEY_EXIT) {
            break;
        }
    }
    if (tid >= 0) timer_stop(tid);
    return 1;
}
