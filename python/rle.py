def rle_encode(sequence):

    encoded = []
    zero_count = 0

    for value in sequence:

        if value == 0:
            zero_count += 1
        else:
            encoded.append((zero_count, int(value)))
            zero_count = 0

    if zero_count > 0:
        encoded.append((zero_count, 0))

    return encoded


def rle_decode(encoded, expected_length=64):

    sequence = []

    for zero_count, value in encoded:

        sequence.extend([0] * zero_count)

        if value != 0:
            sequence.append(value)

    if len(sequence) != expected_length:
        raise ValueError(
            f"Після RLE-декодування отримано {len(sequence)} елементів, "
            f"очікувалося {expected_length}."
        )

    return sequence
