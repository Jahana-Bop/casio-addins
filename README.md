# Casio-Add-ins für Mathe und Elektrotechnik

Programme für den **Casio fx-CG50** (läuft auch auf OS 3.81), die Aufgaben **mit Rechenweg** lösen, so wie man sie im Heft aufschreibt. Dazu gibt es Versionen für den **ClassPad II (fx-CP400)**.

> ⚠️ Add-ins und eigene Programme sind im **Prüfungsmodus gesperrt**. Sie sind zum Üben und Kontrollieren gedacht, nicht für die Klassenarbeit. Prüft die Ergebnisse trotzdem selbst: Für Fehler übernehme ich keine Haftung.

## ⬇️ Download

**[➜ Alle Add-ins für den fx-CG50 als ZIP](../../releases/latest/download/Alle-Addins-fx-CG50.zip)**

Einzeln:

| | Add-in | Wofür | Download |
|---|---|---|---|
| <img src="schalt/assets-cg/icon-sel.png" width="69"> | **Schaltung** | Schaltung auf dem Bildschirm zeichnen und lösen: Maschensatz, Spannungs-/Stromteiler, Ersatzquelle, Unbekannte aus Messwerten, Wertetabelle mit Graph, Kondensatoren, Wechselstrom | [SCHALT.g3a](../../releases/latest/download/SCHALT.g3a) |
| <img src="ln2/assets-cg/icon-sel.png" width="69"> | **LF1 LN2** | Nur für den Leistungsnachweis Nr. 2 in LF1, genau wie das Tafelbild: Kenngrößen und Kennlinie von Quellen, Quellen in Reihe und parallel, gemischte Schaltung zum Grundstromkreis, mehrere Quellen, belasteter einstellbarer Teiler, Brücke, Leistung, Anpassung, Wirkungsgrad. Mit eingebautem Schaltung-Zeichnen | [LN2.g3a](../../releases/latest/download/LN2.g3a) |
| <img src="etlf1/assets-cg/icon-sel.png" width="69"> | **ET LF1** | Elektrotechnik LF1: Schaltungen, Teiler, Poti, Quellen, Leistung, Brücke, Zweipol, Kondensatoren | [ETLF1.g3a](../../releases/latest/download/ETLF1.g3a) |
| <img src="etlf5/assets-cg/icon-sel.png" width="69"> | **ET LF5** | Magnetisches Feld, Spulen und Induktivität (Zylinder, Ring, Eisenkern, Leitungen), Luftspalt, Kräfte, Induktion, Eisenverluste, Arbeit, Energie, Leistung, Wirkungsgrad | [ETLF5.g3a](../../releases/latest/download/ETLF5.g3a) |
| <img src="messab/assets-cg/icon-sel.png" width="69"> | **ET LF2** | Messabweichung, Messunsicherheit, Statistik, Histogramm, t-Verteilung, Normalverteilung | [ETLF2.g3a](../../releases/latest/download/ETLF2.g3a) |
| <img src="masche/assets-cg/icon-sel.png" width="69"> | **Masche** | Maschenstromanalyse mit 2 oder 3 Maschen | [MASCHE.g3a](../../releases/latest/download/MASCHE.g3a) |
| <img src="assets-cg/icon-sel.png" width="69"> | **Quadfkt** | Quadratische Funktionen untersuchen, mit Graph | [QUADFKT.g3a](../../releases/latest/download/QUADFKT.g3a) |
| <img src="parabel/assets-cg/icon-sel.png" width="69"> | **Parabel** | Mathe-Training zu Parabeln mit Sternen und Highscore | [PARABEL.g3a](../../releases/latest/download/PARABEL.g3a) |
| <img src="mythos/assets-cg/icon-sel.png" width="69"> | **Mythos** | Spiel: mit Mathe-Aufgaben gegen griechische Monster | [MYTHOS.g3a](../../releases/latest/download/MYTHOS.g3a) |

**ClassPad II:** [ClassPad-Programme.zip](../../releases/latest/download/ClassPad-Programme.zip) (Quadfkt, Masche, Parabel, Mythos). Unbedingt die [Anleitung für den ClassPad](classpad/ANLEITUNG.txt) lesen, weil dort ein Extra-Schritt nötig ist.

