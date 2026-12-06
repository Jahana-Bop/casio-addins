/* PC-Test fuer ETLF1: rechnet Aufgaben aus den LF1-Uebungsblaettern nach.
 * make -f Makefile.tests   -> muss am Ende "0 Fehler" melden */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "ecore.h"

static out_t O;
static int fails = 0;
/* Zeilen enthalten Bruch-Markierungen (core.h) -> fuer Ausgabe und Vergleich in normale Schreibweise */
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
#define RUN(name, call) do { out_clear(&O); call; show(name); } while (0)

static netz_t N;
static void nz0(void) { N.n = 0; }
static void R(int a, int b, double w) { N.b[N.n++] = (bauteil_t){ B_R, a, b, w }; }
static void U(int a, int b, double w) { N.b[N.n++] = (bauteil_t){ B_U, a, b, w }; }
static void I(int a, int b, double w) { N.b[N.n++] = (bauteil_t){ B_I, a, b, w }; }

/* Leistungsbilanz und Knotenregel pruefen */
static void bilanz(const char *name)
{
    double phi[NMAXK], ib[NMAXB], pr = 0, pq = 0;
    if (nz_loese(&N, phi, ib)) { printf("!!! %s nicht loesbar\n", name); fails++; return; }
    for (int i = 0; i < N.n; i++) {
        bauteil_t *b = &N.b[i];
        double u = phi[b->a] - phi[b->b];
        if (b->typ == B_R) pr += u * ib[i];
        else if (b->typ == B_U) pq += b->w * ib[i];
        else pq += -u * b->w;
    }
    near(name, pr, pq, 1e-9 * (1 + fabs(pq)));
}

