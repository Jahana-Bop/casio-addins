/* RINGPFAD - Spiellogik. Reines C99, nur <string.h>. */
#include <string.h>
#include "rpgcore.h"

/*                     Name             Zeichen LP Schaden Tempo Fern Geist */
const edef_t EDEF[E_NTYPES] = {
    { "Wolf",           'w',  3, 1,  4, 0, 0 },
    { "Ork",            'o',  5, 2,  6, 0, 0 },
    { "Bogenschuetze",  'b',  4, 2,  8, 1, 0 },
    { "Spinne",         's',  4, 1,  5, 0, 0 },
    { "Geist",          'g',  6, 2,  8, 0, 1 },
    { "Troll",          'T', 14, 3, 11, 0, 0 },
    { "Boss",           'B', 20, 2,  7, 0, 0 },
};

const char *AREA_NAME[5] = { "Huegelland", "Alte Mine", "Spinnenwald", "Nebelmoor", "Feuerberg" };
const char *BOSS_NAME[5] = { "Leitwolf", "Hoehlentroll", "Riesenspinne", "Moorschatten", "Schattenfuerst" };
const char *UPG_NAME[4]  = { "Zaehigkeit: +2 Leben", "Klinge: +1 Schaden", "Vorrat: +1 Heiltrank",
                             "Ringwille: -2 Verderbnis" };

/* Richtungen: 0 hoch, 1 rechts, 2 runter, 3 links */
static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { -1, 0, 1, 0 };

static int DIST[MH][MW];   /* Wegelaenge vom Start (Breitensuche) */

/* ---------------- Hilfen ---------------- */
static unsigned int rnd(game_t *g)
{
    unsigned int x = g->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    g->rng = x ? x : 1;
    return g->rng;
}
static int rr(game_t *g, int n) { return n <= 0 ? 0 : (int)(rnd(g) % (unsigned int)n); }
static int iabs(int v) { return v < 0 ? -v : v; }
static int inside(int x, int y) { return x >= 1 && x < MW - 1 && y >= 1 && y < MH - 1; }

static void say(game_t *g, const char *s)
{
    strncpy(g->msg, s, sizeof g->msg - 1);
    g->msg[sizeof g->msg - 1] = 0;
    g->msgt = 70;
}

static int enemy_at(const game_t *g, int x, int y)
{
    for (int i = 0; i < MAXE; i++)
        if (g->e[i].alive && g->e[i].x == x && g->e[i].y == y) return i;
    return -1;
}

int g_area(const game_t *g) { int a = g->P.floor / 3; return a > 4 ? 4 : (a < 0 ? 0 : a); }
int g_bossfloor(const game_t *g) { return g->P.floor % 3 == 2; }
int g_boss_alive(const game_t *g)
{
    for (int i = 0; i < MAXE; i++) if (g->e[i].alive && g->e[i].type == E_BOSS) return 1;
    return 0;
}

void g_init_persist(persist_t *P)
{
    memset(P, 0, sizeof *P);
    P->magic = SAVE_MAGIC;
    P->version = SAVE_VERSION;
}

int g_upg_cost(const persist_t *P, int i) { return (P->lv[i] + 1) * 8; }

/* ---------------- Gegner erzeugen ---------------- */
static int spawn(game_t *g, int type, int x, int y)
{
    for (int i = 0; i < MAXE; i++) {
        if (g->e[i].alive) continue;
        ent_t *e = &g->e[i];
        const edef_t *d = &EDEF[type];
        int fl = g->P.floor;
        memset(e, 0, sizeof *e);
        e->type = type; e->x = x; e->y = y; e->alive = 1;
        e->hp = d->hp + fl / 3;
        e->dmg = d->dmg + fl / 6;
        e->spd = d->spd;
        if (type == E_BOSS) {
            int a = g_area(g);
            e->hp = 20 + 12 * a;
            e->dmg = 2 + a / 2;
            e->spd = a >= 3 ? 6 : 7;
        }
        e->maxhp = e->hp;
        e->mcd = e->spd + rr(g, e->spd);
        e->acd = 25;
        return i;
    }
    return -1;
}