Die Downloads werden nach jeder Änderung automatisch neu gebaut und getestet. Ältere Stände findet ihr unter [Releases](../../releases).

## 📲 Auf den fx-CG50 kopieren

1. Rechner per USB-Kabel an den PC anschließen.
2. Auf dem Rechner erscheint „Select Connection Mode“: **F1** (USB Flash) drücken.
3. Am PC erscheint ein neues Laufwerk. Die `.g3a`-Dateien **direkt** hineinkopieren, nicht in einen Unterordner. Wer die ZIP-Datei geladen hat, muss sie vorher entpacken.
4. Das Laufwerk am PC **auswerfen** und warten, bis der Rechner fertig ist.
5. **MENU** drücken: Die neuen Symbole stehen ganz unten im Hauptmenü.

Für ein Update kopiert ihr die neue Datei einfach drüber. **Löschen** geht so: MENU → *Memory* → F1 *Storage Memory* → Datei auswählen → F1 (SEL) → F6 (DEL).

## 🧮 Was die Add-ins können

### Schaltung: Schaltungsrechner zum Zeichnen
- **Zeichnen auf einem Punkteraster:** Der Cursor springt mit den Pfeiltasten zwischen Punkt und Verbindung. Auf eine Verbindung setzt ihr mit den Ziffern ein Bauteil: 1 = R, 2 = C, 3 = L, 4 = Diode, 5 = Spannungsquelle, 6 = Stromquelle, 7 = Poti, 0 = Draht. Mit F1 (Stift) zieht ihr Drähte, EXE ändert den Wert, F4 dreht Diode und Quelle um.
- **Rechnen (F5) mit Rechenweg:**
  - *Werte:* alle U, I und P, Stromrichtung als Pfeile im Bild.
  - *Masche:* Maschenstromverfahren. Die Maschen I, II, III findet der Rechner selbst. Er stellt die Gleichungen mit Namen und Zahlen auf, löst sie mit der Cramerschen Regel und rechnet die Zweigströme aus.
  - *Teiler:* Ersatzwiderstand Schritt für Schritt (Reihe und parallel), danach Spannungs- und Stromteiler zurück bis zu jedem Bauteil.
  - *Ersatz:* Ersatzspannungs- und Ersatzstromquelle für die Last, mit Formeln wie im Unterricht: R<sub>i</sub> = R1‖R2, U<sub>0</sub> = U<sub>q</sub>·R2/(R1 + R2), bei der Brücke U<sub>0</sub> = −U(R1) + U(R3). Bei mehreren Quellen wird überlagert (jede Quelle allein, dann addiert). Dazu I<sub>K</sub>, Laststrom (Spannungs- und Stromteiler), Wirkungsgrad, Leistungsanpassung, Kennlinie mit Arbeitspunkt (F2) und Ersatzschaltbild (F3, mit F1/F2 zwischen Spannungs- und Stromquelle umschalten).
  - *Tabelle:* Ein Bauteil (R, Poti-k, Quelle) wird von … bis … durchlaufen. Ausgegeben werden U, I, P und η eines anderen Bauteils, mit Graph.
  - *2 Messungen:* U<sub>q</sub>, R<sub>i</sub> und I<sub>K</sub> einer Quelle aus zwei Messungen, mit Kennlinie.
- **Last markieren:** Unter F3 Wert macht F4 „Last“ einen Widerstand zu R<sub>L</sub> (rot). „Ersatz“ rechnet dann immer für diese Last.
- **Unbekannte:** Unter F3 Wert markiert „x?“ ein Bauteil als gesucht, „Vorgabe“ trägt einen bekannten Wert ein (U, I oder P, z. B. ein Messwert). Der Rechner bestimmt dann x. Beispiele: welches R<sub>L</sub> für eine zulässige Abweichung, welches k am Poti, R aus einer Messschaltung, R<sub>L</sub> für P = P<sub>max</sub>/2 (zwei Lösungen).
- **Außerdem:** Kondensator-Netze (C<sub>ges</sub>, Ladung, Teilspannungen), Wechselstrom mit Z<sub>L</sub> und Z<sub>C</sub>, Diode mit Schwellspannung. Unter F6 gibt es 12 Beispiele, die meisten aus den LF1/LF2-Aufgaben.