int main(void)
{
    double v; int g;
    /* Einheiten */
    if (e_wert("2k", &v, &g) || v != 2000 || g) { printf("!!! 2k\n"); fails++; }
    if (e_wert("0.8mS", &v, &g) || fabs(v - 0.0008) > 1e-15 || !g) { printf("!!! 0.8mS\n"); fails++; }
    if (e_wert("4.7M", &v, &g) || v != 4.7e6) { printf("!!! 4.7M\n"); fails++; }
    if (e_wert("22u", &v, &g) || fabs(v - 22e-6) > 1e-18) { printf("!!! 22u\n"); fails++; }
    if (e_wert("1/0.8m", &v, &g) || fabs(v - 1250) > 1e-9) { printf("!!! 1/0.8m\n"); fails++; }
    if (e_wert("-80m", &v, &g) || fabs(v + 0.08) > 1e-15) { printf("!!! -80m\n"); fails++; }
    { char b[32]; efmt(0.01875, "A", b); if (strcmp(b, "18.75 mA")) { printf("!!! efmt %s\n", b); fails++; }
      efmt(1500, "Ohm", b); if (strcmp(b, "1.5 kOhm")) { printf("!!! efmt %s\n", b); fails++; }
      efmt(0, "V", b); if (strcmp(b, "0 V")) { printf("!!! efmt %s\n", b); fails++; } }

    /* WIDUEB 1 */
    { double w[5] = { 1250, 1.25e-3, 75e3, 450, 400e-6 }; int G[5] = { 0, 1, 0, 0, 1 };
      RUN("WIDUEB 1a", et_reihe(&O, 5, w, G)); expect("R_ges = 80 kOhm"); expect("G_ges = 1/R_ges = 12.5 uS"); }
    { double w[5] = { 1250e-6, 200, 40, 8.75e-3, 25 }; int G[5] = { 1, 0, 0, 1, 0 };
      RUN("WIDUEB 1b", et_parallel(&O, 5, w, G)); expect("G_ges = 80 mS"); expect("R_ges = 1/G_ges = 12.5 Ohm"); }

    /* Teiler */
    RUN("Spannungsteiler", et_spannungsteiler(&O, 10, 1000, 1000, 1000)); expect("U2 = 5 V"); expect("U2L = 3.3333 V");
    /* Mitschrift: Belasteter Teiler 10 V, 10/40 Ohm, RL 152 Ohm -> 7.6 V, -0.4 V, -5 % */
    RUN("Teiler Mitschrift", et_spannungsteiler(&O, 10, 10, 40, 152)); expect("U2L = 7.6 V"); expect("IkErs = U/R1 = 1 A");
    expect("= 8 Ohm"); expect("U2L = UQErs*RL/(RiErs + RL) = 8 V*152 Ohm/160 Ohm = 7.6 V"); expect("dU = U2L - U2 = -400 mV"); expect("= -5 %");
    /* Mitschrift Poti: R = 1k, U = 10 V */
    RUN("Poti", et_poti(&O, 10, 1000, 1000, 0.5, 0, 0)); expect("= 4 V"); expect("dU/U2 = -1 V/5 V = -20 %"); expect("RiErs = 250 Ohm");
    RUN("Poti 2k", et_poti(&O, 10, 1000, 2000, 0.3, 0, 0)); expect("956.94 mV"); expect("-4.3062 %"); expect("4.4444 V"); expect("= 2.7149 V");
    RUN("Poti 4k", et_poti(&O, 10, 1000, 4000, 0.1, 0, 0)); expect("1.9231 V");
    RUN("Poti RL fuer 50 %", et_poti(&O, 10, 1000, 1000, 0.5, 50, 0)); expect("RL >= 250 Ohm*0.5/0.5 = 250 Ohm");
    RUN("Poti k fuer 5 V", et_poti(&O, 10, 1000, 1000, 0.5, 0, 5)); expect("p = 1   q = -1"); expect("k = 0.61803"); expect("Probe: U2' = 5 V");
    if (GRAF.art != 2 || GRAF.np != 51) { printf("!!! Poti-Grafik\n"); fails++; }
    RUN("Stromteiler", et_stromteiler(&O, 0.1, 30, 60)); expect("I1 = 66.667 mA"); expect("I2 = 33.333 mA");

    /* UebQuellen */
    RUN("Quellen 1", et_quelle_leerlauf(&O, 4.5, 10, 0.37)); expect("= 2.1622 Ohm"); expect("U = I*RL = 370 mA * 10 Ohm = 3.7 V");
    RUN("Quellen 1c", et_arbeitspunkt(&O, 4.5, 0.8 / 0.37, 10, 10)); expect("I = 628.3 mA"); expect("U = 3.1415 V");
    { double uq[2] = { 4.5, 4.2 }, ri[2] = { 2, 3 };
      RUN("Quellen 2 Reihe", et_quellen_reihe(&O, 2, uq, ri)); expect("= 8.7 V"); expect("= 5 Ohm"); expect("IkErs = UQErs/RiErs = 1.74 A");
      RUN("Quellen 2 Parallel", et_quellen_parallel(&O, 2, uq, ri)); expect("IkErs = 3.65 A"); expect("RiErs = 1/GiErs = 1.2 Ohm");
      expect("UQErs = IkErs*RiErs = 4.38 V"); expect("= 60 mA"); expect("U0 = UQ1 - Ia*Ri1 = 4.38 V"); }
    RUN("Quellen 3", et_quelle_zwei(&O, 10.8, 0.1, 7.2, 0.4)); expect("Ri = 12 Ohm"); expect("= 12 V"); expect("Ik = UQ/Ri = 1 A");
    expect("RL1 = U1/I1 = 108 Ohm   RL2 = 18 Ohm"); expect("UQ = U1*(RL1 + Ri)/RL1 = 12 V");
    RUN("Quellen 4", et_akkus(&O, 12, 2, 48, 30)); expect("-> 4 Akkus"); expect("-> 5 Straenge"); expect("n*m = 20"); expect("RiErs = Ri_Strang/m = 1.6 Ohm");

    /* UebLeistung */
    { double rl[2] = { 50, 30 };
      RUN("Leistung 1a", et_leistung(&O, 230, 1.4, 1, rl)); expect("= 4.4747 A"); expect("U = I*RL = 223.74 V"); expect("eta = 97.276 %");
      RUN("Leistung 1b", et_leistung(&O, 230, 1.4, 2, rl)); expect("= 11.414 A"); expect("RL1: I = U/RL = 4.2804 A"); expect("RL2: I = U/RL = 7.134 A"); }
    RUN("Leistung 3", et_anpassung(&O, 10, 50, 0.25)); expect("Pmax = 500 mW"); expect("RL1 = -p/2 - sqrt(D) = 8.5786 Ohm"); expect("= 291.42 Ohm");
    expect("RL=500 Ohm"); expect("y = 500 mW/250 mW = 2"); expect("RL = x*Ri = 291.42 Ohm / 8.5786 Ohm");
    RUN("Quellen 9", et_lampen(&O, 12, 3, 4, 12, 11.92)); expect("R = UN^2/PN = 48 Ohm"); expect("= 12 Ohm"); expect("= 80.537 mOhm"); expect("eta = U/UQ = 99.333 %");
    RUN("Quellen 9 Umin", et_umin(&O, 12, 0.08 / (11.92 / 12), 11.2, 12)); expect("= 9.9333 A"); expect("P_ges = Umin*Imax = 111.25 W");
    expect("zusaetzlich erlaubt: P = 100.8 W");
    { double Ia[10] = { .2174, .3478, .5217, .7391, 1, 1.087, 1.109, 1.065, .9565, .8261 };
      RUN("Leistung 2", et_arbeit(&O, 230, 0.5, 10, Ia)); expect("P=50.002 W dW=25.001 Wh"); expect("Gesamte Arbeit W = 905 Wh"); }

    /* HA Bruecke */
    RUN("Bruecke 1", et_bruecke(&O, 60, 36, 24, 12, 48, 16)); expect("phi_oben - phi_unten = -24 V"); expect("RiErs = 14.4 Ohm + 9.6 Ohm = 24 Ohm");
    expect("I5 = -24 V / 40 Ohm = -600 mA"); expect("von UNTEN");
    expect("Iges = 60 V/(9 Ohm + 16 Ohm) = 2.4 A"); expect("IkErs = -1 A"); expect("RiErs = UQErs/IkErs = 24 Ohm");
    RUN("Bruecke 2", et_bruecke_r4(&O, 12, 80, 20, 40, 20, -0.08)); expect("R4 = 60 Ohm"); expect("= -80 mA");

    /* Transistor */
    RUN("Transistor", et_transistor(&O, 12, 33e3, 8.2e3, 1e3, 1.7, 6, 1));
    expect("= 312.12 uA"); expect("= 207.32 uA"); expect("IB = I1 - I2 = 104.8 uA"); expect("= 6 mA"); expect("IE = 6.1048 mA");
    expect("I0 = 6.3121 mA"); expect("UCE = UC - UE = 5 V"); expect("UBE = UB - UE = 700 mV"); expect("RE = UE/IE = 163.81 Ohm");

    /* ---------- Netzwerk-Loeser ---------- */
    nz_beispiel(&N);
    RUN("ZP1 Zweipol", nz_zweipol_bauteil(&O, &N, 4, 0)); expect("UQErs = 4.5 V"); expect("RiErs = 200 Ohm"); expect("= 18.75 mA"); expect("U = I*RL = 750 mV");
    bilanz("ZP1 Bilanz");
    RUN("ZP1 alles", nz_alles(&O, &N)); expect("phi3 = 750 mV");
    /* UebQuellen 5 = ZP1, Klemmen 3-0 ohne RL */
    N.n = 4;
    RUN("ZP1 Klemmen", nz_zweipol_klemmen(&O, &N, 3, 0)); expect("UQErs = 4.5 V"); expect("IkErs = UQErs/RiErs = 22.5 mA");

    /* WIDUEB 2: 1 oben, 2 unten, A = 3, B = 4 */
    double phi[NMAXK], ib[NMAXB];
    for (int poti = 0; poti < 2; poti++) {
        double rp = poti ? 11e3 : 3e3;
        nz0(); R(1, 3, 1e3); R(3, 2, rp); R(1, 4, 3e3); R(4, 2, 9e3);
        RUN("WIDUEB 2 offen", nz_widerstand(&O, &N, 1, 2)); expect(poti ? "R12 = 6 kOhm" : "R12 = 3 kOhm");
        R(3, 4, 0);
        RUN("WIDUEB 2 kurz", nz_widerstand(&O, &N, 1, 2)); expect(poti ? "R12 = 5.7 kOhm" : "R12 = 3 kOhm");
    }
    /* WIDUEB 3 */
    nz0(); R(1, 5, 10e3); R(5, 2, 1 / 50e-6); R(5, 3, 5e3);
    RUN("WIDUEB 3 offen", nz_widerstand(&O, &N, 1, 2)); expect("R12 = 30 kOhm");
    R(3, 2, 0);
    RUN("WIDUEB 3 kurz", nz_widerstand(&O, &N, 1, 2)); expect("R12 = 14 kOhm");

    /* UebSpStTeiler Ue1: I = 100 mA, I3 = 44.444 mA */
    nz0(); I(0, 1, 0.1); R(1, 3, 10); R(3, 0, 60); R(3, 4, 30); R(3, 4, 60); R(4, 0, 10);
    if (nz_loese(&N, phi, ib)) { printf("!!! Ue1\n"); fails++; } else near("Ue1 I3", ib[3], 0.0444444444, 1e-9);
    bilanz("Ue1 Bilanz");

    /* Synthese 1: R5 fuer UR3/UAB = 1/5 -> 60 Ohm */
    nz0(); U(1, 0, 1); R(1, 2, 30); R(1, 2, 20); R(2, 3, 18); R(1, 3, 100); R(3, 0, 40);
    RUN("Synthese 1", nz_suche(&O, &N, 4, 3, 1, 0.2)); expect("R = 60 Ohm");

    /* Bruecke 1 als Netzwerk: gleiches Ergebnis wie das Modul */
    nz0(); U(1, 0, 60); R(1, 2, 36); R(2, 0, 24); R(1, 3, 12); R(3, 0, 48); R(2, 3, 16);
    if (nz_loese(&N, phi, ib)) { printf("!!! Bruecke Netz\n"); fails++; } else near("Bruecke I5", ib[5], -0.6, 1e-9);
    RUN("Bruecke Zweipol", nz_zweipol_bauteil(&O, &N, 5, 0)); expect("UQErs = -24 V"); expect("RiErs = 24 Ohm");
    bilanz("Bruecke Bilanz");

    /* UebZP5 (Quellen + Stromquelle): Bilanz und Zweipol an R4 muessen zusammenpassen.
     * Knoten: 1 = oben links, 2 = Mitte, 3 = rechts, 4 = unten, 5 = zwischen R2 und Uq1, 6 = zwischen R5 und Uq3 */
    nz0(); R(1, 2, 60); R(1, 5, 30); U(5, 2, 6); U(1, 3, 12); R(2, 3, 15); R(2, 4, 40); I(2, 4, 0.12); R(4, 6, 20); U(3, 6, 7.2);
    bilanz("ZP5 Bilanz");
    if (!nz_loese(&N, phi, ib)) {
        double i4 = ib[4];
        out_clear(&O);
        nz_zweipol_bauteil(&O, &N, 4, 0.1);
        show("ZP5 Zweipol R4");
        /* Zweipol-Strom muss gleich dem direkt geloesten Strom sein */
        char want[48]; efmt(i4, "A", want);
        char line[64] = "= "; strcat(line, want);
        expect(line);
    }

    /* Fehlerfaelle */
    nz0(); U(1, 0, 5); U(1, 0, 6);
    RUN("2 U-Quellen parallel", nz_alles(&O, &N)); expect("nicht loesbar");
    nz0();
    RUN("leer", nz_alles(&O, &N)); expect("keine Bauteile");

    /* ---------- Schaltung als Formel ---------- */
    { double r[3] = { 30, 20, 18 };
      RUN("Formel 1", et_schaltung(&O, "R1||R2+R3", r, 3, 1, 12));
      expect("R12 = R1||R2 = R1*R2/(R1+R2)"); expect("= 30*20/(30+20) = 12 Ohm"); expect("R123 = R12 + R3");
      expect("= 12 + 18 = 30 Ohm"); expect("I_ges = U/R_ges = 12 V/30 Ohm = 400 mA");
      expect("R3: U = 7.2 V  I = 400 mA"); expect("R1: U = 4.8 V  I = 160 mA"); expect("U3/U_ges = 0.6 = 3/5"); }
    if (f_pruefe("R1||R2+R3", 3) || f_pruefe("(R1+R2)||(R3+R4)", 4) || !f_pruefe("R1||", 3) || f_pruefe("R4+R1", 3) != 2
        || !f_pruefe("R1+(R2", 3) || f_pruefe("R1+100", 1)) { printf("!!! f_pruefe\n"); fails++; }
    /* UebSpStTeiler Ue1 als Formel: I3 = 44.444 mA, I3/I = 4/9 */
    { double r[5] = { 10, 60, 30, 60, 10 };
      RUN("Ue1 Formel", et_schaltung(&O, "R1+R2||(R3||R4+R5)", r, 5, 2, 0.1));
      expect("R3: U = 1.3333 V  I = 44.444 mA"); expect("I3/I_ges = 0.44444 = 4/9"); }
    /* Ue4: UA/UE = 4/27 und I8/I0 = 1/30 */
    { double r[8] = { 36, 48, 24, 60, 40, 10, 60, 120 };
      RUN("Ue4 Formel U", et_schaltung(&O, "R1||(R2+R3+R4||(R5+R6+R7||R8))", r, 8, 1, 12)); expect("R_ges = 27 Ohm"); expect("U8/U_ges = 0.14815 = 4/27");
      RUN("Ue4 Formel I", et_schaltung(&O, "R1||(R2+R3+R4||(R5+R6+R7||R8))", r, 8, 2, 0.18)); expect("R8: U = 720 mV  I = 6 mA"); expect("I8/I_ges = 0.033333 = 1/30"); }
    /* drei parallel */
    { double r[3] = { 30, 20, 60 };
      RUN("3 parallel", et_schaltung(&O, "R1||R2||R3", r, 3, 0, 0)); expect("1/(1/30 + 1/20 + 1/60) = 10 Ohm"); }
    /* Zweipol UebZP1 und Bruecke als Formel */
    { double r[3] = { 200, 120, 125 };
      RUN("ZP1 Formel", et_zweipol_formel(&O, r, 3, "R1+R2", 12, 2, 0, "R1||R2+R3", 40, 0));
      expect("UQErs = U_R2 = 4.5 V"); expect("RiErs = 200 Ohm"); expect("= 18.75 mA"); expect("U = I*RL = 750 mV"); }
    { double r[4] = { 36, 24, 12, 48 };
      RUN("Bruecke Formel", et_zweipol_formel(&O, r, 4, "(R1+R2)||(R3+R4)", 60, 2, 4, "R1||R2+R3||R4", 16, 0));
      expect("UQErs = U_R2 - U_R4 = -24 V"); expect("RiErs = 24 Ohm"); expect("= -600 mA"); }
    { long p, q; if (e_bruch(0.75, &p, &q) || p != 3 || q != 4) { printf("!!! bruch 3/4\n"); fails++; }
      if (e_bruch(-1.0 / 3, &p, &q) || p != -1 || q != 3) { printf("!!! bruch -1/3\n"); fails++; } }

    { char t[128];
      linear(FR_AUF "R1*R2" FR_STRICH "R1+R2" FR_ZU, t, sizeof t); if (strcmp(t, "R1*R2/(R1+R2)")) { printf("!!! linear 1: %s\n", t); fails++; }
      linear(FR_AUF "U1 - U2" FR_STRICH "I2 - I1" FR_ZU, t, sizeof t); if (strcmp(t, "(U1 - U2)/(I2 - I1)")) { printf("!!! linear 2: %s\n", t); fails++; }
      linear(FR_AUF "-24 V" FR_STRICH "40 Ohm" FR_ZU, t, sizeof t); if (strcmp(t, "-24 V/40 Ohm")) { printf("!!! linear 3: %s\n", t); fails++; }
      linear(FR_AUF "1" FR_STRICH FR_AUF "1" FR_STRICH "2" FR_ZU " + " FR_AUF "1" FR_STRICH "3" FR_ZU FR_ZU, t, sizeof t);
      if (strcmp(t, "1/(1/2 + 1/3)")) { printf("!!! linear 4: %s\n", t); fails++; }
      linear(FR_AUF "UQ^2" FR_STRICH "4*Ri" FR_ZU, t, sizeof t); if (strcmp(t, "UQ^2/(4*Ri)")) { printf("!!! linear 5: %s\n", t); fails++; } }
    /* Bruch-Markierungen muessen immer vollstaendig in einer Zeile stehen (sonst wird nichts zerschnitten) */
    {
        static const char *F[] = { "R1||R2+R3", "R1||R2||R3", "(R1+R2)||(R3+R4)" };
        double r[4] = { 30, 20, 60, 12 };
        for (int f = 0; f < 3; f++) {
            out_clear(&O);
            et_schaltung(&O, F[f], r, 4, 1, 12);
            for (int i = 0; i < O.n; i++) {
                int d = 0;
                for (const char *p = O.l[i].t; *p; p++) { if (*p == FR_AUF[0]) d++; if (*p == FR_ZU[0]) d--; }
                if (d) { printf("!!! Bruch zerschnitten: %s\n", F[f]); fails++; }
            }
        }
    }
    /* ---------- Kondensatoren (Mitschrift) ---------- */
    { double v; int g;
      if (e_wert("680p", &v, &g) || fabs(v - 680e-12) > 1e-20) { printf("!!! 680p\n"); fails++; }
      if (e_wert("2.2n", &v, &g) || fabs(v - 2.2e-9) > 1e-20) { printf("!!! 2.2n\n"); fails++; }
      char b[32]; efmt(680e-12, "F", b); if (strcmp(b, "680 pF")) { printf("!!! efmt %s\n", b); fails++; } }
    { double C[6] = { 680e-12, 470e-12, 100e-12, 1e-9, 2.2e-9, 820e-12 };
      RUN("Kondensatoren Netz", et_kondensator(&O, "((C1+C2)||C3||C4+C5)||C6", C, 6, 1, 100));
      expect("C12 = C1*C2/(C1+C2)"); expect("= 277.91 pF"); expect("C_ges = 1.6673 nF"); expect("Q_ges = C_ges*U = 1.6673 nF*100 V = 166.73 nC");
      expect("C6: U = 100 V  Q = 82 nC"); }
    { double C[3] = { 1e-6, 2e-6, 3e-6 };
      RUN("Kondensatoren Reihe", et_kondensator(&O, "C1+C2+C3", C, 3, 1, 11));
      expect("C_ges = 545.45 nF"); expect("C1: U = 6 V  Q = 6 uC"); expect("C3: U = 2 V"); }
    RUN("Doppelleitung", et_kap_bauform(&O, 1, 1, 1.2e-3, 0.8e-3, 3.2)); expect("C = 92.48");
    RUN("Koax", et_kap_bauform(&O, 2, 1, 5.23e-3, 0.9e-3, 2.3)); expect("C = 72.7");
    RUN("Platte", et_kap_bauform(&O, 0, 100, 1e-3, 0, 1)); expect("C = 88.542 pF");
    /* R-Modus muss nach C-Rechnung wieder normal sein */
    { double r[3] = { 30, 20, 60 };
      RUN("Wieder R", et_schaltung(&O, "R1||R2+R3", r, 3, 0, 0)); expect("R_ges = 72 Ohm"); }
    RUN("Formeln", et_formeln(&O)); expect("Abgleich"); expect("Koax");
    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