static int pick_type(game_t *g)
{
    static const unsigned char T[5][4] = {
        { E_WOLF, E_WOLF, E_ORK, E_WOLF },
        { E_ORK, E_ARCHER, E_ORK, E_TROLL },
        { E_SPIDER, E_SPIDER, E_WOLF, E_ARCHER },
        { E_GHOST, E_ORK, E_SPIDER, E_GHOST },
        { E_ORK, E_ARCHER, E_TROLL, E_GHOST },
    };
    return T[g_area(g)][rr(g, 4)];
}

/* ---------------- Karte ---------------- */
static void bfs(const game_t *g, int sx, int sy)
{
    static short qx[MW * MH], qy[MW * MH];
    int h = 0, t = 0;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) DIST[y][x] = -1;
    DIST[sy][sx] = 0;
    qx[t] = (short)sx; qy[t] = (short)sy; t++;
    while (h < t) {
        int x = qx[h], y = qy[h]; h++;
        for (int d = 0; d < 4; d++) {
            int nx = x + DX[d], ny = y + DY[d];
            if (nx < 0 || ny < 0 || nx >= MW || ny >= MH) continue;
            if (g->map[ny][nx] == T_WALL || DIST[ny][nx] >= 0) continue;
            DIST[ny][nx] = DIST[y][x] + 1;
            qx[t] = (short)nx; qy[t] = (short)ny; t++;
        }
    }
}

static void place_item(game_t *g, int tile, int mind)
{
    for (int t = 0; t < 400; t++) {
        int x = 1 + rr(g, MW - 2), y = 1 + rr(g, MH - 2);
        if (g->map[y][x] == T_FLOOR && DIST[y][x] >= mind) { g->map[y][x] = (unsigned char)tile; return; }
    }
}

/* Hoehle: ein Zufallswanderer graebt Gaenge (dadurch ist alles verbunden) */
static void gen_cave(game_t *g)
{
    memset(g->map, T_WALL, sizeof g->map);
    int x = 3 + rr(g, MW - 6), y = 2 + rr(g, MH - 4);
    int sx = x, sy = y;
    int need = (MW - 2) * (MH - 2) * 45 / 100, have = 0;
    for (int it = 0; it < 30000 && have < need; it++) {
        if (g->map[y][x] == T_WALL) { g->map[y][x] = T_FLOOR; have++; }
        int d = rr(g, 4), nx = x + DX[d], ny = y + DY[d];
        if (inside(nx, ny)) { x = nx; y = ny; }
    }
    g->px = sx; g->py = sy;
    bfs(g, sx, sy);

    int best = -1;
    for (int yy = 0; yy < MH; yy++)
        for (int xx = 0; xx < MW; xx++)
            if (DIST[yy][xx] > best) { best = DIST[yy][xx]; g->sx = xx; g->sy = yy; }
    g->map[g->sy][g->sx] = T_STAIRS;
    g->stairs_open = 1;

    if (rr(g, 100) < 45) place_item(g, T_CHEST, 4);
    if (rr(g, 100) < 25) place_item(g, T_POTION, 3);

    int n = 3 + g->P.floor / 2;
    if (n > 10) n = 10;
    for (int i = 0; i < n; i++) {
        for (int t = 0; t < 300; t++) {
            int ex = 1 + rr(g, MW - 2), ey = 1 + rr(g, MH - 2);
            if (g->map[ey][ex] == T_FLOOR && DIST[ey][ex] >= 6 && enemy_at(g, ex, ey) < 0) {
                spawn(g, pick_type(g), ex, ey);
                break;
            }
        }
    }
}

/* Bosskammer: grosser Raum mit Saeulen */
static void gen_boss(game_t *g)
{
    static const int pil[6][2] = { { 6, 3 }, { 6, 8 }, { 11, 4 }, { 12, 7 }, { 17, 3 }, { 17, 8 } };
    memset(g->map, T_WALL, sizeof g->map);
    for (int y = 1; y < MH - 1; y++)
        for (int x = 1; x < MW - 1; x++) g->map[y][x] = T_FLOOR;
    for (int i = 0; i < 6; i++) g->map[pil[i][1]][pil[i][0]] = T_WALL;
    g->px = 2; g->py = MH / 2;
    g->sx = MW - 3; g->sy = MH / 2;
    g->stairs_open = 0;
    spawn(g, E_BOSS, MW - 4, MH / 2);
    int a = g_area(g);
    for (int i = 0; i < a; i++) spawn(g, pick_type(g), MW - 6, 2 + 2 * i);
    if (rr(g, 100) < 60) g->map[1][1] = T_POTION;
}

