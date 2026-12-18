"""Відтворення експерименту з таблиці 3.2 пояснювальної записки."""

import csv
import sys

from main import process_image


def main():
    input_path = sys.argv[1] if len(sys.argv) > 1 else "samples/color.ppm"
    print("Експеримент без проріджування 4:2:0")
    without_420 = process_image(input_path, 50, subsampling=False)
    print("\nЕксперимент із проріджуванням 4:2:0")
    with_420 = process_image(input_path, 50)

    with open("output/comparison_420.csv", "w", encoding="utf-8-sig", newline="") as file:
        writer = csv.writer(file, delimiter=";")
        writer.writerow(["Показник", "Без 4:2:0", "З 4:2:0"])
        writer.writerow(["MSE", f"{without_420['mse']:.2f}", f"{with_420['mse']:.2f}"])
        writer.writerow(["PSNR, дБ", f"{without_420['psnr']:.2f}", f"{with_420['psnr']:.2f}"])
        writer.writerow(["Кількість RLE-пар", without_420["rle_pairs"], with_420["rle_pairs"]])

    print("Результати порівняння збережено: output/comparison_420.csv")


if __name__ == "__main__":
    main()
