#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    uint32_t *data;
    size_t len;
    size_t cap;
} U32Vec;

static void die(const char *msg) {
    fprintf(stderr, "Error: %s\n", msg);
    exit(EXIT_FAILURE);
}

static void vec_init(U32Vec *v) {
    v->data = NULL;
    v->len = 0;
    v->cap = 0;
}

static void vec_push(U32Vec *v, uint32_t x) {
    if (v->len == v->cap) {
        size_t new_cap = (v->cap == 0) ? 1024 : v->cap * 2;
        uint32_t *new_data = (uint32_t *)realloc(v->data, new_cap * sizeof(uint32_t));
        if (!new_data) {
            free(v->data);
            die("out of memory while growing prime list");
        }
        v->data = new_data;
        v->cap = new_cap;
    }
    v->data[v->len++] = x;
}

static bool parse_i64(const char *s, int64_t *out) {
    if (!s || !*s) {
        return false;
    }
    errno = 0;
    char *end = NULL;
    long long v = strtoll(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0') {
        return false;
    }
    *out = (int64_t)v;
    return true;
}

static inline bool is_prime_fast(uint64_t x, const uint8_t *odd_prime) {
    if (x == 2) {
        return true;
    }
    if (x < 2 || (x & 1ULL) == 0ULL) {
        return false;
    }
    return odd_prime[x >> 1] != 0;
}

static inline bool find_goldbach_pair(
    uint64_t n,
    const uint8_t *odd_prime,
    const uint32_t *odd_primes,
    size_t odd_primes_len,
    uint32_t *out_p,
    uint32_t *out_q
) {
    if (n == 4) {
        *out_p = 2;
        *out_q = 2;
        return true;
    }
    uint64_t q2 = n - 2;
    if (is_prime_fast(q2, odd_prime)) {
        *out_p = 2;
        *out_q = (uint32_t)q2;
        return true;
    }

    uint64_t half = n >> 1;
    for (size_t i = 0; i < odd_primes_len; ++i) {
        uint32_t p = odd_primes[i];
        if ((uint64_t)p > half) {
            break;
        }
        uint64_t q = n - p;
        if (odd_prime[q >> 1]) {
            *out_p = p;
            *out_q = (uint32_t)q;
            return true;
        }
    }
    return false;
}

int main(int argc, char **argv) {
    bool verbose = false;
    int64_t vals[2];
    int val_count = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
            continue;
        }
        if (val_count < 2 && parse_i64(argv[i], &vals[val_count])) {
            ++val_count;
        } else {
            fprintf(stderr, "Usage: %s A B [--verbose|-v]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

    if (val_count < 2) {
        fprintf(stderr, "Usage: %s A B [--verbose|-v]\n", argv[0]);
        return EXIT_FAILURE;
    }

    int64_t a = vals[0];
    int64_t b = vals[1];
    if (a > b) {
        int64_t t = a;
        a = b;
        b = t;
    }

    uint64_t start = (a < 4) ? 4ULL : (uint64_t)a;
    uint64_t end = (b < 0) ? 0ULL : (uint64_t)b;
    uint64_t first_even = (start & 1ULL) ? start + 1ULL : start;

    uint64_t tested = 0;
    if (first_even <= end) {
        tested = ((end - first_even) >> 1) + 1ULL;
    }

    printf("Normalized range: [%" PRIu64 ", %" PRIu64 "]\n", start, end);
    printf("Mode: %s\n", verbose ? "verbose" : "summary");
    printf("Even values tested: %" PRIu64 "\n", tested);

    if (tested == 0) {
        printf("All tested values satisfy Goldbach: YES\n");
        printf("Execution time: 0.000 ms\n");
        return EXIT_SUCCESS;
    }

    if (end > (((uint64_t)SIZE_MAX) * 2ULL - 2ULL)) {
        die("range too large for this platform memory model");
    }

    size_t odd_size = (size_t)(end / 2ULL + 1ULL);
    uint8_t *odd_prime = (uint8_t *)malloc(odd_size);
    if (!odd_prime) {
        die("out of memory allocating sieve");
    }
    memset(odd_prime, 1, odd_size);
    odd_prime[0] = 0;

    uint64_t limit = (uint64_t)sqrt((long double)end);
    for (uint64_t i = 3; i <= limit; i += 2) {
        if (!odd_prime[i >> 1]) {
            continue;
        }
        uint64_t step = i << 1;
        for (uint64_t j = i * i; j <= end; j += step) {
            odd_prime[j >> 1] = 0;
        }
    }

    U32Vec odd_primes;
    vec_init(&odd_primes);
    for (uint64_t x = 3; x <= end; x += 2) {
        if (odd_prime[x >> 1]) {
            vec_push(&odd_primes, (uint32_t)x);
        }
    }

    uint32_t *verbose_p = NULL;
    if (verbose) {
        if (tested > (uint64_t)SIZE_MAX / sizeof(uint32_t)) {
            free(odd_primes.data);
            free(odd_prime);
            die("verbose storage exceeds addressable memory");
        }
        verbose_p = (uint32_t *)malloc((size_t)tested * sizeof(uint32_t));
        if (!verbose_p) {
            free(odd_primes.data);
            free(odd_prime);
            die("out of memory allocating verbose output buffer");
        }
    }

    bool all_ok = true;
    uint64_t first_fail = 0;
    uint64_t fail_count = 0;

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC_RAW, &t0);

    size_t idx = 0;
    for (uint64_t n = first_even; n <= end; n += 2, ++idx) {
        uint32_t p = 0, q = 0;
        bool ok = find_goldbach_pair(n, odd_prime, odd_primes.data, odd_primes.len, &p, &q);
        if (verbose) {
            verbose_p[idx] = ok ? p : 0;
        }
        if (!ok) {
            if (all_ok) {
                first_fail = n;
            }
            all_ok = false;
            ++fail_count;
        }
    }

    clock_gettime(CLOCK_MONOTONIC_RAW, &t1);
    double ms = (double)(t1.tv_sec - t0.tv_sec) * 1000.0 +
                (double)(t1.tv_nsec - t0.tv_nsec) / 1000000.0;

    if (verbose) {
        idx = 0;
        for (uint64_t n = first_even; n <= end; n += 2, ++idx) {
            uint32_t p = verbose_p[idx];
            if (p == 0) {
                printf("%" PRIu64 ": FAIL\n", n);
            } else {
                printf("%" PRIu64 " = %" PRIu32 " + %" PRIu64 "\n", n, p, n - p);
            }
        }
    }

    printf("All tested values satisfy Goldbach: %s\n", all_ok ? "YES" : "NO");
    if (!all_ok) {
        printf("First failing value: %" PRIu64 "\n", first_fail);
        printf("Total failing values: %" PRIu64 "\n", fail_count);
    }
    printf("Execution time: %.3f ms\n", ms);

    free(verbose_p);
    free(odd_primes.data);
    free(odd_prime);
    return all_ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