void g_start_floor(game_t *g)
{
    g->rng = g->P.seed ^ ((unsigned int)(g->P.floor + 1) * 2654435761u);
    if (!g->rng) g->rng = 1;
    memset(g->e, 0, sizeof g->e);
    memset(g->pr, 0, sizeof g->pr);
    g->pdir = 2; g->pmcd = 0; g->pacd = 0; g->phit = 0; g->invis = 0;
    g->slash = 0; g->state = ST_PLAY; g->msgt = 0; g->tick = 0;
    if (g_bossfloor(g)) gen_boss(g);
    else gen_cave(g);

    char m[44];
    if (g_bossfloor(g)) {
        strcpy(m, BOSS_NAME[g_area(g)]);
        strcat(m, " erwartet dich!");
    } else {
        strcpy(m, AREA_NAME[g_area(g)]);
        strcat(m, " - Ebene ");
        size_t l = strlen(m);
        m[l] = (char)('1' + g->P.floor % 3); m[l + 1] = 0;
    }
    say(g, m);
}

void g_new_run(game_t *g, unsigned int seed)
{
    persist_t *P = &g->P;
    P->active = 1;
    P->floor = 0;
    P->maxhp = 10 + 2 * P->lv[0];
    P->hp = P->maxhp;
    P->dmg = 2 + P->lv[1];
    P->potions = 1 + P->lv[2];
    P->phials = 1;
    P->speed = 0;
    P->corrupt = 0;
    P->gold = 0;
    P->seed = seed ? seed : 12345u;
    P->runs++;
    g_start_floor(g);
}

int g_end_run(game_t *g, int won)
{
    persist_t *P = &g->P;
    int s = won ? P->gold + 30 : P->gold / 2 + P->floor;
    P->shards += s;
    if (P->floor + 1 > P->best) P->best = P->floor + 1;
    if (won) P->wins++;
    P->active = 0;
    return s;
}

/* ---------------- Kampf ---------------- */
static void hurt_player(game_t *g, int dmg)
{
    if (g->phit > 0 || g->state != ST_PLAY) return;
    g->P.hp -= dmg;
    g->phit = 15;
    if (g->P.hp <= 0) {
        g->P.hp = 0;
        g->state = ST_DEAD;
        say(g, "Du bist gefallen...");
    }
}

static void kill_enemy(game_t *g, ent_t *e)
{
    e->alive = 0;
    if (e->type == E_BOSS) {
        g->stairs_open = 1;
        if (g_area(g) == 4) {
            g->map[g->sy][g->sx] = T_RIFT;
            say(g, "Der Flammenschlund ist offen!");
        } else {
            g->map[g->sy][g->sx] = T_STAIRS;
            say(g, "Der Weg ist frei!");
        }
        if (g->map[e->y][e->x] == T_FLOOR) g->map[e->y][e->x] = T_POTION;
        g->P.gold += 10 + 5 * g_area(g);
        return;
    }
    if (g->map[e->y][e->x] != T_FLOOR) return;
    int r = rr(g, 100);
    if (r < 35) g->map[e->y][e->x] = T_GOLD;
    else if (r < 43) g->map[e->y][e->x] = T_POTION;
}

static void chest(game_t *g)
{
    persist_t *P = &g->P;
    switch (rr(g, 6)) {
    case 0: P->maxhp += 3; P->hp += 3; say(g, "Truhe: +3 Max-Leben"); break;
    case 1: P->dmg += 1; say(g, "Truhe: Klinge +1 Schaden"); break;
    case 2: P->potions += 1; say(g, "Truhe: Heiltrank"); break;
    case 3: P->phials += 1; say(g, "Truhe: Sternenlicht-Phiole"); break;
    case 4:
        if (P->speed < 2) { P->speed++; say(g, "Truhe: Leichte Stiefel (schneller)"); }
        else { P->potions++; say(g, "Truhe: Heiltrank"); }
        break;
    default:
        P->corrupt -= 20;
        if (P->corrupt < 0) P->corrupt = 0;
        say(g, "Truhe: Elbenbrot, Verderbnis -20");
        break;
    }
}

