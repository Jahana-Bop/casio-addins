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
/* Zeilen koennen Bruch-Markierungen enthalten (core.h) -> in normale Schreibweise umwandeln */
static void show(const char *name)
{
    char t[2 * LINELEN];
    printf("\n===== %s =====\n", name);
    for (int i = 0; i < O.n; i++) { linear(O.l[i].t, t, sizeof t); printf("%c %s\n", " #>-="[O.l[i].kind], t); }
}
static int has(const char *s)
{
    char t[2 * LINELEN];
    for (int i = 0; i < O.n; i++) { linear(O.l[i].t, t, sizeof t); if (strstr(t, s)) return 1; }
    return 0;
}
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
    RUN("Folie 23", mt_messreihe(&O, r, 4, VN_95, NULL));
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
    near("t n=8 95", t_wert(8, VN_95, &tab), 2.37, 1e-9); if (!tab) { printf("!!! n=8 steht jetzt in der Tabelle\n"); fails++; }
    near("t n=18 95", t_wert(18, VN_95, &tab), 2.11, 1e-9); if (!tab) { printf("!!! n=18 aus Tabelle 2\n"); fails++; }
    near("t n=18 98", t_wert(18, VN_98, &tab), 2.57, 1e-9);
    near("t n=18 68", t_wert(18, VN_683, &tab), 1.03413, 1e-4); if (tab) { printf("!!! n=18 68 %% interpoliert\n"); fails++; }
    near("t n=200 99.5", t_wert(200, VN_995, &tab), 2.84, 1e-9);
    near("t n=1000 95", t_wert(1000, VN_95, &tab), 1.9625, 1e-3);
    for (int n = 2; n <= 200; n++) for (int vn = 0; vn < VN_ANZAHL; vn++) {
        double a = t_wert(n, vn, &tab), b = t_wert(n + 1, vn, &tab);
        if (b > a + 1e-12) { printf("!!! t steigt bei n=%d\n", n); fails++; }
    }

    /* Messreihe mit vielen Werten, Histogramm muss alle Werte zaehlen */
    double v[40];
    for (int i = 0; i < 40; i++) v[i] = 10 + ((i * 37) % 23) * 0.1;
    static hist_t H;
    RUN("40 Werte", mt_messreihe(&O, v, 40, VN_99, &H));
    expect("K = 5*lg(40) + 1"); expect("Vertrauensbereich (99 %)");
    {
        int sum = 0;
        for (int i = 0; i < O.n; i++) { const char *p = strstr(O.l[i].t, "nk="); if (p) sum += atoi(p + 3); }
        if (sum != 40) { printf("!!! Histogramm zaehlt %d statt 40 Werte\n", sum); fails++; }
    }
    RUN("1 Wert", mt_messreihe(&O, v, 1, VN_95, NULL)); expect("Mindestens 2");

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
    RUN("Klasse", mt_klasse(&O, 1.5, 10, 0, 4)); expect("G = 0.15"); expect("3.75 %"); expect("3.85 < x_w < 4.15");
    { int sum = 0; for (int i = 0; i < H.k; i++) sum += H.cnt[i]; if (H.k < 2 || sum != 40) { printf("!!! hist_t: k=%d sum=%d\n", H.k, sum); fails++; }
      double fl = 0; for (int i = 0; i < H.k; i++) fl += H.hrel[i] * (H.hi[i] - H.lo[i]); near("Flaeche h_rel", fl, 1, 1e-9); }
    RUN("Klasse Nullpunkt Mitte", mt_klasse(&O, 1, 50, -50, 20)); expect("x_E = |50| + |-50| = 100"); expect("G = 1");

    /* Folie 7: vollstaendiges Messergebnis */
    RUN("Vollstaendig", mt_vollstaendig(&O, 10.3, 0.2, 0.15)); expect("x_korr = 10.3 - 0.2 = 10.1"); expect("x = 10.1 +- 0.15");
    /* Folie 23 aus Kennwerten */
    RUN("Vertrauen", mt_vertrauen(&O, 21.6, 2.40693, 4, VN_95)); expect("u = 3.827");
    /* Folie 15: Klassen mit verschiedener Breite */
    { double lo[3] = { 1955, 1970, 1980 }, hi[3] = { 1970, 1980, 2000 }, c[3] = { 3, 7, 10 };
      static hist_t K;
      RUN("Folie 15", mt_klassen(&O, 3, lo, hi, c, &K));
      expect("h_abs = 3/15 = 0.2"); expect("h_abs = 7/10 = 0.7"); expect("h_abs = 10/20 = 0.5"); expect("h_rel = 3/(20*15) = 0.01");
      if (K.k != 3 || K.normal) { printf("!!! Klassen hist_t\n"); fails++; }
      double hi2[3] = { 1950, 1980, 2000 };
      RUN("Klassen falsch", mt_klassen(&O, 3, lo, hi2, c, NULL)); expect("obere Grenze"); }
    /* Folie 20: Normalverteilung */
    near("Phi(1)", m_phi(1), 0.841344746, 1e-7); near("Phi(-1.96)", m_phi(-1.96), 0.024997895, 1e-7);
    near("Phi_inv(0.975)", m_phi_inv(0.975), 1.959963985, 1e-6);
    RUN("P mu+-s", mt_normal_p(&O, 21.6, 2.4, 19.2, 24)); expect("P(a < x <= b) = 0.68269 = 68.269 %");
    RUN("Bereich 95", mt_normal_bereich(&O, 0, 1, 95)); expect("k = 1.96"); expect("Bereich: -1.96 ... 1.96");
    RUN("Bereich 99.7", mt_normal_bereich(&O, 10, 2, 99.73)); expect("k = 3");
    RUN("P falsch", mt_normal_p(&O, 0, 0, 1, 2)); expect("sigma muss");
    /* Folie 29: Fehlergrenze */
    RUN("Grenze", mt_grenze(&O, 5, 0.1, 0.3)); expect("4.9 < x_w < 5.3"); expect("unsymmetrisch");
    /* Formel-Leser */
    { double x[4] = { 3, 2, 60, 4 }, y;
      struct { const char *f; const double *x; double want; } T[] = {
        { "2E3", NULL, 2000 }, { "1.5E-3", NULL, 0.0015 }, { "sqrt(16)", NULL, 4 }, { "2pi", NULL, 6.283185307 },
        { "sin(30)", NULL, 0.5 }, { "cos(60)", NULL, 0.5 }, { "tan(45)", NULL, 1 }, { "ln(exp(2))", NULL, 2 }, { "log(1000)", NULL, 3 },
        { "-x1^2", x, -9 }, { "2(3+1)", NULL, 8 }, { "x1x2", x, 6 }, { "x1^2/x2", x, 4.5 }, { "2^0.5", NULL, 1.414213562 },
        { "(1+2", NULL, 3 }, { "abs(-2)", NULL, 2 }, { "x1*sin(x3)", x, 2.598076211 }, { "2^-1", NULL, 0.5 } };
      for (unsigned i = 0; i < sizeof T / sizeof T[0]; i++) {
          int r = m_eval(T[i].f, T[i].x, &y);
          if (r) { printf("!!! m_eval(%s) Fehler %d\n", T[i].f, r); fails++; } else near(T[i].f, y, T[i].want, 1e-8);
      }
      const char *bad[] = { "", "x", "x5", "2+*3", "1..2", "sin", "x1" };
      int want[] = { 1, 1, 1, 1, 1, 1, 3 };
      for (int i = 0; i < 7; i++) { int r = m_eval(bad[i], NULL, &y); if (r != want[i]) { printf("!!! m_eval(\"%s\") = %d statt %d\n", bad[i], r, want[i]); fails++; } }
      if (m_eval("1/0", NULL, &y) != 2 || m_eval("ln(0)", NULL, &y) != 2 || m_eval("sqrt(-1)", NULL, &y) != 2) { printf("!!! Rechenfehler nicht erkannt\n"); fails++; }
      if (m_vars("x1+x3*exp(x2)") != 3 || m_vars("5") != 0) { printf("!!! m_vars\n"); fails++; }
    }
    /* Allgemeine Fortpflanzung muss die Tabelle (Folie 26) reproduzieren */
    { double x[4] = { 10, 2, 0, 0 }, d[4] = { 0.1, -0.02, 0, 0 };
      RUN("Formel Produkt", mt_formel(&O, "x1*x2", x, d)); expect("y = 20"); expect("dy = 0"); expect("Worst Case: y = 20 +- 0.4"); expect("Gauss:      y = 20 +- 0.28284");
      double xs[4] = { 60, 0, 0, 0 }, ds[4] = { 1, 0, 0, 0 };
      RUN("Formel Sinus", mt_formel(&O, "sin(x1)", xs, ds)); expect("dy = 0.0087266");
      double xp[4] = { 12, 4, 0, 0 }, dp[4] = { 0.1, 0.05, 0, 0 };
      RUN("Formel P=U^2/R", mt_formel(&O, "x1^2/x2", xp, dp)); expect("y = 36"); expect("df/dx1 = 6"); expect("df/dx2 = -9");
      expect("dy = 0.15"); expect("Worst Case: y = 36 +- 1.05");
      RUN("Formel ohne x", mt_formel(&O, "2+3", xp, dp)); expect("braucht x1"); }
    /* Theorie: alle Seiten vorhanden */
    for (int i = 0; i < THEORIE_SEITEN; i++) {
        out_clear(&O); mt_theorie(&O, i);
        if (O.n < 8) { printf("!!! Theorie Seite %d zu kurz\n", i); fails++; }
        for (int j = 0; j < O.n; j++) if (strlen(O.l[j].t) >= LINELEN - 1) { printf("!!! Theorie %d Zeile zu lang: %s\n", i, O.l[j].t); fails++; }
    }
    RUN("Theorie t-Tabelle", mt_theorie(&O, 5)); expect("235.8"); expect(">200"); expect("n    90%   95%   98%   99%");
    RUN("Anzeige 3 1/2", mt_anzeige(&O, 3, 1)); expect("groesste Anzeige: 1999");
    RUN("Anzeige 3 3/4", mt_anzeige(&O, 3, 2)); expect("groesste Anzeige: 3999");
    RUN("Formeln", mt_formeln(&O)); expect("u = t/sqrt(n) * s");

    /* ---------- LF2: Uebung Histogramm Zylinderdurchmesser ---------- */
    { double z[18] = { 10.01, 10.26, 10.27, 9.93, 9.86, 9.80, 9.96, 10.11, 9.87, 10.05, 10.08, 10.18, 9.75, 10.00, 10.31, 10.16, 10.14, 9.89 };
      double gr[6] = { 9.60, 9.80, 9.95, 10.05, 10.20, 10.40 };
      static hist_t Z;
      RUN("Zylinder a, b", mt_klassen_werte(&O, z, 18, 5, gr, 2, &Z));
      if (Z.k != 5 || Z.cnt[0] != 1 || Z.cnt[1] != 5 || Z.cnt[2] != 4 || Z.cnt[3] != 5 || Z.cnt[4] != 3) { printf("!!! Zylinder-Klassen falsch\n"); fails++; }
      expect("= 0.27778"); expect("= 1.8519"); expect("= 2.2222"); expect("= 0.83333"); expect("= 10.035"); expect("= 0.16642");
      RUN("Zylinder P 9.8-10.2", mt_hist_p(&O, &Z, 9.8, 10.2)); expect("= 77.778 %");
      RUN("Zylinder P 9.6-9.8", mt_hist_p(&O, &Z, 9.6, 9.8)); expect("= 5.5556 %");
      RUN("Zylinder c1", mt_vertrauen(&O, 10.035, 0.166424, 18, VN_683)); expect("u = 0.040565");
      RUN("Zylinder c2", mt_vertrauen(&O, 10.035, 0.166424, 18, VN_95)); expect("u = 0.082768"); expect("alpha = 5 %"); }
    /* ---------- LF2: Uebung systematische Messabweichungen ---------- */
    RUN("Syst 1 Laborkabel", mt_leitung(&O, 3.378, 0.1, 2, 0.5, 0.0175, 2)); expect("= 33.78 Ohm"); expect("R_L = 0.0175*4/0.5 = 0.14 Ohm");
    expect("= 33.64 Ohm"); expect("0.41617 %");
    RUN("Syst 2 stromrichtig", mt_schaltung(&O, 0, 1.25, 0.2, 0.5, 150)); expect("= 6.25 Ohm"); expect("= 5.75 Ohm"); expect("= 0.23 W");
    expect("8.6957 %"); expect("GROSSE");
    RUN("Syst 2 spannungsrichtig", mt_schaltung(&O, 1, 1.25, 0.2, 0.5, 150)); expect("KLEINE");
    RUN("Syst 3 Massband", mt_laenge(&O, 15, 16e-6, 40, 20)); expect("= 15.005"); expect("= 14.995"); expect("-0.0047985"); expect("-0.03199");
    RUN("Syst 4 Thermoelement", mt_kalib(&O, 0, -0.8, 100, 98.2, 52)); expect("= 0.99"); expect("= -0.8"); expect("= 53.333");
    /* ---------- LF2: Zentraler Grenzwertsatz, totales Differential ---------- */
    { static hist_t W;
      RUN("Wuerfel 2", mt_wuerfel(&O, 2, &W)); expect("16.667 %"); expect("mu = 3.5*n = 7"); expect("= 2.4152");
      if (W.k != 11 || W.cnt[5] != 6) { printf("!!! Wuerfel-Histogramm\n"); fails++; }
      RUN("Wuerfel 6", mt_wuerfel(&O, 6, &W)); expect("6^6 = 46656"); if (W.k != 31) { printf("!!! 6 Wuerfel: 31 Klassen\n"); fails++; } }
    { double g[2] = { 0.25, 0.1 }, d[2] = { 10, 5 };
      RUN("Totales Differential", mt_totdiff(&O, 2, g, d)); expect("dz = 3"); }
    { double x[4] = { 1, 2, 0, 0 }, d[4] = { 0.1, 0.1, 0, 0 };
      RUN("Partielle Ableitung x^2*y", mt_formel(&O, "x1^2*x2", x, d)); expect("df/dx1 = 4"); expect("df/dx2 = 1"); }

    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
