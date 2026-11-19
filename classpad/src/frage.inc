## ===== Gemeinsamer Aufgaben-Baustein (wird in PARABEL und MYTHOS eingefuegt) =====
## Vorher setzen: st = Stufe 1..3, ty = Aufgabentyp 1..4
##   1 Scheitelpunkt aus allgemeiner Form, 2 Nullstellen,
##   3 Scheitelform -> allgemeine Form (b und c), 4 Anzahl Nullstellen
## Ergebnis: ok = 1 (richtig) oder 0 (falsch); bei falsch wird der Rechenweg gezeigt.
DelVar x
If st=1
Then
{1,-1}⇒al
4⇒rg
IfEnd
If st=2
Then
{1,-1,2,-2,0.5,-0.5}⇒al
6⇒rg
IfEnd
If st=3
Then
{0.5,-0.5,2,-2,3,-3,0.25,-0.25,1.5,-1.5}⇒al
9⇒rg
IfEnd
al[rand(1,dim(al))]⇒qa
rand(-rg,rg)⇒xs
rand(-rg,rg)⇒ys
expand(qa*(x-xs)^2+ys)⇒f
0⇒ok
ClrText
If ty=1
Then
Print "Bestimme den Scheitelpunkt:"
Print f
Input e1,"xs =","Scheitelpunkt"
Input e2,"ys =","Scheitelpunkt"
If abs(e1-xs)<0.01 and abs(e2-ys)<0.01
Then
1⇒ok
IfEnd
If ok=0
Then
Print "Rechenweg:"
Print "xs = -b/(2a) ="
Print xs
Print "ys = f(xs) ="
Print ys
Print "Scheitelform:"
Print qa*(x-xs)^2+ys
IfEnd
IfEnd
If ty=2
Then
rand(-rg,rg)⇒x1
rand(-rg,rg)⇒x2
If x2≤x1
Then
x1+rand(1,3)⇒x2
IfEnd
expand(qa*(x-x1)*(x-x2))⇒f
Print "Bestimme die Nullstellen:"
Print f
Input e1,"kleinere Nullstelle x1 =","Nullstellen"
Input e2,"groessere Nullstelle x2 =","Nullstellen"
If abs(e1-x1)<0.01 and abs(e2-x2)<0.01
Then
1⇒ok
IfEnd
If ok=0
Then
Print "Rechenweg: durch a teilen"
Print expand(f/qa)
Print "pq-Formel x=-p/2 ± √((p/2)^2-q)"
Print "Linearfaktorform:"
Print qa*(x-x1)*(x-x2)
Print "x1, x2 ="
Print {x1,x2}
IfEnd
IfEnd
If ty=3
Then
Print "Wandle um in ax^2+bx+c:"
Print qa*(x-xs)^2+ys
Print "a ="
Print qa
Input e1,"b =","Ausmultiplizieren"
Input e2,"c =","Ausmultiplizieren"
diff(f,x)|x=0⇒qb
f|x=0⇒qc
If abs(e1-qb)<0.01 and abs(e2-qc)<0.01
Then
1⇒ok
IfEnd
If ok=0
Then
Print "Rechenweg: Binom ausrechnen,"
Print "dann mit a malnehmen:"
Print qa*expand((x-xs)^2)+ys
Print "="
Print f
IfEnd
IfEnd
If ty=4
Then
Print "Wie viele Nullstellen hat"
Print f
Input e1,"Anzahl (0, 1 oder 2)","Nullstellen"
2⇒an
If ys=0
Then
1⇒an
IfEnd
If qa*ys>0
Then
0⇒an
IfEnd
If e1=an
Then
1⇒ok
IfEnd
If ok=0
Then
Print "Rechenweg: D = b^2-4ac ="
Print (diff(f,x)|x=0)^2-4*qa*(f|x=0)
Print "D>0: 2, D=0: 1, D<0: 0"
Print "Richtig ist:"
Print an
IfEnd
IfEnd
If ok=1
Then
Print "RICHTIG!"
Else
Print "Leider falsch."
IfEnd
## ===== Ende Aufgaben-Baustein =====
