/* QUADFKT - Rechenkern (plattformunabhaengig, kein gint noetig)
 * Alle Rechnungen und der Rechenweg als Textzeilen.
 * Wird im Add-in (main.c) und in den PC-Tests (tests/test_core.c) benutzt. */
#ifndef QUADFKT_CORE_H
#define QUADFKT_CORE_H

#define MAXLINES 400
#define LINELEN  64

/* Art einer Ausgabezeile (bestimmt die Farbe im Add-in) */
enum { L_TEXT = 0, L_HEAD = 1, L_RESULT = 2, L_INFO = 3, L_FORMULA = 4 };

typedef struct {
    char t[LINELEN];
    unsigned char kind;
} line_t;

typedef struct {
    line_t l[MAXLINES];
    int n;
} out_t;

/* Die zuletzt berechnete Funktion f(x) = ax^2 + bx + c (fuer Graph, Y-Wert usw.) */
typedef struct {
    int valid;              /* 1 = quadratische Funktion vorhanden */
    double a, b, c;
    double xs, ys;          /* Scheitelpunkt */
    int nroots;             /* 0, 1 oder 2 Nullstellen */
    double x1, x2;
    int hasline;            /* Gerade y = mx + n zusaetzlich zeichnen */
    double m, n;
    int npts;               /* markierte Punkte (Scheitel, Nullstellen, Schnittpunkte) */
    double px[6], py[6];
} func_t;

void out_clear(out_t *o);

/* Bruch im Rechenweg: FR_AUF Zaehler FR_STRICH Nenner FR_ZU (Anzeige mit echtem Bruchstrich) */
#define FR_AUF    "\x1c"
#define FR_STRICH "\x1d"
#define FR_ZU     "\x1e"
/* Zeile in normale Schreibweise umwandeln: Bruch -> Zaehler/(Nenner), Klammern nur wenn noetig */
void linear(const char *s, char *out, int n);

/* Zahl als Text. mode 0 = normal, 1 = negative Zahl in Klammern, 2 = immer mit Vorzeichen */
void fmtnum(double v, char *buf, int mode);

/* Term mit x auswerten, z.B. "2(x-3)^2+6". Rueckgabe 0 = ok, sonst Fehler */
int expr_eval(const char *s, double x, double *res);

/* a, b, c eines eingetippten Terms bestimmen.
 * Rueckgabe 0 = ok, 1 = Eingabefehler, 2 = nicht quadratisch/linear */
int term_coeffs(const char *s, double *a, double *b, double *c);

/* Aufgaben. Alle schreiben den Rechenweg nach o und fuellen f (wenn eine Funktion entsteht).
 * Rueckgabe 0 = ok, sonst ist die letzte Zeile eine Fehlermeldung. */
int task_term(out_t *o, func_t *f, const char *term);
int task_general(out_t *o, func_t *f, double a, double b, double c);
int task_vertexform(out_t *o, func_t *f, double a, double xs, double ys);
int task_factorform(out_t *o, func_t *f, double a, double x1, double x2);
int task_vertex_point(out_t *o, func_t *f, double xs, double ys, double px, double py);
int task_roots_point(out_t *o, func_t *f, double x1, double x2, double px, double py);
int task_3points(out_t *o, func_t *f, double xa, double ya, double xb, double yb, double xc, double yc);
int task_normal_2points(out_t *o, func_t *f, double a, double xa, double ya, double xb, double yb);
int task_line_parabola(out_t *o, func_t *f, double a, double b, double c, double m, double n);
int task_equation(out_t *o, func_t *f, const char *left, const char *right);

/* Zusatzrechnungen fuer eine vorhandene Funktion (haengen an o an) */
int task_yvalue(out_t *o, func_t *f, double x);
int task_xfory(out_t *o, func_t *f, double y);
int task_table(out_t *o, func_t *f, double from, double to, double step);

/* Funktionswert */
double fval(const func_t *f, double x);
double qsqrt(double x);

#endif
