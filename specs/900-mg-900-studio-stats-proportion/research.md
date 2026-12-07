# Research: `studio stats proportion` (MG-900)

## D1. Python integers need an exact big-integer layer

- Decision: a minimal unsigned big integer (`PyInt`, 32-bit limbs) with construction from 64-bit values, addition,
  multiplication by a small value and by another PyInt, exact division by a small value, comparison, `comb(n, k)`
  (multiplicative formula, exact at every step), `2 ** n`, conversion to double rounded half to even as CPython
  `PyLong_AsDouble` (OverflowError "int too large to convert to float" when the rounded value reaches 2^1024) and
  int/int true division correctly rounded as CPython `long_true_divide` (quotient with at least 55 significant bits
  plus a sticky bit, then one rounding).
- Rationale: stats.py uses `math.comb`, integer sums and `/` on Python integers in McNemar, Fisher and the binomial
  test; coefficients exceed 64 bits above n of about 67, so double or 64-bit arithmetic gives other bits (FR-006).
- Alternatives: long double or log-space arithmetic (rejected: different bits); a third-party big-number library
  (rejected: new dependency in mg_core for some 200 lines).

## D2. Floats as Python sees them

- Decision: p0, level, alpha and mde_power enter as `float(x)`; `k / n` with small integers is the IEEE quotient of
  the exactly converted operands (both below 2^53, so equal to Python's correctly rounded true division);
  `float ** int` uses `pymath::pow` as CPython float_pow does; `float(a + b) * (c + d) * ...` converts each integer
  factor exactly (all below 2^53 under the 10,000 bound).
- Rationale: an integer p0 of 0 or 1 would make stats.py compute in integers and return int-typed p values; the
  command and the parity test both pass `float(p0)`, which is what every entry does.

## D3. `_tails` order and sums

- Decision: probabilities are kept in ascending outcome order (the dict insertion order of stats.py), the three sums
  use CPython `sum` over floats (MG-898 pySum) on the selected values in that order, and `min(1.0, s)` follows Python's
  argument rule (1.0 unless s < 1.0).

## D4. Rounding of the MDE

- Decision: Python `round(x, 6)` is reproduced by formatting with `std::to_chars` fixed precision 6 (exact decimal
  of the binary value, half to even at the exact tie) and parsing back with `std::from_chars`; this is CPython's
  `double_round` (dtoa mode 3 plus strtod) for finite values.

## D5. Count bound and overflow

- Decision: every count and every total at most 10,000 (exit 2 above); binomial coefficients too large for a float
  in `binomial_exact` (n above about 1,030) raise the stats.py OverflowError, and the command exits 1
  `studio.stats.oracle_error` with the Python message. Reported to research as a stats.py limitation.
- Rationale: exact Fisher products grow with the square of the digit count; 10,000 keeps a call within seconds and
  far above every registered design.

## D6. Wilson z and Newcombe

- Decision: the single form's `wilson` uses the registered constant 1.959963984540054 at level 0.95 and `_z(level)`
  otherwise; risk differences call `_z(level)` (stats.py does, even at 0.95), so their Wilson limits can differ from
  the single-form constant in the last bits, exactly as in stats.py.

## D7. Parity comparison

- Decision: the governance test calls stats.py for every reference case of the five methods and for the synthetic
  cases, assembles the expected result object with the contract's rules and compares it with the command's result
  field by field (exact float equality after JSON, NaN/inf as null, int vs float type checked), with a planted
  perturbation. Fisher reference tables [a, b, c, d] map to the independent form k1 = a, n1 = a + b, k2 = c,
  n2 = c + d.
