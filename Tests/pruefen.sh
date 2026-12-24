#!/usr/bin/env bash
# Baut den Spielkern und laesst alle Pruefungen gleichzeitig laufen. Mit --streng zusaetzlich mit Speicherpruefung.
set -euo pipefail
cd "$(dirname "$0")/.."; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
python3 Tools/story_bauen.py --check
python3 Tools/regie_pruefen.py
python3 Tests/stimmen_test.py
F=(-std=c++20 -O1 -Wall -Wextra -Wshadow -Wconversion -Werror -ISource/TheCalloway/Core); [[ "${1:-}" == --streng ]] && F+=(-g "-fsanitize=address,undefined" -fno-sanitize-recover=all)
g++ "${F[@]}" -c Source/TheCalloway/Core/CallowayCore.cpp -o "$T/kern.o" & A=$!
g++ "${F[@]}" -c Tests/core_test.cpp -o "$T/test.o"; wait $A; g++ "${F[@]}" "$T/kern.o" "$T/test.o" -o "$T/test"
P=(); for t in story welt speichern balance zeit; do "$T/test" $t >"$T/$t.log" 2>&1 & P+=($!); done
R=0; for i in "${P[@]}"; do wait "$i" || R=1; done; for t in story welt speichern balance zeit; do cat "$T/$t.log"; done; exit $R
