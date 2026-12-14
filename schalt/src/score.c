/* SCHALT - Rechenkern (siehe score.h). Gleiche Logik wie der HTML-Prototyp. */
#include <string.h>
#include <stdarg.h>
#include "score.h"
#include "eausgabe.h"

#define PI 3.14159265358979323846

schaltung_t SC;
sres_t RES;
esb_t ESB;
static sres_t RT;                   /* Zwischenrechnungen */
static schaltung_t S2;              /* veraenderte Kopie (Last weg, kurzgeschlossen ...) */
static char FEHLER[80];
const char *sc_fehler(void) { return FEHLER; }
static void fehler(const char *s) { FEHLER[0] = 0; strncat(FEHLER, s, sizeof FEHLER - 1); }

/* ------------------------------------------------------------------ */
/* Komplexe Zahlen                                                      */
/* ------------------------------------------------------------------ */
static cx_t C(double r, double i) { cx_t z; z.re = r; z.im = i; return z; }
static cx_t cadd(cx_t a, cx_t b) { return C(a.re + b.re, a.im + b.im); }
static cx_t csub(cx_t a, cx_t b) { return C(a.re - b.re, a.im - b.im); }
static cx_t cmul(cx_t a, cx_t b) { return C(a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re); }
static cx_t cdiv(cx_t a, cx_t b)
{
    double d = b.re * b.re + b.im * b.im;
    if (d == 0) return C(1e300, 0);
    return C((a.re * b.re + a.im * b.im) / d, (a.im * b.re - a.re * b.im) / d);
}
static cx_t cscl(cx_t a, double k) { return C(a.re * k, a.im * k); }
static double cbetr(cx_t a) { return m_sqrt(a.re * a.re + a.im * a.im); }
static int reell(cx_t z) { double a = eabs(z.im); return a <= 1e-9 * eabs(z.re) || a < 1e-18; }
static int cnull(cx_t z) { return z.re == 0 && z.im == 0; }

static double atan01(double x)        /* atan fuer 0 <= x <= 1 */
{
    x = x / (1 + m_sqrt(1 + x * x));    /* Halbwinkel zweimal: |x| < 0.2 */
    x = x / (1 + m_sqrt(1 + x * x));
    double x2 = x * x, t = x, s = x;
    for (int k = 1; k < 14; k++) { t *= -x2; s += t / (2 * k + 1); }
    return 4 * s;
}
double sc_atan2(double y, double x)
{
    if (x == 0) return y > 0 ? PI / 2 : y < 0 ? -PI / 2 : 0;
    double q = eabs(y / x), a = q <= 1 ? atan01(q) : PI / 2 - atan01(1 / q);
    if (y / x < 0) a = -a;
    if (x < 0) a += y >= 0 ? PI : -PI;
    return a;
}

void sc_cfmt(cx_t z, const char *u, int polar, char *buf)
{
    static const double F[8] = { 1e9, 1e6, 1e3, 1, 1e-3, 1e-6, 1e-9, 1e-12 };
    static const char *P[8] = { "G", "M", "k", "", "m", "u", "n", "p" };
    if (!(eabs(z.re) < 1e100) || !(eabs(z.im) < 1e100)) { strcpy(buf, "unendlich"); return; }
    if (reell(z)) { efmt(z.re, u, buf); return; }
    double a = cbetr(z);
    char t[24], w[24];
    if (polar) {
        efmt(a, u, buf);
        gfmt(sc_atan2(z.im, z.re) * 180 / PI, w, 0);
        strcat(buf, " <");
        strcat(buf, w);
        return;
    }
    int i;
    for (i = 0; i < 7; i++) if (a >= F[i] * 0.999995) break;
    gfmt(eabs(z.im) / F[i], w, 0);
    if (eabs(z.re) <= 1e-9 * a) { strcpy(buf, z.im < 0 ? "-j" : "j"); strcat(buf, w); }
    else {
        gfmt(z.re / F[i], t, 0);
        strcpy(buf, "(");
        strcat(buf, t);
        strcat(buf, z.im < 0 ? " - j" : " + j");
        strcat(buf, w);
        strcat(buf, ")");
    }
    strcat(buf, " ");
    strcat(buf, P[i]);
    strcat(buf, u);
}

/* Ausgabe in die Zeile SB */
static void scx(cx_t z, const char *u, int polar, int klammer)
{
    char t[56];
    sc_cfmt(z, u, polar, t);
    if (klammer && t[0] == '-') { sa("("); sa(t); sa(")"); }
    else sa(t);
}
static void sZ(cx_t z) { scx(z, "Ohm", 0, 0); }
static void sU(cx_t z) { scx(z, "V", 1, 0); }
static void sI(cx_t z) { scx(z, "A", 1, 0); }
/* " + b" bzw. " - b" (b als Text) */
static void splus(const char *b) { if (b[0] == '-') { sa(" - "); sa(b + 1); } else { sa(" + "); sa(b); } }
static void sZplus(cx_t z) { char t[56]; sc_cfmt(z, "Ohm", 0, t); splus(t); }
/* Summenglied mit Vorzeichen */
static void sglied(int *erst, int sg, const char *t)
{
    if (*erst) { if (sg < 0) sa("-"); }
    else sa(sg < 0 ? " - " : " + ");
    sa(t);
    *erst = 0;
}
static void itos(int v, char *b)
{
    char t[12];
    int k = 0, neg = v < 0;
    if (neg) v = -v;
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    int p = 0;
    if (neg) b[p++] = '-';
    while (k) b[p++] = t[--k];
    b[p] = 0;
}
static const char *ROEM[20] = { "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X",
                                "XI", "XII", "XIII", "XIV", "XV", "XVI", "XVII", "XVIII", "XIX", "XX" };
static void roem(int r, char *b) { if (r < 20) strcpy(b, ROEM[r]); else { b[0] = 'M'; itos(r + 1, b + 1); } }
static void mI(int r, char *b) { strcpy(b, "I_"); roem(r, b + 2); }

/* ------------------------------------------------------------------ */
/* Schaltung bearbeiten                                                 */
/* ------------------------------------------------------------------ */
static const char *TN[T_ANZ] = { "", "", "R", "C", "L", "D", "Uq", "Iq", "P" };
static const char *EINH[T_ANZ] = { "", "", "Ohm", "F", "H", "V", "V", "A", "Ohm" };
static const double DEFW[T_ANZ] = { 0, 0, 100, 10e-6, 10e-3, 0.7, 10, 0.01, 1000 };
static const int ORDT[T_ANZ] = { 9, 9, 2, 5, 4, 6, 0, 1, 3 };
const char *sc_einheit(int t) { return (t >= 0 && t < T_ANZ) ? EINH[t] : ""; }

int sc_kante_h(int i, int j) { return j * SC_NCX + i; }
int sc_kante_v(int i, int j) { return SC_NH + j * SC_COLS + i; }
void sc_enden(int k, int *a, int *b)
{
    if (k < SC_NH) { int j = k / SC_NCX, i = k % SC_NCX; *a = j * SC_COLS + i; *b = *a + 1; }
    else { int q = k - SC_NH, j = q / SC_COLS, i = q % SC_COLS; *a = j * SC_COLS + i; *b = *a + SC_COLS; }
}
static int ist_h(int k) { return k < SC_NH; }

void sc_neu(schaltung_t *s)
{
    memset(s, 0, sizeof *s);
    s->gnd = s->kla = s->klb = -1;
    s->last = -1;
    s->f = 50;
    for (int k = 0; k < SC_NE; k++) s->e[k].pk = -1;
}

void sc_name_basis(const schaltung_t *s, int k, char *buf)
{
    const sel_t *e = &s->e[k];
    strcpy(buf, TN[(int)e->t]);
    itos(e->n, buf + strlen(buf));
}
void sc_name(const schaltung_t *s, int k, char *buf)
{
    if (k == s->last && s->e[k].t == T_R) { strcpy(buf, "RL"); return; }
    sc_name_basis(s, k, buf);
    if (s->e[k].t == T_P) strcat(buf, s->e[k].part ? "b" : "a");
}
int sc_naechste_nr(const schaltung_t *s, int t)
{
    for (int n = 1; n < 120; n++) {
        int frei = 1;
        for (int k = 0; k < SC_NE; k++) if (s->e[k].t == t && s->e[k].n == n) { frei = 0; break; }
        if (frei) return n;
    }
    return 120;
}
void sc_loesche(schaltung_t *s, int k)
{
    if (k < 0 || k >= SC_NE) return;
    if (s->last == k) s->last = -1;
    if (s->e[k].t == T_P && s->e[k].pk >= 0) { int p = s->e[k].pk; memset(&s->e[p], 0, sizeof s->e[p]); s->e[p].pk = -1; }
    memset(&s->e[k], 0, sizeof s->e[k]);
    s->e[k].pk = -1;
}
void sc_setze(schaltung_t *s, int k, int t)
{
    if (s->e[k].t == t && t != T_W) return;
    sc_loesche(s, k);
    sel_t *e = &s->e[k];
    e->t = (signed char)t;
    e->n = (signed char)(t == T_W ? 0 : sc_naechste_nr(s, t));
    e->v = DEFW[t];
    e->dir = (signed char)((t == T_U || t == T_I) && !ist_h(k) ? -1 : 1);
}
int sc_last(schaltung_t *s, int k)
{
    if (k < 0 || k >= SC_NE) return 0;
    int t = s->e[k].t;
    if (s->last == k || !(t == T_R || t == T_L || t == T_C)) { if (s->last == k) s->last = -1; return 0; }
    s->last = (short)k;
    return 1;
}
int sc_poti(schaltung_t *s, int k)
{
    int k2;
    if (ist_h(k)) { if (k % SC_NCX + 1 >= SC_NCX) return 1; k2 = k + 1; }
    else { if ((k - SC_NH) / SC_COLS + 1 >= SC_NCY) return 1; k2 = k + SC_COLS; }
    if (s->e[k].t == T_P) return 0;
    sc_loesche(s, k); sc_loesche(s, k2);
    int n = sc_naechste_nr(s, T_P);
    for (int p = 0; p < 2; p++) {
        sel_t *e = &s->e[p ? k2 : k];
        e->t = T_P; e->n = (signed char)n; e->v = DEFW[T_P]; e->k = 0.5; e->part = (signed char)p; e->dir = 1;
        e->pk = (short)(p ? k : k2);
    }
    return 0;
}
void sc_wert(schaltung_t *s, int k, int feld, double v)
{
    sel_t *e = &s->e[k];
    if (feld) e->k = v; else e->v = v;
    if (e->t == T_P && e->pk >= 0) { if (feld) s->e[e->pk].k = v; else s->e[e->pk].v = v; }
}
int sc_leer(const schaltung_t *s)
{
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t > T_W) return 0;
    return 1;
}
static double pv(const sel_t *e) { return e->part ? e->k * e->v : (1 - e->k) * e->v; }

static const char *seite(int k, int b) { return ist_h(k) ? (b ? "rechts" : "links") : (b ? "unten" : "oben"); }
static const char *gunit(int q) { return q == 'U' ? "V" : q == 'I' ? "A" : "W"; }

void sc_beschreibung(const schaltung_t *s, int k, char *buf)
{
    const sel_t *e = &s->e[k];
    char n[12], t[40];
    buf[0] = 0;
    if (e->t == T_LEER) { strcpy(buf, "leer: 1 R 2 C 3 L 4 D 5 U 6 I 7 Poti 0 Draht"); return; }
    if (e->t == T_W) { strcpy(buf, "Draht (DEL loescht)"); return; }
    sc_name(s, k, n);
    if (e->t == T_P) {
        sc_name_basis(s, k, n);
        strcpy(buf, n); strcat(buf, ": R = "); efmt(e->v, "Ohm", t); strcat(buf, t);
        strcat(buf, ", k = "); gfmt(e->k, t, 0); strcat(buf, t);
    } else if (e->t == T_D) {
        strcpy(buf, n); strcat(buf, ": U_F = "); efmt(e->v, "V", t); strcat(buf, t);
        strcat(buf, ", Anode "); strcat(buf, seite(k, e->dir < 0));
    } else {
        strcpy(buf, n); strcat(buf, " = "); efmt(e->v, EINH[(int)e->t], t); strcat(buf, t);
        if (e->t == T_U) { strcat(buf, ", + "); strcat(buf, seite(k, e->dir > 0)); }
        if (e->t == T_I) { strcat(buf, ", Pfeil "); strcat(buf, seite(k, e->dir > 0)); }
    }
    if (e->x) strcat(buf, e->x == 2 ? "  [k gesucht]" : "  [gesucht]");
    if (e->gq) {
        char q[2] = { (char)e->gq, 0 };
        strcat(buf, "  ["); strcat(buf, q); strcat(buf, " = "); efmt(e->gv, gunit(e->gq), t); strcat(buf, t); strcat(buf, "]");
    }
}

/* Bauteile sortiert: Quellen, R, Poti, L, C, D; je nach Nummer */
static int sortiert(const schaltung_t *s, short *ks)
{
    int n = 0;
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t > T_W) ks[n++] = (short)k;
    for (int i = 1; i < n; i++) {
        short v = ks[i];
        int j = i - 1;
        while (j >= 0) {
            const sel_t *a = &s->e[ks[j]], *b = &s->e[v];
            int c = ORDT[(int)a->t] - ORDT[(int)b->t];
            if (!c) c = a->n - b->n;
            if (!c) c = a->part - b->part;
            if (c <= 0) break;
            ks[j + 1] = ks[j];
            j--;
        }
        ks[j + 1] = v;
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* Loeser: Maschenstromverfahren auf dem Raster                         */
/* ------------------------------------------------------------------ */
static cx_t GM[SC_MAXU][SC_MAXU + 1];
static int gauss(int n, cx_t A[][SC_MAXU], const cx_t *b, cx_t *x, int *frei)
{
    double mx = 0, mb = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) { GM[i][j] = A[i][j]; double v = cbetr(A[i][j]); if (v > mx) mx = v; }
        GM[i][n] = b[i];
        if (cbetr(b[i]) > mb) mb = cbetr(b[i]);
    }
    double eps = 1e-11 * (mx > 0 ? mx : 1);
    int piv[SC_MAXU], row = 0;
    for (int col = 0; col < n && row < n; col++) {
        int p = row;
        double best = 0;
        for (int r = row; r < n; r++) { double v = cbetr(GM[r][col]); if (v > best) { best = v; p = r; } }
        if (best <= eps) continue;
        if (p != row) for (int c = 0; c <= n; c++) { cx_t t = GM[row][c]; GM[row][c] = GM[p][c]; GM[p][c] = t; }
        cx_t pvt = GM[row][col];
        for (int c = col; c <= n; c++) GM[row][c] = cdiv(GM[row][c], pvt);
        for (int r = 0; r < n; r++) {
            if (r == row || cnull(GM[r][col])) continue;
            cx_t f = GM[r][col];
            for (int c = col; c <= n; c++) GM[r][c] = csub(GM[r][c], cmul(f, GM[row][c]));
        }
        piv[row++] = col;
    }
    for (int r = row; r < n; r++) if (cbetr(GM[r][n]) > 1e-9 * (mb > 0 ? mb : 1) + 1e-15) return 1;
    for (int i = 0; i < n; i++) x[i] = C(0, 0);
    for (int r = 0; r < row; r++) x[piv[r]] = GM[r][n];
    if (frei) *frei = n - row;
    return 0;
}

static void modell(const schaltung_t *s, int k, const char *on, sres_t *r)
{
    const sel_t *e = &s->e[k];
    double w = 2 * PI * s->f;
    r->kind[k] = 0; r->Z[k] = C(0, 0); r->Em[k] = C(0, 0); r->Iq[k] = C(0, 0);
    switch (e->t) {
    case T_W: r->kind[k] = 1; break;
    case T_R: r->kind[k] = 1; r->Z[k] = C(e->v, 0); break;
    case T_P: r->kind[k] = 1; r->Z[k] = C(pv(e), 0); break;
    case T_L: r->kind[k] = 1; if (s->ac) r->Z[k] = C(0, w * e->v); break;
    case T_C: if (s->ac) { r->kind[k] = 1; r->Z[k] = C(0, -1 / (w * e->v)); } break;
    case T_D: if (on[k]) { r->kind[k] = 1; r->Em[k] = C(-e->v * e->dir, 0); } break;
    case T_U: r->kind[k] = 1; r->Em[k] = C(e->v * e->dir, 0); break;
    case T_I: r->kind[k] = 2; r->Iq[k] = C(e->v * e->dir, 0); break;
    }
}

static short UFP[SC_NC + 1];
static int ufind(int x) { while (UFP[x] != x) { UFP[x] = UFP[UFP[x]]; x = UFP[x]; } return x; }
static void uverb(int a, int b) { a = ufind(a); b = ufind(b); if (a != b) UFP[a] = (short)b; }

static int ent_von(const sres_t *r, int k, int m)   /* Vorzeichen der Masche m an Kante k (0 = keins) */
{
    for (int i = 0; i < r->nent[k]; i++) if (r->er[k][i] == m) return r->es[k][i];
    return 0;
}

