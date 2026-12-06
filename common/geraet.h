/* Gemeinsame Geraete-Funktionen fuer alle Add-ins (nur in main.c einbinden):
 *
 *  taste()        wie getkey(), aber:
 *                 - MENU: erst speichern, dann Casio-Hauptmenue; beim Zurueckkommen
 *                   wird das Bild neu gezeichnet (Rueckgabe key = 0)
 *                 - SHIFT + AC/ON: speichern und ausschalten
 *                 - 5 Minuten ohne Taste: speichern und ausschalten (wie beim Rechner)
 *                 Nach dem Einschalten geht es genau dort weiter.
 *  g_menu_taste() fuer eigene Tastenschleifen mit pollevent(): MENU behandeln
 *  mem_holen()/mem_merken()  Eingabe-Gedaechtnis (letzte Eingabe je Maske und Feld)
 *  g_datei_*()    Bloecke (z.B. Gedaechtnis, letztes Ergebnis) in einer Datei sichern
 */
#pragma once
#include <gint/gint.h>
#include <gint/keyboard.h>
#include <gint/display.h>
#include <gint/timer.h>
#include <gint/bfile.h>
#include <stdint.h>
#include <string.h>

#define G_AUS_US (5 * 60 * 1000000)     /* Auto-Aus nach 5 Minuten */

static volatile int g_abgelaufen;
static void (*g_sichern)(void) = 0;     /* wird vor MENU und Ausschalten aufgerufen */

static __attribute__((unused)) int g_timer_cb(void) { g_abgelaufen = 1; return TIMER_STOP; }

static __attribute__((unused)) void g_menu(void)
{
    if (g_sichern) g_sichern();
    gint_osmenu();
    dupdate();
}

static __attribute__((unused)) void g_aus(void)
{
    if (g_sichern) g_sichern();
    gint_poweroff(true);
    dupdate();
}

static __attribute__((unused)) key_event_t taste(void)
{
    int opt = GETKEY_DEFAULT & ~(GETKEY_MENU | GETKEY_POWEROFF);
    for (;;) {
        g_abgelaufen = 0;
        int t = timer_configure(TIMER_ANY, G_AUS_US, GINT_CALL(g_timer_cb));
        if (t >= 0) timer_start(t);
        key_event_t e = getkey_opt(opt, t >= 0 ? &g_abgelaufen : NULL);
        if (t >= 0 && !g_abgelaufen) timer_stop(t);   /* abgelaufen: Timer hat sich selbst beendet */
        if (e.type == KEYEV_NONE) {                   /* Zeit um, keine Taste */
            if (g_abgelaufen) g_aus();
            continue;
        }
        if (e.key == KEY_MENU) { g_menu(); e.key = 0; return e; }
        if (e.key == KEY_ACON && e.shift) { g_aus(); e.key = 0; return e; }
        return e;
    }
}

/* Fuer Schleifen mit pollevent(): 1 = MENU wurde behandelt (neu zeichnen) */
static __attribute__((unused)) int g_menu_taste(int key)
{
    if (key != KEY_MENU) return 0;
    g_menu();
    return 1;
}

/* ---------------- Textfeld mit Cursor ----------------
 * Woerter wie "sin(" oder "||" werden mit DEL und den Pfeiltasten als Ganzes behandelt. */
static __attribute__((unused)) const char *G_TOK[] = { "sqrt(", "sin(", "cos(", "tan(", "exp(", "log(", "ln(", "abs(", "pi", "^2", "||" };
#define G_NTOK ((int)(sizeof G_TOK / sizeof G_TOK[0]))

