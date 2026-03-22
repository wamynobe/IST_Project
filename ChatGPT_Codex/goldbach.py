#!/usr/bin/env python3
from __future__ import annotations

import sys
from math import isqrt
from time import perf_counter


def parse_args(argv: list[str]) -> tuple[int, int, bool]:
    verbose = False
    vals: list[int] = []
    for arg in argv[1:]:
        if arg in ("-v", "--verbose"):
            verbose = True
            continue
        if len(vals) >= 2:
            raise ValueError("too many positional arguments")
        vals.append(int(arg))
    if len(vals) != 2:
        raise ValueError(f"usage: {argv[0]} A B [--verbose|-v]")
    return vals[0], vals[1], verbose


def build_odd_sieve(max_n: int) -> bytearray:
    odd_size = (max_n >> 1) + 1
    odd_prime = bytearray(b"\x01") * odd_size
    odd_prime[0] = 0  # 1 is not prime
    limit = isqrt(max_n)
    for i in range(3, limit + 1, 2):
        if odd_prime[i >> 1]:
            start = i * i
            # In odd-index space, consecutive odd multiples are i apart.
            step = i
            start_idx = start >> 1
            count = ((odd_size - 1 - start_idx) // step) + 1
            odd_prime[start_idx::step] = b"\x00" * count
    return odd_prime


def main() -> int:
    try:
        a, b, verbose = parse_args(sys.argv)
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2

    if a > b:
        a, b = b, a

    start = 4 if a < 4 else a
    end = 0 if b < 0 else b
    first_even = start if (start & 1) == 0 else start + 1

    tested = ((end - first_even) >> 1) + 1 if first_even <= end else 0

    print(f"Normalized range: [{start}, {end}]")
    print(f"Mode: {'verbose' if verbose else 'summary'}")
    print(f"Even values tested: {tested}")

    if tested == 0:
        print("All tested values satisfy Goldbach: YES")
        print("Execution time: 0.000 ms")
        return 0

    odd_prime = build_odd_sieve(end)
    odd_primes = [x for x in range(3, end + 1, 2) if odd_prime[x >> 1]]

    verbose_p = [0] * tested if verbose else None

    def is_prime_fast(x: int) -> bool:
        if x == 2:
            return True
        if x < 2 or (x & 1) == 0:
            return False
        return odd_prime[x >> 1] == 1

    all_ok = True
    first_fail = 0
    fail_count = 0

    t0 = perf_counter()
    idx = 0
    for n in range(first_even, end + 1, 2):
        if n == 4:
            p = 2
        else:
            q2 = n - 2
            if is_prime_fast(q2):
                p = 2
            else:
                p = 0
                half = n >> 1
                for cand in odd_primes:
                    if cand > half:
                        break
                    if odd_prime[(n - cand) >> 1]:
                        p = cand
                        break

        if p == 0:
            if all_ok:
                first_fail = n
            all_ok = False
            fail_count += 1

        if verbose:
            verbose_p[idx] = p
        idx += 1

    elapsed_ms = (perf_counter() - t0) * 1000.0

    if verbose:
        out = sys.stdout.write
        i = 0
        for n in range(first_even, end + 1, 2):
            p = verbose_p[i]
            if p == 0:
                out(f"{n}: FAIL\n")
            else:
                out(f"{n} = {p} + {n - p}\n")
            i += 1

    print(f"All tested values satisfy Goldbach: {'YES' if all_ok else 'NO'}")
    if not all_ok:
        print(f"First failing value: {first_fail}")
        print(f"Total failing values: {fail_count}")
    print(f"Execution time: {elapsed_ms:.3f} ms")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