static void enter_tile(game_t *g)
{
    unsigned char *t = &g->map[g->py][g->px];
    persist_t *P = &g->P;
    switch (*t) {
    case T_GOLD: P->gold += 1 + g_area(g) + rr(g, 3); *t = T_FLOOR; say(g, "Gold gefunden"); break;
    case T_POTION: P->potions++; *t = T_FLOOR; say(g, "Heiltrank gefunden"); break;
    case T_CHEST: *t = T_FLOOR; chest(g); break;
    case T_STAIRS: if (g->stairs_open) g->state = ST_NEXT; break;
    case T_RIFT: g->state = ST_WON; break;
    }
}

static void shoot(game_t *g, int x, int y, int d, int dmg)
{
    for (int i = 0; i < MAXP; i++) {
        if (g->pr[i].alive) continue;
        proj_t *p = &g->pr[i];
        p->x = x; p->y = y; p->dx = DX[d]; p->dy = DY[d];
        p->cd = 0; p->dmg = dmg; p->alive = 1;
        return;
    }
}

/* freie Sicht zwischen zwei Feldern in einer Reihe/Spalte */
static int clear_line(const game_t *g, int x0, int y0, int x1, int y1)
{
    int sx = x1 > x0 ? 1 : (x1 < x0 ? -1 : 0), sy = y1 > y0 ? 1 : (y1 < y0 ? -1 : 0);
    int x = x0 + sx, y = y0 + sy;
    while (x != x1 || y != y1) {
        if (g->map[y][x] == T_WALL) return 0;
        x += sx; y += sy;
    }
    return 1;
}

static int free_for(const game_t *g, const ent_t *e, int x, int y)
{
    if (!inside(x, y)) return 0;
    if (!EDEF[e->type].ghost && g->map[y][x] == T_WALL) return 0;
    if (x == g->px && y == g->py) return 0;
    if (enemy_at(g, x, y) >= 0) return 0;
    return 1;
}

static int dir_of(int dx, int dy)
{
    if (dx > 0) return 1;
    if (dx < 0) return 3;
    if (dy > 0) return 2;
    return 0;
}

static void enemy_step(game_t *g, ent_t *e)
{
    const edef_t *d = &EDEF[e->type];
    int ddx = g->px - e->x, ddy = g->py - e->y;
    int dist = iabs(ddx) + iabs(ddy);
    int seen = g->invis == 0;
    int ranged = d->ranged || (e->type == E_BOSS && g_area(g) >= 3);

    /* Nahkampf */
    if (seen && dist == 1 && e->acd == 0) {
        hurt_player(g, e->dmg);
        e->acd = 20;
        return;
    }
    /* Fernkampf */
    if (seen && ranged && e->acd == 0 && (ddx == 0 || ddy == 0) && dist <= 8 && dist > 1
        && clear_line(g, e->x, e->y, g->px, g->py)) {
        shoot(g, e->x, e->y, dir_of(ddx, ddy), e->dmg);
        e->acd = e->type == E_BOSS ? 30 : 45;
    }
    /* Boss ruft Helfer */
    if (e->type == E_BOSS && g_area(g) >= 1 && ++e->scd >= 170) {
        e->scd = 0;
        for (int k = 0; k < 4; k++) {
            int nx = e->x + DX[k], ny = e->y + DY[k];
            if (inside(nx, ny) && g->map[ny][nx] != T_WALL && enemy_at(g, nx, ny) < 0
                && !(nx == g->px && ny == g->py)) {
                spawn(g, pick_type(g), nx, ny);
                break;
            }
        }
    }

    if (--e->mcd > 0) return;
    e->mcd = e->spd;

    int tryd[2] = { -1, -1 };
    if (!seen) {
        tryd[0] = rr(g, 4);
    } else if (ranged && e->type != E_BOSS && dist <= 3) {
        return; /* Bogenschuetzen halten Abstand */
    } else if (iabs(ddx) >= iabs(ddy)) {
        tryd[0] = ddx ? dir_of(ddx, 0) : -1;
        tryd[1] = ddy ? dir_of(0, ddy) : -1;
    } else {
        tryd[0] = ddy ? dir_of(0, ddy) : -1;
        tryd[1] = ddx ? dir_of(ddx, 0) : -1;
    }
    for (int k = 0; k < 2; k++) {
        if (tryd[k] < 0) continue;
        int nx = e->x + DX[tryd[k]], ny = e->y + DY[tryd[k]];
        if (free_for(g, e, nx, ny)) { e->x = nx; e->y = ny; return; }
    }
}

