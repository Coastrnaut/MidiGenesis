# Research: `studio stats validate` and the re-binding (MG-905)

## D1 betavariate and gammavariate
- Decision: port CPython 3.12 Lib/random.py exactly: betavariate(a, b) = y / (y + gammavariate(b, 1)) with y =
  gammavariate(a, 1), 0.0 when y == 0; gammavariate: alpha > 1 Cheng (ainv = sqrt(2 alpha - 1), bbb = alpha - LOG4,
  ccc = alpha + ainv, loop u1 = random() with 1e-7 < u1 < 0.9999999 guard, u2 = 1 - random(), v = log(u1/(1-u1))/ainv,
  x = alpha exp(v), z = u1 u1 u2, r = bbb + ccc v - x, accept when r + SG_MAGICCONST - 4.5 z >= 0 or r >= log(z));
  alpha == 1: -log(1 - random()) * beta; alpha < 1: Ahrens-Dieter GS loop with b = (e + alpha)/e. Constants LOG4 =
  log(4.0), SG_MAGICCONST = 1.0 + log(4.5) through pymath.
- Rationale: the proportion cells draw beta-binomial rates with alpha 2.7 / beta 6.3 (ICC 0.1) and 0.7 / 1.6333...
  (ICC 0.3): both gamma branches are used.

## D2 Simulation determinism with threads
- Decision: replications are independent (seed per cell and replication); 4 worker threads take chunks of 50
  replications from a shared atomic counter and write hits into preallocated slots; output independent of scheduling.

## D3 Reference calls
- Decision: a table id -> (stats.py function name, C++ function, studio command, call) where the call reads the case
  `args` exactly as REFERENCE_CALLS (defaults: alternative "two-sided", mu 0.0, alpha 0.05, q 0.05; hodges_lehmann and
  icc1 with resamples 1; percentile/cluster bootstrap with stats.py defaults 10000 resamples and seed 20261203).
- Rationale: same arguments -> same values (the parity of the functions is already proven in G7a).

## D4 Python repr in failure texts
- Decision: repr of float via pyRepr, int as decimal, None as `None`, bool `True`/`False`, list `[a, b]` with ", ",
  tuple (interval90) `(a, b)`; `{tol:g}` via pyFormatG.

## D5 Document serialization
- Decision: the MG-904 Python-compatible writer with indent (2 for the document, 1 for the record), separators "," +
  newline and ": ", sort_keys, ensure_ascii, final LF.

## D6 Binding names
- Decision: `function` = `mg::xstats::<name>` (e.g. mcnemar_exact -> mg::xstats::mcnemarExact), `command` = the studio
  command whose result carries it (e.g. `studio stats proportion`), `oracle` = stats.py function name.

## D7 governance.r7_stats_binding in CMake script mode
- Decision: run the core host `studio stats validate --out <work>/validated_methods.json`, compare bytes with the
  committed file, parse with string(JSON) to check 20 ids validated, a C++ `function` and a `command` per id, and one
  deviation per id; the id set equals the ids in the reference folder (one file per id).
- Alternatives: Python (rejected: C++/CMake tooling first; the oracle side stays in test_validation.py).
