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
- Decision: test-select writes run.txt (selected tests plus the smoke set `tier_fast`, or the gate set on full-gate);
  the driver runs one ctest: `--tests-from-file run.txt` (CMake 3.29+, exact names, no command-line length limit)
  for `selected`/`no-changes`, `-L ^tier_gate$` for full-gate (no filter when no test has tier labels), with
  `--output-junit OUT/junit-1.xml`; the verifier checks every name of run.txt.
- Rationale: one invocation avoids running a test twice when it is both selected and in the smoke set; a name regex
  could exceed the Windows command-line limit with hundreds of tests. Fixture setup tests ctest adds are `extra`.

## R7 Too many changes
- Decision: more than 200 changed paths (MAX_CHANGES) gives full-gate. Rationale: a large change is a merge or a move,
  where the map is least trustworthy.