### LF1 LN2: Leistungsnachweis Nr. 2
Ein schlankes Add-in mit genau den Punkten vom Tafelbild, in derselben Reihenfolge:
1. **Kenngrößen von Quellen + Kennlinie:** U<sub>Q</sub>, I<sub>K</sub>, R<sub>i</sub> umrechnen (zwei eintragen, das dritte leer lassen), Ersatzspannungs- und Ersatzstromquelle, Kennlinienverhalten, Arbeitspunkt mit R<sub>L</sub>, Kennlinie als Grafik. Dazu Leerlauf + Belastung, zwei Messungen, Belastung bis U<sub>min</sub>.
2. **Quellen in Reihe und parallel**, Akku-Anlage.
3. **Gemischte Schaltung (1 Quelle) → Grundstromkreis:** als Formel `R1||R2+R3` eintippen oder zeichnen.
4. **Mehrere Quellen:** Schaltung zeichnen, Last markieren, Ersatzquelle per Überlagerung.
5. **Belasteter einstellbarer Spannungsteiler:** Teiler mit R<sub>L</sub>, Poti.
6. **Brückenschaltung:** Brückenstrom über die Ersatzquelle, R4 für gefordertes I5.
7. **Leistung, Anpassung, Wirkungsgrad.**

Das Zeichnen ist dasselbe Programm wie „Schaltung“, die gezeichnete Schaltung ist in beiden Add-ins dieselbe.

### ET LF1: Elektrotechnik Grundlagen
- **Schaltung als Formel:** Ihr tippt die Schaltung so ein, wie man sie aufschreibt, z. B. `R1||R2+R3`. Dabei ist F1 = R, F2 = `||` (parallel) und `+` = Reihe; Klammern sind erlaubt. Der Rechner zeigt den Rechenweg mit Bruchstrich, etwa R12 = R1·R2/(R1+R2). Gebt ihr eine Spannung oder einen Strom vor, verteilt er alle Teilströme und Teilspannungen. Verhältnisse wie U8/UE gibt er auch als Bruch aus.
- **Zweipoltheorie:** Ersatzspannungsquelle (UQ, Ri), Grundstromkreis mit RL, RL für eine gewünschte Leistung.
- **Widerstände:** Reihe und parallel, auch mit Leitwerten (z. B. `0.8mS`).
- **Teiler:** belasteter Spannungsteiler, auch über die Ersatzquelle, mit absoluter und relativer Abweichung. Dazu der Stromteiler.
- **Poti:** Schleiferkoeffizient k, Innenwiderstand R·(k−k²), Tabelle mit Abweichung und Kennlinien-Grafik. Außerdem rechnet es aus, welches RL für eine zulässige Abweichung nötig ist und welches k für ein gewünschtes U2′.
- **Quellen:** Ri/UQ/Ik, Quellen in Reihe und parallel, Akku-Anlagen, U/I-Diagramm.
- **Leistung:** P, Verlustleistung, Wirkungsgrad, Anpassung, elektrische Arbeit.
- **Brückenschaltung** mit Ersatzquelle (auch über den Kurzschlussstrom), **Transistor-Arbeitspunkt**, **Formelsammlung**.
- **Kondensatoren:** Schaltung als Formel wie bei R, z. B. `(C1+C2)||C3`. Ausgegeben werden C_ges, Ladung Q, Teilspannungen und Energie W. Dazu Platten-, Doppelleitungs- und Koax-Kapazität.
- **Netzwerk-Kontrolle:** Schaltungen mit mehreren Quellen über Knotennummern eingeben, um eigene Ergebnisse zu prüfen.

Einheiten tippt ihr über die F-Tasten: F1 = k, F2 = M, F3 = m, F4 = µ, F5 = S. Bei Kondensatoren gilt: F1 = p, F2 = n, F3 = µ, F4 = m.

