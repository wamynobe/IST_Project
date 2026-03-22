use std::env;
use std::time::Instant;

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.len() < 3 {
        eprintln!("Usage: {} <A> <B> [verbose: 0|1]", args[0]);
        std::process::exit(1);
    }

    let input_a: u64 = args[1].parse().expect("Invalid A");
    let input_b: u64 = args[2].parse().expect("Invalid B");
    let verbose: bool = args.get(3).map_or(false, |s| s == "1");

    let (mut a, mut b) = if input_a > input_b {
        (input_b, input_a)
    } else {
        (input_a, input_b)
    };

    a = std::cmp::max(4, a);
    if a % 2 != 0 {
        a += 1;
    }
    if b % 2 != 0 {
        b -= 1;
    }

    if a > b {
        println!("Normalized range: [{}, {}]", input_a, input_b);
        println!("Tested even values: 0");
        println!("Execution time: 0 us");
        return;
    }

    let start_time = Instant::now();

    let max_val = b as usize;
    let sieve_size = if max_val > 2 { (max_val - 3) / 2 + 1 } else { 0 };
    
    let mut is_prime_odd = vec![true; sieve_size];
    let mut primes = Vec::new();

    if max_val >= 3 {
        let mut i = 0;
        while i * i * 4 + 12 * i + 9 <= max_val {
            if is_prime_odd[i] {
                let p = 2 * i + 3;
                let mut j = (p * p - 3) / 2;
                while j < sieve_size {
                    is_prime_odd[j] = false;
                    j += p;
                }
            }
            i += 1;
        }

        for (i, &is_prime) in is_prime_odd.iter().enumerate() {
            if is_prime {
                primes.push(2 * i + 3);
            }
        }
    }

    let mut tested_count = 0;
    let mut all_satisfied = true;
    let mut first_failure = None;

    let mut n = a as usize;
    while n <= max_val {
        tested_count += 1;
        let mut found = false;

        if n == 4 {
            found = true;
            if verbose {
                println!("4 = 2 + 2");
            }
        } else {
            for &p in &primes {
                if p > n / 2 {
                    break;
                }
                let q = n - p;
                let q_idx = (q - 3) / 2;
                if is_prime_odd[q_idx] {
                    found = true;
                    if verbose {
                        println!("{} = {} + {}", n, p, q);
                    }
                    break;
                }
            }
        }

        if !found {
            all_satisfied = false;
            if first_failure.is_none() {
                first_failure = Some(n);
            }
            if !verbose {
                break;
            }
        }
        n += 2;
    }

    let duration = start_time.elapsed();

    println!("Normalized input range: [{}, {}]", a, b);
    println!("Tested even values: {}", tested_count);
    println!("All tested values satisfy Goldbach's conjecture: {}", if all_satisfied { "Yes" } else { "No" });
    if let Some(failure) = first_failure {
        println!("First failing value: {}", failure);
    }
    println!("Execution time: {} us", duration.as_micros());
}
