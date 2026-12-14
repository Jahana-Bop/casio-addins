/* PC-Test fuer SCHALT: rechnet die Schaltungsaufgaben aus LF1/LF2 nach.
 * make -f Makefile.tests   -> muss am Ende "0 Fehler" melden */
#include <stdio.h>
#include <string.h>
#include "score.h"

static out_t O;
static int fails = 0;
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
#define RUN(name, call) do { out_clear(&O); call; show(name); } while (0)
static int H(int i, int j) { return sc_kante_h(i, j); }
static int V(int i, int j) { return sc_kante_v(i, j); }
static void teil(int k, int t, double v, int dir) { sc_setze(&SC, k, t); SC.e[k].v = v; SC.e[k].dir = (signed char)dir; }
static void draht(int i1, int j1, int i2, int j2)
{
    if (j1 == j2) for (int i = i1; i < i2; i++) sc_setze(&SC, H(i, j1), T_W);
    else for (int j = j1; j < j2; j++) sc_setze(&SC, V(i1, j), T_W);
}

int main(void)
{
    /* LF1: Reihenschaltung von Quellen 2 Ohm, 4.5 V, 3 Ohm, 4.2 V -> 8.7 V, 5 Ohm, 1.74 A */
    sc_neu(&SC); draht(1, 2, 10, 2);
    teil(H(2, 2), T_R, 2, 1); teil(H(4, 2), T_U, 4.5, 1); teil(H(6, 2), T_R, 3, 1); teil(H(8, 2), T_U, 4.2, 1);
    SC.kla = (short)(2 * SC_COLS + 10); SC.klb = (short)(2 * SC_COLS + 1);
    RUN("Quellen in Reihe", sc_ersatz(&O, &SC, -1)); expect("Ri = R12 = 5 Ohm"); expect("= 8.7 V"); expect("= 1.74 A");

    /* LF1: Quellen parallel 4.5 V/2 Ohm || 4.2 V/3 Ohm -> 4.38 V, 1.2 Ohm, 3.65 A, Ausgleichsstrom 60 mA */
    sc_beispiel(&SC, 1);
    RUN("Quellen parallel", sc_ersatz(&O, &SC, -1)); expect("Ri = R12 = 1.2 Ohm"); expect("= 4.38 V"); expect("= 3.65 A");
    expect("Ueberlagerung"); expect("U0 = U0(Uq1) + U0(Uq2)"); expect("U0 = 2.7 V + 1.68 V = 4.38 V");
    RUN("Quellen parallel Masche", sc_masche(&O, &SC)); expect("I_I = 60 mA"); expect("(R1 + R2)*I_I = Uq1 - Uq2");

    /* LF1: belasteter Teiler 10 V, 10/40 Ohm, RL 152 Ohm -> U0 8 V, Ri 8 Ohm, U2 7.6 V */
    sc_beispiel(&SC, 0);
    RUN("Belasteter Teiler", sc_ersatz(&O, &SC, V(12, 3))); expect("Ri = R12 = 8 Ohm"); expect("Ri = R1||R2");
    expect("U0 = U(R2)"); expect("U(R2) = Uq1*R2/(R1 + R2)"); expect("= 10 V*40 Ohm/(40 Ohm + 10 Ohm) = 8 V");
    expect("U(R3) = U0*R3/(Ri + R3)"); expect("= 7.6 V"); expect("I(R3) = IK*Ri/(Ri + R3)"); expect("IK = U0/Ri = 8 V/8 Ohm = 1 A");
    if (!ESB.ok || !ESB.hatRL || GRAF.art != 1) { printf("!!! ESB/Kennlinie fehlt\n"); fails++; }
    /* Last markieren: R3 heisst RL, Ersatz ohne Cursor */
    if (!sc_last(&SC, V(12, 3))) { printf("!!! sc_last\n"); fails++; }
    RUN("Belasteter Teiler RL markiert", sc_ersatz(&O, &SC, -1)); expect("Last RL = 152 Ohm"); expect("U(RL) = U0*RL/(Ri + RL)");
    sc_last(&SC, V(12, 3));
    RUN("Belasteter Teiler: Teiler", sc_teiler(&O, &SC)); expect("Rges = R123"); expect("Stromteiler");

    /* LF1: Poti 1k, k = 0.5, welches RL fuer U2 = 2.5 V -> 250 Ohm */
    sc_beispiel(&SC, 4);
    SC.e[V(8, 1)].x = SC.e[V(8, 2)].x = 0; SC.e[V(12, 3)].x = 1; SC.e[V(12, 3)].gv = 2.5;
    RUN("Poti: RL gesucht", sc_werte(&O, &SC, -1)); expect("=> R1 = 250 Ohm"); expect("Probe: U(R1) = 2.5 V");

    /* LF1: Poti, welches k fuer U2 = 5 V bei RL = 1k -> 0.618 */
    sc_beispiel(&SC, 4);
    RUN("Poti: k gesucht", sc_werte(&O, &SC, -1)); expect("=> k von P1 = 0.618"); expect("Probe: U(R1) = 5 V");

    /* LF1: Poti k = 0.3, RL = 2k -> U2 = 2.7149 V (Tabelle b) */
    sc_beispiel(&SC, 4);
    SC.e[V(8, 1)].x = SC.e[V(8, 2)].x = 0; SC.e[V(12, 3)].gq = 0; sc_wert(&SC, V(8, 1), 1, 0.3); SC.e[V(12, 3)].v = 2000;
    RUN("Poti k = 0.3", sc_werte(&O, &SC, -1)); expect("R1: U = 2.7149 V");
    SC.e[V(12, 3)].v = 1000;
    RUN("Poti Tabelle", sc_tabelle(&O, &SC, V(8, 1), 1, 0, 1, 0.1, V(12, 3))); expect("0.3 | 2.4793 V"); expect("0.5 | 4 V");

    /* LF1: Bruecke 60 V; 36/24/12/48 Ohm -> U0 = -24 V, Ri = 24 Ohm, IK = -1 A, I(R5) = 0.6 A */
    sc_beispiel(&SC, 3);
    RUN("Bruecke Ersatz", sc_ersatz(&O, &SC, V(7, 3))); expect("Ri = R1234 = 24 Ohm"); expect("= -24 V"); expect("= -1 A"); expect("= -600 mA");
    expect("U0 = - U(R1) + U(R3)"); expect("U(R1) = Uq1*R1/(R1 + R2)"); expect("U0 = - 36 V + 12 V = -24 V"); expect("Ri = R1||R2 + R4||R3");
    RUN("Bruecke Masche", sc_masche(&O, &SC)); expect("Regel von Sarrus"); expect("= -600 mA -> 600 mA");
    RUN("Bruecke Teiler", sc_teiler(&O, &SC)); expect("nicht nur mit Reihe/Parallel");

    /* LF1: Wirkungsgrad 230 V, Ri 1.4 Ohm, RL 50 Ohm -> U 223.73 V, I 4.4747 A, eta 97.276 % */
    sc_beispiel(&SC, 6);
    RUN("Wirkungsgrad", sc_werte(&O, &SC, V(9, 3))); expect("R2: U = 223.74 V, I = 4.4747 A"); expect("97.276 %");
    teil(V(13, 3), T_R, 30, 1); draht(9, 1, 13, 1); draht(9, 5, 13, 5); draht(13, 1, 13, 3); draht(13, 4, 13, 5);
    RUN("Wirkungsgrad mit RL2", sc_werte(&O, &SC, -1)); expect("R2: U = 214.02 V"); expect("R1: U = 15.98 V, I = 11.414 A");

    /* LF1: Anpassung, P = Pmax/2 -> RL = 291.42 Ohm oder 8.5786 Ohm */
    sc_beispiel(&SC, 5);
    RUN("Anpassung RL gesucht", sc_ersatz(&O, &SC, V(9, 3))); expect("=> R2 = 291.42 Ohm  oder  8.5786 Ohm"); expect("Ri = R1 = 50 Ohm"); expect("Pmax");
    sc_beispiel(&SC, 5); SC.e[V(9, 3)].x = 0; SC.e[V(9, 3)].gq = 0;
    RUN("Anpassung Tabelle", sc_tabelle(&O, &SC, V(9, 3), 0, 0, 500, 50, V(9, 3))); expect("Groesstes P(R2) = 500 mW bei R2 = 50 Ohm");

    /* LF2 Aufg. 2: stromrichtige Messung, U = 1.25 V, I = 0.2 A, RA = 0.5 Ohm -> R = 5.75 Ohm */
    sc_beispiel(&SC, 7);
    RUN("Messung R gesucht", sc_werte(&O, &SC, V(9, 3))); expect("=> R2 = 5.75 Ohm"); expect("Probe: I(R1) = 200 mA");
    expect("U(R1) = R1*I(R1)"); expect("U(R2) = U(R3) - U(R1) (Masche)"); expect("R2 = U(R2)/I(R2)"); expect("= 1.15 V/200 mA = 5.75 Ohm");

    /* LF2 Aufg. 1: Laborkabel je 0.07 Ohm, U = 3.378 V, I = 100 mA -> Rx = 33.64 Ohm */
    sc_neu(&SC); draht(2, 1, 9, 1); draht(9, 1, 9, 5); draht(2, 5, 9, 5); draht(2, 1, 2, 5);
    teil(V(2, 3), T_U, 3.378, -1); teil(H(4, 1), T_R, 0.07, 1); teil(V(9, 3), T_R, 10, 1); teil(H(5, 5), T_R, 0.07, 1);
    SC.e[V(9, 3)].x = 1; SC.e[V(9, 3)].gq = 'I'; SC.e[V(9, 3)].gv = 0.1;
    RUN("Laborkabel Rx gesucht", sc_werte(&O, &SC, -1)); expect("=> R2 = 33.64 Ohm");

    /* LF1: Kondensator-Netz -> C_AB = 1.667 nF */
    sc_beispiel(&SC, 8);
    RUN("Kondensatoren", sc_ersatz(&O, &SC, -1)); expect("C_AB = C123456 = 1.6673 nF"); expect("C23 = C2*C3/(C2 + C3)");
    /* Kondensatoren in Reihe 1u, 2u, 3u an 12 V -> Cges 545.45 nF, Q 6.5455 uAs */
    sc_neu(&SC); draht(2, 1, 11, 1); draht(11, 1, 11, 5); draht(2, 5, 11, 5); draht(2, 1, 2, 5);
    teil(V(2, 3), T_U, 12, -1); teil(H(4, 1), T_C, 1e-6, 1); teil(H(7, 1), T_C, 2e-6, 1); teil(V(11, 3), T_C, 3e-6, 1);
    RUN("C in Reihe", sc_teiler(&O, &SC)); expect("Cges = C123 = 545.45 nF"); expect("= 6.5455 uAs"); expect("C1: U = 6.5455 V");

    /* Zwei Quellen (Maschensatz) und Gleichungssystem mit Cramer */
    sc_beispiel(&SC, 2);
    RUN("Zwei Quellen", sc_masche(&O, &SC)); expect("D = 300*500 - (-200)*(-200)"); expect("I_I = D_I/D"); expect("= 36.364 mA"); expect("= 4.5455 mA");
    expect("Kontrolle: abgegeben 363.64 mW = aufgenommen 363.64 mW");

    /* Diode, Stromquelle, Wechselstrom */
    sc_beispiel(&SC, 9);
    RUN("LED", sc_werte(&O, &SC, -1)); expect("R1: U = 3 V, I = 20 mA");
    sc_beispiel(&SC, 10);
    RUN("Stromquelle", sc_masche(&O, &SC)); expect("I_I = Iq1"); expect("I(R2) = I_II = 8.0972 mA");
    RUN("Stromquelle Teiler", sc_teiler(&O, &SC)); expect("Uges = Iq1*Rges"); expect("= 11.903 mA");
    sc_beispiel(&SC, 11);
    RUN("RC Wechselstrom", sc_teiler(&O, &SC)); expect("= -j677.26 Ohm"); expect("190.44 mA <34.1");

    /* LF1: Quelle aus 2 Messungen 10.8 V / 0.1 A und 7.2 V / 0.4 A -> Ri = 12 Ohm, UQ = 12 V, Ik = 1 A */
    RUN("Zwei Messungen", sc_zwei_messungen(&O, 10.8, 0.1, 7.2, 0.4)); expect("Ri = 12 Ohm"); expect("= 12 V"); expect("Ik = UQ/Ri = 1 A");

    /* alle Beispiele laufen ohne Absturz durch alle Verfahren */
    for (int b = 0; b < SC_NBSP; b++) {
        int c = sc_beispiel(&SC, b), cxp = c >> 8, cyp = c & 255, cur = -1;
        if (cxp % 2 == 1 && cyp % 2 == 0) cur = H((cxp - 1) / 2, cyp / 2);
        if (cxp % 2 == 0 && cyp % 2 == 1) cur = V(cxp / 2, (cyp - 1) / 2);
        out_clear(&O); sc_werte(&O, &SC, cur); sc_beispiel(&SC, b);
        out_clear(&O); sc_masche(&O, &SC); sc_beispiel(&SC, b);
        out_clear(&O); sc_teiler(&O, &SC); sc_beispiel(&SC, b);
        out_clear(&O); sc_ersatz(&O, &SC, cur);
    }
    out_clear(&O); sc_hilfe(&O);

    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
