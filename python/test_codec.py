import unittest

import numpy as np

from dct import dct_2d, idct_2d
from main import downsample_420, upsample_420
from metrics import calculate_mse, calculate_psnr
from quantization import get_quantization_table
from rle import rle_encode, rle_decode
from zigzag import zigzag_scan, inverse_zigzag


class CodecTests(unittest.TestCase):
    def test_dct_round_trip(self):
        x = np.arange(64).reshape(8, 8)
        np.testing.assert_allclose(idct_2d(dct_2d(x)), x, atol=1e-10)

    def test_zigzag_order_and_inverse(self):
        x = np.arange(64).reshape(8, 8)
        seq = zigzag_scan(x)
        self.assertEqual(seq[:6].tolist(), [0, 1, 8, 16, 9, 2])
        np.testing.assert_array_equal(inverse_zigzag(seq), x)

    def test_zero_runs(self):
        for seq in [[0]*64, [4, 0, -7] + [0]*61, [0]*63 + [3]]:
            self.assertEqual(rle_decode(rle_encode(seq)), seq)

    def test_invalid_length(self):
        with self.assertRaises(ValueError):
            rle_decode([(65, 0)])

    def test_chroma_edges(self):
        x = np.arange(15, dtype=float).reshape(3, 5)
        y = downsample_420(x)
        self.assertEqual(y.shape, (2, 3))
        self.assertEqual(y[-1, -1], 14)
        self.assertEqual(upsample_420(y, 3, 5).shape, x.shape)

    def test_quality_range(self):
        for q in [0, 101]:
            with self.assertRaises(ValueError):
                get_quantization_table(q)

    def test_metrics(self):
        x = np.array([0, 255], dtype=np.uint8)
        self.assertEqual(calculate_mse(x, x[::-1]), 255**2)
        self.assertEqual(calculate_psnr(x, x), float('inf'))
