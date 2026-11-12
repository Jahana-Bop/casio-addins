/* Mini-"Emulator" fuer den PC: protokolliert Zeichenbefehle, Tasten kommen aus argv. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "gint/display.h"
#include "gint/keyboard.h"
static FILE *L; static char **K; static int NK, KI, FR;
void sim_init(int n, char **k){ L=fopen("/tmp/qf_frames.txt","w"); K=k; NK=n; }
void dclear(int c){ fprintf(L,"CLEAR %d\n",c); }
void dupdate(void){ fprintf(L,"UPDATE %d\n",FR++); }
void drect(int a,int b,int c,int d,int col){ fprintf(L,"RECT %d %d %d %d %d\n",a,b,c,d,col); }
void drect_border(int a,int b,int c,int d,int f,int w,int bc){ fprintf(L,"RECT %d %d %d %d %d\nBORDER %d %d %d %d %d\n",a,b,c,d,f,a,b,c,d,bc); (void)w; }
void dline(int a,int b,int c,int d,int col){ fprintf(L,"LINE %d %d %d %d %d\n",a,b,c,d,col); }
void dpixel(int x,int y,int c){ fprintf(L,"RECT %d %d %d %d %d\n",x,y,x,y,c); }
void dtext(int x,int y,int c,char const *s){ fprintf(L,"TEXT %d %d %d 0 %s\n",x,y,c,s); }
void dtext_opt(int x,int y,int c,int bg,int ha,int va,char const *s,int n){ (void)bg;(void)va;(void)n; fprintf(L,"TEXT %d %d %d %d %s\n",x,y,c,ha,s); }
void dsize(char const *s, font_t const *f, int *w, int *h){ (void)f; *w=7*(int)strlen(s); *h=11; }
static int code(const char *s){
  static const char *names[]={"","F1","F2","F3","F4","F5","F6","SHIFT","OPTN","VARS","MENU","LEFT","UP","ALPHA","SQUARE","POWER","EXIT","DOWN","RIGHT","XOT","LOG","LN","SIN","COS","TAN","FRAC","FD","LEFTP","RIGHTP","COMMA","ARROW","7","8","9","DEL","4","5","6","MUL","DIV","1","2","3","PLUS","MINUS","0","DOT","EXP","NEG","EXE","ACON"};
  for(int i=1;i<(int)(sizeof names/sizeof *names);i++) if(!strcmp(names[i],s)) return i;
  fprintf(stderr,"unbekannte Taste %s\n",s); exit(2);
}
key_event_t getkey(void){ key_event_t e={0,0,0,0}; if(KI>=NK){ fclose(L); exit(0);} e.key=code(K[KI++]); fprintf(L,"KEY %s\n",K[KI-1]); return e; }
