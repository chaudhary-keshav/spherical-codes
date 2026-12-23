"""Exact check of a spherical code. It uses only whole numbers, so nothing is rounded in favour of the code, and it shares
no code with the search.

    python3 check.py 6 200 codes/6_200.txt        dimensions, points, file

Prints the cosine of the closest pair, rounded UP to 12 decimal places, as https://spherical-codes.org does.
"""
import sys
from fractions import Fraction
from math import isqrt, lcm


def points(path, dimensions):
    """The points as whole numbers. All coordinates are multiplied by the same number, which does not change any angle."""
    rows = [[Fraction(x) for x in line.split(",")] for line in open(path) if line.strip()]
    assert all(len(row) == dimensions for row in rows), "wrong number of coordinates"
    scale = lcm(*(x.denominator for row in rows for x in row))
    return [[int(x * scale) for x in row] for row in rows]


def largest_cosine(points, digits=12):
    """The smallest whole number k with cosine <= k / 10^digits for every pair, and the pair that needs it.

    The cosine of a pair is s / sqrt(a * b), with s = product of the two points, a and b = their squared lengths.
    For s > 0, "cosine > k / 10^digits" is the same as s^2 * 10^(2 * digits) > k^2 * a * b, without any root.
    """
    square = [sum(x * x for x in p) for p in points]
    assert min(square) > 0, "a point lies in the centre"
    big, k, pair = 10 ** (2 * digits), 0, None
    for i, p in enumerate(points):
        for j in range(i):
            s = sum(x * y for x, y in zip(p, points[j]))
            ab = square[i] * square[j]
            if s > 0 and s * s * big > k * k * ab:
                k = isqrt(s * s * big // ab)
                if k * k * ab < s * s * big:
                    k += 1
                pair = i, j
    return k, pair


def main():
    dimensions, number, path = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
    code = points(path, dimensions)
    assert len(code) == number, f"the file has {len(code)} points"
    k, pair = largest_cosine(code)
    print(f"{number} points in {dimensions} dimensions: largest cosine 0.{k:012d}, closest pair: lines {pair[1] + 1} and {pair[0] + 1}")


if __name__ == "__main__":
    main()
