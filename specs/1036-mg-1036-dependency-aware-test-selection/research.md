# Research: MG-1036 dependency-aware test selection

## R1 Source of dependency knowledge
- Decision: map rows plus each test's declared inputs from the CTest JSON listing.
- Rationale: the listing is regenerated each run, needs no build and covers script checks (`-P <script>`, fixture
  folders) that a C++ include graph cannot see.
- Alternatives: MG-1006 dep-graph per changed C++ path (deferred: its verdict is full-gate for any product target,
  so for C++ it adds no narrowing today; wide C++ paths map to `full`); census TSV (needs a census run first).

## R2 Changed paths
- Decision: `git diff --name-status -M <base>` (committed and unstaged vs base, renames as R lines),
  `git diff --cached --name-status -M`, `git ls-files --others --exclude-standard`, each run; base default merge base
  with `round8/integ` if it resolves, else `HEAD~1`; BASE overrides.
- Rationale: covers renames (both paths) and deletes (old path) and untracked new files.

## R3 Per-case results
- Decision: ctest `--output-junit <file>`; a testcase with status `run` and no `<failure>` is pass, status `fail` or a
  `<failure>` child is fail, anything else (notrun, disabled, `<skipped>`) is not-run; a selected name absent from the
  file is not-run. Verified empirically on CMake 4.4 during implementation (T-task).
- Alternatives: parsing ctest console output (fragile), LastTest.log (not per run file).

## R4 Pattern syntax
- Decision: `*` matches within a path part, `**` across parts, `?` one char; ASCII case-insensitive; a pattern ending
  in `/**` also matches the folder's files at any depth.
- Rationale: familiar glob form; no regex in the map keeps rows reviewable.

## R5 Selector kinds
- Decision: `test:<ECMAScript regex on test name>`, `label:<regex on any label>`, `full`.
- Rationale: most core/cli tests have no label (F27 note §2), so names are needed; labels cover tiers.

## R6 Running the selection
- Decision: selected names are run with one `-R` regex built from the escaped names (`^(a|b)$`), plus `-L ^tier_fast$`
  as a second ctest invocation when SMOKE is on; full-gate runs `-L ^tier_gate$`. Each invocation writes its own
  JUnit file; the verifier reads all of them.
- Rationale: a single combined filter cannot OR a name regex with a label regex in ctest.

## R7 Too many changes
- Decision: more than 200 changed paths (MAX_CHANGES) gives full-gate. Rationale: a large change is a merge or a move,
  where the map is least trustworthy.