### ET LF5: Magnetisches Feld, Arbeit und Energie
- **Magnetkreis-Rechner:** Alles Bekannte eintragen, das Gesuchte leer lassen. Der Rechner findet selbst den Weg über Θ = I·N, H = Θ/l, B = μ0·μr·H, Φ = B·A, L, Rm, Gm, die magnetische Energie und die Polkraft eines Haltemagneten. Er kann auch mit dem Ringkern (Da, Di) und einem runden Querschnitt rechnen.
- **Spulen: Induktivität L** mit einem eigenen Rechner je Spulenform: Zylinderspule, Ringspule (Toroid), Eisenkern mit quadratischem Querschnitt, jeweils mit und ohne Luftspalt, dazu Doppelleitung und Koaxialkabel. Bekannte Werte eintragen, den Rest rechnet das Add-in mit Formeln und Rechenweg aus, auch rückwärts (z. B. welcher Luftspalt s halbiert L: L/L0 = 0,5 eintragen). Beim Ringkern reichen Da und Di; beim Eisenkern reichen die Außenmaße und die Schenkelbreite a.
- **Kennlinien:** Sind nicht im Rechner gespeichert. B und H von der Kennlinie auf dem Blatt ablesen und in den Rechner eintragen (Magnetkreis-Rechner oder Luftspalt).
- **Eisenverluste:** Blechsorten vergleichen, PFe = p·m, Hystereseverluste.
- **Luftspalt:** μeff, Spaltlänge s, gescherte Kennlinie und benötigte Durchflutung.
- **Kräfte:** Leiter im Feld, zwei parallele Leiter, Lorentzkraft.
- **Induktion:** Φ(t)-Diagramm in Abschnitten mit Graph der Spannung, u = N·ΔΦ/Δt, Generator U = z·B·l·v.
- **Arbeit und Energie (AB6):** Pendel, Energieerhaltung, Aufzug, Ablaufberg mit Reibung, Mechanik-Rechner.
- **Leistung und Wirkungsgrad (AB7):** Bergfahrt, Wasserkraftwerk, Antriebsleistung, Pumpe, Lastprofil einer Turbine, Wirkungsgradkette.
- **Theorie:** Antworten zu den „Fragen zum Text“, Werkstoffe, magnetischer Kreis, Spulenformen und Ersatzschaltbild mit Luftspalt.

Längen gebt ihr in m ein, mit Vorsatz per F-Taste: F5 = c (30c = 30 cm), F3 = m (4m = 4 mm oder 4 ms). Leere Felder zählen als „gesucht“ bzw. 0.

### ET LF2: Messabweichung und Messunsicherheit (früher „Messab“)
- **Messabweichung:** absolut und relativ, vollständiges Messergebnis.
- **Systematische Messabweichungen** wie in der Übung: Laborkabel (Leitungswiderstand), strom- und spannungsrichtige Messung, Längenausdehnung eines Maßbands, Kalibrierung mit zwei Punkten (Thermoelement, Offset und Maßstabsfehler).
- **Statistik:** Mittelwert, s und σ, Vertrauensbereich mit der kompletten t-Tabelle (68,26 / 90 / 95 / 98 / 99 / 99,5 / 99,73 %).
- **Histogramm** direkt aus den Messwerten, auch mit eigenen und ungleich breiten Klassen. Die Grenzen lassen sich „[a, b)“, „(a, b]“ oder zur Mitte hin geschlossen setzen, wie in der Zylinder-Übung. Dazu die relative Häufigkeitsdichte und die Wahrscheinlichkeit für einen Bereich.
- **Zentraler Grenzwertsatz** mit 1 bis 6 Würfeln, als Histogramm mit Normalverteilung.
- **Normalverteilung**, **Fehlerfortpflanzung** (eigene Formel mit partiellen Ableitungen), **totales Differential**, Messgeräte und die Theorie aus den Folien.

Wer schon „Messab“ (MESSAB.g3a) auf dem Rechner hat, löscht es und kopiert ETLF2.g3a.

