/* MESSAB - Rechenkern fuer Messabweichung und Messunsicherheit
 * (nach dem Unterrichtsskript "3 Messabweichung und Messunsicherheit").
 * Reines C99 ohne Bibliotheken ausser <string.h> -> laeuft im Add-in und am PC (Tests).
 * Die Ausgabe ist der Rechenweg als Textzeilen (out_t aus ../src/core.h von QUADFKT). */
#ifndef MESSAB_MCORE_H
#define MESSAB_MCORE_H

#include "core.h"

#define MAXWERTE 40
#define MAXKLASSEN 32           /* auch fuer die Wuerfelsummen (bis 31 Werte) */
#define THEORIE_SEITEN 11

/* Daten fuer die Histogramm-Grafik */
typedef struct {
    int k, n;                       /* Anzahl Klassen (0 = kein Histogramm), Anzahl Werte */
    double lo[MAXKLASSEN], hi[MAXKLASSEN];
    int cnt[MAXKLASSEN];
    double habs[MAXKLASSEN], hrel[MAXKLASSEN];
    int normal;                     /* 1 = Normalverteilungskurve mit mu, s darueberlegen */
    double mu, s;
} hist_t;

/* Rechenarten fuer die Fehlerfortpflanzung (Tabelle Folie 26) */
enum { OP_SUMME = 0, OP_DIFF, OP_PROD, OP_QUOT, OP_POT, OP_SIN, OP_COS, OP_ANZAHL };
extern const char *OP_NAME[OP_ANZAHL];

/* Vertrauensniveaus der t-Tabelle (Blatt "Ausgewaehlte Werte fuer t") */
enum { VN_683 = 0, VN_90, VN_95, VN_98, VN_99, VN_995, VN_9973, VN_ANZAHL };
extern const char *VN_NAME[VN_ANZAHL];

/* Zahl mit 5 gueltigen Stellen. mode wie fmtnum: 0 normal, 1 negativ in Klammern, 2 mit Vorzeichen */
void gfmt(double v, char *buf, int mode);

/* t-Wert aus der Tabelle (zwischen den Zeilen interpoliert). *tab = 1 wenn genau aus der Tabelle */
double t_wert(int n, int vn, int *tab);

/* Aufgaben: schreiben den Rechenweg nach o. Rueckgabe 0 = ok, 1 = Eingabefehler */
int mt_abweichung(out_t *o, double x, double xr);
int mt_statistik(out_t *o, const double *v, int n);
int mt_messreihe(out_t *o, const double *v, int n, int vn, hist_t *h);
int mt_fortpflanzung(out_t *o, int op, double x1, double d1, double x2, double d2, double nexp);
int mt_klasse(out_t *o, double kl, double xo, double xu, double xm);
int mt_vollstaendig(out_t *o, double x, double esys, double u);
int mt_vertrauen(out_t *o, double xq, double s, int n, int vn);
int mt_histogramm(out_t *o, const double *v, int n, hist_t *h);
int mt_klassen(out_t *o, int k, const double *lo, const double *hi, const double *cnt, hist_t *h);
int mt_normal_p(out_t *o, double mu, double sig, double a, double b);
int mt_normal_bereich(out_t *o, double mu, double sig, double p);
int mt_grenze(out_t *o, double xm, double gu, double go);
int mt_formel(out_t *o, const char *f, const double *x, const double *d);
/* Histogramm aus Messwerten mit eigenen Grenzen gr[0..k] (k Klassen).
 * regel: 0 = [a,b) links geschlossen, 1 = (a,b] rechts geschlossen, 2 = zur Mitte hin geschlossen */
int mt_klassen_werte(out_t *o, const double *v, int n, int k, const double *gr, int regel, hist_t *h);
/* Wahrscheinlichkeit P(a..b) aus der relativen Haeufigkeitsdichte eines Histogramms */
int mt_hist_p(out_t *o, const hist_t *h, double a, double b);
/* Zentraler Grenzwertsatz: Augensumme von n Wuerfeln (1..6) */
int mt_wuerfel(out_t *o, int n, hist_t *h);
/* Systematische Messabweichungen (Uebung) */
int mt_leitung(out_t *o, double U, double I, double l, double A, double rho, double anzahl);
int mt_schaltung(out_t *o, int spannungsrichtig, double U, double I, double RA, double RV);
int mt_laenge(out_t *o, double L0, double alpha, double T, double T0);
int mt_kalib(out_t *o, double r1, double m1, double r2, double m2, double xm);
/* Totales Differential aus bekannten Steigungen: dz = Summe g_i * dx_i */
int mt_totdiff(out_t *o, int n, const double *g, const double *d);
extern const char *THEORIE_NAME[THEORIE_SEITEN];
void mt_theorie(out_t *o, int seite);

/* Formel-Leser: Zahlen, x1..x4, + - * / ^, Klammern, sqrt sin cos tan (Grad) ln log exp abs pi, 1.5E-3.
 * x = NULL: Variablen verboten. Rueckgabe 0 = ok, 1 = nicht lesbar, 2 = Rechenfehler, 3 = Variable */
int m_eval(const char *s, const double *x, double *res);
int m_vars(const char *s);      /* hoechstes vorkommendes xk (0 = keine) */
double m_phi(double z);         /* Standardnormalverteilung P(X <= z) */
double m_phi_inv(double p);
int mt_anzeige(out_t *o, int stellen, int bruch);
void mt_formeln(out_t *o);

/* Hilfsfunktionen (auch fuer Tests) */
double m_sqrt(double x);
double m_exp(double x);
double m_ln(double x);
double m_pow(double x, double n);
double m_log10(double x);
double m_sin(double x);
double m_cos(double x);

#endif
