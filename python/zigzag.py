import numpy as np


def get_zigzag_indices(size=8):

    indices = []

    for diagonal in range(2 * size - 1):

        if diagonal % 2 == 0:
            row = min(diagonal, size - 1)
            col = diagonal - row

            while row >= 0 and col < size:
                indices.append((row, col))
                row -= 1
                col += 1

        else:
            col = min(diagonal, size - 1)
            row = diagonal - col

            while col >= 0 and row < size:
                indices.append((row, col))
                row += 1
                col -= 1

    return indices


def zigzag_scan(block):

    if block.shape != (8, 8):
        raise ValueError("Блок повинен мати розмір 8x8.")

    indices = get_zigzag_indices(8)

    result = []

    for row, col in indices:
        result.append(block[row, col])

    return np.array(result)


def inverse_zigzag(sequence):

    if len(sequence) != 64:
        raise ValueError("Послідовність повинна містити 64 елементи.")

    block = np.zeros((8, 8), dtype=float)
    indices = get_zigzag_indices(8)

    for value, (row, col) in zip(sequence, indices):
        block[row, col] = value

    return block
