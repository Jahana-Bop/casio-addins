/* SCHALT - Schaltungsrechner fuer den fx-CG50.
 * Die Schaltung liegt auf einem Punkteraster (16 x 7 Punkte). Jede Verbindung zwischen zwei
 * benachbarten Punkten (Kante) ist leer, ein Draht oder ein Bauteil.
 * Loesung mit Rechenweg: Maschenstromverfahren (jede Flaeche im Raster = eine Masche),
 * Ersatzwiderstand mit Spannungs-/Stromteiler, Ersatzspannungs-/Ersatzstromquelle,
 * Unbekannte aus einer Vorgabe, Wertetabelle, Quelle aus zwei Messungen.
 * Reines C99 ohne libm: laeuft im Add-in und am PC (Tests).
 * Nutzt out_t (../src/core.h), gfmt/efmt/m_sqrt (ETLF1, MESSAB) und GRAF (ETLF1). */
#ifndef SCHALT_SCORE_H
#define SCHALT_SCORE_H

#include "ecore.h"

#define SC_COLS 16
#define SC_ROWS 7
#define SC_NCX (SC_COLS - 1)            /* Zellen waagrecht */
#define SC_NCY (SC_ROWS - 1)            /* Zellen senkrecht */
#define SC_NH (SC_NCX * SC_ROWS)        /* waagrechte Kanten */
#define SC_NV (SC_COLS * SC_NCY)        /* senkrechte Kanten */
#define SC_NE (SC_NH + SC_NV)           /* alle Kanten */
#define SC_NN (SC_COLS * SC_ROWS)       /* Punkte */
#define SC_NC (SC_NCX * SC_NCY)         /* Zellen */
#define SC_MAXU 32                      /* hoechstens so viele Unbekannte im Gleichungssystem */

/* Bauteil-Arten */
enum { T_LEER = 0, T_W, T_R, T_C, T_L, T_D, T_U, T_I, T_P, T_ANZ };

/* Eine Kante. dir = +1: Diode Anode links/oben, Uq Pluspol rechts/unten, Iq Pfeil nach rechts/unten.
 * Poti: zwei Kanten hintereinander, part 0 = a (links/oben, (1-k)*R), part 1 = b (k*R), Schleifer dazwischen. */
typedef struct {
    signed char t, n, dir, part;
    signed char x;                  /* gesucht: 0 nein, 1 Wert, 2 Poti-k */
    signed char gq;                 /* Vorgabe: 0 keine, sonst 'U', 'I' oder 'P' */
    short pk;                       /* Poti: Partnerkante */
    double v, k, gv;                /* Wert, Poti-k, Vorgabewert */
} sel_t;

typedef struct {
    sel_t e[SC_NE];
    short gnd, kla, klb;            /* Masse und Klemmen A, B (Punktnummer, -1 = keiner) */
    short ac;                       /* 0 = Gleichstrom, 1 = Wechselstrom */
    short last;                     /* als Last markierte Kante (heisst dann RL), -1 = keine */
    double f;                       /* Frequenz bei AC */
} schaltung_t;

extern schaltung_t SC;              /* die gezeichnete Schaltung */

typedef struct { double re, im; } cx_t;

/* Ergebnis einer Rechnung */
typedef struct {
    int M;                          /* Anzahl Maschen */
    signed char reg[SC_NC];         /* Masche je Zelle, -1 = aussen */
    signed char kind[SC_NE];        /* 0 offen/leer, 1 Impedanz (+Quelle), 2 Stromquelle */
    cx_t Z[SC_NE], Em[SC_NE], Iq[SC_NE];
    signed char nent[SC_NE], er[SC_NE][2], es[SC_NE][2];   /* Maschen links/rechts einer Kante */
    signed char fix[SC_MAXU];       /* Masche durch Stromquelle am Rand festgelegt */
    short fixk[SC_MAXU];
    signed char fixs[SC_MAXU];
    int K;                          /* Stromquellen zwischen zwei Maschen */
    short isk[8];
    int n, frei;
    cx_t A[SC_MAXU][SC_MAXU], b[SC_MAXU], x[SC_MAXU];
    cx_t I[SC_NE], U[SC_NE];
    char Uok[SC_NE];
    cx_t pot[SC_NN];
    signed char comp[SC_NN];        /* Teilnetz je Punkt, -1 = unbenutzt */
    short csize[SC_NN];
    short ref0;                     /* Bezugspunkt des ersten Teilnetzes */
    char on[SC_NE];                 /* Diode leitet */
} sres_t;