static int masche_loesen(const schaltung_t *s, const char *on, sres_t *r)
{
    memcpy(r->on, on, SC_NE);
    for (int k = 0; k < SC_NE; k++) modell(s, k, on, r);
    const int OUTC = SC_NC;
    for (int i = 0; i <= SC_NC; i++) UFP[i] = (short)i;
    #define CELL(ci, cj) ((cj) * SC_NCX + (ci))
    for (int cj = 0; cj < SC_NCY; cj++) for (int ci = 0; ci < SC_NCX; ci++) {
        int c = CELL(ci, cj);
        if (!r->kind[sc_kante_v(ci + 1, cj)]) uverb(c, ci + 1 < SC_NCX ? CELL(ci + 1, cj) : OUTC);
        if (ci == 0 && !r->kind[sc_kante_v(0, cj)]) uverb(c, OUTC);
        if (!r->kind[sc_kante_h(ci, cj + 1)]) uverb(c, cj + 1 < SC_NCY ? CELL(ci, cj + 1) : OUTC);
        if (cj == 0 && !r->kind[sc_kante_h(ci, 0)]) uverb(c, OUTC);
    }
    short rid[SC_NC + 1];
    for (int i = 0; i <= SC_NC; i++) rid[i] = -1;
    int ro = ufind(OUTC), M = 0;
    for (int c = 0; c < SC_NC; c++) {
        int w = ufind(c);
        if (w == ro) { r->reg[c] = -1; continue; }
        if (rid[w] < 0) {
            if (M >= SC_MAXU) { fehler("Zu viele Maschen (hoechstens 32)."); return 1; }
            rid[w] = (short)M++;
        }
        r->reg[c] = (signed char)rid[w];
    }
    r->M = M;
    /* Maschen links/rechts (oben/unten) jeder Kante */
    for (int k = 0; k < SC_NE; k++) {
        r->nent[k] = 0;
        if (!r->kind[k]) continue;
        int ca, cb, sa_, sb_;
        if (ist_h(k)) {
            int i = k % SC_NCX, j = k / SC_NCX;
            ca = j > 0 ? CELL(i, j - 1) : -1; sa_ = -1;
            cb = j < SC_NCY ? CELL(i, j) : -1; sb_ = 1;
        } else {
            int q = k - SC_NH, i = q % SC_COLS, j = q / SC_COLS;
            ca = i > 0 ? CELL(i - 1, j) : -1; sa_ = 1;
            cb = i < SC_NCX ? CELL(i, j) : -1; sb_ = -1;
        }
        int ra = ca >= 0 ? r->reg[ca] : -1, rb = cb >= 0 ? r->reg[cb] : -1;
        if (ra >= 0 && ra == rb) continue;                    /* gleiche Masche: hebt sich auf */
        if (ra >= 0 && rb >= 0 && rb < ra) { int t = ra; ra = rb; rb = t; t = sa_; sa_ = sb_; sb_ = t; }
        if (ra >= 0) { r->er[k][r->nent[k]] = (signed char)ra; r->es[k][r->nent[k]] = (signed char)sa_; r->nent[k]++; }
        if (rb >= 0) { r->er[k][r->nent[k]] = (signed char)rb; r->es[k][r->nent[k]] = (signed char)sb_; r->nent[k]++; }
    }
    #undef CELL
    /* Stromquellen */
    for (int i = 0; i < M; i++) r->fix[i] = 0;
    r->K = 0;
    cx_t fixv[SC_MAXU];
    for (int k = 0; k < SC_NE; k++) {
        if (r->kind[k] != 2) continue;
        char nm[12];
        sc_name(s, k, nm);
        if (r->nent[k] == 0) {
            if (!cnull(r->Iq[k])) { fehler(nm); strcat(FEHLER, " hat keinen geschlossenen Stromkreis."); return 1; }
            continue;
        }
        if (r->nent[k] == 1) {
            int m = r->er[k][0], sg = r->es[k][0];
            cx_t v = cscl(r->Iq[k], sg);
            if (r->fix[m]) {
                if (cbetr(csub(fixv[m], v)) > 1e-9 * cbetr(v)) { fehler("Zwei Stromquellen in Reihe mit verschiedenen Werten."); return 1; }
                continue;
            }
            r->fix[m] = 1; r->fixk[m] = (short)k; r->fixs[m] = (signed char)sg; fixv[m] = v;
            continue;
        }
        if (r->K >= 8 || M + r->K >= SC_MAXU) { fehler("Zu viele Stromquellen."); return 1; }
        r->isk[r->K++] = (short)k;
    }
    int n = M + r->K;
    r->n = n;
    for (int i = 0; i < n; i++) { r->b[i] = C(0, 0); for (int j = 0; j < n; j++) r->A[i][j] = C(0, 0); }
    for (int m = 0; m < M; m++) {
        if (r->fix[m]) { r->A[m][m] = C(1, 0); r->b[m] = fixv[m]; continue; }
        for (int k = 0; k < SC_NE; k++) {
            if (r->kind[k] != 1) continue;
            int sr = ent_von(r, k, m);
            if (!sr) continue;
            for (int i = 0; i < r->nent[k]; i++) r->A[m][(int)r->er[k][i]] = cadd(r->A[m][(int)r->er[k][i]], cscl(r->Z[k], sr * r->es[k][i]));
            r->b[m] = cadd(r->b[m], cscl(r->Em[k], sr));
        }
        for (int t = 0; t < r->K; t++) { int sr = ent_von(r, r->isk[t], m); if (sr) r->A[m][M + t] = cadd(r->A[m][M + t], C(-sr, 0)); }
    }
    for (int t = 0; t < r->K; t++) {
        int k = r->isk[t];
        for (int i = 0; i < r->nent[k]; i++) r->A[M + t][(int)r->er[k][i]] = cadd(r->A[M + t][(int)r->er[k][i]], C(r->es[k][i], 0));
        r->b[M + t] = r->Iq[k];
    }
    if (gauss(n, r->A, r->b, r->x, &r->frei)) {
        fehler("Widerspruch: Spannungsquelle kurzgeschlossen oder Quellen parallel mit verschiedenen Werten.");
        return 1;
    }
    /* Zweigstroeme */
    for (int k = 0; k < SC_NE; k++) {
        r->I[k] = C(0, 0);
        if (!r->kind[k]) continue;
        for (int i = 0; i < r->nent[k]; i++) r->I[k] = cadd(r->I[k], cscl(r->x[(int)r->er[k][i]], r->es[k][i]));
    }
    /* Potentiale (Breitensuche) */
    char used[SC_NN];
    memset(used, 0, sizeof used);
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t != T_LEER) { int a, b; sc_enden(k, &a, &b); used[a] = used[b] = 1; }
    short cand[SC_NE + SC_NN + 2];
    int nc = 0;
    if (s->gnd >= 0) cand[nc++] = s->gnd;
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t == T_U) { int a, b; sc_enden(k, &a, &b); cand[nc++] = (short)(s->e[k].dir > 0 ? a : b); }
    for (int j = SC_ROWS - 1; j >= 0; j--) for (int i = 0; i < SC_COLS; i++) cand[nc++] = (short)(j * SC_COLS + i);
    for (int p = 0; p < SC_NN; p++) { r->comp[p] = -1; r->csize[p] = 0; r->pot[p] = C(0, 0); }
    short q[SC_NN];
    int ncomp = 0;
    r->ref0 = -1;
    for (int ci = 0; ci < nc; ci++) {
        int c = cand[ci];
        if (c < 0 || !used[c] || r->comp[c] >= 0) continue;
        if (r->ref0 < 0) r->ref0 = (short)c;
        int id = ncomp++, qa = 0, qe = 0;
        r->comp[c] = (signed char)id; r->pot[c] = C(0, 0); r->csize[id] = 1;
        q[qe++] = (short)c;
        while (qa < qe) {
            int u = q[qa++], i = u % SC_COLS, j = u / SC_COLS;
            int kk[4], vorw[4], nn = 0;   /* vorw = 1: u ist Anfang a der Kante */
            if (i > 0) { kk[nn] = sc_kante_h(i - 1, j); vorw[nn++] = 0; }
            if (i < SC_NCX) { kk[nn] = sc_kante_h(i, j); vorw[nn++] = 1; }
            if (j > 0) { kk[nn] = sc_kante_v(i, j - 1); vorw[nn++] = 0; }
            if (j < SC_NCY) { kk[nn] = sc_kante_v(i, j); vorw[nn++] = 1; }
            for (int t = 0; t < nn; t++) {
                int k = kk[t];
                cx_t dv;
                if (r->kind[k] == 1) dv = csub(r->Em[k], cmul(r->Z[k], r->I[k]));
                else if (r->kind[k] == 2) {
                    int ti = -1;
                    for (int z = 0; z < r->K; z++) if (r->isk[z] == k) ti = z;
                    if (ti < 0) continue;
                    dv = r->x[M + ti];
                } else continue;
                int a, b;
                sc_enden(k, &a, &b);
                int v = vorw[t] ? b : a;
                if (r->comp[v] >= 0) continue;
                r->pot[v] = vorw[t] ? cadd(r->pot[u], dv) : csub(r->pot[u], dv);
                r->comp[v] = (signed char)id;
                r->csize[id]++;
                q[qe++] = (short)v;
            }
        }
    }
    for (int k = 0; k < SC_NE; k++) {
        int a, b;
        sc_enden(k, &a, &b);
        r->Uok[k] = s->e[k].t != T_LEER && r->comp[a] >= 0 && r->comp[a] == r->comp[b];
        r->U[k] = r->Uok[k] ? csub(r->pot[a], r->pot[b]) : C(0, 0);
    }
    return 0;
}

int sc_loese(const schaltung_t *s, sres_t *r)
{
    char on[SC_NE];
    int nd = 0;
    FEHLER[0] = 0;
    for (int k = 0; k < SC_NE; k++) { on[k] = s->e[k].t == T_D; nd += on[k]; }
    if (s->ac && nd) { fehler("Dioden gehen nur bei Gleichstrom (DC)."); return 1; }
    for (int it = 0; it < 40; it++) {
        if (masche_loesen(s, on, r)) return 1;
        int ch = 0;
        for (int k = 0; k < SC_NE && !ch; k++) {
            if (s->e[k].t != T_D) continue;
            int d = s->e[k].dir;
            if (on[k]) { if (r->I[k].re * d <= 1e-12) { on[k] = 0; ch = 1; } }
            else if (r->Uok[k] && r->U[k].re * d > s->e[k].v + 1e-9) { on[k] = 1; ch = 1; }
        }
        if (!ch) return 0;
    }
    fehler("Dioden: kein stabiler Zustand gefunden.");
    return 1;
}

double sc_leistung(const sres_t *r, int k)
{
    if (!r->Uok[k]) return 0;
    cx_t U = r->U[k], I = r->I[k];
    double P = U.re * I.re + U.im * I.im;
    return eabs(P) < 1e-9 * cbetr(U) * cbetr(I) ? 0 : P;
}

/* ------------------------------------------------------------------ */
/* Rechenweg-Bausteine                                                  */
/* ------------------------------------------------------------------ */
static char NB[SC_NE][8];                        /* Namen aller Kanten */
static void namen(const schaltung_t *s) { for (int k = 0; k < SC_NE; k++) { NB[k][0] = 0; if (s->e[k].t > T_W) sc_name(s, k, NB[k]); } }
static void zsym(const schaltung_t *s, int k, char *b)
{
    int t = s->e[k].t;
    if (t == T_R || t == T_P || (t == T_C && !s->ac)) strcpy(b, NB[k]);
    else { strcpy(b, "Z"); strcat(b, NB[k]); }
}
static void kopf_f(out_t *o, const schaltung_t *s, const char *t)
{
    sb0(); sa(t);
    if (s->ac) { sa(" (AC, f = "); sv(s->f, "Hz"); sa(")"); } else sa(" (DC)");
    emit(o, L_HEAD);
}
static const char *richtung(int k, int pos) { return ist_h(k) ? (pos ? "nach rechts" : "nach links") : (pos ? "nach unten" : "nach oben"); }

static void notizen(out_t *o, const schaltung_t *s, const sres_t *r)
{
    short ks[SC_NE];
    int n = sortiert(s, ks), c = 0, l = 0;
    if (!s->ac) {
        sb0(); sa("Gleichstrom: ");
        for (int i = 0; i < n; i++) if (s->e[ks[i]].t == T_C) { if (c++) sa(", "); sa(NB[ks[i]]); }
        sa(" = offen (kein Strom)");
        if (c) emit(o, L_INFO);
        sb0(); sa("Gleichstrom: ");
        for (int i = 0; i < n; i++) if (s->e[ks[i]].t == T_L) { if (l++) sa(", "); sa(NB[ks[i]]); }
        sa(" = wie Draht (U = 0)");
        if (l) emit(o, L_INFO);
    }
    for (int i = 0; i < n; i++) {
        int k = ks[i];
        if (s->e[k].t != T_D) continue;
        sb0(); sa(NB[k]);
        if (r && r->on[k]) { sa(" leitet -> Ersatz: Quelle U_F = "); sv(s->e[k].v, "V"); }
        else sa(" sperrt -> offen");
        emit(o, L_INFO);
    }
}
static void ac_zeilen(out_t *o, const schaltung_t *s)
{
    if (!s->ac) return;
    short ks[SC_NE];
    int n = sortiert(s, ks);
    double w = 2 * PI * s->f;
    char z[12];
    sb0(); sa("w = 2*pi*f = 2*pi*"); sv(s->f, "Hz"); sa(" = "); sn(w); sa(" 1/s"); emit(o, L_TEXT);
    for (int i = 0; i < n; i++) {
        int k = ks[i];
        const sel_t *e = &s->e[k];
        zsym(s, k, z);
        if (e->t == T_L) { sb0(); sa(z); sa(" = j*w*"); sa(NB[k]); sa(" = j*"); sn(w); sa(" 1/s*"); sv(e->v, "H"); sa(" = "); sZ(C(0, w * e->v)); emit(o, L_TEXT); }
        if (e->t == T_C) {
            sb0(); sa(z); sa(" = "); fa(); sa("1"); fm(); sa("j*w*"); sa(NB[k]); fz(); sa(" = ");
            fa(); sa("1"); fm(); sa("j*"); sn(w); sa(" 1/s*"); sv(e->v, "F"); fz(); sa(" = "); sZ(C(0, -1 / (w * e->v))); emit(o, L_TEXT);
        }
    }
}

static void leistung_zeilen(out_t *o, const schaltung_t *s, const sres_t *r)
{
    short ks[SC_NE];
    int n = sortiert(s, ks);
    double Pab = 0, Pauf = 0;
    char z[12];
    put(o, L_HEAD, "Spannungen und Leistungen");
    for (int i = 0; i < n; i++) {
        int k = ks[i], t = s->e[k].t;
        cx_t I = r->I[k], U = r->U[k];
        double P = sc_leistung(r, k);
        if (P > 0) Pauf += P; else Pab -= P;
        sb0();
        if ((t == T_R || t == T_P) && !s->ac) {
            sa("U("); sa(NB[k]); sa(") = "); sa(NB[k]); sa("*I = "); sv(r->Z[k].re, "Ohm"); sa("*"); sv(eabs(I.re), "A");
            sa(" = "); sv(eabs(U.re), "V"); emit(o, L_TEXT);
            sb0(); sa("   P("); sa(NB[k]); sa(") = U*I = "); sv(P, "W"); emit(o, L_TEXT);
        } else if (s->ac && (t == T_R || t == T_P || t == T_L || t == T_C)) {
            zsym(s, k, z);
            sa("U("); sa(NB[k]); sa(") = "); sa(z); sa("*I = "); sZ(r->Z[k]); sa("*"); scx(I, "A", 1, 1); sa(" = "); sU(U); emit(o, L_TEXT);
            if (t == T_R || t == T_P) { sb0(); sa("   P("); sa(NB[k]); sa(") = |I|^2*"); sa(NB[k]); sa(" = "); sv(P, "W"); emit(o, L_TEXT); }
        } else if (t == T_L) { sa("U("); sa(NB[k]); sa(") = 0 (wie Draht), I = "); sv(eabs(I.re), "A"); emit(o, L_TEXT); }
        else if (t == T_C) { sa("U("); sa(NB[k]); sa(") = "); if (r->Uok[k]) sv(eabs(U.re), "V"); else sa("?"); sa(" (C geladen, I = 0)"); emit(o, L_TEXT); }
        else if (t == T_D) {
            sa("U_AK("); sa(NB[k]); sa(") = "); if (r->Uok[k]) sv(U.re * s->e[k].dir, "V"); else sa("?");
            if (!r->on[k]) sa(" (sperrt)");
            sa(", P = "); sv(P, "W"); emit(o, L_TEXT);
        } else if (t == T_U) {
            sa(NB[k]); sa(": P = "); sa(NB[k]); sa("*I = "); sv(eabs(s->e[k].v), "V"); sa("*"); sv(cbetr(I), "A"); sa(" = "); sv(eabs(P), "W");
            sa(P <= 0 ? " (gibt ab)" : " (nimmt auf)"); emit(o, L_TEXT);
        } else if (t == T_I) {
            sa("U("); sa(NB[k]); sa(") = "); if (r->Uok[k]) sU(U); else sa("?"); sa(", P = "); sv(eabs(P), "W");
            sa(P <= 0 ? " (gibt ab)" : " (nimmt auf)"); emit(o, L_TEXT);
        }
    }
    sb0(); sa("Kontrolle: abgegeben "); sv(Pab, "W"); sa(" = aufgenommen "); sv(Pauf, "W"); emit(o, L_INFO);
}

