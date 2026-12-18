import numpy as np

LUMINANCE_QUANTIZATION_TABLE = np.array([
    [16, 11, 10, 16, 24, 40, 51, 61],
    [12, 12, 14, 19, 26, 58, 60, 55],
    [14, 13, 16, 24, 40, 57, 69, 56],
    [14, 17, 22, 29, 51, 87, 80, 62],
    [18, 22, 37, 56, 68, 109, 103, 77],
    [24, 35, 55, 64, 81, 104, 113, 92],
    [49, 64, 78, 87, 103, 121, 120, 101],
    [72, 92, 95, 98, 112, 100, 103, 99]
], dtype=float)


def get_quantization_table(quality):

    if quality < 1 or quality > 100:
        raise ValueError("Якість повинна бути в межах від 1 до 100.")

    if quality < 50:
        scale = 5000 / quality
    else:
        scale = 200 - 2 * quality

    table = np.floor(
        (LUMINANCE_QUANTIZATION_TABLE * scale + 50) / 100
    )

    table[table < 1] = 1
    table[table > 255] = 255

    return table


def quantize(block, quality=50):

    table = get_quantization_table(quality)

    return np.round(block / table).astype(int)


def dequantize(block, quality=50):

    table = get_quantization_table(quality)

    return block * table
