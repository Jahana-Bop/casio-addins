/* PARABEL - Aufgaben-Generator. Reines C99, nur <string.h>.
 * Alle Aufgaben werden "rueckwaerts" gebaut: erst schoene Loesungen waehlen
 * (ganze Zahlen, a aus einer festen Liste), dann die Funktion daraus berechnen. */
#include <string.h>
#include "mathcore.h"

int mq_trunc = 0;

const char *TOPIC_NAME[TP_COUNT] = {
    "Darstellungsarten", "Graph beschreiben", "Allgemein -> Scheitelform",
    "Scheitelform -> Allgemein", "Nullstellen", "Gerade und Parabel", "Funktion bestimmen",
};

/* ---------------- Zufall ---------------- */
static unsigned int R = 2463534242u;
void mq_seed(unsigned int s) { R = s ? s : 2463534242u; for (int i = 0; i < 4; i++) mq_rand(); }
unsigned int mq_rand(void) { R ^= R << 13; R ^= R >> 17; R ^= R << 5; return R; }
static int rnd(int lo, int hi) { return lo + (int)(mq_rand() % (unsigned int)(hi - lo + 1)); }
static int rnz(int lo, int hi) { int v; do v = rnd(lo, hi); while (v == 0); return v; }
static double dabs(double x) { return x < 0 ? -x : x; }

/* Streckfaktor a je nach Schwierigkeit */
static double pickA(int d)
{
    static const double A0[] = { 1, -1 };
    static const double A1[] = { 1, -1, 2, -2, 0.5, -0.5 };
    static const double A2[] = { 0.5, -0.5, 2, -2, 3, -3, 0.25, -0.25, 1.5, -1.5 };
    if (d == 0) return A0[rnd(0, 1)];
    if (d == 1) return A1[rnd(0, 5)];
    return A2[rnd(0, 9)];
}
/* Zahlenbereich je nach Schwierigkeit */
static int RG(int d) { return d == 0 ? 4 : (d == 1 ? 6 : 9); }

/* ---------------- Zahlen ---------------- */
void mq_fmt(double v, char *buf)
{
    double av = dabs(v);
    long long w = (long long)(av * 10000.0 + 0.5);
    long long ip = w / 10000, fp = w % 10000;
    char d[24];
    int k = 0, p = 0;
    if (v < 0 && w > 0) buf[p++] = '-';
    do { d[k++] = (char)('0' + ip % 10); ip /= 10; } while (ip > 0);
    while (k) buf[p++] = d[--k];
    if (fp) {
        char f[4];
        for (int i = 3; i >= 0; i--) { f[i] = (char)('0' + fp % 10); fp /= 10; }
        int n = 4;
        while (n > 0 && f[n - 1] == '0') n--;
        buf[p++] = '.';
        for (int i = 0; i < n; i++) buf[p++] = f[i];
    }
    buf[p] = 0;
}

int mq_parse(const char *s, double *v)
{
    int neg = 0, digits = 0, dot = 0;
    double r = 0, sc = 1;
    while (*s == ' ') s++;
    if (*s == '-') { neg = 1; s++; }
    else if (*s == '+') s++;
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9') { r = r * 10 + (*s - '0'); if (dot) sc *= 10; digits++; }
        else if (*s == '.' && !dot) dot = 1;
        else return 1;
    }
    if (!digits) return 1;
    *v = (neg ? -r : r) / sc;
    return 0;
}

static int near(double a, double b) { return dabs(a - b) <= 0.005 + 1e-9 * dabs(b); }

int mq_check(const question_t *q, const double *g)
{
    if (q->type != Q_NUM) return 0;
    if (q->unordered && q->nans == 2)
        return (near(g[0], q->ans[0]) && near(g[1], q->ans[1]))
            || (near(g[0], q->ans[1]) && near(g[1], q->ans[0]));
    for (int i = 0; i < q->nans; i++)
        if (!near(g[i], q->ans[i])) return 0;
    return 1;
}

