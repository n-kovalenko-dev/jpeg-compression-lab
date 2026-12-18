"""Generate reproducible P6 and P5 test data, with no external dependencies."""
from pathlib import Path


def main():
    # The dimensions exercise both partial DCT blocks and odd chroma sizes.
    width, height = 251, 157
    rgb, gray = bytearray(), bytearray()
    for y in range(height):
        for x in range(width):
            r = 255 * x // (width - 1)
            g = 255 * y // (height - 1)
            b = 220 if (x // 17 + y // 17) % 2 else 40
            if (x - 120)**2 + (y - 80)**2 < 46**2:
                r, g, b = 25, 55, 110
            rgb.extend((r, g, b))
            gray.append((299 * r + 587 * g + 114 * b) // 1000)
    out = Path('samples')
    out.mkdir(exist_ok=True)
    header = f'\n{width} {height}\n255\n'.encode('ascii')
    (out / 'color.ppm').write_bytes(b'P6' + header + rgb)
    (out / 'gray.pgm').write_bytes(b'P5' + header + gray)


if __name__ == '__main__':
    main()
