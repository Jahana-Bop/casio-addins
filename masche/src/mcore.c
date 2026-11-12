/* MASCHE - Rechenkern. Reines C99, nur <string.h>. */
#include <string.h>
#include "mcore.h"

static double qabs(double x) { return x < 0 ? -x : x; }

/* ------------------------------------------------------------------ */
/* Zahlen: 5 gueltige Stellen                                          */
/* ------------------------------------------------------------------ */
void fmtsig(double v, char *buf, int mode)
{
    char t[48];
    double av = qabs(v);
    long long w = 0;
    if (av >= 1e14) {
        strcpy(t, "1E14+");
        w = 1;
    } else {
        int dec = 0;
        if (av > 0) {
            int e = 0;                       /* e = floor(log10(av)) */
            double x = av;
            while (x >= 10) { x /= 10; e++; }
            while (x < 1) { x *= 10; e--; }
            dec = 4 - e;
            if (dec < 0) dec = 0;
            if (dec > 9) dec = 9;
        }
        long long scale = 1;
        for (int i = 0; i < dec; i++) scale *= 10;
        w = (long long)(av * (double)scale + 0.5);
        long long ip = w / scale, fp = w % scale;
        char d[24];
        int k = 0, p = 0;
        do { d[k++] = (char)('0' + ip % 10); ip /= 10; } while (ip > 0);
        for (int i = k - 1; i >= 0; i--) t[p++] = d[i];
        if (fp > 0) {
            int nd = dec;
            while (fp % 10 == 0) { fp /= 10; nd--; }
            char fd[12];
            for (int i = nd - 1; i >= 0; i--) { fd[i] = (char)('0' + fp % 10); fp /= 10; }
            t[p++] = '.';
            for (int i = 0; i < nd; i++) t[p++] = fd[i];
        }
        t[p] = 0;
    }
    int neg = (v < 0 && w > 0);
    buf[0] = 0;
    if (mode == 1 && neg) { strcpy(buf, "(-"); strcat(buf, t); strcat(buf, ")"); }
    else if (mode == 2) { strcpy(buf, neg ? "-" : "+"); strcat(buf, t); }
    else { strcpy(buf, neg ? "-" : ""); strcat(buf, t); }
}

static void itoa_s(int v, char *b)
{
    char t[12];
    int k = 0, p = 0;
    if (v < 0) { b[p++] = '-'; v = -v; }
    do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (k) b[p++] = t[--k];
    b[p] = 0;
}

/* ------------------------------------------------------------------ */
/* Ausgabe                                                             */
/* ------------------------------------------------------------------ */
static char SB[512];
void out_clear(out_t *o) { o->n = 0; }
static void sb0(void) { SB[0] = 0; }
static void sa(const char *s)
{
    size_t l = strlen(SB);
    if (l + 1 < sizeof(SB)) strncat(SB, s, sizeof(SB) - l - 1);
}
static void sn(double v, int mode) { char t[48]; fmtsig(v, t, mode); sa(t); }
static void si(int v) { char t[12]; itoa_s(v, t); sa(t); }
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
        s += take; len -= take;
    } while (len > 0);
}
static void put(out_t *o, int kind, const char *s) { sb0(); sa(s); emit(o, kind); }

/* ------------------------------------------------------------------ */
/* Texte                                                               */
/* ------------------------------------------------------------------ */
void str_link(const circuit_t *c, int k, char *buf)
{
    buf[0] = 0;
    int first = 1;
    char t[12];
    for (int j = 0; j < c->m; j++) {
        int s = c->link[k][j];
        if (!s) continue;
        if (s < 0) strcat(buf, "-");
        else if (!first) strcat(buf, "+");
        strcat(buf, "IM");
        itoa_s(j + 1, t);
        strcat(buf, t);
        first = 0;
    }
}

void str_rnames(const circuit_t *c, int k, char *buf)
{
    int cnt = 0;
    char t[12];
    buf[0] = 0;
    for (int i = 0; i < c->nr; i++) if (c->rcur[i] == k + 1) cnt++;
    if (cnt == 0) { strcpy(buf, "(kein R)"); return; }
    if (cnt > 1) strcat(buf, "(");
    int first = 1;
    for (int i = 0; i < c->nr; i++) {
        if (c->rcur[i] != k + 1) continue;
        if (!first) strcat(buf, "+");
        strcat(buf, "R");
        itoa_s(i + 1, t);
        strcat(buf, t);
        first = 0;
    }
    if (cnt > 1) strcat(buf, ")");
}