/* ---------------- Text bauen ---------------- */
static char SB[128];
static void s0(void) { SB[0] = 0; }
static void sa(const char *s)
{
    size_t l = strlen(SB), m = strlen(s);
    if (l + m >= sizeof SB) m = sizeof SB - 1 - l;
    memcpy(SB + l, s, m);
    SB[l + m] = 0;
}
static void sn(double v) { char t[40]; mq_fmt(v, t); sa(t); }                       /* Zahl */
static void sp(double v) { char t[40]; mq_fmt(v, t); if (t[0] != '-') sa("+"); sa(t); } /* mit Vorzeichen */
static void sk(double v)                                                              /* negativ in Klammern */
{
    char t[40];
    mq_fmt(v, t);
    if (t[0] == '-') { sa("("); sa(t); sa(")"); } else sa(t);
}
static void cp(char *dst)
{
    size_t l = strlen(SB);
    if (l >= QL) { mq_trunc = 1; l = QL - 1; }
    memcpy(dst, SB, l);
    dst[l] = 0;
}
static void L(question_t *q) { if (q->nlines < 6) cp(q->line[q->nlines++]); else mq_trunc = 1; }
static void E(question_t *q) { if (q->nexpl < 10) cp(q->expl[q->nexpl++]); else mq_trunc = 1; }

/* ax^2+bx+c schoen: 0.5x^2-x+2 */
static void spoly(double a, double b, double c)
{
    int first = 1;
    double co[3] = { a, b, c };
    const char *pw[3] = { "x^2", "x", "" };
    for (int i = 0; i < 3; i++) {
        double v = co[i];
        if (v == 0) continue;
        if (i < 2 && (v == 1 || v == -1)) sa(v < 0 ? "-" : (first ? "" : "+"));
        else if (first) sn(v);
        else sp(v);
        sa(pw[i]);
        first = 0;
    }
    if (first) sa("0");
}
static void sfac(double a) { if (a == 1) return; if (a == -1) { sa("-"); return; } sn(a); }
static void sxk(double k) { sa("x"); if (k != 0) sp(-k); }
static void sfactor(double k) { if (k == 0) { sa("x"); return; } sa("("); sxk(k); sa(")"); }
static void sspf(double a, double xs, double ys)
{
    sfac(a);
    if (xs == 0) sa("x^2"); else { sa("("); sxk(xs); sa(")^2"); }
    if (ys != 0) sp(ys);
}
static void slff(double a, double x1, double x2) { sfac(a); sfactor(x1); sfactor(x2); }

/* ---------------- Antworten ---------------- */
static void num1(question_t *q, const char *l, double v)
{
    q->type = Q_NUM; q->nans = 1;
    strcpy(q->lab[0], l); q->ans[0] = v;
}
static void num2(question_t *q, const char *l1, double v1, const char *l2, double v2, int unord)
{
    q->type = Q_NUM; q->nans = 2; q->unordered = unord;
    strcpy(q->lab[0], l1); q->ans[0] = v1;
    strcpy(q->lab[1], l2); q->ans[1] = v2;
}
/* opt[correct] ist richtig; mit shuffle werden die Plaetze gemischt */
static void choices(question_t *q, const char **opt, int n, int correct, int shuffle)
{
    int idx[4] = { 0, 1, 2, 3 };
    q->type = Q_MC; q->nchoice = n;
    if (shuffle)
        for (int i = n - 1; i > 0; i--) { int j = rnd(0, i), t = idx[i]; idx[i] = idx[j]; idx[j] = t; }
    for (int i = 0; i < n; i++) {
        strncpy(q->choice[i], opt[idx[i]], QL - 1);
        q->choice[i][QL - 1] = 0;
        if (idx[i] == correct) q->correct = i;
    }
}
static void setf(question_t *q, double a, double b, double c) { q->fa = a; q->fb = b; q->fc = c; }

