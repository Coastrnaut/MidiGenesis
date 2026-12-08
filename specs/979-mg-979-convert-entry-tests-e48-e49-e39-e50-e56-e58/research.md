# Research: MG-979 conversion decisions

R1-R7 of MG-976 (`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/research.md`) apply unchanged: one C++
program per entry (T1), kit-built run folders (O10), real-shaped fixtures on D inputs registered for regeneration, the
constant-override rule, the raise-record comparison (type name declared), dry runs as runner subprocesses under the Qt
guard (T4), and the OK/FAIL lines. Entry-specific decisions:

## R8. E48 load_stored and the residual list
- Decision: residual_e48.py pins the sha256 of the retained `load_stored` source and exercises `stored_facts`, `item_text`
  and the stored-arm stand-in; the equivalence report carries the residual-Python list with one reason per item (file
  assembly as argv input; loader reason text embeds the Python exception).
- Rationale: lead M4 ruling; MG-940 W5 keeps these in Python.

## R9. E49 reduced case and seeds
- Decision: the n=300 case uses an override file (TARGET 300, MAX_CASES_PER_CALL 100) on 2 dev MGL documents plus 1 under
  the Round 5 path (MG-940 W7); real-shaped fuzz fixtures are captured with off-list seeds (`capture_seed` field), and P
  fixtures carry the analysis's argv seeds. Block 1 refuses a manifest row with a registered capture seed.
- Alternatives: overriding SEED0 (rejected: not overridable in MG-940).

## R10. E39 rules without old assertions
- Decision: the 512-sampling half of the 216-or-512 rule and the 8-of-17 coverage (C13 contract
  docs/lab/engineering/rounds/round6/contracts/e39-raw-tables.md) are new exact checks on planted registries and raw
  tables; zero_differences 3 (C29 item 3) and the E32 reason cases (C35) assert behaviour only once those chores are on
  main (Clarifications).

## R11. E50 raise and overrides
- Decision: the planted raising statistic uses the MG-942 R8 test-mode throw hook (or a P input if the hook is absent);
  old side records OverflowError through a monkeypatched oracle, new side `studio.stats.oracle_error`; one registered-mode
  override case (refused) and one test-mode override case (`overrides` block in result.json and the run manifest).
- Finding for the lead: Python `mcnemar_exact` cannot overflow on real inputs.

## R12. E58 dry-run bound
- Decision: a one-seed runner seed list bounds the dry run (N_SEEDS stays 5, not overridable).

## R13. E39 runner block
- Decision: the old runner dry run (no studio binary) is block 9 of test_e39.cpp, calling the runner as a subprocess (T4)
  on a planted root; no Qt target and no new CTest name.
