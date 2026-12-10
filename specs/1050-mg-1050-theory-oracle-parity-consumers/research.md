# Research: MG-1050 parity and consumers

## R1 Parity grid
- Decision: v1 set (415, `tests/r6/theory/fixtures/dev`) under definitions 1 and 2, v2 set (158,
  `tests/r6/theory/fixtures-v2/dev`) under definitions 2; profiles `kk`, `temperley`: 1,976 runs per program.
- Rationale: matches the reference's own `dev` pairing and adds the cross-version runs the plan asks for (415 x 1/2).
- Alternative: v2 set under definitions 1 too (rejected: version 2 passages may use version-2-only inputs).

## R2 Running the reference
- Decision: the reference's command line, one process per run, `python -I theory_reference.py check ...`, as
  consumers do; outputs written to the build tree; timeout 1,800 s.
- Alternative: a batch Python driver importing the module (rejected: new Python, and bytes would come from a different
  path than the CLI's).

## R3 Comparison and fallback
- Byte comparison of stdout. On a difference: parse both with `string(JSON)`, mask the predeclared fields
  (`evidence.score`, `evidence.margin`, `evidence.runner_up.score` of `key.estimate` findings) and compare the rest
  byte-exact; for the masked numbers require |a-b| <= 1e-12 * max(|a|,|b|) (CMake has no float math: the comparison
  runs through `mg_oracle_theory compare-number A B 1e-12`, a tiny subcommand added to the oracle's CLI by this
  feature, test-only and documented in the contract).
- Report: `identical <n>, fallback <m> (max rel <x>), failures <f>`.

## R4 Pre-checks
- Manifests: `tests/r6/theory/fixtures/manifest.json` and `fixtures-v2/manifest.json` `dev.files` sha256 vs
  `file(SHA256)`; frozen list: the reference protocol's sha256 block (as `test_theory_reference.py frozen` reads it)
  vs the two reference files. Any mismatch fails before the grid.

## R5 Mutation non-vacuity
- Each `--plant` switch runs on the v1 set under definitions 1 and `kk` (415 runs) and stops at the first difference
  from the reference output already computed; pass when all four find one.

## R6 Product check test switch
- `--oracle <exe>` runs `<exe> check <notes> --definitions 1` through the test program's existing command runner; the
  same comparison rule; prints `oracle=native`. Registration: when `TARGET mg_oracle_theory`, pass
  `--oracle $<TARGET_FILE:mg_oracle_theory>` and drop the Python options; PASS regex unchanged apart from the kind.
- The program's independence scan (no source names the reference path) still holds: the oracle folder is
  `tests/oracles/theory`.

## R7 Entry boundary
- E51 shape: full `check --definitions 1` per passage, findings compared as (rule_id, tick, voices, subtype).
- E52 shape: `check --definitions 1 --profile kk`, the `key.estimate` finding's key/tied/margin to 4 decimals.
- Failure propagation: the driver is run once with each planted stub as the oracle and must exit non-zero naming the
  passage; the CTest wraps these as `oracle.theory_entry_boundary` (real) and two `WILL_FAIL` cases.
- Expected findings are written by hand with definitions references; they are the anchor (independence rule R3) and
  are not generated from either program.

## R8 Crosswalk and invariant map (S8)
- invariants.tsv rows `E51/E52 ... pending ... F34 (MG-1049, MG-1050)` become kind `native-new`, test
  `oracle.theory_entry_boundary`, assertion text, successor `MG-1050 (call-site switch after the run window)`.
  entries.tsv is not edited (its hash column ties to the frozen record). The map check and its self-test must stay green.

## R9 Research protocol review 2026-12-09 via PM (T4, T6, T9)
- Decision: the parity driver writes a header (shared fixture-generator input; "parity shows port fidelity to the frozen
  Python reference, not correctness"; the frozen file list checked, from theory-reference-protocol.md) and, for every
  difference beyond FR-002's fallback, a divergence row with a proposed class (oracle port defect, Python reference
  defect, product defect, spec ambiguity) left for research's ruling. The test still fails on any such row.
- Rationale: research rules on classes (T4); the disclosure keeps the claim of the parity result honest (T6, T9).
- Alternatives: auto-classifying by heuristics (rejected: classes need the written definition and a ruling).
