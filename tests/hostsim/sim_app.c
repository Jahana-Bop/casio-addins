/* Host-Simulator fuer die Add-ins (nur PC): laesst main.c (als app_main) mit Ersatz-Headern laufen.
 * make -f Makefile.tests fuzz      -> 300 Zufallslaeufe: kein Absturz, EXIT fuehrt immer raus
 * Skript:  /tmp/etlf5_sim s /tmp/x.sav 2 9 EXE ... (Tastennamen wie in KN[], AUS = SHIFT+AC, ZEIT = 5 min) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/gint.h>
#include <gint/timer.h>
#include <gint/bfile.h>
int app_main(void);
static FILE *DL; static int SNAP;
static unsigned long long rng; static int nrand, ki, drain, osmenus, poweroffs, autooffs, frames, overflow;
static char lasttitle[80]; static const char *kind="?"; static int FRAGE; static char **SK; static int NSK; static int trace;
static unsigned rnd(void){ rng = rng*6364136223846793005ULL+1442695040888963407ULL; return (unsigned)(rng>>33); }
void dclear(int c){(void)c; kind="Menue"; FRAGE=0; if(DL) fprintf(DL,"C\n");} void dupdate(void){frames++; if(DL) fprintf(DL,"F\n");}
void drect(int a,int b,int c,int d,int e){ if(DL) fprintf(DL,"R %d %d %d %d %d\n",a,b,c,d,e);}
void drect_border(int a,int b,int c,int d,int f,int w,int bc){ if(DL) fprintf(DL,"B %d %d %d %d %d %d %d\n",a,b,c,d,f,w,bc);}
void dline(int a,int b,int c,int d,int e){ if(DL) fprintf(DL,"L %d %d %d %d %d\n",a,b,c,d,e);}
void dpixel(int x,int y,int c){ if(DL) fprintf(DL,"P %d %d %d\n",x,y,c);}
static void chk(int x,int y,const char*s,int ha){ if(getenv("DUMP") && (strstr(s,getenv("DUMP")))) printf("      TEXT: %s\n", s); int w=6*(int)strlen(s); int x0 = ha==DTEXT_CENTER? x-w/2 : ha==DTEXT_RIGHT? x-w : x;
  if((x0+w>DWIDTH+2 || x0<-2 || y>DHEIGHT) && overflow<40){ overflow++; fprintf(stderr,"BREIT x=%d y=%d w=%d: %s\n",x0,y,w,s);} if(strstr(s,"beenden?")) FRAGE=1; if(strstr(s,"EXE weiter")) kind="Eingabe"; if(!strcmp(s,"EINGABE")) kind="Ergebnis"; if(!strcmp(s,"ZURUECK")) kind="Grafik"; if(y<=4) snprintf(lasttitle,sizeof lasttitle,"%s",s); }
void dtext(int x,int y,int c,char const*s){ chk(x,y,s,0); if(DL) fprintf(DL,"T %d %d %d 0 0 %s\n",x,y,c,s);}
void dtext_opt(int x,int y,int c,int bg,int ha,int va,char const*s,int n){(void)bg;(void)n; chk(x,y,s,ha); if(DL) fprintf(DL,"T %d %d %d %d %d %s\n",x,y,c,ha,va,s);}
void dsize(char const*s,font_t const*f,int*w,int*h){(void)f; *w=6*(int)strlen(s); *h=11;}
static const int KEYS[] = {KEY_F1,KEY_F2,KEY_F3,KEY_F4,KEY_F5,KEY_F6,KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT,KEY_EXE,KEY_EXE,KEY_EXE,KEY_EXIT,
  KEY_0,KEY_1,KEY_2,KEY_3,KEY_4,KEY_5,KEY_6,KEY_7,KEY_8,KEY_9,KEY_DOT,KEY_NEG,KEY_MINUS,KEY_PLUS,KEY_MUL,KEY_DIV,KEY_LEFTP,KEY_RIGHTP,
  KEY_POWER,KEY_SQUARE,KEY_EXP,KEY_DEL,KEY_ACON,KEY_MENU,KEY_OPTN,KEY_VARS,KEY_SIN,KEY_XOT,KEY_FRAC,KEY_ALPHA,KEY_SHIFT};
#define NKEYS (int)(sizeof KEYS/sizeof KEYS[0])
static const char *KN[]={"","F1","F2","F3","F4","F5","F6","SHIFT","OPTN","VARS","MENU","LEFT","UP","ALPHA","SQUARE","POWER","EXIT","DOWN","RIGHT","XOT","LOG","LN","SIN","COS","TAN","FRAC","FD","LEFTP","RIGHTP","COMMA","ARROW","7","8","9","DEL","4","5","6","MUL","DIV","1","2","3","PLUS","MINUS","0","DOT","EXP","NEG","EXE","ACON"};
key_event_t getkey_opt(int opt, volatile int *timeout){ (void)opt; key_event_t e={0,KEYEV_DOWN,0,0};
  if(SK){ if(trace) printf("   %-8s %s  <- %s\n", kind, lasttitle, ki<NSK?SK[ki]:""); if(ki>=NSK){ printf("ENDE Skript, Titel: %s\n", lasttitle); exit(0);} const char*k=SK[ki++];
    if(!strcmp(k,"AUS")){e.key=KEY_ACON;e.shift=1;return e;} if(!strcmp(k,"ZEIT")){ if(timeout)*timeout=1; e.type=KEYEV_NONE; return e;}
    if(!strncmp(k,"T:",2)){ /* Text tippen */ static char buf[64]; static int bp=-1; (void)bp; }
    for(int i=1;i<51;i++) if(!strcmp(KN[i],k)){ e.key=i; return e;} fprintf(stderr,"Taste? %s\n",k); exit(2); }
  if(ki >= nrand){ drain++; if(getenv("TR")) printf("D %-8s %s\n",kind,lasttitle); if(drain>60){ fprintf(stderr,"HAENGT: 60x EXIT, Hauptmenue nicht verlassen (Titel: %s)\n", lasttitle); exit(3);} e.key=FRAGE?KEY_EXE:KEY_EXIT; ki++; return e; }
  ki++; unsigned r=rnd()%1000;
  if(r<4 && timeout){ *timeout=1; e.type=KEYEV_NONE; return e; }        /* 5 Minuten nichts */
  if(r<8){ e.key=KEY_ACON; e.shift=1; return e; }                       /* SHIFT+AC = aus */
  e.key = KEYS[rnd()%NKEYS]; if(e.key==KEY_SQUARE) e.shift=rnd()%2; return e; }
