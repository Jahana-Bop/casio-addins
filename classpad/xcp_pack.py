# Wandelt ClassPad-Basic-Quelltexte (UTF-8, .txt) in .xcp-Dateien fuer den
# Casio ClassPad II (fx-CP400) um. Die .xcp-Datei kommt per USB auf den Rechner
# und wird dort ueber System -> Speicher -> "Speicher anzeigen & importieren" eingelesen.
#
# Dateiformat nach SnailMath (github.com/SnailMath/classpad, file_formats/xcp.md)
# und den Beispielen aus github.com/s3ansh33p/ClasspadCompiler.
# WICHTIG: Die Datei kommt als TEXT-Datei auf den Rechner (Kennung 0, kein uebersetzter Teil).
# Echte Programme (z.B. SnailMath/OldTicTacToe, TTT_0800) haben Kennung 1 und hinter dem Text
# einen vom Rechner erzeugten Token-Teil mit Sprungadressen - den bauen wir NICHT nach.
# Auf dem ClassPad deshalb: Programm-Editor -> Datei oeffnen -> [Edit] -> [Mode Change] -> ['Normal]
# -> speichern. Dabei uebersetzt der Rechner den Text selbst (Casio-Handbuch fx-CP400).
#
# Aufruf:  python xcp_pack.py            -> alle src/*.txt nach xcp/*.xcp
#          python xcp_pack.py --selftest -> Pruefsumme an echten Beispieldateien testen
import os
import sys

# Sonderzeichen: ClassPad benutzt eigene 2-Byte-Codes (Tabelle aus DaniPhii/txt2xcp NOTES.md)
SONDER = {
    "⇒": b"\xee\x0f", "≠": b"\xee\x11", "≤": b"\xee\x12", "≥": b"\xee\x13",
    "×": b"\xee\x10", "÷": b"\xee\x15", "±": b"\xee\x14", "√": b"\xee\x50",
    "π": b"\xee\x04", "°": b"\xee\x06", "→": b"\xee\x65", "…": b"\xee\x8f",
    "ä": b"\xed\x04", "ö": b"\xed\x17", "ü": b"\xed\x1c", "ß": b"\xed\x1f",
    "Ä": b"\xec\x05", "Ö": b"\xec\x17", "Ü": b"\xec\x1c",
    "²": b"\xed\xf2", "³": b"\xed\xf3", "▶": b"\xee\x86",
}


def kodieren(text):
    """Text (UTF-8) -> ClassPad-Bytes. Zeilenende = 0x0D, Kommentare mit ## werden entfernt."""
    zeilen = []
    for z in text.replace("\r\n", "\n").split("\n"):
        if z.lstrip().startswith("##"):      # nur fuer uns, kommt nicht auf den Rechner
            continue
        z = z.strip()
        if z == "":
            continue
        zeilen.append(z)
    out = bytearray()
    for i, z in enumerate(zeilen):
        if i:
            out += b"\r"
        for ch in z:
            if ch in SONDER:
                out += SONDER[ch]
            elif 0x20 <= ord(ch) < 0x7f:
                out.append(ord(ch))
            else:
                raise ValueError("Zeichen nicht erlaubt: %r in Zeile: %s" % (ch, z))
    return bytes(out)


class Schreiber:
    """Schreibt Bytes und fuehrt die Pruefsumme mit (0 minus alle Werte, 8 Bit)."""

    def __init__(self):
        self.b = bytearray()
        self.sum = 0

    def roh(self, data):
        self.b += data
        for x in data:
            self.sum = (self.sum - x) & 0xFF

    def hexbyte(self, n):            # Zahl als 2 Hex-Ziffern; zaehlt mit ihrem Zahlenwert
        self.b += b"%02x" % n
        self.sum = (self.sum - n) & 0xFF

    def hexlong(self, n):
        for s in (24, 16, 8, 0):
            self.hexbyte((n >> s) & 0xFF)


def xcp(name, daten, ordner="main", pad=b"\x00"):
    assert 1 <= len(name) <= 8 and name.isalnum() and not name[0].isdigit()
    w = Schreiber()
    w.roh(b"VCP.XDATA\x00")
    w.hexlong(0x5F4D4353)
    w.hexbyte(len(ordner) + 1)
    w.roh(ordner.encode() + b"\x00")
    w.hexbyte(len(name) + 1)
    w.roh(name.encode() + b"\x00")
    w.hexlong(0x31)
    w.roh(ordner.encode().ljust(16, b"\xff"))
    w.roh(name.encode().ljust(16, b"\xff"))
    rumpf = len(daten) + 4 + 9 + 2
    padn = (-rumpf) & 3
    laenge = rumpf + padn
    w.roh(laenge.to_bytes(4, "big"))
    w.roh(b"GUQ" + b"\xff" * 10)
    w.hexlong(laenge)
    w.roh((len(daten) + 3).to_bytes(4, "little"))
    w.roh(b"\x00" * 9)
    w.roh(daten)
    w.roh(b"\x00\xff")
    w.roh(pad * padn)
    s = w.sum
    w.hexbyte(s)
    return bytes(w.b)


def selbsttest():
    # 1) Datei "AEAN-(Program).xcp" aus s3ansh33p/ClasspadCompiler (Notes.md), Fuellbyte 0x11
    h = ("5643502E584441544100356634643433353330356D61696E0030354145414E0030303030303033316D61696E"
         "FFFFFFFFFFFFFFFFFFFFFFFF4145414EFFFFFFFFFFFFFFFFFFFFFFFF0000001C475551FFFFFFFFFFFFFFFFFFFF"
         "30303030303031630E00000000000000000000000048656C6C6F20576F726C6400FF11113338")
    ok1 = xcp("AEAN", b"Hello World", pad=b"\x11") == bytes.fromhex(h)
    # 2) dieselbe Datei mit Namen BEAN (Pruefsumme laut Quelle "36")
    ok2 = xcp("BEAN", b"Hello World", pad=b"\x11")[-2:] == b"36"
    print("Selbsttest AEAN:", "OK" if ok1 else "FEHLER")
    print("Selbsttest BEAN:", "OK" if ok2 else "FEHLER")
    return ok1 and ok2


def main():
    if not selbsttest():
        sys.exit(1)
    if "--selftest" in sys.argv:
        return
    hier = os.path.dirname(os.path.abspath(__file__))
    src = os.path.join(hier, "src")
    ziel = os.path.join(hier, "xcp")
    os.makedirs(ziel, exist_ok=True)
    for f in sorted(os.listdir(src)):
        if not f.endswith(".txt"):
            continue
        name = f[:-4]
        with open(os.path.join(src, f), encoding="utf-8") as fh:
            text = fh.read()
        # "#INCLUDE datei" fuegt einen gemeinsamen Baustein ein (z.B. frage.inc)
        zeilen = []
        for z in text.splitlines():
            if z.startswith("#INCLUDE "):
                with open(os.path.join(src, z.split()[1]), encoding="utf-8") as fh:
                    zeilen.append(fh.read())
            else:
                zeilen.append(z)
        daten = kodieren("\n".join(zeilen))
        if len(daten) > 30000:
            raise SystemExit("%s ist zu gross (%d Bytes)" % (name, len(daten)))
        with open(os.path.join(ziel, name + ".xcp"), "wb") as fh:
            fh.write(xcp(name, daten))
        print("%-8s %6d Bytes" % (name, len(daten)))


if __name__ == "__main__":
    main()
