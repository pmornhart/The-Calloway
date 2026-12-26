#!/usr/bin/env bash
# Baut den Spielkern und laesst alle Pruefungen gleichzeitig laufen. Mit --streng zusaetzlich mit Speicherpruefung.
# Jede Pruefung laeuft zu Ende, auch wenn eine andere scheitert. Am Ende steht, welche gescheitert sind.
set -uo pipefail
cd "$(dirname "$0")/.."; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
F=(-std=c++20 -O1 -Wall -Wextra -Wshadow -Wconversion -Werror -ISource/TheCalloway/Core); [[ "${1:-}" == --streng ]] && F+=(-g "-fsanitize=address,undefined" -fno-sanitize-recover=all)
P=(); N=(); los() { local n="$1"; shift; ("$@") >"$T/$n.log" 2>&1 & P+=($!); N+=("$n"); }
einzeln() { g++ "${F[@]}" "Tests/$1.cpp" -o "$T/$1" && "$T/$1"; }
los story_daten python3 Tools/story_bauen.py --check
los filme python3 Tools/filme_bauen.py --check
los regie python3 Tools/regie_pruefen.py
los stimmen python3 Tests/stimmen_test.py
los szenen python3 Tools/szenen_bauen.py --check
los lippen python3 Tools/lippen_bauen.py pruefe
for t in figur fahrt_test verkehr_test glas_test deckung_test spaeh_test; do los "$t" einzeln "$t"; done
O=(); for n in Core Stadt Handy Film Wetter Stadtbild Karte Lage Bruecke Becken; do g++ "${F[@]}" -c "Source/TheCalloway/Core/Calloway$n.cpp" -o "$T/$n.o" & O+=($!); done
for n in core stadtbild laden ufer raum; do g++ "${F[@]}" -c "Tests/${n}_test.cpp" -o "$T/${n}_test.o" & O+=($!); done
R=0; for i in "${O[@]}"; do wait "$i" || R=1; done
if [[ $R == 0 ]] && g++ "${F[@]}" "$T"/{Core,Stadt,Handy,Film,core_test}.o -o "$T/test" && g++ "${F[@]}" "$T"/{Core,Stadt,Handy,Wetter,Stadtbild,Karte,Lage,Bruecke,Becken,stadtbild_test}.o -o "$T/bildtest" && g++ "${F[@]}" "$T"/{Core,Stadt,Handy,Lage,laden_test}.o -o "$T/ladentest" && g++ "${F[@]}" "$T"/{Core,Stadt,Handy,Lage,Stadtbild,Bruecke,Becken,ufer_test}.o -o "$T/ufertest" && g++ "${F[@]}" "$T"/{Core,Stadt,Handy,Lage,raum_test}.o -o "$T/raumtest"; then
	los stadtbild "$T/bildtest"
	los laden "$T/ladentest"; los ufer "$T/ufertest"; los raum "$T/raumtest"
	for t in story welt stadt handy waffe{0..5} speichern neustart balance zeit ruhe strasse apps sprueche; do los "$t" "$T/test" "$t"; done
else R=1; echo "FEHLER: Spielkern baut nicht"; fi
W=(); for i in "${!P[@]}"; do wait "${P[$i]}" || { R=1; W+=("${N[$i]}"); }; done
for n in "${N[@]}"; do cat "$T/$n.log"; done
[[ $R == 0 ]] && echo "OK: alle ${#N[@]} Pruefungen bestanden" || echo "GESCHEITERT: ${W[*]:-Bau}"; exit $R