key_event_t getkey(void){ return getkey_opt(0,0); }
key_event_t pollevent(void){ key_event_t e={0,0,0,0}; return e; }
void clearevents(void){} int keydown(int k){(void)k;return 0;}
static int timers;
int timer_configure(int t,unsigned long d,gint_call_t c){(void)t;(void)d;(void)c; timers++; return 0;}
void timer_start(int t){(void)t;} void timer_stop(int t){(void)t; timers--;}
int gint_world_switch(gint_call_t f){ return ((int(*)(void))f.f)(); }
void gint_osmenu(void){osmenus++;} void gint_setrestart(int r){(void)r;}
void gint_poweroff(bool l){(void)l; poweroffs++;}
/* Datei im Speicher, beim Ende nach /tmp geschrieben */
static unsigned char FILEB[2000000]; static int fsize=-1, fpos;
static const char *SAV;
int BFile_Remove(uint16_t const*p){(void)p; fsize=-1; return 0;}
int BFile_Create(uint16_t const*p,int t,int*s){(void)p;(void)t; fsize=*s; memset(FILEB,0,fsize); return 0;}
int BFile_Open(uint16_t const*p,int m){(void)p; if(fsize<0) return -1; fpos=0; (void)m; return 3;}
int BFile_Close(int fd){(void)fd; FILE*f=fopen(SAV,"wb"); if(f){fwrite(FILEB,1,fsize>0?fsize:0,f);fclose(f);} return 0;}
int BFile_Size(int fd){(void)fd; return fsize;}
int BFile_Write(int fd,void const*d,int n){(void)fd; memcpy(FILEB+fpos,d,n); fpos+=n; return n;}
int BFile_Read(int fd,void*d,int n,int pos){(void)fd; if(pos<0||pos+n>fsize) return -1; memcpy(d,FILEB+pos,n); return n;}
int main(int argc,char**argv){
  if(getenv("DRAWLOG")) DL=fopen(getenv("DRAWLOG"),"w");
  if(argc>1 && !strcmp(argv[1],"s")){ trace=1; SK=argv+3; NSK=argc-3; SAV=argv[2]; FILE*f=fopen(SAV,"rb"); if(f){ fsize=(int)fread(FILEB,1,sizeof FILEB,f); fclose(f);} int r=app_main(); printf("Programm beendet (EXIT im Hauptmenue) r=%d, MENU=%d, aus=%d\n",r,osmenus,poweroffs); return 0; }
  rng = argc>1? strtoull(argv[1],0,10):1; nrand = argc>2? atoi(argv[2]):400; SAV = argc>3? argv[3]:"/tmp/e5sim.sav";
  FILE*f=fopen(SAV,"rb"); if(f){ fsize=(int)fread(FILEB,1,sizeof FILEB,f); fclose(f);} 
  for(int i=0;i<(int)(rng%7);i++) rnd();
  int r=app_main();
  printf("ok seed=%llu keys=%d exit=%d menu=%d aus=%d autoaus=%d frames=%d offeneTimer=%d\n", (unsigned long long)(argc>1?strtoull(argv[1],0,10):1), ki, r, osmenus, poweroffs, autooffs, frames, timers);
  return 0; }
