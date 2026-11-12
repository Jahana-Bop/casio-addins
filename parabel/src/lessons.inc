/* =====================================================================
 * Lernmodus: Lektionen Schritt fuer Schritt, nach den Beispielen im Buch
 * (Kapitel 2.2, S. 83-102). Wird am Ende von mathcore.c eingebunden und
 * nutzt dessen Text-Helfer (s0, sa, sn, sp, sk, spoly, sspf ...).
 * Jede Lektion wird aus Zahlen-Parametern gebaut, damit Buchbeispiel,
 * Zufallsaufgabe und eigene Aufgabe gleich funktionieren.
 * ===================================================================== */
const char *LESSON_NAME[NLESSON] = {
    "Scheitelform -> allg. Form", "Allg. Form -> Scheitelform", "Nullstellen: Wurzelziehen",
    "Nullstellen: Ausklammern", "Nullstellen: pq-Formel", "Schnittpunkte Parabel/Gerade",
    "Funktion aus Scheitel + Punkt", "Funktion aus 3 Punkten",
};
const char *LESSON_PAGE[NLESSON] = { "S.87", "S.88", "S.91", "S.91", "S.92", "S.95", "S.97", "S.97" };
const int LESSON_NPAR[NLESSON] = { 3, 3, 2, 2, 3, 5, 4, 6 };
const char *LESSON_PAR[NLESSON][6] = {
    { "a", "xs", "ys" }, { "a", "b", "c" }, { "a", "c" }, { "a", "b" }, { "a", "b", "c" },
    { "a", "b", "c", "m", "n" }, { "xs", "ys", "Px", "Py" }, { "Ax", "Ay", "Bx", "By", "Cx", "Cy" },
};
const int LESSON_HASBOOK[NLESSON] = { 1, 1, 1, 1, 1, 1, 1, 1 };

static double msqrt(double x)
{
    if (x <= 0) return 0;
    double g = x > 1 ? x : 1;
    for (int i = 0; i < 100; i++) {
        double n = 0.5 * (g + x / g);
        if (dabs(n - g) <= 1e-15 * n) return n;
        g = n;
    }
    return g;
}
static int sgn0(double v) { return v > 1e-9 ? 1 : (v < -1e-9 ? -1 : 0); }

static lesson_t *CL;
static lstep_t *CS;
static void Lt(void) { if (CL->ntask < 3) cp(CL->task[CL->ntask++]); else mq_trunc = 1; }
static void Lr(const char *s) { s0(); sa(s); if (CL->nrule < 8) cp(CL->rule[CL->nrule++]); else mq_trunc = 1; }
static void Lw(void) { if (CL->nstart < 3) cp(CL->start[CL->nstart++]); else mq_trunc = 1; }
static void Si(void) { if (CS->ninstr < 3) cp(CS->instr[CS->ninstr++]); else mq_trunc = 1; }
static void Sh(void) { if (CS->nhint < 2) cp(CS->hint[CS->nhint++]); else mq_trunc = 1; }
static void Sd(void) { if (CS->ndone < 2) cp(CS->done[CS->ndone++]); else mq_trunc = 1; }
static void sdig(int d) { char t[2]; t[0] = (char)('0' + d); t[1] = 0; sa(t); }

static void nstep(void)
{
    if (CL->nsteps >= LMAXSTEP) { mq_trunc = 1; CS = &CL->st[LMAXSTEP - 1]; }
    else CS = &CL->st[CL->nsteps++];
    memset(CS, 0, sizeof *CS);
    CS->type = Q_NUM;
}
static void sans(int n, const char *l0, double v0, const char *l1, double v1, const char *l2, double v2, int unord)
{
    CS->type = Q_NUM; CS->nans = n; CS->unordered = unord;
    strncpy(CS->lab[0], l0, 11); CS->ans[0] = v0;
    if (n > 1) { strncpy(CS->lab[1], l1, 11); CS->ans[1] = v1; }
    if (n > 2) { strncpy(CS->lab[2], l2, 11); CS->ans[2] = v2; }
}
static void smc(const char *o0, const char *o1, const char *o2, int correct)
{
    CS->type = Q_MC; CS->nchoice = 3; CS->correct = correct;
    strncpy(CS->choice[0], o0, QL - 1);
    strncpy(CS->choice[1], o1, QL - 1);
    strncpy(CS->choice[2], o2, QL - 1);
}

static int lnear(double x, double y) { return dabs(x - y) <= 0.02 + 1e-6 * dabs(y); }

int ml_check(const lstep_t *s, const double *g)
{
    if (s->type != Q_NUM) return 0;
    if (s->unordered && s->nans == 2)
        return (lnear(g[0], s->ans[0]) && lnear(g[1], s->ans[1])) || (lnear(g[0], s->ans[1]) && lnear(g[1], s->ans[0]));
    for (int i = 0; i < s->nans; i++) if (!lnear(g[i], s->ans[i])) return 0;
    return 1;
}

