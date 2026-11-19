/* MESSAB - Rechenkern fuer Messabweichung und Messunsicherheit
 * (nach dem Unterrichtsskript "3 Messabweichung und Messunsicherheit").
 * Reines C99 ohne Bibliotheken ausser <string.h> -> laeuft im Add-in und am PC (Tests).
 * Die Ausgabe ist der Rechenweg als Textzeilen (out_t aus ../src/core.h von QUADFKT). */
#ifndef MESSAB_MCORE_H
#define MESSAB_MCORE_H

#include "core.h"

#define MAXWERTE 40

/* Rechenarten fuer die Fehlerfortpflanzung (Tabelle Folie 26) */
enum { OP_SUMME = 0, OP_DIFF, OP_PROD, OP_QUOT, OP_POT, OP_SIN, OP_COS, OP_ANZAHL };
extern const char *OP_NAME[OP_ANZAHL];

/* Vertrauensniveaus der t-Tabelle (Folie 22) */
enum { VN_683 = 0, VN_95, VN_99, VN_9973, VN_ANZAHL };
extern const char *VN_NAME[VN_ANZAHL];

/* Zahl mit 5 gueltigen Stellen. mode wie fmtnum: 0 normal, 1 negativ in Klammern, 2 mit Vorzeichen */
void gfmt(double v, char *buf, int mode);

/* t-Wert aus der Tabelle (zwischen den Zeilen interpoliert). *tab = 1 wenn genau aus der Tabelle */
double t_wert(int n, int vn, int *tab);

/* Aufgaben: schreiben den Rechenweg nach o. Rueckgabe 0 = ok, 1 = Eingabefehler */
int mt_abweichung(out_t *o, double x, double xr);
int mt_statistik(out_t *o, const double *v, int n);
int mt_messreihe(out_t *o, const double *v, int n, int vn);
int mt_fortpflanzung(out_t *o, int op, double x1, double d1, double x2, double d2, double nexp);
int mt_klasse(out_t *o, double kl, double xe, double xm);
int mt_anzeige(out_t *o, int stellen, int bruch);
void mt_formeln(out_t *o);

/* Hilfsfunktionen (auch fuer Tests) */
double m_sqrt(double x);
double m_log10(double x);
double m_sin(double x);
double m_cos(double x);

#endif