/* Laenge des Wortes, das genau vor pos endet (sonst 1) */
static __attribute__((unused)) int g_tok_vor(const char *b, int pos)
{
    for (int i = 0; i < G_NTOK; i++) {
        int l = (int)strlen(G_TOK[i]);
        if (pos >= l && !strncmp(b + pos - l, G_TOK[i], l)) return l;
    }
    return 1;
}
/* Laenge des Wortes, das genau bei pos beginnt (sonst 1) */
static __attribute__((unused)) int g_tok_ab(const char *b, int pos)
{
    for (int i = 0; i < G_NTOK; i++) {
        int l = (int)strlen(G_TOK[i]);
        if (!strncmp(b + pos, G_TOK[i], l)) return l;
    }
    return 1;
}

static __attribute__((unused)) void g_einfuegen(char *b, int size, int *pos, const char *t)
{
    int l = (int)strlen(b), n = (int)strlen(t);
    if (*pos > l) *pos = l;
    if (l + n >= size) return;
    memmove(b + *pos + n, b + *pos, l - *pos + 1);
    memcpy(b + *pos, t, n);
    *pos += n;
}

static __attribute__((unused)) void g_loeschen(char *b, int *pos)
{
    if (*pos <= 0) return;
    int n = g_tok_vor(b, *pos);
    memmove(b + *pos - n, b + *pos, strlen(b) - *pos + 1);
    *pos -= n;
}

/* Feld-Taste verarbeiten: Pfeil links/rechts, DEL, AC. Rueckgabe 1 = erledigt */
static __attribute__((unused)) int g_feld_taste(char *b, int *pos, int key)
{
    int l = (int)strlen(b);
    switch (key) {
    case KEY_LEFT: if (*pos > 0) *pos -= g_tok_vor(b, *pos); return 1;
    case KEY_RIGHT: if (*pos < l) *pos += g_tok_ab(b, *pos); return 1;
    case KEY_DEL: g_loeschen(b, pos); return 1;
    case KEY_ACON: b[0] = 0; *pos = 0; return 1;
    }
    return 0;
}

/* Breite des Textes vor dem Cursor (fuer den Cursorstrich) */
static __attribute__((unused)) int g_cursor_x(const char *b, int pos)
{
    char t[64];
    int n = pos < 63 ? pos : 63;
    memcpy(t, b, n);
    t[n] = 0;
    int w, h;
    dsize(t, NULL, &w, &h);
    return w;
}

/* ---------------- Eingabe-Gedaechtnis ---------------- */
#define G_NMEM 120
typedef struct { char key[56]; char buf[48]; } g_mem_t;
static g_mem_t G_MEM[G_NMEM];
static int32_t G_MEMN = 0, G_MEMNEXT = 0;

static __attribute__((unused)) void g_mem_key(const char *ttl, const char *lab, char *k)
{
    k[0] = 0;
    strncat(k, ttl, 30);
    strcat(k, "|");
    strncat(k, lab, 23);
}

/* buf bekommt die letzte Eingabe (oder bleibt unveraendert) */
static __attribute__((unused)) void mem_holen(const char *ttl, const char *lab, char *buf, int n)
{
    char k[56];
    g_mem_key(ttl, lab, k);
    for (int j = 0; j < G_MEMN; j++)
        if (!strcmp(G_MEM[j].key, k)) { buf[0] = 0; strncat(buf, G_MEM[j].buf, n - 1); return; }
}

static __attribute__((unused)) void mem_merken(const char *ttl, const char *lab, const char *buf)
{
    char k[56];
    g_mem_key(ttl, lab, k);
    int j;
    for (j = 0; j < G_MEMN; j++) if (!strcmp(G_MEM[j].key, k)) break;
    if (j == G_MEMN) {
        if (G_MEMN < G_NMEM) G_MEMN++;
        else { j = G_MEMNEXT; G_MEMNEXT = (G_MEMNEXT + 1) % G_NMEM; }   /* aeltesten ueberschreiben */
    }
    strcpy(G_MEM[j].key, k);
    G_MEM[j].buf[0] = 0;
    strncat(G_MEM[j].buf, buf, sizeof G_MEM[j].buf - 1);
}

