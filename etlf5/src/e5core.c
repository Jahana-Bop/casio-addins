/* ETLF5 - Rechenkern (siehe e5core.h). Rechenweg als Textzeilen wie in ETLF1. */
#include <string.h>
#include "e5core.h"
#include "eausgabe.h"

#define PI_ 3.14159265358979
static double sind(double g) { return m_sin(g * PI_ / 180); }
static double cosd(double g) { return m_cos(g * PI_ / 180); }
/* Umkehrung von sin in Grad (Halbierungsverfahren, -1..1) */
static double asind(double s)
{
    if (s >= 1) return 90;
    if (s <= -1) return -90;
    double a = -90, b = 90;
    for (int i = 0; i < 60; i++) { double m = (a + b) / 2; if (sind(m) < s) a = m; else b = m; }
    return (a + b) / 2;
}
static double atand(double x) { return asind(x / m_sqrt(1 + x * x)); }
/* x^r fuer r = +-1, +-2 */
static double pw(double x, int r)
{
    switch (r) {
    case 1: return x;
    case 2: return x * x;
    case -1: return 1 / x;
    case -2: return 1 / (x * x);
    }
    return 1;
}
static void grad(double g) { sn(g); sa(" Grad"); }

/* ------------------------------------------------------------------ */
/* Formel-Loeser                                                        */
/* ------------------------------------------------------------------ */
#define K(n, w) { n, "", NULL, LV_KONST, 0, w }
#define E(...) { __VA_ARGS__, -1 }

/* ---- Magnetkreis / Spule ---- */
enum { M_N, M_I, M_TH, M_L, M_H, M_MUR, M_B, M_A, M_D, M_DM, M_DA, M_DI, M_PHI, M_IND, M_RM, M_GM, M_W, M_F,
       M_MU0, M_PI, M_2, M_4, M_ANZ };
static const lvar_t VMAG[M_ANZ] = {
    { "N", "", "Windungszahl N", 0, 0, 0 },
    { "I", "A", "Strom I (A)", 0, 0, 0 },
    { "Theta", "A", "Durchflutung (A)", 0, 0, 0 },
    { "l", "m", "Feldlinienlaenge l", 0, 0, 0 },
    { "H", "A/m", "Feldstaerke H (A/m)", 0, 0, 0 },
    { "mur", "", "mu_r (Luft = 1)", 0, 0, 0 },
    { "B", "T", "Flussdichte B (T)", 0, 0, 0 },
    { "A", "m^2", "Querschnitt A (cm^2)", LV_FLAECHE, 1e-4, 0 },
    { "d", "m", "Kerndurchmesser d", 0, 0, 0 },
    { "dm", "m", "mittl. Durchmesser", 0, 0, 0 },
    { "Da", "m", "Ringkern aussen Da", 0, 0, 0 },
    { "Di", "m", "Ringkern innen Di", 0, 0, 0 },
    { "Phi", "Wb", "Fluss Phi (Wb)", 0, 0, 0 },
    { "L", "H", "Induktivitaet L (H)", 0, 0, 0 },
    { "Rm", "A/Vs", "Rm (A/Vs)", 0, 0, 0 },
    { "Gm", "Vs/A", "Gm = AL (Vs/A)", 0, 0, 0 },
    { "W", "J", "Energie W (J)", 0, 0, 0 },
    { "F", "N", "Polkraft F (N)", 0, 0, 0 },
    K("mu0", MU0), K("pi", PI_), K("2", 2), K("4", 4),
};
static const lgl_t GMAG[] = {
    { E(M_TH, M_N, M_I), { 1, -1, -1 }, 0 },                       /* Theta = N*I */
    { E(M_TH, M_H, M_L), { 1, -1, -1 }, 0 },                       /* Theta = H*l */
    { E(M_B, M_MU0, M_MUR, M_H), { 1, -1, -1, -1 }, 0 },           /* B = mu0*mur*H */
    { E(M_PHI, M_B, M_A), { 1, -1, -1 }, 0 },                      /* Phi = B*A */
    { E(M_4, M_A, M_PI, M_D), { 1, 1, -1, -2 }, 0 },               /* A = pi*d^2/4 */
    { E(M_L, M_PI, M_DM), { 1, -1, -1 }, 0 },                      /* l = pi*dm */
    { E(M_IND, M_N, M_PHI, M_I), { 1, -1, -1, 1 }, 0 },            /* L = N*Phi/I */
    { E(M_RM, M_TH, M_PHI), { 1, -1, 1 }, 0 },                     /* Rm = Theta/Phi */
    { E(M_RM, M_L, M_MU0, M_MUR, M_A), { 1, -1, 1, 1, 1 }, 0 },    /* Rm = l/(mu0*mur*A) */
    { E(M_GM, M_RM), { 1, 1 }, 0 },                                /* Gm = 1/Rm */
    { E(M_IND, M_N, M_GM), { 1, -2, -1 }, 0 },                     /* L = N^2*Gm */
    { E(M_2, M_W, M_IND, M_I), { 1, 1, -1, -2 }, 0 },              /* W = L*I^2/2 */
    { E(M_2, M_MU0, M_F, M_B, M_A), { 1, 1, 1, -2, -1 }, 0 },      /* F = B^2*A/(2*mu0) */
};

/* ---- Kraft auf stromdurchflossene Leiter ---- */
static const lvar_t VLK[] = {
    { "F", "N", "Kraft F (N)", 0, 0, 0 },
    { "z", "", "Leiter z (leer = 1)", 0, 0, 1 },
    { "B", "T", "Flussdichte B (T)", 0, 0, 0 },
    { "I", "A", "Strom I (A)", 0, 0, 0 },
    { "l", "m", "wirks. Laenge l (m)", 0, 0, 0 },
    { "alpha", "Grad", "Winkel (leer = 90)", LV_SIN, 0, 90 },
};
static const lgl_t GLK[] = { { E(0, 1, 2, 3, 4, 5), { 1, -1, -1, -1, -1, -1 }, 0 } };   /* F = z*B*I*l*sin(alpha) */

/* ---- Kraft zwischen zwei parallelen Leitern ---- */
static const lvar_t VZL[] = {
    { "F", "N", "Kraft F (N)", 0, 0, 0 },
    { "I1", "A", "Strom I1 (A)", 0, 0, 0 },
    { "I2", "A", "Strom I2 (A)", 0, 0, 0 },
    { "l", "m", "Leiterlaenge l (m)", 0, 0, 0 },
    { "r", "m", "Abstand r (m)", 0, 0, 0 },
    K("mu0", MU0), K("2", 2), K("pi", PI_),
};
static const lgl_t GZL[] = { { E(6, 7, 4, 0, 5, 1, 2, 3), { 1, 1, 1, 1, -1, -1, -1, -1 }, 0 } };  /* F = mu0*I1*I2*l/(2*pi*r) */

/* ---- Lorentzkraft ---- */
static const lvar_t VLO[] = {
    { "F", "N", "Kraft F (N)", 0, 0, 0 },
    { "q", "C", "Ladung q (C)", 0, 0, 0 },
    { "v", "m/s", "Geschw. v (m/s)", LV_SCHLICHT, 0, 0 },
    { "B", "T", "Flussdichte B (T)", 0, 0, 0 },
    { "alpha", "Grad", "Winkel (leer = 90)", LV_SIN, 0, 90 },
};
static const lgl_t GLO[] = { { E(0, 1, 2, 3, 4), { 1, -1, -1, -1, -1 }, 0 } };

/* ---- Induktionsspannung (Betrag) ---- */
static const lvar_t VIN[] = {
    { "u", "V", "Spannung u (V)", 0, 0, 0 },
    { "N", "", "Windungszahl N", 0, 0, 0 },
    { "dPhi", "Wb", "Flussaenderung (Wb)", 0, 0, 0 },
    { "dt", "s", "Zeit dt (s)", 0, 0, 0 },
    { "L", "H", "Induktivitaet L (H)", 0, 0, 0 },
    { "dI", "A", "Stromaenderung (A)", 0, 0, 0 },
};
static const lgl_t GIN[] = {
    { E(0, 1, 2, 3), { 1, -1, -1, 1 }, 0 },     /* u = N*dPhi/dt */
    { E(0, 4, 5, 3), { 1, -1, -1, 1 }, 0 },     /* u = L*dI/dt */
};

/* ---- Generator / bewegter Leiter ---- */
static const lvar_t VGE[] = {
    { "U", "V", "Spannung U (V)", 0, 0, 0 },
    { "z", "", "Leiter z (leer = 1)", 0, 0, 1 },
    { "B", "T", "Flussdichte B (T)", 0, 0, 0 },
    { "l", "m", "Leiterlaenge l (m)", 0, 0, 0 },
    { "v", "m/s", "Geschw. v (m/s)", LV_SCHLICHT, 0, 0 },
    { "d", "m", "Ankerdurchmesser d", 0, 0, 0 },
    { "n", "1/min", "Drehzahl n (1/min)", LV_SCHLICHT, 0, 0 },
    K("pi", PI_), K("60", 60),
};
static const lgl_t GGE[] = {
    { E(0, 1, 2, 3, 4), { 1, -1, -1, -1, -1 }, 0 },   /* U = z*B*l*v */
    { E(8, 4, 7, 5, 6), { 1, 1, -1, -1, -1 }, 0 },    /* v = pi*d*n/60 */
};

/* ---- Mechanik: Arbeit, Energie, Leistung ---- */
enum { K_M, K_H, K_V, K_A, K_T, K_S, K_F, K_W, K_EP, K_EK, K_P, K_G, K_2, K_ANZ };
static const lvar_t VME[K_ANZ] = {
    { "m", "kg", "Masse m (kg)", LV_SCHLICHT, 0, 0 },
    { "h", "m", "Hoehe h (m)", LV_SCHLICHT, 0, 0 },
    { "v", "m/s", "Geschw. v (m/s)", LV_SCHLICHT, 0, 0 },
    { "a", "m/s^2", "Beschl. a (m/s^2)", LV_SCHLICHT, 0, 0 },
    { "t", "s", "Zeit t (s)", LV_SCHLICHT, 0, 0 },
    { "s", "m", "Weg s (m)", LV_SCHLICHT, 0, 0 },
    { "F", "N", "Kraft F (N)", 0, 0, 0 },
    { "W", "J", "Arbeit W (J)", 0, 0, 0 },
    { "Epot", "J", "Epot (J)", 0, 0, 0 },
    { "Ekin", "J", "Ekin (J)", 0, 0, 0 },
    { "P", "W", "Leistung P (W)", 0, 0, 0 },
    K("g", G_ERDE), K("2", 2),
};
static const lgl_t GME[] = {
    { E(K_EP, K_M, K_G, K_H), { 1, -1, -1, -1 }, 0 },   /* Epot = m*g*h */
    { E(K_2, K_EK, K_M, K_V), { 1, 1, -1, -2 }, 0 },    /* Ekin = m*v^2/2 */
    { E(K_F, K_M, K_A), { 1, -1, -1 }, 0 },             /* F = m*a */
    { E(K_W, K_F, K_S), { 1, -1, -1 }, 0 },             /* W = F*s */
    { E(K_P, K_W, K_T), { 1, -1, 1 }, 0 },              /* P = W/t */
    { E(K_P, K_F, K_V), { 1, -1, -1 }, 0 },             /* P = F*v */
    { E(K_V, K_A, K_T), { 1, -1, -1 }, 0 },             /* v = a*t (aus der Ruhe) */
};

#define NEL(x) (int)(sizeof x / sizeof x[0])
static const lsys_t SYS[LS_SPULE_ERSTE] = {
    { "Magnetkreis / Spule", "Bekanntes eintragen, Rest leer.", "Ringkern: Da, Di; rund: d", M_ANZ, VMAG, NEL(GMAG), GMAG, 0, { NULL } },
    { "Kraft auf Leiter", "F = z*B*I*l*sin(alpha)", "Gesuchtes leer lassen", NEL(VLK), VLK, NEL(GLK), GLK, 0, { NULL } },
    { "Kraft zwischen 2 Leitern", "F = mu0*I1*I2*l/(2*pi*r)", "Gesuchtes leer lassen", NEL(VZL), VZL, NEL(GZL), GZL, 0, { NULL } },
    { "Lorentzkraft", "F = q*v*B*sin(alpha)", "Gesuchtes leer lassen", NEL(VLO), VLO, NEL(GLO), GLO, 0, { NULL } },
    { "Induktionsspannung", "u = N*dPhi/dt  oder  u = L*dI/dt", "Gesuchtes leer lassen", NEL(VIN), VIN, NEL(GIN), GIN, 0, { NULL } },
    { "Generator / bewegter Leiter", "U = z*B*l*v,  v = pi*d*n/60", "Gesuchtes leer lassen", NEL(VGE), VGE, NEL(GGE), GGE, 0, { NULL } },
    { "Mechanik-Formeln", "Epot=mgh Ekin=mv^2/2 W=Fs", "P=W/t=Fv F=ma v=at", K_ANZ, VME, NEL(GME), GME, 0, { NULL } },
};