/* ------------------------------------------------------------------ */
/* Maschenstromverfahren mit Rechenweg                                  */
/* ------------------------------------------------------------------ */
static void unbek_name(const sres_t *r, int q, char *b)
{
    if (q < r->M) mI(q, b);
    else { strcpy(b, "U("); strcat(b, NB[r->isk[q - r->M]]); strcat(b, ")"); }
}
static void masche_zeilen(out_t *o, const schaltung_t *s, const sres_t *r)
{
    short ks[SC_NE];
    int nk = sortiert(s, ks), M = r->M, n = r->n;
    char t[48], u[24];
    notizen(o, s, r);
    ac_zeilen(o, s);
    if (M == 0) { put(o, L_TEXT, "Keine geschlossene Masche -> es fliesst kein Strom."); return; }
    put(o, L_HEAD, "Maschen (Umlauf im Uhrzeigersinn, Bild: F1)");
    for (int m = 0; m < M; m++) {
        int c = 0;
        sb0(); roem(m, t); sa(t); sa(": ");
        for (int i = 0; i < nk; i++) if (ent_von(r, ks[i], m)) { if (c++) sa(", "); sa(NB[ks[i]]); }
        if (!c) sa("nur Draht");
        emit(o, L_TEXT);
    }
    put(o, L_HEAD, "Maschengleichungen (Summe R*I = Summe Uq)");
    for (int m = 0; m < M; m++) {
        sb0(); roem(m, t); sa(t); sa(": ");
        if (r->fix[m]) {
            int k = r->fixk[m];
            mI(m, t); sa(t); sa(" = "); if (r->fixs[m] * s->e[k].dir < 0) sa("-");
            sa(NB[k]); sa("   (Stromquelle am Rand)"); emit(o, L_FORMULA); continue;
        }
        int erst = 1;
        for (int q = 0; q < M; q++) {
            int cnt = 0, sg0 = 0, gleich = 1;
            for (int i = 0; i < nk; i++) {
                int k = ks[i];
                if (r->kind[k] != 1 || cnull(r->Z[k])) continue;
                int sr = ent_von(r, k, m), sq = ent_von(r, k, q);
                if (!sr || !sq) continue;
                if (!cnt) sg0 = sr * sq; else if (sr * sq != sg0) gleich = 0;
                cnt++;
            }
            if (!cnt) continue;
            char g[140];
            g[0] = 0;
            int e2 = 1;
            if (cnt > 1) strcat(g, "(");
            for (int i = 0; i < nk; i++) {
                int k = ks[i];
                if (r->kind[k] != 1 || cnull(r->Z[k])) continue;
                int sr = ent_von(r, k, m), sq = ent_von(r, k, q);
                if (!sr || !sq) continue;
                zsym(s, k, u);
                if (!e2) strcat(g, (gleich || sr * sq > 0) ? " + " : " - ");
                else if (!gleich && sr * sq < 0) strcat(g, "-");
                strcat(g, u);
                e2 = 0;
                if (strlen(g) > 100) break;
            }
            if (cnt > 1) strcat(g, ")");
            strcat(g, "*");
            mI(q, u); strcat(g, u);
            sglied(&erst, gleich ? sg0 : 1, g);
        }
        for (int z = 0; z < r->K; z++) { int sr = ent_von(r, r->isk[z], m); if (sr) { unbek_name(r, M + z, u); sglied(&erst, -sr, u); } }
        if (erst) sa("0");
        sa(" = ");
        int e3 = 1;
        for (int i = 0; i < nk; i++) {
            int k = ks[i], sr = ent_von(r, k, m);
            if (!sr) continue;
            if (s->e[k].t == T_U) sglied(&e3, sr * s->e[k].dir, NB[k]);
            if (s->e[k].t == T_D && r->on[k]) { strcpy(u, "U_F"); itos(s->e[k].n, u + 3); sglied(&e3, -sr * s->e[k].dir, u); }
        }
        if (e3) sa("0");
        emit(o, L_FORMULA);
    }
    for (int z = 0; z < r->K; z++) {
        int k = r->isk[z], erst = 1;
        sb0(); sa(NB[k]); sa(": ");
        for (int i = 0; i < r->nent[k]; i++) { mI(r->er[k][i], u); sglied(&erst, r->es[k][i], u); }
        sa(" = "); sa(NB[k]); sa("  (Stromquelle)"); emit(o, L_FORMULA);
    }
    put(o, L_HEAD, "Werte einsetzen");
    for (int i = 0; i < n; i++) {
        sb0();
        if (i < M) roem(i, t); else strcpy(t, NB[r->isk[i - M]]);
        sa(t); sa(": ");
        if (i < M && r->fix[i]) { mI(i, t); sa(t); sa(" = "); sI(r->b[i]); emit(o, L_TEXT); continue; }
        int erst = 1;
        for (int q = 0; q < n; q++) {
            cx_t a = r->A[i][q];
            if (cbetr(a) < 1e-18) continue;
            char g[80];
            unbek_name(r, q, u);
            if (i >= M || q >= M) { sglied(&erst, a.re < 0 ? -1 : 1, u); continue; }
            if (reell(a)) { efmt(eabs(a.re), "Ohm", g); strcat(g, "*"); strcat(g, u); sglied(&erst, a.re < 0 ? -1 : 1, g); }
            else { sc_cfmt(a, "Ohm", 0, g); strcat(g, "*"); strcat(g, u); sglied(&erst, 1, g); }
        }
        if (erst) sa("0");
        sa(" = ");
        if (i >= M) sI(r->b[i]); else sU(r->b[i]);
        emit(o, L_TEXT);
    }
    put(o, L_HEAD, "Loesen");
    int real = !s->ac && r->K == 0;
    for (int m = 0; m < M; m++) if (r->fix[m]) real = 0;
    double am[3][3], bm[3], D = 0;
    if (real && n <= 3) {
        for (int i = 0; i < n; i++) { bm[i] = r->b[i].re; for (int j = 0; j < n; j++) am[i][j] = r->A[i][j].re; }
        D = n == 1 ? am[0][0] : n == 2 ? am[0][0] * am[1][1] - am[0][1] * am[1][0]
            : am[0][0] * (am[1][1] * am[2][2] - am[1][2] * am[2][1]) - am[0][1] * (am[1][0] * am[2][2] - am[1][2] * am[2][0])
              + am[0][2] * (am[1][0] * am[2][1] - am[1][1] * am[2][0]);
    }
    if (real && n == 1 && eabs(D) > 1e-15) {
        mI(0, t); sb0(); sa(t); sa(" = "); fa(); sU(r->b[0]); fm(); sZ(r->A[0][0]); fz(); sa(" = "); sI(r->x[0]); emit(o, L_RESULT);
    } else if (real && (n == 2 || n == 3) && eabs(D) > 1e-15) {
        put(o, L_INFO, "Cramersche Regel (Zahlen ohne Einheit: Ohm und V)");
        sb0(); sa("D = ");
        if (n == 2) { sk(am[0][0]); sa("*"); sk(am[1][1]); sa(" - "); sk(am[0][1]); sa("*"); sk(am[1][0]); sa(" = "); }
        sn(D); if (n == 3) sa("  (Regel von Sarrus)");
        emit(o, L_TEXT);
        for (int q = 0; q < n; q++) {
            double aq[3][3], Dq;
            for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) aq[i][j] = j == q ? bm[i] : am[i][j];
            Dq = n == 2 ? aq[0][0] * aq[1][1] - aq[0][1] * aq[1][0]
                 : aq[0][0] * (aq[1][1] * aq[2][2] - aq[1][2] * aq[2][1]) - aq[0][1] * (aq[1][0] * aq[2][2] - aq[1][2] * aq[2][0])
                   + aq[0][2] * (aq[1][0] * aq[2][1] - aq[1][1] * aq[2][0]);
            roem(q, u);
            sb0(); sa("D_"); sa(u); sa(" = ");
            if (n == 2) { sk(aq[0][0]); sa("*"); sk(aq[1][1]); sa(" - "); sk(aq[0][1]); sa("*"); sk(aq[1][0]); sa(" = "); }
            sn(Dq); emit(o, L_TEXT);
            mI(q, t);
            sb0(); sa("  "); sa(t); sa(" = "); fa(); sa("D_"); sa(u); fm(); sa("D"); fz(); sa(" = "); fa(); sn(Dq); fm(); sn(D); fz();
            sa(" = "); sI(r->x[q]); emit(o, L_RESULT);
        }
    } else {
        put(o, L_INFO, "Gleichungssystem loesen (Gauss oder EQUA):");
        for (int q = 0; q < n; q++) {
            unbek_name(r, q, u);
            sb0(); sa("  "); sa(u); sa(" = "); if (q < M) sI(r->x[q]); else sU(r->x[q]); emit(o, L_RESULT);
        }
    }
    if (r->frei > 0) put(o, L_INFO, "(Masche nur aus Draht: Strom beliebig, 0 gesetzt)");
    put(o, L_HEAD, "Zweigstroeme (Summe der Maschenstroeme)");
    if (s->ac) put(o, L_INFO, "Bezug: waagrecht nach rechts, senkrecht nach unten");
    for (int i = 0; i < nk; i++) {
        int k = ks[i];
        sb0(); sa("I("); sa(NB[k]); sa(") = ");
        if (!r->kind[k]) { sa(s->e[k].t == T_C ? "0   (C bei DC offen)" : "0   (Diode sperrt)"); emit(o, L_TEXT); continue; }
        if (!r->nent[k]) { sa("0   (kein geschlossener Kreis)"); emit(o, L_TEXT); continue; }
        int erst = 1;
        for (int j = 0; j < r->nent[k]; j++) { mI(r->er[k][j], u); sglied(&erst, r->es[k][j], u); }
        if (r->nent[k] > 1) {
            sa(" = ");
            erst = 1;
            for (int j = 0; j < r->nent[k]; j++) { char g[48]; sc_cfmt(r->x[(int)r->er[k][j]], "A", 1, g);
                if (g[0] == '-') { char h[52]; strcpy(h, "("); strcat(h, g); strcat(h, ")"); sglied(&erst, r->es[k][j], h); }
                else sglied(&erst, r->es[k][j], g); }
        }
        cx_t v = r->I[k];
        sa(" = ");
        if (!s->ac) {
            sv(v.re, "A");
            if (v.re < -1e-15) { sa(" -> "); sv(-v.re, "A"); sa(" "); sa(richtung(k, 0)); }
            else if (v.re > 1e-15) { sa(" "); sa(richtung(k, 1)); }
        } else sI(v);
        emit(o, L_TEXT);
    }
    leistung_zeilen(o, s, r);
}

static int x_unbek_kopf(out_t *o, schaltung_t *s);   /* vorne: Unbekannte */

