/* PC-Test: gcc -std=c99 -Wall -Wextra -Isrc src/mcore.c tests/test_mcore.c -o /tmp/mt && /tmp/mt */
#include <stdio.h>
#include <string.h>
#include "mcore.h"
static out_t O; static circuit_t C; static result_t R; static int fails;
static int has(const char *s){ for(int i=0;i<O.n;i++) if(strstr(O.l[i].t,s)) return 1; return 0; }
static void expect(const char *s){ if(!has(s)){ printf("!!! FEHLT: %s\n",s); fails++; } }
static void show(const char *n){ printf("\n===== %s =====\n",n); for(int i=0;i<O.n;i++) printf("%c %s\n"," #>-="[O.l[i].kind],O.l[i].t); }
int main(void){
  load_example(&C); out_clear(&O); solve_circuit(&C,&O,&R); show("Heft");
  expect("M1: U1+I1(R1+R2)+U2+I3R3=0"); expect("I1(R1+R2)+I3(R3)=-U1-U2"); expect("I1(20+20)+I3(25)=-15-40");
  expect("40I1+25I3=-55"); expect("M1: IM1(40+25)+IM2(-25)=-55"); expect("M1: 65IM1-25IM2=-55");
  expect("IM1=-0.60759 A"); expect("IM2=0.62025 A"); expect("I3=IM1-IM2=-0.60759-0.62025=-1.2278 A");
  /* Diodenbruecke a) in Ohm/V */
  memset(&C,0,sizeof C); C.n=6; C.m=3;
  int L[6][3]={{-1,0,1},{0,-1,1},{1,0,0},{0,1,0},{-1,1,0},{0,0,1}};
  for(int k=0;k<6;k++) for(int j=0;j<3;j++) C.link[k][j]=L[k][j];
  C.nr=4; double rv[4]={1000,1500,1500,1000}; for(int i=0;i<4;i++){C.rval[i]=rv[i];C.rcur[i]=i+1;}
  C.nu=2; C.uval[0]=0.7; C.uval[1]=10;
  int e0[]={-1,3,-5,-101}, e1[]={101,5,4,-2}, e2[]={1,2,-102};
  C.cnt[0]=4; memcpy(C.ent[0],e0,sizeof e0); C.cnt[1]=4; memcpy(C.ent[1],e1,sizeof e1); C.cnt[2]=3; memcpy(C.ent[2],e2,sizeof e2);
  out_clear(&O); solve_circuit(&C,&O,&R); show("Bruecke a");
  expect("I5=-IM1+IM2="); expect("=0.0010833 A"); expect("I5(kein R)");
  C.nr=5; C.rval[4]=400; C.rcur[4]=5; out_clear(&O); solve_circuit(&C,&O,&R); expect("=0.0008125 A");
  memset(&C,0,sizeof C); out_clear(&O); solve_circuit(&C,&O,&R); expect("Keine Aufgabe");
  char b[48]; fmtsig(0.0010833333,b,0); printf("\nfmt %s ",b); fmtsig(31537.5,b,0); printf("%s ",b); fmtsig(-2.5,b,1); printf("%s\n",b);
  printf("\n%d Fehler\n",fails); return fails!=0; }
