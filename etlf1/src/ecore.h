/* ETLF1 - Rechenkern fuer ET Grundlagen (LF1): Widerstaende, Teiler, Quellen, Leistung,
 * Bruecke, Transistor-Arbeitspunkt und ein allgemeiner Netzwerk-Loeser.
 * Reines C99, laeuft im Add-in und am PC (Tests).
 * Nutzt out_t (../src/core.h) sowie gfmt/m_eval/m_sqrt aus ../messab/src/mcore.c. */
#ifndef ETLF1_ECORE_H
#define ETLF1_ECORE_H

#include "mcore.h"

/* ---------- Zahlen mit Einheit ---------- */
/* Wert mit Einheiten-Vorsatz eintippen: 2k, 0.8m, 4.7M, 22u; Endung S = Leitwert (Siemens).
 * Rueckgabe 0 = ok, sonst Fehler (wie m_eval). *istG = 1 wenn S am Ende stand. */
int e_wert(const char *s, double *v, int *istG);
/* Zahl mit Vorsatz: 0.01875, "A" -> "18.75 mA" */
void efmt(double v, const char *einheit, char *buf);

/* ---------- Grafik-Daten (fuer main.c) ---------- */
#define GMAXP 120
typedef struct {
    int art;                 /* 0 = keine, 1 = U/I-Kennlinie, 2 = Kurven ueber x */
    char titel[40], xname[16], yname[16];
    int nk;                  /* Anzahl Kurven (1..3) */
    int np;                  /* Punkte je Kurve */
    double x[GMAXP];
    double y[3][GMAXP];
    char kname[3][16];
    double apx, apy;         /* markierter Punkt (Arbeitspunkt), apx < 0: keiner */
    double apx2, apy2;       /* zweiter Punkt */
} egraf_t;
extern egraf_t GRAF;

/* ---------- Module mit Rechenweg ---------- */
/* Reihen-/Parallelschaltung: werte[i] in Ohm bzw. Siemens (istG[i]) */
int et_reihe(out_t *o, int n, const double *w, const int *istG);
int et_parallel(out_t *o, int n, const double *w, const int *istG);
/* Spannungsteiler: RL <= 0 = unbelastet */
int et_spannungsteiler(out_t *o, double U, double R1, double R2, double RL);
/* Poti mit Gesamtwiderstand R, Schleiferstellung k (0..1), Last RL; Tabelle k = 0..1 + Grafik */
/* abw = zulaessige Abweichung in % (0 = ohne) -> RL; u2soll = gewuenschtes U2' (0 = ohne) -> k */
int et_poti(out_t *o, double U, double R, double RL, double k, double abw, double u2soll);
/* Stromteiler mit zwei Zweigen (Ringregel) */
int et_stromteiler(out_t *o, double I, double R1, double R2);
/* Quellen */
int et_quelle_leerlauf(out_t *o, double U0, double RL, double I);
int et_quelle_zwei(out_t *o, double U1, double I1, double U2, double I2);
int et_quellen_reihe(out_t *o, int n, const double *uq, const double *ri);
int et_quellen_parallel(out_t *o, int n, const double *uq, const double *ri);
int et_akkus(out_t *o, double Uzelle, double Rizelle, double Usoll, double Iksoll);
int et_arbeitspunkt(out_t *o, double UQ, double Ri, double RL, double RL2);
int et_umin(out_t *o, double UQ, double Ri, double Umin, double Pschon);
/* Leistung, Anpassung, Wirkungsgrad */
int et_leistung(out_t *o, double UQ, double Ri, int n, const double *RL);
int et_anpassung(out_t *o, double UQ, double Ri, double Psoll);
int et_lampen(out_t *o, double UN, double PN, int n, double UQ, double U);
/* elektrische Arbeit aus Stromwerten je Intervall */
int et_arbeit(out_t *o, double U, double dt, int n, const double *I);
/* Bruecke: R1 oben links, R2 oben rechts, R3 unten links, R4 unten rechts, R5 quer */
int et_bruecke(out_t *o, double UQ, double R1, double R2, double R3, double R4, double R5);
int et_bruecke_r4(out_t *o, double UQ, double R1, double R2, double R3, double R5, double I5soll);
/* Transistor mit Basis-Spannungsteiler (Potenziale gegen Masse) */
int et_transistor(out_t *o, double U0, double R1, double R2, double RC, double UB, double UC, double UE);
void et_formeln(out_t *o);

