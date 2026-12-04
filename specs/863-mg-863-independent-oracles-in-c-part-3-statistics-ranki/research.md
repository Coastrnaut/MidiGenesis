# Research: MG-863 independent oracles in C++, part 3

## R1 Reproducing the seeded datasets
- Decision: emulate Python's `random.Random(20261130)` in C++ (MT19937 seeded with init_by_array([20261130]);
  `random()` = (a>>5, b>>6) 53-bit; `randint(a,b)` = a + `_randbelow(b-a+1)` with `getrandbits(k)` rejection, k =
  bit length; `getrandbits(k<=32)` = next32 >> (32-k)).
- Rationale: FR-003 asks for the same cases; a recorded case file would freeze data rather than keep the generator.
- Alternatives: new C++-only seeded cases (rejected: parity on different cases is weaker); a checked-in dataset file
  (rejected: duplicates the generator).

## R2 Driving product programs without Python
- Decision: the oracle writes a step plan; a `cmake -P` driver runs each step with `execute_process` and writes its
  output to a file; the oracle then checks the files (MG-843 pattern).
- Rationale: portable rule (no `std::system`/`cmd`, no Win32 process API).

## R3 Song-fit reference
- Decision: reimplement the lab reference computation (chord-tone time, strong-beat chord tones, in-scale time, range,
  rounded to 3 decimals with Python rounding) inside the oracle, reading the `.mgproj` after its header line.
- Rationale: no Python at run time; the reference stays independent of the product. Equality with fit.py is shown in
  the parity record (same compared count and worst delta).

## R4 Number formatting
- Decision: Python `repr(float)` = shortest round-trip `std::to_chars`; `round(x, n)` = `to_chars(fixed, n)` then
  `from_chars`; `%.Nf` = `snprintf`.
- Rationale: identical logs make the parity record byte-comparable where possible; verdicts never depend on it.

## R5 Harness fold-in
- Decision: none needed; no `tests/scripts/` harness drives these nine oracles (scripts inventory and `git grep`).