/* gemeinsamer Teil: Normalform, -p/2, Diskriminante (3 Schritte ab Nummer first) */
static void pq_steps(double a, double b, double c, int first, double *ph, double *pD)
{
    double p = b / a, q = c / a, h = -p / 2, D = p * p / 4 - q;
    if (sgn0(D) == 0) D = 0;
    if (sgn0(p) == 0) p = 0;
    if (sgn0(h) == 0) h = 0;

    nstep();
    s0(); sdig(first);
    if (a != 1) { sa(". Durch a="); sn(a); sa(" teilen (Normalform):"); }
    else sa(". p und q ablesen (a ist schon 1):");
    Si();
    s0(); sa("x^2 + px + q = 0      p=?   q=?"); Si();
    sans(2, "p", p, "q", q, "", 0, 0);
    s0(); sa("p = b/a = "); sn(b); sa("/"); sk(a); Sh();
    s0(); sa("q = c/a = "); sn(c); sa("/"); sk(a); Sh();
    s0(); spoly(1, p, q); sa("=0   (p="); sn(p); sa(", q="); sn(q); sa(")"); Sd();

    nstep();
    s0(); sdig(first + 1); sa(". -p/2 berechnen:"); Si();
    sans(1, "-p/2", h, "", 0, "", 0, 0);
    s0(); sa("-p/2 = -("); sn(p); sa(")/2"); Sh();
    s0(); sa("-p/2 = "); sn(h); Sd();

    nstep();
    s0(); sdig(first + 2); sa(". Diskriminante D = (p/2)^2 - q:"); Si();
    sans(1, "D", D, "", 0, "", 0, 0);
    s0(); sa("(p/2)^2 = "); sk(p / 2); sa("^2 = "); sn(p * p / 4); Sh();
    s0(); sa("D = "); sn(p * p / 4); sa(" - "); sk(q); Sh();
    s0(); sa("D = "); sn(p * p / 4); sa("-"); sk(q); sa(" = "); sn(D); Sd();
    *ph = h;
    *pD = D;
}

/* L0: Scheitelpunktform -> allgemeine Form (Buch S.87, Beispiel 8) */
static void l_s2a(double a, double xs, double ys)
{
    double b = -2 * a * xs, c = a * xs * xs + ys;
    CL->fa = a; CL->fb = b; CL->fc = c;
    s0(); sa("f(x)="); sspf(a, xs, ys); Lt();
    s0(); sa("Forme in die allgemeine Form um."); Lt();
    Lr("Scheitelpunktform -> allgemeine Form:");
    Lr("1. binomische Formel anwenden");
    Lr("   (x-d)^2 = x^2 - 2dx + d^2");
    Lr("   (x+d)^2 = x^2 + 2dx + d^2");
    Lr("2. Klammer mit a ausmultiplizieren");
    Lr("3. Zahlen zusammenfassen");
    Lr("y-Achsenabschnitt: Sy(0|c)");
    Lr("(Buch S.87, Beispiel 8)");
    s0(); sa("f(x)="); sspf(a, xs, ys); Lw();

    nstep();
    s0(); sa("1. Binomische Formel anwenden:"); Si();
    s0(); sa("("); sxk(xs); sa(")^2 = x^2 + [?]x + [?]"); Si();
    sans(2, "vor x", -2 * xs, "Zahl", xs * xs, "", 0, 0);
    s0(); sa("(x-d)^2 = x^2-2dx+d^2  mit d="); sn(xs); Sh();
    s0(); sa("vor x: -2*d     Zahl: d^2 (immer positiv)"); Sh();
    s0(); sa("="); sfac(a); sa("("); spoly(1, -2 * xs, xs * xs); sa(")"); if (ys) sp(ys); Sd();

    nstep();
    s0(); sa("2. Klammer mal a="); sn(a); sa(" rechnen:"); Si();
    s0(); sa("[?]x^2 + [?]x + [?]"); if (ys) sp(ys); Si();
    sans(3, "x^2", a, "x", -2 * a * xs, "Zahl", a * xs * xs, 0);
    s0(); sa("Jeden Summanden in der Klammer mal "); sn(a); Sh();
    s0(); sa("z.B. "); sn(a); sa("*"); sk(-2 * xs); sa(" = "); sn(-2 * a * xs); Sh();
    s0(); sa("="); spoly(a, -2 * a * xs, a * xs * xs); if (ys) sp(ys); Sd();

    nstep();
    s0(); sa("3. Zahlen zusammenfassen:"); Si();
    s0(); sn(a * xs * xs); sp(ys); sa(" = ?"); Si();
    sans(1, "c", c, "", 0, "", 0, 0);
    s0(); sa("Einfach die beiden Zahlen verrechnen."); Sh();
    s0(); sa("f(x)="); spoly(a, b, c); Sd();

    nstep();
    s0(); sa("4. y-Achsenabschnitt Sy(0|?) ablesen:"); Si();
    sans(1, "y", c, "", 0, "", 0, 0);
    s0(); sa("In der allgemeinen Form ist das die Zahl c."); Sh();
    s0(); sa("Sy(0|"); sn(c); sa(")"); Sd();
}