/* ---------------- Themen ---------------- */
static void g_darst(question_t *q, int d)
{
    int r = RG(d);
    double a = pickA(d);
    int x1 = rnd(-r, r), x2;
    int v = rnd(0, 1);
    do x2 = rnd(-r, r); while (x2 == x1 || (v == 1 && x1 + x2 == 0));
    setf(q, a, -a * (x1 + x2), a * x1 * x2);
    if (v == 0) {
        s0(); sa("f(x)="); slff(a, x1, x2); L(q);
        s0(); sa("Gib die Nullstellen an."); L(q);
        num2(q, "x1", x1, "x2", x2, 1);
        s0(); sa("Linearfaktorform: a(x-x1)(x-x2)"); E(q);
        s0(); sa("Die Nullstellen kann man ablesen,"); E(q);
        s0(); sa("Vorzeichen in der Klammer umdrehen:"); E(q);
        s0(); sa("x1="); sn(x1); sa("   x2="); sn(x2); E(q);
    } else {
        int f = rnd(0, 2);
        double xs = (x1 + x2) / 2.0, ys = a * (xs - x1) * (xs - x2);
        s0(); sa("f(x)=");
        if (f == 0) spoly(q->fa, q->fb, q->fc);
        else if (f == 1) sspf(a, xs, ys);
        else slff(a, x1, x2);
        L(q);
        s0(); sa("In welcher Form ist f angegeben?"); L(q);
        const char *o[3] = { "Allgemeine Form", "Scheitelpunktform", "Linearfaktorform" };
        choices(q, o, 3, f, 0);
        if (f == 0) {
            s0(); sa("ax^2+bx+c = allgemeine Form"); E(q);
            s0(); sa("a="); sn(a); sa("  b="); sn(q->fb); sa("  c="); sn(q->fc); E(q);
        } else if (f == 1) {
            s0(); sa("a(x-xs)^2+ys = Scheitelpunktform"); E(q);
            s0(); sa("Scheitel S("); sn(xs); sa("|"); sn(ys); sa(")"); E(q);
        } else {
            s0(); sa("a(x-x1)(x-x2) = Linearfaktorform"); E(q);
            s0(); sa("Nullstellen x1="); sn(x1); sa(" und x2="); sn(x2); E(q);
        }
    }
}

static void g_graph(question_t *q, int d)
{
    int v = rnd(0, 2);
    double a = pickA(d);
    if (v == 0) {
        if (dabs(a) < 0.5) a = a < 0 ? -0.5 : 0.5;   /* gut ablesbar */
        int xs = rnd(-5, 5), ys = rnd(-4, 4);
        setf(q, a, -2 * a * xs, a * xs * xs + ys);
        q->graph = 1;
        s0(); sa("Lies den Scheitelpunkt S(xs|ys) ab."); L(q);
        num2(q, "xs", xs, "ys", ys, 0);
        s0(); sa("Der Scheitel ist der "); sa(a > 0 ? "tiefste" : "hoechste"); sa(" Punkt."); E(q);
        s0(); sa("S("); sn(xs); sa("|"); sn(ys); sa(")"); E(q);
        s0(); sa("f(x)="); sspf(a, xs, ys); E(q);
    } else if (v == 1) {
        static const char *ALL[6] = { "nach oben, gestreckt", "nach oben, gestaucht", "nach oben, wie Normalparabel",
                                      "nach unten, gestreckt", "nach unten, gestaucht", "nach unten, wie Normalparabel" };
        int r = RG(d), xs = rnd(-r, r), ys = rnd(-r, r);
        int form = dabs(a) > 1 ? 0 : (dabs(a) < 1 ? 1 : 2);
        int c = (a > 0 ? 0 : 3) + form;
        const char *o[4];
        int n = 1;
        setf(q, a, -2 * a * xs, a * xs * xs + ys);
        s0(); sa("f(x)="); sspf(a, xs, ys); L(q);
        s0(); sa("Wie ist die Parabel geoeffnet und geformt?"); L(q);
        o[0] = ALL[c];
        while (n < 4) {
            int k = rnd(0, 5), dup = (k == c);
            for (int i = 1; i < n; i++) if (o[i] == ALL[k]) dup = 1;
            if (!dup) o[n++] = ALL[k];
        }
        choices(q, o, 4, 0, 1);
        s0(); sa("a="); sn(a); sa(a > 0 ? ": a>0 -> nach oben geoeffnet" : ": a<0 -> nach unten geoeffnet"); E(q);
        s0(); sa(form == 0 ? "|a|>1 -> gestreckt" : (form == 1 ? "|a|<1 -> gestaucht" : "|a|=1 -> wie Normalparabel")); E(q);
    } else {
        int r = RG(d), xs = rnz(-r, r), ys = rnz(-r, r);
        char o4[4][QL];
        const char *o[4];
        setf(q, a, -2 * a * xs, a * xs * xs + ys);
        s0(); sa("f(x)="); sspf(a, xs, ys); L(q);
        s0(); sa("Wie ist die Parabel aus (0|0) verschoben?"); L(q);
        for (int i = 0; i < 4; i++) {
            int sx = (i & 1) ? -xs : xs, sy = (i & 2) ? -ys : ys;
            s0(); sa("um "); sn(sx < 0 ? -sx : sx); sa(sx > 0 ? " nach rechts, " : " nach links, ");
            sn(sy < 0 ? -sy : sy); sa(sy > 0 ? " nach oben" : " nach unten");
            cp(o4[i]);
            o[i] = o4[i];
        }
        choices(q, o, 4, 0, 1);
        s0(); sa("f(x)=a(x-xs)^2+ys hat S(xs|ys)"); E(q);
        s0(); sa("Hier: S("); sn(xs); sa("|"); sn(ys); sa(")"); E(q);
        s0(); sa("xs>0: nach rechts, xs<0: nach links"); E(q);
        s0(); sa("ys>0: nach oben, ys<0: nach unten"); E(q);
    }
}

