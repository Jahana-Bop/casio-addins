/* PC-Test fuer MESSAB: rechnet die Beispiele aus dem Skript nach.
 * make -f Makefile.tests   -> muss am Ende "0 Fehler" melden */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include "mcore.h"

static out_t O;
static int fails = 0;
static void show(const char *name) { printf("\n===== %s =====\n", name); for (int i = 0; i < O.n; i++) printf("%c %s\n", " #>-="[O.l[i].kind], O.l[i].t); }
static int has(const char *s) { for (int i = 0; i < O.n; i++) if (strstr(O.l[i].t, s)) return 1; return 0; }
static void expect(const char *s) { if (!has(s)) { printf("!!! FEHLT: %s\n", s); fails++; } }
static void near(const char *what, double got, double want, double tol)
{
    if (fabs(got - want) > tol) { printf("!!! %s: %.10g statt %.10g\n", what, got, want); fails++; }
}
static void fmt(double v, const char *want)
{
    char b[48]; gfmt(v, b, 0);
    if (strcmp(b, want)) { printf("!!! gfmt(%.12g) = %s statt %s\n", v, b, want); fails++; }
}
#define RUN(name, call) do { out_clear(&O); call; show(name); } while (0)

int main(void)
{
    /* Zahlenformat: 5 gueltige Stellen */
    fmt(0, "0"); fmt(0.005000000000000004, "0.005"); fmt(21.599999999, "21.6"); fmt(2.41545893, "2.4155");
    fmt(-0.00012345, "-0.00012345"); fmt(1.5e-7, "1.5E-7"); fmt(123456, "123456"); fmt(99999.7, "100000");
    fmt(3.82702, "3.827"); fmt(1e12, "1E12"); fmt(-9.99999e-6, "-1E-5");

    /* eigene Mathe-Funktionen gegen libm */
    for (double x = -400; x <= 400; x += 7.3) {
        near("sin", m_sin(x * M_PI / 180), sin(x * M_PI / 180), 1e-12);
        near("cos", m_cos(x * M_PI / 180), cos(x * M_PI / 180), 1e-12);
    }
    for (double x = 0.001; x < 1e6; x *= 3.7) near("log10", m_log10(x), log10(x), 1e-12);
    near("sqrt", m_sqrt(5.79333333), sqrt(5.79333333), 1e-12);

    /* Folie 6: Shunt, Kalibrierlabor 0.207 Ohm, Betriebsmessgeraet 0.212 Ohm */
    RUN("Shunt", mt_abweichung(&O, 0.212, 0.207));
    expect("e_abs = 0.005"); expect("e_rel = 0.024155 = 2.4155 %"); expect("e_rel = 0.023585 = 2.3585 %");

    /* Folie 5: 100 V und 10 V mit je 1 V Abweichung -> 1 % und 10 % */
    RUN("Folie 5 a", mt_abweichung(&O, 100, 99)); expect("e_rel = 0.01 = 1 %");
    RUN("Folie 5 b", mt_abweichung(&O, 10, 9)); expect("e_rel = 0.1 = 10 %");

    /* Folie 23: 20.9 24.4 18.7 22.4 mV, alpha = 5 % */
    double r[4] = { 20.9, 24.4, 18.7, 22.4 };
    RUN("Folie 23", mt_messreihe(&O, r, 4, VN_95));
    expect("x_quer = 86.4 / 4 = 21.6"); expect("s^2 = 17.38 / 3 = 5.7933"); expect("s = sqrt(5.7933) = 2.4069");
    expect("t (n=4, 95 %) = 3.18"); expect("u = 3.827"); expect("Ergebnis: 21.6 +- 3.827");

    /* Folie 17/18 mit denselben Werten: mu, sigma (durch N), s (durch n-1) */
    RUN("Statistik", mt_statistik(&O, r, 4));
    expect("mu = 86.4 / 4 = 21.6"); expect("Summe Q = 17.38"); expect("sigma^2 = 17.38 / 4 = 4.345");
    expect("sigma = sqrt(4.345) = 2.0845"); expect("s^2 = 17.38 / 3 = 5.7933"); expect("s = sqrt(5.7933) = 2.4069");
    expect("s/sqrt(n) = 1.2035"); expect("(20.9 - 21.6)^2 = (-0.7)^2 = 0.49");
    RUN("Statistik 1 Wert", mt_statistik(&O, r, 1)); expect("Mindestens 2");

    /* t-Tabelle */
    int tab;
    near("t n=2 99.73", t_wert(2, VN_9973, &tab), 235.8, 1e-9); if (!tab) { printf("!!! n=2 nicht aus Tabelle\n"); fails++; }
    near("t n=8 95", t_wert(8, VN_95, &tab), 2.37625, 1e-4); if (tab) { printf("!!! n=8 sollte interpoliert sein\n"); fails++; }
    near("t n=1000 95", t_wert(1000, VN_95, &tab), 1.9625, 1e-3);
    for (int n = 2; n <= 200; n++) for (int vn = 0; vn < VN_ANZAHL; vn++) {
        double a = t_wert(n, vn, &tab), b = t_wert(n + 1, vn, &tab);
        if (b > a + 1e-12) { printf("!!! t steigt bei n=%d\n", n); fails++; }
    }

    /* Messreihe mit vielen Werten, Histogramm muss alle Werte zaehlen */
    double v[40];
    for (int i = 0; i < 40; i++) v[i] = 10 + ((i * 37) % 23) * 0.1;
    RUN("40 Werte", mt_messreihe(&O, v, 40, VN_99));
    expect("K = 5*lg(40) + 1"); expect("Vertrauensbereich (99 %)");
    {
        int sum = 0;
        for (int i = 0; i < O.n; i++) { const char *p = strstr(O.l[i].t, "nk="); if (p) sum += atoi(p + 3); }
        if (sum != 40) { printf("!!! Histogramm zaehlt %d statt 40 Werte\n", sum); fails++; }
    }
    RUN("1 Wert", mt_messreihe(&O, v, 1, VN_95)); expect("Mindestens 2");

    /* Fortpflanzung: Produkt, Abweichungen kompensieren sich systematisch */
    RUN("Produkt", mt_fortpflanzung(&O, OP_PROD, 10, 0.1, 2, -0.02, 0));
    expect("y = 20"); expect("dy/y = 0 = 0 %"); expect("Worst Case: y = 20 +- 0.4"); expect("Gauss:      y = 20 +- 0.28284");
    RUN("Summe", mt_fortpflanzung(&O, OP_SUMME, 5, 0.3, 7, 0.4, 0));
    expect("dy = 0.3 + 0.4 = 0.7"); expect("uy = sqrt(0.3^2 + 0.4^2) = 0.5");
    RUN("Differenz", mt_fortpflanzung(&O, OP_DIFF, 5, 0.3, 7, 0.4, 0)); expect("dy = 0.3 - 0.4 = -0.1"); expect("uy = 0.3 + 0.4 = 0.7");
    RUN("Quotient", mt_fortpflanzung(&O, OP_QUOT, 10, 0.1, 2, 0.02, 0)); expect("dy/y = 0 = 0 %"); expect("y = 5");
    RUN("Potenz", mt_fortpflanzung(&O, OP_POT, 4, 0.04, 0, 0, 2)); expect("y = 16"); expect("dy/y = 0.02 = 2 %"); expect("dy = dy/y * y = 0.32");
    RUN("Wurzel", mt_fortpflanzung(&O, OP_POT, 4, 0.04, 0, 0, 0.5)); expect("y = 2"); expect("dy/y = 0.005 = 0.5 %");
    RUN("Sinus", mt_fortpflanzung(&O, OP_SIN, 60, 1, 0, 0, 0)); expect("y = 0.86603"); expect("= 0.0087266");
    RUN("Kosinus", mt_fortpflanzung(&O, OP_COS, 90, 1, 0, 0, 0)); expect("dy = -0.017453 * 1 = -0.017453");
    RUN("Null", mt_fortpflanzung(&O, OP_PROD, 0, 1, 2, 1, 0)); expect("nicht 0");

    /* Genauigkeitsklasse und Anzeige */
    RUN("Klasse", mt_klasse(&O, 1.5, 10, 4)); expect("G = 0.15"); expect("3.75 %"); expect("3.85 < x_w < 4.15");
    RUN("Anzeige 3 1/2", mt_anzeige(&O, 3, 1)); expect("groesste Anzeige: 1999");
    RUN("Anzeige 3 3/4", mt_anzeige(&O, 3, 2)); expect("groesste Anzeige: 3999");
    RUN("Formeln", mt_formeln(&O)); expect("u = t/sqrt(n) * s");

    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
