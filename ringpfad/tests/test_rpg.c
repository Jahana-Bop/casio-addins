/* PC-Test fuer die Spiellogik: viele Laeufe mit Zufallstasten.
 * Prueft, dass nichts ausserhalb der Karte landet und die Treppe immer erreichbar ist.
 * Mit -fsanitize=address,undefined uebersetzt findet er auch Speicherfehler. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rpgcore.h"

static int fails = 0;
static void fail(const char *s, int run) { if (fails < 20) printf("FEHLER (Lauf %d): %s\n", run, s); fails++; }

static int reachable(const game_t *g, int tx, int ty)
{
    static int seen[MH][MW];
    static int qx[MW * MH], qy[MW * MH];
    memset(seen, 0, sizeof seen);
    int h = 0, t = 0;
    qx[t] = g->px; qy[t] = g->py; t++; seen[g->py][g->px] = 1;
    while (h < t) {
        int x = qx[h], y = qy[h]; h++;
        if (x == tx && y == ty) return 1;
        static const int dx[4] = { 0, 1, 0, -1 }, dy[4] = { -1, 0, 1, 0 };
        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d], ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= MW || ny >= MH || seen[ny][nx] || g->map[ny][nx] == T_WALL) continue;
            seen[ny][nx] = 1; qx[t] = nx; qy[t] = ny; t++;
        }
    }
    return 0;
}

static void check(const game_t *g, int run)
{
    if (g->px < 1 || g->py < 1 || g->px >= MW - 1 || g->py >= MH - 1) fail("Spieler ausserhalb", run);
    if (g->map[g->py][g->px] == T_WALL) fail("Spieler in Wand", run);
    for (int i = 0; i < MAXE; i++) {
        const ent_t *e = &g->e[i];
        if (!e->alive) continue;
        if (e->x < 1 || e->y < 1 || e->x >= MW - 1 || e->y >= MH - 1) fail("Gegner ausserhalb", run);
        if (!EDEF[e->type].ghost && g->map[e->y][e->x] == T_WALL) fail("Gegner in Wand", run);
        if (e->x == g->px && e->y == g->py) fail("Gegner auf Spieler", run);
    }
    for (int i = 0; i < MAXP; i++)
        if (g->pr[i].alive && (g->pr[i].x < 0 || g->pr[i].y < 0 || g->pr[i].x >= MW || g->pr[i].y >= MH))
            fail("Pfeil ausserhalb", run);
}

int main(void)
{
    static game_t g;
    int floors = 0, kills_boss = 0;
    printf("persist_t: %d Bytes\n", (int)sizeof(persist_t));
    if (sizeof(persist_t) % 2) fail("Speichergroesse ungerade", 0);

    for (int run = 0; run < 400; run++) {
        g_init_persist(&g.P);
        g_new_run(&g, 1000u + (unsigned)run * 7919u);
        g.P.floor = run % NFLOORS;
        g_start_floor(&g);
        if (!reachable(&g, g.sx, g.sy)) fail("Treppe nicht erreichbar", run);
        int bossfloor = g_bossfloor(&g);
        if (bossfloor && !g_boss_alive(&g)) fail("kein Boss", run);
        srand((unsigned)run);
        for (int t = 0; t < 5000 && g.state == ST_PLAY; t++) {
            input_t in;
            memset(&in, 0, sizeof in);
            int k = rand() % 4;
            in.dx = k == 1 ? 1 : (k == 3 ? -1 : 0);
            in.dy = k == 0 ? -1 : (k == 2 ? 1 : 0);
            in.attack = rand() % 2;
            in.potion = rand() % 200 == 0;
            in.ring = rand() % 400 == 0;
            in.phial = rand() % 500 == 0;
            g.P.hp = g.P.maxhp;           /* unverwundbar fuer den Test */
            if (g.P.corrupt > 80) g.P.corrupt = 0;
            g_tick(&g, &in);
            check(&g, run);
        }
        if (bossfloor && !g_boss_alive(&g)) kills_boss++;
        if (g.state == ST_NEXT) floors++;
    }
    /* Ein ganzer Lauf: Boss sofort besiegen, alle Ebenen durch */
    g_init_persist(&g.P);
    g_new_run(&g, 42);
    for (int f = 0; f < NFLOORS; f++) {
        if (g.P.floor != f) { fail("Ebenenzaehler", f); break; }
        for (int i = 0; i < MAXE; i++) if (g.e[i].alive && g.e[i].type == E_BOSS) {
            g.e[i].hp = 1;
            g.px = g.e[i].x - 1; g.py = g.e[i].y; g.pdir = 1;
            g.map[g.py][g.px] = T_FLOOR;
            input_t in; memset(&in, 0, sizeof in); in.attack = 1;
            g.pacd = 0;
            g_tick(&g, &in);
        }
        if (!g.stairs_open) { fail("Treppe nach Boss zu", f); break; }
        g.px = g.sx; g.py = g.sy;
        unsigned char t = g.map[g.sy][g.sx];
        if (f == NFLOORS - 1 && t != T_RIFT) fail("kein Flammenschlund am Ende", f);
        if (f < NFLOORS - 1) { g.P.floor++; g_start_floor(&g); }
    }
    int s = g_end_run(&g, 1);
    if (s < 30 || g.P.wins != 1 || g.P.active) fail("Laufende falsch", 0);

    printf("Treppen erreicht: %d, Bosse besiegt: %d\n", floors, kills_boss);
    printf("%d Fehler\n", fails);
    return fails != 0;
}
