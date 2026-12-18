# JPEG compression lab

How much detail survives when an image is compressed? This project explores that question with two implementations of an 8×8 block transform.

| Implementation | Input | What it produces |
| --- | --- | --- |
| [Python experiment](python/) | RGB image | Reconstructed PNGs, error metrics, CSV tables and plots |
| [C++17 codec](cpp/) | Grayscale PGM (P5) | A binary `.jlc` file that the decoder reads back into a PGM |

Both use a discrete cosine transform, quantization, zigzag ordering and run-length coding. The Python experiment also compares full chroma resolution with 4:2:0 subsampling. Neither implementation produces standard JPEG files.

## What changes with quality?

The sample generator creates a 251 × 157 test pattern with gradients, hard edges and alternating colors. Odd dimensions exercise padding and cropping. Here are the Python results with 4:2:0 enabled.

| Quality | MSE ↓ | PSNR (dB) ↑ | Nonzero coefficients | Estimated ratio |
| ---: | ---: | ---: | ---: | ---: |
| 10 | 577.35 | 20.52 | 4.27% | 10.09× |
| 25 | 393.88 | 22.18 | 7.88% | 6.44× |
| 50 | 311.82 | 23.19 | 11.12% | 4.86× |
| 75 | 270.04 | 23.82 | 14.57% | 3.85× |
| 90 | 235.36 | 24.41 | 20.72% | 2.81× |

At quality 50, reducing chroma resolution cut the number of run-length pairs from 12,968 to 7,791. PSNR fell from 31.21 to 23.19 dB. The pattern contains abrupt color transitions, so this trade-off may differ on photographs.

The Python estimate counts three bytes per run-length pair and one byte per block, relative to uncompressed RGB. The C++ codec measures actual file size against grayscale pixel bytes. These ratios have different baselines.

## Run locally

Run all commands from the repository root. Generate both samples with Python 3 using only its standard library.

```sh
python3 make_samples.py
```

### Python experiment

Use Python 3.11 or newer. The experiment prints progress in Ukrainian. Output goes to `output/`.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r python/requirements.txt
python python/main.py samples/color.ppm
python python/compare_420.py samples/color.ppm
python -m unittest discover -s python -v
```

For one quality setting, run `python python/main.py samples/color.ppm 75`. The quality range is 1–100. See [the experiment code](python/main.py) and [metric definitions](python/metrics.py).

### C++17 codec

Use a C++17 compiler with standard filesystem support. The codec needs no external libraries.

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Icpp/include cpp/src/*.cpp -o build/jpeg_like
build/jpeg_like test samples/gray.pgm build/demo.jlc build/restored.pgm 50
```

The sample produced a 7,952-byte file from 39,407 pixel bytes, with PSNR of 37.43 dB. For separate encoding and decoding, use the commands below.

```sh
build/jpeg_like encode samples/gray.pgm build/image.jlc 75
build/jpeg_like decode build/image.jlc build/output.pgm
```

The [codec](cpp/src/Codec.cpp) writes a small custom header and a run-length payload. Use locally generated files for this educational decoder. It has no hardened input validation for arbitrary files.

Run `sh check.sh` to exercise both implementations and check that an out-of-range quality value is rejected.