/* L1: allgemeine Form -> Scheitelpunktform, quadratische Ergaenzung (Buch S.88/89, Beispiel 9) */
static void l_a2s(double a, double b, double c)
{
    double p = b / a, d = p / 2, d2 = d * d, ys = c - a * d2, xs = -d;
    if (sgn0(ys) == 0) ys = 0;
    if (sgn0(xs) == 0) xs = 0;
    CL->fa = a; CL->fb = b; CL->fc = c;
    s0(); sa("f(x)="); spoly(a, b, c); Lt();
    s0(); sa("Forme in die Scheitelpunktform um."); Lt();
    Lr("Quadratische Ergaenzung:");
    Lr("1. a aus den beiden x-Termen ausklammern");
    Lr("2. Zahl vor x halbieren (d) und quadrieren");
    Lr("3. In der Klammer +d^2 -d^2 ergaenzen");
    Lr("4. -d^2 aus der Klammer holen (mal a)");
    Lr("5. binomische Formel rueckwaerts:");
    Lr("   x^2+2dx+d^2 = (x+d)^2");
    Lr("(Buch S.88/89, Beispiel 9)");
    s0(); sa("f(x)="); spoly(a, b, c); Lw();

    nstep();
    s0(); sa("1. a="); sn(a); sa(" aus den x-Termen ausklammern:"); Si();
    s0(); sa("f(x)="); sfac(a); sa("(x^2 + [?]x)"); if (c) sp(c); Si();
    sans(1, "vor x", p, "", 0, "", 0, 0);
    s0(); sa("b durch a teilen: "); sn(b); sa("/"); sk(a); Sh();
    s0(); sa("Die Zahl c bleibt draussen stehen."); Sh();
    s0(); sa("f(x)="); sfac(a); sa("("); spoly(1, p, 0); sa(")"); if (c) sp(c); Sd();

    nstep();
    s0(); sa("2. Zahl vor x halbieren (d), dann quadrieren:"); Si();
    sans(2, "d", d, "d^2", d2, "", 0, 0);
    s0(); sa("d = "); sn(p); sa("/2"); Sh();
    s0(); sa("d^2 = d*d ist immer positiv."); Sh();
    s0(); sa("f(x)="); sfac(a); sa("("); spoly(1, p, 0); sa("+"); sn(d2); sa("-"); sn(d2); sa(")"); if (c) sp(c); Sd();

    nstep();
    s0(); sa("3. -d^2 aus der Klammer holen (mal a):"); Si();
    s0(); sa("neue Zahl hinten = a*(-d^2) + c = ?"); Si();
    sans(1, "Zahl", ys, "", 0, "", 0, 0);
    s0(); sa("Rechne "); sk(a); sa("*(-"); sn(d2); sa(")"); if (c) sp(c); Sh();
    s0(); sa("In der Klammer bleibt x^2"); sp(p); sa("x+"); sn(d2); Sh();
    s0(); sa("f(x)="); sfac(a); sa("("); spoly(1, p, d2); sa(")"); if (ys) sp(ys); Sd();

    nstep();
    s0(); sa("4. Binomische Formel rueckwaerts:"); Si();
    s0(); spoly(1, p, d2); sa(" = (x - [?])^2"); Si();
    sans(1, "xs", xs, "", 0, "", 0, 0);
    s0(); sa("Das ist (x"); sp(d); sa(")^2"); Sh();
    s0(); sa("Vorsicht: (x+3)^2 = (x-(-3))^2, also -3"); Sh();
    s0(); sa("f(x)="); sspf(a, xs, ys); Sd();

    nstep();
    s0(); sa("5. Scheitelpunkt ablesen: S(xs|ys)"); Si();
    sans(2, "xs", xs, "ys", ys, "", 0, 0);
    s0(); sa("f(x)=a(x-xs)^2+ys"); Sh();
    s0(); sa("S("); sn(xs); sa("|"); sn(ys); sa(")"); Sd();
}

