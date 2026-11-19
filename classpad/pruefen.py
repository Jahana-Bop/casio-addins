# Prueft die ClassPad-Quelltexte: Bloecke (If/IfEnd, For/Next, ...), Klammern, Anfuehrungszeichen.
import os, re, sys
src = os.path.join(os.path.dirname(os.path.abspath(__file__)), "src")
fehler = 0
paare = {"IfEnd": "If", "Next": "For", "WhileEnd": "While", "LpWhile": "Do"}
for f in sorted(os.listdir(src)):
    if not f.endswith(".txt"): continue
    zeilen = []
    for z in open(os.path.join(src, f), encoding="utf-8").read().splitlines():
        if z.startswith("#INCLUDE "):
            zeilen += open(os.path.join(src, z.split()[1]), encoding="utf-8").read().splitlines()
        else: zeilen.append(z)
    stapel = []; vorher = ""
    for nr, z in enumerate(zeilen, 1):
        z = z.strip()
        if not z or z.startswith("##"): continue
        ohne = re.sub(r'"[^"]*"', '""', z)
        if z.count('"') % 2: print(f, nr, "Anfuehrungszeichen:", z); fehler += 1
        for a, b in ("()", "[]", "{}"):
            if ohne.count(a) != ohne.count(b): print(f, nr, "Klammer", a, z); fehler += 1
        w = ohne.split()[0]
        if w in ("If", "For", "While", "Do"): stapel.append((w, nr))
        if w == "Then" and not vorher.startswith("If "): print(f, nr, "Then ohne If davor"); fehler += 1
        if w in ("Else", "Then") and (not stapel or stapel[-1][0] != "If"): print(f, nr, w, "ausserhalb If"); fehler += 1
        if w in paare:
            if not stapel or stapel[-1][0] != paare[w]: print(f, nr, w, "passt nicht zu", stapel[-1] if stapel else None); fehler += 1
            else: stapel.pop()
        if w == "If" and "Then" in ohne: print(f, nr, "Then in derselben Zeile"); fehler += 1
        vorher = z
    if stapel: print(f, "offene Bloecke:", stapel); fehler += 1
    print("%-12s %4d Zeilen geprueft" % (f, len(zeilen)))
print(fehler, "Fehler"); sys.exit(fehler != 0)
