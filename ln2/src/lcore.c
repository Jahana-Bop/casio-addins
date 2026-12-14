/* LN2 - Kenngroessen von Quellen und Kennlinienverhalten (siehe lcore.h) */
#include "lcore.h"
#include "eausgabe.h"

int ln_kenngroessen(out_t *o, double UQ, double IK, double Ri, double RL)
{
    int n = (UQ > 0) + (IK > 0) + (Ri > 0);
    if (n < 2) { put(o, L_RESULT, "Bitte 2 der 3 Werte UQ, IK, Ri eintragen."); return 1; }
    put(o, L_HEAD, "1) Kenngroessen der Quelle");
    put(o, L_FORMULA, "UQ = IK*Ri      IK = UQ/Ri      Ri = UQ/IK");
    if (n == 3) {
        sb0(); sa("Kontrolle: UQ/IK = "); fa(); sv(UQ, "V"); fm(); sv(IK, "A"); fz(); sa(" = "); sv(UQ / IK, "Ohm"); emit(o, L_TEXT);
        if (eabs(UQ / IK - Ri) > 1e-3 * Ri) { sb0(); sa("passt nicht zu Ri = "); sv(Ri, "Ohm"); sa(" -> mit Ri = UQ/IK weiter"); emit(o, L_INFO); }
        Ri = UQ / IK;
    } else if (Ri <= 0) {
        Ri = UQ / IK;
        sb0(); sa("Ri = "); fa(); sa("UQ"); fm(); sa("IK"); fz(); sa(" = "); fa(); sv(UQ, "V"); fm(); sv(IK, "A"); fz(); sa(" = "); sv(Ri, "Ohm"); emit(o, L_RESULT);
    } else if (IK <= 0) {
        IK = UQ / Ri;
        sb0(); sa("IK = "); fa(); sa("UQ"); fm(); sa("Ri"); fz(); sa(" = "); fa(); sv(UQ, "V"); fm(); sv(Ri, "Ohm"); fz(); sa(" = "); sv(IK, "A"); emit(o, L_RESULT);
    } else {
        UQ = IK * Ri;
        sb0(); sa("UQ = IK*Ri = "); sv(IK, "A"); sa("*"); sv(Ri, "Ohm"); sa(" = "); sv(UQ, "V"); emit(o, L_RESULT);
    }
    put(o, L_HEAD, "2) Ersatzquellen (gleiches Verhalten aussen)");
    sb0(); sa("Ersatzspannungsquelle: UQ = "); sv(UQ, "V"); sa(", Ri = "); sv(Ri, "Ohm"); sa(" in Reihe"); emit(o, L_RESULT);
    sb0(); sa("Ersatzstromquelle: IK = "); sv(IK, "A"); sa(", Ri = "); sv(Ri, "Ohm"); sa(" parallel"); emit(o, L_RESULT);
    put(o, L_HEAD, "3) Kennlinienverhalten U(I)");
    put(o, L_FORMULA, "U = UQ - Ri*I   (fallende Gerade)");
    sb0(); sa("Leerlauf: I = 0 -> U = UQ = "); sv(UQ, "V"); emit(o, L_TEXT);
    sb0(); sa("Kurzschluss: U = 0 -> I = IK = "); sv(IK, "A"); emit(o, L_TEXT);
    sb0(); sa("Steigung: -Ri = "); fa(); sa("-UQ"); fm(); sa("IK"); fz(); sa(" = -"); sv(Ri, "Ohm"); emit(o, L_TEXT);
    put(o, L_INFO, "Je kleiner Ri, desto flacher: U bleibt fast UQ.");
    put(o, L_INFO, "Ideale Spannungsquelle: Ri = 0 -> waagrecht");
    put(o, L_INFO, "Ideale Stromquelle: Ri unendlich -> senkrecht");
    double I = 0, U = 0;
    if (RL > 0) {
        put(o, L_HEAD, "4) Arbeitspunkt mit Last RL (Grundstromkreis)");
        I = UQ / (Ri + RL); U = I * RL;
        sb0(); sa("I = "); fa(); sa("UQ"); fm(); sa("Ri + RL"); fz(); sa(" = "); fa(); sv(UQ, "V"); fm(); sv(Ri, "Ohm"); sa(" + "); sv(RL, "Ohm"); fz(); sa(" = "); sv(I, "A"); emit(o, L_RESULT);
        sb0(); sa("U = UQ*"); fa(); sa("RL"); fm(); sa("Ri + RL"); fz(); sa(" = "); sv(UQ, "V"); sa("*"); fa(); sv(RL, "Ohm"); fm(); sv(Ri, "Ohm"); sa(" + "); sv(RL, "Ohm"); fz(); sa(" = "); sv(U, "V"); emit(o, L_RESULT);
        sb0(); sa("Stromteiler: I = IK*"); fa(); sa("Ri"); fm(); sa("Ri + RL"); fz(); emit(o, L_FORMULA);
        sb0(); sa("   = "); sv(IK, "A"); sa("*"); fa(); sv(Ri, "Ohm"); fm(); sv(Ri, "Ohm"); sa(" + "); sv(RL, "Ohm"); fz(); sa(" = "); sv(I, "A"); emit(o, L_TEXT);
        sb0(); sa("P = U*I = "); sv(U, "V"); sa("*"); sv(I, "A"); sa(" = "); sv(U * I, "W"); emit(o, L_RESULT);
        sb0(); sa("Spannungsverlust in Ri: Ui = Ri*I = "); sv(Ri * I, "V"); emit(o, L_TEXT);
    }
    graf_neu(1, "Kennlinie der Quelle", "I in A", "U in V", 2);
    GRAF.np = 61;
    for (int i = 0; i < GRAF.np; i++) {
        GRAF.x[i] = IK * 1.05 * i / (GRAF.np - 1);
        double u = UQ - Ri * GRAF.x[i];
        GRAF.y[0][i] = u < 0 ? -1 : u;
        GRAF.y[1][i] = UQ;
    }
    graf_name(0, "U = UQ - Ri*I");
    graf_name(1, "ideal (Ri = 0)");
    if (RL > 0) {
        for (int i = 0; i < GRAF.np; i++) { double u = RL * GRAF.x[i]; GRAF.y[2][i] = u > 1.15 * UQ ? -1 : u; }
        graf_name(2, "Last U = RL*I");
        GRAF.nk = 3;
        GRAF.apx = I; GRAF.apy = U;
    }
    put(o, L_INFO, "Kennlinie: F1 (GRAFIK)");
    return 0;
}
