/* LN2 - Rechnungen, die ETLF1 (ecore.c) nicht hat. Reines C99, am PC testbar. */
#ifndef LN2_LCORE_H
#define LN2_LCORE_H
#include "ecore.h"

/* Kenngroessen einer Quelle: 2 von UQ, IK, Ri gegeben (0 = gesucht), RL optional (0 = ohne).
 * Rechenweg, Ersatzspannungs-/Ersatzstromquelle, Kennlinienverhalten, Arbeitspunkt, Grafik. */
int ln_kenngroessen(out_t *o, double UQ, double IK, double Ri, double RL);

#endif
