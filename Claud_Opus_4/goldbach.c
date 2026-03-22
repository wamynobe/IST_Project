/*
 * Goldbach's Conjecture Verifier — C Implementation
 *
 * Algorithm:  Sieve of Eratosthenes (bit-packed, odd-only) + linear scan for pairs.
 * Complexity: O(B log log B) sieve + O(E · scan) verification, where scan ≈ O(√B)
 *             on average due to early termination (small-prime pairs are dense).
 * Memory:     B/16 bytes for the sieve bitset (1 bit per odd number).
 *
 * Build:  gcc -O3 -march=native -o goldbach goldbach.c -lm
 * Run:    ./goldbach <A> <B> [--verbose]
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <math.h>

static uint64_t *sieve;
static uint64_t sieve_limit;

static inline void sieve_clear(uint64_t n) {
    sieve[n / 128] &= ~((uint64_t)1 << ((n / 2) & 63));
}

static inline int is_prime(uint64_t n) {
    if (n < 2) return 0;
    if (n == 2) return 1;
    if ((n & 1) == 0) return 0;
    return (sieve[n / 128] >> ((n / 2) & 63)) & 1;
}

static void build_sieve(uint64_t limit) {
    sieve_limit = limit;
    uint64_t words = limit / 128 + 1;
    sieve = (uint64_t *)malloc(words * sizeof(uint64_t));
    if (!sieve) {
        fprintf(stderr, "Error: cannot allocate sieve (%lu bytes)\n",
                (unsigned long)(words * 8));
        exit(1);
    }
    memset(sieve, 0xFF, words * sizeof(uint64_t));

    sieve_clear(1);

    uint64_t sq = (uint64_t)sqrt((double)limit);
    for (uint64_t i = 3; i <= sq; i += 2) {
        if (is_prime(i)) {
            for (uint64_t j = i * i; j <= limit; j += 2 * i) {
                sieve_clear(j);
            }
        }
    }
}

static double time_ms(struct timespec *start, struct timespec *end) {
    return (end->tv_sec - start->tv_sec) * 1000.0 +
           (end->tv_nsec - start->tv_nsec) / 1e6;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <A> <B> [--verbose]\n", argv[0]);
        return 1;
    }

    long long a_in = atoll(argv[1]);
    long long b_in = atoll(argv[2]);
    int verbose = 0;
    if (argc > 3 && strcmp(argv[3], "--verbose") == 0)
        verbose = 1;

    if (a_in > b_in) {
        long long tmp = a_in;
        a_in = b_in;
        b_in = tmp;
    }

    uint64_t A = (a_in < 4) ? 4 : (uint64_t)a_in;
    uint64_t B = (uint64_t)b_in;

    if (A & 1) A++;
    if (B & 1) B--;

    printf("=== Goldbach Conjecture Verifier (C) ===\n");
    printf("Input range (raw):       [%lld, %lld]\n", (long long)a_in, (long long)b_in);
    printf("Normalized even range:   [%lu, %lu]\n", (unsigned long)A, (unsigned long)B);

    if (A > B) {
        printf("No even numbers >= 4 in range. Nothing to test.\n");
        return 0;
    }

    uint64_t count = (B - A) / 2 + 1;
    printf("Even values to test:     %lu\n", (unsigned long)count);

    struct timespec t_start, t_end;

    clock_gettime(CLOCK_MONOTONIC, &t_start);

    build_sieve(B);

    uint64_t tested = 0;
    uint64_t first_fail = 0;
    int all_pass = 1;

    for (uint64_t n = A; n <= B; n += 2) {
        tested++;
        int found = 0;

        if (is_prime(2) && is_prime(n - 2)) {
            if (verbose)
                printf("%lu = 2 + %lu\n", (unsigned long)n, (unsigned long)(n - 2));
            found = 1;
        }

        if (!found) {
            uint64_t half = n / 2;
            for (uint64_t p = 3; p <= half; p += 2) {
                if (is_prime(p) && is_prime(n - p)) {
                    if (verbose)
                        printf("%lu = %lu + %lu\n", (unsigned long)n,
                               (unsigned long)p, (unsigned long)(n - p));
                    found = 1;
                    break;
                }
            }
        }

        if (!found) {
            all_pass = 0;
            if (first_fail == 0) first_fail = n;
            if (verbose)
                printf("%lu: GOLDBACH FAILS\n", (unsigned long)n);
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);

    double elapsed = time_ms(&t_start, &t_end);

    printf("\n--- Results ---\n");
    printf("Even numbers tested:     %lu\n", (unsigned long)tested);
    if (all_pass)
        printf("Goldbach holds:          YES (all tested values satisfy conjecture)\n");
    else
        printf("Goldbach holds:          NO  (first failure at %lu)\n",
               (unsigned long)first_fail);
    printf("Execution time:          %.3f ms\n", elapsed);

    free(sieve);
    return 0;
}