/* L2: Nullstellen durch Wurzelziehen (Buch S.91, Beispiel 11) */
static void l_root(double a, double c)
{
    double w = -c / a;
    if (sgn0(w) == 0) w = 0;
    CL->fa = a; CL->fb = 0; CL->fc = c;
    s0(); sa("f(x)="); spoly(a, 0, c); Lt();
    s0(); sa("Berechne die Nullstellen."); Lt();
    Lr("Fall 1: f(x)=ax^2+c (kein x-Term)");
    Lr("f(x)=0 setzen");
    Lr("nach x^2 umstellen: x^2 = -c/a");
    Lr("Wurzel ziehen: x = +- sqrt(-c/a)");
    Lr("x^2 negativ: keine Nullstelle");
    Lr("(Buch S.91, Beispiel 11)");
    s0(); sa("f(x)=0:"); Lw();
    s0(); spoly(a, 0, c); sa("=0"); Lw();

    nstep();
    s0(); sa("1. Nach x^2 umstellen:   x^2 = ?"); Si();
    sans(1, "x^2", w, "", 0, "", 0, 0);
    s0(); sa("Erst "); sk(c); sa(" auf die andere Seite bringen,"); Sh();
    s0(); sa("dann durch a="); sn(a); sa(" teilen."); Sh();
    s0(); sa("x^2 = "); sn(w); Sd();

    nstep();
    s0(); sa("2. Wie viele Loesungen hat x^2="); sn(w); sa(" ?"); Si();
    smc("keine (x^2 waere negativ)", "eine (x^2 = 0)", "zwei (+ und - Wurzel)", sgn0(w) < 0 ? 0 : (sgn0(w) == 0 ? 1 : 2));
    s0(); sa("Ein Quadrat ist nie negativ."); Sh();
    s0(); sa(sgn0(w) < 0 ? "keine Loesung -> keine Nullstelle" : (sgn0(w) == 0 ? "x=0 -> N(0|0)" : "zwei Loesungen")); Sd();

    if (sgn0(w) > 0) {
        double r = msqrt(w);
        nstep();
        s0(); sa("3. Wurzel ziehen: x = +- sqrt("); sn(w); sa(")"); Si();
        sans(2, "x1", -r, "x2", r, "", 0, 1);
        s0(); sa("sqrt("); sn(w); sa(") = "); sn(r); Sh();
        s0(); sa("Eine Loesung ist negativ, eine positiv."); Sh();
        s0(); sa("x1="); sn(-r); sa("   x2="); sn(r); Sd();
        s0(); sa("N1("); sn(-r); sa("|0)  N2("); sn(r); sa("|0)"); Sd();
        CL->nroot = 2; CL->root[0] = -r; CL->root[1] = r;
    } else if (sgn0(w) == 0) {
        CL->nroot = 1; CL->root[0] = 0;
    }
}

/* L3: Nullstellen durch Ausklammern, Satz vom Nullprodukt (Buch S.91, Beispiel 12) */
static void l_factor(double a, double b)
{
    double x2 = -b / a;
    CL->fa = a; CL->fb = b; CL->fc = 0;
    s0(); sa("f(x)="); spoly(a, b, 0); Lt();
    s0(); sa("Berechne die Nullstellen."); Lt();
    Lr("Fall 2: f(x)=ax^2+bx (keine Zahl c)");
    Lr("x ausklammern: x(ax+b) = 0");
    Lr("Satz vom Nullprodukt:");
    Lr("Ein Produkt ist 0, wenn ein Faktor 0 ist.");
    Lr("x1 = 0   und   ax+b=0 -> x2 = -b/a");
    Lr("(Buch S.91, Beispiel 12)");
    s0(); sa("f(x)=0:"); Lw();
    s0(); spoly(a, b, 0); sa("=0"); Lw();

    nstep();
    s0(); sa("1. x ausklammern:"); Si();
    s0(); sa("x * ( [?]x + [?] ) = 0"); Si();
    sans(2, "vor x", a, "Zahl", b, "", 0, 0);
    s0(); sa("Jeden Summanden durch x teilen."); Sh();
    s0(); sa("Beispiel: 3x^2-6x = x(3x-6)"); Sh();
    s0(); sa("x("); spoly(0, a, b); sa(")=0"); Sd();

    nstep();
    s0(); sa("2. Satz vom Nullprodukt: x1=0, und"); Si();
    s0(); spoly(0, a, b); sa("=0   ->   x2 = ?"); Si();
    sans(1, "x2", x2, "", 0, "", 0, 0);
    s0(); sa("Ein Produkt ist 0, wenn ein Faktor 0 ist."); Sh();
    s0(); sk(b); sa(" rueberbringen, dann durch "); sk(a); sa(" teilen"); Sh();
    s0(); sa("x1=0   x2="); sn(x2); Sd();
    s0(); sa("N1(0|0)  N2("); sn(x2); sa("|0)"); Sd();
    CL->nroot = 2; CL->root[0] = 0; CL->root[1] = x2;
}

