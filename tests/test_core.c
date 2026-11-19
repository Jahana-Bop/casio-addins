/* PC-Test fuer den Rechenkern: gcc -std=c99 -Wall -Isrc src/core.c tests/test_core.c -o test && ./test */
#include <stdio.h>
#include <string.h>
#include "core.h"

static out_t O; static func_t F;
static int fails = 0;
static void show(const char *name){ printf("\n===== %s =====\n", name); for(int i=0;i<O.n;i++) printf("%c %s\n", " #>-="[O.l[i].kind], O.l[i].t); }
static int has(const char *s){ for(int i=0;i<O.n;i++) if(strstr(O.l[i].t,s)) return 1; return 0; }
static void expect(const char *s){ if(!has(s)){ printf("!!! FEHLT: %s\n", s); fails++; } }
#define RUN(name, call) do{ out_clear(&O); memset(&F,0,sizeof F); call; show(name); }while(0)

int main(void){
  RUN("Tabelle Z1", task_term(&O,&F,"2(x-3)^2+6")); expect("f(x)=2x^2-12x+24"); expect("S(3|6)"); expect("Sy(0|24)"); expect("D<0");
  RUN("Tabelle Z2", task_vertexform(&O,&F,0.25,1,-2.25)); expect("f(x)=0.25x^2-0.5x-2"); expect("x1=1-sqrt(9)=-2"); expect("f(x)=0.25(x+2)(x-4)");
  RUN("Tabelle Z3", task_term(&O,&F,"0.36(x-6)(x-2)")); expect("f(x)=0.36x^2-2.88x+4.32"); expect("S(4|-1.44)");
  RUN("Tabelle Z4", task_factorform(&O,&F,0.125,-2,1)); expect("S(-0.5|-0.2813)");
  RUN("Tabelle Z5", task_term(&O,&F,"-2x^2+4x+6")); expect("S(1|8)"); expect("N1(-1|0)  N2(3|0)");
  RUN("Aufg 2", task_vertex_point(&O,&F,4,20,0,15)); expect("a=(15-20)/16=-0.3125"); expect("x2=4+sqrt(64)=12");
  RUN("Aufg 4", task_term(&O,&F,"2x(x-1)")); expect("N1(0|0)  N2(1|0)"); expect("S(0.5|-0.5)");
  RUN("Aufg 5a", task_equation(&O,&F,"0.6x","0.2x^2+1.4")); expect("D<0");
  RUN("Aufg 5b", task_equation(&O,&F,"x+2","-x^2-11x+2")); expect("c=0"); expect("x2=-b/a=-12/1=-12");
  RUN("Aufg 5c", task_equation(&O,&F,"0","0.5(4x-2)^2")); expect("x=-p/2=0.5");
  RUN("Aufg 5d", task_equation(&O,&F,"20x","2x^2")); expect("x2=-b/a=-20/(-2)=10");
  RUN("Aufg 5e", task_equation(&O,&F,"4x^2","8(x-4)^2+12")); expect("x1=8-sqrt(29)=2.6148");
  RUN("Aufg 5f", task_equation(&O,&F,"1","(x-1)^2+2")); expect("D<0");
  RUN("Aufg 6", task_term(&O,&F,"(x+3)^2-4")); expect("N1(-5|0)  N2(-1|0)");
  RUN("Aufg 9", task_roots_point(&O,&F,0,100,50,7.5)); expect("a=7.5/(-2500)=-0.003");
  task_yvalue(&O,&F,80); task_xfory(&O,&F,4); task_table(&O,&F,0,100,20); show("Aufg 9 b");
  expect("f(80)=4.8"); expect("x1=50-sqrt(1166.6667)=15.8435"); expect("x=100      f(x)=0"); expect("f(x)=-0.003x(x-100)");
  RUN("Aufg 10", task_roots_point(&O,&F,-85,85,0,68)); expect("a=68/(-7225)=-0.0094");
  RUN("Aufg 12", task_3points(&O,&F,2,10,6,18,7,17.5)); expect("f(x)=-0.5x^2+6x"); expect("S(6|18)");
  RUN("Aufg 13", task_term(&O,&F,"(90-x)(330+6x)")); expect("S(17.5|31537.5)");
  /* Normalparabel durch P1(1|2) und P2(3|4): 2=1+b+c, 4=9+3b+c -> b=-3, c=4 */
  RUN("Normalparabel 2P", task_normal_2points(&O,&F,1,1,2,3,4)); expect("b=-6/2=-3"); expect("c=1-(-3)*1=4"); expect("f(x)=x^2-3x+4"); expect("S(1.5|1.75)");
  /* nach unten offen durch (0|3) und (1|0): b=-2, c=3 -> -(x+3)(x-1) */
  RUN("Normalparabel -1", task_normal_2points(&O,&F,-1,0,3,1,0)); expect("f(x)=-x^2-2x+3"); expect("N1(-3|0)  N2(1|0)");
  RUN("Normalparabel gleiche x", task_normal_2points(&O,&F,1,2,1,2,5)); expect("verschieden");
  RUN("Sekante", task_line_parabola(&O,&F,1,0,0,2,3)); expect("S1(-1|1)"); expect("S2(3|9)");
  RUN("Tangente", task_line_parabola(&O,&F,1,0,0,2,-1)); expect("B(1|1)");
  RUN("Grad 3", task_term(&O,&F,"x^3")); expect("Grad > 2");
  RUN("Fehler", task_term(&O,&F,"2x+(")); 
  RUN("Wurzel", task_equation(&O,&F,"2x^2","8")); expect("x2=sqrt(4)=2");
  printf("\n%d Fehler\n", fails); return fails!=0;
}
