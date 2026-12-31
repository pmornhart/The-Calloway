#!/usr/bin/env bash
# Baut den Spielkern und laesst alle Pruefungen gleichzeitig laufen. Mit --streng zusaetzlich mit Speicherpruefung.
# Jede Pruefung laeuft zu Ende, auch wenn eine andere scheitert. Am Ende steht, welche gescheitert sind.
set -uo pipefail
cd "$(dirname "$0")/.."; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
F=(-std=c++20 -O1 -Wall -Wextra -Wshadow -Wconversion -Werror -ISource/TheCalloway/Core); [[ "${1:-}" == --streng ]] && F+=(-g "-fsanitize=address,undefined" -fno-sanitize-recover=all)
P=(); N=(); los() { local n="$1"; shift; ("$@") >"$T/$n.log" 2>&1 & P+=($!); N+=("$n"); }
einzeln() { g++ "${F[@]}" "Tests/$1.cpp" -o "$T/$1" && "$T/$1"; }
los story_daten python3 Tools/story_bauen.py --check
los plausch python3 Tools/plausch_bauen.py --check
los filme python3 Tools/filme_bauen.py --check
los regie python3 Tools/regie_pruefen.py
los stimmen python3 Tests/stimmen_test.py
los faecher python3 Tests/faecher_pruefen.py
los einrichten python3 Tests/einrichten_test.py
los bauteile python3 Tests/bauteile_pruefen.py
los neuigkeiten python3 Tests/neuigkeiten_pruefen.py
los szenen python3 Tools/szenen_bauen.py --check
los lippen python3 Tools/lippen_bauen.py pruefe
for t in figur tuer_test blick_test fahrt_test verkehr_test glas_test deckung_test spaeh_test polizei_test; do los "$t" einzeln "$t"; done
TS=(); for t in Tests/{core,anleitung,stadtbild,laden,orte,film,ufer,raum,hausraum,fluss,netz,ring,weiser,stau}_test.cpp; do [[ -f $t ]] && TS+=("$(basename "$t" _test.cpp)"); done
O=(); for n in Source/TheCalloway/Core/*.cpp; do g++ "${F[@]}" -c "$n" -o "$T/kern_$(basename "$n" .cpp).o" & O+=($!); done
for n in "${TS[@]}"; do g++ "${F[@]}" -c "Tests/${n}_test.cpp" -o "$T/${n}_test.o" & O+=($!); done
R=0; for i in "${O[@]}"; do wait "$i" || R=1; done
if [[ $R == 0 ]]; then ar rcs "$T/libkern.a" "$T"/kern_*.o && for n in "${TS[@]}"; do g++ "${F[@]}" "$T/${n}_test.o" "$T/libkern.a" -o "$T/$n" || R=1; done; fi
if [[ $R == 0 ]]; then
	for n in "${TS[@]}"; do [[ $n == core ]] || los "$n" "$T/$n"; done
	for t in story welt stadt handy waffe{0..5} speichern neustart balance arm zeit ruhe strasse apps sprueche runde; do los "$t" "$T/core" "$t"; done
else R=1; echo "FEHLER: Spielkern baut nicht"; fi
W=(); for i in "${!P[@]}"; do wait "${P[$i]}" || { R=1; W+=("${N[$i]}"); }; done
for n in "${N[@]}"; do cat "$T/$n.log"; done
[[ $R == 0 ]] && echo "OK: alle ${#N[@]} Pruefungen bestanden" || echo "GESCHEITERT: ${W[*]:-Bau}"; exit $R