/* L4: Nullstellen mit der pq-Formel (Buch S.92/93, Beispiele 13, 14) */
static void l_pq(double a, double b, double c)
{
    double h, D;
    CL->fa = a; CL->fb = b; CL->fc = c;
    s0(); sa("f(x)="); spoly(a, b, c); Lt();
    s0(); sa("Berechne die Nullstellen (pq-Formel)."); Lt();
    Lr("Fall 3: ax^2+bx+c=0");
    Lr("1. durch a teilen: x^2+px+q=0 (Normalform)");
    Lr("2. x = -p/2 +- sqrt(D)");
    Lr("   mit D = (p/2)^2 - q");
    Lr("D>0: zwei Nullstellen");
    Lr("D=0: eine (doppelte) Nullstelle");
    Lr("D<0: keine Nullstelle");
    Lr("(Buch S.92/93, Beispiele 13, 14)");
    s0(); sa("f(x)=0:"); Lw();
    s0(); spoly(a, b, c); sa("=0"); Lw();

    pq_steps(a, b, c, 1, &h, &D);

    nstep();
    s0(); sa("4. Wie viele Nullstellen gibt es?"); Si();
    smc("keine (D<0)", "eine (D=0)", "zwei (D>0)", sgn0(D) < 0 ? 0 : (sgn0(D) == 0 ? 1 : 2));
    s0(); sa("D>0: zwei, D=0: eine, D<0: keine"); Sh();
    s0(); sa(sgn0(D) < 0 ? "D<0: keine Nullstelle" : (sgn0(D) == 0 ? "D=0: eine Nullstelle" : "D>0: zwei Nullstellen")); Sd();

    if (sgn0(D) > 0) {
        double r = msqrt(D);
        nstep();
        s0(); sa("5. x = -p/2 +- sqrt(D)"); Si();
        sans(2, "x1", h - r, "x2", h + r, "", 0, 1);
        s0(); sa("sqrt("); sn(D); sa(") = "); sn(r); Sh();
        s0(); sa("x1 = "); sn(h); sa(" - "); sn(r); sa("   x2 = "); sn(h); sa(" + "); sn(r); Sh();
        s0(); sa("x1="); sn(h - r); sa("   x2="); sn(h + r); Sd();
        s0(); sa("N1("); sn(h - r); sa("|0)  N2("); sn(h + r); sa("|0)"); Sd();
        CL->nroot = 2; CL->root[0] = h - r; CL->root[1] = h + r;
    } else if (sgn0(D) == 0) {
        nstep();
        s0(); sa("5. Doppelte Nullstelle: x = -p/2"); Si();
        sans(1, "x", h, "", 0, "", 0, 0);
        s0(); sa("Die Wurzel aus 0 ist 0."); Sh();
        s0(); sa("N("); sn(h); sa("|0)"); Sd();
        CL->nroot = 1; CL->root[0] = h;
    }
}

/* L5: Schnittpunkte Parabel und Gerade (Buch S.94/95, Beispiele 15, 16) */
static void l_cut(double a, double b, double c, double m, double n)
{
    double e = b - m, f = c - n, h, D;
    if (sgn0(e) == 0) e = 0;
    if (sgn0(f) == 0) f = 0;
    CL->fa = a; CL->fb = b; CL->fc = c; CL->gm = m; CL->gn = n;
    s0(); sa("f(x)="); spoly(a, b, c); Lt();
    s0(); sa("g(x)="); spoly(0, m, n); Lt();
    s0(); sa("Berechne die Schnittpunkte."); Lt();
    Lr("Schnittpunkte: f(x) = g(x) setzen");
    Lr("alles auf eine Seite: ax^2+bx+c = 0");
    Lr("loesen (pq-Formel, Ausklammern ...)");
    Lr("D>0: Sekante (2 Schnittpunkte)");
    Lr("D=0: Tangente (1 Beruehrpunkt)");
    Lr("D<0: Passante (kein Punkt)");
    Lr("y-Wert: x in g(x) oder f(x) einsetzen");
    Lr("(Buch S.94/95, Beispiele 15, 16)");
    s0(); sa("f(x)=g(x):"); Lw();
    s0(); spoly(a, b, c); sa("="); spoly(0, m, n); Lw();

    nstep();
    s0(); sa("1. Alles nach links bringen:"); Si();
    s0(); sa("[?]x^2 + [?]x + [?] = 0"); Si();
    sans(3, "x^2", a, "x", e, "Zahl", f, 0);
    s0(); sa("Auf beiden Seiten g(x) abziehen."); Sh();
    s0(); sa("x: "); sn(b); sa("-"); sk(m); sa("    Zahl: "); sn(c); sa("-"); sk(n); Sh();
    s0(); spoly(a, e, f); sa("=0"); Sd();

    pq_steps(a, e, f, 2, &h, &D);

    nstep();
    s0(); sa("5. Wie liegt die Gerade zur Parabel?"); Si();
    smc("Sekante (2 Schnittpunkte)", "Tangente (1 Beruehrpunkt)", "Passante (kein Punkt)",
        sgn0(D) > 0 ? 0 : (sgn0(D) == 0 ? 1 : 2));
    s0(); sa("D>0 Sekante, D=0 Tangente, D<0 Passante"); Sh();
    s0(); sa(sgn0(D) > 0 ? "D>0: Sekante" : (sgn0(D) == 0 ? "D=0: Tangente" : "D<0: Passante, kein Schnittpunkt")); Sd();

    if (sgn0(D) > 0) {
        double r = msqrt(D), x1 = h - r, x2 = h + r;
        nstep();
        s0(); sa("6. x-Werte: x = -p/2 +- sqrt(D)"); Si();
        sans(2, "x1", x1, "x2", x2, "", 0, 1);
        s0(); sa("sqrt("); sn(D); sa(") = "); sn(r); Sh();
        s0(); sa("x1 = "); sn(h); sa(" - "); sn(r); sa("   x2 = "); sn(h); sa(" + "); sn(r); Sh();
        s0(); sa("xS1="); sn(x1); sa("   xS2="); sn(x2); Sd();
        nstep();
        s0(); sa("7. y-Werte: in g(x) einsetzen"); Si();
        s0(); sa("y1=g("); sn(x1); sa(")   y2=g("); sn(x2); sa(")"); Si();
        sans(2, "y1", m * x1 + n, "y2", m * x2 + n, "", 0, 0);
        s0(); sa("g(x)="); spoly(0, m, n); Sh();
        s0(); sa("y1 = "); sn(m); sa("*"); sk(x1); sp(n); Sh();
        s0(); sa("S1("); sn(x1); sa("|"); sn(m * x1 + n); sa(")  S2("); sn(x2); sa("|"); sn(m * x2 + n); sa(")"); Sd();
        CL->nroot = 2; CL->root[0] = x1; CL->root[1] = x2;
    } else if (sgn0(D) == 0) {
        nstep();
        s0(); sa("6. Beruehrstelle x = -p/2"); Si();
        sans(1, "x", h, "", 0, "", 0, 0);
        s0(); sa("Die Wurzel aus 0 ist 0."); Sh();
        s0(); sa("xB="); sn(h); Sd();
        nstep();
        s0(); sa("7. y-Wert: y = g("); sn(h); sa(")"); Si();
        sans(1, "y", m * h + n, "", 0, "", 0, 0);
        s0(); sa("g(x)="); spoly(0, m, n); Sh();
        s0(); sa("B("); sn(h); sa("|"); sn(m * h + n); sa(")"); Sd();
        CL->nroot = 1; CL->root[0] = h;
    }
}

