# QUADFKT als Add-in (.g3a) für den Casio fx-CG50

Mit diesem Ordner baust du an deinem PC eine Datei `QUADFKT.g3a`. Die kopierst du auf den Rechner, dann steht **Quadfkt** im Hauptmenü (wie Physium).

> Wichtig: Add-ins sind im Prüfungsmodus gesperrt. In Klassenarbeiten mit Prüfungsmodus kannst du sie nicht nutzen.

## Was das Add-in kann

Es kann das Gleiche wie das BASIC-Programm, nur bequemer: ein großer Bildschirm mit Farben, ein Rechenweg ohne Längenbegrenzung zum Durchscrollen, ein Graph mit Trace und Zoom.

| Menü | Wofür |
|---|---|
| 1 Funktion eingeben | Term wie im Buch eintippen, z.B. `2(x-3)^2+6` oder `(90-x)(330+6x)` |
| 2 Gleichung lösen | linke und rechte Seite, z.B. `4x^2` und `8(x-4)^2+12` |
| 3 Scheitel + Punkt | Flugkurve, Brücke, Golfball |
| 4 Nullstellen + Punkt | Golfball, Gateway Arch |
| 5 3 Punkte | Erlösfunktion aus drei Wertepaaren |
| 6 Gerade + Parabel | Schnittpunkte |
| 7–9 | allgemeine Form, Scheitelpunktform, Linearfaktorform |

Im Rechenweg: ▲▼ scrollen, ◀▶ seitenweise. F1 Graph, F2 Y-Wert, F3 x zu einem y-Wert, F4 Wertetabelle, F6 zurück ins Menü.
Im Graph: ◀▶ Trace, F1 springt zu Scheitel/Nullstellen/Schnittpunkten, + und − zoomen, EXIT zurück.

Tasten beim Eintippen: X,θ,T = x, x² = ^2, ^ = Potenz, (−) oder − = Minus, DEL löscht ein Zeichen, AC löscht das Feld, EXE = weiter.

## Schritt 1: Linux unter Windows einrichten (einmalig)

Das fxSDK (das Werkzeug, das C-Code in eine .g3a übersetzt) läuft nur unter Linux. Unter Windows nimmst du dafür WSL.

1. PowerShell **als Administrator** öffnen und eingeben:
   ```
   wsl --install
   ```
2. PC neu starten. Danach öffnet sich „Ubuntu“ und fragt nach einem Benutzernamen und Passwort. Merk dir das Passwort.

(Auf einem Mac oder Linux-PC fällt dieser Schritt weg.)

## Schritt 2: fxSDK installieren (einmalig, dauert 30–60 Minuten)

In Ubuntu nacheinander eingeben:

```
sudo apt update
sudo apt install -y curl git python3 python3-pil build-essential cmake pkg-config \
  libpng-dev libusb-1.0-0-dev libsdl2-dev libglib2.0-dev libudisks2-dev \
  libmpfr-dev libmpc-dev libgmp-dev texinfo flex bison
curl "https://git.planet-casio.com/Lephenixnoir/GiteaPC/raw/branch/master/install.sh" -o /tmp/giteapc-install.sh
bash /tmp/giteapc-install.sh
```

Terminal schließen und neu öffnen, dann:

```
giteapc install Lephenixnoir/fxsdk Lephenixnoir/sh-elf-binutils Lephenixnoir/sh-elf-gcc Lephenixnoir/OpenLibm Vhex-Kernel-Core/fxlibc Lephenixnoir/gint
```

Das übersetzt unter anderem einen kompletten C-Compiler und dauert lange. Falls ein Befehl nicht klappt: Die aktuelle Anleitung steht im fxSDK-Projekt auf git.planet-casio.com (Lephenixnoir/fxsdk). Du kannst auch Claude am PC die Fehlermeldung zeigen.

## Schritt 3: Add-in bauen

1. Entpacke diesen Ordner z.B. nach `C:\Users\DEINNAME\quadfkt-addin`.
2. In Ubuntu:
   ```
   cd /mnt/c/Users/DEINNAME/quadfkt-addin
   fxsdk build-cg
   ```
3. Danach liegt im Ordner die Datei **QUADFKT.g3a**.

## Schritt 4: Auf den Rechner kopieren

1. Rechner per USB-Kabel an den PC anschließen.
2. Auf dem Rechner erscheint „Select Connection Mode“: **F1 (USB Flash)** drücken.
3. Am PC erscheint ein neues Laufwerk. Kopiere `QUADFKT.g3a` direkt hinein (nicht in einen Unterordner).
4. Am PC das Laufwerk auswerfen und warten, bis der Rechner fertig ist.
5. MENU drücken: **Quadfkt** steht jetzt im Hauptmenü.

## Mit Claude am PC (VS Code)

Öffne den Ordner in VS Code und starte Claude Code darin. Die Datei `CLAUDE.md` erklärt Claude, wie das Projekt aufgebaut ist. Wenn `fxsdk build-cg` Fehler meldet, sag Claude einfach: „Bau das Add-in mit fxsdk build-cg und behebe die Fehler.“

## Am PC testen ohne Rechner

```
make -f Makefile.tests
```

Das prüft den Rechenkern mit den Aufgaben vom Arbeitsblatt (Tabelle, Aufgaben 2, 4, 5a–f, 6, 9, 10, 12, 13).
