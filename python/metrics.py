import numpy as np


def calculate_mse(original, reconstructed):
    """
    Обчислює середньоквадратичну помилку MSE
    між оригінальним та відновленим зображеннями.

    Чим менше значення MSE, тим менша різниця
    між зображеннями.
    """

    original = original.astype(float)
    reconstructed = reconstructed.astype(float)

    difference = original - reconstructed
    mse = np.mean(difference ** 2)

    return mse


def calculate_psnr(original, reconstructed):
    """
    Обчислює показник PSNR у децибелах.

    Чим більше значення PSNR, тим вища якість
    відновленого зображення.
    """

    mse = calculate_mse(original, reconstructed)

    if mse == 0:
        return float("inf")

    max_pixel_value = 255.0

    psnr = 10 * np.log10(
        (max_pixel_value ** 2) / mse
    )

    return psnr
