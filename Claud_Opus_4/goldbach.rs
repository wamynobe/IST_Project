// Goldbach's Conjecture Verifier — Rust Implementation
//
// Algorithm:  Sieve of Eratosthenes (bit-packed, odd-only) + linear scan for pairs.
// Complexity: O(B log log B) sieve + O(E · scan) verification.
// Memory:     B/16 bytes for the sieve bitset.
//
// Build:  rustc -C opt-level=3 -C target-cpu=native -o goldbach_rs goldbach.rs
// Run:    ./goldbach_rs <A> <B> [--verbose]

use std::env;
use std::time::Instant;

struct BitSieve {
    data: Vec<u64>,
}

impl BitSieve {
    fn new(limit: u64) -> Self {
        let words = (limit as usize) / 128 + 1;
        let mut data = vec![!0u64; words];

        // Mark 1 as not prime
        data[0] &= !(1u64 << 0); // bit for 1: index = 1/2 = 0, word = 0

        let sq = (limit as f64).sqrt() as u64;
        let mut i = 3u64;
        while i <= sq {
            if Self::test_bit(&data, i) {
                let mut j = i * i;
                while j <= limit {
                    Self::clear_bit(&mut data, j);
                    j += 2 * i;
                }
            }
            i += 2;
        }

        BitSieve { data }
    }

    #[inline(always)]
    fn clear_bit(data: &mut [u64], n: u64) {
        let word = (n / 128) as usize;
        let bit = (n / 2) & 63;
        data[word] &= !(1u64 << bit);
    }

    #[inline(always)]
    fn test_bit(data: &[u64], n: u64) -> bool {
        let word = (n / 128) as usize;
        let bit = (n / 2) & 63;
        (data[word] >> bit) & 1 == 1
    }

    #[inline(always)]
    fn is_prime(&self, n: u64) -> bool {
        if n < 2 { return false; }
        if n == 2 { return true; }
        if n & 1 == 0 { return false; }
        Self::test_bit(&self.data, n)
    }
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 3 {
        eprintln!("Usage: {} <A> <B> [--verbose]", args[0]);
        std::process::exit(1);
    }

    let a_in: i64 = args[1].parse().unwrap_or_else(|_| {
        eprintln!("Invalid number: {}", args[1]);
        std::process::exit(1);
    });
    let b_in: i64 = args[2].parse().unwrap_or_else(|_| {
        eprintln!("Invalid number: {}", args[2]);
        std::process::exit(1);
    });
    let verbose = args.get(3).map_or(false, |s| s == "--verbose");

    let (a_norm, b_norm) = if a_in > b_in { (b_in, a_in) } else { (a_in, b_in) };

    let mut a: u64 = if a_norm < 4 { 4 } else { a_norm as u64 };
    let b: u64 = b_norm as u64;

    if a & 1 == 1 { a += 1; }
    let b_even = if b & 1 == 1 { b - 1 } else { b };

    println!("=== Goldbach Conjecture Verifier (Rust) ===");
    println!("Input range (raw):       [{}, {}]", a_in, b_in);
    println!("Normalized even range:   [{}, {}]", a, b_even);

    if a > b_even {
        println!("No even numbers >= 4 in range. Nothing to test.");
        return;
    }

    let count = (b_even - a) / 2 + 1;
    println!("Even values to test:     {}", count);

    let timer = Instant::now();

    let sieve = BitSieve::new(b_even);

    let mut tested: u64 = 0;
    let mut first_fail: u64 = 0;
    let mut all_pass = true;

    let mut n = a;
    while n <= b_even {
        tested += 1;
        let mut found = false;

        if sieve.is_prime(n - 2) {
            if verbose {
                println!("{} = 2 + {}", n, n - 2);
            }
            found = true;
        }

        if !found {
            let half = n / 2;
            let mut p = 3u64;
            while p <= half {
                if sieve.is_prime(p) && sieve.is_prime(n - p) {
                    if verbose {
                        println!("{} = {} + {}", n, p, n - p);
                    }
                    found = true;
                    break;
                }
                p += 2;
            }
        }

        if !found {
            all_pass = false;
            if first_fail == 0 { first_fail = n; }
            if verbose {
                println!("{}: GOLDBACH FAILS", n);
            }
        }
        n += 2;
    }

    let elapsed = timer.elapsed();
    let ms = elapsed.as_secs_f64() * 1000.0;

    println!();
    println!("--- Results ---");
    println!("Even numbers tested:     {}", tested);
    if all_pass {
        println!("Goldbach holds:          YES (all tested values satisfy conjecture)");
    } else {
        println!("Goldbach holds:          NO  (first failure at {})", first_fail);
    }
    println!("Execution time:          {:.3} ms", ms);
}
