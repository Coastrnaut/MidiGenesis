# Research: MG-805 (E49)

## R1 Case counts per call
- Decision: an arm of 20,000 cases runs as successive calls `studio mgl fuzz --mode M --cases 5000 --seed S` with S =
  20261203, 20261204, ... adding each reply's `cases` until the total reaches 20,000 (at most MAX_CALLS = 2000 calls).
- Rationale: measured 2026-12-06 on the slot build: grammar `--cases 1000` returned 100 cases (90 valid, 10 invalid;
  the coverage campaign stops when coverage saturates), uniform `--cases 300` returned 229; `cases_requested` is not
  the count run. Counting the reply's `cases` keeps the frozen case count.
- Alternatives: four calls of 5000 (rejected: yields about 400 cases per arm).

## R2 Bytes baseline
- Decision: one call per seed document at seed 20261203, cases split 20,000 over the documents as evenly as
  possible (larger shares first), at most 5000 per call.
- Rationale: bytes mode mutates one file; `cases` equals the request (measured: 30 of 30).

## R3 Finding classes
- Decision: exception -> crash; timeout -> timeout; unbounded, unsanitized -> unbounded diagnostics; disagreement ->
  rejected grammar sentence; roundtrip -> non-idempotent format; expectation, stability -> secondary only. A failed
  case is a distinct (arm, seed, index) with a crash, timeout or unbounded finding.
- Rationale: kinds read from src/mgl/grammar_fuzz.cpp and src/mgl/robustness.cpp (MG-726, MG-166).

## R4 Round-trip
- Decision: `studio mgl roundtrip --mgl DOC` per seed document; a property `failed` counts as non-idempotent format;
  exit 4 (does not load) lists the document as not loadable.
- Rationale: properties P1..P5 are defined on loadable documents (MG-734).

## R5 Unmeasurable secondaries
- Decision: per-class expected-code match, stability, p99 slope, the 2 s soft budget and shrinking reported
  `not_estimable` with reasons; DEVIATIONS lists them.
- Rationale: the studio CLI output has no class, no per-case time and runs without stability or shrinking.