void str_mesh(const circuit_t *c, int e, char *buf)
{
    char t[64];
    buf[0] = 0;
    if (c->cnt[e] == 0) { strcpy(buf, "...=0"); return; }
    for (int v = 0; v < c->cnt[e]; v++) {
        int code = c->ent[e][v], a = code < 0 ? -code : code;
        if (code < 0) strcat(buf, "-");
        else if (v > 0) strcat(buf, "+");
        if (a > 100) {
            strcat(buf, "U");
            itoa_s(a - 100, t); strcat(buf, t);
        } else {
            strcat(buf, "I");
            itoa_s(a, t); strcat(buf, t);
            str_rnames(c, a - 1, t); strcat(buf, t);
        }
    }
    strcat(buf, "=0");
}

/* ------------------------------------------------------------------ */
/* Pruefen                                                             */
/* ------------------------------------------------------------------ */
int check_circuit(const circuit_t *c, char *msg)
{
    char t[12];
    if (c->n < 1 || c->m < 1) { strcpy(msg, "Keine Aufgabe eingegeben."); return 1; }
    for (int k = 0; k < c->n; k++) {
        int any = 0;
        for (int j = 0; j < c->m; j++) any |= c->link[k][j] != 0;
        if (!any) {
            strcpy(msg, "Schritt 3: I"); itoa_s(k + 1, t); strcat(msg, t);
            strcat(msg, " hat keine Masche.");
            return 1;
        }
    }
    for (int i = 0; i < c->nr; i++) {
        if (c->rcur[i] < 1 || c->rcur[i] > c->n) {
            strcpy(msg, "Tabelle: R"); itoa_s(i + 1, t); strcat(msg, t);
            strcat(msg, " hat keinen gueltigen Strom.");
            return 1;
        }
    }
    for (int e = 0; e < c->m; e++) {
        if (c->cnt[e] == 0) {
            strcpy(msg, "Schritt 4: Maschensatz M"); itoa_s(e + 1, t); strcat(msg, t);
            strcat(msg, " ist leer.");
            return 1;
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Loesen mit Loesungsweg                                              */
/* ------------------------------------------------------------------ */
static int gauss(int n, double A[MAXM][MAXM], double b[MAXM], double x[MAXM])
{
    double M[MAXM][MAXM + 1];
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) M[i][j] = A[i][j];
        M[i][n] = b[i];
    }
    for (int col = 0; col < n; col++) {
        int p = col;
        for (int r = col + 1; r < n; r++) if (qabs(M[r][col]) > qabs(M[p][col])) p = r;
        if (qabs(M[p][col]) < 1e-12) return 1;
        if (p != col) for (int j = 0; j <= n; j++) { double t = M[p][j]; M[p][j] = M[col][j]; M[col][j] = t; }
        for (int r = 0; r < n; r++) {
            if (r == col) continue;
            double f = M[r][col] / M[col][col];
            for (int j = col; j <= n; j++) M[r][j] -= f * M[col][j];
        }
    }
    for (int i = 0; i < n; i++) x[i] = M[i][n] / M[i][i];
    return 0;
}

static void mlabel(int e) { sa("M"); si(e + 1); sa(": "); }

int solve_circuit(const circuit_t *c, out_t *o, result_t *r)
{
    char msg[80], t[128];
    r->ok = 0;
    if (check_circuit(c, msg)) { put(o, L_RESULT, msg); return 1; }

    int n = c->n, m = c->m;
    double rsum[MAXI] = { 0 };
    for (int i = 0; i < c->nr; i++) rsum[c->rcur[i] - 1] += c->rval[i];

    double T[MAXM][MAXI] = { { 0 } }, D[MAXM][MAXI] = { { 0 } }, rhs[MAXM] = { 0 };
    for (int e = 0; e < m; e++) {
        double left = 0;
        for (int v = 0; v < c->cnt[e]; v++) {
            int code = c->ent[e][v], a = code < 0 ? -code : code, s = code < 0 ? -1 : 1;
            if (a > 100) left += s * c->uval[a - 101];
            else T[e][a - 1] += s;
        }
        rhs[e] = -left;
        for (int k = 0; k < n; k++) D[e][k] = T[e][k] * rsum[k];
    }
    double A[MAXM][MAXM] = { { 0 } };
    for (int e = 0; e < m; e++)
        for (int j = 0; j < m; j++)
            for (int k = 0; k < n; k++) A[e][j] += D[e][k] * c->link[k][j];

    /* 3) */
    put(o, L_HEAD, "3) Verknuepfung der Stroeme");
    for (int k = 0; k < n; k++) {
        sb0(); sa("I"); si(k + 1); sa("="); str_link(c, k, t); sa(t); emit(o, L_FORMULA);
    }
    /* 4) */
    put(o, L_HEAD, "4) Maschensaetze");
    for (int e = 0; e < m; e++) {
        sb0(); mlabel(e); str_mesh(c, e, t); sa(t); emit(o, L_FORMULA);
        for (int q = 0; q < 2; q++) {
            sb0(); sa("    ");
            int any = 0;
            for (int k = 0; k < n; k++) {
                if (T[e][k] == 0) continue;
                if (any) sa("+");
                sa("I"); si(k + 1); sa("(");
                int g = 0;
                for (int i = 0; i < c->nr; i++) {
                    if (c->rcur[i] != k + 1) continue;
                    if (q == 0) {
                        if (T[e][k] < 0) sa("-"); else if (g) sa("+");
                        sa("R"); si(i + 1);
                    } else sn(T[e][k] * c->rval[i], g ? 2 : 0);
                    g = 1;
                }
                if (!g) sa("0");
                sa(")");
                any = 1;
            }
            if (!any) sa("0");
            sa("=");
            int g = 0;
            for (int v = 0; v < c->cnt[e]; v++) {
                int code = c->ent[e][v], a = code < 0 ? -code : code;
                if (a <= 100) continue;
                if (q == 0) {
                    if (code > 0) sa("-"); else if (g) sa("+");
                    sa("U"); si(a - 100);
                } else sn(-(code < 0 ? -1 : 1) * c->uval[a - 101], g ? 2 : 0);
                g = 1;
            }
            if (!g) sa("0");
            emit(o, q == 0 ? L_TEXT : L_TEXT);
        }
        sb0(); sa("    ");
        int any = 0;
        for (int k = 0; k < n; k++) {
            if (D[e][k] == 0) continue;
            sn(D[e][k], any ? 2 : 0); sa("I"); si(k + 1); any = 1;
        }
        if (!any) sa("0");
        sa("="); sn(rhs[e], 0);
        emit(o, L_RESULT);
    }
    /* 5) */
    put(o, L_HEAD, "5) Verknuepfung einsetzen");
    for (int e = 0; e < m; e++) {
        sb0(); mlabel(e);
        int any = 0;
        for (int k = 0; k < n; k++) {
            if (D[e][k] == 0) continue;
            sn(D[e][k], any ? 2 : 0); sa("("); str_link(c, k, t); sa(t); sa(")"); any = 1;
        }
        if (!any) sa("0");
        sa("="); sn(rhs[e], 0);
        emit(o, L_TEXT);
    }
    /* 6) */
    put(o, L_HEAD, "6) Ordnen");
    for (int e = 0; e < m; e++) {
        sb0(); mlabel(e);
        int any = 0;
        for (int j = 0; j < m; j++) {
            int g = 0;
            for (int k = 0; k < n; k++) {
                double u = D[e][k] * c->link[k][j];
                if (u == 0) continue;
                if (!g) { if (any) sa("+"); sa("IM"); si(j + 1); sa("("); sn(u, 0); }
                else sn(u, 2);
                g = 1; any = 1;
            }
            if (g) sa(")");
        }
        if (!any) sa("0");
        sa("="); sn(rhs[e], 0);
        emit(o, L_TEXT);
        sb0(); mlabel(e);
        any = 0;
        for (int j = 0; j < m; j++) {
            if (A[e][j] == 0) continue;
            sn(A[e][j], any ? 2 : 0); sa("IM"); si(j + 1); any = 1;
        }
        if (!any) sa("0");
        sa("="); sn(rhs[e], 0);
        emit(o, L_RESULT);
    }
    /* GS */
    put(o, L_HEAD, "Gleichungssystem loesen");
    if (gauss(m, A, rhs, r->im)) {
        put(o, L_RESULT, "Nicht eindeutig loesbar.");
        put(o, L_INFO, "Verknuepfungen und Maschensaetze pruefen");
        put(o, L_INFO, "(zu wenige/abhaengige Gleichungen?).");
        return 1;
    }
    for (int j = 0; j < m; j++) { sb0(); sa("IM"); si(j + 1); sa("="); sn(r->im[j], 0); sa(" A"); emit(o, L_RESULT); }
    /* 7) */
    put(o, L_HEAD, "7) Einsetzen in 3)");
    for (int k = 0; k < n; k++) {
        double v = 0;
        int terms = 0, negs = 0;
        for (int j = 0; j < m; j++) {
            v += c->link[k][j] * r->im[j];
            if (c->link[k][j]) terms++;
            if (c->link[k][j] < 0) negs++;
        }
        r->ik[k] = v;
        sb0(); sa("I"); si(k + 1); sa("="); str_link(c, k, t); sa(t);
        if (terms > 1 || negs) {
            sa("=");
            int first = 1;
            for (int j = 0; j < m; j++) {
                int s = c->link[k][j];
                if (!s) continue;
                if (first) { if (s < 0) { sa("-"); sn(r->im[j], 1); } else sn(r->im[j], 0); }
                else { sa(s > 0 ? "+" : "-"); sn(r->im[j], 1); }
                first = 0;
            }
        }
        sa("="); sn(v, 0); sa(" A");
        emit(o, L_RESULT);
    }
    r->ok = 1;
    return 0;
}

void load_example(circuit_t *c)
{
    memset(c, 0, sizeof *c);
    c->n = 3; c->m = 2;
    c->link[0][0] = 1;                       /* I1 = IM1 */
    c->link[1][1] = -1;                      /* I2 = -IM2 */
    c->link[2][0] = 1; c->link[2][1] = -1;   /* I3 = IM1-IM2 */
    c->nr = 4;
    c->rval[0] = 20; c->rcur[0] = 1;
    c->rval[1] = 20; c->rcur[1] = 1;
    c->rval[2] = 25; c->rcur[2] = 3;
    c->rval[3] = 15; c->rcur[3] = 2;
    c->nu = 2; c->uval[0] = 15; c->uval[1] = 40;
    c->cnt[0] = 4; c->ent[0][0] = 101; c->ent[0][1] = 1; c->ent[0][2] = 102; c->ent[0][3] = 3;
    c->cnt[1] = 3; c->ent[1][0] = -102; c->ent[1][1] = -2; c->ent[1][2] = -3;
}

/* ------------------------------------------------------------------ */
/* kleiner Parser fuer Eingabefelder: Zahlen, + - * / ( )               */
/* ------------------------------------------------------------------ */
static const char *P;
static int PERR;
static void skip(void) { while (*P == ' ') P++; }
static double p_add(void);
static double p_prim(void)
{
    skip();
    if ((*P >= '0' && *P <= '9') || *P == '.') {
        double v = 0, sc = 1;
        int dot = 0, seen = 0;
        while ((*P >= '0' && *P <= '9') || *P == '.') {
            if (*P == '.') { if (dot) { PERR = 1; return 0; } dot = 1; }
            else { v = v * 10 + (*P - '0'); if (dot) sc *= 10; seen = 1; }
            P++;
        }
        if (!seen) PERR = 1;
        return v / sc;
    }
    if (*P == '(') { P++; double v = p_add(); skip(); if (*P == ')') P++; return v; }
    PERR = 1;
    return 0;
}
static double p_un(void)
{
    skip();
    if (*P == '-') { P++; return -p_un(); }
    if (*P == '+') { P++; return p_un(); }
    double v = p_prim();
    skip();
    while (*P == '(') v *= p_prim();
    return v;
}
static double p_mul(void)
{
    double v = p_un();
    for (;;) {
        skip();
        if (*P == '*') { P++; v *= p_un(); }
        else if (*P == '/') { P++; double d = p_un(); if (d == 0) { PERR = 2; return 0; } v /= d; }
        else return v;
    }
}
static double p_add(void)
{
    double v = p_mul();
    for (;;) {
        skip();
        if (*P == '+') { P++; v += p_mul(); }
        else if (*P == '-') { P++; v -= p_mul(); }
        else return v;
    }
}
int num_eval(const char *s, double *res)
{
    P = s; PERR = 0;
    skip();
    if (!*P) return 1;
    double v = p_add();
    skip();
    if (*P) PERR = 1;
    if (PERR) return PERR;
    *res = v;
    return 0;
}