### Masche: Maschenstromanalyse
Schritt für Schritt wie im Unterricht: Bauteile eingeben, Verknüpfungen, Maschensätze, dann der komplette Lösungsweg mit allen Strömen. Ein Beispiel aus dem Heft ist eingebaut.

### Quadfkt: Quadratische Funktionen
Funktion eingeben (z. B. `2(x-3)^2+6`) und Scheitel, Nullstellen und alle Formen mit Rechenweg bekommen. Außerdem:
- Gleichungen lösen
- Funktion aus Scheitel + Punkt, Nullstellen + Punkt, 3 Punkten oder Normalparabel + 2 Punkten
- Schnitt Gerade/Parabel
- Graph mit Trace und Zoom, Wertetabelle

### Parabel und Mythos
Zum Üben: Parabel hat einen Lern-Modus mit Tipps, Training mit Zeitlimit und Sprint. In Mythos kämpft ihr mit richtig gelösten Aufgaben gegen Monster.

## ⌨️ Bedienung (gilt für alle Add-ins)

| Taste | Funktion |
|---|---|
| ▲ ▼ / EXE | im Menü auswählen |
| ◀ ▶ | Cursor im Eingabefeld bewegen, im Rechenweg seitenweise blättern |
| DEL / AC | Zeichen löschen / ganzes Feld leeren |
| F1 … F6 | Funktionen in der unteren Leiste (Graph, Eingabe ändern, …) |
| EXIT | einen Schritt zurück |
| MENU | ins Casio-Hauptmenü. Beim Zurückkommen ist alles noch da |
| SHIFT + AC/ON | Rechner ausschalten. Nach 5 Minuten ohne Tastendruck schaltet er sich selbst ab |

Quadfkt, ET LF1, ET LF2 und ET LF5 merken sich die letzten Eingaben und das **letzte Ergebnis**, auch nach dem Ausschalten oder einem Wechsel in eine andere App. Das Ergebnis steht im Hauptmenü unter „Letztes Ergebnis anzeigen“.

## ❓ Probleme

- **Add-in erscheint nicht im Menü:** Die Datei liegt in einem Unterordner oder die ZIP war nicht entpackt. Die `.g3a` gehört direkt ins Hauptverzeichnis des Rechners.
- **Rechenweg passt nicht auf den Bildschirm:** Mit ▲ ▼ scrollen. Zu breite Brüche erscheinen in normaler Schreibweise mit `/`.
- **Fehler gefunden?** Ein Foto vom Bildschirm und die Eingabe an mich schicken, oder hier ein [Issue](../../issues) anlegen.

---

<details>
<summary><b>Für Bastler: selbst bauen</b></summary>

Die Add-ins sind in C geschrieben, mit dem [fxSDK](https://git.planet-casio.com/Lephenixnoir/fxsdk) und [gint](https://git.planet-casio.com/Lephenixnoir/gint) von Lephenixnoir. Für neuere fx-CG50 (OS 3.81) wird gint mit einem Display-Fix gebaut, siehe [.github/workflows/build.yml](.github/workflows/build.yml).

- Bei jedem Hochladen baut GitHub Actions alle Add-ins, testet die Rechenkerne und aktualisiert danach die Downloads.
- Bauen am eigenen PC: [ANLEITUNG.md](ANLEITUNG.md) (WSL + fxSDK), danach `fxsdk build-cg` im jeweiligen Ordner.
- Tests am PC: `make -f Makefile.tests` im jeweiligen Ordner. Die Rechenkerne werden dabei mit den Aufgaben von den Arbeitsblättern geprüft.

| Ordner | Inhalt |
|---|---|
| `src/` | Quadfkt (Rechenkern `core.c`, wird auch von ET LF1, ET LF2 und ET LF5 genutzt) |
| `etlf1/`, `etlf5/`, `messab/` (= ET LF2), `masche/`, `parabel/`, `mythos/` | die anderen Add-ins |
| `common/` | gemeinsame Teile: Tasten, Ausschalten, Speichern, Bruch-Darstellung |
| `classpad/` | ClassPad-Versionen und das Werkzeug zum Erzeugen der `.xcp`-Dateien |
| `tests/` | Ersatz-Header für Syntax-Tests ohne Rechner |

</details>
