/* Gemeinsame Ausgabe-Helfer fuer die Rechenkerne von ETLF1 und ETLF5.
 * Jede .c-Datei, die das einbindet, hat ihren eigenen Zeilenpuffer SB.
 * sb0() leert die Zeile, sa() haengt Text an, sn()/sv() Zahlen (mit Einheit),
 * emit() schreibt die Zeile in den Rechenweg (lange Zeilen werden umgebrochen),
 * fa()/fm()/fz() setzen einen Bruch: fa() Zaehler fm() Nenner fz(). */
#ifndef ETLF_EAUSGABE_H
#define ETLF_EAUSGABE_H
#include <string.h>
#include "ecore.h"

static __attribute__((unused)) double eabs(double x) { return x < 0 ? -x : x; }

static char SB[256];
static __attribute__((unused)) void sb0(void) { SB[0] = 0; }
static __attribute__((unused)) void sa(const char *s)
{
    size_t l = strlen(SB);
    if (l + 1 >= sizeof(SB)) return;
    strncat(SB, s, sizeof(SB) - l - 1);
}
static __attribute__((unused)) void sn(double v) { char t[48]; gfmt(v, t, 0); sa(t); }          /* Zahl */
static __attribute__((unused)) void sk(double v) { char t[48]; gfmt(v, t, 1); sa(t); }          /* negativ in Klammern */
static __attribute__((unused)) void sv(double v, const char *e) { char t[48]; efmt(v, e, t); sa(t); }  /* mit Einheit */
static __attribute__((unused)) void si(int v)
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
static __attribute__((unused)) void emit(out_t *o, int kind)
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
        if (take < len) {                       /* an einem Leerzeichen umbrechen, nicht im Wort */
            size_t sp = take;
            while (sp > 24 && s[sp] != ' ') sp--;
            if (sp > 24) take = sp;
        }
        memcpy(o->l[o->n].t, s, take);
        o->l[o->n].t[take] = 0;
        o->l[o->n].kind = (unsigned char)kind;
        o->n++;
        s += take;
        len -= take;
    } while (len > 0);
}
static __attribute__((unused)) void put(out_t *o, int kind, const char *s) { sb0(); sa(s); emit(o, kind); }
static __attribute__((unused)) void proz(double r) { sn(r * 100); sa(" %"); }
/* Bruch im Rechenweg (siehe core.h): fa() Zaehler fm() Nenner fz() */
static __attribute__((unused)) void fa(void) { sa(FR_AUF); }
static __attribute__((unused)) void fm(void) { sa(FR_STRICH); }
static __attribute__((unused)) void fz(void) { sa(FR_ZU); }
static __attribute__((unused)) double par(double a, double b) { return (a + b) == 0 ? 0 : a * b / (a + b); }

static __attribute__((unused)) void graf_neu(int art, const char *titel, const char *xn, const char *yn, int nk)
{
    memset(&GRAF, 0, sizeof GRAF);
    GRAF.art = art; GRAF.nk = nk;
    strncpy(GRAF.titel, titel, sizeof GRAF.titel - 1);
    strncpy(GRAF.xname, xn, sizeof GRAF.xname - 1);
    strncpy(GRAF.yname, yn, sizeof GRAF.yname - 1);
    GRAF.apx = -1; GRAF.apx2 = -1;
}
static __attribute__((unused)) void graf_name(int k, const char *n) { strncpy(GRAF.kname[k], n, sizeof GRAF.kname[k] - 1); }


#endif
