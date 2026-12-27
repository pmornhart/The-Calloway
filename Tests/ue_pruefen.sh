#!/usr/bin/env bash
# Prueft den Unreal-Code gegen eine Attrappe (Schreibweise, Typen, verdeckte Namen). Ersetzt keinen echten Build.
set -euo pipefail
cd "$(dirname "$0")/.."; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT; Q=Source/TheCalloway
# Unreal bricht ab, wenn zwei Quelldateien gleich heissen, auch in verschiedenen Ordnern
Doppelt=$(find "$(git rev-parse --show-toplevel)/Source" \( -name '*.cpp' -o -name '*.h' \) -printf '%f\n' | tr 'A-Z' 'a-z' | sort | uniq -d)
[ -z "$Doppelt" ] || { echo "FEHLER: Dateiname doppelt, das baut Unreal nicht: $Doppelt"; exit 1; }
grep -rhoE '#include "[^"]+"' $Q/*.h $Q/*.cpp | sed 's/#include "//;s/"//' | sort -u | while read -r h; do
	[[ -e "$Q/$h" ]] || { mkdir -p "$T/$(dirname "$h")"; echo '#include "ue.h"' >"$T/$h"; }
done
# Wie das Unreal Header Tool: je Klasse Super und StaticClass bereitstellen
for h in "$Q"/*.h; do n=$(basename "$h" .h); awk -v n="$n" 'BEGIN{print "#include \"ue.h\"\n#undef CURRENT_FILE_ID\n#define CURRENT_FILE_ID " n} /^class [A-Za-z]+ : public /{split($0,a," ");k=a[2];b=a[5]} /GENERATED_BODY/{print "#define " n "_" FNR " public: using Super = " b "; static UClass* StaticClass(); private:"}' "$h" >"$T/$n.generated.h"; done
# Was der Code nur ueber seinen Namen laedt, muss ausdruecklich ins fertige Paket, sonst fehlt es dort (im Editor faellt das nicht auf)
for d in $(grep -rhoE '"/(Engine|Game)/[A-Za-z0-9_]+' $Q/*.cpp | tr -d '"' | sort -u); do
	grep -qF "+DirectoriesToAlwaysCook=(Path=\"$d\")" Config/DefaultGame.ini || { echo "FEHLER: $d fehlt in Config/DefaultGame.ini (DirectoriesToAlwaysCook)"; exit 1; }
done
# Die Attrappe kennt alle Klassen auf einmal. Ein fehlendes #include faellt deshalb nur hier auf, im echten Build erst mit C2027.
python3 "$(git rev-parse --show-toplevel)/Tests/kopfdateien_pruefen.py" || exit 1
# clang meldet nicht jede verdeckte Variable. Deshalb zusaetzlich: kein oertlicher Name darf heissen wie ein Feld der Unreal-Klassen (FVerdeckt in ue.h), sonst bricht der echte Build mit C4458
python3 - $(ls $Q/*.cpp | grep -v Instance) <<'PY'
import re, sys
namen = set(" ".join(re.findall(r"FVerdeckt ([\w, ]+);", open("Tests/ue_attrappe/ue.h", encoding="utf-8").read())).replace(",", " ").split())
schlecht = 0
for datei in sys.argv[1:]:
    for nr, zeile in enumerate(open(datei, encoding="utf-8-sig"), 1):
        zeile = re.sub(r'"[^"]*"|//.*', '""', zeile)
        for m in re.finditer(r"(?:\b(?!return\b|else\b|new\b|delete\b)[A-Za-z_][\w:<>]*[*&]*\s+[*&]?|,\s*)(\w+)\s*(?==[^=]|:[^:]|;|\)|,)", zeile):
            if m.group(1) in namen and not m.group(0).startswith(","):
                schlecht += 1; print(f"FEHLER: {datei}:{nr}: {m.group(1)} heisst wie ein Feld einer Unreal-Klasse")
sys.exit(schlecht > 0)
PY
# Unreal legt mehrere Dateien zu einer zusammen (Unity Build). Gleiche Namen in zwei Dateien fallen erst dann auf.
ls $Q/Core/*.cpp $Q/Calloway*.cpp | sed "s|.*|#include \"$PWD/&\"|" >"$T/CallowayAlles.cpp"
P=(); for f in "$T/CallowayAlles.cpp" $Q/Calloway*.cpp; do
	clang++ -std=c++20 -fsyntax-only -ferror-limit=40 -Wall -Wextra -Wshadow-all -Wno-undefined-inline -Wno-undefined-internal -Wno-undefined-var-template -Wno-overloaded-virtual -Wno-unused-parameter -Wno-invalid-utf8 -Wno-mismatched-tags -Werror -I"$T" -ITests/ue_attrappe -I$Q -I$Q/Core "$f" >"$T/$(basename "$f").log" 2>&1 & P+=($!)
done
R=0; for p in "${P[@]}"; do wait "$p" || R=1; done; cat "$T"/*.log; [[ $R == 0 ]] && echo "OK: $(ls $Q/Calloway*.cpp | wc -l) Unreal-Dateien geprueft, einzeln und zusammengelegt (gegen Attrappe, nicht gegen Unreal)"; exit $R