/* L6: Funktionsgleichung aus Scheitelpunkt + Punkt (Buch S.97/98, Beispiel 17) */
static void l_vertex(double xs, double ys, double px, double py)
{
    double k = px - xs, k2 = k * k, a = (py - ys) / k2;
    CL->fa = a; CL->fb = -2 * a * xs; CL->fc = a * xs * xs + ys;
    s0(); sa("Scheitel S("); sn(xs); sa("|"); sn(ys); sa("), Punkt P("); sn(px); sa("|"); sn(py); sa(")"); Lt();
    s0(); sa("Bestimme die Funktionsgleichung."); Lt();
    Lr("Scheitelpunkt + weiterer Punkt:");
    Lr("1. S in f(x)=a(x-xs)^2+ys einsetzen");
    Lr("2. Koordinaten von P einsetzen");
    Lr("3. nach a umstellen");
    Lr("(Buch S.97/98, Beispiel 17)");
    s0(); sa("f(x)=a(x-xs)^2+ys"); Lw();

    nstep();
    s0(); sa("1. S einsetzen:"); Si();
    s0(); sa("f(x) = a(x - [?])^2 + [?]"); Si();
    sans(2, "xs", xs, "ys", ys, "", 0, 0);
    s0(); sa("S(xs|ys): erste Zahl xs, zweite ys"); Sh();
    s0(); sa("f(x)=a"); if (xs == 0) sa("x^2"); else { sa("("); sxk(xs); sa(")^2"); } if (ys) sp(ys); Sd();

    nstep();
    s0(); sa("2. P einsetzen: "); sn(py); sa("=a*("); sn(px); if (xs) sp(-xs); sa(")^2"); if (ys) sp(ys); Si();
    s0(); sa("Klammer ausrechnen:  (...)^2 = ?"); Si();
    sans(1, "(...)^2", k2, "", 0, "", 0, 0);
    s0(); sa("In der Klammer steht "); sn(k); Sh();
    s0(); sa("Quadrat: "); sk(k); sa("*"); sk(k); Sh();
    s0(); sn(py); sa("=a*"); sn(k2); if (ys) sp(ys); Sd();

    nstep();
    s0(); sa("3. Nach a umstellen:   a = ?"); Si();
    sans(1, "a", a, "", 0, "", 0, 0);
    s0(); sa("Erst "); sk(ys); sa(" abziehen: "); sn(py - ys); sa("=a*"); sn(k2); Sh();
    s0(); sa("dann durch "); sn(k2); sa(" teilen"); Sh();
    s0(); sa("a="); sn(a); Sd();
    s0(); sa("f(x)="); sspf(a, xs, ys); Sd();
}