/* ================================================================== */
/* Spulenformen (Induktivitaet). Die Gleichungen stehen hier als Text  */
/* ("L = N^2*mu0*mur*A/l") und werden beim ersten Aufruf in lgl_t      */
/* uebersetzt. Erlaubt: Produkt/Quotient mit ^2 und /(...),            */
/* Summe "a = b + c" und "y = ln(a/b)". Namen mit Sonderzeichen in {}. */
/* mu0, pi, 2, 4, 8 sind Konstanten und werden automatisch angelegt.   */
/* ================================================================== */
#define V_N    { "N", "", "Windungszahl N", 0, 0, 0 }
#define V_I    { "I", "A", "Strom I (A)", 0, 0, 0 }
#define V_L    { "L", "H", "Induktivitaet L (H)", 0, 0, 0 }
#define V_A    { "A", "m^2", "Querschnitt A (cm^2)", LV_FLAECHE, 1e-4, 0 }
#define V_MUR1 { "mur", "", "mu_r (leer = 1, Luft)", 0, 0, 1 }
#define V_MUR  { "mur", "", "mu_r Eisen", 0, 0, 0 }
#define V_AL   { "AL", "H", "AL = L/N^2 (H)", 0, 0, 0 }
#define V_RM   { "Rm", "A/Vs", "Rm gesamt (A/Vs)", 0, 0, 0 }
#define V_TH   { "Theta", "A", "Durchflutung (A)", 0, 0, 0 }
#define V_H    { "H", "A/m", "Feldstaerke H (A/m)", 0, 0, 0 }
#define V_B    { "B", "T", "Flussdichte B (T)", 0, 0, 0 }
#define V_PHI  { "Phi", "Wb", "Fluss Phi (Wb)", 0, 0, 0 }
#define V_W    { "W", "J", "Energie W (J)", 0, 0, 0 }
#define V_D    { "d", "m", "Kerndurchmesser d", 0, 0, 0 }
/* nur mit Luftspalt */
#define V_S    { "s", "m", "Luftspalt s (m)", 0, 0, 0 }
#define V_LFE  { "lFe", "m", "Eisenlaenge lFe (m)", 0, 0, 0 }
#define V_LM   { "lm", "m", "lm = lFe + s (m)", 0, 0, 0 }
#define V_L0   { "L0", "H", "L0 ohne Spalt (H)", 0, 0, 0 }
#define V_K    { "L/L0", "", "Verhaeltnis L/L0", 0, 0, 0 }
#define V_MUE  { "mueff", "", "mu_eff", 0, 0, 0 }
#define V_RMFE { "RmFe", "A/Vs", "Rm Eisen (A/Vs)", 0, 0, 0 }
#define V_RML  { "RmL", "A/Vs", "Rm Spalt (A/Vs)", 0, 0, 0 }
#define V_HFE  { "HFe", "A/m", "H im Eisen (A/m)", 0, 0, 0 }
#define V_HL   { "HL", "A/m", "H im Spalt (A/m)", 0, 0, 0 }
#define V_HILF(n, e) { n, e, NULL, LV_HILFE, 0, 0 }
#define V_SPALT_HILF V_HILF("le", "m"), V_HILF("lers", "m"), V_HILF("VFe", "A"), V_HILF("VL", "A")
/* Ringkern */
#define V_DA   { "Da", "m", "Ringkern aussen Da", 0, 0, 0 }
#define V_DI   { "Di", "m", "Ringkern innen Di", 0, 0, 0 }
#define V_DM   { "dm", "m", "mittl. Durchm. dm", 0, 0, 0 }
#define V_KH   { "h", "m", "eckig: Kernhoehe h", 0, 0, 0 }
#define V_KB   { "b", "m", "eckig: Kernbreite b", 0, 0, 0 }
/* Eisenkern mit quadratischem Querschnitt */
#define V_KA   { "a", "m", "Kernseite a (quadr.)", 0, 0, 0 }
#define V_BA   { "ba", "m", "Kern aussen Breite", 0, 0, 0 }
#define V_HA   { "ha", "m", "Kern aussen Hoehe", 0, 0, 0 }

/* ohne Luftspalt: l = mittlere Feldlinienlaenge */
#define GL_OHNE \
    "Theta = N*I", "L = N^2*mu0*mur*A/l", "Rm = l/(mu0*mur*A)", "AL = 1/Rm", "L = N^2*AL", \
    "H = Theta/l", "B = mu0*mur*H", "Phi = B*A", "L = N*Phi/I", "W = L*I^2/2"
/* mit Luftspalt: le = lFe/mur (Eisenweg als gleichwertige Luftlaenge), lers = le + s */
#define GL_SPALT \
    "Theta = N*I", "le = lFe/mur", "lers = le + s", "L = N^2*mu0*A/lers", \
    "RmFe = lFe/(mu0*mur*A)", "RmL = s/(mu0*A)", "Rm = RmFe + RmL", "AL = 1/Rm", "L = N^2*AL", \
    "L0 = N^2*mu0*mur*A/lFe", "{L/L0} = L/L0", "{L/L0} = le/lers", "lm = lFe + s", "mueff = lm/lers", \
    "Phi = Theta/Rm", "B = Phi/A", "HFe = B/(mu0*mur)", "HL = B/mu0", "VFe = HFe*lFe", "VL = HL*s", \
    "Theta = VFe + VL", "L = N*Phi/I", "W = L*I^2/2"
#define F_SPALT1 "L = " FR_AUF "N^2*mu0*A" FR_STRICH "lFe/mur + s" FR_ZU
#define F_SPALT2 "Rm = RmFe + RmL (Reihe), L = N^2/Rm"
#define F_SPALT3 "RmFe = " FR_AUF "lFe" FR_STRICH "mu0*mur*A" FR_ZU "   RmL = " FR_AUF "s" FR_STRICH "mu0*A" FR_ZU
#define F_SPALT4 FR_AUF "L" FR_STRICH "L0" FR_ZU " = " FR_AUF "1" FR_STRICH "1 + mur*s/lFe" FR_ZU "  (L/L0 = 1/2: s = lFe/mur)"

static const lvar_t VZYL[] = { V_N, V_I, { "l", "m", "Spulenlaenge l (m)", 0, 0, 0 }, { "d", "m", "Spulendurchm. d (m)", 0, 0, 0 },
                               V_A, V_MUR1, V_L, V_AL, V_RM, V_TH, V_H, V_B, V_PHI, V_W };
static const char *const GZYL[] = { "A = pi*d^2/4", GL_OHNE, NULL };
static const lvar_t VZYLS[] = { V_N, V_I, V_S, V_LFE, V_MUR, { "d", "m", "Kerndurchm. d (m)", 0, 0, 0 }, V_A, V_LM,
                                V_L, V_L0, V_K, V_MUE, V_AL, V_RM, V_RMFE, V_RML, V_TH, V_PHI, V_B, V_HFE, V_HL, V_W, V_SPALT_HILF };
static const char *const GZYLS[] = { "A = pi*d^2/4", GL_SPALT, NULL };
static const lvar_t VRING[] = { V_N, V_I, V_DA, V_DI, V_DM, V_D, V_KH, V_KB, { "l", "m", "Feldlinienl. l=lm", 0, 0, 0 },
                                V_A, V_MUR1, V_L, V_AL, V_RM, V_TH, V_H, V_B, V_PHI, V_W };
static const char *const GRING[] = { "l = pi*dm", "A = pi*d^2/4", "A = h*b", GL_OHNE, NULL };
static const lvar_t VRINGS[] = { V_N, V_I, V_S, V_LFE, V_MUR, V_DA, V_DI, V_DM, V_D, V_KH, V_KB, V_A, V_LM,
                                 V_L, V_L0, V_K, V_MUE, V_AL, V_RM, V_RMFE, V_RML, V_TH, V_PHI, V_B, V_HFE, V_HL, V_W, V_SPALT_HILF };
static const char *const GRINGS[] = { "lm = pi*dm", "A = pi*d^2/4", "A = h*b", GL_SPALT, NULL };
static const lvar_t VKERN[] = { V_N, V_I, V_KA, V_BA, V_HA, { "l", "m", "mittl. Eisenweg l", 0, 0, 0 }, V_A, V_MUR,
                                V_L, V_AL, V_RM, V_TH, V_H, V_B, V_PHI, V_W };
static const char *const GKERN[] = { "A = a^2", GL_OHNE, NULL };
static const lvar_t VKERNS[] = { V_N, V_I, V_S, V_LFE, V_MUR, V_KA, V_BA, V_HA, V_A, V_LM,
                                 V_L, V_L0, V_K, V_MUE, V_AL, V_RM, V_RMFE, V_RML, V_TH, V_PHI, V_B, V_HFE, V_HL, V_W, V_SPALT_HILF };
static const char *const GKERNS[] = { "A = a^2", GL_SPALT, NULL };
static const lvar_t VDOP[] = { { "l", "m", "Leitungslaenge l (m)", 0, 0, 0 }, { "a", "m", "Abstand a (Mitte)", 0, 0, 0 },
                               { "d", "m", "Leiterdurchmesser d", 0, 0, 0 }, { "r", "m", "oder Radius r", 0, 0, 0 }, V_MUR1,
                               { "L", "H", "L gesamt (H)", 0, 0, 0 }, { "La", "H", "L aussen (H)", 0, 0, 0 },
                               { "Li", "H", "L innen (H)", 0, 0, 0 }, { "L'", "H/m", "Belag L' (H/m)", 0, 0, 0 },
                               V_HILF("ln(a/r)", "") };
static const char *const GDOP[] = { "d = 2*r", "{ln(a/r)} = ln(a/r)", "La = mu0*mur*l*{ln(a/r)}/pi", "Li = mu0*l/(4*pi)",
                                    "L = La + Li", "{L'} = L/l", NULL };
static const lvar_t VKOAX[] = { { "l", "m", "Kabellaenge l (m)", 0, 0, 0 }, { "D", "m", "Aussenleiter innen D", 0, 0, 0 },
                                { "d", "m", "Innenleiter d", 0, 0, 0 }, V_MUR1,
                                { "L", "H", "L gesamt (H)", 0, 0, 0 }, { "La", "H", "L aussen (H)", 0, 0, 0 },
                                { "Li", "H", "L innen (H)", 0, 0, 0 }, { "L'", "H/m", "Belag L' (H/m)", 0, 0, 0 },
                                V_HILF("ln(D/d)", "") };
static const char *const GKOAX[] = { "{ln(D/d)} = ln(D/d)", "La = mu0*mur*l*{ln(D/d)}/(2*pi)", "Li = mu0*l/(8*pi)",
                                     "L = La + Li", "{L'} = L/l", NULL };

