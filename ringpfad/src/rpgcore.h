/* RINGPFAD - Spiellogik (ohne gint, darum am PC testbar)
 * Karte, Gegner, Kampf, Gegenstaende. Zeichnen und Tasten stehen in main.c. */
#ifndef RPGCORE_H
#define RPGCORE_H

#define MW 24          /* Kartenbreite in Kacheln */
#define MH 12          /* Kartenhoehe in Kacheln */
#define MAXE 16        /* max. Gegner gleichzeitig */
#define MAXP 12        /* max. Pfeile/Feuerbaelle gleichzeitig */
#define NFLOORS 15     /* 5 Gebiete x 3 Ebenen */

/* Kacheln der Karte */
enum { T_WALL = 0, T_FLOOR, T_STAIRS, T_CHEST, T_POTION, T_GOLD, T_RIFT };
/* Gegnerarten */
enum { E_WOLF = 0, E_ORK, E_ARCHER, E_SPIDER, E_GHOST, E_TROLL, E_BOSS, E_NTYPES };
/* Zustand der Ebene */
enum { ST_PLAY = 0, ST_DEAD, ST_NEXT, ST_WON };

typedef struct {
    const char *name;
    char letter;
    int hp, dmg, spd;   /* spd = Ticks zwischen zwei Schritten */
    int ranged, ghost;  /* schiesst / geht durch Waende */
} edef_t;

typedef struct {
    int type, x, y, hp, maxhp, dmg, spd;
    int mcd, acd, scd;  /* Abklingzeiten: Bewegung, Angriff, Beschwoeren */
    int stun, flash, alive;
} ent_t;

typedef struct { int x, y, dx, dy, cd, dmg, alive; } proj_t;

/* Wird gespeichert. Nur int-Felder, damit die Dateigroesse gerade ist. */
typedef struct {
    int magic, version;
    int shards, lv[4], wins, best, runs;                 /* dauerhaft (Lager) */
    int active, floor, hp, maxhp, dmg, potions, phials;  /* aktueller Lauf */
    int speed, corrupt, gold;
    unsigned int seed;
} persist_t;

/* Tasten in diesem Tick */
typedef struct { int dx, dy, attack, potion, ring, phial; } input_t;

typedef struct {
    persist_t P;
    unsigned char map[MH][MW];
    int px, py, pdir, pmcd, pacd, phit, invis;
    int slash, slx, sly;
    ent_t e[MAXE];
    proj_t pr[MAXP];
    int sx, sy, stairs_open;
    char msg[44];
    int msgt;
    int state;
    unsigned int rng;
    int tick;
} game_t;

extern const edef_t EDEF[E_NTYPES];
extern const char *AREA_NAME[5];
extern const char *BOSS_NAME[5];
extern const char *UPG_NAME[4];

#define SAVE_MAGIC   0x52494E47
#define SAVE_VERSION 1
#define UPG_MAX      5

void g_init_persist(persist_t *P);
void g_new_run(game_t *g, unsigned int seed);
void g_start_floor(game_t *g);
void g_tick(game_t *g, const input_t *in);
int  g_area(const game_t *g);
int  g_bossfloor(const game_t *g);
int  g_boss_alive(const game_t *g);
int  g_upg_cost(const persist_t *P, int i);
int  g_end_run(game_t *g, int won);   /* Splitter gutschreiben, Rueckgabe: Anzahl */

#endif