/* L7: Funktionsgleichung aus 3 Punkten, lineares Gleichungssystem (Buch S.97-99, Beispiele 18, 19) */
static void l_three(double xa, double ya, double xb, double yb, double xc, double yc)
{
    double A4 = xb * xb - xa * xa, B4 = xb - xa, C4 = yb - ya;
    double A5 = xc * xc - xa * xa, B5 = xc - xa, C5 = yc - ya;
    double r = C4 / B4, s = C5 / B5;
    double a = (s - r) / (xc - xb), b = r - (xa + xb) * a, c = ya - a * xa * xa - b * xa;
    if (sgn0(a) == 0) a = 0;
    if (sgn0(b) == 0) b = 0;
    if (sgn0(c) == 0) c = 0;
    CL->fa = a; CL->fb = b; CL->fc = c;
    s0(); sa("A("); sn(xa); sa("|"); sn(ya); sa(")  B("); sn(xb); sa("|"); sn(yb); sa(")  C("); sn(xc); sa("|"); sn(yc); sa(")"); Lt();
    s0(); sa("Bestimme f(x)=ax^2+bx+c."); Lt();
    Lr("Drei Punkte gegeben:");
    Lr("Punkte in f(x)=ax^2+bx+c einsetzen");
    Lr("-> lineares Gleichungssystem I, II, III");
    Lr("c eliminieren: II-I und III-I");
    Lr("b eliminieren -> a ausrechnen");
    Lr("rueckwaerts einsetzen: b, dann c");
    Lr("(Buch S.97-99, Beispiele 18, 19)");
    s0(); sa("f(x)=ax^2+bx+c"); Lw();

    const double X[3] = { xa, xb, xc }, Y[3] = { ya, yb, yc };
    const char *NM[3] = { "A", "B", "C" }, *RN[3] = { "I:   ", "II:  ", "III: " };
    for (int i = 0; i < 3; i++) {
        nstep();
        s0(); sdig(i + 1); sa(". "); sa(NM[i]); sa(" einsetzen:"); Si();
        s0(); sn(Y[i]); sa(" = [?]a + [?]b + c"); Si();
        sans(2, "vor a", X[i] * X[i], "vor b", X[i], "", 0, 0);
        s0(); sa("a steht bei x^2, b bei x. Hier x="); sn(X[i]); Sh();
        s0(); sa("x^2 = "); sk(X[i]); sa("^2 = "); sn(X[i] * X[i]); Sh();
        s0(); sa(RN[i]); sn(Y[i]); sa("="); sn(X[i] * X[i]); sa("a"); sp(X[i]); sa("b+c"); Sd();
    }
    nstep();
    s0(); sa("4. c eliminieren: II - I"); Si();
    s0(); sa("[?]a + [?]b = [?]"); Si();
    sans(3, "a", A4, "b", B4, "Zahl", C4, 0);
    s0(); sa("Jede Zahl aus I von der Zahl in II abziehen."); Sh();
    s0(); sa("vor a: "); sn(xb * xb); sa("-"); sk(xa * xa); sa(" = "); sn(A4); Sh();
    s0(); sa("IV:  "); sn(A4); sa("a"); sp(B4); sa("b="); sn(C4); Sd();

    nstep();
    s0(); sa("5. c eliminieren: III - I"); Si();
    s0(); sa("[?]a + [?]b = [?]"); Si();
    sans(3, "a", A5, "b", B5, "Zahl", C5, 0);
    s0(); sa("Jede Zahl aus I von der Zahl in III abziehen."); Sh();
    s0(); sa("vor a: "); sn(xc * xc); sa("-"); sk(xa * xa); sa(" = "); sn(A5); Sh();
    s0(); sa("V:   "); sn(A5); sa("a"); sp(B5); sa("b="); sn(C5); Sd();

    nstep();
    s0(); sa("6. b eliminieren: IV durch "); sn(B4); sa(", V durch "); sn(B5); Si();
    s0(); sa("teilen, dann V - IV rechnen.   a = ?"); Si();
    sans(1, "a", a, "", 0, "", 0, 0);
    s0(); sa("IV: "); sn(A4 / B4); sa("a+b="); sn(r); sa("   V: "); sn(A5 / B5); sa("a+b="); sn(s); Sh();
    s0(); sa("V-IV: "); sn(A5 / B5 - A4 / B4); sa("a = "); sn(s - r); Sh();
    s0(); sa("a="); sn(a); Sd();

    nstep();
    s0(); sa("7. a in IV einsetzen:   b = ?"); Si();
    sans(1, "b", b, "", 0, "", 0, 0);
    s0(); sn(A4); sa("*"); sk(a); sp(B4); sa("b="); sn(C4); Sh();
    s0(); sa("nach b umstellen"); Sh();
    s0(); sa("b="); sn(b); Sd();

    nstep();
    s0(); sa("8. a und b in I einsetzen:   c = ?"); Si();
    sans(1, "c", c, "", 0, "", 0, 0);
    s0(); sn(ya); sa("="); sn(xa * xa); sa("*"); sk(a); sp(xa); sa("*"); sk(b); sa("+c"); Sh();
    s0(); sa("nach c umstellen"); Sh();
    s0(); sa("c="); sn(c); Sd();
    s0(); sa("f(x)="); spoly(a, b, c); Sd();
}