int sc_masche(out_t *o, schaltung_t *s)
{
    if (x_unbek_kopf(o, s)) return 1;
    namen(s);
    if (sc_loese(s, &RES)) { put(o, L_RESULT, FEHLER); return 1; }
    kopf_f(o, s, "Maschenstromverfahren");
    masche_zeilen(o, s, &RES);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Reihe / parallel zusammenfassen                                      */
/* ------------------------------------------------------------------ */
typedef struct { char sym[16]; cx_t Z, U, I; short n1, n2, a, b, k; char typ; } spn_t;
#define SPMAX 200
static spn_t SPN[SPMAX];
static int nSPN, SPCAP;
static short LIVE[SPMAX], DEAD[SPMAX];
static int nLIVE, nDEAD;
static short NUF[SC_NN];
static int nfind(int x) { while (NUF[x] != x) { NUF[x] = NUF[NUF[x]]; x = NUF[x]; } return x; }
static void nverb(int a, int b) { a = nfind(a); b = nfind(b); if (a != b) NUF[a] = (short)b; }
typedef struct { int k, n1, n2; } src_t;
static src_t SRC[8];
static int nSRC;
static char NOTE[12][64];
static int nNOTE;
static void notiz(const char *a, const char *b) { if (nNOTE < 12) { NOTE[nNOTE][0] = 0; strncat(NOTE[nNOTE], a, 30); strncat(NOTE[nNOTE], b, 32); nNOTE++; } }

/* mode 0 = Teiler (Quellen bleiben), 1 = Ri (Quellen = 0). Rueckgabe 1 = Diode */
static int sp_bauen(const schaltung_t *s, int mode)
{
    double w = 2 * PI * s->f;
    int hatC = 0, sonst = 0;
    for (int k = 0; k < SC_NE; k++) { int t = s->e[k].t; if (t == T_C) hatC = 1; if (t == T_R || t == T_P || t == T_D || t == T_I) sonst = 1; }
    SPCAP = !s->ac && hatC && !sonst;
    for (int p = 0; p < SC_NN; p++) NUF[p] = (short)p;
    nSPN = nLIVE = nDEAD = nSRC = nNOTE = 0;
    if (SPCAP) notiz("Nur Kondensatoren: Reihe -> 1/C addieren,", " parallel -> C addieren");
    for (int k = 0; k < SC_NE; k++) {
        const sel_t *e = &s->e[k];
        int a, b;
        sc_enden(k, &a, &b);
        if (e->t == T_W) nverb(a, b);
        else if (e->t == T_D) return 1;
        else if (e->t == T_L && !s->ac) { nverb(a, b); notiz(NB[k], ": Gleichstrom -> wie Draht"); }
        else if (e->t == T_U && mode == 1) { nverb(a, b); notiz(NB[k], " -> Kurzschluss (Quelle = 0)"); }
    }
    short ks[SC_NE];
    int n = sortiert(s, ks);
    for (int i = 0; i < n; i++) {
        int k = ks[i];
        const sel_t *e = &s->e[k];
        int a, b;
        sc_enden(k, &a, &b);
        cx_t Z;
        int blatt = 1;
        switch (e->t) {
        case T_R: Z = C(e->v, 0); break;
        case T_P: Z = C(pv(e), 0); break;
        case T_L: if (!s->ac) blatt = 0; else Z = C(0, w * e->v); break;
        case T_C:
            if (SPCAP) Z = C(1 / e->v, 0);
            else if (!s->ac) { blatt = 0; notiz(NB[k], ": Gleichstrom -> offen (kein Strom)"); }
            else Z = C(0, -1 / (w * e->v));
            break;
        case T_U: case T_I:
            blatt = 0;
            if (mode == 1) { if (e->t == T_I) notiz(NB[k], " -> offen (Quelle = 0)"); }
            else if (nSRC < 8) { SRC[nSRC].k = k; SRC[nSRC].n1 = nfind(a); SRC[nSRC].n2 = nfind(b); nSRC++; }
            break;
        default: blatt = 0;
        }
        if (!blatt || nSPN >= SPMAX) continue;
        spn_t *p = &SPN[nSPN];
        memset(p, 0, sizeof *p);
        zsym(s, k, p->sym);
        p->Z = Z; p->n1 = (short)nfind(a); p->n2 = (short)nfind(b); p->k = (short)k; p->typ = 0;
        LIVE[nLIVE++] = (short)nSPN++;
    }
    for (int i = 0; i < n; i++) {
        const sel_t *e = &s->e[ks[i]];
        if (e->t == T_P && !e->part) {
            char t[64], v[24];
            sc_name_basis(s, ks[i], t); strcat(t, ": a = (1-k)*R = "); efmt(pv(e), "Ohm", v); strcat(t, v);
            strcat(t, ", b = k*R = "); efmt(e->k * e->v, "Ohm", v); strcat(t, v);
            if (nNOTE < 12) { strcpy(NOTE[nNOTE++], t); }
        }
    }
    return 0;
}
static void blaetter(int i, int *typ, int *nums, int *cnt)
{
    spn_t *p = &SPN[i];
    (void)typ;
    if (!p->typ) { if (*cnt < 40) nums[(*cnt)++] = p->k; return; }
    blaetter(p->a, typ, nums, cnt);
    blaetter(p->b, typ, nums, cnt);
}
static const schaltung_t *SPS;      /* Schaltung der Zusammenfassung */
static int ZC;
static void sp_name(int a, int b, char *out)
{
    int nums[40], cnt = 0, typ = 0;
    blaetter(a, &typ, nums, &cnt);
    blaetter(b, &typ, nums, &cnt);
    for (int T = 0; T < 2; T++) {
        int t = T ? T_C : T_R, alle = 1, gross = 0, nn[40];
        if (t == T_C && SPS->ac) continue;
        for (int i = 0; i < cnt; i++) { if (SPS->e[nums[i]].t != t) alle = 0; nn[i] = SPS->e[nums[i]].n; if (nn[i] >= 10) gross = 1; }
        if (!alle) continue;
        for (int i = 1; i < cnt; i++) { int v = nn[i], j = i - 1; while (j >= 0 && nn[j] > v) { nn[j + 1] = nn[j]; j--; } nn[j + 1] = v; }
        out[0] = (char)(t == T_R ? 'R' : 'C'); out[1] = 0;
        for (int i = 0; i < cnt && strlen(out) < 12; i++) { char z[8]; if (gross && i) strcat(out, ","); itos(nn[i], z); strcat(out, z); }
        return;
    }
    if (!SPS->ac) { out[0] = 'R'; out[1] = (char)('a' + ZC++ % 26); out[2] = 0; return; }
    out[0] = 'Z'; itos(++ZC, out + 1);
}
static void sfe(int i)               /* Wert eines Knotens: Impedanz oder Kapazitaet */
{
    if (SPCAP) sv(1 / SPN[i].Z.re, "F"); else sZ(SPN[i].Z);
}
static void sfeplus(int i) { if (SPCAP) { sa(" + "); sfe(i); } else sZplus(SPN[i].Z); }

static void lebend_weg(int i) { for (int j = 0; j < nLIVE; j++) if (LIVE[j] == i) { LIVE[j] = LIVE[--nLIVE]; return; } }
static void tot(int i) { if (nDEAD < SPMAX) DEAD[nDEAD++] = (short)i; lebend_weg(i); }

/* Rueckgabe: Index der Wurzel, -1 = offen, -2 = nicht zerlegbar */
static int sp_reduzieren(out_t *o, int T1, int T2)
{
    int st = 0;
    ZC = 0;
    for (int guard = 0; guard < 400; guard++) {
        int e = -1;
        for (int j = 0; j < nLIVE; j++) if (SPN[LIVE[j]].n1 == SPN[LIVE[j]].n2) { e = LIVE[j]; break; }
        if (e >= 0) { tot(e); sb0(); sa(SPN[e].sym); sa(": beide Enden am gleichen Punkt -> U = 0, I = 0"); emit(o, L_TEXT); continue; }
        short deg[SC_NN];
        memset(deg, 0, sizeof deg);
        for (int j = 0; j < nLIVE; j++) { deg[SPN[LIVE[j]].n1]++; deg[SPN[LIVE[j]].n2]++; }
        for (int j = 0; j < nLIVE && e < 0; j++) {
            spn_t *p = &SPN[LIVE[j]];
            if ((deg[p->n1] == 1 && p->n1 != T1 && p->n1 != T2) || (deg[p->n2] == 1 && p->n2 != T1 && p->n2 != T2)) e = LIVE[j];
        }
        if (e >= 0) { tot(e); sb0(); sa(SPN[e].sym); sa(SPCAP ? " haengt offen -> Q = 0" : " haengt offen -> I = 0"); emit(o, L_TEXT); continue; }
        if (nSPN >= SPMAX) break;
        int pa = -1, pb = -1;
        for (int i = 0; i < nLIVE && pa < 0; i++) for (int j = i + 1; j < nLIVE; j++) {
            spn_t *p = &SPN[LIVE[i]], *q = &SPN[LIVE[j]];
            if ((p->n1 == q->n1 && p->n2 == q->n2) || (p->n1 == q->n2 && p->n2 == q->n1)) { pa = LIVE[i]; pb = LIVE[j]; break; }
        }
        if (pa >= 0) {
            spn_t *p = &SPN[pa], *q = &SPN[pb], *ne = &SPN[nSPN];
            cx_t sum = cadd(p->Z, q->Z);
            memset(ne, 0, sizeof *ne);
            ne->Z = cbetr(sum) < 1e-12 * (cbetr(p->Z) + cbetr(q->Z)) ? C(1e30, 0) : cdiv(cmul(p->Z, q->Z), sum);
            ne->n1 = p->n1; ne->n2 = p->n2; ne->a = (short)pa; ne->b = (short)pb; ne->typ = 'p';
            sp_name(pa, pb, ne->sym);
            char z[8];
            itos(++st, z);
            sb0(); sa(z); sa(". "); sa(p->sym); sa(" und "); sa(q->sym); sa(" parallel:"); emit(o, L_TEXT);
            sb0(); sa("   "); sa(ne->sym); sa(" = ");
            if (SPCAP) { sa(p->sym); sa(" + "); sa(q->sym); sa(" = "); sfe(pa); sa(" + "); sfe(pb); }
            else { fa(); sa(p->sym); sa("*"); sa(q->sym); fm(); sa(p->sym); sa(" + "); sa(q->sym); fz(); sa(" = ");
                   fa(); sfe(pa); sa("*"); sfe(pb); fm(); sfe(pa); sfeplus(pb); fz(); }
            sa(" = "); sfe(nSPN); emit(o, L_TEXT);
            lebend_weg(pa); lebend_weg(pb);
            LIVE[nLIVE++] = (short)nSPN++;
            continue;
        }
        int v = -1;
        for (int p = 0; p < SC_NN && v < 0; p++) if (deg[p] == 2 && p != T1 && p != T2) v = p;
        if (v >= 0) {
            for (int j = 0; j < nLIVE; j++) { spn_t *p = &SPN[LIVE[j]]; if (p->n1 == v || p->n2 == v) { if (pa < 0) pa = LIVE[j]; else { pb = LIVE[j]; break; } } }
            spn_t *p = &SPN[pa], *q = &SPN[pb], *ne = &SPN[nSPN];
            memset(ne, 0, sizeof *ne);
            ne->Z = cadd(p->Z, q->Z);
            ne->n1 = p->n1 == v ? p->n2 : p->n1; ne->n2 = q->n1 == v ? q->n2 : q->n1;
            ne->a = (short)pa; ne->b = (short)pb; ne->typ = 's';
            sp_name(pa, pb, ne->sym);
            char z[8];
            itos(++st, z);
            sb0(); sa(z); sa(". "); sa(p->sym); sa(" und "); sa(q->sym); sa(" in Reihe:"); emit(o, L_TEXT);
            sb0(); sa("   "); sa(ne->sym); sa(" = ");
            if (SPCAP) { fa(); sa(p->sym); sa("*"); sa(q->sym); fm(); sa(p->sym); sa(" + "); sa(q->sym); fz(); sa(" = ");
                         fa(); sfe(pa); sa("*"); sfe(pb); fm(); sfe(pa); sa(" + "); sfe(pb); fz(); }
            else { sa(p->sym); sa(" + "); sa(q->sym); sa(" = "); sfe(pa); sfeplus(pb); }
            sa(" = "); sfe(nSPN); emit(o, L_TEXT);
            lebend_weg(pa); lebend_weg(pb);
            LIVE[nLIVE++] = (short)nSPN++;
            continue;
        }
        break;
    }
    if (nLIVE == 1) { spn_t *p = &SPN[LIVE[0]]; if ((p->n1 == T1 && p->n2 == T2) || (p->n1 == T2 && p->n2 == T1)) return LIVE[0]; }
    if (nLIVE == 0) return -1;
    return -2;
}

static void sp_runter(out_t *o, int i, cx_t U, cx_t I)
{
    spn_t *e = &SPN[i];
    e->U = U; e->I = I;
    if (!e->typ) return;
    int a = e->a, c = e->b;
    cx_t S = cadd(SPN[a].Z, SPN[c].Z);
    if (e->typ == 's') {
        cx_t Ua = cmul(U, cdiv(SPN[a].Z, S)), Ub = csub(U, Ua);
        sb0(); sa(e->sym); sa(" = "); sa(SPN[a].sym); sa(" + "); sa(SPN[c].sym); sa(SPCAP ? ": Reihe -> gleiche Ladung " : ": Reihe -> gleicher Strom ");
        if (SPCAP) sv(I.re, "As"); else sI(I);
        emit(o, L_TEXT);
        sb0(); sa("  Spannungsteiler: U("); sa(SPN[a].sym); sa(") = U("); sa(e->sym); sa(")*");
        fa(); sa(SPCAP ? SPN[c].sym : SPN[a].sym); fm(); sa(SPN[a].sym); sa(" + "); sa(SPN[c].sym); fz(); emit(o, L_FORMULA);
        sb0(); sa("     = "); scx(U, "V", 1, 1); sa("*"); fa(); sfe(SPCAP ? c : a); fm(); sfe(a); sfeplus(c); fz(); sa(" = "); sU(Ua); emit(o, L_TEXT);
        sb0(); sa("  U("); sa(SPN[c].sym); sa(") = U("); sa(e->sym); sa(") - U("); sa(SPN[a].sym); sa(") = "); sU(U); sa(" - "); scx(Ua, "V", 1, 1);
        sa(" = "); sU(Ub); emit(o, L_TEXT);
        sp_runter(o, a, Ua, I);
        sp_runter(o, c, Ub, I);
    } else {
        cx_t Ia = cmul(I, cdiv(SPN[c].Z, S)), Ib = csub(I, Ia);
        sb0(); sa(e->sym); sa(" = "); sa(SPN[a].sym); sa(" || "); sa(SPN[c].sym); sa(": parallel -> gleiche Spannung "); sU(U); emit(o, L_TEXT);
        if (SPCAP) {
            sb0(); sa("  Ladungsteiler: Q("); sa(SPN[a].sym); sa(") = Q("); sa(e->sym); sa(")*");
            fa(); sa(SPN[a].sym); fm(); sa(SPN[a].sym); sa(" + "); sa(SPN[c].sym); fz(); emit(o, L_FORMULA);
            sb0(); sa("     = "); sv(I.re, "As"); sa("*"); fa(); sfe(a); fm(); sfe(a); sa(" + "); sfe(c); fz(); sa(" = "); sv(Ia.re, "As"); emit(o, L_TEXT);
            sb0(); sa("  Q("); sa(SPN[c].sym); sa(") = "); sv(I.re, "As"); sa(" - "); sv(Ia.re, "As"); sa(" = "); sv(Ib.re, "As"); emit(o, L_TEXT);
        } else {
            sb0(); sa("  Stromteiler: I("); sa(SPN[a].sym); sa(") = I("); sa(e->sym); sa(")*");
            fa(); sa(SPN[c].sym); fm(); sa(SPN[a].sym); sa(" + "); sa(SPN[c].sym); fz(); emit(o, L_FORMULA);
            sb0(); sa("     = "); scx(I, "A", 1, 1); sa("*"); fa(); sfe(c); fm(); sfe(a); sfeplus(c); fz(); sa(" = "); sI(Ia); emit(o, L_TEXT);
            sb0(); sa("  I("); sa(SPN[c].sym); sa(") = I("); sa(e->sym); sa(") - I("); sa(SPN[a].sym); sa(") = "); sI(I); sa(" - "); scx(Ia, "A", 1, 1);
            sa(" = "); sI(Ib); emit(o, L_TEXT);
        }
        sp_runter(o, a, U, Ia);
        sp_runter(o, c, U, Ib);
    }
}
static int BL[SPMAX];
static int nBL;
static void sammle(int i, int null)
{
    if (!SPN[i].typ) { if (null) { SPN[i].U = C(0, 0); SPN[i].I = C(0, 0); } if (nBL < SPMAX) BL[nBL++] = i; return; }
    sammle(SPN[i].a, null);
    sammle(SPN[i].b, null);
}

/* sub = 1: Teil eines anderen Rechenwegs (Ueberschriften a) b) c) d)) */
static int teiler_zeilen(out_t *o, const schaltung_t *s, int sub)
{
    static const char *P1[4] = { "1)", "2)", "3)", "4)" }, *P2[4] = { "a)", "b)", "c)", "d)" };
    const char **P = sub ? P2 : P1;
    SPS = s;
    if (sp_bauen(s, 0)) { put(o, L_RESULT, "Mit Dioden geht das nicht (nichtlinear) -> Maschensatz."); return 1; }
    if (nSRC != 1) {
        sb0(); sa("Teiler geht nur mit genau 1 Quelle (hier "); si(nSRC); sa(")."); emit(o, L_RESULT);
        put(o, L_INFO, "-> Maschensatz oder Ersatzquelle nutzen.");
        return 1;
    }
    int k = SRC[0].k;
    const sel_t *el = &s->e[k];
    int T1 = el->dir > 0 ? SRC[0].n2 : SRC[0].n1, T2 = el->dir > 0 ? SRC[0].n1 : SRC[0].n2;
    sb0(); sa("Quelle: "); sa(NB[k]); sa(" = "); sv(el->v, EINH[(int)el->t]); emit(o, L_TEXT);
    for (int i = 0; i < nNOTE; i++) put(o, L_INFO, NOTE[i]);
    ac_zeilen(o, s);
    if (T1 == T2) { sb0(); sa(NB[k]); sa(" ist ueber Draht kurzgeschlossen!"); emit(o, L_RESULT); return 1; }
    sb0(); sa(P[0]); sa(" Zusammenfassen (von "); sa(NB[k]); sa(" aus gesehen)"); emit(o, L_HEAD);
    int root = sp_reduzieren(o, T1, T2);
    if (root == -1) { sb0(); sa("Kein geschlossener Stromkreis an "); sa(NB[k]); sa(" -> I = 0"); emit(o, L_RESULT); return 1; }
    if (root < 0) { put(o, L_RESULT, "Weiter geht es nicht nur mit Reihe/Parallel"); put(o, L_INFO, "(z.B. Brueckenschaltung) -> Masche oder Ersatz."); return 1; }
    const char *Rg = SPCAP ? "Cges" : s->ac ? "Zges" : "Rges";
    sb0(); sa(Rg); sa(" = "); sa(SPN[root].sym); sa(" = "); sfe(root); emit(o, L_RESULT);
    cx_t U, I;
    if (SPCAP) {
        U = C(el->v, 0); I = C(el->v / SPN[root].Z.re, 0);
        sb0(); sa(P[1]); sa(" Gesamtladung"); emit(o, L_HEAD);
        sb0(); sa("Qges = "); sa(NB[k]); sa("*Cges = "); sU(U); sa("*"); sfe(root); sa(" = "); sv(I.re, "As"); emit(o, L_RESULT);
    } else if (el->t == T_U) {
        U = C(el->v, 0); I = cdiv(U, SPN[root].Z);
        sb0(); sa(P[1]); sa(" Gesamtstrom"); emit(o, L_HEAD);
        sb0(); sa("Iges = "); fa(); sa(NB[k]); fm(); sa(Rg); fz(); sa(" = "); fa(); sU(U); fm(); sfe(root); fz(); sa(" = "); sI(I); emit(o, L_RESULT);
    } else {
        I = C(el->v, 0); U = cmul(I, SPN[root].Z);
        sb0(); sa(P[1]); sa(" Gesamtspannung"); emit(o, L_HEAD);
        sb0(); sa("Uges = "); sa(NB[k]); sa("*"); sa(Rg); sa(" = "); sI(I); sa("*"); sfe(root); sa(" = "); sU(U); emit(o, L_RESULT);
    }
    sb0(); sa(P[2]); sa(SPCAP ? " Aufteilen mit Spannungs-/Ladungsteiler" : " Aufteilen mit Spannungs-/Stromteiler"); emit(o, L_HEAD);
    sp_runter(o, root, U, I);
    if (!SPN[root].typ) { sb0(); sa("Nur ein Bauteil: U = "); sU(U); sa(", I = "); sI(I); emit(o, L_TEXT); }
    sb0(); sa(P[3]); sa(" Ergebnis je Bauteil"); emit(o, L_HEAD);
    nBL = 0;
    sammle(root, 0);
    for (int i = 0; i < nDEAD; i++) sammle(DEAD[i], 1);
    for (int i = 1; i < nBL; i++) {   /* nach Bauteil sortieren */
        int v = BL[i], j = i - 1;
        while (j >= 0) {
            const sel_t *a = &s->e[SPN[BL[j]].k], *b = &s->e[SPN[v].k];
            int c = ORDT[(int)a->t] - ORDT[(int)b->t];
            if (!c) c = a->n - b->n;
            if (!c) c = a->part - b->part;
            if (c <= 0) break;
            BL[j + 1] = BL[j];
            j--;
        }
        BL[j + 1] = v;
    }
    for (int i = 0; i < nBL; i++) {
        spn_t *e = &SPN[BL[i]];
        const sel_t *l = &s->e[e->k];
        sb0(); sa(NB[e->k]); sa(": U = "); sU(e->U);
        if (SPCAP) { sa(", Q = "); sv(e->I.re, "As"); sa(", W = "); sv(0.5 * l->v * e->U.re * e->U.re, "J"); }
        else { sa(", I = "); sI(e->I); if (l->t == T_R || l->t == T_P) { double a = cbetr(e->I); sa(", P = "); sv(a * a * e->Z.re, "W"); } }
        emit(o, L_TEXT);
    }
    return 0;
}

int sc_teiler(out_t *o, schaltung_t *s)
{
    if (x_unbek_kopf(o, s)) return 1;
    namen(s);
    kopf_f(o, s, "Ersatzwiderstand und Teiler");
    int r = teiler_zeilen(o, s, 0);
    if (sc_loese(s, &RES)) RES.M = -1;
    return r;
}

/* ------------------------------------------------------------------ */
/* Ersatzquelle                                                         */
/* ------------------------------------------------------------------ */
static cx_t YM[SC_MAXU][SC_MAXU];
static int knoten_z(int T1, int T2, cx_t *Z)       /* Impedanz zwischen T1 und T2 (Knotenrechnung) */
{
    short id[SC_NN];
    int n = 0;
    for (int p = 0; p < SC_NN; p++) id[p] = -1;
    for (int j = 0; j < nSPN; j++) {
        if (SPN[j].typ) continue;
        int ab[2] = { SPN[j].n1, SPN[j].n2 };
        for (int t = 0; t < 2; t++) if (ab[t] != T1 && id[ab[t]] < 0) { if (n >= SC_MAXU) return 1; id[ab[t]] = (short)n++; }
    }
    if (id[T2] < 0) return 1;
    cx_t b[SC_MAXU], x[SC_MAXU];
    for (int i = 0; i < n; i++) { b[i] = C(0, 0); for (int j = 0; j < n; j++) YM[i][j] = C(0, 0); }
    for (int j = 0; j < nSPN; j++) {
        spn_t *p = &SPN[j];
        if (p->typ || p->n1 == p->n2) continue;
        cx_t y = cdiv(C(1, 0), p->Z);
        int a = id[p->n1], c = id[p->n2];
        if (a >= 0) YM[a][a] = cadd(YM[a][a], y);
        if (c >= 0) YM[c][c] = cadd(YM[c][c], y);
        if (a >= 0 && c >= 0) { YM[a][c] = csub(YM[a][c], y); YM[c][a] = csub(YM[c][a], y); }
    }
    b[id[T2]] = C(1, 0);
    if (gauss(n, YM, b, x, NULL)) return 1;
    *Z = x[id[T2]];
    return 0;
}
static int quellen_p(const schaltung_t *s, const sres_t *r, double *Pq)
{
    *Pq = 0;
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t == T_U || s->e[k].t == T_I) *Pq -= sc_leistung(r, k);
    return *Pq > 0;
}

/* ---------- Formeln mit Bauteilnamen (Ersatzquelle) ---------- */
static short SPPAR[SPMAX];
static void sp_eltern(int i, int par) { SPPAR[i] = (short)par; if (SPN[i].typ) { sp_eltern(SPN[i].a, i); sp_eltern(SPN[i].b, i); } }
/* Teilbaum als Formel: Reihe "+", parallel "||" (bindet staerker), Reihe in Parallel geklammert */
static void sp_expr(int i, char *b, int n, int inpar)
{
    spn_t *p = &SPN[i];
    size_t l = strlen(b);
    if ((int)l >= n - 8) return;
    if (!p->typ) { strncat(b, p->sym, n - l - 1); return; }
    int kl = inpar && p->typ == 's';
    if (kl) strcat(b, "(");
    sp_expr(p->a, b, n, p->typ == 'p');
    strncat(b, p->typ == 'p' ? "||" : " + ", n - strlen(b) - 1);
    sp_expr(p->b, b, n, p->typ == 'p');
    if (kl && (int)strlen(b) < n - 1) strcat(b, ")");
}
static void sa_expr(int i, int inpar) { char t[96]; t[0] = 0; sp_expr(i, t, sizeof t, inpar); sa(t); }
static int ist_blatt_von(int leaf, int root) { if (root < 0) return 0; for (int i = leaf; i >= 0; i = SPPAR[i]) if (i == root) return 1; return 0; }

