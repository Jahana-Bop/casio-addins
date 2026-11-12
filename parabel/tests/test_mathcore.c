/* PC-Test fuer den Aufgaben-Generator: erzeugt tausende Aufgaben und rechnet nach,
 * ob die hinterlegte Loesung wirklich stimmt. Muss "0 Fehler" melden. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "mathcore.h"

static int fails = 0;
static void fail(const question_t *q, const char *why)
{
    if (fails < 15) {
        printf("FEHLER (%s): %s\n", TOPIC_NAME[q->topic], why);
        for (int i = 0; i < q->nlines; i++) printf("   %s\n", q->line[i]);
    }
    fails++;
}

static double f(const question_t *q, double x) { return q->fa * x * x + q->fb * x + q->fc; }
static int two_dec(double v) { return fabs(v * 100 - round(v * 100)) < 1e-6; }
static int kind_of(double a, double b, double c)
{
    double D = b * b - 4 * a * c;
    if (fabs(D) < 1e-9) return 1;
    return D > 0 ? 2 : 0;
}

int main(void)
{
    question_t q;
    char t[40];
    double v;

    mq_fmt(0.25, t); if (strcmp(t, "0.25")) { printf("fmt 0.25 -> %s\n", t); fails++; }
    mq_fmt(-3, t); if (strcmp(t, "-3")) { printf("fmt -3 -> %s\n", t); fails++; }
    mq_fmt(-0.00001, t); if (strcmp(t, "0")) { printf("fmt -0.00001 -> %s\n", t); fails++; }
    if (mq_parse("-2.5", &v) || v != -2.5) { printf("parse -2.5\n"); fails++; }
    if (!mq_parse("", &v) || !mq_parse(".", &v) || !mq_parse("1.2.3", &v)) { printf("parse Fehler\n"); fails++; }
    if (mq_parse("3.", &v) || v != 3) { printf("parse 3.\n"); fails++; }

    int count[TP_COUNT] = { 0 };
    for (int seed = 1; seed <= 3000; seed++) {
        mq_seed((unsigned)seed * 7919u);
        for (int tp = 0; tp < TP_COUNT; tp++)
            for (int d = 0; d < 3; d++) {
                mq_trunc = 0;
                mq_make(&q, tp, d);
                count[tp]++;
                if (mq_trunc) fail(&q, "Zeile zu lang");
                if (q.nlines < 1 || q.nexpl < 1) fail(&q, "kein Text");
                if (q.fa == 0) fail(&q, "a=0");
                if (q.type == Q_NUM) {
                    if (q.nans < 1 || q.nans > 2) fail(&q, "Anzahl Felder");
                    for (int i = 0; i < q.nans; i++)
                        if (!two_dec(q.ans[i])) fail(&q, "Loesung hat mehr als 2 Nachkommastellen");
                    if (mq_check(&q, q.ans) != 1) fail(&q, "eigene Loesung nicht erkannt");
                    double w[3] = { q.ans[0] + 1, q.ans[1], q.ans[2] };
                    if (mq_check(&q, w) == 1) fail(&q, "falsche Loesung akzeptiert");
                    if (q.unordered) {
                        double s[3] = { q.ans[1], q.ans[0], 0 };
                        if (mq_check(&q, s) != 1) fail(&q, "Reihenfolge sollte egal sein");
                    }
                    /* Nachrechnen */
                    if ((tp == TP_DARST || tp == TP_NULL) && q.nans == 2)
                        for (int i = 0; i < 2; i++) if (fabs(f(&q, q.ans[i])) > 1e-9) fail(&q, "keine Nullstelle");
                    if (tp == TP_LAGE)
                        for (int i = 0; i < 2; i++)
                            if (fabs(f(&q, q.ans[i]) - (q.gm * q.ans[i] + q.gn)) > 1e-9) fail(&q, "kein Schnittpunkt");
                    if (tp == TP_A2S || tp == TP_GRAPH) {
                        double xs = -q.fb / (2 * q.fa);
                        if (fabs(xs - q.ans[0]) > 1e-9 || fabs(f(&q, xs) - q.ans[1]) > 1e-9) fail(&q, "Scheitel falsch");
                    }
                    if (tp == TP_S2A && (fabs(q.ans[0] - q.fb) > 1e-9 || fabs(q.ans[1] - q.fc) > 1e-9)) fail(&q, "b/c falsch");
                    if (tp == TP_BEST && fabs(q.ans[0] - q.fa) > 1e-9) fail(&q, "a falsch");
                } else {
                    if (q.nchoice < 2 || q.correct < 0 || q.correct >= q.nchoice) fail(&q, "Auswahl kaputt");
                    for (int i = 0; i < q.nchoice; i++)
                        for (int j = i + 1; j < q.nchoice; j++)
                            if (!strcmp(q.choice[i], q.choice[j])) fail(&q, "doppelte Auswahl");
                    if (tp == TP_NULL && q.correct != kind_of(q.fa, q.fb, q.fc)) fail(&q, "Anzahl Nullstellen falsch");
                    if (tp == TP_LAGE && q.correct != 2 - kind_of(q.fa, q.fb - q.gm, q.fc - q.gn))
                        fail(&q, "Lage falsch");
                }
            }
    }
    /* Beispiel zum Anschauen */
    mq_seed(5);
    for (int tp = 0; tp < TP_COUNT; tp++) {
        mq_make(&q, tp, 1);
        printf("\n== %s ==\n", TOPIC_NAME[tp]);
        for (int i = 0; i < q.nlines; i++) printf("  %s\n", q.line[i]);
        if (q.type == Q_MC) for (int i = 0; i < q.nchoice; i++) printf("  F%d %s%s\n", i + 1, q.choice[i], i == q.correct ? "  <-" : "");
        else for (int i = 0; i < q.nans; i++) { mq_fmt(q.ans[i], t); printf("  %s = %s\n", q.lab[i], t); }
        for (int i = 0; i < q.nexpl; i++) printf("  | %s\n", q.expl[i]);
    }
    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