static void g_a2s(question_t *q, int d)
{
    int r = RG(d), xs = rnz(-r, r), ys = rnd(-r, r);
    double a = pickA(d), b = -2 * a * xs, c = a * xs * xs + ys;
    setf(q, a, b, c);
    s0(); sa("f(x)="); spoly(a, b, c); L(q);
    s0(); sa("Bestimme den Scheitelpunkt S(xs|ys)."); L(q);
    num2(q, "xs", xs, "ys", ys, 0);
    s0(); sa("xs=-b/(2a)=-"); sk(b); sa("/(2*"); sk(a); sa(")"); E(q);
    s0(); sa("   ="); sn(xs); E(q);
    s0(); sa("ys=f(xs)="); sn(a); sa("*"); sk(xs); sa("^2"); sp(b); sa("*"); sk(xs); if (c != 0) sp(c); E(q);
    s0(); sa("   ="); sn(ys); E(q);
    s0(); sa("Scheitelpunktform:"); E(q);
    s0(); sa("f(x)="); sspf(a, xs, ys); E(q);
}

static void g_s2a(question_t *q, int d)
{
    int r = RG(d), xs = rnz(-r, r), ys = rnd(-r, r);
    double a = pickA(d), b = -2 * a * xs, c = a * xs * xs + ys;
    setf(q, a, b, c);
    s0(); sa("f(x)="); sspf(a, xs, ys); L(q);
    s0(); sa("Wandle in f(x)=ax^2+bx+c um."); L(q);
    s0(); sa("Gib b und c an."); L(q);
    num2(q, "b", b, "c", c, 0);
    s0(); sa("1. binomische Formel anwenden:"); E(q);
    s0(); sa("f(x)="); sfac(a); sa("(x^2"); sp(-2.0 * xs); sa("x"); sp((double)xs * xs); sa(")"); if (ys) sp(ys); E(q);
    s0(); sa("2. Klammer aufloesen:"); E(q);
    s0(); sa("f(x)="); spoly(a, b, a * xs * xs); if (ys) sp(ys); E(q);
    s0(); sa("3. zusammenfassen:"); E(q);
    s0(); sa("f(x)="); spoly(a, b, c); E(q);
    s0(); sa("b="); sn(b); sa("   c="); sn(c); E(q);
}