extern sres_t RES;                  /* letztes Ergebnis (fuer das Bild mit Pfeilen und Maschen) */

/* Ersatzschaltbild der letzten Ersatzquellen-Rechnung (fuer die Zeichnung) */
typedef struct { int ok, cap, hatRL; double U0r, U0i, Rir, Rii, IKr, IKi, RL, IL, UL; } esb_t;
extern esb_t ESB;

/* ---------- Schaltung bearbeiten ---------- */
void sc_neu(schaltung_t *s);
int sc_kante_h(int i, int j);
int sc_kante_v(int i, int j);
void sc_enden(int k, int *a, int *b);       /* Punktnummern a (links/oben), b */
void sc_name(const schaltung_t *s, int k, char *buf);    /* "R1", "Uq2", "P1a" */
void sc_name_basis(const schaltung_t *s, int k, char *buf); /* "P1" */
int sc_naechste_nr(const schaltung_t *s, int t);
void sc_setze(schaltung_t *s, int k, int t);    /* Bauteil mit Standardwert setzen */
int sc_poti(schaltung_t *s, int k);             /* Poti ab Kante k (+ naechste), 0 = ok */
void sc_loesche(schaltung_t *s, int k);         /* auch den Poti-Partner */
int sc_last(schaltung_t *s, int k);             /* Kante k als Last markieren/entmarkieren, 1 = markiert */
void sc_wert(schaltung_t *s, int k, int feld, double v);  /* feld 0 = v, 1 = k (Poti: beide Teile) */
const char *sc_einheit(int t);
int sc_leer(const schaltung_t *s);              /* 1 = keine Bauteile */
void sc_beschreibung(const schaltung_t *s, int k, char *buf);  /* Info-Zeile */

/* ---------- Rechnen ---------- */
/* Loest die Schaltung. Rueckgabe 0 = ok, sonst steht der Grund in sc_fehler() */
int sc_loese(const schaltung_t *s, sres_t *r);
const char *sc_fehler(void);
/* Zahl mit Einheit, komplex: Rechteckform (polar = 0) oder Betrag <Winkel (polar = 1) */
void sc_cfmt(cx_t z, const char *einheit, int polar, char *buf);
double sc_leistung(const sres_t *r, int k);     /* aufgenommene Wirkleistung (negativ = abgegeben) */

/* Rechenwege. cur = Kante unter dem Cursor (-1 = keine). Rueckgabe 0 = ok */
int sc_werte(out_t *o, schaltung_t *s, int cur);
int sc_masche(out_t *o, schaltung_t *s);
int sc_teiler(out_t *o, schaltung_t *s);
int sc_ersatz(out_t *o, schaltung_t *s, int cur);
/* Unbekannte aus der Vorgabe bestimmen (vor jeder Rechnung). Rueckgabe -1 = keine Unbekannte,
 * 0 = geloest (Wert steht in der Schaltung), 1 = Fehler (letzte Zeile) */
int sc_unbekannte(out_t *o, schaltung_t *s);
/* Wertetabelle: Kante kx (feld 0 = Wert, 1 = Poti-k) von a bis b, Ausgabe an Kante ko */
int sc_tabelle(out_t *o, schaltung_t *s, int kx, int feld, double a, double b, double st, int ko);
void sc_tabelle_graf(int spalte);               /* 0 = U, 1 = I, 2 = P, 3 = eta in GRAF */
int sc_zwei_messungen(out_t *o, double U1, double I1, double U2, double I2);

/* ---------- Beispiele und Hilfe ---------- */
#define SC_NBSP 12
extern const char *SC_BSP_NAME[SC_NBSP];
extern const char *SC_BSP_TIPP[SC_NBSP];
int sc_beispiel(schaltung_t *s, int nr);        /* Rueckgabe: Cursor-Position (cx*256 + cy) */
void sc_hilfe(out_t *o);

/* Hilfsfunktionen (auch fuer Tests) */
double sc_atan2(double y, double x);

#endif
