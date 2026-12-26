#!/usr/bin/env bash
# Build backend web dari library C++ apa adanya (src/ tidak diubah).
# Jalankan dari folder web/:  ./build.sh
set -euo pipefail
cd "$(dirname "$0")"
g++ -std=c++11 -O2 -Wall -Wextra \
  -I ../src ../src/IslamicTool.cpp backend/main.cpp \
  -o backend/islamictool-server
echo "Terbuild: backend/islamictool-server"
echo "Jalankan: ./backend/islamictool-server 8080  lalu buka http://127.0.0.1:8080/"
