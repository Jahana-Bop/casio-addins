/* ETLF1 - Rechenkern (siehe ecore.h). Rechenweg als Textzeilen wie in QUADFKT/MESSAB. */
#include <string.h>
#include "ecore.h"

egraf_t GRAF;

/* ------------------------------------------------------------------ */
/* Helfer                                                              */
/* ------------------------------------------------------------------ */
static double eabs(double x) { return x < 0 ? -x : x; }

static char SB[256];
static void sb0(void) { SB[0] = 0; }
static void sa(const char *s)
{
    size_t l = strlen(SB);
    if (l + 1 >= sizeof(SB)) return;
    strncat(SB, s, sizeof(SB) - l - 1);
}
static void sn(double v) { char t[48]; gfmt(v, t, 0); sa(t); }          /* Zahl */
static void sk(double v) { char t[48]; gfmt(v, t, 1); sa(t); }          /* negativ in Klammern */
static void sv(double v, const char *e) { char t[48]; efmt(v, e, t); sa(t); }  /* mit Einheit */
static void si(int v)
{
    char t[16];
    int k = 0, neg = v < 0;
    if (neg) v = -v;
    char d[16];
    do { d[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    int p = 0;
    if (neg) t[p++] = '-';
    while (k) t[p++] = d[--k];
    t[p] = 0;
    sa(t);
}
static void emit(out_t *o, int kind)
{
    const char *s = SB;
    size_t len = strlen(s);
    if (len > LINELEN - 1 && strchr(SB, FR_AUF[0])) {   /* zu lang: Bruch nicht zerschneiden */
        char t[sizeof SB];
        linear(SB, t, sizeof t);
        strcpy(SB, t);
        len = strlen(SB);
    }
    do {
        if (o->n >= MAXLINES) return;
        size_t take = len > LINELEN - 1 ? LINELEN - 1 : len;
        memcpy(o->l[o->n].t, s, take);
        o->l[o->n].t[take] = 0;
        o->l[o->n].kind = (unsigned char)kind;
        o->n++;
        s += take;
        len -= take;
    } while (len > 0);
}
static void put(out_t *o, int kind, const char *s) { sb0(); sa(s); emit(o, kind); }
static void proz(double r) { sn(r * 100); sa(" %"); }
/* Bruch im Rechenweg (siehe core.h): fa() Zaehler fm() Nenner fz() */
static void fa(void) { sa(FR_AUF); }
static void fm(void) { sa(FR_STRICH); }
static void fz(void) { sa(FR_ZU); }
static double par(double a, double b) { return (a + b) == 0 ? 0 : a * b / (a + b); }

/* ------------------------------------------------------------------ */
/* Einheiten                                                           */
/* ------------------------------------------------------------------ */
int e_wert(const char *s, double *v, int *istG)
{
    char t[96];
    size_t p = 0, l = strlen(s);
    int g = 0;
    while (l > 0 && s[l - 1] == ' ') l--;
    if (l > 0 && s[l - 1] == 'S') { g = 1; l--; }
    for (size_t i = 0; i < l && p < sizeof(t) - 5; i++) {
        const char *r = NULL;
        /* Vorsatz nur direkt hinter einer Zahl (sonst z.B. "sin" oder "pi" nicht zerstoeren) */
        char vor = i ? s[i - 1] : 0;
        if ((vor >= '0' && vor <= '9') || vor == '.' || vor == ')') switch (s[i]) {
        case 'k': r = "E3"; break;
        case 'M': r = "E6"; break;
        case 'm': r = "E-3"; break;
        case 'u': r = "E-6"; break;
        case 'n': r = "E-9"; break;
        case 'p': r = "E-12"; break;
        case 'G': r = "E9"; break;
        }
        if (r) { strcpy(t + p, r); p += strlen(r); }
        else t[p++] = s[i];
    }
    t[p] = 0;
    if (istG) *istG = g;
    return m_eval(t, NULL, v);
}

void efmt(double v, const char *einheit, char *buf)
{
    static const double F[8] = { 1e9, 1e6, 1e3, 1, 1e-3, 1e-6, 1e-9, 1e-12 };
    static const char *P[8] = { "G", "M", "k", "", "m", "u", "n", "p" };
    char t[40];
    double a = eabs(v);
    int i = 3;
    if (a >= 1e-13) {   /* kleiner = Rundungsrest, als 0 zeigen */
        for (i = 0; i < 7; i++) if (a >= F[i] * 0.999995) break;
    } else v = 0;
    if (!einheit || !einheit[0]) { gfmt(v, buf, 0); return; }
    gfmt(v / F[i], t, 0);
    strcpy(buf, t);
    strcat(buf, " ");
    strcat(buf, P[i]);
    strcat(buf, einheit);
}

/* ------------------------------------------------------------------ */
/* Grafik-Helfer                                                       */
/* ------------------------------------------------------------------ */
static void graf_neu(int art, const char *titel, const char *xn, const char *yn, int nk)
{
    memset(&GRAF, 0, sizeof GRAF);
    GRAF.art = art; GRAF.nk = nk;
    strncpy(GRAF.titel, titel, sizeof GRAF.titel - 1);
    strncpy(GRAF.xname, xn, sizeof GRAF.xname - 1);
    strncpy(GRAF.yname, yn, sizeof GRAF.yname - 1);
    GRAF.apx = -1; GRAF.apx2 = -1;
}
static void graf_name(int k, const char *n) { strncpy(GRAF.kname[k], n, sizeof GRAF.kname[k] - 1); }

/* U/I-Kennlinien: Quelle(n) als Geraden U = UQ - Ri*I und Lastgeraden U = RL*I */
static void graf_ui(const char *titel, double imax)
{
    graf_neu(1, titel, "I in A", "U in V", 0);
    GRAF.np = 61;
    for (int i = 0; i < GRAF.np; i++) GRAF.x[i] = imax * i / (GRAF.np - 1);
}
static void graf_quelle(int k, double UQ, double Ri, const char *name)
{
    for (int i = 0; i < GRAF.np; i++) { double u = UQ - Ri * GRAF.x[i]; GRAF.y[k][i] = u < 0 ? -1 : u; }
    graf_name(k, name);
    if (k + 1 > GRAF.nk) GRAF.nk = k + 1;
}
static void graf_last(int k, double RL, const char *name)
{
    for (int i = 0; i < GRAF.np; i++) GRAF.y[k][i] = RL * GRAF.x[i];
    graf_name(k, name);
    if (k + 1 > GRAF.nk) GRAF.nk = k + 1;
}

/* ------------------------------------------------------------------ */
/* 1) Reihen- und Parallelschaltung (WIDUEB 1)                          */
/* ------------------------------------------------------------------ */
static void umrechnen(out_t *o, int n, const double *w, const int *istG, int nachG)
{
    int kopf = 0;
    for (int i = 0; i < n; i++) {
        if ((istG[i] != 0) == (nachG != 0)) continue;
        if (!kopf) { put(o, L_HEAD, nachG ? "Umrechnen in Leitwerte G = 1/R" : "Umrechnen in Widerstaende R = 1/G"); kopf = 1; }
        sb0(); si(i + 1); sa(": ");
        if (nachG) { sv(w[i], "Ohm"); sa(" -> G = 1/R = "); sv(w[i] ? 1 / w[i] : 0, "S"); }
        else { sv(w[i], "S"); sa(" -> R = 1/G = "); sv(w[i] ? 1 / w[i] : 0, "Ohm"); }
        emit(o, L_TEXT);
    }
}

int et_reihe(out_t *o, int n, const double *w, const int *istG)
{
    for (int i = 0; i < n; i++) if (istG[i] && w[i] == 0) { put(o, L_RESULT, "Leitwert 0 S = unendlich grosser R."); return 1; }
    umrechnen(o, n, w, istG, 0);
    put(o, L_HEAD, "Reihenschaltung");
    put(o, L_INFO, "R_ges = R1 + R2 + ... (Widerstaende addieren)");
    double s = 0;
    sb0(); sa("R_ges = ");
    for (int i = 0; i < n; i++) {
        double r = istG[i] ? 1 / w[i] : w[i];
        s += r;
        if (i) sa(" + ");
        sv(r, "Ohm");
    }
    emit(o, L_TEXT);
    sb0(); sa("R_ges = "); sv(s, "Ohm"); emit(o, L_RESULT);
    if (s != 0) { sb0(); sa("G_ges = 1/R_ges = "); sv(1 / s, "S"); emit(o, L_RESULT); }
    return 0;
}

int et_parallel(out_t *o, int n, const double *w, const int *istG)
{
    for (int i = 0; i < n; i++) if (!istG[i] && w[i] == 0) { put(o, L_RESULT, "R = 0: Kurzschluss, R_ges = 0."); return 1; }
    umrechnen(o, n, w, istG, 1);
    put(o, L_HEAD, "Parallelschaltung");
    put(o, L_INFO, "G_ges = G1 + G2 + ... (Leitwerte addieren)");
    double s = 0;
    sb0(); sa("G_ges = ");
    for (int i = 0; i < n; i++) {
        double g = istG[i] ? w[i] : 1 / w[i];
        s += g;
        if (i) sa(" + ");
        sv(g, "S");
    }
    emit(o, L_TEXT);
    sb0(); sa("G_ges = "); sv(s, "S"); emit(o, L_RESULT);
    if (s != 0) { sb0(); sa("R_ges = 1/G_ges = "); sv(1 / s, "Ohm"); emit(o, L_RESULT); }
    if (n == 2 && !istG[0] && !istG[1]) {
        put(o, L_INFO, "bei 2 Widerstaenden auch: R1*R2/(R1+R2)");
    }
    put(o, L_INFO, "R_ges ist kleiner als der kleinste Einzelwiderstand");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2) Spannungsteiler, Poti, Stromteiler                               */
/* ------------------------------------------------------------------ */
int et_spannungsteiler(out_t *o, double U, double R1, double R2, double RL)
{
    if (R1 < 0 || R2 < 0 || R1 + R2 == 0) { put(o, L_RESULT, "Widerstaende pruefen."); return 1; }
    put(o, L_HEAD, "Unbelastet (Leerlauf)");
    put(o, L_FORMULA, FR_AUF "U2" FR_STRICH "U" FR_ZU " = " FR_AUF "R2" FR_STRICH "R1 + R2" FR_ZU);
    put(o, L_INFO, "Teilspannung/Gesamt = Teilwiderstand/Gesamt");
    double v = R2 / (R1 + R2), U2 = U * v;
    sb0(); sa("U2/U = "); sv(R2, "Ohm"); sa(" / "); sv(R1 + R2, "Ohm"); sa(" = "); sn(v); emit(o, L_TEXT);
    sb0(); sa("U2 = "); sv(U2, "V"); sa("   U1 = "); sv(U - U2, "V"); emit(o, L_RESULT);
    sb0(); sa("Querstrom I = U/(R1+R2) = "); sv(U / (R1 + R2), "A"); emit(o, L_TEXT);
    if (RL > 0) {
        double R2L = par(R2, RL), vL = R2L / (R1 + R2L), U2L = U * vL;
        put(o, L_HEAD, "Belastet mit RL (parallel zu R2)");
        put(o, L_INFO, "R2||RL = R2*RL/(R2+RL)");
        sb0(); sa("R2||RL = "); sv(R2, "Ohm"); sa("*"); sv(RL, "Ohm"); sa("/(...) = "); sv(R2L, "Ohm"); emit(o, L_TEXT);
        put(o, L_FORMULA, FR_AUF "U2L" FR_STRICH "U" FR_ZU " = " FR_AUF "R2||RL" FR_STRICH "R2||RL + R1" FR_ZU);
        sb0(); sa("U2L/U = "); sv(R2L, "Ohm"); sa(" / "); sv(R2L + R1, "Ohm"); sa(" = "); sn(vL); emit(o, L_TEXT);
        sb0(); sa("U2L = "); sv(U2L, "V"); emit(o, L_RESULT);
        double I = U / (R1 + R2L);
        sb0(); sa("I = "); sv(I, "A"); sa("  IL = "); sv(U2L / RL, "A"); sa("  I2 = "); sv(R2 > 0 ? U2L / R2 : 0, "A"); emit(o, L_TEXT);
        put(o, L_HEAD, "2. Weg: Ersatzspannungsquelle");
        put(o, L_INFO, "Teiler ohne RL als Quelle sehen:");
        sb0(); sa("UQErs = U*"); fa(); sa("R2"); fm(); sa("R1 + R2"); fz(); sa(" = "); sv(U2, "V"); emit(o, L_TEXT);
        if (R1 > 0) { sb0(); sa("IkErs = "); fa(); sa("U"); fm(); sa("R1"); fz(); sa(" = "); sv(U / R1, "A"); emit(o, L_TEXT); }
        double Rie = par(R1, R2);
        sb0(); sa("RiErs = R1||R2 = "); fa(); sa("R1*R2"); fm(); sa("R1 + R2"); fz(); sa(" = "); sv(Rie, "Ohm"); emit(o, L_TEXT);
        sb0(); sa("U2L = UQErs*"); fa(); sa("RL"); fm(); sa("RiErs + RL"); fz(); sa(" = "); sv(U2, "V"); sa("*");
        fa(); sv(RL, "Ohm"); fm(); sv(Rie + RL, "Ohm"); fz(); sa(" = "); sv(U2 * RL / (Rie + RL), "V"); emit(o, L_RESULT);
        put(o, L_HEAD, "Abweichung vom unbelasteten Teiler");
        sb0(); sa("absolut: dU = U2L - U2 = "); sv(U2L - U2, "V"); emit(o, L_TEXT);
        if (U2 != 0) {
            sb0(); sa("relativ: "); fa(); sa("dU"); fm(); sa("U2"); fz(); sa(" = "); fa(); sv(U2L - U2, "V"); fm(); sv(U2, "V"); fz();
            sa(" = "); proz((U2L - U2) / U2); emit(o, L_RESULT);
        }
        put(o, L_INFO, "Belastet ist U2L immer kleiner als U2.");
        sb0(); sa("Richtwert RL > 10*R2 = "); sv(10 * R2, "Ohm"); sa(RL > 10 * R2 ? ": erfuellt" : ": NICHT erfuellt"); emit(o, L_INFO);
    }
    return 0;
}

static double poti_u(double U, double R, double RL, double k)
{
    double R2 = k * R, R1 = (1 - k) * R;
    double R2L = RL > 0 ? par(R2, RL) : R2;
    if (R1 + R2L == 0) return U;
    return U * R2L / (R1 + R2L);
}

/* RL so, dass die Abweichung hoechstens a (0..1) ist: a = Ri/(RL + Ri) -> RL = Ri*(1 - a)/a */
static double poti_rl(double R, double k, double a) { return R * (k - k * k) * (1 - a) / a; }

int et_poti(out_t *o, double U, double R, double RL, double k, double abw, double u2soll)
{
    if (R <= 0 || k < 0 || k > 1) { put(o, L_RESULT, "R > 0 und k zwischen 0 und 1."); return 1; }
    put(o, L_HEAD, "Einstellbarer Spannungsteiler");
    put(o, L_INFO, "Schleiferkoeffizient k = R2/R (0...1)");
    double R2 = k * R, R1 = R - R2, Ri = R * (k - k * k), U2 = k * U;
    sb0(); sa("R2 = k*R = "); sv(R2, "Ohm"); sa("   R1 = "); sv(R1, "Ohm"); emit(o, L_TEXT);
    sb0(); sa("unbelastet: U2 = k*U = "); sv(U2, "V"); emit(o, L_RESULT);
    put(o, L_HEAD, "Ersatzquelle des Potis");
    put(o, L_FORMULA, "RiErs = R1||R2 = " FR_AUF "R1*R2" FR_STRICH "R" FR_ZU " = (R - k*R)*k = R*(k - k^2)");
    sb0(); sa("UQErs = k*U = "); sv(U2, "V"); sa("   RiErs = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    sb0(); sa("RiErs ist bei k = 0.5 am groessten: R/4 = "); sv(R / 4, "Ohm"); emit(o, L_INFO);
    double u = poti_u(U, R, RL, k);
    if (RL > 0) {
        put(o, L_HEAD, "Belastet mit RL");
        put(o, L_FORMULA, "U2' = k*U*" FR_AUF "RL" FR_STRICH "RL + R*(k - k^2)" FR_ZU);
        sb0(); sa("U2' = "); sv(U2, "V"); sa("*"); fa(); sv(RL, "Ohm"); fm(); sv(RL, "Ohm"); sa(" + "); sv(Ri, "Ohm"); fz();
        sa(" = "); sv(u, "V"); emit(o, L_RESULT);
        if (k > 0) {
            sb0(); sa("dU = U2' - U2 = "); sv(u - U2, "V"); emit(o, L_TEXT);
            sb0(); fa(); sa("dU"); fm(); sa("U2"); fz(); sa(" = "); fa(); sv(u - U2, "V"); fm(); sv(U2, "V"); fz(); sa(" = "); proz((u - U2) / U2); emit(o, L_RESULT);
        }
        sb0(); sa("Richtwert RL > 10*R = "); sv(10 * R, "Ohm"); sa(RL > 10 * R ? ": erfuellt" : ": NICHT erfuellt"); emit(o, L_INFO);
    }
    put(o, L_HEAD, "Tabelle (Fallunterscheidung)");
    put(o, L_FORMULA, RL > 0 ? "k     U2=k*U    U2'        dU/U2" : "k     U2 = k*U    RiErs");
    for (int i = 0; i <= 10; i++) {
        double kk = i / 10.0, uu = poti_u(U, R, RL, kk);
        char t[24];
        sb0(); gfmt(kk, t, 0); sa(t); while (strlen(SB) < 6) sa(" ");
        sv(kk * U, "V"); while (strlen(SB) < 16) sa(" ");
        if (RL > 0) {
            sv(uu, "V"); while (strlen(SB) < 27) sa(" ");
            if (i > 0) proz((uu - kk * U) / (kk * U)); else sa("0 %");
        } else sv(R * (kk - kk * kk), "Ohm");
        emit(o, L_TEXT);
    }
    put(o, L_INFO, "Groesste Abweichung bei k = 0.5.");
    if (abw != 0) {
        double a = eabs(abw) / 100;
        put(o, L_HEAD, "RL fuer zulaessige Abweichung");
        put(o, L_FORMULA, FR_AUF "dU" FR_STRICH "U2" FR_ZU " = -" FR_AUF "RiErs" FR_STRICH "RL + RiErs" FR_ZU "  ->  RL = RiErs*" FR_AUF "1 - a" FR_STRICH "a" FR_ZU);
        if (a <= 0 || a >= 1) put(o, L_RESULT, "Abweichung zwischen 0 und 100 % eingeben.");
        else {
            sb0(); sa("a = "); sn(a); sa("  (Abweichung "); sn(-a * 100); sa(" %)"); emit(o, L_TEXT);
            sb0(); sa("schlimmster Fall k = 0.5: RiErs = R/4 = "); sv(R / 4, "Ohm"); emit(o, L_TEXT);
            sb0(); sa("RL >= "); sv(R / 4, "Ohm"); sa("*"); fa(); sn(1 - a); fm(); sn(a); fz(); sa(" = "); sv(poti_rl(R, 0.5, a), "Ohm"); emit(o, L_RESULT);
            if (k > 0 && k < 1 && eabs(k - 0.5) > 1e-9) {
                sb0(); sa("nur bei k = "); sn(k); sa(": RL >= "); sv(poti_rl(R, k, a), "Ohm"); emit(o, L_TEXT);
            }
        }
    }
    if (u2soll > 0) {
        put(o, L_HEAD, "k fuer gewuenschtes U2'");
        if (RL <= 0) {
            sb0(); sa("ohne Last: k = U2/U = "); sn(u2soll / U); emit(o, L_RESULT);
        } else if (u2soll > U) put(o, L_RESULT, "U2' kann nicht groesser als U sein.");
        else {
            put(o, L_FORMULA, "U2'*(RL + R*k - R*k^2) = k*U*RL");
            put(o, L_FORMULA, "k^2 + " FR_AUF "U*RL - U2'*R" FR_STRICH "U2'*R" FR_ZU "*k - " FR_AUF "RL" FR_STRICH "R" FR_ZU " = 0");
            double pp = (U * RL - u2soll * R) / (u2soll * R), qq = -RL / R, D = pp * pp / 4 - qq;
            sb0(); sa("p = "); sn(pp); sa("   q = "); sn(qq); emit(o, L_TEXT);
            double w = m_sqrt(D), k1 = -pp / 2 + w, k2 = -pp / 2 - w;
            sb0(); sa("k = -"); fa(); sa("p"); fm(); sa("2"); fz(); sa(" +- sqrt("); fa(); sa("p^2"); fm(); sa("4"); fz(); sa(" - q)"); emit(o, L_FORMULA);
            sb0(); sa("k1 = "); sn(k1); sa("   k2 = "); sn(k2); emit(o, L_TEXT);
            double kk = (k1 >= 0 && k1 <= 1) ? k1 : k2;
            if (kk < 0 || kk > 1) put(o, L_RESULT, "Keine Loesung zwischen 0 und 1.");
            else {
                sb0(); sa("k = "); sn(kk); sa(" = "); proz(kk); sa(" Schleiferweg"); emit(o, L_RESULT);
                sb0(); sa("Probe: U2' = "); sv(poti_u(U, R, RL, kk), "V"); emit(o, L_TEXT);
            }
        }
    }
    put(o, L_INFO, "F1: Kennlinien U2'(k) als Grafik");
    int dritte = RL > 0 && RL < 10 * R;
    graf_neu(2, "Poti: U2 ueber k", "k", "U in V", dritte ? 3 : 2);
    GRAF.np = 51;
    for (int i = 0; i < GRAF.np; i++) {
        double kk = i / 50.0;
        GRAF.x[i] = kk;
        GRAF.y[0][i] = kk * U;
        GRAF.y[1][i] = poti_u(U, R, RL, kk);
        if (dritte) GRAF.y[2][i] = poti_u(U, R, 10 * R, kk);
    }
    graf_name(0, "unbelastet");
    graf_name(1, RL > 0 ? "mit RL" : "");
    if (dritte) graf_name(2, "RL = 10*R");
    GRAF.apx = k; GRAF.apy = u;
    return 0;
}

int et_stromteiler(out_t *o, double I, double R1, double R2)
{
    if (R1 < 0 || R2 < 0 || R1 + R2 == 0) { put(o, L_RESULT, "Widerstaende pruefen."); return 1; }
    put(o, L_HEAD, "Stromteiler mit Ringregel");
    put(o, L_FORMULA, FR_AUF "I1" FR_STRICH "I" FR_ZU " = " FR_AUF "R2" FR_STRICH "R1 + R2" FR_ZU);
    put(o, L_INFO, "nicht durchflossener R / Ringumlaufwiderstand");
    double I1 = I * R2 / (R1 + R2), I2 = I * R1 / (R1 + R2);
    sb0(); sa("I1/I = "); sv(R2, "Ohm"); sa(" / "); sv(R1 + R2, "Ohm"); sa(" = "); sn(R2 / (R1 + R2)); emit(o, L_TEXT);
    sb0(); sa("I1 = "); sv(I1, "A"); emit(o, L_RESULT);
    sb0(); sa("I2/I = "); sv(R1, "Ohm"); sa(" / "); sv(R1 + R2, "Ohm"); sa(" = "); sn(R1 / (R1 + R2)); emit(o, L_TEXT);
    sb0(); sa("I2 = "); sv(I2, "A"); emit(o, L_RESULT);
    put(o, L_HEAD, "Probe");
    sb0(); sa("R1||R2 = "); sv(par(R1, R2), "Ohm"); sa("  U = I*R = "); sv(I * par(R1, R2), "V"); emit(o, L_TEXT);
    sb0(); sa("I1 + I2 = "); sv(I1 + I2, "A"); sa(" = I"); emit(o, L_TEXT);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 3) Quellen (UebQuellen 1-4, ESB-Blaetter)                           */
/* ------------------------------------------------------------------ */
static void ersatz_ausgabe(out_t *o, double UQ, double Ri)
{
    put(o, L_HEAD, "Ersatzschaltbilder");
    sb0(); sa("Spannungsquelle: UQ = "); sv(UQ, "V"); sa(" in Reihe mit Ri = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    if (Ri > 0) { sb0(); sa("Stromquelle: Ik = "); sv(UQ / Ri, "A"); sa(" parallel Ri = "); sv(Ri, "Ohm"); emit(o, L_RESULT); }
    else put(o, L_INFO, "Ri = 0: ideale Spannungsquelle (Ik unendlich)");
}

int et_quelle_leerlauf(out_t *o, double U0, double RL, double I)
{
    if (I <= 0 || RL <= 0) { put(o, L_RESULT, "I und RL muessen > 0 sein."); return 1; }
    double U = I * RL, Ui = U0 - U, Ri = Ui / I;
    put(o, L_HEAD, "1. Leerlauf: UQ = U0");
    sb0(); sa("UQ = "); sv(U0, "V"); emit(o, L_RESULT);
    put(o, L_HEAD, "2. Belastung: Klemmenspannung");
    sb0(); sa("U = I*RL = "); sv(I, "A"); sa(" * "); sv(RL, "Ohm"); sa(" = "); sv(U, "V"); emit(o, L_TEXT);
    put(o, L_HEAD, "3. Innenwiderstand");
    sb0(); sa("Ui = UQ - U = "); sv(Ui, "V"); emit(o, L_TEXT);
    sb0(); sa("Ri = Ui/I = "); sv(Ui, "V"); sa(" / "); sv(I, "A"); sa(" = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    put(o, L_HEAD, "4. Kurzschlussstrom");
    if (Ri > 0) { sb0(); sa("Ik = UQ/Ri = "); sv(U0 / Ri, "A"); emit(o, L_RESULT); }
    ersatz_ausgabe(o, U0, Ri);
    put(o, L_INFO, "F1: U/I-Diagramm mit Arbeitspunkt");
    if (Ri > 0) {
        graf_ui("U/I-Kennlinie", U0 / Ri * 1.05);
        graf_quelle(0, U0, Ri, "Quelle");
        graf_last(1, RL, "Last RL");
        GRAF.apx = I; GRAF.apy = U;
    }
    return 0;
}

int et_quelle_zwei(out_t *o, double U1, double I1, double U2, double I2)
{
    if (I1 == I2) { put(o, L_RESULT, "Die Stroeme muessen verschieden sein."); return 1; }
    double Ri = (U1 - U2) / (I2 - I1), UQ = U1 + I1 * Ri;
    put(o, L_HEAD, "Innenwiderstand aus 2 Messungen");
    put(o, L_FORMULA, "Ri = " FR_AUF "dU" FR_STRICH "dI" FR_ZU " = " FR_AUF "U1 - U2" FR_STRICH "I2 - I1" FR_ZU);
    sb0(); sa("Ri = ("); sv(U1, "V"); sa(" - "); sv(U2, "V"); sa(")/("); sv(I2, "A"); sa(" - "); sv(I1, "A"); sa(")"); emit(o, L_TEXT);
    sb0(); sa("Ri = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    put(o, L_HEAD, "Quellenspannung");
    put(o, L_INFO, "UQ = U1 + I1*Ri");
    sb0(); sa("UQ = "); sv(U1, "V"); sa(" + "); sv(I1, "A"); sa("*"); sv(Ri, "Ohm"); sa(" = "); sv(UQ, "V"); emit(o, L_RESULT);
    if (Ri > 0) { sb0(); sa("Ik = UQ/Ri = "); sv(UQ / Ri, "A"); emit(o, L_RESULT); }
    sb0(); sa("Probe: U2 = UQ - I2*Ri = "); sv(UQ - I2 * Ri, "V"); emit(o, L_TEXT);
    if (I1 != 0 && U1 != 0) {
        double RL1 = U1 / I1;
        put(o, L_INFO, "alternativ ueber den Lastwiderstand:");
        sb0(); sa("RL1 = "); fa(); sa("U1"); fm(); sa("I1"); fz(); sa(" = "); sv(RL1, "Ohm");
        if (I2 != 0) { sa("   RL2 = "); sv(U2 / I2, "Ohm"); }
        emit(o, L_TEXT);
        sb0(); sa("UQ = U1*"); fa(); sa("RL1 + Ri"); fm(); sa("RL1"); fz(); sa(" = "); sv(U1 * (RL1 + Ri) / RL1, "V"); emit(o, L_TEXT);
    }
    ersatz_ausgabe(o, UQ, Ri);
    if (Ri > 0) {
        put(o, L_INFO, "F1: U/I-Kennlinie mit beiden Messpunkten");
        graf_ui("U/I-Kennlinie", UQ / Ri * 1.05);
        graf_quelle(0, UQ, Ri, "Quelle");
        GRAF.apx = I1; GRAF.apy = U1; GRAF.apx2 = I2; GRAF.apy2 = U2;
    }
    return 0;
}

int et_quellen_reihe(out_t *o, int n, const double *uq, const double *ri)
{
    double U = 0, R = 0;
    put(o, L_HEAD, "Reihenschaltung von Quellen");
    put(o, L_INFO, "UQErs = Summe UQ (Gegenrichtung negativ)");
    put(o, L_INFO, "RiErs = Summe Ri");
    for (int i = 0; i < n; i++) { U += uq[i]; R += ri[i]; }
    sb0(); sa("UQErs = "); for (int i = 0; i < n; i++) { if (i) sa(" + "); sk(uq[i]); } sa(" = "); sv(U, "V"); emit(o, L_RESULT);
    sb0(); sa("RiErs = "); for (int i = 0; i < n; i++) { if (i) sa(" + "); sn(ri[i]); } sa(" = "); sv(R, "Ohm"); emit(o, L_RESULT);
    if (R > 0) { sb0(); sa("IkErs = UQErs/RiErs = "); sv(U / R, "A"); emit(o, L_RESULT); }
    put(o, L_INFO, "Reihe: hoehere Spannung, Ri waechst mit.");
    double imax = 0;
    for (int i = 0; i < n; i++) if (ri[i] > 0 && uq[i] / ri[i] > imax) imax = uq[i] / ri[i];
    if (R > 0 && U / R > imax) imax = U / R;
    if (imax > 0 && n <= 2) {
        put(o, L_INFO, "F1: Kennlinien im U/I-Diagramm");
        graf_ui("Reihenschaltung", imax * 1.05);
        for (int i = 0; i < n; i++) graf_quelle(i, uq[i], ri[i], i ? "Quelle 2" : "Quelle 1");
        graf_quelle(n, U, R, "Reihe");
    }
    return 0;
}

int et_quellen_parallel(out_t *o, int n, const double *uq, const double *ri)
{
    for (int i = 0; i < n; i++) if (ri[i] <= 0) { put(o, L_RESULT, "Parallel nur mit Ri > 0 moeglich."); return 1; }
    put(o, L_HEAD, "1. In Stromquellen umwandeln");
    put(o, L_INFO, "Ik = UQ/Ri  und  Gi = 1/Ri");
    double Ik = 0, G = 0;
    for (int i = 0; i < n; i++) {
        double k = uq[i] / ri[i];
        Ik += k; G += 1 / ri[i];
        sb0(); sa("Q"); si(i + 1); sa(": Ik = "); sv(k, "A"); sa("  Gi = "); sv(1 / ri[i], "S"); emit(o, L_TEXT);
    }
    put(o, L_HEAD, "2. Zusammenfassen");
    put(o, L_INFO, "IkErs = Summe Ik,  GiErs = Summe Gi");
    sb0(); sa("IkErs = "); sv(Ik, "A"); emit(o, L_RESULT);
    double R = 1 / G;
    sb0(); sa("RiErs = 1/GiErs = "); sv(R, "Ohm"); emit(o, L_RESULT);
    sb0(); sa("UQErs = IkErs*RiErs = "); sv(Ik * R, "V"); emit(o, L_RESULT);
    if (n == 2) {
        double ia = (uq[0] - uq[1]) / (ri[0] + ri[1]);
        put(o, L_HEAD, "Ausgleichsstrom im Leerlauf");
        put(o, L_INFO, "Ia = (UQ1 - UQ2)/(Ri1 + Ri2)");
        sb0(); sa("Ia = "); fa(); sv(uq[0], "V"); sa(" - "); sv(uq[1], "V"); fm(); sv(ri[0], "Ohm"); sa(" + "); sv(ri[1], "Ohm"); fz(); sa(" = "); sv(ia, "A"); emit(o, L_TEXT);
        sb0(); sa("U0 = UQ1 - Ia*Ri1 = "); sv(uq[0] - ia * ri[0], "V"); sa(" (Probe)"); emit(o, L_TEXT);
        put(o, L_INFO, "Ungleiche Quellen belasten sich gegenseitig!");
    }
    put(o, L_INFO, "Parallel: hoeherer Strom, kleineres Ri.");
    if (n <= 2) {
        put(o, L_INFO, "F1: Kennlinien im U/I-Diagramm");
        graf_ui("Parallelschaltung", Ik * 1.05);
        for (int i = 0; i < n; i++) graf_quelle(i, uq[i], ri[i], i ? "Quelle 2" : "Quelle 1");
        graf_quelle(n, Ik * R, R, "Parallel");
    }
    return 0;
}

int et_akkus(out_t *o, double Uz, double Riz, double Usoll, double Iksoll)
{
    if (Uz <= 0 || Riz <= 0 || Usoll <= 0 || Iksoll <= 0) { put(o, L_RESULT, "Alle Werte muessen > 0 sein."); return 1; }
    double nf = Usoll / Uz;
    int n = (int)(nf + 0.999999);
    put(o, L_HEAD, "1. Reihe fuer die Spannung");
    sb0(); sa("n = Usoll/U_Zelle = "); sn(nf); sa(" -> "); si(n); sa(" Akkus in Reihe"); emit(o, L_RESULT);
    double Ustr = n * Uz, Rstr = n * Riz, Ikstr = Ustr / Rstr;
    sb0(); sa("Strang: UQ = "); sv(Ustr, "V"); sa("  Ri = n*Ri = "); sv(Rstr, "Ohm"); emit(o, L_TEXT);
    sb0(); sa("Ik Strang = UQ/Ri = "); sv(Ikstr, "A"); emit(o, L_TEXT);
    put(o, L_HEAD, "2. Straenge parallel fuer den Strom");
    double mf = Iksoll / Ikstr;
    int m = (int)(mf + 0.999999);
    sb0(); sa("m = Ik_soll/Ik_Strang = "); sn(mf); sa(" -> "); si(m); sa(" Straenge"); emit(o, L_RESULT);
    double Ri = Rstr / m;
    put(o, L_HEAD, "Ergebnis");
    sb0(); sa("Anzahl Akkus = n*m = "); si(n * m); emit(o, L_RESULT);
    sb0(); sa("RiErs = Ri_Strang/m = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    sb0(); sa("IkErs = UQ/RiErs = "); sv(Ustr / Ri, "A"); emit(o, L_RESULT);
    ersatz_ausgabe(o, Ustr, Ri);
    return 0;
}

int et_arbeitspunkt(out_t *o, double UQ, double Ri, double RL, double RL2)
{
    if (Ri < 0 || RL < 0 || Ri + RL == 0) { put(o, L_RESULT, "Ri + RL muss > 0 sein."); return 1; }
    put(o, L_HEAD, "Grundstromkreis");
    put(o, L_INFO, "I = UQ/(Ri + RL),  U = I*RL");
    double I = UQ / (Ri + RL), U = I * RL;
    sb0(); sa("I = "); sv(UQ, "V"); sa(" / "); sv(Ri + RL, "Ohm"); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
    sb0(); sa("U = "); sv(I, "A"); sa(" * "); sv(RL, "Ohm"); sa(" = "); sv(U, "V"); emit(o, L_RESULT);
    sb0(); sa("Ui = I*Ri = "); sv(I * Ri, "V"); emit(o, L_TEXT);
    sb0(); sa("AP1: I = "); sv(I, "A"); sa(", U = "); sv(U, "V"); emit(o, L_TEXT);
    double I2 = 0, U2 = 0, R2 = 0;
    if (RL2 > 0) {
        R2 = par(RL, RL2);
        put(o, L_HEAD, "Zweiter Verbraucher parallel");
        sb0(); sa("RL||RL2 = "); sv(R2, "Ohm"); emit(o, L_TEXT);
        I2 = UQ / (Ri + R2); U2 = I2 * R2;
        sb0(); sa("I = "); sv(I2, "A"); sa("   U = "); sv(U2, "V"); emit(o, L_RESULT);
        put(o, L_INFO, "Neuer AP wandert auf der Quellenkennlinie");
        put(o, L_INFO, "nach rechts unten: mehr Strom, weniger U.");
    }
    put(o, L_INFO, "F1: U/I-Diagramm (Arbeitsgerade + Lastgerade)");
    if (Ri > 0) {
        graf_ui("Arbeitspunkt", UQ / Ri * 1.05);
        graf_quelle(0, UQ, Ri, "Quelle");
        graf_last(1, RL, "RL");
        if (RL2 > 0) graf_last(2, R2, "RL||RL2");
        GRAF.apx = I; GRAF.apy = U;
        if (RL2 > 0) { GRAF.apx2 = I2; GRAF.apy2 = U2; }
    }
    return 0;
}

int et_umin(out_t *o, double UQ, double Ri, double Umin, double Rvorh)
{
    if (Ri <= 0 || Umin >= UQ || Umin <= 0) { put(o, L_RESULT, "Ri > 0 und 0 < Umin < UQ noetig."); return 1; }
    double I = (UQ - Umin) / Ri, P = Umin * I;
    put(o, L_HEAD, "Belastung bis zur Mindestspannung");
    put(o, L_INFO, "Imax = (UQ - Umin)/Ri");
    sb0(); sa("Imax = ("); sv(UQ, "V"); sa(" - "); sv(Umin, "V"); sa(")/"); sv(Ri, "Ohm"); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
    sb0(); sa("P_ges = Umin*Imax = "); sv(P, "W"); emit(o, L_RESULT);
    if (Rvorh > 0) {
        double Pv = Umin * Umin / Rvorh;
        sb0(); sa("vorhandene Last bei Umin: U^2/R = "); sv(Pv, "W"); emit(o, L_TEXT);
        sb0(); sa("zusaetzlich erlaubt: P = "); sv(P - Pv, "W"); emit(o, L_RESULT);
    }
    sb0(); sa("PV = I^2*Ri = "); sv(I * I * Ri, "W"); emit(o, L_TEXT);
    sb0(); sa("eta = U/UQ = "); proz(Umin / UQ); emit(o, L_RESULT);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 4) Leistung, Anpassung, Wirkungsgrad (UebLeistung)                  */
/* ------------------------------------------------------------------ */
int et_leistung(out_t *o, double UQ, double Ri, int n, const double *RL)
{
    double G = 0;
    for (int i = 0; i < n; i++) { if (RL[i] <= 0) { put(o, L_RESULT, "RL muss > 0 sein."); return 1; } G += 1 / RL[i]; }
    double R = 1 / G;
    if (n > 1) {
        put(o, L_HEAD, "Verbraucher parallel");
        sb0(); sa("RL_ges = 1/(Summe 1/RL) = "); sv(R, "Ohm"); emit(o, L_TEXT);
    }
    double I = UQ / (Ri + R), U = I * R, P = U * I, PV = I * I * Ri, PQ = UQ * I;
    put(o, L_HEAD, "Strom und Spannung");
    sb0(); sa("I = UQ/(Ri+RL) = "); sv(UQ, "V"); sa("/"); sv(Ri + R, "Ohm"); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
    sb0(); sa("U = I*RL = "); sv(U, "V"); emit(o, L_RESULT);
    put(o, L_HEAD, "Leistungen");
    sb0(); sa("P = U*I = "); sv(P, "W"); sa("   (Verbraucher)"); emit(o, L_RESULT);
    sb0(); sa("PV = I^2*Ri = "); sv(PV, "W"); sa("   (Verlust)"); emit(o, L_TEXT);
    sb0(); sa("PGes = PQ = UQ*I = "); sv(PQ, "W"); emit(o, L_TEXT);
    put(o, L_HEAD, "Wirkungsgrad");
    put(o, L_FORMULA, "eta = " FR_AUF "P" FR_STRICH "PGes" FR_ZU " = " FR_AUF "RL" FR_STRICH "Ri + RL" FR_ZU " = " FR_AUF "U" FR_STRICH "UQ" FR_ZU);
    sb0(); sa("eta = "); proz(PQ ? P / PQ : 0); emit(o, L_RESULT);
    if (Ri > 0) {
        double Pmax = UQ * UQ / (4 * Ri);
        sb0(); sa("Pmax = UQ^2/(4Ri) = "); sv(Pmax, "W"); sa("  P/Pmax = "); proz(P / Pmax); emit(o, L_TEXT);
    }
    if (n > 1) {
        put(o, L_HEAD, "Einzelne Verbraucher");
        for (int i = 0; i < n; i++) {
            sb0(); sa("RL"); si(i + 1); sa(": I = U/RL = "); sv(U / RL[i], "A"); sa("  P = "); sv(U * U / RL[i], "W"); emit(o, L_TEXT);
        }
    }
    return 0;
}

int et_anpassung(out_t *o, double UQ, double Ri, double Psoll)
{
    if (Ri <= 0) { put(o, L_RESULT, "Ri muss > 0 sein."); return 1; }
    double Pmax = UQ * UQ / (4 * Ri);
    put(o, L_HEAD, "Leistungsanpassung");
    put(o, L_FORMULA, "Pmax = " FR_AUF "UQ^2" FR_STRICH "4*Ri" FR_ZU "   bei RL = Ri");
    sb0(); sa("Pmax = "); sv(Pmax, "W"); sa(" bei RL = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    put(o, L_INFO, "dort eta = 50 %");
    put(o, L_FORMULA, FR_AUF "P" FR_STRICH "Pmax" FR_ZU " = " FR_AUF "4x" FR_STRICH "(1 + x)^2" FR_ZU "   mit x = " FR_AUF "RL" FR_STRICH "Ri" FR_ZU);
    put(o, L_HEAD, "Tabelle");
    put(o, L_FORMULA, "RL   I   U   P   PQ   eta   P/Pmax");
    static const double F[11] = { 0, 0.04, 0.1, 0.2, 0.6, 1, 1.5, 2, 3, 6, 10 };
    for (int i = 0; i < 11; i++) {
        double RL = F[i] * Ri, I = UQ / (Ri + RL), U = I * RL, P = U * I, PQ = UQ * I;
        sb0(); sa("RL="); sv(RL, "Ohm"); emit(o, L_INFO);
        sb0(); sa(" I="); sv(I, "A"); sa(" U="); sv(U, "V"); sa(" P="); sv(P, "W"); emit(o, L_TEXT);
        sb0(); sa(" PQ="); sv(PQ, "W"); sa(" eta="); proz(P / PQ); sa(" P/Pm="); proz(P / Pmax); emit(o, L_TEXT);
    }
    if (Psoll > 0) {
        put(o, L_HEAD, "RL fuer geforderte Leistung P");
        put(o, L_FORMULA, "P = " FR_AUF "UQ^2*RL" FR_STRICH "(Ri + RL)^2" FR_ZU "   umgestellt:");
        put(o, L_FORMULA, "RL^2 + (2Ri - " FR_AUF "UQ^2" FR_STRICH "P" FR_ZU ")*RL + Ri^2 = 0");
        double p = 2 * Ri - UQ * UQ / Psoll, q = Ri * Ri, D = p * p / 4 - q;
        sb0(); sa("p = "); sn(p); sa("   q = "); sn(q); emit(o, L_TEXT);
        if (Psoll > Pmax * 1.0000001 || D < 0) put(o, L_RESULT, "P > Pmax: nicht moeglich!");
        else {
            double r = m_sqrt(D > 0 ? D : 0);
            sb0(); sa("RL1 = -p/2 - sqrt(D) = "); sv(-p / 2 - r, "Ohm"); emit(o, L_RESULT);
            sb0(); sa("RL2 = -p/2 + sqrt(D) = "); sv(-p / 2 + r, "Ohm"); emit(o, L_RESULT);
            put(o, L_INFO, "zwei Loesungen: eine < Ri, eine > Ri");
            double y = Pmax / Psoll, w2 = m_sqrt(y * y - y > 0 ? y * y - y : 0);
            put(o, L_HEAD, "Gleicher Weg ueber P/Pmax");
            put(o, L_FORMULA, "y = " FR_AUF "Pmax" FR_STRICH "P" FR_ZU ",  x = " FR_AUF "RL" FR_STRICH "Ri" FR_ZU " = (2y - 1) +- 2*sqrt(y^2 - y)");
            sb0(); sa("y = "); fa(); sv(Pmax, "W"); fm(); sv(Psoll, "W"); fz(); sa(" = "); sn(y); emit(o, L_TEXT);
            sb0(); sa("x1 = "); sn(2 * y - 1 + 2 * w2); sa("   x2 = "); sn(2 * y - 1 - 2 * w2); emit(o, L_TEXT);
            sb0(); sa("RL = x*Ri = "); sv((2 * y - 1 + 2 * w2) * Ri, "Ohm"); sa(" / "); sv((2 * y - 1 - 2 * w2) * Ri, "Ohm"); emit(o, L_RESULT);
        }
    }
    sb0(); sa("auch: Pmax = "); fa(); sa("UQ*Ik"); fm(); sa("4"); fz(); sa(" = "); fa(); sa("Ik^2*Ri"); fm(); sa("4"); fz(); sa(" = "); sv(Pmax, "W"); emit(o, L_TEXT);
    put(o, L_HEAD, "Arten der Anpassung");
    put(o, L_TEXT, "Energietechnik: eta -> 1, also RL >> Ri");
    put(o, L_TEXT, "Signaltechnik: P -> Pmax, also RL = Ri");
    put(o, L_TEXT, "RL = Ri: Leistungsanpassung (Pmax, eta 50 %)");
    put(o, L_TEXT, "RL >> Ri: Spannungsanpassung (U ~ UQ)");
    put(o, L_TEXT, "RL << Ri: Stromanpassung (I ~ Ik)");
    put(o, L_INFO, "F1: P/Pmax und eta ueber RL/Ri");
    graf_neu(2, "Anpassung", "RL/Ri", "", 2);
    GRAF.np = 101;
    for (int i = 0; i < GRAF.np; i++) {
        double x = i / 10.0;
        GRAF.x[i] = x;
        GRAF.y[0][i] = 4 * x / ((1 + x) * (1 + x));
        GRAF.y[1][i] = x / (1 + x);
    }
    graf_name(0, "P/Pmax");
    graf_name(1, "eta");
    return 0;
}

int et_lampen(out_t *o, double UN, double PN, int n, double UQ, double U)
{
    if (UN <= 0 || PN <= 0 || n < 1 || U <= 0 || U > UQ) { put(o, L_RESULT, "Werte pruefen (0 < U <= UQ)."); return 1; }
    double R1 = UN * UN / PN, R = R1 / n;
    put(o, L_HEAD, "Widerstand der Verbraucher");
    sb0(); sa("R = UN^2/PN = "); sv(R1, "Ohm"); sa(" je Stueck"); emit(o, L_TEXT);
    sb0(); sa("n parallel: R_ges = R/n = "); sv(R, "Ohm"); emit(o, L_RESULT);
    double I = U / R, P = U * U / R;
    put(o, L_HEAD, "Im Betrieb");
    sb0(); sa("I = U/R_ges = "); sv(I, "A"); emit(o, L_TEXT);
    sb0(); sa("P = U^2/R_ges = "); sv(P, "W"); sa(" (statt "); sv(n * PN, "W"); sa(")"); emit(o, L_RESULT);
    double Ri = (UQ - U) / I;
    put(o, L_HEAD, "Innenwiderstand der Quelle");
    sb0(); sa("Ri = (UQ - U)/I = "); sv(UQ - U, "V"); sa("/"); sv(I, "A"); sa(" = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    sb0(); sa("PV = I^2*Ri = "); sv(I * I * Ri, "W"); emit(o, L_TEXT);
    sb0(); sa("eta = U/UQ = "); proz(U / UQ); emit(o, L_RESULT);
    return 0;
}

int et_arbeit(out_t *o, double U, double dt, int n, const double *I)
{
    if (n < 1 || dt <= 0) { put(o, L_RESULT, "Werte pruefen."); return 1; }
    put(o, L_HEAD, "Leistung und Arbeit je Intervall");
    put(o, L_INFO, "P = U*I,  dW = P*dt,  W = Summe dW");
    double W = 0;
    graf_neu(2, "P und W ueber t", "t in h", "", 2);
    GRAF.np = n + 1;
    GRAF.x[0] = 0; GRAF.y[0][0] = 0; GRAF.y[1][0] = 0;
    for (int i = 0; i < n && i < GMAXP - 1; i++) {
        double P = U * I[i], dW = P * dt;
        W += dW;
        sb0(); sa("t="); sn((i + 1) * dt); sa(": P="); sv(P, "W"); sa(" dW="); sv(dW, "Wh"); sa(" W="); sv(W, "Wh"); emit(o, L_TEXT);
        GRAF.x[i + 1] = (i + 1) * dt; GRAF.y[0][i + 1] = P; GRAF.y[1][i + 1] = W;
    }
    GRAF.y[0][0] = U * I[0];
    graf_name(0, "P in W");
    graf_name(1, "W in Wh");
    sb0(); sa("Gesamte Arbeit W = "); sv(W, "Wh"); emit(o, L_RESULT);
    sb0(); sa("= "); sv(W / 1000, "kWh"); emit(o, L_TEXT);
    put(o, L_INFO, "Probe: P = dW/dt");
    put(o, L_INFO, "F1: Verlauf als Grafik");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 5) Brueckenschaltung mit Zweipoltheorie (HA_Bruecke)                */
/* ------------------------------------------------------------------ */
int et_bruecke(out_t *o, double UQ, double R1, double R2, double R3, double R4, double R5)
{
    if (R1 + R2 <= 0 || R3 + R4 <= 0) { put(o, L_RESULT, "Widerstaende pruefen."); return 1; }
    put(o, L_INFO, "R1 oben links, R2 oben rechts, R3 unten");
    put(o, L_INFO, "links, R4 unten rechts, R5 quer (Mitte)");
    put(o, L_HEAD, "1. R5 entfernen: Leerlaufspannung");
    put(o, L_FORMULA, "UQErs = U*(" FR_AUF "R2" FR_STRICH "R1 + R2" FR_ZU " - " FR_AUF "R4" FR_STRICH "R3 + R4" FR_ZU ")");
    put(o, L_INFO, "Potenziale der Mittelpunkte (Spannungsteiler):");
    double po = UQ * R2 / (R1 + R2), pu = UQ * R4 / (R3 + R4), U0 = po - pu;
    sb0(); sa("phi_oben = UQ*R2/(R1+R2) = "); sv(po, "V"); emit(o, L_TEXT);
    sb0(); sa("phi_unten = UQ*R4/(R3+R4) = "); sv(pu, "V"); emit(o, L_TEXT);
    sb0(); sa("UQErs = phi_oben - phi_unten = "); sv(U0, "V"); emit(o, L_RESULT);
    put(o, L_HEAD, "2. Quelle kurzschliessen: RiErs");
    put(o, L_INFO, "RiErs = R1||R2 + R3||R4");
    double Ri = par(R1, R2) + par(R3, R4);
    sb0(); sa("RiErs = "); sv(par(R1, R2), "Ohm"); sa(" + "); sv(par(R3, R4), "Ohm"); sa(" = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    if (Ri > 0) { sb0(); sa("IkErs = UQErs/RiErs = "); sv(U0 / Ri, "A"); emit(o, L_RESULT); }
    double r13 = par(R1, R3), r24 = par(R2, R4);
    if (r13 + r24 > 0 && R1 + R3 > 0 && R2 + R4 > 0) {
        put(o, L_HEAD, "Probe: Kurzschlussstrom (A-B verbunden)");
        put(o, L_FORMULA, "Iges = " FR_AUF "U" FR_STRICH "R1||R3 + R2||R4" FR_ZU);
        double Ig = UQ / (r13 + r24), Ik = Ig * (R3 / (R1 + R3) - R4 / (R2 + R4));
        sb0(); sa("Iges = "); fa(); sv(UQ, "V"); fm(); sv(r13, "Ohm"); sa(" + "); sv(r24, "Ohm"); fz(); sa(" = "); sv(Ig, "A"); emit(o, L_TEXT);
        put(o, L_FORMULA, "IkErs = Iges*(" FR_AUF "R3" FR_STRICH "R1 + R3" FR_ZU " - " FR_AUF "R4" FR_STRICH "R2 + R4" FR_ZU ")");
        sb0(); sa("IkErs = "); sv(Ik, "A"); emit(o, L_RESULT);
        if (Ik != 0) { sb0(); sa("RiErs = "); fa(); sa("UQErs"); fm(); sa("IkErs"); fz(); sa(" = "); sv(U0 / Ik, "Ohm"); emit(o, L_TEXT); }
    }
    put(o, L_HEAD, "3. Grundstromkreis mit R5");
    double I5 = (Ri + R5) > 0 ? U0 / (Ri + R5) : 0;
    put(o, L_FORMULA, "I5 = " FR_AUF "UQErs" FR_STRICH "RiErs + R5" FR_ZU);
    sb0(); sa("I5 = "); sv(U0, "V"); sa(" / "); sv(Ri + R5, "Ohm"); sa(" = "); sv(I5, "A"); emit(o, L_RESULT);
    if (I5 > 0) put(o, L_TEXT, "Richtung: von oben nach unten durch R5");
    else if (I5 < 0) put(o, L_TEXT, "negativ: fliesst von UNTEN nach OBEN durch R5");
    sb0(); sa("U5 = I5*R5 = "); sv(I5 * R5, "V"); sa("   P5 = "); sv(I5 * I5 * R5, "W"); emit(o, L_TEXT);
    put(o, L_HEAD, "Abgleich");
    put(o, L_INFO, "I5 = 0 wenn R1/R2 = R3/R4");
    sb0(); sa("R1/R2 = "); sn(R2 ? R1 / R2 : 0); sa("   R3/R4 = "); sn(R4 ? R3 / R4 : 0); emit(o, L_TEXT);
    if (R2 && R3) { sb0(); sa("abgeglichen mit R4 = R2*R3/R1 = "); sv(R1 ? R2 * R3 / R1 : 0, "Ohm"); emit(o, L_TEXT); }
    return 0;
}

int et_bruecke_r4(out_t *o, double UQ, double R1, double R2, double R3, double R5, double I)
{
    if (R1 + R2 <= 0 || R3 <= 0) { put(o, L_RESULT, "Widerstaende pruefen."); return 1; }
    double po = UQ * R2 / (R1 + R2), Ra = par(R1, R2) + R5;
    put(o, L_HEAD, "Ansatz Zweipoltheorie");
    put(o, L_INFO, "I5 = (phi_o - phi_u)/(R1||R2 + R3||R4 + R5)");
    put(o, L_INFO, "phi_u = UQ*R4/(R3+R4), R3||R4 = R3*R4/(R3+R4)");
    sb0(); sa("phi_o = UQ*R2/(R1+R2) = "); sv(po, "V"); emit(o, L_TEXT);
    sb0(); sa("R1||R2 + R5 = "); sv(Ra, "Ohm"); emit(o, L_TEXT);
    put(o, L_HEAD, "Nach R4 = x umstellen");
    put(o, L_INFO, "mal (R3+x):  (phi_o - I*Ra)(R3+x) - UQ*x = I*R3*x");
    put(o, L_FORMULA, "x = " FR_AUF "(phi_o - I*Ra)*R3" FR_STRICH "UQ + I*R3 - phi_o + I*Ra" FR_ZU);
    double a = po - I * Ra, nen = UQ + I * R3 - po + I * Ra;
    sb0(); sa("phi_o - I*Ra = "); sn(a); emit(o, L_TEXT);
    sb0(); sa("Nenner = "); sn(nen); emit(o, L_TEXT);
    if (nen == 0) { put(o, L_RESULT, "Keine Loesung (Nenner 0)."); return 1; }
    double x = a * R3 / nen;
    sb0(); sa("R4 = "); sv(x, "Ohm"); emit(o, L_RESULT);
    if (x <= 0) { put(o, L_RESULT, "R4 <= 0: dieser Strom ist nicht erreichbar."); return 1; }
    put(o, L_HEAD, "Probe");
    out_t *p = o;
    return et_bruecke(p, UQ, R1, R2, R3, x, R5);
}

/* ------------------------------------------------------------------ */
/* 6) Transistor-Arbeitspunkt (UebTransistor)                          */
/* ------------------------------------------------------------------ */
int et_transistor(out_t *o, double U0, double R1, double R2, double RC, double UB, double UC, double UE)
{
    if (R1 <= 0 || R2 <= 0 || RC <= 0) { put(o, L_RESULT, "Widerstaende muessen > 0 sein."); return 1; }
    put(o, L_INFO, "Potenziale gegen Masse: UB, UC, UE");
    double I1 = (U0 - UB) / R1, I2 = UB / R2, IB = I1 - I2, IC = (U0 - UC) / RC, IE = IB + IC, I0 = I1 + IC;
    put(o, L_HEAD, "Basis-Spannungsteiler");
    sb0(); sa("I1 = "); fa(); sa("U0 - UB"); fm(); sa("R1"); fz(); sa(" = "); fa(); sv(U0 - UB, "V"); fm(); sv(R1, "Ohm"); fz(); sa(" = "); sv(I1, "A"); emit(o, L_RESULT);
    sb0(); sa("I2 = "); fa(); sa("UB"); fm(); sa("R2"); fz(); sa(" = "); fa(); sv(UB, "V"); fm(); sv(R2, "Ohm"); fz(); sa(" = "); sv(I2, "A"); emit(o, L_RESULT);
    put(o, L_INFO, "Knoten Basis: I1 = I2 + IB");
    sb0(); sa("IB = I1 - I2 = "); sv(IB, "A"); emit(o, L_RESULT);
    put(o, L_HEAD, "Kollektor und Emitter");
    sb0(); sa("IC = "); fa(); sa("U0 - UC"); fm(); sa("RC"); fz(); sa(" = "); fa(); sv(U0 - UC, "V"); fm(); sv(RC, "Ohm"); fz(); sa(" = "); sv(IC, "A"); emit(o, L_RESULT);
    put(o, L_INFO, "Knoten Transistor: IE = IB + IC");
    sb0(); sa("IE = "); sv(IE, "A"); emit(o, L_RESULT);
    put(o, L_INFO, "Knoten oben: I0 = I1 + IC");
    sb0(); sa("I0 = "); sv(I0, "A"); emit(o, L_RESULT);
    put(o, L_HEAD, "Spannungen und RE");
    sb0(); sa("UCE = UC - UE = "); sv(UC - UE, "V"); emit(o, L_RESULT);
    sb0(); sa("UBE = UB - UE = "); sv(UB - UE, "V"); emit(o, L_RESULT);
    if (IE != 0) { sb0(); sa("RE = UE/IE = "); sv(UE / IE, "Ohm"); emit(o, L_RESULT); }
    if (IB != 0) { sb0(); sa("Stromverstaerkung B = IC/IB = "); sn(IC / IB); emit(o, L_TEXT); }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 7) Formelsammlung                                                   */
/* ------------------------------------------------------------------ */
void et_formeln(out_t *o)
{
    static const char *F[][2] = {
        { "H", "Grundlagen" },
        { "F", "U = R*I    G = 1/R    P = U*I = I^2*R = U^2/R" },
        { "F", "W = P*t    eta = P_ab/P_zu" },
        { "F", "Knoten: Summe I = 0    Masche: Summe U = 0" },
        { "H", "Schaltungen" },
        { "F", "Reihe: R = R1+R2+...  Parallel: G = G1+G2+..." },
        { "F", "R1||R2 = R1*R2/(R1+R2)" },
        { "F", "Spannungsteiler: U2/U = R2/(R1+R2)" },
        { "F", "belastet: U2L/U = (R2||RL)/((R2||RL)+R1)" },
        { "I", "Richtwert RL > 10*R2" },
        { "F", "Stromteiler (Ringregel): I1/I = R2/(R1+R2)" },
        { "H", "Quellen" },
        { "F", "U = UQ - I*Ri     Ik = UQ/Ri" },
        { "F", "Ri = (U1-U2)/(I2-I1)" },
        { "F", "Reihe: UQ = Summe UQ, Ri = Summe Ri" },
        { "F", "Parallel: Ik = Summe Ik, Gi = Summe Gi" },
        { "H", "Zweipoltheorie (Ersatzquelle)" },
        { "I", "1. Verbraucher abtrennen" },
        { "I", "2. UQErs = Leerlaufspannung an den Klemmen" },
        { "I", "3. Quellen null: U-Quelle kurz, I-Quelle offen" },
        { "I", "4. RiErs = Widerstand an den Klemmen" },
        { "F", "5. I = UQErs/(RiErs + RL)   IkErs = UQErs/RiErs" },
        { "H", "Leistung und Anpassung" },
        { "F", "Pmax = UQ^2/(4*Ri) bei RL = Ri, eta = 50 %" },
        { "F", "eta = RL/(Ri+RL)     P/Pmax = 4x/(1+x)^2, x = RL/Ri" },
        { "F", "Pmax = UQ*Ik/4 = Ik^2*Ri/4" },
        { "H", "Poti (Schleiferkoeffizient k = R2/R)" },
        { "F", "RiErs = R*(k - k^2), max. R/4 bei k = 0.5" },
        { "F", "U2' = k*U*RL/(RL + R*(k - k^2))" },
        { "H", "Bruecke" },
        { "F", "Abgleich: R1/R2 = R3/R4" },
        { "F", "UQErs = U*(R2/(R1+R2) - R4/(R3+R4))" },
        { "F", "RiErs = R1||R2 + R3||R4" },
        { "H", "Kondensatoren" },
        { "F", "C = Q/U    W = 1/2*C*U^2" },
        { "F", "Reihe: 1/C = 1/C1 + 1/C2   (gleiches Q)" },
        { "F", "Parallel: C = C1 + C2   (gleiches U)" },
        { "F", "Platte: C = eps0*epsr*A/d" },
        { "F", "Koax: C = 2*pi*eps0*epsr*l/ln(D/d)" },
        { "I", "eps0 = 8.854 pF/m" },
    };
    for (unsigned i = 0; i < sizeof F / sizeof F[0]; i++) {
        int k = F[i][0][0] == 'H' ? L_HEAD : (F[i][0][0] == 'F' ? L_FORMULA : L_INFO);
        put(o, k, F[i][1]);
    }
}

/* ------------------------------------------------------------------ */
/* 8) Netzwerk-Loeser (Knotenpotenzialverfahren mit Spannungsquellen)  */
/* ------------------------------------------------------------------ */
#define NMAT (NMAXK + NMAXB)
static double MA[NMAT][NMAT + 1];

int nz_loese(const netz_t *nz, double *phi, double *ib)
{
    int N = 0, nv = 0;
    for (int i = 0; i < nz->n; i++) {
        const bauteil_t *b = &nz->b[i];
        if (b->a < 0 || b->b < 0 || b->a >= NMAXK || b->b >= NMAXK) return 1;
        if (b->a > N) N = b->a;
        if (b->b > N) N = b->b;
        if (b->typ == B_U || (b->typ == B_R && b->w == 0)) nv++;
    }
    int M = N + nv;
    if (M == 0) { phi[0] = 0; return 0; }
    for (int r = 0; r < M; r++) for (int c = 0; c <= M; c++) MA[r][c] = 0;
    for (int k = 1; k <= N; k++) MA[k - 1][k - 1] += 1e-12;   /* winziger Ableitwiderstand gegen offene Knoten */
    {   /* Ohne Knoten 0 haengt die Schaltung "in der Luft": kleinsten Knoten als Bezug nehmen.
         * Eine einzige Verbindung nach Masse fuehrt keinen Strom, aendert also nichts. */
        int null = 0, kmin = NMAXK;
        for (int i = 0; i < nz->n; i++) {
            const bauteil_t *b = &nz->b[i];
            if (b->a == 0 || b->b == 0) null = 1;
            if (b->a > 0 && b->a < kmin) kmin = b->a;
            if (b->b > 0 && b->b < kmin) kmin = b->b;
        }
        if (!null && kmin < NMAXK) MA[kmin - 1][kmin - 1] += 1;
    }
    int vk = N;
    int vidx[NMAXB];
    for (int i = 0; i < nz->n; i++) {
        const bauteil_t *b = &nz->b[i];
        int a = b->a - 1, c = b->b - 1;      /* -1 = Masse */
        vidx[i] = -1;
        if (b->typ == B_R && b->w != 0) {
            double g = 1 / b->w;
            if (a >= 0) MA[a][a] += g;
            if (c >= 0) MA[c][c] += g;
            if (a >= 0 && c >= 0) { MA[a][c] -= g; MA[c][a] -= g; }
        } else if (b->typ == B_U || b->typ == B_R) {
            double U = b->typ == B_U ? b->w : 0;
            if (a >= 0) { MA[a][vk] += 1; MA[vk][a] += 1; }
            if (c >= 0) { MA[c][vk] -= 1; MA[vk][c] -= 1; }
            MA[vk][M] = U;
            vidx[i] = vk++;
        } else {   /* Stromquelle: fliesst durch die Quelle von a nach b -> in Knoten b hinein */
            if (c >= 0) MA[c][M] += b->w;
            if (a >= 0) MA[a][M] -= b->w;
        }
    }
    /* Gauss mit Spaltenpivotsuche */
    double scale = 0;
    for (int r = 0; r < M; r++) for (int c = 0; c < M; c++) if (eabs(MA[r][c]) > scale) scale = eabs(MA[r][c]);
    for (int c = 0; c < M; c++) {
        int p = c;
        for (int r = c + 1; r < M; r++) if (eabs(MA[r][c]) > eabs(MA[p][c])) p = r;
        if (eabs(MA[p][c]) < 1e-14 * scale) return 1;
        if (p != c) for (int k = 0; k <= M; k++) { double t = MA[c][k]; MA[c][k] = MA[p][k]; MA[p][k] = t; }
        for (int r = 0; r < M; r++) {
            if (r == c || MA[r][c] == 0) continue;
            double f = MA[r][c] / MA[c][c];
            for (int k = c; k <= M; k++) MA[r][k] -= f * MA[c][k];
        }
    }
    phi[0] = 0;
    for (int k = 1; k <= N; k++) phi[k] = MA[k - 1][M] / MA[k - 1][k - 1];
    for (int k = N + 1; k < NMAXK; k++) phi[k] = 0;
    for (int i = 0; i < nz->n; i++) {
        const bauteil_t *b = &nz->b[i];
        if (vidx[i] >= 0) {
            double x = MA[vidx[i]][M] / MA[vidx[i]][vidx[i]];   /* Strom von a durch das Bauteil nach b */
            ib[i] = b->typ == B_U ? -x : x;
        } else if (b->typ == B_R) ib[i] = (phi[b->a] - phi[b->b]) / b->w;
        else ib[i] = b->w;
    }
    return 0;
}

static const char *TYPN[3] = { "R", "U", "I" };

void nz_text(const bauteil_t *b, char *buf)
{
    static const char *E[3] = { "Ohm", "V", "A" };
    char t[32];
    buf[0] = 0;
    strcat(buf, TYPN[b->typ]);
    strcat(buf, " ");
    char k[8];
    int p = 0, v = b->a;
    if (v >= 10) k[p++] = (char)('0' + v / 10);
    k[p++] = (char)('0' + v % 10);
    k[p++] = '-';
    v = b->b;
    if (v >= 10) k[p++] = (char)('0' + v / 10);
    k[p++] = (char)('0' + v % 10);
    k[p] = 0;
    strcat(buf, k);
    strcat(buf, "  ");
    efmt(b->w, E[b->typ], t);
    strcat(buf, t);
    if (b->typ == B_U) strcat(buf, " (+ an a)");
    if (b->typ == B_I) strcat(buf, " (a->b)");
}

static void bez(int i, const netz_t *nz)   /* "B3 (R 1-2)" */
{
    sa("B"); si(i + 1); sa(" ("); sa(TYPN[nz->b[i].typ]); sa(" "); si(nz->b[i].a); sa("-"); si(nz->b[i].b); sa(")");
}

int nz_alles(out_t *o, const netz_t *nz)
{
    double phi[NMAXK], ib[NMAXB];
    if (nz->n == 0) { put(o, L_RESULT, "Noch keine Bauteile eingegeben."); return 1; }
    if (nz_loese(nz, phi, ib)) { put(o, L_RESULT, "Netz nicht loesbar (z.B. zwei U-Quellen"); put(o, L_RESULT, "parallel oder Knoten falsch)."); return 1; }
    int N = 0;
    for (int i = 0; i < nz->n; i++) { if (nz->b[i].a > N) N = nz->b[i].a; if (nz->b[i].b > N) N = nz->b[i].b; }
    int null = 0;
    for (int i = 0; i < nz->n; i++) if (nz->b[i].a == 0 || nz->b[i].b == 0) null = 1;
    put(o, L_HEAD, "Knotenpotenziale (gegen Knoten 0)");
    if (!null) put(o, L_INFO, "Kein Knoten 0: kleinster Knoten = Bezug (0 V)");
    for (int k = 1; k <= N; k++) { sb0(); sa("phi"); si(k); sa(" = "); sv(phi[k], "V"); emit(o, L_TEXT); }
    put(o, L_INFO, "U zwischen Knoten: U_xy = phi_x - phi_y");
    put(o, L_HEAD, "Bauteile: U, I, P");
    put(o, L_INFO, "R: U = phi_a - phi_b, I von a nach b");
    double Pr = 0, Pq = 0;
    for (int i = 0; i < nz->n; i++) {
        const bauteil_t *b = &nz->b[i];
        double U = phi[b->a] - phi[b->b];
        sb0(); bez(i, nz); emit(o, L_INFO);
        if (b->typ == B_R) {
            double P = U * ib[i];
            Pr += P;
            sb0(); sa("  U = "); sv(U, "V"); sa("  I = "); sv(ib[i], "A"); emit(o, L_RESULT);
            sb0(); sa("  P = "); sv(P, "W"); emit(o, L_TEXT);
        } else if (b->typ == B_U) {
            double P = b->w * ib[i];
            Pq += P;
            sb0(); sa("  U = "); sv(b->w, "V"); sa("  I aus + = "); sv(ib[i], "A"); emit(o, L_RESULT);
            sb0(); sa("  P abgegeben = "); sv(P, "W"); emit(o, L_TEXT);
        } else {
            double Ub = -U, P = b->w * Ub;
            Pq += P;
            sb0(); sa("  I = "); sv(b->w, "A"); sa("  U_ba = "); sv(Ub, "V"); emit(o, L_RESULT);
            sb0(); sa("  P abgegeben = "); sv(P, "W"); emit(o, L_TEXT);
        }
    }
    put(o, L_HEAD, "Probe Leistungsbilanz");
    sb0(); sa("Summe P(Quellen) = "); sv(Pq, "W"); emit(o, L_TEXT);
    sb0(); sa("Summe P(Widerstaende) = "); sv(Pr, "W"); emit(o, L_TEXT);
    return 0;
}

/* Netz ohne Bauteil k (k < 0: alle behalten); null = Quellen null setzen */
static void nz_kopie(const netz_t *q, netz_t *z, int k, int null)
{
    z->n = 0;
    for (int i = 0; i < q->n; i++) {
        if (i == k) continue;
        bauteil_t b = q->b[i];
        if (null && b.typ == B_I) continue;          /* Stromquelle -> offen */
        if (null && b.typ == B_U) b.w = 0;            /* Spannungsquelle -> Kurzschluss */
        z->b[z->n++] = b;
    }
}

/* Ersatzquelle zwischen A und B. Rueckgabe 0 ok */
static int ersatz(const netz_t *nz, int k, int A, int B, double *U0, double *Ri)
{
    static netz_t z;
    double phi[NMAXK], ib[NMAXB];
    nz_kopie(nz, &z, k, 0);
    if (nz_loese(&z, phi, ib)) return 1;
    *U0 = phi[A] - phi[B];
    nz_kopie(nz, &z, k, 1);
    if (z.n >= NMAXB) return 1;
    z.b[z.n++] = (bauteil_t){ B_I, B, A, 1 };      /* 1 A in A hinein, aus B heraus */
    if (nz_loese(&z, phi, ib)) return 1;
    *Ri = phi[A] - phi[B];
    if (eabs(*Ri) < 1e-12) *Ri = 0;
    return 0;
}

static int knoten_allein(const netz_t *nz, int k, int kn)
{
    if (kn == 0) return 0;
    for (int i = 0; i < nz->n; i++) if (i != k && (nz->b[i].a == kn || nz->b[i].b == kn)) return 0;
    return 1;
}

static void ersatz_text(out_t *o, double U0, double Ri, int A, int B)
{
    put(o, L_HEAD, "Ersatzquelle (Zweipoltheorie)");
    sb0(); sa("1. Leerlaufspannung UQErs = phi"); si(A); sa(" - phi"); si(B); emit(o, L_INFO);
    sb0(); sa("UQErs = "); sv(U0, "V"); emit(o, L_RESULT);
    put(o, L_INFO, "2. Quellen null (U kurz, I offen), Ri messen:");
    if (Ri > 1e9) { put(o, L_RESULT, "RiErs unendlich (keine Verbindung)"); return; }
    sb0(); sa("RiErs = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    if (Ri > 0) { sb0(); sa("3. IkErs = UQErs/RiErs = "); sv(U0 / Ri, "A"); emit(o, L_RESULT); }
    else put(o, L_INFO, "Ri = 0: ideale Spannungsquelle");
    sb0(); sa("Spannungsquelle: "); sv(U0, "V"); sa(" + Ri "); sv(Ri, "Ohm"); emit(o, L_TEXT);
    if (Ri > 0) { sb0(); sa("Stromquelle: "); sv(U0 / Ri, "A"); sa(" || Ri "); sv(Ri, "Ohm"); emit(o, L_TEXT); }
    if (Ri > 0) { sb0(); sa("Pmax = UQ^2/(4Ri) = "); sv(U0 * U0 / (4 * Ri), "W"); sa(" bei RL = Ri"); emit(o, L_TEXT); }
}

int nz_zweipol_bauteil(out_t *o, const netz_t *nz, int k, double Psoll)
{
    if (k < 0 || k >= nz->n) { put(o, L_RESULT, "Bauteil-Nummer pruefen."); return 1; }
    const bauteil_t *b = &nz->b[k];
    double U0, Ri;
    sb0(); sa("Verbraucher: "); bez(k, nz); emit(o, L_INFO);
    if (knoten_allein(nz, k, b->a) || knoten_allein(nz, k, b->b)) put(o, L_INFO, "Achtung: ein Knoten haengt nur an diesem Bauteil.");
    if (ersatz(nz, k, b->a, b->b, &U0, &Ri)) { put(o, L_RESULT, "Ohne dieses Bauteil nicht loesbar."); return 1; }
    ersatz_text(o, U0, Ri, b->a, b->b);
    if (b->typ != B_R) return 0;
    double RL = b->w;
    put(o, L_HEAD, "4. Grundstromkreis mit RL");
    put(o, L_INFO, "I = UQErs/(RiErs + RL)  (Richtung a -> b)");
    if (Ri + RL > 0) {
        double I = U0 / (Ri + RL), U = I * RL;
        sb0(); sa("I = "); sv(U0, "V"); sa(" / "); sv(Ri + RL, "Ohm"); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
        sb0(); sa("U = I*RL = "); sv(U, "V"); emit(o, L_RESULT);
        sb0(); sa("P = U*I = "); sv(U * I, "W"); emit(o, L_RESULT);
        if (I < 0) put(o, L_INFO, "negativ: Strom fliesst von b nach a");
    }
    if (Psoll > 0 && Ri > 0) {
        put(o, L_HEAD, "RL fuer geforderte Leistung");
        put(o, L_INFO, "RL^2 + (2Ri - UQ^2/P)*RL + Ri^2 = 0");
        double p = 2 * Ri - U0 * U0 / Psoll, D = p * p / 4 - Ri * Ri;
        if (D < 0) put(o, L_RESULT, "P > Pmax: nicht moeglich!");
        else {
            double r = m_sqrt(D);
            sb0(); sa("RL1 = "); sv(-p / 2 - r, "Ohm"); sa("   RL2 = "); sv(-p / 2 + r, "Ohm"); emit(o, L_RESULT);
        }
    }
    return 0;
}

int nz_zweipol_klemmen(out_t *o, const netz_t *nz, int A, int B)
{
    double U0, Ri;
    if (A == B || A < 0 || B < 0 || A >= NMAXK || B >= NMAXK) { put(o, L_RESULT, "Zwei verschiedene Knoten waehlen."); return 1; }
    if (ersatz(nz, -1, A, B, &U0, &Ri)) { put(o, L_RESULT, "Netz nicht loesbar."); return 1; }
    sb0(); sa("Klemmen A = Knoten "); si(A); sa(", B = Knoten "); si(B); emit(o, L_INFO);
    ersatz_text(o, U0, Ri, A, B);
    return 0;
}

int nz_widerstand(out_t *o, const netz_t *nz, int A, int B)
{
    static netz_t z;
    double phi[NMAXK], ib[NMAXB];
    if (A == B || A < 0 || B < 0 || A >= NMAXK || B >= NMAXK) { put(o, L_RESULT, "Zwei verschiedene Knoten waehlen."); return 1; }
    nz_kopie(nz, &z, -1, 1);
    if (z.n >= NMAXB) { put(o, L_RESULT, "Zu viele Bauteile."); return 1; }
    z.b[z.n++] = (bauteil_t){ B_I, B, A, 1 };
    if (nz_loese(&z, phi, ib)) { put(o, L_RESULT, "Netz nicht loesbar."); return 1; }
    double R = phi[A] - phi[B];
    put(o, L_HEAD, "Ersatzwiderstand");
    put(o, L_INFO, "Quellen null gesetzt (U kurz, I offen),");
    put(o, L_INFO, "gedacht 1 A eingespeist: R = U/1 A");
    sb0(); sa("R"); si(A); si(B); sa(" = ");
    if (R > 1e9) sa("unendlich (keine Verbindung)"); else sv(R, "Ohm");
    emit(o, L_RESULT);
    if (R > 0 && R <= 1e9) { sb0(); sa("G = 1/R = "); sv(1 / R, "S"); emit(o, L_TEXT); }
    put(o, L_INFO, "Tipp: Klemmen kurzschliessen = Bauteil R = 0");
    return 0;
}

static int groesse(const netz_t *nz, int m, int art, double *q)
{
    double phi[NMAXK], ib[NMAXB];
    if (nz_loese(nz, phi, ib)) return 1;
    *q = art == 0 ? ib[m] : phi[nz->b[m].a] - phi[nz->b[m].b];
    return 0;
}

int nz_suche(out_t *o, const netz_t *nz, int k, int m, int art, double ziel)
{
    static netz_t z;
    if (k < 0 || k >= nz->n || m < 0 || m >= nz->n) { put(o, L_RESULT, "Bauteil-Nummer pruefen."); return 1; }
    if (nz->b[k].typ != B_R) { put(o, L_RESULT, "Gesucht werden kann nur ein Widerstand."); return 1; }
    z = *nz;
    put(o, L_HEAD, "Bauteilwert suchen");
    sb0(); sa("veraendert: "); bez(k, nz); emit(o, L_TEXT);
    sb0(); sa(art ? "Ziel: U an " : "Ziel: I durch "); bez(m, nz); sa(" = "); sv(ziel, art ? "V" : "A"); emit(o, L_TEXT);
    put(o, L_INFO, "numerisch gesucht (0.001 Ohm bis 1 GOhm)");
    double xl = 0, gl = 0;
    int ok = 0, nl = 0;
    double loes[4];
    for (int i = 0; i <= 240; i++) {
        double x = m_pow(10, -3 + i / 20.0), q;
        z.b[k].w = x;
        if (groesse(&z, m, art, &q)) { ok = 0; continue; }
        double g = q - ziel;
        if (ok && ((g < 0) != (gl < 0)) && nl < 4) {
            double lo = xl, hi = x, glo = gl;
            for (int it = 0; it < 80; it++) {
                double mid = m_sqrt(lo * hi), gm;
                z.b[k].w = mid;
                if (groesse(&z, m, art, &gm)) break;
                gm -= ziel;
                if ((gm < 0) == (glo < 0)) { lo = mid; glo = gm; } else hi = mid;
            }
            loes[nl++] = m_sqrt(lo * hi);
        }
        xl = x; gl = g; ok = 1;
    }
    if (nl == 0) {
        put(o, L_RESULT, "Keine Loesung gefunden.");
        put(o, L_INFO, "Vorzeichen/Richtung des Zielwerts pruefen!");
        return 1;
    }
    for (int i = 0; i < nl; i++) {
        double q;
        z.b[k].w = loes[i];
        groesse(&z, m, art, &q);
        sb0(); sa("R = "); sv(loes[i], "Ohm"); sa("  (Probe: "); sv(q, art ? "V" : "A"); sa(")"); emit(o, L_RESULT);
    }
    put(o, L_INFO, "Fuer Verhaeltnisse (z.B. U3/UAB = 1/5):");
    put(o, L_INFO, "Quelle 1 V bzw. 1 A einsetzen, Ziel 0.2");
    return 0;
}

void nz_beispiel(netz_t *nz)
{
    /* UebZP1: 12 V, R1 = 200, R2 = 120, R3 = 125, RL = 40 */
    nz->n = 5;
    nz->b[0] = (bauteil_t){ B_U, 1, 0, 12 };
    nz->b[1] = (bauteil_t){ B_R, 1, 2, 200 };
    nz->b[2] = (bauteil_t){ B_R, 2, 0, 120 };
    nz->b[3] = (bauteil_t){ B_R, 2, 3, 125 };
    nz->b[4] = (bauteil_t){ B_R, 3, 0, 40 };
}

/* ------------------------------------------------------------------ */
/* 9) Schaltung als Formel: R1||R2+R3 mit Rechenweg in Formelschreibweise */
/* ------------------------------------------------------------------ */
int e_bruch(double v, long *p, long *q)
{
    for (long d = 1; d <= 2000; d++) {
        double n = v * d;
        long r = (long)(n + (n < 0 ? -0.5 : 0.5));
        if (eabs(n - r) < 1e-7 * d * (eabs(v) > 1 ? eabs(v) : 1) && eabs((double)r / d - v) < 1e-9 * (1 + eabs(v))) {
            *p = r; *q = d;
            return 0;
        }
    }
    return 1;
}

enum { FK_BLATT = 0, FK_REIHE, FK_PARALLEL };
typedef struct {
    int typ, nk, k[FMAXR + 4];
    int idx;              /* Blatt: R-Nummer (1..), 0 = feste Zahl */
    double w;             /* Widerstand */
    double U, I;
    char name[24];
} fknoten_t;

static fknoten_t FK[64];
static int FKN, FERR2, FNR;
/* 0 = Widerstaende (R), 1 = Kondensatoren (C): gleiche Schreibweise (+ Reihe, || parallel),
 * aber umgekehrte Rechenregel: C parallel addieren, C in Reihe wie R parallel */
static int FKAP = 0;
void f_modus(int kap) { FKAP = kap ? 1 : 0; }
static char f_buch(void) { return FKAP ? 'C' : 'R'; }
static const char *f_einh(void) { return FKAP ? "F" : "Ohm"; }
/* 1 = Werte werden einfach addiert (R in Reihe, C parallel) */
static int f_summe(const fknoten_t *k) { return (k->typ == FK_REIHE) != FKAP; }
/* Bauteilwert im Rechenweg: R als Zahl, C mit Einheit (pF, nF ...) */
static void fw(double v) { if (FKAP) sv(v, "F"); else sn(v); }
static const char *FQ;
static const double *FRW;

static void fq_skip(void) { while (*FQ == ' ') FQ++; }
static int fk_neu(int typ)
{
    if (FKN >= 64) { FERR2 = 1; return 0; }
    memset(&FK[FKN], 0, sizeof FK[0]);
    FK[FKN].typ = typ;
    return FKN++;
}
static int fp_summe(void);

static int fp_faktor(void)
{
    fq_skip();
    if (*FQ == '(') {
        FQ++;
        int n = fp_summe();
        fq_skip();
        if (*FQ == ')') FQ++; else FERR2 = 1;
        return n;
    }
    if (*FQ == f_buch()) {
        FQ++;
        int v = 0, d = 0;
        while (*FQ >= '0' && *FQ <= '9') { v = v * 10 + (*FQ - '0'); FQ++; d++; }
        if (!d || v < 1 || v > FMAXR) { FERR2 = 1; return 0; }
        if (v > FNR) FERR2 = 2;
        int n = fk_neu(FK_BLATT);
        FK[n].idx = v;
        return n;
    }
    if ((*FQ >= '0' && *FQ <= '9') || *FQ == '.') {
        char t[32];
        int l = 0;
        while (((*FQ >= '0' && *FQ <= '9') || *FQ == '.' || (*FQ && strchr("kMmunpE", *FQ))) && l < 30) t[l++] = *FQ++;
        t[l] = 0;
        double w;
        if (e_wert(t, &w, NULL)) { FERR2 = 1; return 0; }
        int n = fk_neu(FK_BLATT);
        FK[n].idx = 0; FK[n].w = w;
        return n;
    }
    FERR2 = 1;
    return 0;
}

static int fp_parallel(void)
{
    int a = fp_faktor();
    fq_skip();
    if (!(FQ[0] == '|' && FQ[1] == '|')) return a;
    int n = fk_neu(FK_PARALLEL);
    FK[n].k[FK[n].nk++] = a;
    while (!FERR2) {
        fq_skip();
        if (!(FQ[0] == '|' && FQ[1] == '|')) break;
        FQ += 2;
        int b = fp_faktor();
        if (FK[n].nk < FMAXR + 4) FK[n].k[FK[n].nk++] = b; else FERR2 = 1;
    }
    return n;
}

static int fp_summe(void)
{
    int a = fp_parallel();
    fq_skip();
    if (*FQ != '+') return a;
    int n = fk_neu(FK_REIHE);
    FK[n].k[FK[n].nk++] = a;
    while (!FERR2) {
        fq_skip();
        if (*FQ != '+') break;
        FQ++;
        int b = fp_parallel();
        if (FK[n].nk < FMAXR + 4) FK[n].k[FK[n].nk++] = b; else FERR2 = 1;
    }
    return n;
}

/* Formel lesen: Rueckgabe Wurzelknoten oder -1 */
static int f_lesen(const char *f, int nR)
{
    FQ = f; FKN = 0; FERR2 = 0; FNR = nR;
    fq_skip();
    if (!*FQ) return -1;
    int r = fp_summe();
    fq_skip();
    if (*FQ && !FERR2) FERR2 = 1;     /* Fehlerart 2 (R ohne Wert) nicht ueberschreiben */
    return FERR2 ? -1 : r;
}

int f_pruefe(const char *f, int nR)
{
    if (f_lesen(f, nR) >= 0) return 0;
    return FERR2 == 2 ? 2 : 1;
}

/* Namen (R12, R123 ...) und Werte von unten nach oben */
static void f_namen(int n)
{
    fknoten_t *k = &FK[n];
    if (k->typ == FK_BLATT) {
        if (k->idx) { k->name[0] = f_buch(); k->name[1] = 0; char t[8]; int v = k->idx, p = 0; char d[4]; int q = 0;
            do { d[q++] = (char)('0' + v % 10); v /= 10; } while (v); while (q) t[p++] = d[--q]; t[p] = 0; strcat(k->name, t);
            k->w = FRW[k->idx - 1]; }
        else gfmt(k->w, k->name, 0);
        return;
    }
    char nm[24] = { f_buch(), 0 };
    int fest = 0;
    for (int i = 0; i < k->nk; i++) {
        f_namen(k->k[i]);
        fknoten_t *c = &FK[k->k[i]];
        if (c->typ == FK_BLATT && !c->idx) { fest = 1; continue; }
        const char *s = c->name + 1;
        if (strlen(nm) + strlen(s) < sizeof nm - 2) strcat(nm, s);
    }
    if (fest || strlen(nm) < 2) strcat(nm, "'");
    strcpy(k->name, nm);
    if (f_summe(k)) { double s = 0; for (int i = 0; i < k->nk; i++) s += FK[k->k[i]].w; k->w = s; }
    else {
        double g = 0; int kurz = 0;
        for (int i = 0; i < k->nk; i++) { double w = FK[k->k[i]].w; if (w == 0) kurz = 1; else g += 1 / w; }
        k->w = kurz ? 0 : 1 / g;
    }
}

/* Formel eines Knotens als Text (fuer die Ueberschrift) */
static void f_text(int n, int klammer)
{
    fknoten_t *k = &FK[n];
    if (k->typ == FK_BLATT) { sa(k->name); return; }
    if (klammer) sa("(");
    for (int i = 0; i < k->nk; i++) {
        if (i) sa(k->typ == FK_REIHE ? " + " : "||");
        f_text(k->k[i], k->typ == FK_PARALLEL && FK[k->k[i]].typ == FK_REIHE);
    }
    if (klammer) sa(")");
}

/* Zusammenfassen Schritt fuer Schritt (von innen nach aussen) */
static void f_schritte(out_t *o, int n)
{
    fknoten_t *k = &FK[n];
    if (k->typ == FK_BLATT) return;
    for (int i = 0; i < k->nk; i++) f_schritte(o, k->k[i]);
    int sum = f_summe(k);
    const char *n0 = FK[k->k[0]].name, *n1 = FK[k->k[1]].name;
    /* 1. Zeile: Formel mit Namen */
    sb0(); sa(k->name); sa(" = ");
    if (!FKAP) {
        for (int i = 0; i < k->nk; i++) { if (i) sa(k->typ == FK_REIHE ? " + " : "||"); sa(FK[k->k[i]].name); }
        if (!sum && k->nk == 2) { sa(" = "); fa(); sa(n0); sa("*"); sa(n1); fm(); sa(n0); sa("+"); sa(n1); fz(); }
    } else if (sum) {
        for (int i = 0; i < k->nk; i++) { if (i) sa(" + "); sa(FK[k->k[i]].name); }
        sa("   (parallel)");
    } else if (k->nk == 2) {
        fa(); sa(n0); sa("*"); sa(n1); fm(); sa(n0); sa("+"); sa(n1); fz(); sa("   (Reihe)");
    } else {
        fa(); sa("1"); fm();
        for (int i = 0; i < k->nk; i++) { if (i) sa(" + "); fa(); sa("1"); fm(); sa(FK[k->k[i]].name); fz(); }
        fz(); sa("   (Reihe)");
    }
    emit(o, L_FORMULA);
    /* 2. Zeile: mit Zahlen */
    sb0(); sa("   = ");
    if (sum) {
        for (int i = 0; i < k->nk; i++) { if (i) sa(" + "); fw(FK[k->k[i]].w); }
    } else if (k->nk == 2) {
        double a = FK[k->k[0]].w, b = FK[k->k[1]].w;
        fa(); fw(a); sa("*"); fw(b); fm(); fw(a); sa("+"); fw(b); fz();
    } else {
        fa(); sa("1"); fm();
        for (int i = 0; i < k->nk; i++) { if (i) sa(" + "); fa(); sa("1"); fm(); fw(FK[k->k[i]].w); fz(); }
        fz();
    }
    sa(" = "); sv(k->w, f_einh());
    emit(o, L_RESULT);
}

static double ULEAF[FMAXR + 1], ILEAF[FMAXR + 1];
static int HATLEAF[FMAXR + 1];

/* Strom und Spannung von oben nach unten verteilen */
static void f_verteilen(out_t *o, int n, int zeigen)
{
    fknoten_t *k = &FK[n];
    if (k->typ == FK_BLATT) {
        if (k->idx) { ULEAF[k->idx] = k->U; ILEAF[k->idx] = k->I; HATLEAF[k->idx] = 1; }
        return;
    }
    for (int i = 0; i < k->nk; i++) {
        fknoten_t *c = &FK[k->k[i]];
        if (FKAP) {
            if (k->typ == FK_REIHE) {      /* Reihe: gleiche Ladung, U = Q/C */
                c->I = k->I;
                c->U = c->w ? c->I / c->w : 0;
                if (zeigen) {
                    sb0(); sa("U_"); sa(c->name); sa(" = "); fa(); sa("Q_"); sa(k->name); fm(); sa(c->name); fz(); sa(" = ");
                    fa(); sv(c->I, "C"); fm(); sv(c->w, "F"); fz(); sa(" = "); sv(c->U, "V"); emit(o, L_TEXT);
                }
            } else {                       /* parallel: gleiche Spannung, Q = C*U */
                c->U = k->U;
                c->I = c->w * c->U;
                if (zeigen) {
                    sb0(); sa("Q_"); sa(c->name); sa(" = "); sa(c->name); sa("*U_"); sa(k->name); sa(" = ");
                    sv(c->w, "F"); sa("*"); sv(c->U, "V"); sa(" = "); sv(c->I, "C"); emit(o, L_TEXT);
                }
            }
            continue;
        }
        if (k->typ == FK_REIHE) {
            c->I = k->I;
            c->U = c->I * c->w;
            if (zeigen) {
                sb0(); sa("U_"); sa(c->name); sa(" = I_"); sa(k->name); sa("*"); sa(c->name); sa(" = ");
                sv(c->I, "A"); sa("*"); sv(c->w, "Ohm"); sa(" = "); sv(c->U, "V"); emit(o, L_TEXT);
            }
        } else {
            c->U = k->U;
            c->I = c->w ? c->U / c->w : 0;
            if (zeigen) {
                sb0(); sa("I_"); sa(c->name); sa(" = "); fa(); sa("U_"); sa(k->name); fm(); sa(c->name); fz(); sa(" = ");
                fa(); sv(c->U, "V"); fm(); sv(c->w, "Ohm"); fz(); sa(" = "); sv(c->I, "A"); emit(o, L_TEXT);
            }
        }
    }
    for (int i = 0; i < k->nk; i++) f_verteilen(o, k->k[i], zeigen);
}

static void bruch_text(double v)
{
    long p, q;
    sn(v);
    if (!e_bruch(v, &p, &q) && q > 1) {
        char t[24];
        sa(" = ");
        gfmt((double)p, t, 0); sa(t); sa("/"); gfmt((double)q, t, 0); sa(t);
    }
}

/* Formel lesen, Namen und Werte bilden. Rueckgabe Wurzel oder -1 (mit Meldung) */
static int f_aufbauen(out_t *o, const char *f, const double *R, int nR)
{
    FRW = R;
    int r = f_lesen(f, nR);
    if (r < 0) {
        put(o, L_RESULT, FERR2 == 2 ? (FKAP ? "In der Formel steht ein C ohne Wert." : "In der Formel steht ein R ohne Wert.") : "Formel nicht lesbar.");
        put(o, L_INFO, FKAP ? "Beispiel: C1||C2+C3 oder (C1+C2)||C3" : "Beispiel: R1||R2+R3 oder (R1+R2)||R3");
        return -1;
    }
    f_namen(r);
    return r;
}

int et_schaltung(out_t *o, const char *f, const double *R, int nR, int art, double wert)
{
    f_modus(0);
    int r = f_aufbauen(o, f, R, nR);
    if (r < 0) return 1;
    put(o, L_HEAD, "Gesamtwiderstand");
    sb0(); sa("R_ges = "); f_text(r, 0); emit(o, L_FORMULA);
    put(o, L_INFO, "|| = parallel (zuerst), + = Reihe");
    f_schritte(o, r);
    sb0(); sa("R_ges = "); sv(FK[r].w, "Ohm"); emit(o, L_RESULT);
    if (FK[r].w > 0) { sb0(); sa("G_ges = 1/R_ges = "); sv(1 / FK[r].w, "S"); emit(o, L_TEXT); }
    if (art == 0) return 0;
    fknoten_t *k = &FK[r];
    put(o, L_HEAD, "Gesamtstrom und -spannung");
    if (art == 1) {
        k->U = wert;
        k->I = k->w ? wert / k->w : 0;
        sb0(); sa("I_ges = "); fa(); sa("U"); fm(); sa("R_ges"); fz(); sa(" = "); fa(); sv(wert, "V"); fm(); sv(k->w, "Ohm"); fz(); sa(" = "); sv(k->I, "A"); emit(o, L_RESULT);
    } else {
        k->I = wert;
        k->U = wert * k->w;
        sb0(); sa("U_ges = I*R_ges = "); sv(wert, "A"); sa("*"); sv(k->w, "Ohm"); sa(" = "); sv(k->U, "V"); emit(o, L_RESULT);
    }
    for (int i = 0; i <= FMAXR; i++) HATLEAF[i] = 0;
    put(o, L_HEAD, "Aufteilen (von aussen nach innen)");
    put(o, L_INFO, "Reihe: gleicher Strom, U = I*R");
    put(o, L_INFO, "parallel: gleiche Spannung, I = U/R");
    sb0(); sa("Name von R_ges: "); sa(k->name); emit(o, L_INFO);
    f_verteilen(o, r, 1);
    put(o, L_HEAD, "Ergebnis je Widerstand");
    for (int i = 1; i <= nR; i++) {
        if (!HATLEAF[i]) continue;
        sb0(); sa("R"); si(i); sa(": U = "); sv(ULEAF[i], "V"); sa("  I = "); sv(ILEAF[i], "A"); emit(o, L_RESULT);
        sb0(); sa("   P = "); sv(ULEAF[i] * ILEAF[i], "W"); emit(o, L_TEXT);
        if (k->U) { sb0(); sa("   U"); si(i); sa("/U_ges = "); bruch_text(ULEAF[i] / k->U); emit(o, L_TEXT); }
        if (k->I) { sb0(); sa("   I"); si(i); sa("/I_ges = "); bruch_text(ILEAF[i] / k->I); emit(o, L_TEXT); }
    }
    sb0(); sa("Probe: P_ges = U*I = "); sv(k->U * k->I, "W"); emit(o, L_INFO);
    return 0;
}

int et_zweipol_formel(out_t *o, const double *R, int nR, const char *fl, double U, int rp, int rm,
                      const char *fri, double RL, double Psoll)
{
    f_modus(0);
    put(o, L_HEAD, "1. Verbraucher abtrennen: Leerlauf");
    int r = f_aufbauen(o, fl, R, nR);
    if (r < 0) return 1;
    sb0(); sa("Schaltung ohne RL: "); f_text(r, 0); emit(o, L_FORMULA);
    f_schritte(o, r);
    fknoten_t *k = &FK[r];
    k->U = U;
    k->I = k->w ? U / k->w : 0;
    sb0(); sa("I = U/"); sa(k->name); sa(" = "); sv(U, "V"); sa("/"); sv(k->w, "Ohm"); sa(" = "); sv(k->I, "A"); emit(o, L_TEXT);
    for (int i = 0; i <= FMAXR; i++) HATLEAF[i] = 0;
    f_verteilen(o, r, 1);
    if (rp < 1 || rp > nR || !HATLEAF[rp] || (rm && (rm > nR || !HATLEAF[rm]))) {
        put(o, L_RESULT, "Das R fuer UQErs kommt in der Formel nicht vor.");
        return 1;
    }
    double U0 = ULEAF[rp] - (rm ? ULEAF[rm] : 0);
    sb0(); sa("UQErs = U_R"); si(rp); if (rm) { sa(" - U_R"); si(rm); } sa(" = "); sv(U0, "V"); emit(o, L_RESULT);
    if (rm) put(o, L_INFO, "(Potenzialdifferenz der Klemmen)");

    put(o, L_HEAD, "2. Quelle kurzschliessen: RiErs");
    r = f_aufbauen(o, fri, R, nR);
    if (r < 0) return 1;
    sb0(); sa("RiErs = "); f_text(r, 0); emit(o, L_FORMULA);
    f_schritte(o, r);
    double Ri = FK[r].w;
    sb0(); sa("RiErs = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    if (Ri > 0) { sb0(); sa("IkErs = UQErs/RiErs = "); sv(U0 / Ri, "A"); emit(o, L_RESULT); }
    put(o, L_HEAD, "Ersatzschaltbilder");
    sb0(); sa("Spannungsquelle: "); sv(U0, "V"); sa(" mit Ri "); sv(Ri, "Ohm"); sa(" in Reihe"); emit(o, L_TEXT);
    if (Ri > 0) { sb0(); sa("Stromquelle: "); sv(U0 / Ri, "A"); sa(" mit Ri "); sv(Ri, "Ohm"); sa(" parallel"); emit(o, L_TEXT); }
    if (RL > 0 || Ri > 0) {
        put(o, L_HEAD, "3. Grundstromkreis mit RL");
        put(o, L_FORMULA, "I = " FR_AUF "UQErs" FR_STRICH "RiErs + RL" FR_ZU ",   U = I*RL");
        double I = (Ri + RL) > 0 ? U0 / (Ri + RL) : 0;
        sb0(); sa("I = "); fa(); sv(U0, "V"); fm(); sv(Ri, "Ohm"); sa(" + "); sv(RL, "Ohm"); fz(); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
        sb0(); sa("U = I*RL = "); sv(I * RL, "V"); emit(o, L_RESULT);
        sb0(); sa("P = U*I = "); sv(I * I * RL, "W"); emit(o, L_RESULT);
        if (I < 0) put(o, L_INFO, "negativ: Strom fliesst gegen die angenommene Richtung");
        if (Ri > 0) { sb0(); sa("Pmax = "); fa(); sa("UQ^2"); fm(); sa("4*Ri"); fz(); sa(" = "); sv(U0 * U0 / (4 * Ri), "W"); sa(" bei RL = Ri"); emit(o, L_TEXT); }
    }
    if (Psoll > 0 && Ri > 0) {
        put(o, L_HEAD, "RL fuer geforderte Leistung");
        put(o, L_FORMULA, "RL^2 + (2Ri - " FR_AUF "UQ^2" FR_STRICH "P" FR_ZU ")*RL + Ri^2 = 0");
        double p = 2 * Ri - U0 * U0 / Psoll, D = p * p / 4 - Ri * Ri;
        if (D < 0) put(o, L_RESULT, "P > Pmax: nicht moeglich!");
        else { double w = m_sqrt(D); sb0(); sa("RL1 = "); sv(-p / 2 - w, "Ohm"); sa("   RL2 = "); sv(-p / 2 + w, "Ohm"); emit(o, L_RESULT); }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Kondensatoren: Schaltung als Formel, Ladung, Energie, Bauformen     */
/* ------------------------------------------------------------------ */
int et_kondensator(out_t *o, const char *f, const double *C, int nC, int art, double wert)
{
    f_modus(1);
    int r = f_aufbauen(o, f, C, nC);
    if (r < 0) { f_modus(0); return 1; }
    fknoten_t *k = &FK[r];
    put(o, L_HEAD, "Gesamtkapazitaet");
    sb0(); sa("C_ges = "); f_text(r, 0); emit(o, L_FORMULA);
    put(o, L_INFO, "Schreibweise wie bei R: + Reihe, || parallel");
    put(o, L_FORMULA, "Reihe: " FR_AUF "1" FR_STRICH "C" FR_ZU " = " FR_AUF "1" FR_STRICH "C1" FR_ZU " + " FR_AUF "1" FR_STRICH "C2" FR_ZU
                      "    parallel: C = C1 + C2");
    f_schritte(o, r);
    sb0(); sa("C_ges = "); sv(k->w, "F"); emit(o, L_RESULT);
    if (art == 0 || k->w <= 0) { f_modus(0); return 0; }
    put(o, L_HEAD, "Ladung und Spannung");
    put(o, L_FORMULA, "C = " FR_AUF "Q" FR_STRICH "U" FR_ZU "   Q = C*U   U = " FR_AUF "Q" FR_STRICH "C" FR_ZU);
    if (art == 1) {
        k->U = wert; k->I = k->w * wert;
        sb0(); sa("Q_ges = C_ges*U = "); sv(k->w, "F"); sa("*"); sv(wert, "V"); sa(" = "); sv(k->I, "C"); emit(o, L_RESULT);
    } else {
        k->I = wert; k->U = wert / k->w;
        sb0(); sa("U_ges = "); fa(); sa("Q"); fm(); sa("C_ges"); fz(); sa(" = "); fa(); sv(wert, "C"); fm(); sv(k->w, "F"); fz(); sa(" = "); sv(k->U, "V"); emit(o, L_RESULT);
    }
    sb0(); sa("W = "); fa(); sa("1"); fm(); sa("2"); fz(); sa("*C*U^2 = "); sv(0.5 * k->w * k->U * k->U, "Ws"); emit(o, L_TEXT);
    for (int i = 0; i <= FMAXR; i++) HATLEAF[i] = 0;
    put(o, L_HEAD, "Aufteilen (von aussen nach innen)");
    put(o, L_INFO, "Reihe: gleiche Ladung Q, U = Q/C");
    put(o, L_INFO, "parallel: gleiche Spannung U, Q = C*U");
    sb0(); sa("Name von C_ges: "); sa(k->name); emit(o, L_INFO);
    f_verteilen(o, r, 1);
    put(o, L_HEAD, "Ergebnis je Kondensator");
    double wsum = 0;
    for (int i = 1; i <= nC; i++) {
        if (!HATLEAF[i]) continue;
        double Ci = C[i - 1], wi = 0.5 * Ci * ULEAF[i] * ULEAF[i];
        wsum += wi;
        sb0(); sa("C"); si(i); sa(": U = "); sv(ULEAF[i], "V"); sa("  Q = "); sv(ILEAF[i], "C"); emit(o, L_RESULT);
        sb0(); sa("   W = "); sv(wi, "Ws"); if (k->U) { sa("   U"); si(i); sa("/U = "); bruch_text(ULEAF[i] / k->U); } emit(o, L_TEXT);
    }
    sb0(); sa("Probe: Summe W = "); sv(wsum, "Ws"); emit(o, L_INFO);
    put(o, L_INFO, "Kleinstes C in Reihe bekommt die groesste U!");
    f_modus(0);
    return 0;
}

#define EPS0 8.854187e-12
int et_kap_bauform(out_t *o, int art, double a, double b, double c, double er)
{
    if (er <= 0) er = 1;
    double C = 0;
    if (art == 0) {          /* Plattenkondensator: a = Flaeche in cm^2, b = Abstand d in m */
        put(o, L_HEAD, "Plattenkondensator");
        put(o, L_FORMULA, "C = " FR_AUF "eps0*epsr*A" FR_STRICH "d" FR_ZU "   eps0 = 8.854 pF/m");
        if (a <= 0 || b <= 0) { put(o, L_RESULT, "A und d muessen > 0 sein."); return 1; }
        double A = a * 1e-4;
        sb0(); sa("A = "); sn(a); sa(" cm^2 = "); sn(A); sa(" m^2"); emit(o, L_TEXT);
        C = EPS0 * er * A / b;
        sb0(); sa("C = "); fa(); sa("8.854p*"); sn(er); sa("*"); sn(A); fm(); sv(b, "m"); fz(); sa(" = "); sv(C, "F"); emit(o, L_RESULT);
        return 0;
    }
    if (art == 1) {          /* Doppelleitung: a = Laenge l, b = Abstand a, c = Durchmesser d (alles in m) */
        put(o, L_HEAD, "Doppelleitung (2 parallele Draehte)");
        put(o, L_FORMULA, "C = " FR_AUF "pi*eps0*epsr*l" FR_STRICH "ln(" FR_AUF "a" FR_STRICH "d" FR_ZU " + sqrt(" FR_AUF "a^2" FR_STRICH "d^2" FR_ZU " - 1))" FR_ZU);
        put(o, L_INFO, "a = Mittenabstand, d = Drahtdurchmesser");
        if (a <= 0 || b <= 0 || c <= 0 || b <= c) { put(o, L_RESULT, "l, a, d > 0 und a > d noetig."); return 1; }
        double x = b / c, nen = m_ln(x + m_sqrt(x * x - 1));
        sb0(); sa("a/d = "); sn(x); sa("   Nenner ln(...) = "); sn(nen); emit(o, L_TEXT);
        C = 3.14159265358979 * EPS0 * er * a / nen;
    } else {                 /* Koaxialleitung: a = Laenge l, b = Aussen-D, c = Innen-d */
        put(o, L_HEAD, "Koaxialleitung");
        put(o, L_FORMULA, "C = " FR_AUF "2*pi*eps0*epsr*l" FR_STRICH "ln(" FR_AUF "D" FR_STRICH "d" FR_ZU ")" FR_ZU);
        put(o, L_INFO, "D = Innendurchmesser Schirm, d = Innenleiter");
        if (a <= 0 || b <= 0 || c <= 0 || b <= c) { put(o, L_RESULT, "l, D, d > 0 und D > d noetig."); return 1; }
        double nen = m_ln(b / c);
        sb0(); sa("D/d = "); sn(b / c); sa("   ln(D/d) = "); sn(nen); emit(o, L_TEXT);
        C = 2 * 3.14159265358979 * EPS0 * er * a / nen;
    }
    sb0(); sa("C = "); sv(C, "F"); emit(o, L_RESULT);
    sb0(); sa("Kapazitaetsbelag C' = C/l = "); sv(C / a, "F"); sa("/m"); emit(o, L_TEXT);
    return 0;
}
