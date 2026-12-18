import os
import sys
import csv

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from PIL import Image

from dct import dct_2d, idct_2d
from quantization import quantize, dequantize
from zigzag import zigzag_scan, inverse_zigzag
from rle import rle_encode, rle_decode
from metrics import calculate_mse, calculate_psnr


def pad_channel(channel):
    """
    Доповнює канал зображення так, щоб його ширина та висота
    були кратними 8.

    Це необхідно для поділу зображення на блоки розміром 8x8.
    """

    height, width = channel.shape

    padded_height = ((height + 7) // 8) * 8
    padded_width = ((width + 7) // 8) * 8

    padding_height = padded_height - height
    padding_width = padded_width - width

    padded_channel = np.pad(
        channel,
        ((0, padding_height), (0, padding_width)),
        mode="edge"
    )

    return padded_channel


def process_channel(channel, quality):
    """
    Виконує стиснення та подальше відновлення одного
    каналу зображення.

    Для кожного блоку 8x8 послідовно виконуються:
    DCT, квантування, Zigzag, RLE, а потім
    відповідні зворотні операції.
    """

    original_height, original_width = channel.shape

    padded_channel = pad_channel(channel)

    height, width = padded_channel.shape

    reconstructed = np.zeros((height, width), dtype=float)

    total_coefficients = 0
    non_zero_coefficients = 0
    total_rle_pairs = 0
    total_blocks = 0

    for row in range(0, height, 8):
        for col in range(0, width, 8):
            total_blocks += 1

            block = padded_channel[row:row + 8, col:col + 8].astype(float)

            shifted_block = block - 128

            dct_block = dct_2d(shifted_block)

            quantized_block = quantize(dct_block, quality)

            total_coefficients += 64
            non_zero_coefficients += np.count_nonzero(quantized_block)

            zigzag_sequence = zigzag_scan(quantized_block)

            encoded_sequence = rle_encode(zigzag_sequence)

            total_rle_pairs += len(encoded_sequence)


            decoded_sequence = rle_decode(encoded_sequence)

            restored_quantized_block = inverse_zigzag(decoded_sequence)

            dequantized_block = dequantize(
                restored_quantized_block,
                quality
            )

            restored_block = idct_2d(dequantized_block)

            restored_block += 128

            restored_block = np.clip(restored_block, 0, 255)

            reconstructed[
                row:row + 8,
                col:col + 8
            ] = restored_block

    reconstructed = reconstructed[
        :original_height,
        :original_width
    ]

    statistics = {
        "total_coefficients": total_coefficients,
        "non_zero_coefficients": non_zero_coefficients,
        "rle_pairs": total_rle_pairs,
        "blocks": total_blocks
    }

    return reconstructed, statistics
def downsample_420(channel):

    height, width = channel.shape

    if height % 2 != 0:
        channel = np.pad(
            channel,
            ((0, 1), (0, 0)),
            mode="edge"
        )

    if width % 2 != 0:
        channel = np.pad(
            channel,
            ((0, 0), (0, 1)),
            mode="edge"
        )

    downsampled = (
        channel[0::2, 0::2]
        + channel[0::2, 1::2]
        + channel[1::2, 0::2]
        + channel[1::2, 1::2]
    ) / 4

    return downsampled


def upsample_420(channel, target_height, target_width):

    upsampled = np.repeat(channel, 2, axis=0)
    upsampled = np.repeat(upsampled, 2, axis=1)

    return upsampled[:target_height, :target_width]

def process_image(input_path, quality, subsampling=True):
    """
    Завантажує зображення, виконує спрощене JPEG-стиснення,
    відновлює його та зберігає отриманий результат.
    """

    if not os.path.exists(input_path):
        raise FileNotFoundError(
            f"Файл '{input_path}' не знайдено."
        )

    if quality < 1 or quality > 100:
        raise ValueError(
            "Якість повинна бути в межах від 1 до 100."
        )

    # Відкриваємо початкове зображення у форматі RGB
    original_image = Image.open(input_path).convert("RGB")

    original_rgb = np.array(original_image)

    # Перетворюємо RGB у колірний простір YCbCr
    ycbcr_image = original_image.convert("YCbCr")
    ycbcr_array = np.array(ycbcr_image, dtype=float)

    # Розділяємо зображення на три канали
    y_channel = ycbcr_array[:, :, 0]
    cb_channel = ycbcr_array[:, :, 1]
    cr_channel = ycbcr_array[:, :, 2]

    height, width = y_channel.shape

    # Виконуємо колірну субдискретизацію 4:2:0
    if subsampling:
        cb_channel = downsample_420(cb_channel)
        cr_channel = downsample_420(cr_channel)

    print("Обробка каналу Y...")
    reconstructed_y, stats_y = process_channel(
        y_channel,
        quality
    )

    print("Обробка каналу Cb...")
    reconstructed_cb, stats_cb = process_channel(
        cb_channel,
        quality
    )

    print("Обробка каналу Cr...")
    reconstructed_cr, stats_cr = process_channel(
        cr_channel,
        quality
    )

    # Відновлюємо початковий розмір кольорових каналів
    if subsampling:
        reconstructed_cb = upsample_420(
            reconstructed_cb,
            height,
            width
        )

        reconstructed_cr = upsample_420(
            reconstructed_cr,
            height,
            width
        )

    # Об'єднуємо три відновлені канали
    reconstructed_ycbcr = np.stack(
        (
            reconstructed_y,
            reconstructed_cb,
            reconstructed_cr
        ),
        axis=2
    )

    reconstructed_ycbcr = np.clip(
        reconstructed_ycbcr,
        0,
        255
    ).astype(np.uint8)

    # Перетворюємо YCbCr назад у RGB
    reconstructed_image = Image.fromarray(
        reconstructed_ycbcr,
        mode="YCbCr"
    ).convert("RGB")

    reconstructed_rgb = np.array(reconstructed_image)

    # Обчислюємо показники якості
    mse = calculate_mse(
        original_rgb,
        reconstructed_rgb
    )

    psnr = calculate_psnr(
        original_rgb,
        reconstructed_rgb
    )

    # Створюємо каталог для результатів
    os.makedirs("output", exist_ok=True)

    output_path = os.path.join(
        "output",
        f"quality_{quality}.png" if subsampling else f"quality_{quality}_without_420.png"
    )

    # PNG використовується для того, щоб повторне JPEG-стиснення
    # не впливало на результат нашого експерименту
    reconstructed_image.save(output_path)

    total_coefficients = (
        stats_y["total_coefficients"]
        + stats_cb["total_coefficients"]
        + stats_cr["total_coefficients"]
    )

    non_zero_coefficients = (
        stats_y["non_zero_coefficients"]
        + stats_cb["non_zero_coefficients"]
        + stats_cr["non_zero_coefficients"]
    )

    total_rle_pairs = (
        stats_y["rle_pairs"]
        + stats_cb["rle_pairs"]
        + stats_cr["rle_pairs"]
    )

    total_blocks = (
            stats_y["blocks"]
            + stats_cb["blocks"]
            + stats_cr["blocks"]
    )

    # Початковий обсяг нестисненого RGB-зображення у байтах
    original_size_bytes = original_rgb.nbytes

    # Орієнтовний обсяг закодованих даних.
    # Для кожної RLE-пари умовно використовуємо:
    # 1 байт для кількості нулів і 2 байти для коефіцієнта.
    # Додатково враховуємо 1 службовий байт на кожен блок 8x8.
    estimated_compressed_size = (
            total_rle_pairs * 3
            + total_blocks
    )

    compression_ratio = (
            original_size_bytes
            / estimated_compressed_size
    )

    space_saving = (
                           1
                           - estimated_compressed_size / original_size_bytes
                   ) * 100

    non_zero_percentage = (
        non_zero_coefficients
        / total_coefficients
        * 100
    )

    print()
    print("Результати обробки:")
    print(f"Рівень якості: {quality}")
    print(f"MSE: {mse:.2f}")
    print(f"PSNR: {psnr:.2f} дБ")
    print(
        f"Ненульових DCT-коефіцієнтів: "
        f"{non_zero_percentage:.2f}%"
    )
    print(
        f"Кількість RLE-пар: "
        f"{total_rle_pairs}"
    )

    print(
        f"Початковий обсяг даних: "
        f"{original_size_bytes} байт"
    )

    print(
        f"Орієнтовний обсяг після RLE: "
        f"{estimated_compressed_size} байт"
    )

    print(
        f"Орієнтовний коефіцієнт стиснення: "
        f"{compression_ratio:.2f}:1"
    )

    print(
        f"Орієнтовне зменшення обсягу: "
        f"{space_saving:.2f}%"
    )

    print(
        f"Результат збережено: "
        f"{output_path}"
    )

    return {
        "quality": quality,
        "mse": mse,
        "psnr": psnr,
        "non_zero_percentage": non_zero_percentage,
        "rle_pairs": total_rle_pairs,
        "original_size": original_size_bytes,
        "estimated_size": estimated_compressed_size,
        "compression_ratio": compression_ratio,
        "space_saving": space_saving
    }

def create_experiment_plots(results):
    """
    Створює графіки залежності показників стиснення
    та якості зображення від заданого рівня якості.
    """

    quality = [result["quality"] for result in results]

    mse = [result["mse"] for result in results]
    psnr = [result["psnr"] for result in results]

    compression_ratio = [
        result["compression_ratio"]
        for result in results
    ]

    non_zero_percentage = [
        result["non_zero_percentage"]
        for result in results
    ]

    os.makedirs("output", exist_ok=True)

    # Графік залежності PSNR від рівня якості
    plt.figure()
    plt.plot(quality, psnr, marker="o")
    plt.xlabel("Рівень якості")
    plt.ylabel("PSNR, дБ")
    plt.title("Залежність PSNR від рівня якості")
    plt.xticks(quality)
    plt.grid(True)
    plt.savefig(
        "output/psnr_quality.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.close()

    # Графік залежності MSE від рівня якості
    plt.figure()
    plt.plot(quality, mse, marker="o")
    plt.xlabel("Рівень якості")
    plt.ylabel("MSE")
    plt.title("Залежність MSE від рівня якості")
    plt.xticks(quality)
    plt.grid(True)
    plt.savefig(
        "output/mse_quality.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.close()

    # Графік залежності коефіцієнта стиснення від якості
    plt.figure()
    plt.plot(quality, compression_ratio, marker="o")
    plt.xlabel("Рівень якості")
    plt.ylabel("Орієнтовний коефіцієнт стиснення")
    plt.title(
        "Залежність орієнтовного коефіцієнта стиснення\n"
        "від рівня якості"
    )
    plt.xticks(quality)
    plt.grid(True)
    plt.savefig(
        "output/compression_quality.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.close()

    # Графік частки ненульових DCT-коефіцієнтів
    plt.figure()
    plt.plot(
        quality,
        non_zero_percentage,
        marker="o"
    )
    plt.xlabel("Рівень якості")
    plt.ylabel("Ненульові DCT-коефіцієнти, %")
    plt.title(
        "Залежність частки ненульових DCT-коефіцієнтів "
        "від рівня якості"
    )
    plt.xticks(quality)
    plt.grid(True)
    plt.savefig(
        "output/dct_quality.png",
        dpi=300,
        bbox_inches="tight"
    )
    plt.close()

    print("Графіки експерименту збережено у каталозі output.")

def run_experiment(input_path):
    """
    Виконує серію експериментів для різних рівнів якості
    та зберігає отримані результати у CSV-файл.
    """

    quality_levels = [10, 25, 50, 75, 90]
    results = []

    print()
    print("Початок експериментального дослідження.")

    for quality in quality_levels:
        print()
        print("=" * 50)
        print(f"Обробка для рівня якості {quality}")
        print("=" * 50)

        result = process_image(input_path, quality)
        results.append(result)

    create_experiment_plots(results)
    os.makedirs("output", exist_ok=True)

    csv_path = os.path.join(
        "output",
        "experiment_results.csv"
    )

    with open(
        csv_path,
        "w",
        newline="",
        encoding="utf-8-sig"
    ) as file:

        writer = csv.writer(file, delimiter=";")

        writer.writerow([
            "Якість",
            "MSE",
            "PSNR, дБ",
            "Ненульові DCT-коефіцієнти, %",
            "Кількість RLE-пар",
            "Початковий обсяг, байт",
            "Орієнтовний обсяг після RLE, байт",
            "Коефіцієнт стиснення",
            "Зменшення обсягу, %"
        ])

        for result in results:
            writer.writerow([
                result["quality"],
                f'{result["mse"]:.2f}',
                f'{result["psnr"]:.2f}',
                f'{result["non_zero_percentage"]:.2f}',
                result["rle_pairs"],
                result["original_size"],
                result["estimated_size"],
                f'{result["compression_ratio"]:.2f}',
                f'{result["space_saving"]:.2f}'
            ])

    print()
    print("=" * 78)
    print("ПІДСУМКОВІ РЕЗУЛЬТАТИ")
    print("=" * 78)

    print(
        f'{"Якість":<10}'
        f'{"MSE":<12}'
        f'{"PSNR":<12}'
        f'{"DCT, %":<12}'
        f'{"RLE-пари":<14}'
        f'{"Стиснення":<12}'
    )

    for result in results:
        print(
            f'{result["quality"]:<10}'
            f'{result["mse"]:<12.2f}'
            f'{result["psnr"]:<12.2f}'
            f'{result["non_zero_percentage"]:<12.2f}'
            f'{result["rle_pairs"]:<14}'
            f'{result["compression_ratio"]:.2f}:1'
        )

    print()
    print(
        f"Результати експерименту збережено: "
        f"{csv_path}"
    )

def main():
    """
    Основна функція програми.
    """

    if len(sys.argv) == 2:
        input_path = sys.argv[1]

        try:
            run_experiment(input_path)

        except Exception as error:
            raise SystemExit(f"Помилка: {error}") from error

        return

    if len(sys.argv) == 3:
        input_path = sys.argv[1]

        try:
            quality = int(sys.argv[2])

        except ValueError:
            print(
                "Помилка: значення якості повинно бути цілим числом."
            )
            sys.exit(2)

        try:
            process_image(input_path, quality)

        except Exception as error:
            raise SystemExit(f"Помилка: {error}") from error

        return

    print(
        "Для одного рівня якості:\n"
        "python main.py samples/color.ppm 50"
    )

    print()

    print(
        "Для автоматичного експерименту:\n"
        "python main.py samples/color.ppm"
    )

if __name__ == "__main__":
    main()