typedef struct {
    const char *titel, *h1, *h2;
    const lvar_t *var; int nv;
    const char *const *gl;
    const char *formel[6];
} lspec_t;
static const lspec_t SPEC[LS_ANZAHL - LS_SPULE_ERSTE] = {
    { "Zylinderspule", "Luft oder Eisen (mu_r) ohne Spalt", "Bekanntes eintragen, Rest leer",
      VZYL, NEL(VZYL), GZYL,
      { "L = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "l" FR_ZU "   A = " FR_AUF "pi*d^2" FR_STRICH "4" FR_ZU,
        "Rm = " FR_AUF "l" FR_STRICH "mu0*mur*A" FR_ZU "   L = " FR_AUF "N^2" FR_STRICH "Rm" FR_ZU " = N^2*AL",
        "H = " FR_AUF "N*I" FR_STRICH "l" FR_ZU "  B = mu0*mur*H  Phi = B*A  L = " FR_AUF "N*Phi" FR_STRICH "I" FR_ZU } },
    { "Zylinderspule + Luftspalt", "Eisenkern lFe mit Luftspalt s", "Bekanntes eintragen, Rest leer",
      VZYLS, NEL(VZYLS), GZYLS, { F_SPALT1, F_SPALT2, F_SPALT3, F_SPALT4 } },
    { "Ringspule (Toroid)", "Da und Di, oder dm, oder l = lm", "Kern rund: d; eckig: h (b aus Da, Di)",
      VRING, NEL(VRING), GRING,
      { "L = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "lm" FR_ZU "   lm = pi*dm = 2*pi*rm",
        "dm = " FR_AUF "Da + Di" FR_STRICH "2" FR_ZU "   A = " FR_AUF "pi*d^2" FR_STRICH "4" FR_ZU " oder A = h*b",
        "Rm = " FR_AUF "lm" FR_STRICH "mu0*mur*A" FR_ZU "   L = " FR_AUF "N^2" FR_STRICH "Rm" FR_ZU } },
    { "Ringspule + Luftspalt", "z.B. N=1000, lFe=5c, mur=2000,", "L/L0 = 0.5  ->  s gesucht",
      VRINGS, NEL(VRINGS), GRINGS, { F_SPALT1, F_SPALT2, F_SPALT3, F_SPALT4, "lm = pi*dm = lFe + s" } },
    { "Eisenkern (quadratisch)", "Kern a*a; l direkt oder aus", "Aussenmassen ba, ha und a",
      VKERN, NEL(VKERN), GKERN,
      { "L = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "l" FR_ZU "   A = a^2",
        "l = 2*(ba - a) + 2*(ha - a)  (Mitte des Kerns)",
        "Rm = " FR_AUF "l" FR_STRICH "mu0*mur*A" FR_ZU "   L = " FR_AUF "N^2" FR_STRICH "Rm" FR_ZU } },
    { "Eisenkern + Luftspalt", "Kern a*a, Spalt s", "lFe direkt oder aus ba, ha, a",
      VKERNS, NEL(VKERNS), GKERNS, { F_SPALT1, F_SPALT2, F_SPALT3, F_SPALT4, "A = a^2   lm = 2*(ba-a) + 2*(ha-a) = lFe + s" } },
    { "Doppelleitung", "zwei parallele Leiter, Hin+Rueck", "a = Mittenabstand, r = d/2",
      VDOP, NEL(VDOP), GDOP,
      { "L = " FR_AUF "mu0*l" FR_STRICH "pi" FR_ZU "*(mur*ln" FR_AUF "a" FR_STRICH "r" FR_ZU " + " FR_AUF "1" FR_STRICH "4" FR_ZU ")",
        "La = " FR_AUF "mu0*mur*l" FR_STRICH "pi" FR_ZU "*ln" FR_AUF "a" FR_STRICH "r" FR_ZU "  (Feld aussen)",
        "Li = " FR_AUF "mu0*l" FR_STRICH "4*pi" FR_ZU "  (Feld in beiden Leitern)",
        "Ohne Innenfeld (duenne Leiter, hohe f): L = La" } },
    { "Koaxialkabel", "D = Innendurchm. Aussenleiter", "d = Durchmesser Innenleiter",
      VKOAX, NEL(VKOAX), GKOAX,
      { "L = " FR_AUF "mu0*l" FR_STRICH "2*pi" FR_ZU "*(mur*ln" FR_AUF "D" FR_STRICH "d" FR_ZU " + " FR_AUF "1" FR_STRICH "4" FR_ZU ")",
        "La = " FR_AUF "mu0*mur*l" FR_STRICH "2*pi" FR_ZU "*ln" FR_AUF "D" FR_STRICH "d" FR_ZU "  (Feld im Dielektrikum)",
        "Li = " FR_AUF "mu0*l" FR_STRICH "8*pi" FR_ZU "  (Feld im Innenleiter)",
        "Ohne Innenfeld (hohe f, Skineffekt): L = La" } },
};

#define MAXGLS 32
static lvar_t SPV[LS_ANZAHL - LS_SPULE_ERSTE][LMAXV];
static lgl_t SPG[LS_ANZAHL - LS_SPULE_ERSTE][MAXGLS];
static lsys_t SPS[LS_ANZAHL - LS_SPULE_ERSTE];
static int GEBAUT = 0;
static const char *BAUFEHLER = NULL;

static const struct { const char *n; double w; } KONSTANTEN[] = {
    { "mu0", MU0 }, { "pi", PI_ }, { "2", 2 }, { "4", 4 }, { "8", 8 },
};