/* Spannung an einem Bauteil (Blatt) ueber Spannungsteiler-Formeln vom Quellen-Baum aus.
 * Schreibt Formel- und Zahlenzeile, Rueckgabe: Betrag der Spannung */
static cx_t u_blatt(out_t *o, int leaf, int root, int qk, const schaltung_t *s3)
{
    const sel_t *q = &s3->e[qk];
    short kette[40];
    int nk = 0;
    for (int i = leaf; SPPAR[i] >= 0 && nk < 40; i = SPPAR[i]) if (SPN[SPPAR[i]].typ == 's') kette[nk++] = (short)i;
    cx_t U = q->t == T_U ? C(q->v, 0) : cmul(C(q->v, 0), SPN[root].Z);
    sb0(); sa("U("); sa(SPN[leaf].sym); sa(") = "); sa(NB[qk]);
    if (q->t == T_I) { sa("*"); if (SPN[root].typ) { sa("("); sa_expr(root, 0); sa(")"); } else sa(SPN[root].sym); }
    for (int j = nk - 1; j >= 0; j--) { int c = kette[j], P = SPPAR[c]; sa("*"); fa(); sa_expr(c, 0); fm(); sa_expr(P, 0); fz(); }
    if (nk == 0 && q->t == T_U) sa("  (parallel zur Quelle)");
    emit(o, L_FORMULA);
    sb0(); sa("      = "); sv(q->v, EINH[(int)q->t]);
    if (q->t == T_I) { sa("*"); sZ(SPN[root].Z); }
    for (int j = nk - 1; j >= 0; j--) {
        int c = kette[j], P = SPPAR[c], d = SPN[P].a == c ? SPN[P].b : SPN[P].a;
        cx_t f = cdiv(SPN[c].Z, cadd(SPN[c].Z, SPN[d].Z));
        U = cmul(U, f);
        sa("*"); fa(); sZ(SPN[c].Z); fm(); sZ(SPN[c].Z); sZplus(SPN[d].Z); fz();
    }
    sa(" = "); sU(U); emit(o, L_TEXT);
    return U;
}

/* U0 zwischen A und B mit Teiler-Formeln, genau 1 Quelle in s3, nur Gleichstrom.
 * Umlauf von A nach B ueber moeglichst wenige Bauteile. Rueckgabe 0 = ok */
static int u0_teiler(out_t *o, const schaltung_t *s3, int A, int B, const char *U0n, cx_t *U0)
{
    int n0 = o->n;
    SPS = s3;
    if (s3->ac || sp_bauen(s3, 0) || nSRC != 1 || SPCAP) return 1;
    int nleaf = nSPN, qk = SRC[0].k;
    const sel_t *el = &s3->e[qk];
    int T1 = el->dir > 0 ? SRC[0].n2 : SRC[0].n1, T2 = el->dir > 0 ? SRC[0].n1 : SRC[0].n2;
    if (T1 == T2) return 1;
    sb0(); sa("Zusammenfassen von "); sa(NB[qk]); sa(" aus:"); emit(o, L_INFO);
    int root = sp_reduzieren(o, T1, T2);
    if (root == -2) { o->n = n0; return 1; }
    for (int i = 0; i < nSPN; i++) SPPAR[i] = -1;
    if (root >= 0) { sb0(); sa("Rges = "); sa_expr(root, 0); sa(" = "); sZ(SPN[root].Z); emit(o, L_TEXT); sp_eltern(root, -1); }
    else put(o, L_INFO, "Kein geschlossener Kreis -> kein Strom.");
    if (sc_loese(s3, &RT)) { o->n = n0; return 1; }
    /* Knoten-Graph: Blaetter und die Quelle als Kanten, kuerzester Weg A -> B */
    short rep[SC_NN], dist[SC_NN], von[SC_NN], vk[SC_NN];
    for (int p = 0; p < SC_NN; p++) { rep[p] = -1; dist[p] = 30000; von[p] = -1; vk[p] = -1; }
    for (int p = 0; p < SC_NN; p++) if (rep[nfind(p)] < 0) rep[nfind(p)] = (short)p;
    int a = nfind(A), b = nfind(B);
    if (a == b) { o->n = n0; return 1; }
    char fertig[SC_NN];
    memset(fertig, 0, sizeof fertig);
    dist[a] = 0;
    for (;;) {
        int u = -1;
        for (int p = 0; p < SC_NN; p++) if (!fertig[p] && dist[p] < 30000 && (u < 0 || dist[p] < dist[u])) u = p;
        if (u < 0 || u == b) break;
        fertig[u] = 1;
        for (int i = 0; i <= nleaf; i++) {
            int x, y, w;
            if (i < nleaf) { if (SPN[i].typ) continue; x = SPN[i].n1; y = SPN[i].n2; w = 2; }
            else { x = SRC[0].n1; y = SRC[0].n2; w = 3; }
            int z = x == u ? y : y == u ? x : -1;
            if (z < 0 || fertig[z] || dist[u] + w >= dist[z]) continue;
            dist[z] = (short)(dist[u] + w); von[z] = (short)u; vk[z] = (short)i;
        }
    }
    if (dist[b] >= 30000) { o->n = n0; return 1; }
    short weg[40], wvon[40];
    int nw = 0;
    for (int z = b; z != a && nw < 40; z = von[z]) { weg[nw] = vk[z]; wvon[nw] = von[z]; nw++; }
    /* Reihenfolge A -> B */
    short wi[40], wx[40]; int sg[40];
    for (int j = 0; j < nw; j++) { wi[j] = weg[nw - 1 - j]; wx[j] = wvon[nw - 1 - j]; }
    cx_t sum = C(0, 0);
    for (int j = 0; j < nw; j++) {
        int i = wi[j], x = wx[j];
        int y = i < nleaf ? (SPN[i].n1 == x ? SPN[i].n2 : SPN[i].n1) : (SRC[0].n1 == x ? SRC[0].n2 : SRC[0].n1);
        cx_t d = csub(RT.pot[rep[x]], RT.pot[rep[y]]);
        sg[j] = d.re > 0 ? 1 : d.re < 0 ? -1 : 0;
        sum = cadd(sum, d);
    }
    sb0(); sa("Umlauf von A nach B: "); sa(U0n); sa(" =");
    int erst = 1;
    for (int j = 0; j < nw; j++) {
        if (!sg[j]) continue;
        sa(sg[j] < 0 ? " - " : erst ? " " : " + "); erst = 0;
        if (wi[j] < nleaf) { sa("U("); sa(SPN[wi[j]].sym); sa(")"); } else sa(NB[qk]);
    }
    if (erst) sa(" 0");
    emit(o, L_FORMULA);
    for (int j = 0; j < nw; j++) {
        int i = wi[j];
        if (i >= nleaf) continue;
        if (!sg[j] || !ist_blatt_von(i, root)) { sb0(); sa("U("); sa(SPN[i].sym); sa(") = 0 (kein Strom)"); emit(o, L_INFO); continue; }
        cx_t u = u_blatt(o, i, root, qk, s3);
        cx_t d = csub(RT.pot[rep[wx[j]]], RT.pot[rep[i < nleaf ? (SPN[i].n1 == wx[j] ? SPN[i].n2 : SPN[i].n1) : 0]]);
        if (eabs(eabs(u.re) - eabs(d.re)) > 1e-6 * (eabs(d.re) + 1e-9)) { o->n = n0; return 1; }
    }
    sb0(); sa(U0n); sa(" =");
    erst = 1;
    for (int j = 0; j < nw; j++) {
        if (!sg[j]) continue;
        int i = wi[j], x = wx[j];
        int y = i < nleaf ? (SPN[i].n1 == x ? SPN[i].n2 : SPN[i].n1) : (SRC[0].n1 == x ? SRC[0].n2 : SRC[0].n1);
        cx_t d = csub(RT.pot[rep[x]], RT.pot[rep[y]]);
        sa(sg[j] < 0 ? " - " : erst ? " " : " + "); erst = 0;
        sv(eabs(d.re), "V");
    }
    int nz = 0;
    for (int j = 0; j < nw; j++) if (sg[j]) nz++;
    if (nz > 1) { sa(" = "); sU(sum); } else if (!nz) sa(" 0 V");
    emit(o, L_RESULT);
    *U0 = sum;
    return 0;
}

/* U0 mit Ueberlagerung: jede Quelle allein, die anderen = 0. Rueckgabe 0 = ok */
static schaltung_t S3;
static int u0_ueberlagerung(out_t *o, const schaltung_t *s2, int A, int B, cx_t *U0)
{
    int n0 = o->n, qs[8], nq = 0;
    for (int k = 0; k < SC_NE && nq < 8; k++) if (s2->e[k].t == T_U || s2->e[k].t == T_I) qs[nq++] = k;
    if (nq < 2) return 1;
    put(o, L_INFO, "Ueberlagerung: jede Quelle allein, die anderen = 0");
    put(o, L_INFO, "(Spannungsquelle -> Draht, Stromquelle -> offen)");
    cx_t sum = C(0, 0), teil[8];
    for (int j = 0; j < nq; j++) {
        S3 = *s2;
        for (int i = 0; i < nq; i++) if (i != j) {
            int k = qs[i];
            if (S3.e[k].t == T_U) { sc_loesche(&S3, k); S3.e[k].t = T_W; } else sc_loesche(&S3, k);
        }
        char nm[20];
        strcpy(nm, "U0("); strcat(nm, NB[qs[j]]); strcat(nm, ")");
        sb0(); sa("Anteil von "); sa(NB[qs[j]]); emit(o, L_HEAD);
        if (u0_teiler(o, &S3, A, B, nm, &teil[j])) { o->n = n0; return 1; }
        sum = cadd(sum, teil[j]);
    }
    put(o, L_HEAD, "Summe der Anteile");
    sb0(); sa("U0 =");
    for (int j = 0; j < nq; j++) { sa(j ? " + " : " "); sa("U0("); sa(NB[qs[j]]); sa(")"); }
    emit(o, L_FORMULA);
    sb0(); sa("U0 =");
    for (int j = 0; j < nq; j++) { if (j) { if (teil[j].re < 0) sa(" - "); else sa(" + "); sU(C(eabs(teil[j].re), 0)); } else { sa(" "); sU(teil[j]); } }
    sa(" = "); sU(sum); emit(o, L_RESULT);
    *U0 = sum;
    return 0;
}