int ml_build(lesson_t *L, int id, const double *p)
{
    memset(L, 0, sizeof *L);
    L->id = id;
    CL = L;
    switch (id) {
    case 0: if (p[0] == 0) goto bad_a; l_s2a(p[0], p[1], p[2]); break;
    case 1: if (p[0] == 0) goto bad_a; l_a2s(p[0], p[1], p[2]); break;
    case 2: if (p[0] == 0) goto bad_a; l_root(p[0], p[1]); break;
    case 3:
        if (p[0] == 0) goto bad_a;
        if (p[1] == 0) { strcpy(L->err, "b darf nicht 0 sein."); return 1; }
        l_factor(p[0], p[1]);
        break;
    case 4: if (p[0] == 0) goto bad_a; l_pq(p[0], p[1], p[2]); break;
    case 5: if (p[0] == 0) goto bad_a; l_cut(p[0], p[1], p[2], p[3], p[4]); break;
    case 6:
        if (p[2] == p[0]) { strcpy(L->err, "P darf nicht senkrecht ueber S liegen."); return 1; }
        l_vertex(p[0], p[1], p[2], p[3]);
        break;
    default:
        if (p[0] == p[2] || p[0] == p[4] || p[2] == p[4]) { strcpy(L->err, "Die x-Werte muessen verschieden sein."); return 1; }
        l_three(p[0], p[1], p[2], p[3], p[4], p[5]);
        break;
    }
    return 0;
bad_a:
    strcpy(L->err, "a darf nicht 0 sein.");
    return 1;
}

void ml_book(int id, double *p)
{
    static const double B[NLESSON][6] = {
        { 0.5, 3, -2 },              /* S.87  Bsp. 8:  f(x)=0,5(x-3)^2-2 */
        { -2, 20, -46 },             /* S.88  Bsp. 9:  f(x)=-2x^2+20x-46 */
        { -0.528, 3.3 },             /* S.91  Bsp. 11: Tunnel */
        { -0.04, 2.4 },              /* S.91  Bsp. 12: Fussball */
        { 4, 12, 8 },                /* S.92  Bsp. 13 */
        { 1, 1, -1, 3, 2 },          /* S.95  Bsp. 16: f=x^2+x-1, g=3x+2 */
        { 0, 36, 35, 0 },            /* S.97  Bsp. 17: Berliner Bogen */
        { -2, 2, -1, 3.5, 1, 3 },    /* S.97  Bsp. 18: Basketball */
    };
    if (id < 0 || id >= NLESSON) id = 0;
    for (int i = 0; i < 6; i++) p[i] = B[id][i];
}

void ml_random(int id, int diff, double *p)
{
    int r = RG(diff);
    double a = pickA(diff);
    for (int i = 0; i < 6; i++) p[i] = 0;
    switch (id) {
    case 0: p[0] = a; p[1] = rnz(-r, r); p[2] = rnd(-r, r); break;
    case 1: { int xs = rnz(-r, r), ys = rnd(-r, r); p[0] = a; p[1] = -2 * a * xs; p[2] = a * xs * xs + ys; break; }
    case 2: { int k = rnd(1, r); p[0] = a; p[1] = rnd(0, 5) == 0 ? a * k * k : -a * k * k; break; }
    case 3: { int k = rnz(-r, r); p[0] = a; p[1] = -a * k; break; }
    case 4: {
        if (diff == 0) a = 1;
        int t = rnd(0, 9);
        if (t < 7) {
            int x1 = rnz(-r, r), x2;
            do x2 = rnz(-r, r); while (x2 == x1);
            p[0] = a; p[1] = -a * (x1 + x2); p[2] = a * x1 * x2;
        } else if (t == 7) {
            int x1 = rnz(-r, r);
            p[0] = a; p[1] = -2 * a * x1; p[2] = a * x1 * x1;
        } else {
            int xs = rnd(-r, r), ys = (a > 0 ? 1 : -1) * rnd(1, r);
            p[0] = a; p[1] = -2 * a * xs; p[2] = a * xs * xs + ys;
        }
        break;
    }
    case 5: {
        int rr = r > 6 ? 6 : r, x0 = rnd(-3, 3), y0 = rnd(-3, 3), t = rnd(0, 9);
        double b = -2 * a * x0, c = a * x0 * x0 + y0, m, n;
        if (t < 6) {
            int x1 = rnd(-rr, rr), x2;
            do x2 = rnd(-rr, rr); while (x2 == x1);
            m = b + a * (x1 + x2); n = c - a * x1 * x2;
        } else if (t < 8) {
            int x1 = rnd(-rr, rr);
            m = b + 2 * a * x1; n = c - a * x1 * x1;
        } else {
            int h = rnd(-rr, rr), k = rnd(1, 3);
            m = b + 2 * a * h; n = c - a * h * h - a * k;
        }
        p[0] = a; p[1] = b; p[2] = c; p[3] = m; p[4] = n;
        break;
    }
    case 6: {
        int xs = rnd(-r, r), ys = rnd(-r, r), k = rnz(-3, 3);
        p[0] = xs; p[1] = ys; p[2] = xs + k; p[3] = a * k * k + ys;
        break;
    }
    default: {
        double aa = diff == 0 ? pickA(0) : pickA(1);
        int b = rnd(-4, 4), c = rnd(-5, 5);
        int x1 = rnd(-3, 0), x2 = x1 + rnd(1, 2), x3 = x2 + rnd(1, 2);
        p[0] = x1; p[1] = aa * x1 * x1 + b * x1 + c;
        p[2] = x2; p[3] = aa * x2 * x2 + b * x2 + c;
        p[4] = x3; p[5] = aa * x3 * x3 + b * x3 + c;
        break;
    }
    }
}
