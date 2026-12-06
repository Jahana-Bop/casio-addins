/* QUADFKT - Rechenkern. Reines C99 ohne Bibliotheken ausser <string.h>,
 * damit es mit dem fxSDK und auch am PC (Tests) uebersetzt. */
#include <string.h>
#include "core.h"

/* ------------------------------------------------------------------ */
/* kleine Mathe-Helfer (kein libm noetig)                              */
/* ------------------------------------------------------------------ */
static double qabs(double x) { return x < 0 ? -x : x; }

double qsqrt(double x)
{
    if (x <= 0) return 0;
    double g = x > 1 ? x : 1;
    for (int i = 0; i < 80; i++) {
        double ng = 0.5 * (g + x / g);
        if (qabs(ng - g) <= 1e-15 * ng) { g = ng; break; }
        g = ng;
    }
    return g;
}

/* sehr kleine Werte (Rundungsreste) auf 0 setzen */
static double clean(double v, double scale)
{
    if (qabs(v) < 1e-9 * (1 + qabs(scale))) return 0;
    return v;
}

double fval(const func_t *f, double x) { return f->a * x * x + f->b * x + f->c; }

/* ------------------------------------------------------------------ */
/* Zahlen formatieren (4 Nachkommastellen, wie im BASIC-Programm)       */
/* ------------------------------------------------------------------ */
void fmtnum(double v, char *buf, int mode)
{
    char t[40];
    double av = qabs(v);
    long long w = 0;
    if (av >= 9e14) {
        strcpy(t, "9E14+");
        w = 1;
    } else {
        w = (long long)(av * 10000.0 + 0.5);
        long long ip = w / 10000, fp = w % 10000;
        char d[24];
        int k = 0, p = 0;
        do { d[k++] = (char)('0' + ip % 10); ip /= 10; } while (ip > 0);
        for (int i = k - 1; i >= 0; i--) t[p++] = d[i];
        if (fp > 0) {
            int nd = 4;
            while (fp % 10 == 0) { fp /= 10; nd--; }
            char fd[4];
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

/* ------------------------------------------------------------------ */
/* Ausgabe                                                             */
/* ------------------------------------------------------------------ */
static char SB[256];

void out_clear(out_t *o) { o->n = 0; }

/* Braucht der Ausdruck Klammern, wenn er Zaehler/Nenner wird? (+, - nicht am Anfang, *, /) */
static int braucht_klammer(const char *s, int n, int nenner)
{
    int d = 0;
    for (int i = 0; i < n; i++) {
        char c = s[i];
        if (c == '(' || c == FR_AUF[0]) d++;
        else if ((c == ')' || c == FR_ZU[0]) && d > 0) d--;
        else if (d == 0 && (c == '+' || (c == '-' && i > 0 && s[i - 1] != 'E') || (nenner && (c == '*' || c == '/'))))
            return 1;
    }
    return 0;
}

static void lin_teil(const char *s, int n, char *out, int *p, int max)
{
    for (int i = 0; i < n && *p < max - 1; i++) {
        if (s[i] != FR_AUF[0]) { if (s[i] != FR_STRICH[0] && s[i] != FR_ZU[0]) out[(*p)++] = s[i]; continue; }
        int d = 1, m = -1, j = i + 1;
        for (; j < n; j++) {
            if (s[j] == FR_AUF[0]) d++;
            else if (s[j] == FR_STRICH[0] && d == 1) m = j;
            else if (s[j] == FR_ZU[0] && --d == 0) break;
        }
        if (m < 0) m = j;
        int kz = braucht_klammer(s + i + 1, m - i - 1, 0), kn = braucht_klammer(s + m + 1, j - m - 1, 1);
        if (kz && *p < max - 1) out[(*p)++] = '(';
        lin_teil(s + i + 1, m - i - 1, out, p, max);
        if (kz && *p < max - 1) out[(*p)++] = ')';
        if (*p < max - 1) out[(*p)++] = '/';
        if (kn && *p < max - 1) out[(*p)++] = '(';
        if (m < j) lin_teil(s + m + 1, j - m - 1, out, p, max);
        if (kn && *p < max - 1) out[(*p)++] = ')';
        i = j;
    }
}

void linear(const char *s, char *out, int n)
{
    int p = 0;
    lin_teil(s, (int)strlen(s), out, &p, n);
    out[p] = 0;
}

static void sb0(void) { SB[0] = 0; }
static void sa(const char *s)
{
    size_t l = strlen(SB);
    if (l + 1 >= sizeof(SB)) return;
    strncat(SB, s, sizeof(SB) - l - 1);
}
static void sn(double v, int mode) { char t[48]; fmtnum(v, t, mode); sa(t); }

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

/* Polynom schoen schreiben: 0.5x^2+x-1.5 (Nullterme weg, 1 vor x weg) */
static void spoly(double a, double b, double c)
{
    int first = 1;
    char t[48];
    double co[3] = { a, b, c };
    const char *pw[3] = { "x^2", "x", "" };
    for (int i = 0; i < 3; i++) {
        double v = co[i];
        if (v == 0) continue;
        if (i < 2 && (v == 1 || v == -1)) {
            sa(v < 0 ? "-" : (first ? "" : "+"));
        } else {
            fmtnum(v, t, first ? 0 : 2);
            sa(t);
        }
        sa(pw[i]);
        first = 0;
    }
    if (first) sa("0");
}

/* (x-k) schoen: x-3, x+2, x */
static void sxk(double k)
{
    sa("x");
    if (k != 0) sn(-k, 2);
}

/* Linearfaktor schoen: x oder (x-3) */
static void sfactor(double k)
{
    if (k == 0) { sa("x"); return; }
    sa("("); sxk(k); sa(")");
}

/* Vorfaktor a schoen: "", "-", "0.5" */
static void sfac(double a)
{
    if (a == 1) return;
    if (a == -1) { sa("-"); return; }
    sn(a, 0);
}

/* ------------------------------------------------------------------ */
/* Term-Parser (z.B. "2(x-3)^2+6", "(90-x)(330+6x)")                   */
/* ------------------------------------------------------------------ */
static const char *P;
static double PX;
static int PERR;

static void skip(void) { while (*P == ' ') P++; }
static double p_add(void);

static int starts_primary(void)
{
    skip();
    char c = *P;
    return (c >= '0' && c <= '9') || c == '.' || c == 'x' || c == 'X' || c == '(';
}

static double p_prim(void)
{
    skip();
    char c = *P;
    if ((c >= '0' && c <= '9') || c == '.') {
        double v = 0, scale = 1;
        int seen = 0, dot = 0;
        while ((*P >= '0' && *P <= '9') || *P == '.') {
            if (*P == '.') { if (dot) { PERR = 1; return 0; } dot = 1; }
            else { v = v * 10 + (*P - '0'); if (dot) scale *= 10; seen = 1; }
            P++;
        }
        if (!seen) { PERR = 1; return 0; }
        return v / scale;
    }
    if (c == 'x' || c == 'X') { P++; return PX; }
    if (c == '(') {
        P++;
        double v = p_add();
        skip();
        if (*P == ')') P++; /* fehlende Klammer am Ende wird toleriert */
        else if (*P) PERR = 1;
        return v;
    }
    PERR = 1;
    return 0;
}

static double p_unary(void);

static double p_pow(void)
{
    double b = p_prim();
    skip();
    if (*P == '^') {
        P++;
        double e = p_unary();
        /* nur ganzzahlige Exponenten 0..10 (reicht fuer Schulaufgaben) */
        int n = (int)e;
        if ((double)n != e || n < 0 || n > 10) { PERR = 1; return 0; }
        double r = 1;
        for (int i = 0; i < n; i++) r *= b;
        return r;
    }
    return b;
}

static double p_imp(void)
{
    double v = p_pow();
    while (starts_primary()) v *= p_pow();
    return v;
}

static double p_unary(void)
{
    skip();
    if (*P == '-') { P++; return -p_unary(); }
    if (*P == '+') { P++; return p_unary(); }
    return p_imp();
}

static double p_mul(void)
{
    double v = p_unary();
    for (;;) {
        skip();
        if (*P == '*') { P++; v *= p_unary(); }
        else if (*P == '/') {
            P++;
            double d = p_unary();
            if (d == 0) { PERR = 2; return 0; }
            v /= d;
        } else return v;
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

int expr_eval(const char *s, double x, double *res)
{
    P = s; PX = x; PERR = 0;
    skip();
    if (!*P) return 1;
    double v = p_add();
    skip();
    if (*P) PERR = 1;
    if (PERR) return PERR;
    *res = v;
    return 0;
}

int term_coeffs(const char *s, double *a, double *b, double *c)
{
    double y0, y1, ym, y2, y3, yh;
    if (expr_eval(s, 0, &y0)) return 1;
    if (expr_eval(s, 1, &y1) || expr_eval(s, -1, &ym) || expr_eval(s, 2, &y2)
        || expr_eval(s, 3, &y3) || expr_eval(s, 0.5, &yh)) return 2;
    double C = y0, A = (y1 + ym) / 2 - C, B = (y1 - ym) / 2;
    double sc = 1 + qabs(y2) + qabs(y3) + qabs(yh);
    double err = qabs(y2 - (4 * A + 2 * B + C)) + qabs(y3 - (9 * A + 3 * B + C))
               + qabs(yh - (0.25 * A + 0.5 * B + C));
    if (err > 1e-7 * sc) return 2;
    *a = clean(A, sc); *b = clean(B, sc); *c = clean(C, sc);
    return 0;
}

/* ------------------------------------------------------------------ */
/* pq-Formel mit Rechenweg. Rueckgabe: Anzahl Loesungen                 */
/* ------------------------------------------------------------------ */
static int pq(out_t *o, double a, double b, double c, double *x1, double *x2)
{
    double p = b / a, q = c / a;
    put(o, L_INFO, "durch a teilen:");
    sb0(); sa("p=b/a="); sn(b, 0); sa("/"); sn(a, 1); sa("="); sn(p, 0); emit(o, L_TEXT);
    sb0(); sa("q=c/a="); sn(c, 0); sa("/"); sn(a, 1); sa("="); sn(q, 0); emit(o, L_TEXT);
    sb0(); spoly(1, p, q); sa("=0"); emit(o, L_FORMULA);
    put(o, L_INFO, "pq-Formel: x=-p/2 +- sqrt(D)");
    put(o, L_INFO, "mit D=(p/2)^2-q");
    double h = -p / 2, D = p * p / 4 - q;
    D = clean(D, p * p / 4 + qabs(q));
    sb0(); sa("D=("); sn(p / 2, 0); sa(")^2-"); sn(q, 1); sa("="); sn(D, 0); emit(o, L_TEXT);
    if (D < 0) { put(o, L_RESULT, "D<0: keine Loesung"); return 0; }
    if (D == 0) {
        *x1 = *x2 = h;
        sb0(); sa("D=0: genau eine Loesung"); emit(o, L_INFO);
        sb0(); sa("x=-p/2="); sn(h, 0); emit(o, L_RESULT);
        return 1;
    }
    double r = qsqrt(D);
    *x1 = h - r; *x2 = h + r;
    put(o, L_INFO, "D>0: zwei Loesungen");
    sb0(); sa("x1="); sn(h, 0); sa("-sqrt("); sn(D, 0); sa(")="); sn(*x1, 0); emit(o, L_RESULT);
    sb0(); sa("x2="); sn(h, 0); sa("+sqrt("); sn(D, 0); sa(")="); sn(*x2, 0); emit(o, L_RESULT);
    return 2;
}

static void addpt(func_t *f, double x, double y)
{
    if (f->npts < 6) { f->px[f->npts] = x; f->py[f->npts] = y; f->npts++; }
}

/* ------------------------------------------------------------------ */
/* Komplette Untersuchung von f(x)=ax^2+bx+c                            */
/* ------------------------------------------------------------------ */
static int analyse(out_t *o, func_t *f, double a, double b, double c)
{
    f->valid = 0; f->npts = 0; f->hasline = 0;
    if (a == 0) {
        put(o, L_RESULT, "a=0: keine quadratische Funktion");
        return 1;
    }
    f->valid = 1; f->a = a; f->b = b; f->c = c;

    put(o, L_HEAD, "Allgemeine Form");
    put(o, L_INFO, "f(x)=ax^2+bx+c");
    sb0(); sa("f(x)="); spoly(a, b, c); emit(o, L_RESULT);
    sb0(); sa("a="); sn(a, 0); sa("  b="); sn(b, 0); sa("  c="); sn(c, 0); emit(o, L_TEXT);

    put(o, L_HEAD, "Scheitelpunkt");
    double xs = -b / (2 * a);
    put(o, L_INFO, "xs=-b/(2a)");
    sb0(); sa("xs=-"); sn(b, 1); sa("/(2*"); sn(a, 1); sa(")="); sn(xs, 0); emit(o, L_TEXT);
    double ys = a * xs * xs + b * xs + c;
    ys = clean(ys, qabs(c) + qabs(a * xs * xs));
    put(o, L_INFO, "ys=f(xs)");
    sb0(); sa("ys="); sn(a, 0); sa("*"); sn(xs, 1); sa("^2"); sn(b, 2); sa("*"); sn(xs, 1); sn(c, 2);
    sa("="); sn(ys, 0); emit(o, L_TEXT);
    sb0(); sa("S("); sn(xs, 0); sa("|"); sn(ys, 0); sa(")"); emit(o, L_RESULT);
    sb0(); sa("y-Achsenabschnitt: Sy(0|"); sn(c, 0); sa(")"); emit(o, L_RESULT);
    f->xs = xs; f->ys = ys;
    addpt(f, xs, ys);

    put(o, L_HEAD, "Scheitelpunktform");
    put(o, L_INFO, "f(x)=a(x-xs)^2+ys");
    sb0(); sa("f(x)="); sfac(a); sa("("); sxk(xs); sa(")^2"); if (ys != 0) sn(ys, 2); emit(o, L_RESULT);
    put(o, L_HEAD, "Form der Parabel");
    put(o, L_TEXT, a > 0 ? "a>0: nach oben geoeffnet" : "a<0: nach unten geoeffnet");
    if (qabs(a) < 1) put(o, L_TEXT, "|a|<1: gestaucht");
    else if (qabs(a) > 1) put(o, L_TEXT, "|a|>1: gestreckt");
    else put(o, L_TEXT, "|a|=1: wie Normalparabel");
    put(o, L_TEXT, a > 0 ? "Scheitel = Tiefpunkt (Minimum)" : "Scheitel = Hochpunkt (Maximum)");

    put(o, L_HEAD, "Nullstellen: f(x)=0");
    sb0(); spoly(a, b, c); sa("=0"); emit(o, L_FORMULA);
    double x1 = 0, x2 = 0;
    int nr = pq(o, a, b, c, &x1, &x2);
    f->nroots = nr; f->x1 = x1; f->x2 = x2;
    if (nr == 1) { sb0(); sa("N("); sn(x1, 0); sa("|0)"); emit(o, L_RESULT); }
    if (nr == 2) {
        sb0(); sa("N1("); sn(x1, 0); sa("|0)  N2("); sn(x2, 0); sa("|0)"); emit(o, L_RESULT);
        addpt(f, x1, 0); addpt(f, x2, 0);
    }

    put(o, L_HEAD, "Linearfaktorform");
    if (nr == 0) put(o, L_TEXT, "nicht moeglich (keine Nullstellen)");
    else if (nr == 1) {
        put(o, L_INFO, "f(x)=a(x-x1)^2");
        sb0(); sa("f(x)="); sfac(a); if (x1 == 0) sa("x^2"); else { sa("("); sxk(x1); sa(")^2"); } emit(o, L_RESULT);
    } else {
        put(o, L_INFO, "f(x)=a(x-x1)(x-x2)");
        sb0(); sa("f(x)="); sfac(a); sfactor(x1); sfactor(x2); emit(o, L_RESULT);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Aufgaben                                                            */
/* ------------------------------------------------------------------ */
int task_general(out_t *o, func_t *f, double a, double b, double c)
{
    return analyse(o, f, a, b, c);
}

int task_term(out_t *o, func_t *f, const char *term)
{
    double a, b, c;
    put(o, L_HEAD, "Eingabe");
    sb0(); sa("f(x)="); sa(term); emit(o, L_FORMULA);
    int r = term_coeffs(term, &a, &b, &c);
    if (r == 1) { put(o, L_RESULT, "Eingabe nicht lesbar."); return 1; }
    if (r == 2) { put(o, L_RESULT, "Das ist keine quadratische"); put(o, L_RESULT, "Funktion (Grad > 2?)."); return 1; }
    put(o, L_INFO, "ausmultipliziert:");
    sb0(); sa("f(x)="); spoly(a, b, c); emit(o, L_TEXT);
    return analyse(o, f, a, b, c);
}

int task_vertexform(out_t *o, func_t *f, double a, double xs, double ys)
{
    put(o, L_HEAD, "Ausmultiplizieren");
    put(o, L_INFO, "f(x)=a(x-xs)^2+ys");
    sb0(); sa("f(x)="); sn(a, 0); sa("(x"); sn(-xs, 2); sa(")^2"); sn(ys, 2); emit(o, L_TEXT);
    put(o, L_INFO, "binomische Formel:");
    sb0(); sa("f(x)="); sn(a, 0); sa("(x^2"); sn(-2 * xs, 2); sa("x"); sn(xs * xs, 2); sa(")"); sn(ys, 2);
    emit(o, L_TEXT);
    put(o, L_INFO, "Klammer aufloesen:");
    sb0(); sa("f(x)="); sn(a, 0); sa("x^2"); sn(-2 * a * xs, 2); sa("x"); sn(a * xs * xs, 2); sn(ys, 2);
    emit(o, L_TEXT);
    return analyse(o, f, a, -2 * a * xs, a * xs * xs + ys);
}

int task_factorform(out_t *o, func_t *f, double a, double x1, double x2)
{
    put(o, L_HEAD, "Ausmultiplizieren");
    put(o, L_INFO, "f(x)=a(x-x1)(x-x2)");
    sb0(); sa("f(x)="); sn(a, 0); sa("(x"); sn(-x1, 2); sa(")(x"); sn(-x2, 2); sa(")"); emit(o, L_TEXT);
    sb0(); sa("f(x)="); sn(a, 0); sa("(x^2"); sn(-(x1 + x2), 2); sa("x"); sn(x1 * x2, 2); sa(")");
    emit(o, L_TEXT);
    return analyse(o, f, a, -a * (x1 + x2), a * x1 * x2);
}

int task_vertex_point(out_t *o, func_t *f, double xs, double ys, double px, double py)
{
    put(o, L_HEAD, "Ansatz Scheitelpunktform");
    put(o, L_INFO, "f(x)=a(x-xs)^2+ys");
    sb0(); sa("f(x)=a(x"); sn(-xs, 2); sa(")^2"); sn(ys, 2); emit(o, L_TEXT);
    if (px == xs) {
        put(o, L_RESULT, "Der Punkt liegt senkrecht ueber");
        put(o, L_RESULT, "dem Scheitel: a ist nicht bestimmbar.");
        f->valid = 0;
        return 1;
    }
    put(o, L_HEAD, "Punkt einsetzen");
    sb0(); sa("P("); sn(px, 0); sa("|"); sn(py, 0); sa("):"); emit(o, L_INFO);
    sb0(); sn(py, 0); sa("=a("); sn(px, 0); sn(-xs, 2); sa(")^2"); sn(ys, 2); emit(o, L_TEXT);
    double d2 = (px - xs) * (px - xs);
    sb0(); sn(py, 0); sa("=a*"); sn(d2, 0); sn(ys, 2); emit(o, L_TEXT);
    put(o, L_INFO, "nach a umstellen:");
    double a = (py - ys) / d2;
    sb0(); sa("a=("); sn(py, 0); sn(-ys, 2); sa(")/"); sn(d2, 0); sa("="); sn(a, 0); emit(o, L_RESULT);
    if (a == 0) { put(o, L_RESULT, "a=0: keine Parabel"); f->valid = 0; return 1; }
    return task_vertexform(o, f, a, xs, ys);
}

int task_roots_point(out_t *o, func_t *f, double x1, double x2, double px, double py)
{
    put(o, L_HEAD, "Ansatz Linearfaktorform");
    put(o, L_INFO, "f(x)=a(x-x1)(x-x2)");
    sb0(); sa("f(x)=a(x"); sn(-x1, 2); sa(")(x"); sn(-x2, 2); sa(")"); emit(o, L_TEXT);
    double pr = (px - x1) * (px - x2);
    if (pr == 0) {
        put(o, L_RESULT, "Der Punkt ist selbst eine Nullstelle:");
        put(o, L_RESULT, "a ist nicht bestimmbar.");
        f->valid = 0;
        return 1;
    }
    put(o, L_HEAD, "Punkt einsetzen");
    sb0(); sa("P("); sn(px, 0); sa("|"); sn(py, 0); sa("):"); emit(o, L_INFO);
    sb0(); sn(py, 0); sa("=a("); sn(px, 0); sn(-x1, 2); sa(")("); sn(px, 0); sn(-x2, 2); sa(")");
    emit(o, L_TEXT);
    sb0(); sn(py, 0); sa("=a*"); sn(pr, 1); emit(o, L_TEXT);
    put(o, L_INFO, "nach a umstellen:");
    double a = py / pr;
    sb0(); sa("a="); sn(py, 0); sa("/"); sn(pr, 1); sa("="); sn(a, 0); emit(o, L_RESULT);
    if (a == 0) { put(o, L_RESULT, "a=0: keine Parabel"); f->valid = 0; return 1; }
    return task_factorform(o, f, a, x1, x2);
}

int task_3points(out_t *o, func_t *f, double xa, double ya, double xb, double yb, double xc, double yc)
{
    if ((xb - xa) * (xc - xa) * (xc - xb) == 0) {
        put(o, L_RESULT, "Die x-Werte muessen");
        put(o, L_RESULT, "verschieden sein.");
        f->valid = 0;
        return 1;
    }
    put(o, L_HEAD, "Punkte in f(x)=ax^2+bx+c einsetzen");
    sb0(); sa("I:   "); sn(ya, 0); sa("="); sn(xa * xa, 0); sa("a"); sn(xa, 2); sa("b+c"); emit(o, L_TEXT);
    sb0(); sa("II:  "); sn(yb, 0); sa("="); sn(xb * xb, 0); sa("a"); sn(xb, 2); sa("b+c"); emit(o, L_TEXT);
    sb0(); sa("III: "); sn(yc, 0); sa("="); sn(xc * xc, 0); sa("a"); sn(xc, 2); sa("b+c"); emit(o, L_TEXT);
    put(o, L_HEAD, "c eliminieren");
    put(o, L_INFO, "(II-I)/(x2-x1) und (III-I)/(x3-x1):");
    double r = (yb - ya) / (xb - xa), s = (yc - ya) / (xc - xa);
    sb0(); sn(r, 0); sa("="); sn(xb + xa, 0); sa("a+b"); emit(o, L_TEXT);
    sb0(); sn(s, 0); sa("="); sn(xc + xa, 0); sa("a+b"); emit(o, L_TEXT);
    put(o, L_INFO, "subtrahieren:");
    sb0(); sn(s - r, 0); sa("="); sn(xc - xb, 0); sa("a"); emit(o, L_TEXT);
    double a = (s - r) / (xc - xb);
    sb0(); sa("a="); sn(a, 0); emit(o, L_RESULT);
    double b = r - (xb + xa) * a;
    sb0(); sa("b="); sn(r, 0); sa("-"); sn(xb + xa, 1); sa("*"); sn(a, 1); sa("="); sn(b, 0); emit(o, L_RESULT);
    double c = ya - a * xa * xa - b * xa;
    put(o, L_INFO, "c aus I:");
    sb0(); sa("c="); sn(ya, 0); sa("-"); sn(a, 1); sa("*"); sn(xa * xa, 1); sa("-"); sn(b, 1); sa("*"); sn(xa, 1);
    sa("="); sn(c, 0); emit(o, L_RESULT);
    double sc = qabs(ya) + qabs(yb) + qabs(yc);
    return analyse(o, f, clean(a, sc), clean(b, sc), clean(c, sc));
}

/* Normalparabel f(x)=x^2+bx+c (bzw. a bekannt, z.B. -1) durch zwei Punkte:
 * a ist gegeben, also bleiben nur b und c -> zwei Gleichungen reichen. */
int task_normal_2points(out_t *o, func_t *f, double a, double xa, double ya, double xb, double yb)
{
    f->valid = 0;
    if (a == 0) { put(o, L_RESULT, "a darf nicht 0 sein."); return 1; }
    if (xa == xb) {
        put(o, L_RESULT, "Die x-Werte muessen");
        put(o, L_RESULT, "verschieden sein.");
        return 1;
    }
    put(o, L_HEAD, "Ansatz");
    sb0(); sa("f(x)="); sfac(a); sa("x^2+bx+c"); emit(o, L_FORMULA);
    if (a == 1) put(o, L_INFO, "Normalparabel: a=1, gesucht b und c");
    else if (a == -1) put(o, L_INFO, "gespiegelte Normalparabel: a=-1");
    else { sb0(); sa("a="); sn(a, 0); sa(" ist bekannt, gesucht b und c"); emit(o, L_INFO); }

    put(o, L_HEAD, "Punkte einsetzen");
    /* y = a*x^2 + b*x + c  ->  y - a*x^2 = b*x + c */
    double ra = ya - a * xa * xa, rb = yb - a * xb * xb;
    sb0(); sa("I:  "); sn(ya, 0); sa("="); sn(a, 0); sa("*"); sn(xa, 1); sa("^2"); sn(xa, 2); sa("b+c"); emit(o, L_TEXT);
    sb0(); sa("II: "); sn(yb, 0); sa("="); sn(a, 0); sa("*"); sn(xb, 1); sa("^2"); sn(xb, 2); sa("b+c"); emit(o, L_TEXT);
    put(o, L_INFO, "Zahlen ohne b, c nach links:");
    sb0(); sa("I:  "); sn(ra, 0); sa("="); sn(xa, 0); sa("b+c"); emit(o, L_TEXT);
    sb0(); sa("II: "); sn(rb, 0); sa("="); sn(xb, 0); sa("b+c"); emit(o, L_TEXT);

    put(o, L_HEAD, "c eliminieren: II - I");
    sb0(); sn(rb - ra, 0); sa("="); sn(xb - xa, 0); sa("b"); emit(o, L_TEXT);
    double b = (rb - ra) / (xb - xa);
    sb0(); sa("b="); sn(rb - ra, 0); sa("/"); sn(xb - xa, 1); sa("="); sn(b, 0); emit(o, L_RESULT);
    put(o, L_INFO, "b in I einsetzen:");
    double c = ra - b * xa;
    sb0(); sa("c="); sn(ra, 0); sa("-"); sn(b, 1); sa("*"); sn(xa, 1); sa("="); sn(c, 0); emit(o, L_RESULT);
    double sc = qabs(ya) + qabs(yb) + qabs(a * xa * xa) + qabs(a * xb * xb);
    return analyse(o, f, a, clean(b, sc), clean(c, sc));
}

int task_line_parabola(out_t *o, func_t *f, double a, double b, double c, double m, double n)
{
    f->valid = 0; f->npts = 0;
    if (a == 0) { put(o, L_RESULT, "a darf nicht 0 sein."); return 1; }
    put(o, L_HEAD, "Gleichsetzen");
    sb0(); spoly(a, b, c); sa("="); spoly(0, m, n); emit(o, L_FORMULA);
    put(o, L_INFO, "alles nach links:");
    double e = b - m, g = c - n;
    sb0(); spoly(a, e, g); sa("=0"); emit(o, L_FORMULA);
    double x1 = 0, x2 = 0;
    int nr = pq(o, a, e, g, &x1, &x2);
    f->valid = 1; f->a = a; f->b = b; f->c = c; f->hasline = 1; f->m = m; f->n = n;
    f->xs = -b / (2 * a); f->ys = fval(f, f->xs); f->nroots = 0;
    put(o, L_HEAD, "Lage der Geraden");
    if (nr == 0) {
        put(o, L_RESULT, "Passante: kein gemeinsamer Punkt");
    } else {
        put(o, L_RESULT, nr == 1 ? "Tangente: ein Beruehrpunkt" : "Sekante: zwei Schnittpunkte");
        put(o, L_INFO, "y-Werte mit der Geraden berechnen:");
        for (int i = 0; i < nr; i++) {
            double x = i == 0 ? x1 : x2, y = m * x + n;
            sb0(); sa("y="); sn(m, 0); sa("*"); sn(x, 1); sn(n, 2); sa("="); sn(y, 0); emit(o, L_TEXT);
            sb0(); sa(nr == 1 ? "B(" : (i == 0 ? "S1(" : "S2(")); sn(x, 0); sa("|"); sn(y, 0); sa(")");
            emit(o, L_RESULT);
            addpt(f, x, y);
        }
    }
    addpt(f, f->xs, f->ys);
    return 0;
}

int task_equation(out_t *o, func_t *f, const char *left, const char *right)
{
    double a1, b1, c1, a2, b2, c2;
    f->valid = 0; f->npts = 0;
    put(o, L_HEAD, "Gleichung");
    sb0(); sa(left); sa("="); sa(right); emit(o, L_FORMULA);
    int r1 = term_coeffs(left, &a1, &b1, &c1), r2 = term_coeffs(right, &a2, &b2, &c2);
    if (r1 == 1 || r2 == 1) { put(o, L_RESULT, "Eingabe nicht lesbar."); return 1; }
    if (r1 || r2) { put(o, L_RESULT, "Keine quadratische Gleichung."); return 1; }
    double sc = qabs(a1) + qabs(b1) + qabs(c1) + qabs(a2) + qabs(b2) + qabs(c2);
    double a = clean(a1 - a2, sc), b = clean(b1 - b2, sc), c = clean(c1 - c2, sc);
    put(o, L_INFO, "alles nach links:");
    sb0(); spoly(a, b, c); sa("=0"); emit(o, L_FORMULA);

    put(o, L_HEAD, "Loesungsverfahren");
    if (a == 0) {
        if (b == 0) {
            put(o, L_RESULT, c == 0 ? "Jedes x ist Loesung." : "Keine Loesung.");
            return 0;
        }
        put(o, L_TEXT, "a=0: lineare Gleichung");
        put(o, L_INFO, "x=-c/b");
        sb0(); sa("x=-"); sn(c, 1); sa("/"); sn(b, 1); sa("="); sn(-c / b, 0); emit(o, L_RESULT);
        return 0;
    }
    if (c == 0 && b != 0) {
        put(o, L_TEXT, "c=0: x ausklammern");
        sb0(); sa("x("); spoly(0, a, b); sa(")=0"); emit(o, L_FORMULA);
        put(o, L_INFO, "Satz vom Nullprodukt:");
        put(o, L_RESULT, "x1=0");
        sb0(); sa("x2=-b/a=-"); sn(b, 1); sa("/"); sn(a, 1); sa("="); sn(-b / a, 0); emit(o, L_RESULT);
        return 0;
    }
    if (b == 0) {
        put(o, L_TEXT, "b=0: Wurzelziehen");
        double w = -c / a;
        sb0(); sa("x^2=-c/a=-"); sn(c, 1); sa("/"); sn(a, 1); sa("="); sn(w, 0); emit(o, L_TEXT);
        if (w < 0) { put(o, L_RESULT, "x^2<0: keine Loesung"); return 0; }
        if (w == 0) { put(o, L_RESULT, "x=0"); return 0; }
        sb0(); sa("x1=-sqrt("); sn(w, 0); sa(")="); sn(-qsqrt(w), 0); emit(o, L_RESULT);
        sb0(); sa("x2=sqrt("); sn(w, 0); sa(")="); sn(qsqrt(w), 0); emit(o, L_RESULT);
        return 0;
    }
    put(o, L_TEXT, "b und c nicht 0: pq-Formel");
    double x1, x2;
    pq(o, a, b, c, &x1, &x2);
    return 0;
}

int task_yvalue(out_t *o, func_t *f, double x)
{
    if (!f->valid) return 1;
    sb0(); sa("Funktionswert bei x="); sn(x, 0); emit(o, L_HEAD);
    sb0(); sa("f("); sn(x, 0); sa(")="); sn(f->a, 0); sa("*"); sn(x, 1); sa("^2"); sn(f->b, 2); sa("*");
    sn(x, 1); sn(f->c, 2); emit(o, L_TEXT);
    double y = fval(f, x);
    sb0(); sa("f("); sn(x, 0); sa(")="); sn(y, 0); emit(o, L_RESULT);
    sb0(); sa("Punkt P("); sn(x, 0); sa("|"); sn(y, 0); sa(")"); emit(o, L_RESULT);
    return 0;
}

int task_xfory(out_t *o, func_t *f, double y)
{
    if (!f->valid) return 1;
    sb0(); sa("x-Werte zu y="); sn(y, 0); emit(o, L_HEAD);
    sb0(); spoly(f->a, f->b, f->c); sa("="); sn(y, 0); emit(o, L_FORMULA);
    put(o, L_INFO, "alles nach links:");
    double c = f->c - y;
    sb0(); spoly(f->a, f->b, c); sa("=0"); emit(o, L_FORMULA);
    double x1, x2;
    int nr = pq(o, f->a, f->b, c, &x1, &x2);
    if (nr == 0) { sb0(); sa("Der Wert y="); sn(y, 0); sa(" wird nie erreicht."); emit(o, L_RESULT); }
    return 0;
}

int task_table(out_t *o, func_t *f, double from, double to, double step)
{
    if (!f->valid) return 1;
    put(o, L_HEAD, "Wertetabelle");
    if (step <= 0 || to < from) { put(o, L_RESULT, "Ungueltige Eingabe."); return 1; }
    int cnt = 0;
    for (double x = from; x <= to + step / 1000 && cnt < 200; x += step, cnt++) {
        char t[48];
        sb0(); sa("x="); fmtnum(x, t, 0); sa(t);
        size_t l = strlen(SB);
        while (l < 11) { SB[l++] = ' '; SB[l] = 0; }
        sa("f(x)="); sn(fval(f, x), 0);
        emit(o, L_TEXT);
    }
    if (cnt >= 200) put(o, L_INFO, "(nach 200 Zeilen abgebrochen)");
    return 0;
}
