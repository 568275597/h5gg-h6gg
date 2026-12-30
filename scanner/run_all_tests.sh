#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

CXX="${CXX:-g++}"
FLAGS=(-std=c++17 -O2 -Wall -Wextra -pedantic -I .)

echo "================================"
echo "Building all scanner test suites"
echo "================================"

"$CXX" "${FLAGS[@]}" main.cpp scanner.cpp -o main_tests.exe
"$CXX" "${FLAGS[@]}" stage4.cpp scanner.cpp -o stage4.exe
"$CXX" "${FLAGS[@]}" stage5.cpp scanner.cpp -o stage5.exe
"$CXX" "${FLAGS[@]}" stage6.cpp scanner.cpp -o stage6.exe
"$CXX" "${FLAGS[@]}" stage8.cpp scanner.cpp -o stage8.exe
"$CXX" "${FLAGS[@]}" stage8b.cpp scanner.cpp -o stage8b.exe

echo
echo "================================"
echo "Running all test suites"
echo "================================"

for test in main_tests.exe stage4.exe stage5.exe stage6.exe stage8.exe stage8b.exe; do
    echo
    echo ">>> Running $test"
    "./$test"
done

echo
echo "================================"
echo "ALL TEST SUITES PASSED"
echo "================================"
