# MASCHE als Add-in bauen

Genau wie bei QUADFKT:

1. Ordner entpacken, z.B. nach `C:\Users\DEINNAME\maschen-addin`.
2. In VS Code öffnen und Claude starten. Sag:
   *„Bau das Add-in mit fxsdk build-cg und behebe die Fehler. Übernimm dieselben Anpassungen wie im QUADFKT-Projekt.“*
   Oder selbst in Ubuntu/WSL: `cd /mnt/c/Users/DEINNAME/maschen-addin` und `fxsdk build-cg`.
3. Die Datei **MASCHE.g3a** per USB (F1 = USB Flash) direkt auf das Rechner-Laufwerk kopieren.
4. MENU: **Masche** steht im Hauptmenü.

## Bedienung

| Bildschirm | Tasten |
|---|---|
| Menü | Pfeile + EXE oder Ziffer, EXIT = Ende |
| Neue Aufgabe | Anzahl Ströme, Maschen, Widerstände, Quellen eingeben |
| Schritt 3 | Für jeden Strom: **+** oder **−**, dann Ziffer der Masche (z.B. `I3 = IM1-IM2` → + 1 − 2). **DEL** = letztes weg, **EXE** = nächster Strom, F6 = fertig |
| Bauteile-Tabelle | Zahl tippen, **EXE** übernimmt und springt weiter (Wert → Strom → nächste Zeile). Pfeile wechseln die Zelle. F1/F2 = Zeile R/U dazu, F3/F4 = letzte R/U weg, F6 = fertig |
| Schritt 4 | **+**/**−** (oder F1/F2) = Strom, F3/F4 = Quelle U, dann die Nummer (0 = 10). **DEL** = letzter Eintrag weg, **EXE** = nächste Masche, F6 = rechnen |
| Lösungsweg | ▲▼ scrollen, ◀▶ seitenweise. F1/F2/F3 = Verknüpfungen, Tabelle oder Maschensätze ändern (danach wird neu gerechnet), F6 = Menü |

Menüpunkt 6 lädt das Beispiel aus deinem Heft (R1=R2=20 Ω, R3=25 Ω, R4=15 Ω, U1=15 V, U2=40 V).

AC/ON ist beim Add-in keine Zurück-Taste. Zurück geht mit **DEL** (letzter Eintrag) oder **EXIT** (zum Menü, die Eingaben bleiben erhalten).