void g_tick(game_t *g, const input_t *in)
{
    if (g->state != ST_PLAY) return;
    persist_t *P = &g->P;
    g->tick++;
    if (g->msgt > 0) g->msgt--;
    if (g->slash > 0) g->slash--;
    if (g->phit > 0) g->phit--;
    if (g->invis > 0) g->invis--;
    if (g->pacd > 0) g->pacd--;
    if (g->pmcd > 0) g->pmcd--;

    /* Laufen */
    if ((in->dx || in->dy) && g->pmcd == 0) {
        int d = dir_of(in->dx, in->dx ? 0 : in->dy);
        g->pdir = d;
        int nx = g->px + DX[d], ny = g->py + DY[d];
        if (inside(nx, ny) && g->map[ny][nx] != T_WALL && enemy_at(g, nx, ny) < 0) {
            g->px = nx; g->py = ny;
            enter_tile(g);
        }
        g->pmcd = 4 - P->speed;
    }

    /* Schwert */
    if (in->attack && g->pacd == 0) {
        g->pacd = 6;
        g->slash = 4;
        g->slx = g->px + DX[g->pdir];
        g->sly = g->py + DY[g->pdir];
        int i = enemy_at(g, g->slx, g->sly);
        if (i >= 0) {
            ent_t *e = &g->e[i];
            e->hp -= P->dmg;
            e->flash = 4;
            if (e->hp <= 0) kill_enemy(g, e);
            else if (e->type != E_BOSS && e->type != E_TROLL) {
                int nx = e->x + DX[g->pdir], ny = e->y + DY[g->pdir];
                if (free_for(g, e, nx, ny)) { e->x = nx; e->y = ny; }
                e->mcd += 4;
            }
        }
    }

    /* Heiltrank */
    if (in->potion) {
        if (P->potions > 0 && P->hp < P->maxhp) {
            P->potions--;
            P->hp += P->maxhp / 2;
            if (P->hp > P->maxhp) P->hp = P->maxhp;
            say(g, "Heiltrank getrunken");
        } else if (P->potions == 0) say(g, "Keine Heiltraenke mehr");
    }

    /* Ring: unsichtbar, kostet Verderbnis */
    if (in->ring && g->invis == 0) {
        int c = 15 - 2 * P->lv[3];
        if (c < 5) c = 5;
        P->corrupt += c;
        g->invis = 125;
        say(g, "Du streifst den Ring ueber...");
        if (P->corrupt >= 100) {
            P->corrupt = 100;
            g->state = ST_DEAD;
            say(g, "Der Ring hat dich verschlungen");
            return;
        }
    }

    /* Phiole: alle Gegner starr */
    if (in->phial) {
        if (P->phials > 0) {
            P->phials--;
            for (int i = 0; i < MAXE; i++) if (g->e[i].alive) g->e[i].stun = 75;
            say(g, "Sternenlicht blendet die Feinde!");
        } else say(g, "Keine Phiole mehr");
    }

    /* Gegner */
    for (int i = 0; i < MAXE && g->state == ST_PLAY; i++) {
        ent_t *e = &g->e[i];
        if (!e->alive) continue;
        if (e->flash > 0) e->flash--;
        if (e->acd > 0) e->acd--;
        if (e->stun > 0) { e->stun--; continue; }
        enemy_step(g, e);
    }

    /* Pfeile */
    for (int i = 0; i < MAXP && g->state == ST_PLAY; i++) {
        proj_t *p = &g->pr[i];
        if (!p->alive) continue;
        if (--p->cd > 0) continue;
        p->cd = 2;
        int nx = p->x + p->dx, ny = p->y + p->dy;
        if (nx < 0 || ny < 0 || nx >= MW || ny >= MH || g->map[ny][nx] == T_WALL) { p->alive = 0; continue; }
        p->x = nx; p->y = ny;
        if (nx == g->px && ny == g->py) { hurt_player(g, p->dmg); p->alive = 0; }
    }
}
