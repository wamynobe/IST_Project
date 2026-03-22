use std::env;
use std::io::{self, BufWriter, Write};
use std::process::ExitCode;
use std::time::Instant;

#[inline]
fn is_prime_fast(x: u64, odd_prime: &[u8]) -> bool {
    if x == 2 {
        return true;
    }
    if x < 2 || (x & 1) == 0 {
        return false;
    }
    odd_prime[(x >> 1) as usize] != 0
}

#[inline]
fn find_goldbach_pair(
    n: u64,
    odd_prime: &[u8],
    odd_primes: &[u32],
) -> Option<(u32, u32)> {
    if n == 4 {
        return Some((2, 2));
    }

    let q2 = n - 2;
    if is_prime_fast(q2, odd_prime) {
        return Some((2, q2 as u32));
    }

    let half = n >> 1;
    for &p in odd_primes {
        let p64 = p as u64;
        if p64 > half {
            break;
        }
        let q = n - p64;
        if odd_prime[(q >> 1) as usize] != 0 {
            return Some((p, q as u32));
        }
    }
    None
}

fn parse_input() -> Result<(i64, i64, bool), String> {
    let mut verbose = false;
    let mut vals: Vec<i64> = Vec::with_capacity(2);

    for arg in env::args().skip(1) {
        if arg == "-v" || arg == "--verbose" {
            verbose = true;
            continue;
        }
        if vals.len() < 2 {
            match arg.parse::<i64>() {
                Ok(v) => vals.push(v),
                Err(_) => return Err("invalid numeric argument".to_string()),
            }
        } else {
            return Err("too many positional arguments".to_string());
        }
    }

    if vals.len() == 2 {
        Ok((vals[0], vals[1], verbose))
    } else {
        Err("usage: goldbach A B [--verbose|-v]".to_string())
    }
}

fn main() -> ExitCode {
    let (mut a, mut b, verbose) = match parse_input() {
        Ok(v) => v,
        Err(msg) => {
            eprintln!("{msg}");
            return ExitCode::from(2);
        }
    };

    if a > b {
        std::mem::swap(&mut a, &mut b);
    }

    let start = if a < 4 { 4_u64 } else { a as u64 };
    let end = if b < 0 { 0_u64 } else { b as u64 };
    let first_even = if (start & 1) == 0 { start } else { start + 1 };

    let tested = if first_even <= end {
        ((end - first_even) >> 1) + 1
    } else {
        0
    };

    println!("Normalized range: [{start}, {end}]");
    println!("Mode: {}", if verbose { "verbose" } else { "summary" });
    println!("Even values tested: {tested}");

    if tested == 0 {
        println!("All tested values satisfy Goldbach: YES");
        println!("Execution time: 0.000 ms");
        return ExitCode::SUCCESS;
    }

    let odd_size = ((end >> 1) + 1) as usize;
    let mut odd_prime = vec![1_u8; odd_size];
    odd_prime[0] = 0;

    let limit = (end as f64).sqrt() as u64;
    let mut i = 3_u64;
    while i <= limit {
        if odd_prime[(i >> 1) as usize] != 0 {
            let step = i << 1;
            let mut j = i * i;
            while j <= end {
                odd_prime[(j >> 1) as usize] = 0;
                j += step;
            }
        }
        i += 2;
    }

    let mut odd_primes: Vec<u32> = Vec::new();
    let mut x = 3_u64;
    while x <= end {
        if odd_prime[(x >> 1) as usize] != 0 {
            odd_primes.push(x as u32);
        }
        x += 2;
    }

    let mut verbose_p: Vec<u32> = if verbose {
        vec![0_u32; tested as usize]
    } else {
        Vec::new()
    };

    let timer = Instant::now();
    let mut all_ok = true;
    let mut first_fail = 0_u64;
    let mut fail_count = 0_u64;

    let mut idx = 0_usize;
    let mut n = first_even;
    while n <= end {
        match find_goldbach_pair(n, &odd_prime, &odd_primes) {
            Some((p, _q)) => {
                if verbose {
                    verbose_p[idx] = p;
                }
            }
            None => {
                if all_ok {
                    first_fail = n;
                }
                all_ok = false;
                fail_count += 1;
            }
        }
        idx += 1;
        n += 2;
    }
    let elapsed = timer.elapsed();

    if verbose {
        let stdout = io::stdout();
        let mut out = BufWriter::new(stdout.lock());
        let mut i_out = 0_usize;
        let mut n_out = first_even;
        while n_out <= end {
            let p = verbose_p[i_out];
            if p == 0 {
                writeln!(out, "{n_out}: FAIL").ok();
            } else {
                writeln!(out, "{n_out} = {p} + {}", n_out - p as u64).ok();
            }
            i_out += 1;
            n_out += 2;
        }
    }

    println!(
        "All tested values satisfy Goldbach: {}",
        if all_ok { "YES" } else { "NO" }
    );
    if !all_ok {
        println!("First failing value: {first_fail}");
        println!("Total failing values: {fail_count}");
    }
    println!(
        "Execution time: {:.3} ms",
        elapsed.as_secs_f64() * 1000.0
    );

    if all_ok {
        ExitCode::SUCCESS
    } else {
        ExitCode::from(1)
    }
}
