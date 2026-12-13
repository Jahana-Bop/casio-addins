/* PC-Test fuer ETLF5: rechnet die Aufgaben der LF5-Arbeitsblaetter nach.
 * make -f Makefile.tests   -> muss am Ende "0 Fehler" melden */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "e5core.h"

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

/* Formel-Loeser: Werte per Name setzen */
static double W[LMAXV];
static int B_[LMAXV];
static const lsys_t *S;
static void sys(int nr) { S = l_system(nr); memset(W, 0, sizeof W); memset(B_, 0, sizeof B_); }
static void set(const char *n, double v)
{
    for (int i = 0; i < S->nv; i++) if (!strcmp(S->var[i].name, n)) { W[i] = v; B_[i] = 1; return; }
    printf("!!! Groesse %s gibt es nicht\n", n); fails++;
}

int main(void)
{
    /* ---------- Magnetismus-Aufgaben ---------- */
    sys(LS_MAGNET); set("N", 500); set("I", 0.45); set("dm", 0.1);
    RUN("Magn 1", l_rechne(&O, LS_MAGNET, W, B_)); expect("Theta = N*I"); expect("716.2 A/m");
    sys(LS_MAGNET); set("N", 1000); set("l", 0.3); set("H", 400);
    RUN("Magn 2", l_rechne(&O, LS_MAGNET, W, B_)); expect("I = Theta/N"); expect("= 120 mA");
    sys(LS_MAGNET); set("H", 2000); set("mur", 500);
    RUN("Magn 3b", l_rechne(&O, LS_MAGNET, W, B_)); expect("B = mu0*mur*H"); expect("= 1.2566 T");
    sys(LS_MAGNET); set("H", 2000); set("mur", 1);
    RUN("Magn 3a", l_rechne(&O, LS_MAGNET, W, B_)); expect("= 2.5133 mT");
    sys(LS_MAGNET); set("B", 3e-3); set("l", 0.12); set("I", 0.1); set("mur", 1);
    RUN("Magn 4", l_rechne(&O, LS_MAGNET, W, B_)); expect("2.3873 kA/m"); expect("N = 2864.8");
    sys(LS_MAGNET); set("N", 280); set("I", 0.2); set("Da", 0.064); set("Di", 0.022); set("mur", 480);
    RUN("Magn 5", l_rechne(&O, LS_MAGNET, W, B_)); expect("dm = (Da + Di)/2 = 43 mm"); expect("3.4636 cm^2");
    expect("414.5"); expect("250.0"); expect("86.6");
    sys(LS_MAGNET); set("l", 0.4); set("B", 1.2); set("H", 442.31);   /* H von der Kennlinie auf dem Blatt abgelesen */
    RUN("Magn 6", l_rechne(&O, LS_MAGNET, W, B_)); expect("H = 442.31 A/m"); expect("176.92 A");
    sys(LS_MAGNET); set("F", 5300); set("B", 1.2); set("l", 0.73); set("N", 617); set("H", 370);
    RUN("Magn 7", l_rechne(&O, LS_MAGNET, W, B_)); expect("A = 2*mu0*F/B^2"); expect("92.50");
    expect("108.53 mm"); expect("H = 370 A/m"); expect("= 437.76 mA");
    sys(LS_MAGNET); set("N", 100); set("l", 0.03); set("d", 0.015); set("mur", 1);
    RUN("Tafel Luftspule", l_rechne(&O, LS_MAGNET, W, B_)); expect("135.09 MA/Vs"); expect("7.402"); expect("74.02");
    sys(LS_LEITERKRAFT); set("B", 0.8); set("I", 0.5); set("l", 0.15); set("z", 400);
    RUN("Leiterkraft", l_rechne(&O, LS_LEITERKRAFT, W, B_)); expect("= 24 N"); expect("alpha = 90 angenommen");
    sys(LS_ZWEILEITER); set("I1", 100); set("I2", 100); set("l", 1); set("r", 0.1);
    RUN("Zwei Leiter", l_rechne(&O, LS_ZWEILEITER, W, B_)); expect("F = mu0*I1*I2*l/(2*pi*r)"); expect("= 20 mN");
    sys(LS_GENERATOR); set("d", 0.4); set("n", 720); set("z", 50); set("l", 0.25); set("U", 110);
    RUN("Magn 9 Generator", l_rechne(&O, LS_GENERATOR, W, B_)); expect("v = pi*d*n/60"); expect("15.08 m/s"); expect("583.57 mT");
    { double t[4] = { 0, 4e-3, 7e-3, 9e-3 }, p[4] = { 0, 1e-3, 1e-3, 0 };
      RUN("Magn 8 Induktion", et5_induktion(&O, 100, 4, t, p)); expect("= -25 V"); expect("= 0 V"); expect("= 50 V");
      if (GRAF.np != 6) { printf("!!! Induktions-Grafik\n"); fails++; } }

    /* ---------- Ummagnetisierung ---------- */
    RUN("Ummag 1", et5_blechvergleich(&O, 1.5)); 
    expect("M800-50A: PFe = 7.054 W/kg"); expect("M330-50A: PFe = 3.042 W/kg"); expect("M330-50A ist besser");
    RUN("Ummag 1 B=1", et5_blechvergleich(&O, 1.0));
    RUN("Ummag 3", et5_luftspalt(&O, 0.5, 4, 0, 0.1, 1e-5, 0)); expect("= 99472"); expect("= 9086.5");
    RUN("Ummag 4", et5_luftspalt(&O, 1.2, 180.71, 0, 0.2, 0, 0.1)); expect("180.71 A/m"); expect("= 5284"); expect("= 340.6");
    expect("= 10");
    /* Verzweigter Kern (LK-Aufgabe 5), Kennlinienwerte hier nur zum Rechnen angenommen */
    RUN("Verzweigt 1", et5_verzweigt(&O, 2500, 25e-4, 0.65, 0.65, 0.3, 3.25e-3, 0, 0, 0)); expect("lL = l3 + 2*l1 = 1.6 m"); expect("B3 = Phi3/A"); expect("= 1.3 T"); expect("Lies H3");
    RUN("Verzweigt 2", et5_verzweigt(&O, 2500, 25e-4, 0.65, 0.65, 0.3, 3.25e-3, 300, 0, 0)); expect("Theta3 = H3*lM = 90 A"); expect("= 56.25 A/m"); expect("Lies B2");
    RUN("Verzweigt 3", et5_verzweigt(&O, 2500, 25e-4, 0.65, 0.65, 0.3, 3.25e-3, 300, 0.2, 0)); expect("Phi2 = B2*A = 500 uWb"); expect("Phi1 = Phi3 + Phi2 = 3.75 mWb"); expect("B1 = Phi1/A = 1.5 T"); expect("Lies H1");
    RUN("Verzweigt 4", et5_verzweigt(&O, 2500, 25e-4, 0.65, 0.65, 0.3, 3.25e-3, 300, 0.2, 500)); expect("Theta1 = H1*lL = 800 A"); expect("Theta = 800 A + 90 A = 890 A"); expect("= 356 mA"); expect("Rm3 = 27.692 kA/Vs"); expect("mur3 = 3448");
    RUN("Ummag 5", et5_gescherte(&O, 0.8, 3000, 0.1, 0)); expect("= 212.21"); expect("s = 471.24 um");
    RUN("Eisenverlust", et5_eisenverlust(&O, 5, 1.5, 10, 0)); expect("= 30.42 W");

    /* ---------- AB6 Arbeit und Energie ---------- */
    RUN("AB6 1 Pendel", et5_pendel(&O, 0.2, 1, 0.3)); expect("0.046061 m"); expect("= 90.371 mJ");
    RUN("AB6 2 Murmel", et5_energie(&O, 0.05, 0.8, 0)); expect("= 392.4 mJ"); expect("3.9618 m/s");
    RUN("AB6 3 Aufzug", et5_aufzug(&O, 2000, 50, 10)); expect("W = Whub + Wb = 1.081 MJ"); expect("= 21.62 kN"); expect("= 1 m/s^2");
    RUN("AB6 4 Ablaufberg", et5_ablaufberg(&O, 1, 3, 60, 0.01)); expect("6.9356 m/s"); expect("245.17 m");
    sys(LS_MECHANIK); set("m", 0.05); set("h", 0.8);
    RUN("Mechanik-Formeln", l_rechne(&O, LS_MECHANIK, W, B_)); expect("Epot = m*g*h"); expect("392.4 mJ");

    /* ---------- AB7 Leistung und Wirkungsgrad ---------- */
    RUN("AB7 1 PKW", et5_steigung(&O, 900, 4000, 10, 360)); expect("398.01 m"); expect("3.5141 MJ"); expect("9.761");
    RUN("AB7 2 Wasser", et5_wasserkraft(&O, 50e6, 3, 1, 0)); expect("1698.9 m^3");
    RUN("AB7 3 Flugzeug", et5_antrieb(&O, 2, 60e3, 850)); expect("236.11 m/s"); expect("14.167 MW"); expect("28.333 MW");
    RUN("AB7 eta 1 Pumpe", et5_pumpe(&O, 200, 60, 40, 0.85, 0.8)); expect("= 0.68"); expect("1.308 kW"); expect("1.9235 kW");
    { double P[2] = { 40e3, 60e3 }, e[2] = { 0.7, 0.8 }, e0[2] = { 0, 0 }, t[2] = { 5, 3 };
      RUN("AB7 eta 2 Turbine", et5_lastprofil(&O, 2, P, e, t)); expect("57.143 kW"); expect("Wzu = 510.71 kWh"); expect("Wab = 380 kWh"); expect("0.74406");
      RUN("AB7 eta 2 Diagramm", et5_lastprofil(&O, 2, P, e0, t)); expect("Wzu = 510.71 kWh"); }
    { double e[2] = { 0.9, 0.8 };
      RUN("Kette", et5_kette(&O, 2, e, 0, 0)); expect("= 0.72"); }

    /* ---------- Spulenformen (Induktivitaet) ---------- */
    if (l_baufehler()) { printf("!!! Gleichung nicht lesbar: %s\n", l_baufehler()); fails++; }
    /* Aufgabe 2 (Toroid mit Luftspalt): L halbiert sich bei s = lFe/mur = 25 um */
    sys(LS_RING_SPALT); set("N", 1000); set("lFe", 0.05); set("mur", 2000); set("L/L0", 0.5);
    RUN("Toroid Aufg. 2", l_rechne(&O, LS_RING_SPALT, W, B_)); expect("s = lers - le"); expect("= 25 um"); expect("1000.5");
    expect("lFe/mur + s");
    sys(LS_RING_SPALT); set("N", 1000); set("lFe", 0.05); set("mur", 2000); set("s", 25e-6); set("A", 1e-4);
    RUN("Toroid mit A", l_rechne(&O, LS_RING_SPALT, W, B_)); expect("L = 2.513"); expect("L0 = 5.026"); expect("L/L0 = 0.5");
    sys(LS_ZYL); set("N", 100); set("l", 0.03); set("d", 0.015);
    RUN("Zylinderspule Luft", l_rechne(&O, LS_ZYL, W, B_)); expect("mur = 1 angenommen"); expect("74.02"); expect("pi*d^2");
    sys(LS_RING); set("N", 280); set("I", 0.2); set("Da", 0.064); set("Di", 0.022); set("mur", 480);
    RUN("Ringspule rund", l_rechne(&O, LS_RING, W, B_)); expect("= 43 mm"); expect("3.4636 cm^2"); expect("121.2");
    sys(LS_RING); set("N", 100); set("Da", 0.06); set("Di", 0.04); set("h", 0.01);
    RUN("Ringspule eckig", l_rechne(&O, LS_RING, W, B_)); expect("(Kern eckig)"); expect("A = 1 cm^2"); expect("= 8 uH");
    sys(LS_KERN); set("N", 500); set("a", 0.02); set("ba", 0.1); set("ha", 0.08); set("mur", 1000);
    RUN("Eisenkern", l_rechne(&O, LS_KERN, W, B_)); expect("= 280 mm"); expect("4 cm^2"); expect("448.8 mH");
    sys(LS_KERN_SPALT); set("N", 500); set("a", 0.02); set("ba", 0.1); set("ha", 0.08); set("mur", 1000); set("s", 1e-3);
    RUN("Eisenkern + Spalt", l_rechne(&O, LS_KERN_SPALT, W, B_)); expect("lFe = lm - s"); expect("98.25"); expect("Rm = RmFe + RmL");
    sys(LS_DOPPEL); set("l", 1); set("a", 0.01); set("d", 0.002);
    RUN("Doppelleitung", l_rechne(&O, LS_DOPPEL, W, B_)); expect("= 1 mm"); expect("2.3026"); expect("921.03 nH"); expect("= 100 nH");
    expect("1.021 uH");
    sys(LS_KOAX); set("l", 1); set("D", 7.2e-3); set("d", 1.2e-3);
    RUN("Koax", l_rechne(&O, LS_KOAX, W, B_)); expect("1.7918"); expect("358.35 nH"); expect("= 50 nH"); expect("408.35 nH");
    sys(LS_KOAX); set("l", 1); set("d", 1.2e-3); set("L", 408.3519e-9);
    RUN("Koax rueckwaerts", l_rechne(&O, LS_KOAX, W, B_)); expect("D = d*e^ln(D/d)"); expect("= 7.2 mm");

    /* ---------- Theorie ---------- */
    int ns = et5_theorie(NULL, 0);
    if (ns < 7) { printf("!!! Theorie-Seiten: %d\n", ns); fails++; }
    for (int s = 0; s < ns; s++) { char t[48]; snprintf(t, sizeof t, "Theorie %d", s); RUN(t, et5_theorie(&O, s)); }
    RUN("Formeln", et5_formeln(&O)); expect("mueff");

    /* Bruch-Markierungen muessen immer vollstaendig in einer Zeile stehen */
    for (int nr = 0; nr < LS_ANZAHL; nr++) {
        out_clear(&O);
        sys(nr);
        for (int i = 0; i < S->nv; i++) if (S->var[i].art != LV_KONST && i % 2 == 0) { W[i] = 1.5; B_[i] = 1; }
        l_rechne(&O, nr, W, B_);
        for (int i = 0; i < O.n; i++) {
            int d = 0;
            for (const char *p = O.l[i].t; *p; p++) { if (*p == FR_AUF[0]) d++; if (*p == FR_ZU[0]) d--; }
            if (d) { printf("!!! Bruch zerschnitten in System %d: %s\n", nr, O.l[i].t); fails++; }
        }
    }
    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