int sc_ersatz(out_t *o, schaltung_t *s, int cur)
{
    int A, B, lk = -1;
    ESB.ok = 0; ESB.hatRL = 0;
    if (x_unbek_kopf(o, s)) return 1;
    namen(s);
    int lt = s->last >= 0 ? s->e[s->last].t : 0;
    if (s->last >= 0 && (lt == T_R || lt == T_L || lt == T_C)) { lk = s->last; sc_enden(lk, &A, &B); }
    else if (cur >= 0 && (s->e[cur].t == T_R || s->e[cur].t == T_L || s->e[cur].t == T_C)) { lk = cur; sc_enden(lk, &A, &B); }
    else if (s->kla >= 0 && s->klb >= 0) { A = s->kla; B = s->klb; }
    else { put(o, L_RESULT, "Last markieren (F3 > F4) oder Cursor auf"); put(o, L_RESULT, "die Last stellen oder Klemmen A, B setzen."); return 1; }
    kopf_f(o, s, "Ersatzspannungs-/Ersatzstromquelle");
    S2 = *s;
    if (lk >= 0) {
        sc_loesche(&S2, lk);
        sb0(); sa("Last "); sa(NB[lk]); sa(" = "); sv(s->e[lk].v, EINH[(int)s->e[lk].t]); sa(" wird abgetrennt."); emit(o, L_TEXT);
        sb0(); sa("A = "); sa(ist_h(lk) ? "linkes" : "oberes"); sa(", B = "); sa(ist_h(lk) ? "rechtes" : "unteres"); sa(" Ende von "); sa(NB[lk]); emit(o, L_INFO);
    } else put(o, L_INFO, "Klemmen A und B wie im Bild.");
    SPS = &S2;
    if (sp_bauen(&S2, 1)) { put(o, L_RESULT, "Mit Dioden geht das nicht (nichtlinear)."); return 1; }
    int cap = SPCAP;
    const char *RiN = s->ac ? "Zi" : "Ri";
    put(o, L_HEAD, cap ? "1) Ersatzkapazitaet zwischen A und B" : s->ac ? "1) Innenwiderstand Zi (alle Quellen = 0)" : "1) Innenwiderstand Ri (alle Quellen = 0)");
    for (int i = 0; i < nNOTE; i++) put(o, L_INFO, NOTE[i]);
    ac_zeilen(o, &S2);
    int T1 = nfind(A), T2 = nfind(B), hatRi = 1;
    cx_t Ri = C(0, 0);
    if (T1 == T2) { sb0(); sa("A und B sind direkt verbunden -> "); sa(cap ? "Kurzschluss" : RiN); if (!cap) sa(" = 0"); emit(o, L_RESULT); }
    else {
        int root = sp_reduzieren(o, T1, T2);
        if (root >= 0) {
            Ri = SPN[root].Z;
            if (SPN[root].typ && !cap) { sb0(); sa(RiN); sa(" = "); sa_expr(root, 0); emit(o, L_FORMULA); }
            sb0(); sa(cap ? "C_AB" : RiN); sa(" = "); sa(SPN[root].sym); sa(" = "); sfe(root); emit(o, L_RESULT);
        }
        else if (root == -1) { hatRi = 0; put(o, L_RESULT, cap ? "Kein Kondensator zwischen A und B -> C_AB = 0" : "Kein Bauteil zwischen A und B -> Ri unendlich"); }
        else {
            put(o, L_INFO, "Nicht nur Reihe/Parallel (z.B. Bruecke):");
            put(o, L_INFO, "per Knotenrechnung (1 A einspeisen)");
            if (knoten_z(T1, T2, &Ri)) { hatRi = 0; put(o, L_RESULT, cap ? "C_AB = 0" : "Ri unendlich"); }
            else { sb0(); sa(cap ? "C_AB = " : RiN); if (!cap) sa(" = "); if (cap) sv(1 / Ri.re, "F"); else sZ(Ri); emit(o, L_RESULT); }
        }
    }
    if (cap) { ESB.ok = 0; sc_loese(s, &RES); return 0; }
    put(o, L_HEAD, "2) Leerlaufspannung U0 (Last abgetrennt)");
    if (sc_loese(&S2, &RT)) { put(o, L_RESULT, FEHLER); return 1; }
    if (RT.comp[A] < 0 || RT.comp[B] < 0 || RT.comp[A] != RT.comp[B]) { put(o, L_RESULT, "A und B haengen nicht zusammen, U0 ist unbestimmt."); return 1; }
    cx_t pA = RT.pot[A], pB = RT.pot[B], U0 = csub(pA, pB);
    int nsrc = 0, nd = 0;
    for (int k = 0; k < SC_NE; k++) { int t = S2.e[k].t; if (t == T_U || t == T_I) nsrc++; if (t == T_D) nd++; }
    if (nsrc == 0) put(o, L_TEXT, "Keine Quelle -> U0 = 0");
    else if (RT.M == 0) { put(o, L_TEXT, "Ohne Last kein geschlossener Kreis -> kein Strom,"); put(o, L_TEXT, "also faellt an keinem Bauteil Spannung ab."); }
    else {
        int ok = 0;
        cx_t Ut;
        if (!s->ac && !nd) {
            if (nsrc == 1) ok = !u0_teiler(o, &S2, A, B, "U0", &Ut);
            else ok = !u0_ueberlagerung(o, &S2, A, B, &Ut);
            if (ok && eabs(Ut.re - U0.re) > 1e-6 * (eabs(U0.re) + 1e-9)) ok = 0;
        }
        if (!ok && nsrc == 1 && !nd) {
            int n0 = o->n;
            put(o, L_INFO, "Rechenweg mit Teiler-Regel:");
            if (teiler_zeilen(o, &S2, 1) == 0) ok = 2; else o->n = n0;
        }
        if (!ok) { put(o, L_INFO, "Rechenweg mit Maschenstromverfahren:"); masche_zeilen(o, &S2, &RT); }
        if (ok != 1) {
            put(o, L_HEAD, "-> U0 zwischen A und B");
            sb0(); sa("U0 = phi(A) - phi(B) = "); sU(pA); sa(" - "); scx(pB, "V", 1, 1); sa(" = "); sU(U0); emit(o, L_RESULT);
            put(o, L_INFO, "(phi = Potential gegen den Bezugspunkt 0 V)");
        }
    }
    put(o, L_HEAD, "3) Ersatzquellen");
    int hatIK = hatRi && cbetr(Ri) > 0;
    cx_t IK = hatIK ? cdiv(U0, Ri) : C(0, 0);
    sb0(); sa("Ersatzspannungsquelle: U0 = "); sU(U0); emit(o, L_RESULT);
    sb0(); sa("   mit "); sa(RiN); sa(" = "); if (hatRi) sZ(Ri); else sa("unendlich"); sa(" in Reihe"); emit(o, L_RESULT);
    if (hatIK) {
        sb0(); sa("Ersatzstromquelle: IK = "); fa(); sa("U0"); fm(); sa(RiN); fz(); sa(" = "); fa(); sU(U0); fm(); sZ(Ri); fz(); sa(" = "); sI(IK); emit(o, L_RESULT);
        sb0(); sa("   mit "); sa(RiN); sa(" = "); sZ(Ri); sa(" parallel"); emit(o, L_RESULT);
        sb0(); sa("Umrechnen: U0 = IK*"); sa(RiN); sa(",  IK = "); fa(); sa("U0"); fm(); sa(RiN); fz(); sa(",  "); sa(RiN); sa(" = "); fa(); sa("U0"); fm(); sa("IK"); fz(); emit(o, L_INFO);
    }
    else put(o, L_TEXT, hatRi ? "Ri = 0 -> ideale Spannungsquelle, IK unendlich" : "Ri unendlich -> keine Stromquelle moeglich");
    if (hatIK) {
        ESB.ok = 1; ESB.cap = 0; ESB.U0r = U0.re; ESB.U0i = U0.im; ESB.Rir = Ri.re; ESB.Rii = Ri.im; ESB.IKr = IK.re; ESB.IKi = IK.im;
        put(o, L_INFO, "Ersatzschaltbilder: F3 (ESB)");
    }
    double RLw = -1, ILw = 0, ULw = 0;
    if (lk >= 0 && hatRi) {
        double w = 2 * PI * s->f;
        const sel_t *le = &s->e[lk];
        sb0(); sa("4) Last "); sa(NB[lk]); sa(" wieder anschliessen"); emit(o, L_HEAD);
        if (!s->ac && le->t == T_C) { sb0(); sa("Gleichstrom: C sperrt -> I = 0, U("); sa(NB[lk]); sa(") = U0 = "); sU(U0); emit(o, L_TEXT); }
        else {
            cx_t ZL = le->t == T_R ? C(le->v, 0) : le->t == T_L ? (s->ac ? C(0, w * le->v) : C(0, 0)) : C(0, -1 / (w * le->v));
            char zs[12];
            if (le->t == T_R) strcpy(zs, NB[lk]); else if (s->ac) zsym(s, lk, zs); else strcpy(zs, "0");
            cx_t IL = cdiv(U0, cadd(Ri, ZL)), UL = cmul(IL, ZL);
            put(o, L_INFO, "Spannungsquelle: Grundstromkreis");
            sb0(); sa("I("); sa(NB[lk]); sa(") = "); fa(); sa("U0"); fm(); sa(RiN); sa(" + "); sa(zs); fz(); sa(" = "); fa(); sU(U0); fm(); sZ(Ri); sZplus(ZL); fz(); sa(" = "); sI(IL); emit(o, L_RESULT);
            sb0(); sa("U("); sa(NB[lk]); sa(") = U0*"); fa(); sa(zs); fm(); sa(RiN); sa(" + "); sa(zs); fz(); sa(" = "); sU(U0); sa("*"); fa(); sZ(ZL); fm(); sZ(Ri); sZplus(ZL); fz(); sa(" = "); sU(UL); emit(o, L_RESULT);
            if (hatIK && le->t == T_R) {
                put(o, L_INFO, "Stromquelle: Stromteiler (gleiches Ergebnis)");
                sb0(); sa("I("); sa(NB[lk]); sa(") = IK*"); fa(); sa(RiN); fm(); sa(RiN); sa(" + "); sa(zs); fz(); sa(" = "); sI(IK); sa("*"); fa(); sZ(Ri); fm(); sZ(Ri); sZplus(ZL); fz(); sa(" = "); sI(IL); emit(o, L_TEXT);
            }
            if (le->t == T_R) {
                double a = cbetr(IL), Pq;
                RLw = le->v; ILw = a; ULw = cbetr(UL);
                sb0(); sa("P("); sa(NB[lk]); sa(") = I^2*"); sa(NB[lk]); sa(" = "); sv(a * a * le->v, "W"); emit(o, L_RESULT);
                if (!sc_loese(s, &RT) && quellen_p(s, &RT, &Pq)) {
                    double PL = sc_leistung(&RT, lk);
                    sb0(); sa("Wirkungsgrad: eta = "); fa(); sa("P("); sa(NB[lk]); sa(")"); fm(); sa("P(Quellen)"); fz(); sa(" = ");
                    fa(); sv(PL, "W"); fm(); sv(Pq, "W"); fz(); sa(" = "); sn(100 * PL / Pq); sa(" %"); emit(o, L_RESULT);
                }
                if (hatIK) { ESB.hatRL = 1; ESB.RL = le->v; ESB.IL = a; ESB.UL = ULw; }
            }
        }
    }
    if (hatRi && cbetr(Ri) > 0 && Ri.re > 0) {
        put(o, L_HEAD, "Leistungsanpassung");
        double a = cbetr(U0);
        if (reell(Ri)) {
            sb0(); sa("Groesste Leistung bei "); sa(s->ac ? "ZL = Zi = " : "RL = Ri = "); sZ(Ri); emit(o, L_TEXT);
            sb0(); sa("Pmax = "); fa(); sa("U0^2"); fm(); sa("4*Ri"); fz(); sa(" = "); fa(); sa("("); sU(U0); sa(")^2"); fm(); sa("4*"); sZ(Ri); fz();
            sa(" = "); sv(a * a / (4 * Ri.re), "W"); emit(o, L_RESULT);
        } else {
            sb0(); sa("ZL = Zi konjugiert = "); sZ(C(Ri.re, -Ri.im)); emit(o, L_TEXT);
            sb0(); sa("Pmax = "); fa(); sa("|U0|^2"); fm(); sa("4*Re(Zi)"); fz(); sa(" = "); sv(a * a / (4 * Ri.re), "W"); emit(o, L_RESULT);
        }
    }
    /* Kennlinie der Ersatzquelle mit Lastgerade */
    if (hatIK && !s->ac && reell(Ri) && Ri.re > 0) {
        double u0 = eabs(U0.re), ik = eabs(IK.re);
        graf_neu(1, "Kennlinie der Ersatzquelle", "I in A", "U in V", 1);
        GRAF.np = 61;
        for (int i = 0; i < GRAF.np; i++) { GRAF.x[i] = ik * 1.05 * i / (GRAF.np - 1); double u = u0 - Ri.re * GRAF.x[i]; GRAF.y[0][i] = u < 0 ? -1 : u; }
        graf_name(0, "U = U0 - Ri*I");
        if (RLw > 0) {
            for (int i = 0; i < GRAF.np; i++) { double u = RLw * GRAF.x[i]; GRAF.y[1][i] = u > 1.15 * u0 ? -1 : u; }
            graf_name(1, "Last U = RL*I"); GRAF.nk = 2;
            GRAF.apx = ILw; GRAF.apy = ULw;
        }
        put(o, L_INFO, "Kennlinie mit Arbeitspunkt: F2 (GRAFIK)");
    }
    sc_loese(s, &RES);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Alle Werte                                                           */
/* ------------------------------------------------------------------ */
int sc_werte(out_t *o, schaltung_t *s, int cur)
{
    if (x_unbek_kopf(o, s)) return 1;
    namen(s);
    if (sc_loese(s, &RES)) { put(o, L_RESULT, FEHLER); return 1; }
    kopf_f(o, s, "Alle Werte");
    notizen(o, s, &RES);
    short ks[SC_NE];
    int n = sortiert(s, ks);
    put(o, L_HEAD, "Je Bauteil");
    for (int i = 0; i < n; i++) {
        int k = ks[i], t = s->e[k].t;
        cx_t I = RES.I[k], U = RES.U[k];
        double P = sc_leistung(&RES, k);
        sb0(); sa(NB[k]); sa(": U = ");
        if (!s->ac) {
            if (RES.Uok[k]) sv(eabs(U.re), "V"); else sa("?");
            sa(", I = "); sv(eabs(I.re), "A");
            if (eabs(I.re) > 1e-15) { sa(" "); sa(richtung(k, I.re > 0)); }
        } else { if (RES.Uok[k]) sU(U); else sa("?"); sa(", I = "); sI(I); }
        emit(o, L_TEXT);
        sb0(); sa("    P = "); sv(eabs(P), "W"); if (t == T_U || t == T_I) sa(P <= 0 ? " (gibt ab)" : " (nimmt auf)");
        emit(o, L_INFO);
    }
    if (s->kla >= 0 || s->klb >= 0) {
        put(o, L_HEAD, "Klemmen");
        for (int t = 0; t < 2; t++) {
            int p = t ? s->klb : s->kla;
            if (p < 0) continue;
            sb0(); sa(t ? "phi(B) = " : "phi(A) = "); if (RES.comp[p] >= 0) sU(RES.pot[p]); else sa("?"); emit(o, L_TEXT);
        }
        if (s->kla >= 0 && s->klb >= 0 && RES.comp[s->kla] >= 0 && RES.comp[s->kla] == RES.comp[s->klb]) {
            sb0(); sa("U_AB = "); sU(csub(RES.pot[s->kla], RES.pot[s->klb])); emit(o, L_RESULT);
        }
    }
    double Pq;
    if (cur >= 0 && (s->e[cur].t == T_R || s->e[cur].t == T_P) && quellen_p(s, &RES, &Pq)) {
        double PL = sc_leistung(&RES, cur);
        sb0(); sa("Wirkungsgrad (Nutzlast = "); sa(NB[cur]); sa(" unter Cursor)"); emit(o, L_HEAD);
        sb0(); sa("P(Quellen) = "); sv(Pq, "W"); sa(",  Verlust = "); sv(Pq - PL, "W"); emit(o, L_TEXT);
        sb0(); sa("eta = "); fa(); sa("P("); sa(NB[cur]); sa(")"); fm(); sa("P(Quellen)"); fz(); sa(" = "); fa(); sv(PL, "W"); fm(); sv(Pq, "W"); fz();
        sa(" = "); sn(100 * PL / Pq); sa(" %"); emit(o, L_RESULT);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Unbekannte aus einer Vorgabe                                         */
/* ------------------------------------------------------------------ */
static double unzahl(void) { volatile double z = 0; return z / z; }
static double messe(const schaltung_t *s, int kg, int q, int vz)
{
    if (sc_loese(s, &RT)) return unzahl();
    cx_t I = RT.I[kg], U = RT.U[kg];
    if (q == 'P') { double P = sc_leistung(&RT, kg); return vz ? P : eabs(P); }
    if (q == 'U' && !RT.Uok[kg]) return unzahl();
    cx_t z = q == 'I' ? I : U;
    return vz ? z.re : (s->ac ? cbetr(z) : eabs(z.re));
}
static int endlich(double x) { return x == x && eabs(x) < 1e300; }

static int UX_K, UX_F, UX_G, UX_Q;
static double UX_T;
static schaltung_t *UX_S;
static double fx(double x) { sc_wert(UX_S, UX_K, UX_F, x); return messe(UX_S, UX_G, UX_Q, 0) - UX_T; }
static void xname(const schaltung_t *s, int k, char *b)
{
    if (s->e[k].x == 2) { strcpy(b, "k von "); sc_name_basis(s, k, b + 6); }
    else if (s->e[k].t == T_P) { strcpy(b, "R von "); sc_name_basis(s, k, b + 6); }
    else strcpy(b, NB[k]);
}
static void sxv(const schaltung_t *s, int k, double v) { if (s->e[k].x == 2) sn(v); else sv(v, EINH[(int)s->e[k].t]); }

/* ---------- Unbekannter Widerstand: Rechenweg aus Ohm, Reihe, parallel, Knoten, Masche ----------
 * Die Werte (mit Vorzeichen) kommen aus der geloesten Schaltung (RT), hier wird nur der Weg
 * gesucht: welche Groesse folgt woraus. Am Ende bleiben nur die noetigen Schritte stehen. */
#define PG_MAXS 160
typedef struct { short var, nd, dep[8]; char z1[112], z2[112]; } pgs_t;
static pgs_t PGS[PG_MAXS];
static int nPGS;
static short PGU[SC_NN];
static int pgf(int x) { while (PGU[x] != x) { PGU[x] = PGU[PGU[x]]; x = PGU[x]; } return x; }
static double PGV[2 * SC_NE];
static char PGK[2 * SC_NE];
static short PGW[2 * SC_NE];          /* Schritt, der die Groesse liefert (-1 = gegeben) */
static void pgj(char *z, int n, ...)
{
    va_list ap;
    va_start(ap, n);
    z[0] = 0;
    for (int i = 0; i < n; i++) strncat(z, va_arg(ap, const char *), 111 - strlen(z));
    va_end(ap);
}
static int pg_neu(int var) { if (nPGS >= PG_MAXS) return -1; pgs_t *g = &PGS[nPGS]; memset(g, 0, sizeof *g); g->var = (short)var; return nPGS++; }
static void pg_dep(int st, int var) { if (PGS[st].nd < 8) PGS[st].dep[PGS[st].nd++] = (short)var; }
static void pg_fertig(int st, int var) { PGK[var] = 1; PGW[var] = (short)st; }
static void pgname(int var, char *b)   /* "U(R1)", "I(R2)", Quelle: "Uq1" */
{
    int k = var / 2, u = !(var & 1), t = UX_S->e[k].t;
    if ((t == T_U && u) || (t == T_I && !u)) { strcpy(b, NB[k]); return; }
    strcpy(b, u ? "U(" : "I("); strcat(b, NB[k]); strcat(b, ")");
}
static double pgR(int k) { const sel_t *e = &UX_S->e[k]; return e->t == T_P ? pv(e) : e->v; }
static void pgz(char *z, const char *t) { strncat(z, t, 111 - strlen(z)); }
static void pgzv(char *z, double v, const char *u) { char t[48]; efmt(eabs(v), u, t); pgz(z, t); }
static const char *pgu(int var) { return (var & 1) ? "A" : "V"; }

/* Summenregel: Ziel = Summe der anderen (Masche oder Knoten). koef[i]*x[i] = 0, Ziel ist j */
static void pg_summe(int st, int nv, const short *vars, const signed char *koef, int j, const char *art)
{
    char z1[112] = "", z2[112] = "", n[24];
    double vt = PGV[vars[j]];
    int erst = 1;
    for (int pass = 0; pass < 2; pass++)          /* erst die positiven Glieder */
        for (int i = 0; i < nv; i++) {
            if (i == j) continue;
            double c = -koef[i] * PGV[vars[i]] / koef[j];
            if (eabs(c) < 1e-15 * (eabs(vt) + 1e-30)) continue;
            int pos = (c > 0) == (vt > 0);
            if (pos != !pass) continue;
            pgname(vars[i], n);
            pgz(z1, pos ? (erst ? "" : " + ") : (erst ? "-" : " - ")); pgz(z1, n);
            pgz(z2, pos ? (erst ? "" : " + ") : (erst ? "-" : " - ")); pgzv(z2, PGV[vars[i]], pgu(vars[i]));
            erst = 0;
            pg_dep(st, vars[i]);
        }
    pgname(vars[j], n);
    strcpy(PGS[st].z1, n); pgz(PGS[st].z1, " = "); pgz(PGS[st].z1, erst ? "0" : z1); pgz(PGS[st].z1, art);
    int ein = !erst && !strchr(z1, '+') && !strstr(z1, " - ") && z1[0] != '-';
    strcpy(PGS[st].z2, "   = ");
    if (!ein) { pgz(PGS[st].z2, erst ? "0" : z2); pgz(PGS[st].z2, " = "); }
    pgzv(PGS[st].z2, vt, pgu(vars[j]));
}

static int pg_loesen(out_t *o, const schaltung_t *s, int ku, int kg, int q, double T)
{
    if (s->ac || s->e[ku].t != T_R) return 1;
    for (int k = 0; k < SC_NE; k++) { int t = s->e[k].t; if (t == T_D || t == T_C || t == T_L) return 1; }
    if (sc_loese(s, &RT)) return 1;
    for (int p = 0; p < SC_NN; p++) PGU[p] = (short)p;
    for (int k = 0; k < SC_NE; k++) if (s->e[k].t == T_W) { int a, b; sc_enden(k, &a, &b); a = pgf(a); b = pgf(b); if (a != b) PGU[a] = (short)b; }
    short el[SC_NE], na[SC_NE], nb[SC_NE];
    int ne = 0;
    nPGS = 0;
    for (int k = 0; k < SC_NE; k++) {
        int t = s->e[k].t;
        PGK[2 * k] = PGK[2 * k + 1] = 0; PGW[2 * k] = PGW[2 * k + 1] = -1;
        if (t <= T_W) continue;
        int a, b; sc_enden(k, &a, &b);
        PGV[2 * k] = csub(RT.pot[a], RT.pot[b]).re; PGV[2 * k + 1] = RT.I[k].re;
        el[ne] = (short)k; na[ne] = (short)pgf(a); nb[ne] = (short)pgf(b); ne++;
        if (t == T_U) PGK[2 * k] = 1;
        if (t == T_I) PGK[2 * k + 1] = 1;
    }
    /* Vorgabe */
    int vg = 2 * kg + (q == 'I');
    if (q != 'P') PGK[vg] = 1;
    else {
        if (kg == ku || !(s->e[kg].t == T_R || s->e[kg].t == T_P)) return 1;
        double R = pgR(kg);
        int st = pg_neu(2 * kg + 1);
        pgj(PGS[st].z1, 5, "I(", NB[kg], ") = sqrt(P/", NB[kg], ")");
        strcpy(PGS[st].z2, "   = sqrt("); pgzv(PGS[st].z2, T, "W"); pgz(PGS[st].z2, "/"); pgzv(PGS[st].z2, R, "Ohm"); pgz(PGS[st].z2, ") = "); pgzv(PGS[st].z2, PGV[2 * kg + 1], "A");
        pg_fertig(st, 2 * kg + 1);
    }
    int ziel = -1;
    for (int runde = 0; runde < 60 && ziel < 0; runde++) {
        int neu = 0;
        /* Ziel: U und I am gesuchten R bekannt */
        if (PGK[2 * ku] && PGK[2 * ku + 1]) {
            int st = pg_neu(-1);
            if (st < 0) return 1;
            pgj(PGS[st].z1, 6, NB[ku], " = U(", NB[ku], ")/I(", NB[ku], ")");
            strcpy(PGS[st].z2, "   = "); pgzv(PGS[st].z2, PGV[2 * ku], "V"); pgz(PGS[st].z2, "/"); pgzv(PGS[st].z2, PGV[2 * ku + 1], "A");
            pgz(PGS[st].z2, " = "); pgzv(PGS[st].z2, s->e[ku].v, "Ohm");
            pg_dep(st, 2 * ku); pg_dep(st, 2 * ku + 1);
            ziel = st;
            break;
        }
        /* Ohm an bekannten Widerstaenden */
        for (int i = 0; i < ne; i++) {
            int k = el[i], t = s->e[k].t;
            if (k == ku || !(t == T_R || t == T_P)) continue;
            int u = 2 * k, c = u + 1;
            if (PGK[u] == PGK[c]) continue;
            int st = pg_neu(PGK[u] ? c : u);
            if (st < 0) return 1;
            double R = pgR(k);
            if (PGK[u]) { pgj(PGS[st].z1, 6, "I(", NB[k], ") = U(", NB[k], ")/", NB[k]);
                strcpy(PGS[st].z2, "   = "); pgzv(PGS[st].z2, PGV[u], "V"); pgz(PGS[st].z2, "/"); pgzv(PGS[st].z2, R, "Ohm"); pgz(PGS[st].z2, " = "); pgzv(PGS[st].z2, PGV[c], "A");
                pg_dep(st, u); pg_fertig(st, c); }
            else { pgj(PGS[st].z1, 7, "U(", NB[k], ") = ", NB[k], "*I(", NB[k], ")");
                strcpy(PGS[st].z2, "   = "); pgzv(PGS[st].z2, R, "Ohm"); pgz(PGS[st].z2, "*"); pgzv(PGS[st].z2, PGV[c], "A"); pgz(PGS[st].z2, " = "); pgzv(PGS[st].z2, PGV[u], "V");
                pg_dep(st, c); pg_fertig(st, u); }
            neu = 1;
        }
        if (neu) continue;
        /* parallel: gleiche Knoten -> gleiche Spannung */
        for (int i = 0; i < ne && !neu; i++) for (int j = 0; j < ne && !neu; j++) {
            if (i == j || na[i] == nb[i]) continue;
            int ki = el[i], kj = el[j];
            if (!PGK[2 * ki] || PGK[2 * kj]) continue;
            if (!((na[i] == na[j] && nb[i] == nb[j]) || (na[i] == nb[j] && nb[i] == na[j]))) continue;
            int st = pg_neu(2 * kj);
            if (st < 0) return 1;
            char a_[24], b_[24]; pgname(2 * kj, a_); pgname(2 * ki, b_);
            pgj(PGS[st].z1, 4, a_, " = ", b_, " (parallel)");
            strcpy(PGS[st].z2, "   = "); pgzv(PGS[st].z2, PGV[2 * kj], "V");
            pg_dep(st, 2 * ki); pg_fertig(st, 2 * kj); neu = 1;
        }
        if (neu) continue;
        /* Knoten: alle Stroeme bis auf einen bekannt */
        for (int nd = 0; nd < SC_NN && !neu; nd++) {
            if (pgf(nd) != nd) continue;
            short vars[24]; signed char kf[24]; int nv = 0, unb = -1, nu = 0;
            for (int i = 0; i < ne && nv < 24; i++) {
                if (na[i] == nb[i]) continue;
                int sg = na[i] == nd ? 1 : nb[i] == nd ? -1 : 0;
                if (!sg) continue;
                vars[nv] = (short)(2 * el[i] + 1); kf[nv] = (signed char)sg;
                if (!PGK[vars[nv]]) { unb = nv; nu++; }
                nv++;
            }
            if (nu != 1 || nv < 2) continue;
            int st = pg_neu(vars[unb]);
            if (st < 0) return 1;
            pg_summe(st, nv, vars, kf, unb, nv == 2 ? " (Reihe)" : " (Knoten)");
            pg_fertig(st, vars[unb]); neu = 1;
        }
        if (neu) continue;
        /* Masche: alle Spannungen bis auf eine bekannt */
        for (int m = 0; m < RT.M && !neu; m++) {
            short vars[40]; signed char kf[40]; int nv = 0, unb = -1, nu = 0;
            for (int i = 0; i < ne && nv < 40; i++) {
                int sg = ent_von(&RT, el[i], m);
                if (!sg) continue;
                vars[nv] = (short)(2 * el[i]); kf[nv] = (signed char)sg;
                if (!PGK[vars[nv]]) { unb = nv; nu++; }
                nv++;
            }
            if (nu != 1 || nv < 2) continue;
            int st = pg_neu(vars[unb]);
            if (st < 0) return 1;
            pg_summe(st, nv, vars, kf, unb, " (Masche)");
            pg_fertig(st, vars[unb]); neu = 1;
        }
        if (!neu) break;
    }
    if (ziel < 0) return 1;
    /* nur die noetigen Schritte, in Rechen-Reihenfolge */
    char noetig[PG_MAXS];
    memset(noetig, 0, sizeof noetig);
    noetig[ziel] = 1;
    for (int st = nPGS - 1; st >= 0; st--) {
        if (!noetig[st]) continue;
        for (int d = 0; d < PGS[st].nd; d++) { int w = PGW[PGS[st].dep[d]]; if (w >= 0) noetig[w] = 1; }
    }
    if (q == 'P') noetig[0] = 1;
    put(o, L_INFO, "Rechenweg Schritt fuer Schritt (Ohm, Reihe,");
    put(o, L_INFO, "parallel, Knoten, Masche):");
    for (int st = 0; st < nPGS; st++) {
        if (!noetig[st]) continue;
        sb0(); sa(PGS[st].z1); emit(o, st == ziel ? L_FORMULA : L_FORMULA);
        sb0(); sa(PGS[st].z2); emit(o, st == ziel ? L_RESULT : L_TEXT);
    }
    return 0;
}

int sc_unbekannte(out_t *o, schaltung_t *s)
{
    int ku = -1, kg = -1;
    namen(s);
    for (int k = 0; k < SC_NE; k++) {
        if (s->e[k].x && ku < 0) ku = (s->e[k].t == T_P && s->e[k].part) ? s->e[k].pk : k;
        if (s->e[k].gq && kg < 0) kg = k;
    }
    if (ku < 0 && kg < 0) return -1;
    if (ku < 0) { put(o, L_RESULT, "Vorgabe ohne Unbekannte: F3 Wert > F2 x? setzen"); return 1; }
    if (kg < 0) { put(o, L_RESULT, "Unbekannte ohne Vorgabe: F3 Wert > F3 Vorgabe"); return 1; }
    sel_t *el = &s->e[ku];
    int q = s->e[kg].gq, fld = el->x == 2;
    double T = eabs(s->e[kg].gv), orig = fld ? el->k : el->v, roots[8];
    int nr = -1;
    char xn[24], gN[24], t[16];
    xname(s, ku, xn);
    gN[0] = (char)q; gN[1] = '('; gN[2] = 0; strcat(gN, NB[kg]); strcat(gN, ")");
    put(o, L_HEAD, "0) Unbekannte aus der Vorgabe bestimmen");
    sb0(); sa("Gesucht: "); sa(xn); emit(o, L_TEXT);
    sb0(); sa("Vorgabe: "); sa(gN); sa(" = "); sv(T, gunit(q)); emit(o, L_TEXT);
    UX_S = s; UX_K = ku; UX_F = fld; UX_G = kg; UX_Q = q; UX_T = T;
    /* Fall A: Vorgabe am gesuchten Widerstand selbst -> Rest als Ersatzquelle */
    if (ku == kg && el->t == T_R && !s->ac) {
        int a, b;
        sc_enden(ku, &a, &b);
        S2 = *s; sc_loesche(&S2, ku);
        int ok1 = !sc_loese(&S2, &RT) && RT.comp[a] >= 0 && RT.comp[a] == RT.comp[b];
        double U0 = ok1 ? eabs(csub(RT.pot[a], RT.pot[b]).re) : 0;
        S2 = *s; sc_loesche(&S2, ku); S2.e[ku].t = T_W;
        int ok2 = !sc_loese(&S2, &RT);
        double IK = ok2 ? eabs(RT.I[ku].re) : 0;
        if (ok1 && ok2 && U0 > 0 && IK > 0) {
            double Ri = U0 / IK;
            const char *N = NB[ku];
            sb0(); sa(N); sa(" als Last, der Rest als Ersatzquelle:"); emit(o, L_INFO);
            int n0 = o->n, formel = 0;
            S2 = *s; sc_loesche(&S2, ku);
            SPS = &S2;
            if (!sp_bauen(&S2, 1)) {        /* Ri und U0 mit Formeln, wenn es geht */
                int T1 = nfind(a), T2 = nfind(b);
                if (T1 != T2) {
                    put(o, L_INFO, "Ri (Quellen = 0):");
                    int root = sp_reduzieren(o, T1, T2);
                    if (root >= 0 && eabs(SPN[root].Z.re - Ri) < 1e-6 * Ri) {
                        sb0(); sa("Ri = "); sa_expr(root, 0); sa(" = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
                        cx_t Ut;
                        int nq = 0;
                        for (int k = 0; k < SC_NE; k++) if (S2.e[k].t == T_U || S2.e[k].t == T_I) nq++;
                        put(o, L_INFO, "U0 (Last abgetrennt):");
                        if ((nq == 1 ? !u0_teiler(o, &S2, a, b, "U0", &Ut) : !u0_ueberlagerung(o, &S2, a, b, &Ut)) && eabs(eabs(Ut.re) - U0) < 1e-6 * U0) formel = 1;
                    }
                }
            }
            if (!formel) { o->n = n0; sb0(); sa("U0 = "); sv(U0, "V"); sa(",  IK = "); sv(IK, "A"); sa(",  Ri = "); fa(); sa("U0"); fm(); sa("IK"); fz(); sa(" = "); sv(Ri, "Ohm"); emit(o, L_TEXT); }
            nr = 0;
            if (q == 'U') {
                sb0(); sa("U = U0*"); fa(); sa(N); fm(); sa("Ri + "); sa(N); fz(); sa("  ->  "); sa(N); sa(" = "); fa(); sa("Ri*U"); fm(); sa("U0 - U"); fz(); emit(o, L_FORMULA);
                if (T < U0) { roots[nr++] = Ri * T / (U0 - T);
                    sb0(); sa("   "); sa(N); sa(" = "); fa(); sv(Ri, "Ohm"); sa("*"); sv(T, "V"); fm(); sv(U0, "V"); sa(" - "); sv(T, "V"); fz(); sa(" = "); sv(roots[0], "Ohm"); emit(o, L_TEXT); }
                else { sb0(); sa("U kann hoechstens U0 = "); sv(U0, "V"); sa(" werden."); emit(o, L_TEXT); }
            } else if (q == 'I') {
                sb0(); sa("I = "); fa(); sa("U0"); fm(); sa("Ri + "); sa(N); fz(); sa("  ->  "); sa(N); sa(" = "); fa(); sa("U0"); fm(); sa("I"); fz(); sa(" - Ri"); emit(o, L_FORMULA);
                if (T < IK) { roots[nr++] = U0 / T - Ri;
                    sb0(); sa("   "); sa(N); sa(" = "); fa(); sv(U0, "V"); fm(); sv(T, "A"); fz(); sa(" - "); sv(Ri, "Ohm"); sa(" = "); sv(roots[0], "Ohm"); emit(o, L_TEXT); }
                else { sb0(); sa("I kann hoechstens IK = "); sv(IK, "A"); sa(" werden."); emit(o, L_TEXT); }
            } else {
                double p = 2 * Ri - U0 * U0 / T, qq = Ri * Ri, D = p * p / 4 - qq;
                sb0(); sa("P = "); fa(); sa("U0^2*"); sa(N); fm(); sa("(Ri + "); sa(N); sa(")^2"); fz(); sa("  ->  "); sa(N); sa("^2 + p*"); sa(N); sa(" + q = 0"); emit(o, L_FORMULA);
                sb0(); sa("p = 2*Ri - "); fa(); sa("U0^2"); fm(); sa("P"); fz(); sa(" = "); sn(p); sa(" Ohm,  q = Ri^2 = "); sn(qq); sa(" Ohm^2"); emit(o, L_TEXT);
                if (D >= 0) {
                    double w = m_sqrt(D);
                    if (-p / 2 + w > 0) roots[nr++] = -p / 2 + w;
                    if (-p / 2 - w > 0) roots[nr++] = -p / 2 - w;
                    sb0(); sa(N); sa(" = -p/2 +- sqrt((p/2)^2 - q) = "); sn(-p / 2); sa(" +- "); sn(w); emit(o, L_TEXT);
                } else { sb0(); sa("Pmax = U0^2/(4*Ri) = "); sv(U0 * U0 / (4 * Ri), "W"); sa(" ist kleiner als die Vorgabe."); emit(o, L_TEXT); }
            }
        }
    }
    /* Fall S: Quelle gesucht, Vorgabe U oder I -> linear */
    if (nr < 0 && (el->t == T_U || el->t == T_I) && q != 'P' && !s->ac) {
        sc_wert(s, ku, 0, 0); double b0 = messe(s, kg, q, 1);
        sc_wert(s, ku, 0, 1); double a1 = messe(s, kg, q, 1) - b0;
        if (endlich(a1) && eabs(a1) > 1e-15) {
            const char *N = NB[ku], *u = EINH[(int)el->t];
            sb0(); sa("Schaltung ist linear: "); sa(gN); sa(" = a*"); sa(N); sa(" + b"); emit(o, L_FORMULA);
            sb0(); sa(N); sa(" = 0 -> b = "); sv(b0, gunit(q)); sa(";  "); sa(N); sa(" = 1 "); sa(u); sa(" -> a = "); sn(a1); emit(o, L_TEXT);
            double c0 = (T - b0) / a1, c1 = (-T - b0) / a1;
            nr = 0;
            if (c0 > 0) roots[nr++] = c0;
            if (c1 > 0) roots[nr++] = c1;
            if (!nr) roots[nr++] = c0;
            sb0(); sa(N); sa(" = "); fa(); sa(gN); sa(" - b"); fm(); sa("a"); fz(); sa(" = "); sxv(s, ku, roots[0]); emit(o, L_TEXT);
        }
    }
    /* Fall B: allgemein -> Nullstelle suchen */
    int nB = o->n, warB = nr < 0;
    if (nr < 0) {
        static double xs[1300], ys[1300];
        int nx = 0;
        nr = 0;
        if (fld) for (int i = 0; i <= 400; i++) xs[nx++] = i / 400.0;
        else if (el->t == T_U || el->t == T_I) {
            for (int i = 240; i >= 0; i--) xs[nx++] = -m_exp((i * 0.05 - 6) * 2.302585092994046);
            for (int i = 0; i <= 240; i++) xs[nx++] = m_exp((i * 0.05 - 6) * 2.302585092994046);
        } else for (int i = 0; i <= 600; i++) xs[nx++] = m_exp((i * 0.02 - 3) * 2.302585092994046);
        for (int i = 0; i < nx; i++) ys[i] = fx(xs[i]);
        for (int i = 0; i < nx - 1 && nr < 8; i++) {
            double y0 = ys[i], y1 = ys[i + 1];
            if (!endlich(y0) || !endlich(y1)) continue;
            if (y0 == 0) roots[nr++] = xs[i];
            else if ((y0 < 0) != (y1 < 0) && y1 != 0) {
                double a = xs[i], b = xs[i + 1], fa_ = y0;
                for (int j = 0; j < 80; j++) { double m = (a + b) / 2, fm_ = fx(m); if (!endlich(fm_)) break; if ((fm_ < 0) == (fa_ < 0)) { a = m; fa_ = fm_; } else b = m; }
                roots[nr++] = (a + b) / 2;
            } else if (i > 0 && endlich(ys[i - 1]) && eabs(y0) <= eabs(ys[i - 1]) && eabs(y0) <= eabs(y1) && eabs(y0) < 1e-2 * T) {
                double a = xs[i - 1], b = xs[i + 1];
                for (int j = 0; j < 80; j++) { double m1 = a + (b - a) * 0.382, m2 = a + (b - a) * 0.618; if (eabs(fx(m1)) < eabs(fx(m2))) b = m2; else a = m1; }
                double m = (a + b) / 2;
                if (eabs(fx(m)) < 1e-6 * T) roots[nr++] = m;
            }
        }
        if (el->t == T_U || el->t == T_I) { int pos = 0; for (int i = 0; i < nr; i++) if (roots[i] > 0) roots[pos++] = roots[i]; if (pos) nr = pos; }
        for (int i = 1; i < nr; i++) { double v = roots[i]; int j = i - 1; while (j >= 0 && roots[j] > v) { roots[j + 1] = roots[j]; j--; } roots[j + 1] = v; }
        int m = 0;
        for (int i = 0; i < nr; i++) if (!m || eabs(roots[i] - roots[m - 1]) > 1e-6 * (eabs(roots[i]) > 1e-12 ? eabs(roots[i]) : 1e-12)) roots[m++] = roots[i];
        nr = m;
        put(o, L_INFO, "Kein einfacher Zusammenhang -> durch Probieren:");
        double show[5];
        int ns = 0;
        if (fld) { for (int i = 0; i < 5; i++) show[ns++] = i * 0.25; }
        else if (nr) { show[0] = roots[0] / 4; show[1] = roots[0] / 2; show[2] = roots[0] * 2; show[3] = roots[0] * 4; ns = 4; }
        for (int i = 0; i < ns; i++) {
            double y = fx(show[i]) + T;
            sb0(); sa("  "); sa(xn); sa(" = "); sxv(s, ku, show[i]); sa("  ->  "); sa(gN); sa(" = "); if (endlich(y)) sv(y, gunit(q)); else sa("?"); emit(o, L_TEXT);
        }
        if (nr) put(o, L_INFO, "dann Intervallhalbierung, bis die Vorgabe stimmt.");
        else if (fld) {
            double mn = 1e300, mx = -1e300;
            for (int i = 0; i <= 50; i++) { double y = fx(i / 50.0) + T; if (endlich(y)) { if (y < mn) mn = y; if (y > mx) mx = y; } }
            sc_wert(s, ku, fld, orig);
            sb0(); sa("Keine Loesung (moeglich: "); sv(mn, gunit(q)); sa(" bis "); sv(mx, gunit(q)); sa(")"); emit(o, L_RESULT);
            return 1;
        }
    }
    if (nr <= 0) { sc_wert(s, ku, fld, orig); put(o, L_RESULT, "Keine Loesung: die Vorgabe ist so nicht erreichbar."); return 1; }
    if (warB && nr == 1 && !fld) {                 /* Weg mit Formeln statt Probieren */
        static out_t PT;
        out_clear(&PT);
        sc_wert(s, ku, fld, roots[0]);
        if (!pg_loesen(&PT, s, ku, kg, q, T)) { o->n = nB; for (int i = 0; i < PT.n && o->n < MAXLINES; i++) o->l[o->n++] = PT.l[i]; }
    }
    sb0(); sa("=> "); sa(xn); sa(" = ");
    for (int i = 0; i < nr && i < 3; i++) { if (i) sa("  oder  "); sxv(s, ku, roots[i]); }
    emit(o, L_RESULT);
    if (nr > 1) { sb0(); sa("(weiter gerechnet mit "); sxv(s, ku, roots[0]); sa(")"); emit(o, L_INFO); }
    sc_wert(s, ku, fld, roots[0]);
    sb0(); sa("Probe: "); sa(gN); sa(" = "); sv(messe(s, kg, q, 0), gunit(q)); emit(o, L_TEXT);
    (void)t;
    return 0;
}
static int x_unbek_kopf(out_t *o, schaltung_t *s) { return sc_unbekannte(o, s) == 1; }

/* ------------------------------------------------------------------ */
/* Wertetabelle und Quelle aus zwei Messungen                           */
/* ------------------------------------------------------------------ */
#define TMAX 101
static double TX[TMAX], TC[4][TMAX];
static int TN_;
static char TXN[24], TON[16];

int sc_tabelle(out_t *o, schaltung_t *s, int kx, int fld, double a, double b, double st, int ko)
{
    namen(s);
    if (!(st > 0) || !(b > a)) { put(o, L_RESULT, "bis > von und Schritt > 0 noetig"); return 1; }
    if ((b - a) / st > TMAX - 1 + 1e-9) { put(o, L_RESULT, "Hoechstens 100 Schritte"); return 1; }
    sel_t *el = &s->e[kx];
    double orig = fld ? el->k : el->v;
    if (fld) { strcpy(TXN, "k von "); sc_name_basis(s, kx, TXN + 6); } else strcpy(TXN, NB[kx]);
    strcpy(TON, NB[ko]);
    const char *u = fld ? "" : EINH[(int)el->t];
    kopf_f(o, s, "Wertetabelle");
    sb0(); sa(TXN); sa(" von "); if (fld) sn(a); else sv(a, u); sa(" bis "); if (fld) sn(b); else sv(b, u); sa(", Schritt "); if (fld) sn(st); else sv(st, u); emit(o, L_TEXT);
    sb0(); sa("Ausgabe an "); sa(TON); sa("; eta = P("); sa(TON); sa(")/P(Quellen)"); emit(o, L_INFO);
    sb0(); sa(fld ? "k" : TXN); sa(" | U | I | P | eta"); emit(o, L_HEAD);
    TN_ = 0;
    for (int i = 0; i < TMAX; i++) {
        double x = a + i * st;
        if (x > b + st * 1e-9) break;
        if (fld) x = x < 0 ? 0 : x > 1 ? 1 : x;
        sc_wert(s, kx, fld, x);
        TX[TN_] = x;
        if (sc_loese(s, &RT)) { for (int c = 0; c < 4; c++) TC[c][TN_] = unzahl(); TN_++; continue; }
        double P = eabs(sc_leistung(&RT, ko)), Pq;
        TC[0][TN_] = RT.Uok[ko] ? (s->ac ? cbetr(RT.U[ko]) : eabs(RT.U[ko].re)) : unzahl();
        TC[1][TN_] = s->ac ? cbetr(RT.I[ko]) : eabs(RT.I[ko].re);
        TC[2][TN_] = P;
        TC[3][TN_] = quellen_p(s, &RT, &Pq) ? 100 * P / Pq : unzahl();
        TN_++;
    }
    sc_wert(s, kx, fld, orig);
    int im = 0;
    for (int i = 0; i < TN_; i++) {
        sb0(); if (fld) sn(TX[i]); else sv(TX[i], u);
        sa(" | "); sv(TC[0][i], "V"); sa(" | "); sv(TC[1][i], "A"); sa(" | "); sv(TC[2][i], "W"); sa(" | ");
        if (endlich(TC[3][i])) { sn(TC[3][i]); sa(" %"); } else sa("-");
        emit(o, L_TEXT);
        if (TC[2][i] > TC[2][im]) im = i;
    }
    sb0(); sa("Groesstes P("); sa(TON); sa(") = "); sv(TC[2][im], "W"); sa(" bei "); sa(TXN); sa(" = "); if (fld) sn(TX[im]); else sv(TX[im], u); emit(o, L_RESULT);
    put(o, L_INFO, "F2: Graph, F4: Spalte U / I / P / eta wechseln");
    sc_tabelle_graf(2);
    return 0;
}
void sc_tabelle_graf(int sp)
{
    static const char *YN[4] = { "U in V", "I in A", "P in W", "eta in %" };
    static const char *KN[4] = { "U", "I", "P", "eta" };
    char t[40];
    if (TN_ < 2) { GRAF.art = 0; return; }
    strcpy(t, KN[sp]); strcat(t, "("); strcat(t, TON); strcat(t, ") ueber "); strncat(t, TXN, 12);
    graf_neu(2, t, TXN, YN[sp], 1);
    graf_name(0, KN[sp]);
    int n = 0;
    for (int i = 0; i < TN_ && n < GMAXP; i++) {
        double y = TC[sp][i];
        if (!endlich(y)) continue;
        GRAF.x[n] = TX[i]; GRAF.y[0][n] = y; n++;
    }
    GRAF.np = n;
    if (n < 2) GRAF.art = 0;
}

int sc_zwei_messungen(out_t *o, double U1, double I1, double U2, double I2)
{
    return et_quelle_zwei(o, U1, I1, U2, I2);
}

/* ------------------------------------------------------------------ */
/* Beispiele                                                            */
/* ------------------------------------------------------------------ */
const char *SC_BSP_NAME[SC_NBSP] = { "Belasteter Teiler", "Quellen parallel", "Zwei Quellen (Masche)", "Brueckenschaltung",
    "Poti: k gesucht", "Anpassung: RL gesucht", "Wirkungsgrad", "Messung: R gesucht", "Kondensatoren",
    "LED + Vorwiderstand", "Stromquelle", "RC an 230 V, 50 Hz" };
const char *SC_BSP_TIPP[SC_NBSP] = { "Cursor steht auf R3: F5 > F4 Ersatz", "F5 > F4 Ersatz (Klemmen A-B)", "F5 > F2 Masche",
    "Cursor steht auf R5: F5 > F4 Ersatz", "k gesucht fuer U(R1) = 5 V: F5 > F1", "RL fuer P = 0.25 W: F5 > F1",
    "Cursor auf R2: F5 > F1, dann F1 Liste", "R2 gesucht, I(R1) = 0.2 A: F5 > F1", "F5 > F4 Ersatz (C_AB)",
    "F5 > F1 Werte", "F5 > F2 Masche", "Wechselstrom: F5 > F3 Teiler" };

static schaltung_t *BS;
static int kh(int i, int j) { return sc_kante_h(i, j); }
static int kv(int i, int j) { return sc_kante_v(i, j); }
static void bdraht(int i1, int j1, int i2, int j2)
{
    if (j1 == j2) { int a = i1 < i2 ? i1 : i2, b = i1 < i2 ? i2 : i1; for (int i = a; i < b; i++) { sc_loesche(BS, kh(i, j1)); BS->e[kh(i, j1)].t = T_W; } }
    else { int a = j1 < j2 ? j1 : j2, b = j1 < j2 ? j2 : j1; for (int j = a; j < b; j++) { sc_loesche(BS, kv(i1, j)); BS->e[kv(i1, j)].t = T_W; } }
}
static void bzug(const signed char *p, int n) { for (int i = 0; i + 1 < n; i++) bdraht(p[2 * i], p[2 * i + 1], p[2 * i + 2], p[2 * i + 3]); }
static void brect(int i1, int j1, int i2, int j2) { bdraht(i1, j1, i2, j1); bdraht(i2, j1, i2, j2); bdraht(i1, j2, i2, j2); bdraht(i1, j1, i1, j2); }
static int bteil(int t, int k, double v, int dir)
{
    sc_loesche(BS, k);
    sel_t *e = &BS->e[k];
    e->t = (signed char)t; e->n = (signed char)sc_naechste_nr(BS, t); e->v = v; e->dir = (signed char)dir;
    return k;
}
static int nk_(int i, int j) { return j * SC_COLS + i; }

int sc_beispiel(schaltung_t *s, int nr)
{
    int k;
    double f = s->f > 0 ? s->f : 50;
    BS = s;
    sc_neu(s);
    s->f = f;
    switch (nr) {
    case 0:
        brect(2, 1, 12, 5); bdraht(8, 1, 8, 5);
        bteil(T_U, kv(2, 3), 10, -1); bteil(T_R, kh(5, 1), 10, 1); bteil(T_R, kv(8, 3), 40, 1); bteil(T_R, kv(12, 3), 152, 1);
        s->gnd = (short)nk_(2, 5); return 24 * 256 + 7;
    case 1:
        bdraht(3, 1, 12, 1); bdraht(3, 5, 12, 5); bdraht(3, 1, 3, 5); bdraht(8, 1, 8, 5);
        bteil(T_R, kv(3, 1), 2, 1); bteil(T_U, kv(3, 3), 4.5, -1); bteil(T_R, kv(8, 1), 3, 1); bteil(T_U, kv(8, 3), 4.2, -1);
        s->kla = (short)nk_(12, 1); s->klb = (short)nk_(12, 5); s->gnd = (short)nk_(12, 5); return 24 * 256 + 2;
    case 2:
        brect(1, 1, 13, 5); bdraht(7, 1, 7, 5);
        bteil(T_U, kv(1, 3), 10, -1); bteil(T_R, kh(4, 1), 100, 1); bteil(T_R, kv(7, 3), 200, 1); bteil(T_R, kh(10, 1), 300, 1); bteil(T_U, kv(13, 3), 5, -1);
        s->gnd = (short)nk_(1, 5); return 14 * 256 + 7;
    case 3: {
        static const signed char z[] = { 3, 5, 3, 6, 11, 6, 11, 5 };
        brect(3, 1, 11, 5); bdraht(7, 1, 7, 5); bzug(z, 4);
        bteil(T_R, kh(5, 1), 36, 1); bteil(T_R, kh(9, 1), 24, 1); bteil(T_R, kh(5, 5), 12, 1); bteil(T_R, kh(9, 5), 48, 1);
        bteil(T_R, kv(7, 3), 16, 1); bteil(T_U, kv(3, 5), 60, -1);
        s->gnd = (short)nk_(11, 6); return 14 * 256 + 7; }
    case 4: {
        static const signed char z1[] = { 2, 1, 2, 5, 12, 5, 12, 4 }, z2[] = { 8, 2, 12, 2, 12, 3 };
        bdraht(2, 1, 8, 1); bzug(z1, 4); bdraht(8, 3, 8, 5); bzug(z2, 3);
        bteil(T_U, kv(2, 3), 10, -1);
        sc_poti(s, kv(8, 1)); sc_wert(s, kv(8, 1), 0, 1000); s->e[kv(8, 1)].x = 2; s->e[kv(8, 2)].x = 2;
        k = bteil(T_R, kv(12, 3), 1000, 1); s->e[k].gq = 'U'; s->e[k].gv = 5;
        s->gnd = (short)nk_(2, 5); return 16 * 256 + 3; }
    case 5:
        brect(2, 1, 9, 5);
        bteil(T_U, kv(2, 3), 10, -1); bteil(T_R, kh(5, 1), 50, 1);
        k = bteil(T_R, kv(9, 3), 100, 1); s->e[k].x = 1; s->e[k].gq = 'P'; s->e[k].gv = 0.25;
        s->gnd = (short)nk_(2, 5); return 18 * 256 + 7;
    case 6:
        brect(2, 1, 9, 5);
        bteil(T_U, kv(2, 3), 230, -1); bteil(T_R, kh(5, 1), 1.4, 1); bteil(T_R, kv(9, 3), 50, 1);
        s->gnd = (short)nk_(2, 5); return 18 * 256 + 7;
    case 7:
        brect(2, 1, 9, 5); bdraht(4, 1, 4, 5);
        bteil(T_U, kv(2, 3), 1.25, -1);
        k = bteil(T_R, kh(6, 1), 0.5, 1); s->e[k].gq = 'I'; s->e[k].gv = 0.2;
        k = bteil(T_R, kv(9, 3), 10, 1); s->e[k].x = 1;
        bteil(T_R, kv(4, 3), 150, 1);
        s->gnd = (short)nk_(2, 5); return 18 * 256 + 7;
    case 8: {
        static const signed char z[] = { 1, 2, 1, 5, 12, 5, 12, 2 };
        bdraht(1, 2, 4, 2); bdraht(4, 1, 4, 3); bdraht(4, 1, 10, 1); bdraht(4, 2, 10, 2); bdraht(4, 3, 10, 3);
        bdraht(10, 1, 10, 3); bdraht(10, 2, 12, 2); bzug(z, 4);
        bteil(T_C, kh(2, 2), 2.2e-9, 1); bteil(T_C, kh(5, 1), 680e-12, 1); bteil(T_C, kh(7, 1), 470e-12, 1);
        bteil(T_C, kh(6, 2), 100e-12, 1); bteil(T_C, kh(6, 3), 1e-9, 1); bteil(T_C, kh(6, 5), 820e-12, 1);
        s->kla = (short)nk_(1, 2); s->klb = (short)nk_(12, 2); return 24 * 256 + 4; }
    case 9:
        brect(2, 1, 9, 5);
        bteil(T_U, kv(2, 3), 5, -1); bteil(T_R, kh(5, 1), 150, 1); bteil(T_D, kv(9, 3), 2, 1);
        s->gnd = (short)nk_(2, 5); return 18 * 256 + 7;
    case 10:
        brect(2, 1, 11, 5); bdraht(6, 1, 6, 5);
        bteil(T_I, kv(2, 3), 0.02, -1); bteil(T_R, kv(6, 3), 1000, 1); bteil(T_R, kh(8, 1), 470, 1); bteil(T_R, kv(11, 3), 1000, 1);
        s->gnd = (short)nk_(2, 5); return 22 * 256 + 7;
    default:
        brect(2, 1, 9, 5);
        bteil(T_U, kv(2, 3), 230, -1); bteil(T_R, kh(5, 1), 1000, 1); bteil(T_C, kv(9, 3), 4.7e-6, 1);
        s->gnd = (short)nk_(2, 5); s->ac = 1; s->f = 50; return 18 * 256 + 7;
    }
}

void sc_hilfe(out_t *o)
{
    static const char *H[] = {
        "#Zeichnen",
        "Pfeiltasten: Cursor springt Punkt <-> Verbindung",
        "F1 Draht: Stift an/aus, Bewegen zieht Draht",
        "Auf einer Verbindung zwischen 2 Punkten:",
        "  1 R  2 C  3 L  4 Diode  5 U-Quelle  6 I-Quelle",
        "  7 Poti (2 Verbindungen, Schleifer in der Mitte)",
        "  0 Draht   DEL loeschen   EXE Wert eingeben",
        "F4 Drehen: Diode/Quelle umdrehen",
        "#F3 Wert",
        "F1 Wert aendern, F2 x? = Bauteil gesucht (Poti: R/k)",
        "F3 Vorgabe: U, I oder P an einem Bauteil (Messwert).",
        "Jede Rechnung bestimmt dann zuerst x mit Rechenweg.",
        "F4 Last: Widerstand als Last RL markieren (rot).",
        "  F5 > F4 Ersatz rechnet dann immer fuer RL.",
        "#F5 Rechnen",
        "F1 Werte  - alle U, I, P, Pfeile im Bild",
        "F2 Masche - Maschenstromverfahren mit Rechenweg",
        "F3 Teiler - Ersatzwiderstand, Spannungs-/Stromteiler",
        "F4 Ersatz - Ersatzspannungs-/Ersatzstromquelle fuer",
        "            RL (oder Cursor, oder Klemme A und B).",
        "            Formeln: Ri = R1||R2, U0 = Uq*R2/(R1 + R2),",
        "            mehrere Quellen: Ueberlagerung.",
        "            F3 ESB: F1/F2 Spannungs-/Stromquelle,",
        "            F2 Grafik: Kennlinie mit Arbeitspunkt.",
        "F5 Tabelle - Bauteil unter Cursor durchlaufen,",
        "            danach Ausgabe-Bauteil waehlen",
        "F6 2 Mess. - Quelle aus zwei Messungen (U, I)",
        "#F6 Mehr",
        "F1 Masse, F2 Klemme A/B (auf einen Punkt)",
        "F3 DC/AC, F4 Beispiele, F5 Neu, F6 Hilfe",
        "#Werte eingeben",
        "Zahl + Vorsatz: F1 k  F2 M  F3 m  F4 u  F5 n  F6 p",
        "z.B. 4.7k = 4700, 100u = 0.0001, 2E3 = 2000",
        "#Modelle",
        "DC: C = offen, L = Draht. AC: ZL = j*w*L,",
        "ZC = 1/(j*w*C), Werte als Effektivwert, < = Winkel",
        "Diode: leitet mit Schwellspannung U_F oder sperrt",
        "Nur Kondensatoren (DC): Ersatzkapazitaet, Ladung",
    };
    for (unsigned i = 0; i < sizeof H / sizeof H[0]; i++) put(o, H[i][0] == '#' ? L_HEAD : L_TEXT, H[i][0] == '#' ? H[i] + 1 : H[i]);
}
