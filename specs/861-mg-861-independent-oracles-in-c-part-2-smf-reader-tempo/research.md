# Research: Independent oracles in C++, part 2

## R1 Where the five Python oracles and their harnesses run

- Decision: switch the 11 CTest registrations that run them (tests/generators, tests/catalog, tests/mgl) and fold in
  the two harnesses `tests/scripts/test_smf_reader_independent.py` (oracle.smf_reader_selftest) and
  `tests/scripts/test_production_oracle_negative.py` (oracle.production_midi_negative).
- Rationale: `git grep` over tests/, cmake/, scripts/ and src/ lists exactly these users, plus the two DAW report
  comparers under scripts/daw/ that import the SMF reader as a module (MG-862 scope).
- Alternatives: also porting the DAW comparers here (rejected: MG-862 owns them and depends on this feature).

## R2 One strict reader instead of three scanners

- Decision: one independent strict SMF reader serves production, bundle and audiovisual checks.
- Rationale: product files are well formed; the strict reader derives the same tempo events, note on/off counts and End
  Of Track ticks as the lenient scanners, and refuses malformed files that the lenient scanners would also fail on
  (assertion or index error, exit 1).
- Alternatives: three separate C++ scanners mirroring each script (rejected: more code, no extra independence; all are
  independent of the product either way).

## R3 Numeric parity

- Decision: keep Python's floating-point operation order (`(dt*us)/ppq/1e6`, `v/127.0`, `r/m`); round-half-away with
  `std::round` on the double product for feed cues (equals `Decimal(x).to_integral_value(ROUND_HALF_UP)` for
  non-negative values); exact 64-bit fractions for the tempo oracle; floor division helper for possibly negative
  operands.
- Rationale: identical IEEE-754 double results give identical verdicts at the zero or 1e-6/1e-9 tolerances.

## R4 Negative control without Python

- Decision: `cmake -P` driver with `string(JSON SET)` for metadata edits, `file(COPY_FILE)` for the stem swap and the
  oracle's `--flip-byte` helper for the binary edit.
- Rationale: CMake cannot write arbitrary bytes (no NUL in strings); a tiny helper in the oracle program is portable.

## R5 Standing parity after deletion

- Decision: committed planted fixtures (valid and nine corrupt MIDI files, the Python dump of the valid file, a mutated
  tempo fixture, three refused visual documents) plus driver-made tampered copies of product exports, with the Python
  verdicts recorded in `parity-baseline.json`; `governance.r6_oracle_smf_parity` re-checks them.
- Rationale: mirrors MG-843's `governance.r6_oracle_metric_family_parity`.
