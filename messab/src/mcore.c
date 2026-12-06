/* MESSAB - Rechenkern (Messabweichung, Messreihe, Fehlerfortpflanzung, Genauigkeitsklasse).
 * Kein libm: Wurzel, Logarithmus, sin/cos usw. sind unten selbst geschrieben. */
#include <string.h>
#include "mcore.h"

const char *OP_NAME[OP_ANZAHL] = { "Summe x1+x2", "Differenz x1-x2", "Produkt x1*x2", "Quotient x1/x2",
                                   "Potenz x^n", "Sinus sin(x)", "Kosinus cos(x)" };
const char *VN_NAME[VN_ANZAHL] = { "68.3 %", "95 %", "99 %", "99.73 %" };

/* ------------------------------------------------------------------ */
/* Mathe-Helfer                                                        */
/* ------------------------------------------------------------------ */
#define M_PI_ 3.14159265358979323846
#define LN2   0.69314718055994530942
#define LN10  2.30258509299404568402

static double m_abs(double x) { return x < 0 ? -x : x; }
double m_sqrt(double x) { return qsqrt(x); }

double m_ln(double x)
{
    if (x <= 0) return 0;
    int k = 0;
    while (x > 2) { x /= 2; k++; }
    while (x < 1) { x *= 2; k--; }
    /* ln x = 2*(y + y^3/3 + y^5/5 + ...) mit y = (x-1)/(x+1), hier |y| <= 1/3 */
    double y = (x - 1) / (x + 1), y2 = y * y, t = y, s = 0;
    for (int i = 1; i < 60; i += 2) { s += t / i; t *= y2; }
    return 2 * s + k * LN2;
}

double m_exp(double x)
{
    long long k = (long long)(x / LN2 + (x < 0 ? -0.5 : 0.5));
    double r = x - (double)k * LN2, t = 1, s = 1;
    for (int i = 1; i < 30; i++) { t *= r / i; s += t; }
    while (k > 0) { s *= 2; k--; }
    while (k < 0) { s /= 2; k++; }
    return s;
}

double m_log10(double x) { return m_ln(x) / LN10; }

/* x hoch n: ganze n mit Schleife (auch fuer negative x), sonst ueber exp/ln */
double m_pow(double x, double n)
{
    long long ni = (long long)n;
    if ((double)ni == n && ni >= -50 && ni <= 50) {
        double r = 1;
        for (long long i = 0; i < (ni < 0 ? -ni : ni); i++) r *= x;
        return ni < 0 ? 1 / r : r;
    }
    if (x <= 0) return 0;
    return m_exp(n * m_ln(x));
}

static double reduce(double x)   /* auf -pi..pi bringen */
{
    double z = x / (2 * M_PI_);
    long long k = (long long)(z + (z < 0 ? -0.5 : 0.5));
    return x - (double)k * 2 * M_PI_;
}
double m_sin(double x)
{
    x = reduce(x);
    double t = x, s = x;
    for (int i = 1; i < 20; i++) { t *= -x * x / ((2 * i) * (2 * i + 1)); s += t; }
    return s;
}
double m_cos(double x)
{
    x = reduce(x);
    double t = 1, s = 1;
    for (int i = 1; i < 20; i++) { t *= -x * x / ((2 * i - 1) * (2 * i)); s += t; }
    return s;
}

/* ------------------------------------------------------------------ */
/* Zahlen mit 5 gueltigen Stellen                                      */
/* ------------------------------------------------------------------ */
static void utoa_ll(unsigned long long v, char *b)
{
    char t[24];
    int k = 0;
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    int p = 0;
    while (k) b[p++] = t[--k];
    b[p] = 0;
}

void gfmt(double v, char *buf, int mode)
{
    char t[40];
    double av = m_abs(v);
    int neg = v < 0;
    if (av < 1e-12) { strcpy(t, "0"); neg = 0; }
    else {
        int e = 0;
        double m = av;
        while (m >= 10) { m /= 10; e++; }
        while (m < 1) { m *= 10; e--; }
        if (e >= -4 && e <= 9) {
            int dec = 4 - e;
            if (dec < 0) dec = 0;
            double sc = 1;
            for (int i = 0; i < dec; i++) sc *= 10;
            unsigned long long w = (unsigned long long)(av * sc + 0.5);
            unsigned long long ip = w, fp = 0;
            unsigned long long d = 1;
            for (int i = 0; i < dec; i++) d *= 10;
            ip = w / d; fp = w % d;
            utoa_ll(ip, t);
            if (dec > 0 && fp > 0) {
                char f[24];
                int p = 0;
                for (int i = dec - 1; i >= 0; i--) { f[i] = (char)('0' + fp % 10); fp /= 10; }
                p = dec;
                while (p > 0 && f[p - 1] == '0') p--;
                f[p] = 0;
                strcat(t, ".");
                strcat(t, f);
            }
            if (w == 0) neg = 0;
        } else {
            /* wissenschaftlich: 1.2345E-7 */
            unsigned long long w = (unsigned long long)(m * 10000 + 0.5);
            if (w >= 100000) { w /= 10; e++; }
            char d[24], f[8];
            utoa_ll(w, d);              /* 5 Ziffern */
            t[0] = d[0]; t[1] = 0;
            strcpy(f, d + 1);
            int p = (int)strlen(f);
            while (p > 0 && f[p - 1] == '0') p--;
            f[p] = 0;
            if (p) { strcat(t, "."); strcat(t, f); }
            strcat(t, "E");
            char es[12];
            if (e < 0) { strcat(t, "-"); utoa_ll((unsigned long long)(-e), es); }
            else utoa_ll((unsigned long long)e, es);
            strcat(t, es);
        }
    }
    buf[0] = 0;
    if (mode == 1 && neg) { strcpy(buf, "(-"); strcat(buf, t); strcat(buf, ")"); }
    else if (mode == 2) { strcpy(buf, neg ? "-" : "+"); strcat(buf, t); }
    else { strcpy(buf, neg ? "-" : ""); strcat(buf, t); }
}

/* ------------------------------------------------------------------ */
/* Ausgabe-Helfer (wie in QUADFKT)                                     */
/* ------------------------------------------------------------------ */
static char SB[256];
static void sb0(void) { SB[0] = 0; }
static void sa(const char *s)
{
    size_t l = strlen(SB);
    if (l + 1 >= sizeof(SB)) return;
    strncat(SB, s, sizeof(SB) - l - 1);
}
static void sn(double v, int mode) { char t[48]; gfmt(v, t, mode); sa(t); }
static void si(int v) { char t[16]; if (v < 0) { sa("-"); v = -v; } utoa_ll((unsigned long long)v, t); sa(t); }

