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

#endif
