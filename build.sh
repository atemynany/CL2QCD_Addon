#!/usr/bin/env bash
# Build the ILDG -> topcharge-format converter.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p bin
CXX="${CXX:-c++}"
$CXX -std=c++17 -O2 -Wall -Wextra -o bin/ildg_to_topcharge src/ildg_to_topcharge.cpp
echo "built: bin/ildg_to_topcharge"
