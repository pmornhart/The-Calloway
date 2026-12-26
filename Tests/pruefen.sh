#!/usr/bin/env bash
# Baut den Spielkern und laesst alle Pruefungen gleichzeitig laufen. Mit --streng zusaetzlich mit Speicherpruefung.
set -euo pipefail
cd "$(dirname "$0")/.."; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
python3 Tools/story_bauen.py --check
python3 Tools/regie_pruefen.py
python3 Tests/stimmen_test.py
python3 Tools/szenen_bauen.py --check
python3 Tools/lippen_bauen.py pruefe
F=(-std=c++20 -O1 -Wall -Wextra -Wshadow -Wconversion -Werror -ISource/TheCalloway/Core); [[ "${1:-}" == --streng ]] && F+=(-g "-fsanitize=address,undefined" -fno-sanitize-recover=all)
g++ "${F[@]}" -c Source/TheCalloway/Core/CallowayCore.cpp -o "$T/kern.o" & A=$!
g++ "${F[@]}" -c Source/TheCalloway/Core/CallowayStadt.cpp -o "$T/stadt.o" & B=$!
g++ "${F[@]}" -c Source/TheCalloway/Core/CallowayHandy.cpp -o "$T/handy.o" & C=$!
g++ "${F[@]}" Tests/figur.cpp -o "$T/figur" & D=$!
N=(); for n in Wetter Stadtbild Karte Lage; do g++ "${F[@]}" -c "Source/TheCalloway/Core/Calloway$n.cpp" -o "$T/$n.o" & N+=($!); done; g++ "${F[@]}" -c Tests/stadtbild_test.cpp -o "$T/bildtest.o" & N+=($!)
g++ "${F[@]}" -c Tests/core_test.cpp -o "$T/test.o"; wait $A; wait $B; wait $C; wait $D; "$T/figur"; g++ "${F[@]}" "$T/kern.o" "$T/stadt.o" "$T/handy.o" "$T/test.o" -o "$T/test"
for i in "${N[@]}"; do wait "$i"; done; g++ "${F[@]}" "$T"/{kern,stadt,handy,Wetter,Stadtbild,Karte,Lage,bildtest}.o -o "$T/bildtest"; "$T/bildtest"
L=(story welt stadt handy waffe{0..5} speichern balance zeit); P=(); for t in "${L[@]}"; do "$T/test" $t >"$T/$t.log" 2>&1 & P+=($!); done
R=0; for i in "${P[@]}"; do wait "$i" || R=1; done; for t in "${L[@]}"; do cat "$T/$t.log"; done; exit $R
