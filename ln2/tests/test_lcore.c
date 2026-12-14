/* Tests fuer LN2 (lcore.c) am PC:  make -f Makefile.tests */
#include <stdio.h>
#include <string.h>
#include "lcore.h"
static out_t O;
static int fails = 0;
static int has(const char *s) { char t[2 * LINELEN]; for (int i = 0; i < O.n; i++) { linear(O.l[i].t, t, sizeof t); if (strstr(t, s)) return 1; } return 0; }
static void expect(const char *s) { if (!has(s)) { printf("!!! FEHLT: %s\n", s); fails++; } }
static void zeige(const char *n) { char t[2 * LINELEN]; printf("===== %s\n", n); for (int i = 0; i < O.n; i++) { linear(O.l[i].t, t, sizeof t); printf("%s\n", t); } }
#define RUN(n, x) do { out_clear(&O); x; zeige(n); } while (0)
int main(void)
{
    RUN("UQ + IK", ln_kenngroessen(&O, 12, 3, 0, 0)); expect("Ri = UQ/IK = 12 V/3 A = 4 Ohm"); expect("Ersatzstromquelle: IK = 3 A, Ri = 4 Ohm parallel");
    if (GRAF.art != 1 || GRAF.nk != 2) { printf("!!! Grafik\n"); fails++; }
    RUN("UQ + Ri + RL", ln_kenngroessen(&O, 12, 0, 4, 20)); expect("IK = UQ/Ri = 12 V/4 Ohm = 3 A"); expect("I = UQ/(Ri + RL) = 12 V/(4 Ohm + 20 Ohm) = 500 mA");
    expect("U = UQ*RL/(Ri + RL)"); expect("= 10 V"); expect("P = U*I = 10 V*500 mA = 5 W"); expect("I = IK*Ri/(Ri + RL)");
    if (GRAF.nk != 3 || GRAF.apx != 0.5) { printf("!!! Arbeitspunkt\n"); fails++; }
    RUN("IK + Ri", ln_kenngroessen(&O, 0, 3, 4, 0)); expect("UQ = IK*Ri = 3 A*4 Ohm = 12 V");
    RUN("nur 1 Wert", ln_kenngroessen(&O, 12, 0, 0, 0)); expect("Bitte 2 der 3 Werte");
    printf("\n%d Fehler\n", fails);
    return fails != 0;
}