/* ---------------- Datei ---------------- */
#define G_MAXBLK 6
static struct { void *p; int n; } G_BLK[G_MAXBLK];
static __attribute__((unused)) int G_NBLK = 0;
static const char *G_DATEI = "\\\\fls0\\ADDIN.sav";
static uint32_t G_MAGIC = 0x47455241;   /* je Add-in eigener Wert */

/* Block anmelden (Groesse muss gerade sein); das Gedaechtnis ist immer Block 0 */
static __attribute__((unused)) void g_block(void *p, int n)
{
    if (G_NBLK < G_MAXBLK) { G_BLK[G_NBLK].p = p; G_BLK[G_NBLK].n = n; G_NBLK++; }
}

static __attribute__((unused)) void g_pfad(uint16_t *p)
{
    int i = 0;
    for (; G_DATEI[i] && i < 38; i++) p[i] = (uint16_t)G_DATEI[i];
    p[i] = 0;
}

static __attribute__((unused)) int g_do_save(void)
{
    uint16_t p[40];
    uint32_t kopf[4] = { G_MAGIC, 1, (uint32_t)G_MEMN, (uint32_t)G_MEMNEXT };
    int size = sizeof kopf + (int)sizeof G_MEM;
    for (int i = 0; i < G_NBLK; i++) size += G_BLK[i].n;
    g_pfad(p);
    BFile_Remove(p);
    if (BFile_Create(p, BFile_File, &size) < 0) return -1;
    int fd = BFile_Open(p, BFile_WriteOnly);
    if (fd < 0) return -2;
    BFile_Write(fd, kopf, sizeof kopf);
    BFile_Write(fd, G_MEM, sizeof G_MEM);
    for (int i = 0; i < G_NBLK; i++) BFile_Write(fd, G_BLK[i].p, G_BLK[i].n);
    BFile_Close(fd);
    return 0;
}

static __attribute__((unused)) int g_do_load(void)
{
    uint16_t p[40];
    uint32_t kopf[4];
    g_pfad(p);
    int fd = BFile_Open(p, BFile_ReadOnly);
    if (fd < 0) return -1;
    int size = sizeof kopf + (int)sizeof G_MEM;
    for (int i = 0; i < G_NBLK; i++) size += G_BLK[i].n;
    if (BFile_Size(fd) != size || BFile_Read(fd, kopf, sizeof kopf, 0) != (int)sizeof kopf
        || kopf[0] != G_MAGIC || kopf[1] != 1 || kopf[2] > G_NMEM || kopf[3] >= G_NMEM) {
        BFile_Close(fd);
        return -2;                                  /* alte/fremde Datei: ignorieren */
    }
    int pos = sizeof kopf;
    BFile_Read(fd, G_MEM, sizeof G_MEM, pos);
    pos += sizeof G_MEM;
    for (int i = 0; i < G_NBLK; i++) { BFile_Read(fd, G_BLK[i].p, G_BLK[i].n, pos); pos += G_BLK[i].n; }
    BFile_Close(fd);
    G_MEMN = (int32_t)kopf[2];
    G_MEMNEXT = (int32_t)kopf[3];
    for (int i = 0; i < G_NMEM; i++) {          /* Texte sicher abschliessen (falls Datei beschaedigt) */
        G_MEM[i].key[sizeof G_MEM[i].key - 1] = 0;
        G_MEM[i].buf[sizeof G_MEM[i].buf - 1] = 0;
    }
    return 0;
}

static __attribute__((unused)) void g_speichern(void) { gint_world_switch(GINT_CALL(g_do_save)); }

/* Start: Datei laden, Speichern bei MENU/Ausschalten anmelden, Neustart nach EXIT erlauben */
static __attribute__((unused)) void g_start(const char *datei, uint32_t magic)
{
    G_DATEI = datei;
    G_MAGIC = magic;
    gint_world_switch(GINT_CALL(g_do_load));
    g_sichern = g_speichern;
    gint_setrestart(1);
}