static void g_null(question_t *q, int d)
{
    int r = RG(d), v = rnd(0, 3);
    double a = pickA(d);
    if (v == 0) {                                   /* 1. Fall: pq-Formel */
        if (d == 0) a = 1;
        int x1 = rnz(-r, r), x2;
        do x2 = rnz(-r, r); while (x2 == x1);
        double b = -a * (x1 + x2), c = a * x1 * x2;
        double p = b / a, qq = c / a, D = p * p / 4 - qq;
        int lo = x1 < x2 ? x1 : x2, hi = x1 < x2 ? x2 : x1;
        setf(q, a, b, c);
        s0(); sa("f(x)="); spoly(a, b, c); L(q);
        s0(); sa("Berechne die Nullstellen."); L(q);
        num2(q, "x1", x1, "x2", x2, 1);
        s0(); sa("1. Fall (b,c nicht 0): pq-Formel"); E(q);
        if (a != 1) { s0(); sa("f(x)=0, durch a teilen:"); E(q); }
        s0(); spoly(1, p, qq); sa("=0  -> p="); sn(p); sa(", q="); sn(qq); E(q);
        s0(); sa("x=-p/2 +- sqrt((p/2)^2-q)"); E(q);
        s0(); sa("x="); sn(-p / 2); sa(" +- sqrt("); sn(D); sa(")"); E(q);
        s0(); sa("x="); sn(-p / 2); sa(" +- "); sn((hi - lo) / 2.0); E(q);
        s0(); sa("x1="); sn(lo); sa("   x2="); sn(hi); E(q);
    } else if (v == 1) {                            /* 2. Fall: ausklammern */
        int k = rnz(-r, r);
        double b = -a * k;
        setf(q, a, b, 0);
        s0(); sa("f(x)="); spoly(a, b, 0); L(q);
        s0(); sa("Berechne die Nullstellen."); L(q);
        num2(q, "x1", 0, "x2", k, 1);
        s0(); sa("2. Fall (c=0): x ausklammern"); E(q);
        s0(); sa("x("); spoly(0, a, b); sa(")=0"); E(q);
        s0(); sa("Satz vom Nullprodukt:"); E(q);
        s0(); sa("x1=0"); E(q);
        s0(); spoly(0, a, b); sa("=0  -> x2="); sn(k); E(q);
    } else if (v == 2) {                            /* 3. Fall: Wurzelziehen */
        int k = rnd(1, r);
        double c = -a * k * k;
        setf(q, a, 0, c);
        s0(); sa("f(x)="); spoly(a, 0, c); L(q);
        s0(); sa("Berechne die Nullstellen."); L(q);
        num2(q, "x1", -k, "x2", k, 1);
        s0(); sa("3. Fall (b=0): Wurzelziehen"); E(q);
        s0(); spoly(a, 0, c); sa("=0"); E(q);
        s0(); sa("x^2="); sn((double)k * k); sa("  -> x=+-sqrt("); sn((double)k * k); sa(")"); E(q);
        s0(); sa("x1="); sn(-k); sa("   x2="); sn(k); E(q);
    } else {                                        /* Anzahl der Nullstellen */
        int xs = rnd(-r, r), kind = rnd(0, 2), sg = a > 0 ? 1 : -1, ys;
        if (kind == 0) ys = sg * rnd(1, r);
        else if (kind == 1) ys = 0;
        else ys = -sg * rnd(1, r);
        double b = -2 * a * xs, c = a * xs * xs + ys;
        double p = b / a, qq = c / a, D = p * p / 4 - qq;
        setf(q, a, b, c);
        s0(); sa("f(x)="); spoly(a, b, c); L(q);
        s0(); sa("Wie viele Nullstellen hat f?"); L(q);
        const char *o[3] = { "keine Nullstelle", "genau eine Nullstelle", "zwei Nullstellen" };
        choices(q, o, 3, kind, 0);
        if (a != 1) { s0(); sa("durch a teilen: "); spoly(1, p, qq); sa("=0"); E(q); }
        s0(); sa("p="); sn(p); sa("   q="); sn(qq); E(q);
        s0(); sa("D=(p/2)^2-q="); sn(D); E(q);
        s0(); sa("D<0: keine, D=0: eine, D>0: zwei"); E(q);
    }
}

static void g_lage(question_t *q, int d)
{
    int r = RG(d) > 6 ? 6 : RG(d);
    double a = pickA(d);
    int x0 = rnd(-3, 3), y0 = rnd(-3, 3);
    double b = -2 * a * x0, c = a * x0 * x0 + y0, m, n;
    int v = rnd(0, 1), kind = v == 1 ? 0 : rnd(0, 2), x1 = 0, x2 = 0;
    if (kind == 0) {            /* Sekante: f-g = a(x-x1)(x-x2) */
        x1 = rnd(-r, r);
        do x2 = rnd(-r, r); while (x2 == x1);
        m = b + a * (x1 + x2); n = c - a * x1 * x2;
    } else if (kind == 1) {     /* Tangente: f-g = a(x-x1)^2 */
        x1 = x2 = rnd(-r, r);
        m = b + 2 * a * x1; n = c - a * x1 * x1;
    } else {                    /* Passante: f-g = a((x-h)^2+k), k>0 */
        int h = rnd(-r, r), k = rnd(1, 3);
        m = b + 2 * a * h; n = c - a * h * h - a * k;
    }
    setf(q, a, b, c);
    q->hasline = 1; q->gm = m; q->gn = n;
    s0(); sa("f(x)="); spoly(a, b, c); L(q);
    s0(); sa("g(x)="); spoly(0, m, n); L(q);
    if (v == 0) {
        if (d == 0) q->graph = 1;
        s0(); sa("Wie liegt die Gerade g zur Parabel f?"); L(q);
        const char *o[3] = { "Sekante (2 Schnittpunkte)", "Tangente (1 Beruehrpunkt)", "Passante (kein gem. Punkt)" };
        choices(q, o, 3, kind, 0);
    } else {
        s0(); sa("Berechne die x-Werte der Schnittpunkte."); L(q);
        num2(q, "x1", x1, "x2", x2, 1);
    }
    double e = b - m, f = c - n, p = e / a, qq = f / a, D = p * p / 4 - qq;
    s0(); sa("f(x)=g(x), alles nach links:"); E(q);
    s0(); spoly(a, e, f); sa("=0"); E(q);
    if (a != 1) { s0(); sa("durch a: "); spoly(1, p, qq); sa("=0"); E(q); }
    s0(); sa("D=(p/2)^2-q="); sn(D); E(q);
    if (kind == 0) {
        s0(); sa("D>0: Sekante"); E(q);
        s0(); sa("x1="); sn(x1 < x2 ? x1 : x2); sa("   x2="); sn(x1 < x2 ? x2 : x1); E(q);
    } else if (kind == 1) {
        s0(); sa("D=0: Tangente, Beruehrpunkt bei x="); sn(x1); E(q);
    } else {
        s0(); sa("D<0: Passante, kein gemeinsamer Punkt"); E(q);
    }
}

