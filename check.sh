#!/bin/sh
# Run from the repository root after installing the Python dependencies.
set -eu
python3 make_samples.py
python3 -m unittest discover -s python -v
python3 python/main.py samples/color.ppm 50
test -s output/quality_50.png
mkdir -p build
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Icpp/include cpp/src/*.cpp -o build/jpeg_like
build/jpeg_like test samples/gray.pgm build/demo.jlc build/restored.pgm 50
build/jpeg_like decode build/demo.jlc build/again.pgm
cmp build/restored.pgm build/again.pgm
if build/jpeg_like encode samples/gray.pgm build/bad.jlc 101; then
    echo "Accepted invalid quality" >&2
    exit 1
fi
