/* ETLF5 - Rechenkern fuer ET LF5: Magnetisches Feld, Spule, Kraft, Induktion,
 * Eisenverluste, Luftspalt sowie Arbeit, Energie, Leistung und Wirkungsgrad (Mechanik).
 * Reines C99, laeuft im Add-in und am PC (Tests). Nutzt out_t/GRAF/e_wert/efmt aus ETLF1. */
#ifndef ETLF5_E5CORE_H
#define ETLF5_E5CORE_H

#include "ecore.h"

#define MU0 1.2566370614e-6      /* magnetische Feldkonstante 4*pi*10^-7 Vs/(Am) */
#define G_ERDE 9.81              /* Ortsfaktor wie auf den Arbeitsblaettern */

/* ------------------------------------------------------------------ */
/* Formel-Loeser: bekannte Groessen eintragen, unbekannte leer lassen.  */
/* Jede Gleichung ist ein Produkt  v1^e1 * v2^e2 * ... = 1 (e = +-1, +-2), */
/* eine Summe v0 = v1 + v2 + ... oder v0 = ln(v1/v2).                   */
/* ------------------------------------------------------------------ */
#define LMAXV 40
enum { LV_NORMAL = 0,   /* Anzeige mit Vorsatz (mA, kN ...) */
       LV_SIN,          /* Winkel in Grad, in der Formel steht sin(alpha) */
       LV_FLAECHE,      /* m^2, Anzeige zusaetzlich in cm^2 */
       LV_SCHLICHT,     /* Zahl ohne Vorsatz + Einheit (kg, m^3) */
       LV_KONST,        /* feste Zahl (mu0, pi, 2 ...), kein Eingabefeld */
       LV_HILFE };      /* Zwischengroesse: nur im Rechenweg, kein Eingabefeld */
typedef struct {
    const char *name;      /* im Rechenweg, z.B. "Theta" */
    const char *einheit;   /* fuer die Anzeige */
    const char *label;     /* Beschriftung im Eingabefeld (NULL bei Konstanten) */
    int art;               /* LV_... */
    double faktor;         /* Eingabe * faktor = SI-Wert (0 = 1), z.B. cm^2 -> 1e-4 */
    double wert;           /* Konstante: Wert; sonst Vorgabe, wenn das Feld leer bleibt (0 = keine) */
} lvar_t;
enum { LG_PRODUKT = 0, LG_SUMME, LG_LN };
typedef struct { signed char v[10], e[10]; signed char typ; } lgl_t;   /* v = Index der Groesse, e = Hochzahl; v = -1 beendet */
typedef struct {
    const char *titel, *h1, *h2;
    int nv;
    const lvar_t *var;
    int ng;
    const lgl_t *gl;
    int spaet;             /* 1 = Vorgaben (z.B. mu_r = 1) erst nehmen, wenn sonst nichts mehr geht */
    const char *formel[6]; /* Formeln, die vor dem Rechenweg angezeigt werden (NULL = keine) */
} lsys_t;

enum { LS_MAGNET = 0, LS_LEITERKRAFT, LS_ZWEILEITER, LS_LORENTZ, LS_INDUKTION, LS_GENERATOR,
       LS_MECHANIK,
       /* Spulenformen (Induktivitaet), Gleichungen als Text in e5core.c */
       LS_ZYL, LS_ZYL_SPALT, LS_RING, LS_RING_SPALT, LS_KERN, LS_KERN_SPALT, LS_DOPPEL, LS_KOAX,
       LS_ANZAHL };
#define LS_SPULE_ERSTE LS_ZYL
/* Fehlertext, wenn eine Text-Gleichung nicht gelesen werden konnte (nur fuer die Tests), sonst NULL */
const char *l_baufehler(void);
const lsys_t *l_system(int nr);
/* wert[i] = Eingabe (schon mit faktor in SI umgerechnet), bekannt[i] = 1 wenn eingegeben.
 * Rueckgabe 0 = alles bestimmt */
int l_rechne(out_t *o, int nr, const double *wert, const int *bekannt);

/* Ummagnetisierungsverluste in W/kg (50 Hz) der Blechsorten M800, M700, M530, M400, M350, M330 */
#define NSORTEN 6
const char *sorte_name(int s);
double sorte_pfe(int s, double B);

int et5_blechvergleich(out_t *o, double B);
int et5_eisenverlust(out_t *o, int sorte, double B, double masse, double volumen);
/* Luftspalt: mu_r direkt oder aus B und H (von der Kennlinie abgelesen); s -> mu_eff, oder Verhaeltnis mu_eff/mu_r -> s */
int et5_luftspalt(out_t *o, double B, double H, double mur, double lFe, double s, double verh);
/* Verzweigter Kern (3 Zweige, Wicklung links): Laengen/A in SI, Phi3 = Fluss im mittleren Schenkel.
 * H3 = H bei B3, B2 = B bei H2, H1 = H bei B1: von der Kennlinie abgelesen (0 = noch nicht). */
int et5_verzweigt(out_t *o, double N, double A, double l1, double l2, double l3, double Phi3,
                  double H3, double B2, double H1);
/* gescherte Kennlinie: B und H mit Luftspalt abgelesen -> mu_eff und s (mu_r 0 = sehr gross) */
int et5_gescherte(out_t *o, double B, double H, double lFe, double mur);
/* Induktionsspannung aus Phi(t)-Diagramm: n Punkte (t, Phi) -> u je Abschnitt + Grafik */
int et5_induktion(out_t *o, double N, int n, const double *t, const double *phi);
/* Hystereseverluste: W = V * Flaeche der Schleife, P = W*f */
int et5_hysterese(out_t *o, double V, double wfl, double f);

/* ---------- Mechanik (AB6 Arbeit und Energie, AB7 Leistung und Wirkungsgrad) ---------- */
int et5_pendel(out_t *o, double m, double l, double dx);
int et5_energie(out_t *o, double m, double h, double v0);
int et5_aufzug(out_t *o, double m, double s, double v);
int et5_ablaufberg(out_t *o, double v0, double h, double sA, double mu);
int et5_steigung(out_t *o, double m, double s, double proz, double t);
int et5_wasserkraft(out_t *o, double P, double h, double t, double eta);
int et5_antrieb(out_t *o, int n, double F, double v);
int et5_pumpe(out_t *o, double V, double t, double h, double eta1, double eta2);
/* Lastprofil: je Abschnitt Pab, eta (0 = aus dem Turbinen-Diagramm von AB7) und Zeit */
int et5_lastprofil(out_t *o, int n, const double *Pab, const double *eta, const double *t);
int et5_kette(out_t *o, int n, const double *eta, double Pab, double Pzu);

/* Theorie: Seite 0..n-1, Rueckgabe Anzahl Seiten wenn o == NULL */
int et5_theorie(out_t *o, int seite);
const char *et5_theorie_titel(int seite);
void et5_formeln(out_t *o);

#endif
