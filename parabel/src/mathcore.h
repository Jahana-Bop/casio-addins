/* PARABEL - Aufgaben-Generator (ohne gint, am PC testbar)
 * Erzeugt Aufgaben zur Checkliste "Quadratische Funktionen" mit Loesung und Loesungsweg. */
#ifndef MATHCORE_H
#define MATHCORE_H

#define QL 48   /* max. Zeichen pro Zeile (inkl. Ende) */

enum { Q_NUM = 0, Q_MC = 1 };   /* Zahl eintippen / Auswahl F1-F4 */

enum {
    TP_DARST = 0,   /* Darstellungsarten */
    TP_GRAPH,       /* Graph beschreiben */
    TP_A2S,         /* allgemeine Form -> Scheitelpunktform */
    TP_S2A,         /* Scheitelpunktform -> allgemeine Form */
    TP_NULL,        /* Nullstellen */
    TP_LAGE,        /* Gerade und Parabel */
    TP_BEST,        /* Funktionsgleichung bestimmen */
    TP_COUNT
};

typedef struct {
    int topic, type;
    char line[6][QL];   /* Aufgabentext */
    int nlines;
    int nans;           /* Anzahl Zahlenfelder (1 oder 2) */
    char lab[3][10];    /* Beschriftung der Felder */
    double ans[3];      /* richtige Werte */
    int unordered;      /* 1 = Reihenfolge egal (z.B. x1, x2) */
    char choice[4][QL]; /* Auswahlantworten */
    int nchoice, correct;
    int graph;          /* 1 = Graph zeichnen */
    double fa, fb, fc;  /* Parabel f(x)=fa x^2 + fb x + fc */
    int hasline;        /* zusaetzlich Gerade g(x)=gm x + gn */
    double gm, gn;
    char expl[10][QL];  /* Loesungsweg */
    int nexpl;
} question_t;

extern const char *TOPIC_NAME[TP_COUNT];
extern int mq_trunc;    /* wird 1, wenn eine Zeile zu lang war (nur fuer Tests) */

void mq_seed(unsigned int s);
unsigned int mq_rand(void);
void mq_make(question_t *q, int topic, int diff);   /* diff: 0 leicht, 1 mittel, 2 schwer */
int mq_check(const question_t *q, const double *given);
void mq_fmt(double v, char *buf);
int mq_parse(const char *s, double *v);             /* 0 = ok */

/* ================= Lernmodus: Schritt fuer Schritt wie im Buch ================= */
#define NLESSON  8
#define LMAXSTEP 9

typedef struct {
    char instr[3][QL];  /* Anleitung fuer diesen Schritt */
    int ninstr;
    int type;           /* Q_NUM oder Q_MC */
    int nans;
    char lab[3][12];
    double ans[3];
    int unordered;
    char choice[3][QL];
    int nchoice, correct;
    char hint[2][QL];   /* Tipps (F1) */
    int nhint;
    char done[2][QL];   /* Zeilen, die nach dem Loesen in den Rechenweg kommen */
    int ndone;
} lstep_t;

typedef struct {
    int id;
    char task[3][QL];   /* Aufgabenstellung */
    int ntask;
    char rule[8][QL];   /* Merkkasten (F3) */
    int nrule;
    char start[3][QL];  /* erste Zeilen im Rechenweg */
    int nstart;
    lstep_t st[LMAXSTEP];
    int nsteps;
    double fa, fb, fc;  /* betroffene Parabel (fuer Tests) */
    double gm, gn;      /* Gerade (Lektion 5) */
    int nroot;          /* gefundene x-Werte (fuer Tests) */
    double root[2];
    char err[QL];       /* bei ungueltiger eigener Eingabe */
} lesson_t;

extern const char *LESSON_NAME[NLESSON];
extern const char *LESSON_PAGE[NLESSON];
extern const int LESSON_NPAR[NLESSON];
extern const char *LESSON_PAR[NLESSON][6];
extern const int LESSON_HASBOOK[NLESSON];

int  ml_build(lesson_t *L, int id, const double *p);   /* 0 = ok, sonst L->err */
void ml_random(int id, int diff, double *p);
void ml_book(int id, double *p);                       /* Zahlen aus dem Buch-Beispiel */
int  ml_check(const lstep_t *s, const double *given);

#endif