/* ---------- Schaltung als Formel (Hauptmodul) ----------
 * Formel aus R1..R12, Zahlen, + (Reihe), || (parallel, bindet staerker), Klammern.
 * Beispiel: "R1||R2+R3" = (R1||R2) + R3.  R[0] = Wert von R1 usw. */
#define FMAXR 12
/* Formel pruefen: 0 = ok, 1 = nicht lesbar, 2 = R-Nummer ohne Wert */
int f_pruefe(const char *f, int nR);
/* art 0 = nur Rges, 1 = Gesamtspannung U gegeben, 2 = Gesamtstrom I gegeben */
int et_schaltung(out_t *o, const char *f, const double *R, int nR, int art, double wert);
/* Zweipoltheorie: Leerlauf-Schaltung fl mit Quelle U, UQErs = U(R rp) - U(R rm) (rm = 0: ohne),
 * Ri-Formel fri (Quelle kurzgeschlossen), Verbraucher RL */
int et_zweipol_formel(out_t *o, const double *R, int nR, const char *fl, double U, int rp, int rm,
                      const char *fri, double RL, double Psoll);
/* Formel-Modus: 0 = Widerstaende R1.., 1 = Kondensatoren C1.. (fuer f_pruefe) */
void f_modus(int kap);
/* Kondensatoren als Formel (C1||C2+C3): art 0 = nur C_ges, 1 = U gegeben, 2 = Ladung Q gegeben */
int et_kondensator(out_t *o, const char *f, const double *C, int nC, int art, double wert);
/* Bauformen: art 0 = Platte (a = A in cm^2, b = d in m), 1 = Doppelleitung (l, a, d in m),
 * 2 = Koax (l, D, d in m); er = epsilon r */
int et_kap_bauform(out_t *o, int art, double a, double b, double c, double er);
/* Naeherungsbruch p/q fuer ein Verhaeltnis (q <= 2000). Rueckgabe 0 = gefunden */
int e_bruch(double v, long *p, long *q);

/* ---------- Netzwerk-Loeser ---------- */
#define NMAXB 24              /* Bauteile */
#define NMAXK 16              /* Knoten 0..15, 0 = Bezug (Masse) */
enum { B_R = 0, B_U, B_I };
typedef struct {
    int typ;                  /* B_R, B_U (Spannungsquelle), B_I (Stromquelle) */
    int a, b;                 /* R: Strom a->b positiv; U: a = Plus, b = Minus; I: Strom fliesst durch die Quelle von a nach b */
    double w;                 /* Ohm, Volt oder Ampere */
} bauteil_t;
typedef struct {
    int n;
    bauteil_t b[NMAXB];
} netz_t;

/* Loest das Netz. phi[] = Knotenpotenziale, ib[] = Strom je Bauteil (R: a->b, U: aus Plus heraus,
 * I: Quellstrom). Rueckgabe 0 = ok, 1 = nicht loesbar */
int nz_loese(const netz_t *nz, double *phi, double *ib);
/* Analysen mit Ausgabe */
int nz_alles(out_t *o, const netz_t *nz);
int nz_zweipol_bauteil(out_t *o, const netz_t *nz, int k, double Psoll);
int nz_zweipol_klemmen(out_t *o, const netz_t *nz, int A, int B);
int nz_widerstand(out_t *o, const netz_t *nz, int A, int B);
/* Bauteil k so waehlen, dass Groesse (0 = Strom, 1 = Spannung) an Bauteil m den Zielwert hat */
int nz_suche(out_t *o, const netz_t *nz, int k, int m, int groesse, double ziel);
void nz_text(const bauteil_t *b, char *buf);   /* "R 1-2 2k" fuer die Liste */
void nz_beispiel(netz_t *nz);                    /* Beispiel ZP1 laden */

#endif
