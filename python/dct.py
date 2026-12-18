import numpy as np


def create_dct_matrix():

    size = 8
    matrix = np.zeros((size, size), dtype=float)

    for u in range(size):
        if u == 0:
            coefficient = 1 / np.sqrt(8)
        else:
            coefficient = np.sqrt(2 / 8)

        for x in range(size):
            matrix[u, x] = (
                coefficient
                * np.cos(((2 * x + 1) * u * np.pi) / 16)
            )

    return matrix


DCT_MATRIX = create_dct_matrix()


def dct_2d(block):

    if block.shape != (8, 8):
        raise ValueError("Блок повинен мати розмір 8x8.")

    return DCT_MATRIX @ block @ DCT_MATRIX.T


def idct_2d(block):

    if block.shape != (8, 8):
        raise ValueError("Блок повинен мати розмір 8x8.")

    return DCT_MATRIX.T @ block @ DCT_MATRIX
