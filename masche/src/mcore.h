/* MASCHE - Rechenkern fuer die Maschenstromanalyse (reines C99, am PC testbar) */
#ifndef MASCHE_CORE_H
#define MASCHE_CORE_H

#define MAXI   10      /* Stroeme I1..I10 */
#define MAXM   6       /* Maschen M1..M6 (Maschenstroeme IM1..IM6) */
#define MAXR   20      /* Widerstaende */
#define MAXU   10      /* Quellen */
#define MAXE   20      /* Eintraege pro Maschensatz */

#define MAXLINES 400
#define LINELEN  64

enum { L_TEXT = 0, L_HEAD = 1, L_RESULT = 2, L_INFO = 3, L_FORMULA = 4 };

typedef struct { char t[LINELEN]; unsigned char kind; } line_t;
typedef struct { line_t l[MAXLINES]; int n; } out_t;

typedef struct {
    int n, m;                    /* Anzahl Stroeme, Anzahl Maschen */
    signed char link[MAXI][MAXM];/* Schritt 3: I_k = sum link[k][j] * IM_j  (+1/-1/0) */
    int nr;                      /* Widerstaende */
    double rval[MAXR];           /* Ohm */
    int rcur[MAXR];              /* Strom-Nummer (1..n) durch diesen Widerstand */
    int nu;                      /* Quellen */
    double uval[MAXU];           /* Volt */
    int cnt[MAXM];               /* Schritt 4: Anzahl Eintraege je Masche */
    int ent[MAXM][MAXE];         /* +-k = +-Ik,  +-(100+q) = +-Uq  (in Eingabereihenfolge) */
} circuit_t;

typedef struct {
    int ok;
    double im[MAXM];             /* Maschenstroeme */
    double ik[MAXI];             /* Zweigstroeme */
} result_t;

void out_clear(out_t *o);

/* Zahl mit 5 gueltigen Stellen. mode 0 normal, 1 negative in Klammern, 2 mit Vorzeichen */
void fmtsig(double v, char *buf, int mode);

/* Texte fuer die Eingabe-Bildschirme */
void str_link(const circuit_t *c, int k, char *buf);      /* "IM1-IM2" */
void str_rnames(const circuit_t *c, int k, char *buf);    /* "(R1+R2)" oder "R3" */
void str_mesh(const circuit_t *c, int e, char *buf);      /* "U1+I1(R1+R2)+U2+I3R3=0" */

/* Pruefungen. Rueckgabe 0 = ok, sonst Fehlertext in msg */
int check_circuit(const circuit_t *c, char *msg);

/* Schritt 4 bis 7 mit Loesungsweg */
int solve_circuit(const circuit_t *c, out_t *o, result_t *r);

/* Beispiel aus dem Heft */
void load_example(circuit_t *c);

/* einfache Zahl/Term-Auswertung fuer Eingabefelder (z.B. "1/3", "-2.5", "20+20") */
int num_eval(const char *s, double *res);

#endif
