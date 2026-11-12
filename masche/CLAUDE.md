# MASCHE – Casio fx-CG50 Add-in (fxSDK / gint)

Schüler-Projekt: Add-in für die Maschenstromanalyse nach dem Schema aus dem Unterricht
(Schritt 3 Verknüpfungen, Bauteile-Tabelle, Schritt 4 Maschensätze, Lösungsweg 4–7).
Der Nutzer spricht Deutsch und ist kein Programmierer. Antworte auf Deutsch und einfach.

**Schwesterprojekt:** Der Nutzer hat bereits das Add-in QUADFKT (gleicher Aufbau, gleiche
Oberflächen-Helfer) erfolgreich gebaut. Falls dort beim Bauen etwas angepasst werden musste
(Tastennamen, Signaturen, CMake), dieselben Änderungen hier übernehmen.

## Aufbau
- `src/mcore.c`, `src/mcore.h`: Rechenkern, reines C99 ohne gint, ohne libm. Datenmodell
  `circuit_t`, Lösungsweg als Textzeilen (`out_t`), Gauß-Verfahren, Zahlen mit 5 gültigen
  Stellen (`fmtsig`). **Am PC testbar:** `make -f Makefile.tests` (muss `0 Fehler` melden).
- `src/main.c`: Oberfläche mit gint: Menü, Eingabemaske, Editor Schritt 3, Bauteile-Tabelle,
  Editor Schritt 4, Text-Ansicht mit F-Tasten.
- `tests/test_mcore.c`: Tests (Heft-Beispiel, Diodenbrücke).
- `tests/stubs/gint/*.h`: Ersatz-Header nur für den Syntax-Test am PC, ohne Zugriff auf die
  echten gint-Header geschrieben.
- `tests/hostsim/`: Mini-Simulator für den PC (optional).

## Bauen
```
fxsdk build-cg      # erzeugt MASCHE.g3a
```

## Mögliche Anpassungen an die echten gint-Header
Verwendet werden: KEY_F1..F6, KEY_EXE, KEY_EXIT, KEY_DEL, KEY_ACON, KEY_UP/DOWN/LEFT/RIGHT,
KEY_0..KEY_9, KEY_DOT, KEY_NEG, KEY_PLUS, KEY_MINUS, KEY_MUL, KEY_DIV, KEY_LEFTP, KEY_RIGHTP;
`dtext`, `dtext_opt`, `drect`, `drect_border`, `dline`, `dsize`, `dclear`, `dupdate`, `getkey()`.

## Regeln
- Rechenlogik nur in `mcore.c` ändern, danach `make -f Makefile.tests`.
- Keine Fließkomma-printf-Formate (Zahlen immer mit `fmtsig`).
- Texte ohne Umlaute (ae/oe/ue), da die Standardschrift sie evtl. nicht hat.
- Einheiten immer Ohm, V, A (keine Vorsätze).
