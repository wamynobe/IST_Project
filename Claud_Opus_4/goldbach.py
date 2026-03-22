#!/usr/bin/env python3
"""
Goldbach's Conjecture Verifier — Python Implementation

Algorithm:  Sieve of Eratosthenes (bytearray) + linear scan for pairs.
Complexity: O(B log log B) sieve + O(E · scan) verification.
Memory:     B bytes for the sieve bytearray (traded for speed over bitpacking).

Run:  python3 goldbach.py <A> <B> [--verbose]
"""

import sys
import time
import math


def build_sieve(limit):
    """Return a bytearray where sieve[i] == 1 iff i is prime."""
    sieve = bytearray(b'\x01') * (limit + 1)
    sieve[0] = 0
    if limit >= 1:
        sieve[1] = 0
    sq = int(math.isqrt(limit))
    for i in range(2, sq + 1):
        if sieve[i]:
            sieve[i*i::i] = bytearray(len(sieve[i*i::i]))
    return sieve


def main():
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <A> <B> [--verbose]", file=sys.stderr)
        sys.exit(1)

    a_in = int(sys.argv[1])
    b_in = int(sys.argv[2])
    verbose = len(sys.argv) > 3 and sys.argv[3] == "--verbose"

    if a_in > b_in:
        a_in, b_in = b_in, a_in

    a = max(a_in, 4)
    b = b_in

    if a % 2 == 1:
        a += 1
    if b % 2 == 1:
        b -= 1

    print("=== Goldbach Conjecture Verifier (Python) ===")
    print(f"Input range (raw):       [{a_in}, {b_in}]")
    print(f"Normalized even range:   [{a}, {b}]")

    if a > b:
        print("No even numbers >= 4 in range. Nothing to test.")
        return

    count = (b - a) // 2 + 1
    print(f"Even values to test:     {count}")

    t_start = time.perf_counter()

    sieve = build_sieve(b)

    tested = 0
    first_fail = 0
    all_pass = True

    for n in range(a, b + 1, 2):
        tested += 1
        found = False

        if sieve[n - 2]:
            if verbose:
                print(f"{n} = 2 + {n - 2}")
            found = True

        if not found:
            half = n // 2
            for p in range(3, half + 1, 2):
                if sieve[p] and sieve[n - p]:
                    if verbose:
                        print(f"{n} = {p} + {n - p}")
                    found = True
                    break

        if not found:
            all_pass = False
            if first_fail == 0:
                first_fail = n
            if verbose:
                print(f"{n}: GOLDBACH FAILS")

    t_end = time.perf_counter()
    elapsed_ms = (t_end - t_start) * 1000.0

    print()
    print("--- Results ---")
    print(f"Even numbers tested:     {tested}")
    if all_pass:
        print("Goldbach holds:          YES (all tested values satisfy conjecture)")
    else:
        print(f"Goldbach holds:          NO  (first failure at {first_fail})")
    print(f"Execution time:          {elapsed_ms:.3f} ms")


if __name__ == "__main__":
    main()
