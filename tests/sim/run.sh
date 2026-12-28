#!/bin/sh
# From the project root on Linux with g++, libcrypto and an original LeanSF.dll.
set -eu
if [ "$#" -eq 0 ]; then echo 'Pass the original LeanSF.dll path(s).'; exit 2; fi
exe=$(mktemp)
trap 'rm -f "$exe"' EXIT
g++ -O2 -std=c++23 -Werror -Isrc -Itests/sim tests/sim/prompts.cpp -o "$exe"
"$exe"
g++ -O2 -std=c++23 -Werror -Wno-cast-function-type -Isrc -Itests/sim tests/sim/adapter.cpp -lcrypto -pthread -o "$exe"
for dll in "$@"; do
    for scenario in missing ordinal foreign stub write tick menu conflict valid; do
        "$exe" "$dll" "$scenario"
    done
    echo "PASS: 9 simulated input/menu and installation scenarios for $dll"
done