static void emit(out_t *o, int kind)
{
    const char *s = SB;
    size_t len = strlen(s);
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
static void prozent(double r) { sn(r, 0); sa(" = "); sn(r * 100, 0); sa(" %"); }

/* ------------------------------------------------------------------ */
/* 1) absolute und relative Messabweichung (Folie 4-6)                  */
/* ------------------------------------------------------------------ */
int mt_abweichung(out_t *o, double x, double xr)
{
    if (xr == 0 || x == 0) { put(o, L_RESULT, "Messwert und richtiger Wert"); put(o, L_RESULT, "duerfen nicht 0 sein."); return 1; }
    double e = x - xr;
    put(o, L_HEAD, "Absolute Messabweichung");
    put(o, L_INFO, "e_abs = x - xR   (Messwert - richtiger Wert)");
    sb0(); sa("e_abs = "); sn(x, 0); sa(" - "); sn(xr, 1); emit(o, L_TEXT);
    sb0(); sa("e_abs = "); sn(e, 0); emit(o, L_RESULT);
    put(o, L_INFO, e > 0 ? "positiv: Messwert ist zu gross" : (e < 0 ? "negativ: Messwert ist zu klein" : "keine Abweichung"));

    put(o, L_HEAD, "Relative Messabweichung");
    put(o, L_INFO, "bezogen auf den richtigen Wert:");
    put(o, L_FORMULA, "e_rel = " FR_AUF "e_abs" FR_STRICH "xR" FR_ZU);
    sb0(); sa("e_rel = "); sn(e, 0); sa(" / "); sn(xr, 1); emit(o, L_TEXT);
    sb0(); sa("e_rel = "); prozent(e / xr); emit(o, L_RESULT);
    put(o, L_INFO, "bezogen auf den Messwert (Schaetzwert):");
    put(o, L_FORMULA, "e_rel = " FR_AUF "e_abs" FR_STRICH "x" FR_ZU);
    sb0(); sa("e_rel = "); sn(e, 0); sa(" / "); sn(x, 1); emit(o, L_TEXT);
    sb0(); sa("e_rel = "); prozent(e / x); emit(o, L_RESULT);

    put(o, L_HEAD, "Korrektur (bekannte syst. Abw.)");
    put(o, L_INFO, "x_korr = x - e_abs");
    sb0(); sa("x_korr = "); sn(x, 0); sa(" - "); sn(e, 1); sa(" = "); sn(xr, 0); emit(o, L_TEXT);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 2) Messreihe: Mittelwert, s, Vertrauensbereich, Histogramm          */
/* ------------------------------------------------------------------ */
/* t-Tabelle von Folie 22. Zeile "unendlich" mit n = 0 (1/n = 0). */
static const int TN[9] = { 2, 3, 4, 5, 6, 10, 20, 50, 0 };
static const double TT[VN_ANZAHL][9] = {
    { 1.84, 1.32, 1.20, 1.15, 1.11, 1.06, 1.03, 1.01, 1.00 },
    { 12.7, 4.30, 3.18, 2.78, 2.57, 2.26, 2.09, 2.01, 1.96 },
    { 63.7, 9.93, 5.84, 4.6, 4.03, 3.25, 2.86, 2.68, 2.58 },
    { 235.8, 19.21, 9.22, 6.62, 5.51, 4.09, 3.45, 3.16, 3.00 },
};

double t_wert(int n, int vn, int *tab)
{
    if (vn < 0 || vn >= VN_ANZAHL) vn = VN_95;
    *tab = 0;
    if (n < 2) n = 2;
    for (int i = 0; i < 8; i++)
        if (TN[i] == n) { *tab = 1; return TT[vn][i]; }
    /* zwischen zwei Tabellenzeilen: linear in 1/n (fuer grosse n gegen den Wert "unendlich") */
    for (int i = 0; i < 8; i++) {
        double a = 1.0 / TN[i], b = TN[i + 1] ? 1.0 / TN[i + 1] : 0, z = 1.0 / n;
        if (z < a && z > b) return TT[vn][i] + (TT[vn][i + 1] - TT[vn][i]) * (a - z) / (a - b);
    }
    return TT[vn][8];
}

/* Baustein: Vertrauensbereich x_quer +- t/sqrt(n)*s (Folie 22) */
static void vertrauen_schritte(out_t *o, double xq, double s, int n, int vn)
{
    int tab;
    double t = t_wert(n, vn, &tab);
    sb0(); sa("Vertrauensbereich ("); sa(VN_NAME[vn]); sa(")"); emit(o, L_HEAD);
    put(o, L_FORMULA, "u = " FR_AUF "t" FR_STRICH "sqrt(n)" FR_ZU " * s   (Messunsicherheit)");
    sb0(); sa("t (n="); si(n); sa(", "); sa(VN_NAME[vn]); sa(") = "); sn(t, 0); emit(o, L_TEXT);
    if (!tab) put(o, L_INFO, "(n nicht in der Tabelle: zwischen den Zeilen interpoliert)");
    double u = t / m_sqrt(n) * s;
    sb0(); sa("u = "); sn(t, 0); sa(" / sqrt("); si(n); sa(") * "); sn(s, 0); emit(o, L_TEXT);
    sb0(); sa("u = "); sn(u, 0); emit(o, L_RESULT);
    sb0(); sa("Ergebnis: "); sn(xq, 0); sa(" +- "); sn(u, 0); emit(o, L_RESULT);
    sb0(); sa("Bereich: "); sn(xq - u, 0); sa(" ... "); sn(xq + u, 0); emit(o, L_TEXT);
    sb0(); sa("Erwartungswert liegt mit "); sa(VN_NAME[vn]); sa(" darin,"); emit(o, L_INFO);
    sb0(); sa("alpha = "); sa(vn == VN_683 ? "31.7 %" : vn == VN_95 ? "5 %" : vn == VN_99 ? "1 %" : "0.27 %");
    sa(" Ueberschreitungswahrscheinlichkeit"); emit(o, L_INFO);
}

/* Baustein: Bereiche der Einzelwerte bei Normalverteilung (Folie 20) */
static void streuung_schritte(out_t *o, double xq, double s)
{
    put(o, L_HEAD, "Streuung der Einzelwerte");
    put(o, L_INFO, "Normalverteilung, mit s statt sigma:");
    static const double K[4] = { 1, 1.96, 2.58, 3 };
    static const char *P[4] = { "68.3 % in x_quer+-s:    ", "95 % in x_quer+-1.96s:  ",
                                "99 % in x_quer+-2.58s:  ", "99.7 % in x_quer+-3s:   " };
    for (int i = 0; i < 4; i++) {
        sb0(); sa(P[i]); sn(xq - K[i] * s, 0); sa(" ... "); sn(xq + K[i] * s, 0); emit(o, L_TEXT);
    }
}

/* Baustein: Histogramm nach Folie 14 (K = 5 lg n + 1, gleich breite Klassen) */
static int histo_folie14(out_t *o, const double *v, int n, double xq, double s, hist_t *h)
{
    double mn = v[0], mx = v[0];
    for (int i = 0; i < n; i++) { if (v[i] < mn) mn = v[i]; if (v[i] > mx) mx = v[i]; }
    put(o, L_HEAD, "Histogramm: Klasseneinteilung");
    if (mx == mn) { put(o, L_TEXT, "alle Werte gleich - keine Klassen"); return 0; }
    put(o, L_INFO, "Klassenanzahl K = 5*lg(n) + 1");
    double kf = 5 * m_log10(n) + 1;
    int k = (int)(kf + 0.5);
    if (k < 2) k = 2;
    if (k > MAXKLASSEN) k = MAXKLASSEN;
    sb0(); sa("K = 5*lg("); si(n); sa(") + 1 = "); sn(kf, 0); sa("  -> K = "); si(k); emit(o, L_RESULT);
    put(o, L_FORMULA, "Klassenbreite b = " FR_AUF "x_max - x_min" FR_STRICH "K - 1" FR_ZU);
    double b = (mx - mn) / (k - 1);
    sb0(); sa("b = ("); sn(mx, 0); sa(" - "); sn(mn, 1); sa(") / "); si(k - 1); sa(" = "); sn(b, 0); emit(o, L_RESULT);
    put(o, L_INFO, "Tipp Folie 14: Start bei x_min - b/2,");
    put(o, L_INFO, "dann liegen x_min, x_max nicht auf Raendern");
    double start = mn - b / 2;
    sb0(); sa("Start = "); sn(mn, 0); sa(" - "); sn(b / 2, 1); sa(" = "); sn(start, 0); emit(o, L_TEXT);
    int cnt[MAXKLASSEN] = { 0 };
    for (int i = 0; i < n; i++) {
        int c = (int)((v[i] - start) / b);
        if (c < 0) c = 0;
        if (c > k - 1) c = k - 1;
        cnt[c]++;
    }
    put(o, L_HEAD, "Haeufigkeitsdichte je Klasse");
    put(o, L_INFO, "h_abs = nk / b     h_rel = nk / (n * b)");
    for (int c = 0; c < k; c++) {
        double lo = start + c * b, hi = start + (c + 1) * b;
        sb0(); sa("Klasse "); si(c + 1); sa(": "); sn(lo, 0); sa(" bis "); sn(hi, 0); emit(o, L_TEXT);
        sb0(); sa("   nk="); si(cnt[c]); sa("  h_abs="); sn(cnt[c] / b, 0); sa("  h_rel="); sn(cnt[c] / (n * b), 0);
        emit(o, L_TEXT);
        if (h) { h->lo[c] = lo; h->hi[c] = hi; h->cnt[c] = cnt[c]; h->habs[c] = cnt[c] / b; h->hrel[c] = cnt[c] / (n * b); }
    }
    put(o, L_INFO, "Kontrolle: Summe h_rel * b = 1");
    if (h) { h->k = k; h->n = n; h->normal = s > 0; h->mu = xq; h->s = s; }
    put(o, L_INFO, "F1: Histogramm als Grafik");
    return 0;
}

/* Erwartungswert mu, Varianz und Standardabweichung (Folie 17 und 18):
 * Grundgesamtheit (durch N) und Stichprobe (durch n-1), jeweils mit allen Schritten. */
int mt_statistik(out_t *o, const double *v, int n)
{
    if (n < 2) { put(o, L_RESULT, "Mindestens 2 Messwerte noetig."); return 1; }
    if (n > MAXWERTE) n = MAXWERTE;
    double sum = 0, mn = v[0], mx = v[0];
    for (int i = 0; i < n; i++) { sum += v[i]; if (v[i] < mn) mn = v[i]; if (v[i] > mx) mx = v[i]; }
    double m = sum / n;

    put(o, L_HEAD, "Mittelwert");
    put(o, L_FORMULA, "mu = x_quer = " FR_AUF "x1 + x2 + ... + xn" FR_STRICH "n" FR_ZU);
    sb0(); sa("Summe = ");
    for (int i = 0; i < n && i < 6; i++) { if (i) sa("+"); sn(v[i], 1); }
    if (n > 6) sa("+...");
    emit(o, L_TEXT);
    sb0(); sa("Summe = "); sn(sum, 0); emit(o, L_TEXT);
    sb0(); sa("mu = "); sn(sum, 0); sa(" / "); si(n); sa(" = "); sn(m, 0); emit(o, L_RESULT);
    put(o, L_INFO, "(Formel gleich: mu bei allen Werten,");
    put(o, L_INFO, " x_quer = Schaetzung aus der Stichprobe)");

    put(o, L_HEAD, "Abweichungsquadrate (xi - mu)^2");
    double q = 0;
    for (int i = 0; i < n; i++) {
        double d = v[i] - m;
        q += d * d;
        sb0(); sa("("); sn(v[i], 0); sa(" - "); sn(m, 1); sa(")^2 = "); sn(d, 1); sa("^2 = "); sn(d * d, 0);
        emit(o, L_TEXT);
    }
    sb0(); sa("Summe Q = "); sn(q, 0); emit(o, L_RESULT);

    double var_n = q / n, sig = m_sqrt(var_n);
    put(o, L_HEAD, "Grundgesamtheit: sigma (durch N)");
    put(o, L_FORMULA, "sigma^2 = " FR_AUF "Q" FR_STRICH "N" FR_ZU "   (Folie 17)");
    sb0(); sa("sigma^2 = "); sn(q, 0); sa(" / "); si(n); sa(" = "); sn(var_n, 0); emit(o, L_RESULT);
    sb0(); sa("sigma = sqrt("); sn(var_n, 0); sa(") = "); sn(sig, 0); emit(o, L_RESULT);

    double var_s = q / (n - 1), s = m_sqrt(var_s);
    put(o, L_HEAD, "Stichprobe: s (durch n-1)");
    put(o, L_FORMULA, "s^2 = " FR_AUF "Q" FR_STRICH "n - 1" FR_ZU "   (Folie 18)");
    sb0(); sa("s^2 = "); sn(q, 0); sa(" / "); si(n - 1); sa(" = "); sn(var_s, 0); emit(o, L_RESULT);
    sb0(); sa("s = sqrt("); sn(var_s, 0); sa(") = "); sn(s, 0); emit(o, L_RESULT);
    put(o, L_INFO, "Messreihe = Stichprobe -> meist s nehmen");

    put(o, L_HEAD, "Weitere Kennwerte");
    sb0(); sa("Standardabw. des Mittelwerts s/sqrt(n) = "); sn(s / m_sqrt(n), 0); emit(o, L_TEXT);
    if (m != 0) { sb0(); sa("rel. Standardabw. s/x_quer = "); prozent(m_abs(s / m)); emit(o, L_TEXT); }
    sb0(); sa("x_min = "); sn(mn, 0); sa("   x_max = "); sn(mx, 0); emit(o, L_TEXT);
    sb0(); sa("Spannweite x_max - x_min = "); sn(mx - mn, 0); emit(o, L_TEXT);
    put(o, L_INFO, "Vertrauensbereich und Histogramm: Menue Statistik");
    return 0;
}

int mt_messreihe(out_t *o, const double *v, int n, int vn, hist_t *h)
{
    if (h) h->k = 0;
    if (n < 2) { put(o, L_RESULT, "Mindestens 2 Messwerte noetig."); return 1; }
    if (n > MAXWERTE) n = MAXWERTE;
    double sum = 0, mn = v[0], mx = v[0];
    for (int i = 0; i < n; i++) { sum += v[i]; if (v[i] < mn) mn = v[i]; if (v[i] > mx) mx = v[i]; }
    double xq = sum / n;

    put(o, L_HEAD, "Mittelwert (geschaetzter Erwartungswert)");
    put(o, L_INFO, "x_quer = (x1 + x2 + ... + xn) / n");
    sb0(); sa("Summe = ");
    for (int i = 0; i < n && i < 6; i++) { if (i) sa("+"); sn(v[i], 1); }
    if (n > 6) sa("+...");
    emit(o, L_TEXT);
    sb0(); sa("Summe = "); sn(sum, 0); emit(o, L_TEXT);
    sb0(); sa("x_quer = "); sn(sum, 0); sa(" / "); si(n); sa(" = "); sn(xq, 0); emit(o, L_RESULT);

    put(o, L_HEAD, "Empirische Standardabweichung s");
    put(o, L_FORMULA, "s^2 = " FR_AUF "Summe (xi - x_quer)^2" FR_STRICH "n - 1" FR_ZU);
    double q = 0;
    for (int i = 0; i < n; i++) {
        double d = v[i] - xq;
        q += d * d;
        sb0(); sa("("); sn(v[i], 0); sa(" - "); sn(xq, 1); sa(")^2 = "); sn(d * d, 0); emit(o, L_TEXT);
    }
    sb0(); sa("Summe = "); sn(q, 0); emit(o, L_TEXT);
    double s2 = q / (n - 1), s = m_sqrt(s2);
    sb0(); sa("s^2 = "); sn(q, 0); sa(" / "); si(n - 1); sa(" = "); sn(s2, 0); emit(o, L_RESULT);
    sb0(); sa("s = sqrt("); sn(s2, 0); sa(") = "); sn(s, 0); emit(o, L_RESULT);
    put(o, L_INFO, "zum Vergleich Grundgesamtheit (durch N):");
    sb0(); sa("sigma = sqrt("); sn(q, 0); sa(" / "); si(n); sa(") = "); sn(m_sqrt(q / n), 0); emit(o, L_TEXT);

    vertrauen_schritte(o, xq, s, n, vn);
    streuung_schritte(o, xq, s);
    return histo_folie14(o, v, n, xq, s, h);
}

/* ------------------------------------------------------------------ */
/* 3) Fortpflanzung von Messabweichungen (Folie 11, 25, 26)            */
/* ------------------------------------------------------------------ */
int mt_fortpflanzung(out_t *o, int op, double x1, double d1, double x2, double d2, double nexp)
{
    double u1 = m_abs(d1), u2 = m_abs(d2);
    double y = 0, dy = 0, wc = 0, ga = 0;   /* Ergebnis, syst. Abw., Worst Case, Gauss (absolut) */
    int relativ = (op == OP_PROD || op == OP_QUOT || op == OP_POT);

    if (relativ && (x1 == 0 || (op != OP_POT && x2 == 0))) {
        put(o, L_RESULT, "Messwerte duerfen hier nicht 0 sein.");
        return 1;
    }
    if (op == OP_POT && x1 < 0 && (double)(long long)nexp != nexp) {
        put(o, L_RESULT, "Negative Basis nur mit ganzem n.");
        return 1;
    }

    put(o, L_HEAD, "Messergebnis");
    sb0();
    switch (op) {
    case OP_SUMME: y = x1 + x2; sa("y = x1 + x2 = "); sn(x1, 0); sa(" + "); sn(x2, 1); break;
    case OP_DIFF:  y = x1 - x2; sa("y = x1 - x2 = "); sn(x1, 0); sa(" - "); sn(x2, 1); break;
    case OP_PROD:  y = x1 * x2; sa("y = x1 * x2 = "); sn(x1, 0); sa(" * "); sn(x2, 1); break;
    case OP_QUOT:  y = x1 / x2; sa("y = x1 / x2 = "); sn(x1, 0); sa(" / "); sn(x2, 1); break;
    case OP_POT:   y = m_pow(x1, nexp); sa("y = x^n = "); sn(x1, 1); sa("^"); sn(nexp, 1); break;
    case OP_SIN:   y = m_sin(x1 * M_PI_ / 180); sa("y = sin("); sn(x1, 0); sa(" Grad)"); break;
    case OP_COS:   y = m_cos(x1 * M_PI_ / 180); sa("y = cos("); sn(x1, 0); sa(" Grad)"); break;
    default: return 1;
    }
    emit(o, L_TEXT);
    sb0(); sa("y = "); sn(y, 0); emit(o, L_RESULT);

    /* ---- systematische Abweichung (mit Vorzeichen) ---- */
    put(o, L_HEAD, "Systematisch (mit Vorzeichen)");
    if (op == OP_SUMME || op == OP_DIFF) {
        dy = op == OP_SUMME ? d1 + d2 : d1 - d2;
        put(o, L_INFO, op == OP_SUMME ? "dy = dx1 + dx2" : "dy = dx1 - dx2");
        sb0(); sa("dy = "); sn(d1, 0); sa(op == OP_SUMME ? " + " : " - "); sn(d2, 1); sa(" = "); sn(dy, 0); emit(o, L_RESULT);
        if (y != 0) { sb0(); sa("dy/y = "); prozent(dy / y); emit(o, L_TEXT); }
    } else if (op == OP_PROD || op == OP_QUOT) {
        double r = op == OP_PROD ? d1 / x1 + d2 / x2 : d1 / x1 - d2 / x2;
        put(o, L_INFO, op == OP_PROD ? "dy/y = dx1/x1 + dx2/x2" : "dy/y = dx1/x1 - dx2/x2");
        sb0(); sa("dy/y = "); sn(d1, 1); sa("/"); sn(x1, 1); sa(op == OP_PROD ? " + " : " - "); sn(d2, 1); sa("/"); sn(x2, 1); emit(o, L_TEXT);
        sb0(); sa("dy/y = "); prozent(r); emit(o, L_RESULT);
        dy = r * y;
        sb0(); sa("dy = dy/y * y = "); sn(dy, 0); emit(o, L_RESULT);
    } else if (op == OP_POT) {
        double r = nexp * d1 / x1;
        put(o, L_INFO, "dy/y = n * dx/x");
        sb0(); sa("dy/y = "); sn(nexp, 0); sa(" * "); sn(d1, 1); sa("/"); sn(x1, 1); emit(o, L_TEXT);
        sb0(); sa("dy/y = "); prozent(r); emit(o, L_RESULT);
        dy = r * y;
        sb0(); sa("dy = dy/y * y = "); sn(dy, 0); emit(o, L_RESULT);
    } else {
        double dr = d1 * M_PI_ / 180, xr = x1 * M_PI_ / 180;
        put(o, L_INFO, "dx ins Bogenmass: dx * pi/180");
        sb0(); sa("dx = "); sn(d1, 0); sa(" Grad = "); sn(dr, 0); sa(" rad"); emit(o, L_TEXT);
        if (op == OP_SIN) {
            dy = dr * m_cos(xr);
            put(o, L_INFO, "dy = dx * cos(x)");
            sb0(); sa("dy = "); sn(dr, 0); sa(" * "); sn(m_cos(xr), 1); sa(" = "); sn(dy, 0); emit(o, L_RESULT);
        } else {
            dy = -dr * m_sin(xr);
            put(o, L_INFO, "dy = -dx * sin(x)");
            sb0(); sa("dy = -"); sn(dr, 1); sa(" * "); sn(m_sin(xr), 1); sa(" = "); sn(dy, 0); emit(o, L_RESULT);
        }
    }
    put(o, L_INFO, "Vorzeichen beachten: kann sich kompensieren!");

    /* ---- zufaellig: Worst Case und Gauss ---- */
    put(o, L_HEAD, "Zufaellig: Worst Case");
    if (op == OP_SUMME || op == OP_DIFF) {
        wc = u1 + u2;
        put(o, L_INFO, "uy = ux1 + ux2");
        sb0(); sa("uy = "); sn(u1, 0); sa(" + "); sn(u2, 0); sa(" = "); sn(wc, 0); emit(o, L_RESULT);
    } else if (op == OP_PROD || op == OP_QUOT) {
        double r = u1 / m_abs(x1) + u2 / m_abs(x2);
        put(o, L_INFO, "uy/y = ux1/x1 + ux2/x2   (Betraege)");
        sb0(); sa("uy/y = "); sn(u1, 0); sa("/"); sn(m_abs(x1), 0); sa(" + "); sn(u2, 0); sa("/"); sn(m_abs(x2), 0); emit(o, L_TEXT);
        sb0(); sa("uy/y = "); prozent(r); emit(o, L_RESULT);
        wc = r * m_abs(y);
        sb0(); sa("uy = "); sn(wc, 0); emit(o, L_RESULT);
    } else if (op == OP_POT) {
        double r = m_abs(nexp) * u1 / m_abs(x1);
        put(o, L_INFO, "uy/y = n * ux/x");
        sb0(); sa("uy/y = "); prozent(r); emit(o, L_RESULT);
        wc = r * m_abs(y);
        sb0(); sa("uy = "); sn(wc, 0); emit(o, L_RESULT);
    } else {
        double ur = u1 * M_PI_ / 180, xr = x1 * M_PI_ / 180;
        double f = op == OP_SIN ? m_abs(m_cos(xr)) : m_abs(m_sin(xr));
        wc = ur * f;
        put(o, L_INFO, op == OP_SIN ? "uy = ux * |cos(x)|" : "uy = ux * |sin(x)|");
        sb0(); sa("uy = "); sn(ur, 0); sa(" * "); sn(f, 0); sa(" = "); sn(wc, 0); emit(o, L_RESULT);
    }

    put(o, L_HEAD, "Zufaellig: Gauss (wahrscheinlich)");
    if (op == OP_SUMME || op == OP_DIFF) {
        ga = m_sqrt(u1 * u1 + u2 * u2);
        put(o, L_INFO, "uy = sqrt(ux1^2 + ux2^2)");
        sb0(); sa("uy = sqrt("); sn(u1, 0); sa("^2 + "); sn(u2, 0); sa("^2) = "); sn(ga, 0); emit(o, L_RESULT);
    } else if (op == OP_PROD || op == OP_QUOT) {
        double a = u1 / x1, b = u2 / x2, r = m_sqrt(a * a + b * b);
        put(o, L_INFO, "uy/y = sqrt((ux1/x1)^2 + (ux2/x2)^2)");
        sb0(); sa("uy/y = sqrt("); sn(a, 1); sa("^2 + "); sn(b, 1); sa("^2)"); emit(o, L_TEXT);
        sb0(); sa("uy/y = "); prozent(r); emit(o, L_RESULT);
        ga = r * m_abs(y);
        sb0(); sa("uy = "); sn(ga, 0); emit(o, L_RESULT);
    } else {
        ga = wc;
        put(o, L_INFO, "nur eine Messgroesse: gleich wie Worst Case");
        sb0(); sa("uy = "); sn(ga, 0); emit(o, L_RESULT);
    }

    put(o, L_HEAD, "Ergebnis");
    sb0(); sa("syst.:  y + dy = "); sn(y + dy, 0); emit(o, L_TEXT);
    sb0(); sa("Worst Case: y = "); sn(y, 0); sa(" +- "); sn(wc, 0); emit(o, L_RESULT);
    sb0(); sa("Gauss:      y = "); sn(y, 0); sa(" +- "); sn(ga, 0); emit(o, L_RESULT);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 4) Genauigkeitsklasse (Folie 29, 31)                                */
/* ------------------------------------------------------------------ */
int mt_klasse(out_t *o, double kl, double xo, double xu, double xm)
{
    double xe = m_abs(xo) + m_abs(xu);
    if (kl <= 0 || xe <= 0) { put(o, L_RESULT, "Klasse und Endwert muessen > 0 sein."); return 1; }
    put(o, L_HEAD, "Bezugswert (Folie 31)");
    if (xu == 0) {
        put(o, L_INFO, "Nullpunkt am Rand: Messbereichsendwert");
        sb0(); sa("x_E = "); sn(m_abs(xo), 0); emit(o, L_TEXT);
    } else {
        put(o, L_INFO, "Nullpunkt im Messbereich: Summe der Betraege");
        put(o, L_INFO, "beider Messbereichsendwerte");
        sb0(); sa("x_E = |"); sn(xo, 0); sa("| + |"); sn(xu, 0); sa("| = "); sn(xe, 0); emit(o, L_TEXT);
    }
    double g = kl / 100 * xe;
    put(o, L_HEAD, "Fehlergrenze G");
    sb0(); sa("Klasse "); sn(kl, 0); sa(": "); sa(kl <= 0.5 ? "Feinmessgeraet" : "Betriebsmessgeraet"); emit(o, L_INFO);
    put(o, L_INFO, "G = Klassenindex % von x_E");
    sb0(); sa("G = "); sn(kl, 0); sa("/100 * "); sn(xe, 0); emit(o, L_TEXT);
    sb0(); sa("G = "); sn(g, 0); emit(o, L_RESULT);
    if (xm != 0) {
        put(o, L_HEAD, "Bezogen auf den Messwert");
        put(o, L_INFO, "e_rel,max = G / x_m");
        sb0(); sa("e_rel = "); sn(g, 0); sa(" / "); sn(m_abs(xm), 0); sa(" = "); prozent(m_abs(g / xm)); emit(o, L_RESULT);
        put(o, L_INFO, "wahrer Wert: x_m - G < x_w < x_m + G");
        sb0(); sn(xm - g, 0); sa(" < x_w < "); sn(xm + g, 0); emit(o, L_RESULT);
        if (m_abs(xm) < xe / 3) put(o, L_INFO, "Tipp: kleiner Ausschlag -> grosse rel. Abweichung");
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 5) Anzeigeumfang einer Digitalanzeige (Folie 30)                    */
/* ------------------------------------------------------------------ */
int mt_anzeige(out_t *o, int stellen, int bruch)
{
    if (stellen < 1 || stellen > 8 || bruch < 0 || bruch > 2) { put(o, L_RESULT, "Ungueltige Eingabe."); return 1; }
    unsigned long long p = 1;
    for (int i = 0; i < stellen; i++) p *= 10;
    unsigned long long mx = bruch == 0 ? p - 1 : (bruch == 1 ? 2 * p - 1 : 4 * p - 1);
    char t[24];
    put(o, L_HEAD, "Anzeigeumfang");
    sb0(); si(stellen); sa(bruch == 1 ? " 1/2" : (bruch == 2 ? " 3/4" : "")); sa(" Stellen"); emit(o, L_TEXT);
    if (bruch == 1) put(o, L_INFO, "1/2 Stelle: vorne nur 0 oder 1");
    if (bruch == 2) put(o, L_INFO, "3/4 Stelle: vorne nur 0 bis 3");
    sb0(); sa("groesste Anzeige: "); utoa_ll(mx, t); sa(t); emit(o, L_RESULT);
    sb0(); sa("Anzahl Schritte: "); utoa_ll(mx + 1, t); sa(t); emit(o, L_RESULT);
    put(o, L_INFO, "Aufloesung = kleinste anzeigbare Aenderung");
    put(o, L_INFO, "(1 Digit = letzte Stelle im Messbereich)");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 6) Formelsammlung zum Nachschlagen                                  */
/* ------------------------------------------------------------------ */
void mt_formeln(out_t *o)
{
    static const char *F[][2] = {
        { "H", "Messabweichung" },
        { "F", "e_abs = x - xR" },
        { "F", "e_rel = (x - xR)/xR  bzw.  (x - xR)/x" },
        { "I", "syst.: bekannt, korrigierbar, gleiches Vorzeichen" },
        { "I", "zufaellig: Streuung, nur per Messreihe erfassbar" },
        { "H", "Messreihe" },
        { "F", "mu = x_quer = Summe xi / n" },
        { "F", "sigma^2 = Summe (xi - mu)^2 / N   (alle Werte)" },
        { "F", "s^2 = Summe (xi - x_quer)^2 / (n-1)" },
        { "F", "u = " FR_AUF "t" FR_STRICH "sqrt(n)" FR_ZU " * s,  Ergebnis x_quer +- u" },
        { "I", "Technik meist alpha = 5 % (95 %)" },
        { "F", "K = 5 lg(n) + 1,  b = (xmax-xmin)/(K-1)" },
        { "F", "h_abs = nk/b,  h_rel = nk/(n*b)" },
        { "I", "Normalverteilung: 68.3 % in mu+-sigma" },
        { "I", "95 %: +-1.96s  99 %: +-2.58s  99.7 %: +-3s" },
        { "H", "Fortpflanzung systematisch" },
        { "F", "Summe/Diff: dy = dx1 +- dx2" },
        { "F", "Prod/Quot: dy/y = dx1/x1 +- dx2/x2" },
        { "F", "Potenz: dy/y = n*dx/x" },
        { "F", "sin: dy = dx*cos x,  cos: dy = -dx*sin x" },
        { "H", "Fortpflanzung zufaellig" },
        { "F", "Worst Case: uy = Summe |df/dxi| * uxi" },
        { "F", "Gauss: uy = sqrt(Summe (df/dxi)^2 * uxi^2)" },
        { "I", "Summe und Differenz:" },
        { "F", "  WC: uy = ux1+ux2   Gauss: sqrt(ux1^2+ux2^2)" },
        { "I", "Produkt und Quotient (relativ):" },
        { "F", "  WC: u1/x1+u2/x2   Gauss: sqrt((u1/x1)^2+(u2/x2)^2)" },
        { "H", "Messgeraete" },
        { "F", "Klasse: G = Klasse% * Messbereichsendwert" },
        { "F", "x_m - G < x_w < x_m + G" },
        { "I", "Feinmessgeraete 0.05..0.5, Betrieb 1..5" },
        { "I", "3 1/2 Stellen: max 1999,  3 3/4: max 3999" },
    };
    for (unsigned i = 0; i < sizeof F / sizeof F[0]; i++) {
        int k = F[i][0][0] == 'H' ? L_HEAD : (F[i][0][0] == 'F' ? L_FORMULA : L_INFO);
        put(o, k, F[i][1]);
    }
}

/* ------------------------------------------------------------------ */
/* 7) Vollstaendiges Messergebnis (Folie 7)                            */
/* ------------------------------------------------------------------ */
int mt_vollstaendig(out_t *o, double x, double esys, double u)
{
    double xk = x - esys, au = m_abs(u);
    put(o, L_HEAD, "Korrektur der bekannten syst. Abw.");
    put(o, L_INFO, "x_korr = x - e_sys,b   (Vorzeichen beachten)");
    sb0(); sa("x_korr = "); sn(x, 0); sa(" - "); sn(esys, 1); sa(" = "); sn(xk, 0); emit(o, L_RESULT);
    put(o, L_HEAD, "Vollstaendiges Messergebnis");
    put(o, L_INFO, "= korrigiertes Ergebnis +- Messunsicherheit");
    put(o, L_INFO, "(u: zufaellige + unbekannte syst. Abw.)");
    sb0(); sa("x = "); sn(xk, 0); sa(" +- "); sn(au, 0); emit(o, L_RESULT);
    sb0(); sa("Bereich: "); sn(xk - au, 0); sa(" ... "); sn(xk + au, 0); emit(o, L_TEXT);
    if (xk != 0) { sb0(); sa("rel. Unsicherheit u/x_korr = "); prozent(au / m_abs(xk)); emit(o, L_TEXT); }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 8) Vertrauensbereich direkt aus x_quer, s und n (Folie 22, 23)      */
/* ------------------------------------------------------------------ */
int mt_vertrauen(out_t *o, double xq, double s, int n, int vn)
{
    if (n < 2) { put(o, L_RESULT, "n muss mindestens 2 sein."); return 1; }
    if (s < 0) { put(o, L_RESULT, "s darf nicht negativ sein."); return 1; }
    put(o, L_HEAD, "Gegeben");
    sb0(); sa("x_quer = "); sn(xq, 0); sa("   s = "); sn(s, 0); sa("   n = "); si(n); emit(o, L_TEXT);
    vertrauen_schritte(o, xq, s, n, vn);
    return 0;
}

/* ------------------------------------------------------------------ */
/* 9) Histogramm aus Messwerten (Folie 14) und mit eigenen Klassen (15) */
/* ------------------------------------------------------------------ */
int mt_histogramm(out_t *o, const double *v, int n, hist_t *h)
{
    if (h) h->k = 0;
    if (n < 2) { put(o, L_RESULT, "Mindestens 2 Messwerte noetig."); return 1; }
    if (n > MAXWERTE) n = MAXWERTE;
    double sum = 0, q = 0;
    for (int i = 0; i < n; i++) sum += v[i];
    double xq = sum / n;
    for (int i = 0; i < n; i++) q += (v[i] - xq) * (v[i] - xq);
    double s = m_sqrt(q / (n - 1));
    put(o, L_HEAD, "Messreihe");
    sb0(); sa("n = "); si(n); sa("   x_quer = "); sn(xq, 0); sa("   s = "); sn(s, 0); emit(o, L_TEXT);
    return histo_folie14(o, v, n, xq, s, h);
}

int mt_klassen(out_t *o, int k, const double *lo, const double *hi, const double *cnt, hist_t *h)
{
    if (h) h->k = 0;
    if (k < 1 || k > MAXKLASSEN) { put(o, L_RESULT, "1 bis 12 Klassen moeglich."); return 1; }
    double n = 0;
    for (int i = 0; i < k; i++) {
        if (hi[i] <= lo[i]) { sb0(); sa("Klasse "); si(i + 1); sa(": obere Grenze muss groesser sein."); emit(o, L_RESULT); return 1; }
        if (cnt[i] < 0) { put(o, L_RESULT, "Anzahl darf nicht negativ sein."); return 1; }
        n += cnt[i];
    }
    if (n <= 0) { put(o, L_RESULT, "Insgesamt keine Werte."); return 1; }
    put(o, L_HEAD, "Haeufigkeitsdichte (Folie 14/15)");
    put(o, L_INFO, "b_k = obere - untere Grenze");
    put(o, L_INFO, "h_abs = n_k / b_k     h_rel = n_k / (n * b_k)");
    sb0(); sa("n = Summe n_k = "); sn(n, 0); emit(o, L_TEXT);
    for (int i = 0; i < k; i++) {
        double b = hi[i] - lo[i];
        sb0(); sa("Klasse "); si(i + 1); sa(": "); sn(lo[i], 0); sa(" bis "); sn(hi[i], 0); sa("  b="); sn(b, 0); emit(o, L_TEXT);
        sb0(); sa("   h_abs = "); sn(cnt[i], 0); sa("/"); sn(b, 0); sa(" = "); sn(cnt[i] / b, 0); emit(o, L_RESULT);
        sb0(); sa("   h_rel = "); sn(cnt[i], 0); sa("/("); sn(n, 0); sa("*"); sn(b, 0); sa(") = "); sn(cnt[i] / (n * b), 0);
        emit(o, L_TEXT);
        if (h) { h->lo[i] = lo[i]; h->hi[i] = hi[i]; h->cnt[i] = (int)(cnt[i] + 0.5); h->habs[i] = cnt[i] / b; h->hrel[i] = cnt[i] / (n * b); }
    }
    put(o, L_INFO, "Wichtig: Darstellung mit Haeufigkeitsdichte,");
    put(o, L_INFO, "nicht mit n_k (Flaeche h*b = n_k)!");
    put(o, L_INFO, "F1: Histogramm als Grafik");
    if (h) { h->k = k; h->n = (int)(n + 0.5); h->normal = 0; h->mu = 0; h->s = 0; }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 10) Normalverteilung (Folie 19, 20)                                  */
/* ------------------------------------------------------------------ */
static double dichte01(double z) { return m_exp(-0.5 * z * z) / m_sqrt(2 * M_PI_); }

/* Phi(z) = P(X <= z) der Standardnormalverteilung, Simpson-Regel von 0 bis |z| */
double m_phi(double z)
{
    double a = m_abs(z);
    if (a > 9) return z > 0 ? 1 : 0;
    int n = 600;
    double h = a / n, s = dichte01(0) + dichte01(a);
    for (int i = 1; i < n; i++) s += (i % 2 ? 4 : 2) * dichte01(i * h);
    double I = s * h / 3;
    return z >= 0 ? 0.5 + I : 0.5 - I;
}

double m_phi_inv(double p)
{
    if (p <= 0) return -9;
    if (p >= 1) return 9;
    double lo = -9, hi = 9;
    for (int i = 0; i < 80; i++) {
        double m = (lo + hi) / 2;
        if (m_phi(m) < p) lo = m; else hi = m;
    }
    return (lo + hi) / 2;
}

int mt_normal_p(out_t *o, double mu, double sig, double a, double b)
{
    if (sig <= 0) { put(o, L_RESULT, "sigma muss groesser als 0 sein."); return 1; }
    if (b <= a) { put(o, L_RESULT, "b muss groesser als a sein."); return 1; }
    double za = (a - mu) / sig, zb = (b - mu) / sig;
    put(o, L_HEAD, "Standardisieren");
    put(o, L_FORMULA, "z = " FR_AUF "x - mu" FR_STRICH "sigma" FR_ZU);
    sb0(); sa("za = ("); sn(a, 0); sa(" - "); sn(mu, 1); sa(") / "); sn(sig, 0); sa(" = "); sn(za, 0); emit(o, L_TEXT);
    sb0(); sa("zb = ("); sn(b, 0); sa(" - "); sn(mu, 1); sa(") / "); sn(sig, 0); sa(" = "); sn(zb, 0); emit(o, L_TEXT);
    put(o, L_HEAD, "Wahrscheinlichkeit");
    put(o, L_INFO, "P(a < x <= b) = Integral f(x) dx von a bis b");
    put(o, L_INFO, "             = Phi(zb) - Phi(za)");
    double pa = m_phi(za), pb = m_phi(zb);
    sb0(); sa("Phi(za) = "); sn(pa, 0); sa("   Phi(zb) = "); sn(pb, 0); emit(o, L_TEXT);
    sb0(); sa("P(a < x <= b) = "); prozent(pb - pa); emit(o, L_RESULT);
    sb0(); sa("P(x <= a) = "); prozent(pa); emit(o, L_TEXT);
    sb0(); sa("P(x > b)  = "); prozent(1 - pb); emit(o, L_TEXT);
    put(o, L_HEAD, "Dichtefunktion (Folie 20)");
    put(o, L_FORMULA, "f(x) = " FR_AUF "1" FR_STRICH "sqrt(2pi)*sigma" FR_ZU " * e^(-0.5(" FR_AUF "x-mu" FR_STRICH "sigma" FR_ZU ")^2)");
    sb0(); sa("f(a) = "); sn(dichte01(za) / sig, 0); sa("   f(b) = "); sn(dichte01(zb) / sig, 0); emit(o, L_TEXT);
    sb0(); sa("f(mu) = Maximum = "); sn(dichte01(0) / sig, 0); emit(o, L_TEXT);
    put(o, L_INFO, "Tipp: 'kleiner als b' mit a = -1E99");
    return 0;
}

int mt_normal_bereich(out_t *o, double mu, double sig, double p)
{
    if (sig <= 0) { put(o, L_RESULT, "sigma muss groesser als 0 sein."); return 1; }
    if (p <= 0 || p >= 100) { put(o, L_RESULT, "Wahrscheinlichkeit zwischen 0 und 100 %."); return 1; }
    double k = m_phi_inv(0.5 + p / 200);
    put(o, L_HEAD, "Bereich mu +- k*sigma");
    sb0(); sa("gesucht: "); sn(p, 0); sa(" % der Werte, symmetrisch"); emit(o, L_INFO);
    sb0(); sa("Phi(k) = 0.5 + "); sn(p, 0); sa("/200 = "); sn(0.5 + p / 200, 0); emit(o, L_TEXT);
    sb0(); sa("k = "); sn(k, 0); emit(o, L_RESULT);
    sb0(); sa("Bereich: "); sn(mu - k * sig, 0); sa(" ... "); sn(mu + k * sig, 0); emit(o, L_RESULT);
    put(o, L_INFO, "Folie 20: 68.3 % -> 1, 95 % -> 1.96,");
    put(o, L_INFO, "99 % -> 2.58, 99.7 % -> 3");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 11) Fehlergrenze G, auch unsymmetrisch (Folie 29)                    */
/* ------------------------------------------------------------------ */
int mt_grenze(out_t *o, double xm, double gu, double go)
{
    gu = m_abs(gu); go = m_abs(go);
    put(o, L_HEAD, "Fehlergrenze (max. permissible error)");
    put(o, L_INFO, "G = |e|max = |x - x_w|max");
    if (gu == go) {
        sb0(); sa("symmetrisch: G = "); sn(gu, 0); emit(o, L_TEXT);
        put(o, L_INFO, "x_m - G < x_w < x_m + G");
    } else {
        sb0(); sa("unsymmetrisch: G_U = "); sn(gu, 0); sa("   G_O = "); sn(go, 0); emit(o, L_TEXT);
        put(o, L_INFO, "x_m - G_U < x_w < x_m + G_O");
    }
    sb0(); sn(xm - gu, 0); sa(" < x_w < "); sn(xm + go, 0); emit(o, L_RESULT);
    if (xm != 0) {
        sb0(); sa("relativ: -"); sn(gu / m_abs(xm) * 100, 0); sa(" % / +"); sn(go / m_abs(xm) * 100, 0); sa(" %"); emit(o, L_TEXT);
    }
    put(o, L_INFO, "IEC 359: Betriebsmessabweichung mit 95 %");
    put(o, L_INFO, "Wahrscheinlichkeit innerhalb der Grenzen");
    return 0;
}

/* ------------------------------------------------------------------ */
/* 12) Formel-Leser fuer y = f(x1..x4) (Winkel in Grad)                */
/* ------------------------------------------------------------------ */
static const char *FP;
static const double *FX;
static int FERR;

static void fskip(void) { while (*FP == ' ') FP++; }
static int isdig(char c) { return c >= '0' && c <= '9'; }
static double f_add(void);
static double f_unary(void);
static int f_starts(void)
{
    fskip();
    char c = *FP;
    return isdig(c) || c == '.' || c == '(' || (c >= 'a' && c <= 'z');
}
static int f_name(const char *nm)
{
    size_t l = strlen(nm);
    if (strncmp(FP, nm, l) == 0) { FP += l; return 1; }
    return 0;
}
static double f_klammer_zu(double v)
{
    fskip();
    if (*FP == ')') FP++;          /* fehlende Klammer am Ende wird toleriert */
    else if (*FP) FERR = 1;
    return v;
}

static double f_prim(void)
{
    fskip();
    char c = *FP;
    if (isdig(c) || c == '.') {
        double v = 0, sc = 1;
        int seen = 0, dot = 0;
        while (isdig(*FP) || *FP == '.') {
            if (*FP == '.') { if (dot) { FERR = 1; return 0; } dot = 1; }
            else { v = v * 10 + (*FP - '0'); if (dot) sc *= 10; seen = 1; }
            FP++;
        }
        if (!seen) { FERR = 1; return 0; }
        v /= sc;
        if (*FP == 'E') {                         /* 1.5E-3 */
            FP++;
            int neg = 0, e = 0, ed = 0;
            if (*FP == '-') { neg = 1; FP++; } else if (*FP == '+') FP++;
            while (isdig(*FP)) { e = e * 10 + (*FP - '0'); FP++; ed = 1; if (e > 400) e = 400; }
            if (!ed) { FERR = 1; return 0; }
            for (int i = 0; i < e; i++) v = neg ? v / 10 : v * 10;
        }
        return v;
    }
    if (c == 'x') {
        FP++;
        if (*FP >= '1' && *FP <= '4') {
            int k = *FP - '1';
            FP++;
            if (!FX) { FERR = 3; return 0; }
            return FX[k];
        }
        FERR = 1;
        return 0;
    }
    if (c == '(') { FP++; return f_klammer_zu(f_add()); }
    static const char *FN[] = { "sqrt(", "sin(", "cos(", "tan(", "ln(", "log(", "exp(", "abs(" };
    for (int i = 0; i < 8; i++) {
        if (!f_name(FN[i])) continue;
        double a = f_klammer_zu(f_add());
        double r = a * M_PI_ / 180;
        switch (i) {
        case 0: if (a < 0) FERR = 2; return m_sqrt(a);
        case 1: return m_sin(r);
        case 2: return m_cos(r);
        case 3: if (m_abs(m_cos(r)) < 1e-12) { FERR = 2; return 0; } return m_sin(r) / m_cos(r);
        case 4: if (a <= 0) { FERR = 2; return 0; } return m_ln(a);
        case 5: if (a <= 0) { FERR = 2; return 0; } return m_log10(a);
        case 6: return m_exp(a);
        default: return m_abs(a);
        }
    }
    if (f_name("pi")) return M_PI_;
    FERR = 1;
    return 0;
}

static double f_pow(void)
{
    double b = f_prim();
    fskip();
    if (*FP == '^') {
        FP++;
        double e = f_unary();
        if (b < 0 && (double)(long long)e != e) { FERR = 2; return 0; }
        if (b == 0 && e < 0) { FERR = 2; return 0; }
        return m_pow(b, e);
    }
    return b;
}
static double f_imp(void)
{
    double v = f_pow();
    while (!FERR && f_starts()) v *= f_pow();
    return v;
}
static double f_unary(void)
{
    fskip();
    if (*FP == '-') { FP++; return -f_unary(); }
    if (*FP == '+') { FP++; return f_unary(); }
    return f_imp();
}
static double f_mul(void)
{
    double v = f_unary();
    for (;;) {
        fskip();
        if (*FP == '*') { FP++; v *= f_unary(); }
        else if (*FP == '/') {
            FP++;
            double d = f_unary();
            if (d == 0) { FERR = 2; return 0; }
            v /= d;
        } else return v;
    }
}
static double f_add(void)
{
    double v = f_mul();
    for (;;) {
        fskip();
        if (*FP == '+') { FP++; v += f_mul(); }
        else if (*FP == '-') { FP++; v -= f_mul(); }
        else return v;
    }
}

int m_eval(const char *s, const double *x, double *res)
{
    FP = s; FX = x; FERR = 0;
    fskip();
    if (!*FP) return 1;
    double v = f_add();
    fskip();
    if (*FP && !FERR) FERR = 1;
    if (FERR) return FERR;
    *res = v;
    return 0;
}

int m_vars(const char *s)
{
    int mx = 0;
    for (const char *p = s; *p; p++)
        if (*p == 'x' && p[1] >= '1' && p[1] <= '4' && (p == s || p[-1] != 'e')) {
            int k = p[1] - '0';
            if (k > mx) mx = k;
        }
    return mx;
}

/* Allgemeine Fortpflanzung (Folie 10, 25): partielle Ableitungen numerisch */
int mt_formel(out_t *o, const char *f, const double *x, const double *d)
{
    int nv = m_vars(f);
    double y;
    if (nv < 1) { put(o, L_RESULT, "Die Formel braucht x1 (bis x4)."); return 1; }
    int r = m_eval(f, x, &y);
    if (r) { put(o, L_RESULT, r == 2 ? "Rechenfehler (z.B. durch 0 geteilt)." : "Formel nicht lesbar."); return 1; }

    put(o, L_HEAD, "Messergebnis");
    sb0(); sa("y = "); sa(f); emit(o, L_FORMULA);
    for (int i = 0; i < nv; i++) {
        sb0(); sa("x"); si(i + 1); sa(" = "); sn(x[i], 0); sa("   dx"); si(i + 1); sa(" = "); sn(d[i], 0); emit(o, L_TEXT);
    }
    sb0(); sa("y = "); sn(y, 0); emit(o, L_RESULT);

    double g[4];
    put(o, L_HEAD, "Partielle Ableitungen df/dxi");
    put(o, L_INFO, "nur xi aendern, die anderen festhalten");
    put(o, L_INFO, "(numerisch berechnet, Winkel in Grad)");
    for (int i = 0; i < nv; i++) {
        double xp[4], xm[4], fp, fm, h = 1e-5 * (1 + m_abs(x[i]));
        for (int j = 0; j < 4; j++) { xp[j] = x[j]; xm[j] = x[j]; }
        xp[i] += h; xm[i] -= h;
        if (m_eval(f, xp, &fp) || m_eval(f, xm, &fm)) { put(o, L_RESULT, "Ableitung hier nicht berechenbar."); return 1; }
        g[i] = (fp - fm) / (2 * h);
        sb0(); sa("df/dx"); si(i + 1); sa(" = "); sn(g[i], 0); emit(o, L_TEXT);
    }

    double dy = 0, wc = 0, ga = 0;
    put(o, L_HEAD, "Systematisch (Folie 10)");
    put(o, L_INFO, "dy = Summe df/dxi * dxi   (mit Vorzeichen)");
    for (int i = 0; i < nv; i++) {
        dy += g[i] * d[i];
        sb0(); sa("df/dx"); si(i + 1); sa("*dx"); si(i + 1); sa(" = "); sn(g[i], 0); sa(" * "); sn(d[i], 1); sa(" = "); sn(g[i] * d[i], 0);
        emit(o, L_TEXT);
    }
    {   /* Rundungsreste der numerischen Ableitung (z.B. 4E-12 statt 0) wegputzen */
        double sum = 0;
        for (int i = 0; i < nv; i++) sum += m_abs(g[i] * d[i]);
        if (m_abs(dy) < 1e-7 * sum) dy = 0;
    }
    sb0(); sa("dy = "); sn(dy, 0); emit(o, L_RESULT);
    if (y != 0) { sb0(); sa("dy/y = "); prozent(dy / y); emit(o, L_RESULT); }

    put(o, L_HEAD, "Zufaellig: Worst Case (Folie 25)");
    put(o, L_INFO, "uy = Summe |df/dxi| * uxi");
    for (int i = 0; i < nv; i++) {
        double t = m_abs(g[i]) * m_abs(d[i]);
        wc += t;
        sb0(); sa("|"); sn(g[i], 0); sa("| * "); sn(m_abs(d[i]), 0); sa(" = "); sn(t, 0); emit(o, L_TEXT);
    }
    sb0(); sa("uy = "); sn(wc, 0); emit(o, L_RESULT);

    put(o, L_HEAD, "Zufaellig: Gauss (Folie 25)");
    put(o, L_INFO, "uy = sqrt( Summe (df/dxi * uxi)^2 )");
    for (int i = 0; i < nv; i++) {
        double t = g[i] * d[i];
        ga += t * t;
        sb0(); sa("("); sn(g[i], 0); sa(" * "); sn(m_abs(d[i]), 0); sa(")^2 = "); sn(t * t, 0); emit(o, L_TEXT);
    }
    ga = m_sqrt(ga);
    sb0(); sa("uy = "); sn(ga, 0); emit(o, L_RESULT);

    put(o, L_HEAD, "Ergebnis");
    sb0(); sa("syst.:      y + dy = "); sn(y + dy, 0); emit(o, L_TEXT);
    sb0(); sa("Worst Case: y = "); sn(y, 0); sa(" +- "); sn(wc, 0); emit(o, L_RESULT);
    sb0(); sa("Gauss:      y = "); sn(y, 0); sa(" +- "); sn(ga, 0); emit(o, L_RESULT);
    if (y != 0) { sb0(); sa("relativ: WC "); sn(wc / m_abs(y) * 100, 0); sa(" %, Gauss "); sn(ga / m_abs(y) * 100, 0); sa(" %"); emit(o, L_TEXT); }
    return 0;
}

/* ------------------------------------------------------------------ */
/* 13) Theorie zum Nachlesen (alle Folien)                             */
/* ------------------------------------------------------------------ */
const char *THEORIE_NAME[THEORIE_SEITEN] = {
    "Ursachen und Arten", "Messabweichung, Messfehler", "Systematische Abweichungen",
    "Zufaellige Abw., Statistik", "Normalverteilung", "Vertrauensbereich, t-Tabelle",
    "Fortpflanzung (Tabelle)", "Genauigkeit von Messgeraeten",
};

/* Zeilen: '#' = Ueberschrift, '=' = Formel, '~' = Hinweis, sonst Text */
static void tx(out_t *o, const char *const *z)
{
    for (; *z; z++) {
        int k = L_TEXT;
        const char *s = *z;
        if (s[0] == '#') { k = L_HEAD; s++; }
        else if (s[0] == '=') { k = L_FORMULA; s++; }
        else if (s[0] == '~') { k = L_INFO; s++; }
        put(o, k, s);
    }
}

void mt_theorie(out_t *o, int seite)
{
    static const char *const S0[] = {
        "#Ursachen (Folie 2)",
        "- Rueckwirkung der Messeinrichtung auf das",
        "  Messobjekt, z.B. Innenwiderstand des",
        "  Voltmeters bei der Spannungsmessung",
        "- Umwelteinfluesse: Temperatur, Druck,",
        "  Feuchtigkeit, Gebrauchslage",
        "- Unvollkommenheit von Messgeraet oder",
        "  Messwertverarbeitung: Nichtlinearitaeten,",
        "  Rauschen, Quantisierung (digital)",
        "#Arten (Folie 3)",
        "~systematische Messabweichungen:",
        "- deterministische (vorher bestimmbare) Ursache",
        "- gleiche Randbedingungen -> gleiche Ergebnisse",
        "- konstanter Betrag mit bestimmtem Vorzeichen",
        "- durch Wiederholen NICHT zu erkennen",
        "~zufaellige Messabweichungen:",
        "- nicht beherrschbare, nicht determinierte",
        "  Einfluesse",
        "- Streuung der Messergebnisse, unsicheres",
        "  Messergebnis",
        NULL };
    static const char *const S1[] = {
        "#Messabweichung (Folie 4)",
        "Abweichung e_x des Messwertes x vom wahren",
        "Wert x_W",
        "=e_abs = x - x_W",
        "=e_rel = e_abs / x_W = (x - x_W) / x_W",
        "~praxisrelevant: x_W ~ x_R (richtiger Wert)",
        "=e_abs = x - x_R = dx      e_rel = dx / x_R",
        "~bei dx << x gilt x_R ~ x:",
        "=e_rel = dx / x",
        "#Warum relativ? (Folie 5)",
        "U1 = 100 V und U2 = 10 V, beide dU = 1 V:",
        "gleiche abs. Abweichung, aber e_rel1 = 1 %,",
        "e_rel2 = 10 % -> 1. Messung ist besser.",
        "#Begriff Messfehler",
        "frueher = Messabweichung",
        "heute = Nichteinhalten vereinbarter",
        "Anforderungen",
        "#Vollstaendiges Messergebnis (Folie 7)",
        "=(korrigiertes) Messergebnis +- Messunsicherheit",
        "- bekannte syst. Abw. -> korrigierbar",
        "  -> korrigiertes Messergebnis",
        "- unbekannte syst. + zufaellige Abw. ->",
        "  nicht korrigierbar -> Messunsicherheit",
        NULL };
    static const char *const S2[] = {
        "#Einteilung (Folie 9)",
        "~bekannte syst. Abweichungen e_sys,b:",
        "- Betrag und Vorzeichen bekannt",
        "- koennen korrigiert werden",
        "- Erfassung: Ursachen theoretisch betrachten",
        "  und berechnen, oder Referenzmessung mit",
        "  mind. 10-mal hoeherer Genauigkeit",
        "~unbekannte syst. Abweichungen e_sys,unb:",
        "- Betrag und/oder Vorzeichen nicht bekannt",
        "- wie zufaellige Abweichung behandeln",
        "- Erfassung: Schaetzung und Berechnung",
        "#Fortpflanzung (Folie 10, 11)",
        "Indirekte Messung y = f(x1, x2, ... xn):",
        "=dy = Summe (dy/dxi) * dxi",
        "=dy/y = 1/y * Summe (dy/dxi) * dxi",
        "=Summe/Differenz: dy = dx1 +- dx2",
        "=Produkt:  dy/y = dx1/x1 + dx2/x2",
        "=Quotient: dy/y = dx1/x1 - dx2/x2",
        "~Vorzeichen beachten - Abweichungen",
        "~koennen sich auch kompensieren!",
        NULL };
    static const char *const S3[] = {
        "#Unbekannte syst. + zufaellig (Folie 13)",
        "Mehrere unabhaengige syst. Abweichungen mit",
        "verschiedenen Vorzeichen behandelt man wie",
        "zufaellige (z.B. Alterung vieler Widerstaende).",
        "Erfassung nur durch wiederholte Messungen unter",
        "gleichen Bedingungen (Messreihe) + Statistik.",
        "#Histogramm (Folie 14, 15)",
        "=K = 5 lg(n) + 1    b = (xmax - xmin)/(K - 1)",
        "~Start bei xmin - b/2",
        "=h_k,abs = n_k / b_k    h_k,rel = n_k/(n*b_k)",
        "Ungleiche Klassenbreiten: immer mit Dichte",
        "darstellen, nicht mit n_k!",
        "#Verteilungsdichte (Folie 16)",
        "n -> unendlich, b -> 0: Histogramm wird zur",
        "Verteilungsdichtefunktion. Beispiele:",
        "Rechteck-, Dreieck-, Normal-, Zweipunktvert.",
        "#Kennwerte (Folie 17, 18)",
        "=mu = 1/N * Summe xi   (Erwartungswert)",
        "=sigma^2 = 1/N * Summe (xi - mu)^2",
        "~Stichprobe (nur Schaetzung):",
        "=x_quer = 1/n * Summe xi",
        "=s^2 = 1/(n-1) * Summe (xi - x_quer)^2",
        "Ohne syst. Abw. gilt mu = x_w.",
        NULL };
    static const char *const S4[] = {
        "#Relevanz (Folie 19)",
        "- symmetrisch um den Erwartungswert",
        "- Zentraler Grenzwertsatz: viele unabhaengige",
        "  Zufallsgroessen zusammen -> Normalverteilung",
        "- gute Naeherung, wenn keine Einflussgroesse",
        "  dominiert und nichts anderes bekannt ist",
        "#Dichtefunktion (Folie 20)",
        "=f(x) = 1/(sqrt(2pi)*sigma) * e^(-0.5((x-mu)/sigma)^2)",
        "=P(a < xi <= b) = Integral von a bis b f(x) dx",
        "#Bereiche",
        "68.3 % aller Werte in mu +- sigma",
        "95 %   aller Werte in mu +- 1.96 sigma",
        "99 %   aller Werte in mu +- 2.58 sigma",
        "99.7 % aller Werte in mu +- 3 sigma",
        NULL };
    static const char *const S6[] = {
        "#Fortpflanzung (Folie 24-26)",
        "~Worst Case: uy = Summe |df/dxi| * uxi",
        "~Gauss: uy = sqrt(Summe (df/dxi)^2 * uxi^2)",
        "#Summe y = x1 + x2",
        "=syst. dy = dx1 + dx2",
        "=WC uy = ux1 + ux2   Gauss sqrt(ux1^2+ux2^2)",
        "#Differenz y = x1 - x2",
        "=syst. dy = dx1 - dx2",
        "=WC uy = ux1 + ux2   Gauss sqrt(ux1^2+ux2^2)",
        "#Produkt y = x1 * x2",
        "=syst. dy/y = dx1/x1 + dx2/x2",
        "=WC uy/y = ux1/x1 + ux2/x2",
        "=Gauss uy/y = sqrt((ux1/x1)^2 + (ux2/x2)^2)",
        "#Quotient y = x1 / x2",
        "=syst. dy/y = dx1/x1 - dx2/x2",
        "=WC und Gauss wie beim Produkt",
        "#Potenz y = x^n",
        "=dy/y = n*dx/x    uy/y = n*ux/x (beide)",
        "#Sinus y = sin x",
        "=dy = dx*cos x    uy = ux*|cos x|",
        "#Kosinus y = cos x",
        "=dy = -dx*sin x   uy = ux*|sin x|",
        NULL };
    static const char *const S7[] = {
        "#Begriffe (Folie 28, 29)",
        "~Genauigkeit (accuracy): Hersteller garantiert",
        "~Grenzen der Abweichung unter Nenngebrauchs-",
        "~bedingungen",
        "~Aufloesung (resolution): kleinste darstellbare",
        "~Aenderung der Messgroesse",
        "=Fehlergrenze G = |e|max = |x - x_w|max",
        "symmetrisch: G angeben, sonst G_U und G_O",
        "=x_m - G < x_w < x_m + G",
        "IEC 359: Betriebsmessabw. mit 95 % innerhalb",
        "#Digitalanzeige (Folie 30)",
        "1 Stelle: 0..9   1/2 Stelle: 0..1   3/4: 0..3",
        "z.B. 3 1/2 Stellen: max. 1999",
        "#Genauigkeitsklassen (Folie 31, IEC 60051)",
        "Klassenindex = max. rel. Eigenabweichung bez. auf",
        "- Messbereichsendwert (Nullpunkt am Rand)",
        "- Summe beider Endwerte (Nullpunkt innen)",
        "Feinmessgeraete: 0.05  0.1  0.2  0.3  0.5",
        "Betriebsmessgeraete: 1  1.5  2  3  5",
        "#Bemessungsbedingungen (Folie 32)",
        "~Referenzbedingungen (Kalibrierung), z.B.",
        "  23 C +- 3 C, 40-75 % Feuchte, 1.00 V +- 0.1 V",
        "~Nenngebrauchsbereich (normaler Betrieb,",
        "~Genauigkeitsangaben gelten), z.B. -10..+55 C,",
        "  5-95 % Feuchte, 1 mV bis 1000 V",
        "~Lager- und Transportbedingungen, z.B.",
        "  -40..70 C, 5-95 % Feuchte",
        NULL };
    switch (seite) {
    case 0: tx(o, S0); break;
    case 1: tx(o, S1); break;
    case 2: tx(o, S2); break;
    case 3: tx(o, S3); break;
    case 4: tx(o, S4); break;
    case 5: {
        put(o, L_HEAD, "Vertrauensbereich (Folie 21, 22)");
        put(o, L_TEXT, "x_quer und s sind nur Schaetzungen ->");
        put(o, L_TEXT, "Bereich um x_quer, in dem mu mit der");
        put(o, L_TEXT, "Wahrscheinlichkeit 1 - alpha liegt.");
        put(o, L_FORMULA, "x_quer +- t/sqrt(n) * s   (u = t/sqrt(n)*s)");
        put(o, L_INFO, "in der Technik meist alpha = 5 %");
        put(o, L_HEAD, "t-Tabelle (Folie 22)");
        put(o, L_FORMULA, "n      68.3%   95%    99%    99.73%");
        for (int i = 0; i < 9; i++) {
            char t[16];
            sb0();
            if (TN[i]) si(TN[i]); else sa("inf");
            while (strlen(SB) < 7) sa(" ");
            for (int v = 0; v < VN_ANZAHL; v++) {
                gfmt(TT[v][i], t, 0);
                sa(t);
                if (v < VN_ANZAHL - 1) { size_t l = strlen(t); while (l++ < 7) sa(" "); }
            }
            emit(o, L_TEXT);
        }
        put(o, L_INFO, "Andere n: im Programm interpoliert");
        break;
    }
    case 6: tx(o, S6); break;
    default: tx(o, S7); break;
    }
}
