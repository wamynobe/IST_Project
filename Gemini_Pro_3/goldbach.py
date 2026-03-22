import sys
import time

def main():
    if len(sys.argv) < 3:
        print(f"Usage: {sys.argv[0]} <A> <B> [verbose: 0|1]", file=sys.stderr)
        sys.exit(1)

    input_a = int(sys.argv[1])
    input_b = int(sys.argv[2])
    verbose = bool(int(sys.argv[3])) if len(sys.argv) > 3 else False

    if input_a > input_b:
        input_a, input_b = input_b, input_a

    a = max(4, input_a)
    if a % 2 != 0:
        a += 1
    b = input_b
    if b % 2 != 0:
        b -= 1

    if a > b:
        print(f"Normalized range: [{input_a}, {input_b}]")
        print("Tested even values: 0")
        print("Execution time: 0 us")
        return

    start_time = time.perf_counter_ns()

    max_val = b
    sieve_size = (max_val - 3) // 2 + 1 if max_val > 2 else 0
    
    is_prime_odd = bytearray(sieve_size)
    primes = []

    if max_val >= 3:
        for i in range(sieve_size):
            is_prime_odd[i] = 1

        i = 0
        while i * i * 4 + 12 * i + 9 <= max_val:
            if is_prime_odd[i]:
                p = 2 * i + 3
                j = (p * p - 3) // 2
                while j < sieve_size:
                    is_prime_odd[j] = 0
                    j += p
            i += 1

        for i in range(sieve_size):
            if is_prime_odd[i]:
                primes.append(2 * i + 3)

    tested_count = 0
    all_satisfied = True
    first_failure = None

    n = a
    while n <= max_val:
        tested_count += 1
        found = False

        if n == 4:
            found = True
            if verbose:
                print("4 = 2 + 2")
        else:
            for p in primes:
                if p > n // 2:
                    break
                q = n - p
                q_idx = (q - 3) // 2
                if is_prime_odd[q_idx]:
                    found = True
                    if verbose:
                        print(f"{n} = {p} + {q}")
                    break

        if not found:
            all_satisfied = False
            if first_failure is None:
                first_failure = n
            if not verbose:
                break
        n += 2

    end_time = time.perf_counter_ns()

    print(f"Normalized input range: [{a}, {b}]")
    print(f"Tested even values: {tested_count}")
    print(f"All tested values satisfy Goldbach's conjecture: {'Yes' if all_satisfied else 'No'}")
    if first_failure is not None:
        print(f"First failing value: {first_failure}")
    print(f"Execution time: {(end_time - start_time) // 1000} us")

if __name__ == "__main__":
    main()
