# QUADFKT – Casio fx-CG50 Add-in (fxSDK / gint)

Schüler-Projekt: Ein Add-in für den Casio fx-CG50, das quadratische Funktionen mit Rechenweg untersucht. Der Nutzer spricht Deutsch und ist kein Programmierer. Antworte auf Deutsch und einfach.

## Aufbau
- `src/core.c`, `src/core.h`: Rechenkern, reines C99 ohne gint und ohne libm (eigene Wurzel `qsqrt`, eigene Zahlformatierung `fmtnum`). Alle Rechnungen schreiben den Rechenweg als Textzeilen in `out_t`. **Am PC testbar.**
- `src/main.c`: Oberfläche mit gint (Menü, Eingabemaske, Rechenweg-Ansicht mit F-Tasten-Leiste, Graph mit Trace/Zoom).
- `tests/test_core.c`: Tests mit den Aufgaben vom Arbeitsblatt. Ausführen: `make -f Makefile.tests` (muss mit `0 Fehler` enden).
- `tests/stubs/gint/*.h`: **Ersatz-Header** nur für den Syntax-Test am PC. Sie wurden ohne Zugriff auf die echten gint-Header geschrieben.
- `tests/hostsim/`: Mini-Simulator, der Zeichenbefehle protokolliert (optional).
- `assets-cg/icon-uns.png`, `icon-sel.png`: Hauptmenü-Icons, 92×64.

## Bauen
```
fxsdk build-cg      # erzeugt QUADFKT.g3a
```

## Bekannte Unsicherheiten (bitte gegen die installierten gint-Header prüfen)
`main.c` wurde ohne Zugriff auf die echten gint-Header geschrieben. Wenn der Build fehlschlägt, zuerst hier prüfen (meist `~/.local/share/fxsdk/sysroot/sh3eb-elf/include/gint/` oder ähnlich):
- Tastennamen in `<gint/keycodes.h>`: verwendet werden KEY_F1..F6, KEY_EXE, KEY_EXIT, KEY_UP/DOWN/LEFT/RIGHT, KEY_DEL, KEY_ACON, KEY_0..KEY_9, KEY_DOT, KEY_NEG, KEY_PLUS, KEY_MINUS, KEY_MUL, KEY_DIV, KEY_LEFTP, KEY_RIGHTP, KEY_XOT, KEY_SQUARE, KEY_POWER. Falls ein Name anders heißt (z.B. KEY_ADD statt KEY_PLUS), in `main.c` anpassen.
- Signaturen: `dtext(x,y,fg,str)`, `dtext_opt(x,y,fg,bg,halign,valign,str,size)`, `drect`, `drect_border(x1,y1,x2,y2,fill,width,border)`, `dline`, `dsize(str,font,&w,&h)`, `getkey()` mit `.key`.
- Die Schrift ist ASCII-only gedacht (deshalb `x^2`, `sqrt(`, `*`, `/`, keine Umlaute).
- Bei Platzproblemen im Layout: `LH`/`FH` werden aus `dsize("Ag")` berechnet, Layout hängt daran.

## Regeln
- Rechenlogik nur in `core.c` ändern und danach `make -f Makefile.tests` laufen lassen.
- Keine Fließkomma-printf-Formate verwenden (fxlibc braucht dafür extra Setup). Zahlen immer mit `fmtnum`.
- Texte deutsch, ohne Umlaute (ae/oe/ue), da die Standardschrift sie evtl. nicht hat.