static void b_leer(const char **p) { while (**p == ' ') (*p)++; }
/* Namen lesen: Buchstaben, Ziffern, _ und ' oder alles in {} */
static int b_token(const char **p, const char **n, int *len)
{
    b_leer(p);
    const char *s = *p;
    if (*s == '{') {
        const char *e = strchr(s, '}');
        if (!e) return 0;
        *n = s + 1; *len = (int)(e - s - 1); *p = e + 1;
        return *len > 0;
    }
    while ((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9') || *s == '_' || *s == '\'') s++;
    *n = *p; *len = (int)(s - *p); *p = s;
    return *len > 0;
}
/* Index der Groesse mit diesem Namen; Konstanten werden bei Bedarf angehaengt */
static int b_name(lsys_t *S, lvar_t *V, const char *n, int len)
{
    for (int i = 0; i < S->nv; i++) if ((int)strlen(V[i].name) == len && !strncmp(V[i].name, n, len)) return i;
    for (int k = 0; k < NEL(KONSTANTEN); k++)
        if ((int)strlen(KONSTANTEN[k].n) == len && !strncmp(KONSTANTEN[k].n, n, len)) {
            if (S->nv >= LMAXV) return -1;
            lvar_t c = { KONSTANTEN[k].n, "", NULL, LV_KONST, 0, KONSTANTEN[k].w };
            V[S->nv] = c;
            return S->nv++;
        }
    return -1;
}
static int b_var(lsys_t *S, lvar_t *V, const char **p, lgl_t *g, int *k, int e)
{
    const char *n; int len;
    if (*k >= 9 || !b_token(p, &n, &len)) return 1;
    int i = b_name(S, V, n, len);
    if (i < 0) return 1;
    g->v[*k] = (signed char)i; g->e[*k] = (signed char)e; (*k)++;
    return 0;
}
/* eine Text-Gleichung in lgl_t uebersetzen; 0 = ok */
static int b_gleichung(lsys_t *S, lvar_t *V, const char *t, lgl_t *g)
{
    memset(g->v, -1, sizeof g->v); memset(g->e, 0, sizeof g->e); g->typ = LG_PRODUKT;
    const char *p = t;
    int k = 0;
    if (b_var(S, V, &p, g, &k, 1)) return 1;
    b_leer(&p);
    if (*p++ != '=') return 1;
    b_leer(&p);
    if (!strncmp(p, "ln(", 3)) {                     /* y = ln(a/b) */
        g->typ = LG_LN; p += 3;
        if (b_var(S, V, &p, g, &k, 1)) return 1;
        if (*p++ != '/') return 1;
        if (b_var(S, V, &p, g, &k, 1)) return 1;
        return *p != ')';
    }
    if (strchr(p, '+')) {                             /* y = a + b + ... */
        g->typ = LG_SUMME;
        for (;;) {
            if (b_var(S, V, &p, g, &k, 1)) return 1;
            b_leer(&p);
            if (*p == '+') { p++; continue; }
            return *p != 0;
        }
    }
    int nenner = 0, gruppe = 0;                       /* y = a*b^2/(c*d) */
    for (;;) {
        b_leer(&p);
        if (*p == '(') { gruppe = 1; p++; continue; }
        const char *n; int len;
        if (!b_token(&p, &n, &len)) return 1;
        int pot = 1;
        if (p[0] == '^' && p[1] == '2') { pot = 2; p += 2; }
        if (!(len == 1 && n[0] == '1')) {
            int i = b_name(S, V, n, len);
            if (i < 0 || k >= 9) return 1;
            g->v[k] = (signed char)i; g->e[k++] = (signed char)(nenner ? pot : -pot);
        }
        b_leer(&p);
        if (*p == ')') { gruppe = 0; p++; b_leer(&p); }
        if (*p == 0) return 0;
        if (*p == '*') { if (!gruppe) nenner = 0; }
        else if (*p == '/') nenner = 1;
        else return 1;
        p++;
    }
}
static void l_bauen(void)
{
    if (GEBAUT) return;
    GEBAUT = 1;
    for (int s = 0; s < NEL(SPEC); s++) {
        const lspec_t *sp = &SPEC[s];
        lsys_t *S = &SPS[s];
        lvar_t *V = SPV[s];
        memset(S, 0, sizeof *S);
        S->titel = sp->titel; S->h1 = sp->h1; S->h2 = sp->h2; S->spaet = 1;
        for (int i = 0; i < 6; i++) S->formel[i] = sp->formel[i];
        int nv = sp->nv < LMAXV ? sp->nv : LMAXV;
        if (sp->nv > LMAXV && !BAUFEHLER) BAUFEHLER = sp->titel;
        memcpy(V, sp->var, (size_t)nv * sizeof *V);
        S->nv = nv; S->var = V; S->gl = SPG[s];
        int ng = 0;
        for (const char *const *t = sp->gl; *t; t++) {
            if (ng >= MAXGLS || b_gleichung(S, V, *t, &SPG[s][ng])) { if (!BAUFEHLER) BAUFEHLER = *t; continue; }
            ng++;
        }
        S->ng = ng;
    }
}
const char *l_baufehler(void) { l_bauen(); return BAUFEHLER; }
const lsys_t *l_system(int nr)
{
    if (nr >= LS_SPULE_ERSTE && nr < LS_ANZAHL) { l_bauen(); return &SPS[nr - LS_SPULE_ERSTE]; }
    return (nr >= 0 && nr < LS_SPULE_ERSTE) ? &SYS[nr] : NULL;
}

static double LW[LMAXV];
static int LB[LMAXV];

/* Wert einer Groesse, wie er in die Gleichung eingeht (Winkel -> sin) */
static double lzahl(const lsys_t *S, int i) { return S->var[i].art == LV_SIN ? sind(LW[i]) : LW[i]; }

/* Wert mit Einheit anzeigen */
static void lwert(const lvar_t *v, double x)
{
    switch (v->art) {
    case LV_FLAECHE: sn(x * 1e4); sa(" cm^2"); break;
    case LV_SIN: sn(x); break;
    case LV_SCHLICHT: sn(x); if (v->einheit[0]) { sa(" "); sa(v->einheit); } break;
    case LV_KONST: sn(x); break;
    default: sv(x, v->einheit);
    }
}

/* Hochzahl der Groesse j, wenn man nach k aufloest: k^|ek| = Produkt v_j^r */
static int l_r(const lgl_t *g, int j, int ek) { return -g->e[j] * (ek > 0 ? 1 : -1); }

/* Zaehler (sg = 1) oder Nenner (sg = -1) als Text, werte = 1: Zahlen statt Namen */
static int l_teil(const lsys_t *S, const lgl_t *g, int k, int ek, int sg, int werte)
{
    int n = 0;
    for (int j = 0; j < 10 && g->v[j] >= 0; j++) {
        if (g->v[j] == k) continue;
        int r = l_r(g, j, ek);
        if ((r > 0) != (sg > 0)) continue;
        if (n++) sa("*");
        int p = r < 0 ? -r : r;
        const lvar_t *v = &S->var[g->v[j]];
        if (v->art == LV_SIN) { sa("sin("); if (werte) sn(LW[g->v[j]]); else sa(v->name); sa(")"); }
        else if (werte) {
            int klammer = p == 2 && v->art != LV_KONST && v->einheit[0];   /* (15 mm)^2 */
            if (klammer) sa("(");
            lwert(v, LW[g->v[j]]);
            if (klammer) sa(")");
        } else sa(v->name);
        if (p == 2) sa("^2");
    }
    return n;
}
static int l_zaehle(const lgl_t *g, int k, int ek, int sg)
{
    int n = 0;
    for (int j = 0; j < 10 && g->v[j] >= 0; j++) if (g->v[j] != k && ((l_r(g, j, ek) > 0) == (sg > 0))) n++;
    return n;
}
static void l_term(const lsys_t *S, const lgl_t *g, int k, int ek, int werte)
{
    int a2 = ek == 2 || ek == -2;
    int nn = l_zaehle(g, k, ek, -1);
    if (a2) sa("sqrt(");
    if (nn) fa();
    if (!l_teil(S, g, k, ek, 1, werte)) sa("1");
    if (nn) { fm(); l_teil(S, g, k, ek, -1, werte); fz(); }
    if (a2) sa(")");
}

/* Gleichung g nach der Groesse k aufloesen und Rechenweg ausgeben. 0 = ok */
static int l_loese(out_t *o, const lsys_t *S, const lgl_t *g, int jk)
{
    int k = g->v[jk], ek = g->e[jk];
    double prod = 1;
    for (int j = 0; j < 10 && g->v[j] >= 0; j++) {
        if (j == jk) continue;
        double x = lzahl(S, g->v[j]);
        int r = l_r(g, j, ek);
        if (r < 0 && x == 0) return 1;           /* Division durch 0 */
        prod *= pw(x, r);
    }
    double x = prod;
    if (ek == 2 || ek == -2) { if (prod < 0) return 1; x = m_sqrt(prod); }
    if (!(eabs(x) < 1e100)) return 1;            /* unendlich/unsinnig gross: Angaben passen nicht */
    const lvar_t *v = &S->var[k];
    sb0();
    if (v->art == LV_SIN) { sa("sin("); sa(v->name); sa(")"); } else sa(v->name);
    sa(" = "); l_term(S, g, k, ek, 0); emit(o, L_FORMULA);
    sb0(); sa("   = "); l_term(S, g, k, ek, 1); sa(" = ");
    if (v->art == LV_SIN) {
        sn(x); emit(o, L_TEXT);
        if (x > 1.000001 || x < -1.000001) { put(o, L_RESULT, "sin > 1: Angaben passen nicht."); return 1; }
        LW[k] = asind(x);
        sb0(); sa(v->name); sa(" = "); grad(LW[k]); emit(o, L_RESULT);
    } else {
        LW[k] = x;
        lwert(v, x); emit(o, L_RESULT);
    }
    LB[k] = 1;
    return 0;
}

/* Summe v0 = v1 + v2 + ... nach der Groesse an Stelle jk aufloesen */
static int l_summe(out_t *o, const lsys_t *S, const lgl_t *g, int jk)
{
    int k = g->v[jk];
    const lvar_t *v = &S->var[k];
    double x = jk == 0 ? 0 : LW[g->v[0]];
    for (int werte = 0; werte < 2; werte++) {
        sb0();
        if (werte) sa("   = "); else { sa(v->name); sa(" = "); }
        int n = 0;
        if (jk != 0) { if (werte) lwert(&S->var[g->v[0]], LW[g->v[0]]); else sa(S->var[g->v[0]].name); n++; }
        for (int j = 1; j < 10 && g->v[j] >= 0; j++) {
            if (j == jk) continue;
            if (n++) sa(jk == 0 ? " + " : " - ");
            if (werte) lwert(&S->var[g->v[j]], LW[g->v[j]]); else sa(S->var[g->v[j]].name);
            if (werte) x += jk == 0 ? LW[g->v[j]] : -LW[g->v[j]];
        }
        if (!werte) { emit(o, L_FORMULA); continue; }
        if (!(eabs(x) < 1e100)) return 1;
        sa(" = "); lwert(v, x); emit(o, L_RESULT);
    }
    if (x < 0) put(o, L_INFO, "Achtung: negativ - Angaben passen nicht.");
    LW[k] = x; LB[k] = 1;
    return 0;
}

/* y = ln(a/b) nach y, a oder b aufloesen */
static int l_ln(out_t *o, const lsys_t *S, const lgl_t *g, int jk)
{
    int y = g->v[0], a = g->v[1], b = g->v[2];
    const lvar_t *vy = &S->var[y], *va = &S->var[a], *vb = &S->var[b];
    double x;
    if (!(eabs(LW[y]) < 200) && jk != 0) return 1;   /* e^200 waere unsinnig gross */
    if (jk == 0) {
        if (LW[b] == 0 || LW[a] / LW[b] <= 0) return 1;
        x = m_ln(LW[a] / LW[b]);
        sb0(); sa(vy->name); sa(" = ln"); fa(); lwert(va, LW[a]); fm(); lwert(vb, LW[b]); fz(); sa(" = "); sn(x); emit(o, L_RESULT);
        LW[y] = x;
    } else if (jk == 1) {
        x = LW[b] * m_exp(LW[y]);
        sb0(); sa(va->name); sa(" = "); sa(vb->name); sa("*e^"); sa(vy->name); emit(o, L_FORMULA);
        sb0(); sa("   = "); lwert(vb, LW[b]); sa("*e^"); sn(LW[y]); sa(" = "); lwert(va, x); emit(o, L_RESULT);
        LW[a] = x;
    } else {
        x = LW[a] / m_exp(LW[y]);
        sb0(); sa(vb->name); sa(" = "); fa(); sa(va->name); fm(); sa("e^"); sa(vy->name); fz(); emit(o, L_FORMULA);
        sb0(); sa("   = "); fa(); lwert(va, LW[a]); fm(); sa("e^"); sn(LW[y]); fz(); sa(" = "); lwert(vb, x); emit(o, L_RESULT);
        LW[b] = x;
    }
    LB[g->v[jk]] = 1;
    return 0;
}

static int l_index(const lsys_t *S, const char *name)
{
    for (int i = 0; i < S->nv; i++) if (!strcmp(S->var[i].name, name)) return i;
    return -1;
}

int l_rechne(out_t *o, int nr, const double *wert, const int *bekannt)
{
    const lsys_t *S = l_system(nr);
    if (!S) return 1;
    put(o, L_HEAD, "Gegeben");
    int ngeg = 0;
    for (int i = 0; i < S->nv; i++) {
        const lvar_t *v = &S->var[i];
        LB[i] = 0; LW[i] = 0;
        if (v->art == LV_KONST) { LW[i] = v->wert; LB[i] = 1; continue; }
        if (bekannt[i]) { LW[i] = wert[i]; LB[i] = 1; }
        else if (v->wert != 0 && !S->spaet) {
            LW[i] = v->wert; LB[i] = 1;
            sb0(); sa(v->name); sa(" = "); lwert(v, v->wert); sa(" angenommen (Feld leer)"); emit(o, L_INFO);
            continue;
        } else continue;
        ngeg++;
        sb0(); sa(v->name); sa(" = "); lwert(v, LW[i]); if (v->art == LV_SIN) sa(" Grad"); emit(o, L_TEXT);
    }
    if (!ngeg) { put(o, L_RESULT, "Nichts eingegeben."); return 1; }
    if (S->formel[0]) {
        put(o, L_HEAD, "Formeln");
        for (int i = 0; i < 6 && S->formel[i]; i++) put(o, L_FORMULA, S->formel[i]);
    }
    put(o, L_HEAD, "Rechenweg");
    /* Ringkern: Aussen- und Innendurchmesser -> mittlerer Durchmesser und Kernquerschnitt */
    int iDa = l_index(S, "Da"), iDi = l_index(S, "Di");
    if (iDa >= 0 && iDi >= 0 && LB[iDa] && LB[iDi]) {
        int idm = l_index(S, "dm"), id = l_index(S, "d"), ih = l_index(S, "h"), ib = l_index(S, "b"), iA = l_index(S, "A");
        put(o, L_INFO, "Ringkern: Mitte und Querschnitt aus Da, Di");
        if (idm >= 0 && !LB[idm]) {
            LW[idm] = (LW[iDa] + LW[iDi]) / 2; LB[idm] = 1;
            sb0(); sa("dm = "); fa(); sa("Da + Di"); fm(); sa("2"); fz(); sa(" = "); sv(LW[idm], "m"); emit(o, L_RESULT);
        }
        if (ih >= 0 && ib >= 0 && LB[ih]) {
            if (!LB[ib]) {
                LW[ib] = (LW[iDa] - LW[iDi]) / 2; LB[ib] = 1;
                sb0(); sa("b = "); fa(); sa("Da - Di"); fm(); sa("2"); fz(); sa(" = "); sv(LW[ib], "m"); sa(" (Kern eckig)"); emit(o, L_RESULT);
            }
        } else if (id >= 0 && !LB[id] && !(iA >= 0 && LB[iA])) {
            LW[id] = (LW[iDa] - LW[iDi]) / 2; LB[id] = 1;
            sb0(); sa("d = "); fa(); sa("Da - Di"); fm(); sa("2"); fz(); sa(" = "); sv(LW[id], "m"); sa(" (Kern rund)"); emit(o, L_RESULT);
        }
    }
    /* Rechteck-Kern: mittlere Feldlinienlaenge aus Aussenmassen und Schenkelbreite a */
    int iba = l_index(S, "ba"), iha = l_index(S, "ha"), ia = l_index(S, "a");
    if (iba >= 0 && iha >= 0 && ia >= 0 && LB[iba] && LB[iha] && LB[ia]) {
        int il = l_index(S, "lm");
        if (il < 0) il = l_index(S, "l");
        if (il >= 0 && !LB[il]) {
            LW[il] = 2 * (LW[iba] - LW[ia]) + 2 * (LW[iha] - LW[ia]); LB[il] = 1;
            sb0(); sa(S->var[il].name); sa(" = 2*(ba - a) + 2*(ha - a)"); emit(o, L_FORMULA);
            sb0(); sa("   = 2*("); sv(LW[iba], "m"); sa(" - "); sv(LW[ia], "m"); sa(") + 2*("); sv(LW[iha], "m"); sa(" - ");
            sv(LW[ia], "m"); sa(") = "); sv(LW[il], "m"); emit(o, L_RESULT);
        }
    }
    int fehler = 0;
    for (int runde = 0; runde < 40; runde++) {
        int weiter = 0;
        for (int gi = 0; gi < S->ng; gi++) {
            const lgl_t *g = &S->gl[gi];
            int offen = 0, jk = -1;
            for (int j = 0; j < 10 && g->v[j] >= 0; j++) if (!LB[g->v[j]]) { offen++; jk = j; }
            if (offen != 1) continue;
            int r = g->typ == LG_SUMME ? l_summe(o, S, g, jk) : g->typ == LG_LN ? l_ln(o, S, g, jk) : l_loese(o, S, g, jk);
            if (r) { fehler = 1; continue; }
            weiter = 1;
        }
        if (!weiter && S->spaet) {      /* Vorgabe (z.B. mu_r = 1) erst jetzt nehmen */
            for (int i = 0; i < S->nv; i++) {
                const lvar_t *v = &S->var[i];
                if (v->art == LV_KONST || LB[i] || v->wert == 0) continue;
                LW[i] = v->wert; LB[i] = 1; weiter = 1;
                sb0(); sa(v->name); sa(" = "); lwert(v, v->wert); sa(" angenommen (Feld leer)"); emit(o, L_INFO);
                break;
            }
        }
        if (!weiter) break;
    }
    if (fehler) put(o, L_INFO, "Eine Gleichung ging nicht (durch 0 oder Werte unsinnig).");
    /* Probe: passen ueberbestimmte Angaben zusammen? */
    for (int gi = 0; gi < S->ng; gi++) {
        const lgl_t *g = &S->gl[gi];
        double p = 1; int ok = 1;
        for (int j = 0; j < 10 && g->v[j] >= 0; j++) {
            double x = lzahl(S, g->v[j]);
            if (!LB[g->v[j]] || x == 0) { ok = 0; break; }
            if (g->typ == LG_PRODUKT) p *= pw(x, g->e[j]);
        }
        if (ok && g->typ == LG_SUMME) {
            double sum = 0;
            for (int j = 1; j < 10 && g->v[j] >= 0; j++) sum += LW[g->v[j]];
            p = sum / LW[g->v[0]];
        } else if (ok && g->typ == LG_LN) {
            double q = LW[g->v[1]] / LW[g->v[2]];
            double y = LW[g->v[0]];
            p = q > 0 ? 1 + (m_ln(q) - y) / (eabs(y) > 1 ? eabs(y) : 1) : 0;
        }
        if (ok && eabs(p - 1) > 0.03) {
            sb0(); sa("Achtung: Angaben widersprechen sich bei ");
            sa(S->var[g->v[0]].name); emit(o, L_INFO);
        }
    }
    put(o, L_HEAD, "Ergebnis");
    int offen = 0;
    for (int i = 0; i < S->nv; i++) {
        const lvar_t *v = &S->var[i];
        if (v->art == LV_KONST || v->art == LV_HILFE) continue;
        sb0(); sa(v->name); sa(" = ");
        if (LB[i]) { lwert(v, LW[i]); if (v->art == LV_SIN) sa(" Grad"); emit(o, L_TEXT); }
        else { offen++; sa("?"); emit(o, L_INFO); }
    }
    if (offen) put(o, L_INFO, "? = mit diesen Angaben nicht bestimmbar");
    return offen ? 1 : 0;
}

static double interp(const double *x, const double *y, int n, double v)
{
    if (v <= x[0]) return y[0];
    for (int i = 1; i < n; i++)
        if (v <= x[i]) return y[i - 1] + (y[i] - y[i - 1]) * (v - x[i - 1]) / (x[i] - x[i - 1]);
    return y[n - 1];
}
static const char *SORTE[NSORTEN] = { "M800-50A", "M700-50A", "M530-50A", "M400-50A", "M350-50A", "M330-50A" };
static const double P16[NSORTEN] = { 8.0, 6.85, 5.4, 4.45, 3.9, 3.45 };   /* W/kg bei 1.6 T (Diagramm) */
const char *sorte_name(int s) { return (s >= 0 && s < NSORTEN) ? SORTE[s] : "?"; }
/* Kurven des Diagramms verlaufen fast wie B^1.95 */
double sorte_pfe(int s, double B)
{
    if (s < 0 || s >= NSORTEN || B <= 0) return 0;
    return P16[s] * m_pow(B / 1.6, 1.95);
}
int et5_blechvergleich(out_t *o, double B)
{
    if (B <= 0) { put(o, L_RESULT, "B > 0 eingeben."); return 1; }
    sb0(); sa("Blechsorten bei B = "); sv(B, "T"); emit(o, L_HEAD);
    put(o, L_INFO, "Werte aus dem Diagramm abgelesen (ca.)");
    put(o, L_HEAD, "Eisenverluste PFe (50 Hz)");
    if (B < 0.5 || B > 1.6) put(o, L_INFO, "Diagramm geht nur von 0.5 bis 1.6 T!");
    int best = 0;
    for (int s = 0; s < NSORTEN; s++) {
        sb0(); sa(sorte_name(s)); sa(": PFe = "); sn(sorte_pfe(s, B)); sa(" W/kg"); emit(o, (s == 0 || s == NSORTEN - 1) ? L_RESULT : L_TEXT);
        if (sorte_pfe(s, B) < sorte_pfe(best, B)) best = s;
    }
    put(o, L_HEAD, "Bewertung");
    sb0(); sa("Kleinste Verluste: "); sa(sorte_name(best)); emit(o, L_TEXT);
    put(o, L_TEXT, "Hoch siliziertes Blech (M330) hat nur etwa");
    put(o, L_TEXT, "die halben Verluste. Fuer einen Netztrafo,");
    put(o, L_TEXT, "der dauernd laeuft, zaehlen die Verluste:");
    put(o, L_RESULT, "-> M330-50A ist besser geeignet.");
    return 0;
}

int et5_eisenverlust(out_t *o, int s, double B, double masse, double V)
{
    if (s < 0 || s >= NSORTEN || B <= 0) { put(o, L_RESULT, "Sorte und B pruefen."); return 1; }
    double p = sorte_pfe(s, B);
    sb0(); sa(sorte_name(s)); sa(" bei B = "); sv(B, "T"); emit(o, L_HEAD);
    sb0(); sa("Verlustziffer aus Diagramm: p = "); sn(p); sa(" W/kg"); emit(o, L_RESULT);
    if (B < 0.5 || B > 1.6) put(o, L_INFO, "Diagramm geht nur von 0.5 bis 1.6 T!");
    if (masse <= 0 && V > 0) {
        masse = 7650 * V;
        put(o, L_FORMULA, "m = rho*V,  rho(Elektroblech) = 7.65 kg/dm^3");
        sb0(); sa("m = 7650 kg/m^3 * "); sn(V); sa(" m^3 = "); sn(masse); sa(" kg"); emit(o, L_TEXT);
    }
    if (masse > 0) {
        put(o, L_FORMULA, "PFe = p*m");
        sb0(); sa("PFe = "); sn(p); sa(" W/kg * "); sn(masse); sa(" kg = "); sv(p * masse, "W"); emit(o, L_RESULT);
    }
    put(o, L_INFO, "PFe = PHyst + PWirbel, steigt etwa mit B^2");
    return 0;
}

int et5_luftspalt(out_t *o, double B, double H, double mur, double lFe, double s, double verh)
{
    put(o, L_HEAD, "Permeabilitaetszahl des Eisens");
    double HFe = 0;
    if (mur <= 0) {
        if (B > 0 && H > 0) HFe = H;
        if (HFe <= 0 || B <= 0) { put(o, L_RESULT, "mu_r oder B mit H (aus der Kennlinie) eingeben."); return 1; }
        mur = B / (MU0 * HFe);
        sb0(); sa("mur = "); fa(); sa("B"); fm(); sa("mu0*H"); fz(); sa(" = "); fa(); sv(B, "T"); fm(); sa("1.2566E-6*"); sv(HFe, "A/m"); fz(); sa(" = "); sn(mur); emit(o, L_RESULT);
    } else {
        sb0(); sa("mur = "); sn(mur); emit(o, L_TEXT);
        if (B > 0) HFe = B / (MU0 * mur);
    }
    if (lFe <= 0) { put(o, L_INFO, "Fuer den Luftspalt fehlt lFe."); return 0; }
    put(o, L_HEAD, "Effektive Permeabilitaet");
    put(o, L_FORMULA, "mueff = " FR_AUF "mur" FR_STRICH "1 + mur*" FR_AUF "s" FR_STRICH "lFe" FR_ZU FR_ZU);
    put(o, L_FORMULA, FR_AUF "1" FR_STRICH "mueff" FR_ZU " = " FR_AUF "1" FR_STRICH "mur" FR_ZU " + " FR_AUF "s" FR_STRICH "lFe" FR_ZU);
    if (verh > 0 && s <= 0) {
        if (verh >= 1) { put(o, L_RESULT, "mu_eff/mu_r muss kleiner 1 sein."); return 1; }
        double me = verh * mur;
        sb0(); sa("mueff = "); sn(verh); sa("*mur = "); sn(me); emit(o, L_TEXT);
        put(o, L_FORMULA, "s = lFe*(" FR_AUF "1" FR_STRICH "mueff" FR_ZU " - " FR_AUF "1" FR_STRICH "mur" FR_ZU ") = " FR_AUF "lFe*(1/v - 1)" FR_STRICH "mur" FR_ZU);
        s = lFe * (1 / verh - 1) / mur;
        sb0(); sa("s = "); fa(); sv(lFe, "m"); sa("*("); sn(1 / verh); sa(" - 1)"); fm(); sn(mur); fz(); sa(" = "); sv(s, "m"); emit(o, L_RESULT);
    } else if (s > 0) {
        double me = mur / (1 + mur * s / lFe);
        sb0(); sa("mueff = "); fa(); sn(mur); fm(); sa("1 + "); sn(mur); sa("*"); fa(); sv(s, "m"); fm(); sv(lFe, "m"); fz(); fz(); sa(" = "); sn(me); emit(o, L_RESULT);
        verh = me / mur;
        sb0(); sa("mueff/mur = "); sn(verh); emit(o, L_TEXT);
    } else { put(o, L_INFO, "s oder mu_eff/mu_r eingeben."); return 0; }
    put(o, L_HEAD, "Benoetigte Feldstaerke");
    sb0(); sa("Faktor = "); fa(); sa("mur"); fm(); sa("mueff"); fz(); sa(" = 1 + mur*"); fa(); sa("s"); fm(); sa("lFe"); fz(); sa(" = "); sn(1 / verh); emit(o, L_RESULT);
    put(o, L_INFO, "So viel mehr Durchflutung braucht der Kern.");
    if (B > 0 && HFe > 0) {
        double thFe = HFe * lFe, thL = B / MU0 * s;
        put(o, L_FORMULA, "Theta = HFe*lFe + " FR_AUF "B" FR_STRICH "mu0" FR_ZU "*s");
        sb0(); sa("Eisen: "); sv(thFe, "A"); sa("  Luft: "); sv(thL, "A"); emit(o, L_TEXT);
        sb0(); sa("Theta = "); sv(thFe + thL, "A"); sa(" statt "); sv(thFe, "A"); emit(o, L_RESULT);
    }
    return 0;
}

/* Verzweigter Kern (Aufgabe 5 der LK-Vorbereitung): Wicklung auf dem linken Schenkel,
 * drei Zweige zwischen oberem und unterem Knoten:
 *   links (mit Wicklung): lL = l3 + 2*l1,  Mitte: lM = l3,  rechts: lR = l3 + 2*l2.
 * Die Kennlinie liest der Nutzer vom Blatt ab: erst H3 bei B3, dann B2 bei H2, dann H1 bei B1.
 * Je nachdem, wie weit die Eingaben reichen, rechnet die Funktion bis zu diesem Schritt. */
int et5_verzweigt(out_t *o, double N, double A, double l1, double l2, double l3, double Phi3,
                  double H3, double B2, double H1)
{
    if (A <= 0 || l1 <= 0 || l2 <= 0 || l3 <= 0 || Phi3 <= 0) { put(o, L_RESULT, "A, l1, l2, l3 und Phi3 eingeben."); return 1; }
    double lL = l3 + 2 * l1, lM = l3, lR = l3 + 2 * l2;
    put(o, L_HEAD, "Zweige (mittlere Laengen)");
    put(o, L_INFO, "Wicklung links; oben/unten je l1 bzw. l2");
    sb0(); sa("links (Wicklung): lL = l3 + 2*l1 = "); sv(lL, "m"); emit(o, L_TEXT);
    sb0(); sa("Mitte: lM = l3 = "); sv(lM, "m"); emit(o, L_TEXT);
    sb0(); sa("rechts: lR = l3 + 2*l2 = "); sv(lR, "m"); emit(o, L_TEXT);
    put(o, L_INFO, "Ersatz: Theta - Rm1 - (Rm3 parallel Rm2)");
    /* Schritt 1: mittlerer Schenkel */
    put(o, L_HEAD, "1. Mittlerer Schenkel");
    double B3 = Phi3 / A;
    sb0(); sa("B3 = Phi3/A = "); sv(Phi3, "Wb"); sa("/"); sn(A * 1e4); sa(" cm^2 = "); sv(B3, "T"); emit(o, L_RESULT);
    if (H3 <= 0) {
        sb0(); sa("-> Lies H3 bei B3 = "); sv(B3, "T"); sa(" ab"); emit(o, L_RESULT);
        put(o, L_INFO, "und trage H3 ein (EXIT, dann wieder hier).");
        return 0;
    }
    double Th3 = H3 * lM, mu3 = B3 / (MU0 * H3), Rm3 = Th3 / Phi3;
    sb0(); sa("H3 = "); sv(H3, "A/m"); emit(o, L_TEXT);
    sb0(); sa("Theta3 = H3*lM = "); sv(Th3, "A"); emit(o, L_RESULT);
    /* Schritt 2: rechter Zweig liegt parallel, gleiche magnetische Spannung */
    put(o, L_HEAD, "2. Rechter Zweig (parallel)");
    put(o, L_INFO, "Gleiche magn. Spannung wie die Mitte:");
    double H2 = Th3 / lR;
    sb0(); sa("H2 = Theta3/lR = "); sv(Th3, "A"); sa("/"); sv(lR, "m"); sa(" = "); sv(H2, "A/m"); emit(o, L_RESULT);
    if (B2 <= 0) {
        sb0(); sa("-> Lies B2 bei H2 = "); sv(H2, "A/m"); sa(" ab"); emit(o, L_RESULT);
        put(o, L_INFO, "(sehr klein, z.B. 0.05 T, aber nicht 0)");
        return 0;
    }
    double Phi2 = B2 * A, mu2 = B2 / (MU0 * H2), Rm2 = Th3 / Phi2;
    sb0(); sa("B2 = "); sv(B2, "T"); emit(o, L_TEXT);
    sb0(); sa("Phi2 = B2*A = "); sv(Phi2, "Wb"); emit(o, L_RESULT);
    /* Schritt 3: linker Zweig fuehrt die Summe */
    put(o, L_HEAD, "3. Linker Zweig (Wicklung)");
    double Phi1 = Phi3 + Phi2, B1 = Phi1 / A;
    sb0(); sa("Phi1 = Phi3 + Phi2 = "); sv(Phi1, "Wb"); emit(o, L_TEXT);
    sb0(); sa("B1 = Phi1/A = "); sv(B1, "T"); emit(o, L_RESULT);
    if (H1 <= 0) {
        sb0(); sa("-> Lies H1 bei B1 = "); sv(B1, "T"); sa(" ab"); emit(o, L_RESULT);
        put(o, L_INFO, "und trage H1 ein (EXIT, dann wieder hier).");
        return 0;
    }
    double Th1 = H1 * lL, mu1 = B1 / (MU0 * H1), Rm1 = Th1 / Phi1;
    sb0(); sa("H1 = "); sv(H1, "A/m"); emit(o, L_TEXT);
    sb0(); sa("Theta1 = H1*lL = "); sv(Th1, "A"); emit(o, L_RESULT);
    put(o, L_HEAD, "4. Durchflutung und Strom");
    double Th = Th1 + Th3;
    put(o, L_FORMULA, "Theta = Theta1 + Theta3 = N*I");
    sb0(); sa("Theta = "); sv(Th1, "A"); sa(" + "); sv(Th3, "A"); sa(" = "); sv(Th, "A"); emit(o, L_RESULT);
    if (N > 0) { sb0(); sa("I = Theta/N = "); sv(Th, "A"); sa("/"); sn(N); sa(" = "); sv(Th / N, "A"); emit(o, L_RESULT); }
    else put(o, L_INFO, "N eingeben fuer den Strom I.");
    put(o, L_HEAD, "5. Rm und mu_r je Zweig");
    put(o, L_FORMULA, "Rm = Theta/Phi      mur = B/(mu0*H)");
    sb0(); sa("Rm1 = "); sv(Rm1, "A/Vs"); sa("   mur1 = "); sn(mu1); emit(o, L_TEXT);
    sb0(); sa("Rm2 = "); sv(Rm2, "A/Vs"); sa("   mur2 = "); sn(mu2); emit(o, L_TEXT);
    sb0(); sa("Rm3 = "); sv(Rm3, "A/Vs"); sa("   mur3 = "); sn(mu3); emit(o, L_TEXT);
    double Rp = Rm2 * Rm3 / (Rm2 + Rm3);
    sb0(); sa("Rges = Rm1 + Rm2*Rm3/(Rm2 + Rm3) = "); sv(Rm1 + Rp, "A/Vs"); emit(o, L_RESULT);
    sb0(); sa("Probe: Theta/Phi1 = "); sv(Th / Phi1, "A/Vs"); emit(o, L_INFO);
    if (B1 > 2.0) put(o, L_INFO, "B1 > 2 T: Eisen ist ueber der Saettigung, Werte pruefen!");
    return 0;
}

int et5_gescherte(out_t *o, double B, double H, double lFe, double mur)
{
    if (B <= 0 || H <= 0) { put(o, L_RESULT, "B und H (mit Luftspalt) eingeben."); return 1; }
    put(o, L_HEAD, "Gescherte Kennlinie (mit Luftspalt)");
    put(o, L_FORMULA, "mueff = " FR_AUF "B" FR_STRICH "mu0*H" FR_ZU);
    double me = B / (MU0 * H);
    sb0(); sa("mueff = "); fa(); sv(B, "T"); fm(); sa("1.2566E-6*"); sv(H, "A/m"); fz(); sa(" = "); sn(me); emit(o, L_RESULT);
    if (lFe > 0) {
        put(o, L_HEAD, "Luftspalt");
        put(o, L_FORMULA, "s = lFe*(" FR_AUF "1" FR_STRICH "mueff" FR_ZU " - " FR_AUF "1" FR_STRICH "mur" FR_ZU ")");
        if (mur <= 0) put(o, L_INFO, "mur >> mueff: 1/mur faellt weg -> s = lFe/mueff");
        double s = lFe * (1 / me - (mur > 0 ? 1 / mur : 0));
        sb0(); sa("s = "); sv(s, "m"); emit(o, L_RESULT);
    }
    return 0;
}

int et5_induktion(out_t *o, double N, int n, const double *t, const double *phi)
{
    if (n < 2 || N <= 0) { put(o, L_RESULT, "N und mindestens 2 Punkte eingeben."); return 1; }
    put(o, L_HEAD, "Induktionsgesetz");
    put(o, L_FORMULA, "u = -N*" FR_AUF "dPhi" FR_STRICH "dt" FR_ZU);
    graf_neu(2, "Induzierte Spannung", "t in ms", "u in V", 1);
    graf_name(0, "u(t)");
    GRAF.np = 0;
    for (int i = 0; i + 1 < n; i++) {
        double dp = phi[i + 1] - phi[i], dt = t[i + 1] - t[i];
        sb0(); sa("Abschnitt "); char c[2] = { (char)('A' + i), 0 }; sa(c); sa(": "); sv(t[i], "s"); sa(" bis "); sv(t[i + 1], "s"); emit(o, L_HEAD);
        if (dt <= 0) { put(o, L_RESULT, "Zeit muss zunehmen."); return 1; }
        double u = -N * dp / dt;
        sb0(); sa("dPhi = "); sv(dp, "Wb"); sa("   dt = "); sv(dt, "s"); emit(o, L_TEXT);
        sb0(); sa("u = -"); sn(N); sa("*"); fa(); sv(dp, "Wb"); fm(); sv(dt, "s"); fz(); sa(" = "); sv(u, "V"); emit(o, L_RESULT);
        if (dp == 0) put(o, L_INFO, "Fluss konstant -> keine Spannung");
        if (GRAF.np + 2 <= GMAXP) {
            GRAF.x[GRAF.np] = t[i] * 1000; GRAF.y[0][GRAF.np++] = u;
            GRAF.x[GRAF.np] = t[i + 1] * 1000; GRAF.y[0][GRAF.np++] = u;
        }
    }
    put(o, L_INFO, "Minus: Lenzsche Regel (wirkt der Ursache");
    put(o, L_INFO, "entgegen). Steigt Phi -> u negativ.");
    put(o, L_INFO, "F1: Graph der Induktionsspannung");
    return 0;
}

int et5_hysterese(out_t *o, double V, double wfl, double f)
{
    put(o, L_HEAD, "Ummagnetisierungsarbeit");
    put(o, L_FORMULA, "WFe = VFe * Flaeche der Hystereseschleife");
    put(o, L_INFO, "Flaeche in T*A/m = Ws/m^3 (Kaestchen zaehlen)");
    double W = V * wfl;
    sb0(); sa("WFe = "); sn(V); sa(" m^3 * "); sn(wfl); sa(" Ws/m^3 = "); sv(W, "Ws"); emit(o, L_RESULT);
    if (f > 0) {
        put(o, L_FORMULA, "PFe = " FR_AUF "WFe" FR_STRICH "T" FR_ZU " = WFe*f");
        sb0(); sa("PFe = "); sv(W, "Ws"); sa(" * "); sn(f); sa(" Hz = "); sv(W * f, "W"); emit(o, L_RESULT);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Mechanik (AB6, AB7)                                                  */
/* ------------------------------------------------------------------ */
static void sm(double v, const char *e) { sn(v); sa(" "); sa(e); }   /* Zahl + Einheit ohne Vorsatz */

int et5_pendel(out_t *o, double m, double l, double dx)
{
    if (m <= 0 || l <= 0 || dx <= 0 || dx >= l) { put(o, L_RESULT, "m, l und dx < l eingeben."); return 1; }
    put(o, L_HEAD, "Hoehe am Umkehrpunkt (Pythagoras)");
    put(o, L_FORMULA, "dh = l - sqrt(l^2 - dx^2)");
    double h = l - m_sqrt(l * l - dx * dx);
    sb0(); sa("dh = "); sm(l, "m"); sa(" - sqrt(("); sm(l, "m"); sa(")^2 - ("); sm(dx, "m"); sa(")^2) = "); sm(h, "m"); emit(o, L_RESULT);
    put(o, L_HEAD, "a) Epot am Umkehrpunkt");
    double E = m * G_ERDE * h;
    put(o, L_FORMULA, "Epot = m*g*dh");
    sb0(); sa("Epot = "); sm(m, "kg"); sa("*9.81 m/s^2*"); sm(h, "m"); sa(" = "); sv(E, "J"); emit(o, L_RESULT);
    put(o, L_HEAD, "b) Ekin im Mittendurchgang");
    put(o, L_INFO, "Energieerhaltung: Epot1 = Ekin2");
    sb0(); sa("Ekin = "); sv(E, "J"); emit(o, L_RESULT);
    put(o, L_FORMULA, "v = sqrt(" FR_AUF "2*Ekin" FR_STRICH "m" FR_ZU ") = sqrt(2*g*dh)");
    sb0(); sa("v = "); sm(m_sqrt(2 * G_ERDE * h), "m/s"); emit(o, L_TEXT);
    return 0;
}

int et5_energie(out_t *o, double m, double h, double v0)
{
    if (m <= 0) { put(o, L_RESULT, "Masse eingeben."); return 1; }
    put(o, L_HEAD, "a) Potenzielle Energie am Start");
    double Ep = m * G_ERDE * h, Ek1 = m * v0 * v0 / 2;
    put(o, L_FORMULA, "Epot = m*g*h");
    sb0(); sa("Epot = "); sm(m, "kg"); sa("*9.81 m/s^2*"); sm(h, "m"); sa(" = "); sv(Ep, "J"); emit(o, L_RESULT);
    if (v0 > 0) { sb0(); sa("Ekin1 = m*v0^2/2 = "); sv(Ek1, "J"); emit(o, L_TEXT); }
    put(o, L_HEAD, "b) Kinetische Energie unten");
    put(o, L_INFO, "Energieerhaltung (ohne Reibung):");
    put(o, L_FORMULA, "Ekin2 = Epot1 + Ekin1");
    sb0(); sa("Ekin2 = "); sv(Ep + Ek1, "J"); emit(o, L_RESULT);
    put(o, L_HEAD, "c) Geschwindigkeit unten");
    put(o, L_FORMULA, "v = sqrt(" FR_AUF "2*Ekin2" FR_STRICH "m" FR_ZU ") = sqrt(v0^2 + 2*g*h)");
    double v = m_sqrt(v0 * v0 + 2 * G_ERDE * h);
    sb0(); sa("v = sqrt("); sn(v0 * v0); sa(" + 2*9.81*"); sn(h); sa(") = "); sm(v, "m/s"); emit(o, L_RESULT);
    sb0(); sa("   = "); sm(v * 3.6, "km/h"); emit(o, L_INFO);
    return 0;
}

int et5_aufzug(out_t *o, double m, double s, double v)
{
    if (m <= 0 || s <= 0) { put(o, L_RESULT, "m und s eingeben."); return 1; }
    put(o, L_HEAD, "a) Verrichtete Arbeit");
    put(o, L_INFO, "Hubarbeit + Beschleunigungsarbeit");
    double Wh = m * G_ERDE * s, Wb = m * v * v / 2, W = Wh + Wb;
    sb0(); sa("Whub = m*g*h = "); sm(m, "kg"); sa("*9.81*"); sm(s, "m"); sa(" = "); sv(Wh, "J"); emit(o, L_TEXT);
    sb0(); sa("Wb = "); fa(); sa("m*v^2"); fm(); sa("2"); fz(); sa(" = "); fa(); sm(m, "kg"); sa("*("); sm(v, "m/s"); sa(")^2"); fm(); sa("2"); fz(); sa(" = "); sv(Wb, "J"); emit(o, L_TEXT);
    sb0(); sa("W = Whub + Wb = "); sv(W, "J"); emit(o, L_RESULT);
    put(o, L_HEAD, "b) Kraft im Zugseil");
    put(o, L_FORMULA, "F = " FR_AUF "W" FR_STRICH "s" FR_ZU);
    double F = W / s;
    sb0(); sa("F = "); fa(); sv(W, "J"); fm(); sm(s, "m"); fz(); sa(" = "); sv(F, "N"); emit(o, L_RESULT);
    put(o, L_HEAD, "c) Beschleunigung");
    put(o, L_FORMULA, "v^2 = 2*a*s  ->  a = " FR_AUF "v^2" FR_STRICH "2*s" FR_ZU);
    double a = v * v / (2 * s);
    sb0(); sa("a = "); fa(); sa("("); sm(v, "m/s"); sa(")^2"); fm(); sa("2*"); sm(s, "m"); fz(); sa(" = "); sm(a, "m/s^2"); emit(o, L_RESULT);
    sb0(); sa("Probe: F = m*(g + a) = "); sv(m * (G_ERDE + a), "N"); emit(o, L_INFO);
    if (a > 0) {
        double t = v / a;
        sb0(); sa("Zeit t = v/a = "); sm(t, "s"); sa("   P = W/t = "); sv(W / t, "W"); emit(o, L_TEXT);
        sb0(); sa("Pmax = F*v = "); sv(F * v, "W"); emit(o, L_TEXT);
    }
    return 0;
}

int et5_ablaufberg(out_t *o, double v0, double h, double sA, double mu)
{
    if (sA <= 0 || h < 0 || h >= sA) { put(o, L_RESULT, "h und sA pruefen (h < sA)."); return 1; }
    put(o, L_HEAD, "Neigung der Ebene");
    double sn_ = h / sA, al = asind(sn_), cs = cosd(al);
    sb0(); sa("sin(alpha) = "); fa(); sa("h"); fm(); sa("sA"); fz(); sa(" = "); sn(sn_); sa("  alpha = "); grad(al); emit(o, L_TEXT);
    sb0(); sa("cos(alpha) = "); sn(cs); emit(o, L_TEXT);
    put(o, L_HEAD, "Geschwindigkeit am Fusspunkt");
    put(o, L_INFO, "Energiebilanz (m kuerzt sich heraus):");
    put(o, L_FORMULA, FR_AUF "v^2" FR_STRICH "2" FR_ZU " = " FR_AUF "v0^2" FR_STRICH "2" FR_ZU " + g*h - mu*g*cos(alpha)*sA");
    double WR = mu * G_ERDE * cs * sA, v2 = v0 * v0 + 2 * G_ERDE * h - 2 * WR;
    sb0(); sa("Reibung je kg: mu*g*cos*sA = "); sn(WR); sa(" J/kg"); emit(o, L_TEXT);
    if (v2 <= 0) { put(o, L_RESULT, "Der Wagen bleibt am Berg stehen."); return 0; }
    double v = m_sqrt(v2);
    sb0(); sa("v = sqrt("); sn(v0 * v0); sa(" + 2*9.81*"); sn(h); sa(" - 2*"); sn(WR); sa(") = "); sm(v, "m/s"); emit(o, L_RESULT);
    sb0(); sa("   = "); sm(v * 3.6, "km/h"); emit(o, L_INFO);
    if (mu > 0) {
        put(o, L_HEAD, "Auslauf im waagerechten Gleis");
        put(o, L_FORMULA, FR_AUF "m*v^2" FR_STRICH "2" FR_ZU " = mu*m*g*s  ->  s = " FR_AUF "v^2" FR_STRICH "2*mu*g" FR_ZU);
        double s = v2 / (2 * mu * G_ERDE);
        sb0(); sa("s = "); fa(); sn(v2); fm(); sa("2*"); sn(mu); sa("*9.81"); fz(); sa(" = "); sm(s, "m"); emit(o, L_RESULT);
    }
    return 0;
}

int et5_steigung(out_t *o, double m, double s, double proz, double t)
{
    if (m <= 0 || s <= 0) { put(o, L_RESULT, "m und s eingeben."); return 1; }
    put(o, L_HEAD, "Hoehe aus der Steigung");
    double al = atand(proz / 100), h = s * sind(al);
    sb0(); sa("tan(alpha) = "); sn(proz / 100); sa("  ->  alpha = "); grad(al); emit(o, L_TEXT);
    put(o, L_FORMULA, "sin(alpha) = " FR_AUF "h" FR_STRICH "s" FR_ZU "  ->  h = s*sin(alpha)");
    sb0(); sa("h = "); sm(s, "m"); sa("*sin("); sn(al); sa(") = "); sm(h, "m"); emit(o, L_RESULT);
    put(o, L_HEAD, "a) Hubarbeit");
    double W = m * G_ERDE * h;
    sb0(); sa("WH = m*g*h = "); sm(m, "kg"); sa("*9.81*"); sm(h, "m"); sa(" = "); sv(W, "J"); emit(o, L_RESULT);
    put(o, L_INFO, "(Loesungsblatt rundet alpha auf 5.7 Grad)");
    if (t > 0) {
        put(o, L_HEAD, "b) Leistung");
        sb0(); sa("P = "); fa(); sa("W"); fm(); sa("t"); fz(); sa(" = "); fa(); sv(W, "J"); fm(); sm(t, "s"); fz(); sa(" = "); sv(W / t, "W"); emit(o, L_RESULT);
    }
    return 0;
}

int et5_wasserkraft(out_t *o, double P, double h, double t, double eta)
{
    if (P <= 0 || h <= 0) { put(o, L_RESULT, "P und h eingeben."); return 1; }
    if (t <= 0) t = 1;
    if (eta > 0 && eta < 1) {
        sb0(); sa("Wasserleistung = P/eta = "); sv(P / eta, "W"); emit(o, L_TEXT);
        P /= eta;
    }
    put(o, L_HEAD, "Arbeit des Wassers");
    put(o, L_FORMULA, "W = P*t = m*g*h  ->  m = " FR_AUF "P*t" FR_STRICH "g*h" FR_ZU);
    double m = P * t / (G_ERDE * h);
    sb0(); sa("m = "); fa(); sv(P, "W"); sa("*"); sm(t, "s"); fm(); sa("9.81*"); sm(h, "m"); fz(); sa(" = "); sm(m, "kg"); emit(o, L_RESULT);
    put(o, L_HEAD, "Volumen (rho = 1000 kg/m^3)");
    sb0(); sa("V = "); fa(); sa("m"); fm(); sa("rho"); fz(); sa(" = "); sm(m / 1000, "m^3"); emit(o, L_RESULT);
    sb0(); sa("   = "); sm(m, "Liter"); sa(" in "); sm(t, "s"); emit(o, L_INFO);
    return 0;
}

int et5_antrieb(out_t *o, int n, double F, double v)
{
    if (n < 1) n = 1;
    put(o, L_HEAD, "Mechanische Leistung P = F*v");
    double vs = v / 3.6;
    sb0(); sa("v = "); fa(); sm(v, "km/h"); fm(); sa("3.6"); fz(); sa(" = "); sm(vs, "m/s"); emit(o, L_TEXT);
    sb0(); sa("P1 = F*v = "); sv(F, "N"); sa("*"); sm(vs, "m/s"); sa(" = "); sv(F * vs, "W"); emit(o, L_RESULT);
    if (n > 1) { sb0(); sa("Pges = "); si(n); sa("*P1 = "); sv(n * F * vs, "W"); emit(o, L_RESULT); }
    return 0;
}

int et5_pumpe(out_t *o, double V, double t, double h, double eta1, double eta2)
{
    if (t <= 0 || h <= 0) { put(o, L_RESULT, "t und h eingeben."); return 1; }
    put(o, L_HEAD, "a) Gesamtwirkungsgrad");
    double eta = (eta1 > 0 ? eta1 : 1) * (eta2 > 0 ? eta2 : 1);
    sb0(); sa("eta = eta1*eta2 = "); sn(eta1); sa("*"); sn(eta2); sa(" = "); sn(eta); sa(" = "); proz(eta); emit(o, L_RESULT);
    put(o, L_HEAD, "b) Leistungsaufnahme des Motors");
    double m = V;   /* 1 Liter Wasser = 1 kg */
    sb0(); sa("m = "); sm(m, "kg"); sa(" (1 l Wasser = 1 kg)"); emit(o, L_TEXT);
    put(o, L_FORMULA, "Pab = " FR_AUF "W" FR_STRICH "t" FR_ZU " = " FR_AUF "m*g*h" FR_STRICH "t" FR_ZU);
    double Pab = m * G_ERDE * h / t;
    sb0(); sa("Pab = "); fa(); sm(m, "kg"); sa("*9.81*"); sm(h, "m"); fm(); sm(t, "s"); fz(); sa(" = "); sv(Pab, "W"); emit(o, L_RESULT);
    put(o, L_FORMULA, "PMotor = Pzu = " FR_AUF "Pab" FR_STRICH "eta" FR_ZU);
    sb0(); sa("Pzu = "); fa(); sv(Pab, "W"); fm(); sn(eta); fz(); sa(" = "); sv(Pab / eta, "W"); emit(o, L_RESULT);
    return 0;
}

/* Wirkungsgrad-Diagramm der Wasserturbine (AB7), Pab in kW */
static const double TP[] = { 0, 20, 40, 60, 80, 100 };
static const double TE[] = { 0, 0.42, 0.7, 0.8, 0.73, 0.6 };

int et5_lastprofil(out_t *o, int n, const double *Pab, const double *eta, const double *t)
{
    double Wzu = 0, Wab = 0;
    put(o, L_HEAD, "a) Leistungsaufnahme je Lastfall");
    put(o, L_FORMULA, "Pzu = " FR_AUF "Pab" FR_STRICH "eta" FR_ZU);
    for (int i = 0; i < n; i++) {
        double e = eta[i];
        if (e <= 0) {
            e = interp(TP, TE, NEL(TP), Pab[i] / 1000);
            sb0(); sa("eta"); si(i + 1); sa(" aus Diagramm (AB7): "); sn(e); emit(o, L_INFO);
        }
        if (e <= 0) { put(o, L_RESULT, "eta = 0: Lastfall pruefen."); return 1; }
        double Pz = Pab[i] / e;
        sb0(); sa("Pzu"); si(i + 1); sa(" = "); fa(); sv(Pab[i], "W"); fm(); sn(e); fz(); sa(" = "); sv(Pz, "W"); emit(o, L_RESULT);
        Wzu += Pz * t[i]; Wab += Pab[i] * t[i];
    }
    put(o, L_HEAD, "b) Aufgenommene Arbeit pro Tag");
    put(o, L_FORMULA, "Wzu = Pzu1*t1 + Pzu2*t2 + ...");
    sb0(); sa("Wzu = "); sv(Wzu, "Wh"); emit(o, L_RESULT);
    put(o, L_HEAD, "c) Abgegebene Arbeit pro Tag");
    sb0(); sa("Wab = "); sv(Wab, "Wh"); emit(o, L_RESULT);
    put(o, L_HEAD, "d) Wirkungsgrad (Tagesmittel)");
    sb0(); sa("eta = "); fa(); sa("Wab"); fm(); sa("Wzu"); fz(); sa(" = "); fa(); sv(Wab, "Wh"); fm(); sv(Wzu, "Wh"); fz(); sa(" = "); sn(Wzu ? Wab / Wzu : 0); emit(o, L_RESULT);
    return 0;
}

int et5_kette(out_t *o, int n, const double *eta, double Pab, double Pzu)
{
    put(o, L_HEAD, "Gesamtwirkungsgrad");
    put(o, L_FORMULA, "eta_ges = eta1*eta2*...*etan");
    double e = 1;
    sb0(); sa("eta_ges = ");
    for (int i = 0; i < n; i++) { if (i) sa("*"); sn(eta[i]); e *= eta[i]; }
    sa(" = "); sn(e); sa(" = "); proz(e); emit(o, L_RESULT);
    put(o, L_INFO, "Nie die Prozentzahlen multiplizieren!");
    if (Pab > 0 && e > 0) { sb0(); sa("Pzu = Pab/eta = "); sv(Pab / e, "W"); sa("  Verlust "); sv(Pab / e - Pab, "W"); emit(o, L_RESULT); }
    else if (Pzu > 0) { sb0(); sa("Pab = Pzu*eta = "); sv(Pzu * e, "W"); sa("  Verlust "); sv(Pzu - Pzu * e, "W"); emit(o, L_RESULT); }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Theorie (Fragen zum Text, Werkstoffe, Magnetkreis) und Formeln       */
/* ------------------------------------------------------------------ */
typedef struct { const char *titel; const char *const *z; } seite_t;
static const char *const T0[] = {
    "H1. Zentrale Eigenschaft eines Magneten",
    "TZieht ferromagnetische Stoffe (Eisen, Nickel,",
    "TKobalt) an. Jeder Magnet hat Nord- und Suedpol.",
    "TGleiche Pole stossen sich ab, ungleiche ziehen",
    "Tsich an. Pole lassen sich nicht trennen.",
    "H2. Darstellung magnetischer Felder",
    "TDurch Feldlinien: geschlossene Linien, aussen",
    "Tvom Nord- zum Suedpol, innen von S nach N.",
    "TDichte der Linien = Staerke des Feldes.",
    "ISichtbar mit Eisenfeilspaenen oder Kompass.",
    "H3. Strom und Magnetfeld",
    "TJeder Strom erzeugt ein Magnetfeld: konzen-",
    "Ttrische Kreise um den Leiter (Rechte-Hand-",
    "Tbzw. Korkenzieherregel). Eine Spule buendelt",
    "Tdas Feld. Ein sich aenderndes Magnetfeld",
    "Tinduziert umgekehrt eine Spannung.",
    "H5. Magnetischer Fluss",
    "TGesamtheit der Feldlinien durch eine Flaeche:",
    "FPhi = B*A    [Phi] = Wb = Vs",
    NULL };
static const char *const T1[] = {
    "H4. Groessen des Magnetfeldes",
    "FTheta = I*N        [A]     Durchflutung",
    "FH = I*N/l          [A/m]   Feldstaerke",
    "FB = Phi/A = mu*H   [T = Vs/m^2] Flussdichte",
    "FPhi = B*A          [Wb = Vs] magn. Fluss",
    "Fmu = mu0*mur       [Vs/(Am) = H/m]",
    "Fmu0 = 4*pi*10^-7 Vs/(Am) = 1.257E-6 H/m",
    "FL = N*Phi/I        [H = Vs/A] Induktivitaet",
    "FWmag = L*I^2/2     [J = Ws]",
    "H6. Induktivitaet",
    "TGibt an, wie viel Windungsfluss N*Phi eine",
    "TSpule je Ampere erzeugt. Sie haengt von N^2,",
    "TKernwerkstoff (mur), Querschnitt A und Laenge",
    "Tl ab: L = N^2*mu0*mur*A/l. Sie bestimmt die",
    "TSelbstinduktion u = L*di/dt und die Energie.",
    "H7. Flussdichte beeinflussen",
    "TStrom I oder Windungszahl N erhoehen, Feld-",
    "Tlinienlaenge l verkuerzen, Eisenkern (grosses",
    "Tmur) einsetzen, Luftspalt vermeiden.",
    NULL };
static const char *const T2[] = {
    "H8. Stoffe im Magnetfeld",
    "Tdiamagnetisch: mur etwas < 1 (Kupfer, Wasser)",
    "T  schwaechen das Feld minimal",
    "Tparamagnetisch: mur etwas > 1 (Aluminium,",
    "T  Luft, Platin) verstaerken minimal",
    "Tferromagnetisch: mur >> 1 (Eisen, Nickel,",
    "T  Kobalt) verstaerken stark, Saettigung,",
    "T  Hysterese, mur haengt von H ab",
    "H9. B-H-Zusammenhang",
    "TMagnetisierungskennlinie B = f(H) (Neukurve).",
    "TNach einem vollen Ummagnetisierungszyklus:",
    "THystereseschleife. Wichtige Punkte:",
    "T- Saettigung Bs: B steigt kaum noch",
    "T- Remanenz Br: B, das bei H = 0 bleibt",
    "T- Koerzitivfeldstaerke Hc: H fuer B = 0",
    "IFlaeche der Schleife = Verlustarbeit je m^3",
    NULL };
static const char *const T3[] = {
    "H10. Wann wirkt eine Kraft auf den Leiter?",
    "TWenn Strom durch den Leiter fliesst und er",
    "Tnicht parallel zu den Feldlinien liegt.",
    "H11. Wovon haengt die Kraft ab?",
    "FF = B*I*l*z*sin(alpha)",
    "TFlussdichte B, Strom I, wirksame Leiterlaenge",
    "Tl, Anzahl der Leiter z, Winkel alpha.",
    "H12. Wann wirkt keine Kraft?",
    "TLeiter parallel zu den Feldlinien (alpha = 0),",
    "Tkein Strom oder kein Feld.",
    "H13. Kraft auf bewegte Ladungen",
    "TLorentzkraft: F = q*v*B*sin(alpha)",
    "IRichtung: Linke-Hand-Regel / UVW-Regel",
    "IKraft zwischen 2 Leitern: F = mu0*I1*I2*l/(2pi r)",
    "Igleiche Richtung: Anziehung, entgegen: Abstossung",
    NULL };
static const char *const T4[] = {
    "HWeichmagnetische Werkstoffe",
    "Tschmale Hystereseschleife, kleines Hc, kleine",
    "TUmmagnetisierungsverluste:",
    "T- Elektroblech (Si-legiert): Motoren, Trafos",
    "T- Nickel-Eisen (Mumetall, Permalloy):",
    "T  Uebertrager, Relais, Abschirmung",
    "T- Ferrite: Schwingkreise, Filter, HF",
    "T- Pulver-/Massekerne: HF-Anwendungen",
    "HHartmagnetische Werkstoffe",
    "Tbreite Schleife, grosses Br und Hc:",
    "T  Dauermagnete",
    "T- Hartferrit: Kleinmotoren, Haftmagnete",
    "T- Seltenerd (SmCo, NdFeB): sehr stark, sproede",
    "T- AlNiCo: Motoren, Lautsprecher, Messwerke",
    "HEisenverluste",
    "FPFe = PHyst + PWirbel   (W/kg bei 50 Hz)",
    "TWirbelstroeme klein durch duenne, isolierte",
    "TBleche und Silizium (hoeherer Widerstand).",
    NULL };
static const char *const T5[] = {
    "HMagnetischer Kreis",
    "FVm = Rm*Phi     (wie U = R*I)",
    "FRm = " FR_AUF "Theta" FR_STRICH "Phi" FR_ZU " = " FR_AUF "l" FR_STRICH "mu0*mur*A" FR_ZU "   [A/Vs]",
    "FGm = " FR_AUF "1" FR_STRICH "Rm" FR_ZU " = AL  (Spulenkonstante)",
    "FL = N^2*Gm = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "l" FR_ZU,
    "TRm ist klein bei ferromagnetischen Stoffen.",
    "HSpule mit Luftspalt",
    "FRm_ges = RmFe + RmL   (Reihenschaltung)",
    "FTheta = HFe*lFe + HL*s,   HL = B/mu0",
    "Fmueff = " FR_AUF "mur" FR_STRICH "1 + mur*s/lFe" FR_ZU,
    "TEin Luftspalt schert die Kennlinie: fuer das",
    "Tgleiche B braucht man viel mehr H.",
    "HInduktion",
    "Fu = -N*" FR_AUF "dPhi" FR_STRICH "dt" FR_ZU "    u = -L*" FR_AUF "di" FR_STRICH "dt" FR_ZU,
    "FU = z*B*l*v  (bewegter Leiter, Generator)",
    NULL };
static const char *const T6[] = {
    "HArbeit",
    "FW = F*s*cos(alpha)   [J = Nm = Ws]",
    "FHubarbeit W = m*g*h",
    "FBeschleunigungsarbeit W = m*a*s",
    "FFederspannarbeit W = k*s^2/2",
    "FReibungsarbeit W = mu*FN*s",
    "HEnergie",
    "FEpot = m*g*h      Ekin = m*v^2/2",
    "TEnergieerhaltung: Epot + Ekin = konstant",
    "T(reibungsfrei, abgeschlossenes System)",
    "HLeistung und Wirkungsgrad",
    "FP = " FR_AUF "W" FR_STRICH "t" FR_ZU " = F*v   [W = J/s]",
    "Feta = " FR_AUF "Pab" FR_STRICH "Pzu" FR_ZU " = " FR_AUF "Wab" FR_STRICH "Wzu" FR_ZU " < 1",
    "Feta_ges = eta1*eta2*...",
    "Ig = 9.81 m/s^2, 1 l Wasser = 1 kg",
    NULL };
static const char *const T7[] = {
    "HInduktivitaet einer Spule",
    "TMit Eisenkern ist L nicht konstant,",
    "Tweil mu_r von H (also vom Strom) abhaengt.",
    "H1. Weg: ueber die Feldgroessen",
    "FH = " FR_AUF "N*I" FR_STRICH "lm" FR_ZU " = " FR_AUF "Theta" FR_STRICH "lm" FR_ZU "   B = mu0*mur*H",
    "FPhi = B*A    L = " FR_AUF "N*Phi" FR_STRICH "I" FR_ZU,
    "H2. Weg: magn. Widerstand / Leitwert",
    "TMagnetkreis in Teilwiderstaende Rm bzw.",
    "TTeilleitwerte Gm zerlegen:",
    "FReihe: Rm_ges = Rm1 + Rm2 + ...",
    "FParallel: Gm_ges = Gm1 + Gm2 + ...",
    "FL = " FR_AUF "N^2" FR_STRICH "Rm_ges" FR_ZU " = N^2*Gm_ges",
    "HSpulenformen",
    "FZylinderspule: L = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "l" FR_ZU ",  A = " FR_AUF "pi*d^2" FR_STRICH "4" FR_ZU,
    "FRingspule: L = " FR_AUF "N^2*mu0*mur*A" FR_STRICH "2*pi*rm" FR_ZU ",  rm = " FR_AUF "ri + ra" FR_STRICH "2" FR_ZU,
    "FMit Luftspalt: L = " FR_AUF "N^2*mu0*A" FR_STRICH "lFe/mur + s" FR_ZU,
    "F" FR_AUF "L" FR_STRICH "L0" FR_ZU " = " FR_AUF "1" FR_STRICH "1 + mur*s/lFe" FR_ZU "   halbe L bei s = " FR_AUF "lFe" FR_STRICH "mur" FR_ZU,
    "FDoppelleitung: L = " FR_AUF "mu0*l" FR_STRICH "pi" FR_ZU "*(mur*ln" FR_AUF "a" FR_STRICH "r" FR_ZU " + " FR_AUF "1" FR_STRICH "4" FR_ZU ")",
    "FKoax: L = " FR_AUF "mu0*l" FR_STRICH "2*pi" FR_ZU "*(mur*ln" FR_AUF "D" FR_STRICH "d" FR_ZU " + " FR_AUF "1" FR_STRICH "4" FR_ZU ")",
    "I+1/4 = Feld im Leiter; bei hoher f weglassen.",
    "HErsatzschaltbild Spule mit Luftspalt",
    "TWie ein Stromkreis: Quelle Theta = N*I",
    "T(statt U), RmFe und RmL in Reihe (statt R),",
    "TPhi fliesst durch beide (statt I).",
    "FTheta = Phi*RmFe + Phi*RmL = HFe*lFe + HL*s",
    "TRmL ist trotz kleinem s meist viel groesser",
    "Tals RmFe, weil mu_r(Luft) = 1 ist.",
    "TDadurch wird L kleiner, aber konstanter",
    "T(weniger abhaengig von mu_r und vom Strom).",
    NULL };
static const seite_t SEITEN[] = {
    { "Fragen 1-3, 5: Magnet, Feld", T0 }, { "Fragen 4, 6, 7: Groessen, L", T1 },
    { "Fragen 8, 9: Stoffe, Hysterese", T2 }, { "Fragen 10-13: Kraefte", T3 },
    { "Werkstoffe (Hysterese-Blatt)", T4 }, { "Magnetkreis, Luftspalt", T5 },
    { "Arbeit, Energie, Leistung", T6 }, { "Spulen, Induktivitaet L", T7 },
};
int et5_theorie(out_t *o, int s)
{
    if (!o) return NEL(SEITEN);
    if (s < 0 || s >= NEL(SEITEN)) return 0;
    for (const char *const *z = SEITEN[s].z; *z; z++) {
        int k = (*z)[0] == 'H' ? L_HEAD : (*z)[0] == 'F' ? L_FORMULA : (*z)[0] == 'I' ? L_INFO : L_TEXT;
        put(o, k, *z + 1);
    }
    return 0;
}
const char *et5_theorie_titel(int s) { return (s >= 0 && s < NEL(SEITEN)) ? SEITEN[s].titel : ""; }

void et5_formeln(out_t *o)
{
    for (int s = 0; s < NEL(SEITEN); s++)
        for (const char *const *z = SEITEN[s].z; *z; z++)
            if ((*z)[0] == 'F' || (*z)[0] == 'H') put(o, (*z)[0] == 'H' ? L_HEAD : L_FORMULA, *z + 1);
}
