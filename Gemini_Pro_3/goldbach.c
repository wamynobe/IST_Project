#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <sys/time.h>

// Get current time in microseconds
static inline long long get_time_us() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000000LL + tv.tv_usec;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <A> <B> [verbose: 0|1]\n", argv[0]);
        return 1;
    }

    long long input_A = atoll(argv[1]);
    long long input_B = atoll(argv[2]);
    bool verbose = (argc > 3) ? atoi(argv[3]) : false;

    // Normalize range
    if (input_A > input_B) {
        long long temp = input_A;
        input_A = input_B;
        input_B = temp;
    }

    long long A = input_A < 4 ? 4 : input_A;
    if (A % 2 != 0) A++;
    long long B = input_B;
    if (B % 2 != 0) B--;

    if (A > B) {
        printf("Normalized range: [%lld, %lld]\n", input_A, input_B);
        printf("Tested even values: 0\n");
        printf("Execution time: 0 us\n");
        return 0;
    }

    long long start_time = get_time_us();

    // Sieve of Eratosthenes (odd numbers only)
    // Index i represents the number 2i + 3
    long long max_val = B;
    long long sieve_size = (max_val > 2) ? (max_val - 3) / 2 + 1 : 0;
    
    uint8_t* is_prime_odd = NULL;
    long long* primes = NULL;
    long long prime_count = 0;

    if (max_val >= 3) {
        is_prime_odd = (uint8_t*)malloc(sieve_size);
        if (!is_prime_odd) {
            fprintf(stderr, "Memory allocation failed\n");
            return 1;
        }
        // Initialize all to 1 (true)
        for (long long i = 0; i < sieve_size; i++) is_prime_odd[i] = 1;

        for (long long i = 0; i * i * 4 + 12 * i + 9 <= max_val; i++) {
            if (is_prime_odd[i]) {
                long long p = 2 * i + 3;
                long long start = (p * p - 3) / 2;
                for (long long j = start; j < sieve_size; j += p) {
                    is_prime_odd[j] = 0;
                }
            }
        }

        // Count primes to allocate exact memory
        for (long long i = 0; i < sieve_size; i++) {
            if (is_prime_odd[i]) prime_count++;
        }

        primes = (long long*)malloc(prime_count * sizeof(long long));
        if (!primes) {
            fprintf(stderr, "Memory allocation failed\n");
            free(is_prime_odd);
            return 1;
        }

        long long idx = 0;
        for (long long i = 0; i < sieve_size; i++) {
            if (is_prime_odd[i]) {
                primes[idx++] = 2 * i + 3;
            }
        }
    }

    long long tested_count = 0;
    bool all_satisfied = true;
    long long first_failure = -1;

    // Test Goldbach's conjecture
    for (long long n = A; n <= B; n += 2) {
        tested_count++;
        bool found = false;

        if (n == 4) {
            found = true;
            if (verbose) printf("4 = 2 + 2\n");
            continue;
        }

        for (long long i = 0; i < prime_count; i++) {
            long long p = primes[i];
            if (p > n / 2) break;
            
            long long q = n - p;
            
            // Check if q is prime
            // Since n is even and > 4, p is odd, so q must be odd.
            // q >= p >= 3
            long long q_idx = (q - 3) / 2;
            if (is_prime_odd[q_idx]) {
                found = true;
                if (verbose) printf("%lld = %lld + %lld\n", n, p, q);
                break;
            }
        }

        if (!found) {
            all_satisfied = false;
            if (first_failure == -1) first_failure = n;
            if (!verbose) break; // Stop early on failure if not verbose
        }
    }

    long long end_time = get_time_us();

    if (is_prime_odd) free(is_prime_odd);
    if (primes) free(primes);

    // Output summary
    printf("Normalized input range: [%lld, %lld]\n", A, B);
    printf("Tested even values: %lld\n", tested_count);
    printf("All tested values satisfy Goldbach's conjecture: %s\n", all_satisfied ? "Yes" : "No");
    if (!all_satisfied) {
        printf("First failing value: %lld\n", first_failure);
    }
    printf("Execution time: %lld us\n", end_time - start_time);

    return 0;
}