static void g_best(question_t *q, int d)
{
    int r = RG(d);
    double a = pickA(d);
    if (rnd(0, 1) == 0) {       /* Scheitel + Punkt */
        int xs = rnd(-r, r), ys = rnd(-r, r), k = rnz(-3, 3), px = xs + k;
        double py = a * k * k + ys;
        setf(q, a, -2 * a * xs, a * xs * xs + ys);
        s0(); sa("Scheitel S("); sn(xs); sa("|"); sn(ys); sa("), Punkt P("); sn(px); sa("|"); sn(py); sa(")"); L(q);
        s0(); sa("Bestimme a in f(x)=a(x-xs)^2+ys."); L(q);
        num1(q, "a", a);
        s0(); sa("Ansatz: f(x)=a"); if (xs == 0) sa("x^2"); else { sa("("); sxk(xs); sa(")^2"); } if (ys) sp(ys); E(q);
        s0(); sa("P einsetzen: "); sn(py); sa("=a*("); sn(px); sp(-xs); sa(")^2"); if (ys) sp(ys); E(q);
        s0(); sn(py); sa("=a*"); sn((double)k * k); if (ys) sp(ys); E(q);
        s0(); sa("a=("); sn(py); sp(-ys); sa(")/"); sn((double)k * k); sa("="); sn(a); E(q);
    } else {                    /* Nullstellen + Punkt */
        int x1 = rnd(-r, r), x2, px;
        do x2 = rnd(-r, r); while (x2 == x1);
        do px = rnd(-r, r); while (px == x1 || px == x2);
        double pr = (double)(px - x1) * (px - x2), py = a * pr;
        setf(q, a, -a * (x1 + x2), a * x1 * x2);
        s0(); sa("Nullstellen "); sn(x1); sa(" und "); sn(x2); sa(", Punkt P("); sn(px); sa("|"); sn(py); sa(")"); L(q);
        s0(); sa("Bestimme a in f(x)=a(x-x1)(x-x2)."); L(q);
        num1(q, "a", a);
        s0(); sa("Ansatz: f(x)=a"); sfactor(x1); sfactor(x2); E(q);
        s0(); sa("P einsetzen: "); sn(py); sa("=a("); sn(px); sp(-x1); sa(")("); sn(px); sp(-x2); sa(")"); E(q);
        s0(); sn(py); sa("=a*"); sk(pr); E(q);
        s0(); sa("a="); sn(py); sa("/"); sk(pr); sa("="); sn(a); E(q);
    }
}

void mq_make(question_t *q, int topic, int diff)
{
    if (diff < 0) diff = 0;
    if (diff > 2) diff = 2;
    memset(q, 0, sizeof *q);
    q->topic = topic;
    switch (topic) {
    case TP_DARST: g_darst(q, diff); break;
    case TP_GRAPH: g_graph(q, diff); break;
    case TP_A2S:   g_a2s(q, diff); break;
    case TP_S2A:   g_s2a(q, diff); break;
    case TP_NULL:  g_null(q, diff); break;
    case TP_LAGE:  g_lage(q, diff); break;
    default:       q->topic = TP_BEST; g_best(q, diff); break;
    }
}

/* Lernmodus (Lektionen Schritt fuer Schritt) */
#include "lessons.inc"
