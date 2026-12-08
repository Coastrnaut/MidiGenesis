# Feature Specification: Convert the in-process entry tests e04, e32, e05, e08, e09 and e11 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-980-982-entry-tests-2` (group HE; spec directory
`specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11`)

**Created**: 2026-12-07

**Status**: Draft (pre-specced through analyze; implement waits for the predecessors named under "When implementable")

**Input**: User description: "MG-980 (Round 7 group HE, part II of the in-process entry tests): convert the in-process
entry tests tests/r6/e04, e32, e05, e08, e09 and e11 to fixture-fed CTest tests that feed each migrated entry's C++
analysis command (mg_evidence entry analyze/step, input-file contract row O10) recorded fixture files directly with no
studio process; planted callables become planted fixture files; residual Python files tests/r6/eNN/residual_eNN.py for
module-attribute and internal-call assertions."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group row HE (line 94), the MG-980 entry, the
section 8.5 residual table and acceptance items (g) (equivalence-checklist section 5, row O10 and section 5.5) and (h)
(section 6: T1, T2, T3 for E04, T4 and 6.4 conditions 1-3). Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md`
sections 1 (conditions 1-10), 2 (rows E04, E05, E08, E09, E11, E32), 5 (row O10, 5.5) and 6 (6.1 with ruling D2, 6.2,
6.3, 6.4, 6.4a). Residual baseline: `docs/lab/round7/residual-python-baseline.md`. Shared base, used and not redefined:
MG-966 (`specs/966-mg-966-harness-conversion-base` on `feat/mg-966-969-harness-base`: helpers, `mg_r7_converted_test()`,
allow-lists, assertion-map format, mutation driver, property snapshot, honesty-reasons rule) and MG-975
(`specs/975-mg-975-runner-standins-recorded-input-checks` on `feat/mg-974-975-corpus-harnesses`: the entry-conversion kit,
planted run-folder helper, residual template, fixture registry `tests/r6/r7/recorded-fixtures.json`, the stand-ins and
`governance.r7_residual_python`). Entry contracts: MG-943 (E04), MG-942 (E32) on `feat/mg-942-944-migration-wave5`;
MG-945 (E05, E08) and MG-946 (E09, E11) on `feat/mg-945-946-migration-wave6`.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (the conservative one where a no-peek or
registration rule is involved). Recorded as reversible lead decisions in the commit, ROSTER and these notes.

- Q: Does each converted entry keep one CTest name, or does its residual Python get a CTest name of its own? → A: One
  name. `research.r6_eNN` stays the only CTest name of the entry; the C++ test program runs `residual_eNN.py` as a
  subprocess step (T4: argv in, exit code and output out) and counts it as one mapped check group. The name, labels,
  timeout, working directory and pass expression stay as today (T2); no CTest name is added or removed.
- Q: How does the OK-line rule apply without breaking T2's "same pass condition"? → A: The pass expression
  `r6_eNN: OK` is kept byte-identical. The program prints `r6_eNN: OK checks=<n>` only after every C++ check and the
  residual step held. A FAIL_REGULAR_EXPRESSION matching the harness failure line prefix (`FAIL `) is added as the one
  declared, strengthening-only property difference, listed in the props-compare evidence as declared. If research rules
  that T2 forbids any property addition, the FAIL expression moves into the program (non-zero exit plus no OK line) and
  the property is dropped; no other change follows.
- Q: Where do the fixtures live and how are they declared? → A: Under `tests/r6/eNN/fixtures/recorded/<case>/` (one run
  folder per case, realised with the MG-975 planted run-folder helper layout: `recorded/index.jsonl`, `call-NNNN.json`,
  `steps.json`, the run manifest), plus one manifest per entry `tests/r6/eNN/fixtures/MANIFEST.json` (schema
  `mg.r7.entry_fixtures/1`) listing every fixture file with path, sha256, input class (D, S, P or I), origin (`regenerated`
  with its registry key, or `planted` with its MG-975 variant and the old planted callable it replaces) and the old test
  line it serves. Real-shaped fixtures are also entries of `tests/r6/r7/recorded-fixtures.json` so the MG-975
  regeneration test rebuilds them.
- Q: How does a committed fixture refer to the holdout, for the planted no-peek refusals? → A: Only through the token
  `@HOLDOUT@`, which the test expands at run time into a planted stand-in folder under its own work directory. No
  committed file of this feature names the holdout folder, its backup or the sealed briefs, and
  `governance.r7_tests_no_holdout_names` (MG-966) covers the fixture folders named in each registration.
- Q: The baseline line numbers of e11 (and the extra internal calls `rank_cell`, `census_pool`, `non_dominated`,
  `objectives_of` added by chore C21.5) no longer match the current file. Which list binds? → A: The union. Each baseline
  site (name and baseline line) and each site of a fresh scan of the file at the implement merge-base (the section 8.5
  rule: every `mod.<name>` set, call other than `analyze`, or attribute read in an assertion, aliases included) is either
  in the residual file or an `unneeded` row of the assertion map. The residual list may be longer than the baseline, never
  shorter.
- Q: Are the old tests' module-attribute setups (`mod.RESAMPLES = 200`, `mod.LEVELS = ...`, `mod.PER_CLASS = 2`,
  `mod.N_HISTORIES, mod.N_CALIBRATION = 6, 3`, `mod.SEEDS = ...`, `mod.BRIEFS = ...`) residual? → A: No, when the entry
  command declares the constant overridable in `describe`: such a set becomes a `--test-overrides FILE` fixture (test mode
  only) and its site is an `unneeded` map row naming the override file. A set of a constant the command does not declare
  overridable, and every attribute read inside an assertion, stays residual (read through `describe`, never a copy).
- Q: The old tests patch `mod.stats.cluster_mean_t` / `binomial_exact` / `rule_of_three` in when stats.py lacks them. →
  A: `unneeded`: the C++ statistics module provides each method (MG-899, MG-901), and the stats parity tests prove them;
  the map row says so.
- Q: E08's real replies come from runs with real process kills, whose timing varies run to run. How can they be
  sha256-pinned fixtures that a regeneration test rebuilds? → A: The bounded capture (6 histories, 3 calibration rounds
  through `--test-overrides`, as the old T008 run) runs on a planted root whose song paths hold D songs (dev MGL fixtures
  outside every registered set, source paths recorded in the manifest), never the R6-004 songs. The pinned files are the
  per-step recorded replies; the registry entry declares as volatile only the timing and clock pointers (`clock`,
  `moment_s`, `median_s`, per-call durations) and the `environment` block, and the regeneration compares every other field
  (envelope keys, revision and hash presence, exit codes, the stop point per history). A stable-field difference fails.
  Reversible: if research prefers I-class intermediates of the R6-004 songs, the fixtures move under
  `no-peek-intermediates.json` with their reasons.
- Q: How many planted cases must each entry's mutation run cover? → A: Every planted case of the old file (each fake-studio
  keyword plant such as `crash=`, `refuse=`, `lose=`, `half=`, `miss=`, `catalog=` and each planted file), counted at
  implement and written in the map header as `planted: <n>`, plus one inverted-condition case per assertion group (MG-966
  driver). The new file's planted count equals the old one; the O10 refusals of FR-007 are added cases and counted
  separately.
- Q: What run-time bound applies to the fixture-fed part? → A: The unchanged CTest timeouts stay the hard bound (T2).
  The fixture-fed part (no studio process) is expected to finish within 60 s per entry on the record machine; it is a
  reported figure in the evidence, not a pass condition.

## User Scenarios & Testing *(mandatory)*

The "users" are the engineer converting these six harnesses, the research reviewer who checks T1-T4, row O10 and section
5.5 at merge, and the lead who records the batch gate.

### User Story 1 - Each entry's analysis is tested from fixture files, not a fake studio (Priority: P1)

Today each of the six tests loads `scripts/experiments/eNN/analysis.py` in process, hands it a fake studio object and
plants faults as Python callables. After conversion a C++ test program feeds the migrated `mg_evidence entry analyze`
(and `entry step`) recorded run folders directly: real-shaped studio outputs captured on D or S inputs and pinned by
sha256, and planted run folders for every old planted callable. No studio process runs for these checks.

**Why this priority**: it is what the owner decision "Convert all 41, scheduled last" asks, and it is the only way the
tests keep checking the analysis once the Python analysis is gone (MG-960..965).

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e04$"` (and the same for each entry)
passes on a Release build with the same OK line as today.

**Acceptance Scenarios**:

1. **Given** the converted E04 test and its D/P fixture folders, **When** it runs, **Then** every one of the 24 old
   assertions holds in its exact form (T3), including "2 refused plantings excluded from the primary and counted as misses
   in the sensitivity", and it prints `r6_e04: OK checks=<n>` with n not below 24.
2. **Given** a planted fixture that replaces an old planted callable (for example the E04 crash at
   `main-04-augment-L3|plant`), **When** the analysis reads it, **Then** the record is the one the old test asserted (the
   unit excluded and listed, 671 cases), and the mutation run shows old and new both fail when that assertion is
   inverted.
3. **Given** an entry's recorded run folder from the fixture set, **When** the test runs the analysis twice, **Then**
   result.json and every run file are byte-identical between the runs.

---

### User Story 2 - Recorded inputs are checked exactly as the run of record will be (Priority: P1)

Row O10 and section 5.5: the analysis reads only files listed in the run's recorded listing with a matching sha256 and
the same run id. Each converted test proves the refusals on planted folders and proves that no fixture came from a
registered input.

**Why this priority**: recorded outputs of registered inputs are outcome-bearing; a fixture leak would break the
no-peek guarantee of the paper.

**Independent Test**: each converted test's O10 group passes; `governance.r7_recorded_inputs_no_peek` (MG-975) passes on
the tree with this feature's fixture folders.

**Acceptance Scenarios**:

1. **Given** planted run folders for each entry with an unlisted file, a hash mismatch, a file from another run id, a
   missing file and no listing at all, **When** the analysis reads each, **Then** it exits 7 with `recorded.unlisted`,
   `recorded.hash_mismatch`, `recorded.other_run`, `recorded.missing` and `recorded.no_manifest` respectively, as a
   technical failure.
2. **Given** a planted extra call and a planted reordered call in `steps.json` against the recorded listing, **When** the
   analysis reads them, **Then** the call-log difference is reported the same way as the old runner reports it.
3. **Given** the manifest of each entry's fixtures, **When** the no-peek scan runs, **Then** no fixture sha256 and no
   input hash in any listed argv is on the registered-input hash list, and no fixture is of class registered.

---

### User Story 3 - Assertions that need the module stay in a small residual file (Priority: P2)

Assertions that rest on a module attribute (set or read) or an internal function call of `analysis.py` cannot be
expressed through files. They move into `tests/r6/eNN/residual_eNN.py`, which reads registered constants through
`mg_evidence entry describe --entry ENN` (never a copy), and the C++ test runs it.

**Why this priority**: condition 3 of 6.4; without it the conversion would silently drop assertions.

**Independent Test**: `governance.r7_residual_python` reports these six entries as converted with no site in neither
place.

**Acceptance Scenarios**:

1. **Given** the baseline and the fresh scan, **When** the residual check runs, **Then** each site is in the residual file
   or an `unneeded` map row, and the check prints `r7_residual_python: OK converted=<c> pending=<p>` with these six
   entries counted as converted.
2. **Given** a planted residual file that assigns a literal to a baseline constant name, **When** the check runs,
   **Then** it is reported (research B1).

---

### User Story 4 - The registered behaviours of each entry keep their own tests (Priority: P1)

Each entry has pinned behaviours (equivalence-checklist section 2) and lead/research rulings that bind its tests.

**Why this priority**: these encode frozen entries, pre-run rows or rulings; losing one would change what a run of
record can show.

**Independent Test**: the named assertion groups of each converted test pass and each has a planted failing case in the
mutation log.

**Acceptance Scenarios**:

1. **E04 (C36 listing)**: **Given** the dev fixtures with the two refused plantings, **When** the analysis runs, **Then**
   the primary is byte-identical to the pre-C36 result, the refused plantings are listed by song, the secondary per-song
   recall is over 672 cases, and a planted refusal appears in both the listing and the sensitivity count.
2. **E32 (C35 'mixed' declaration, M5 brief)**: **Given** E32's describe output, **When** the E39 raw-table logic reads
   it, **Then** E32's not-representable raw table is declared with its reason and counted `mixed` (not `not_run`); a
   planted manifest without the reason gives `not_run`; E32 result.json is byte-identical. A planted statistic overflow
   gives `entry.analysis_error` with type `OverflowError` and the runner record `not_run "analysis_error:
   OverflowError"`. Registered mode refuses input-seed overrides (exit 7, `entry.refused.overrides_registered`), and a
   test-mode override is written into result.json and the manifest.
3. **E05 (SEED_SHIFT)**: **Given** a `--test-overrides` file with SEED_SHIFT, **When** the analysis runs in test mode,
   **Then** the override is used and written into result.json and the manifest; **When** the same override is given in
   registered mode, **Then** it is refused (exit 7). A class that applies to no song gives exit 5
   `entry.validation.class_not_applicable` naming the class.
4. **E08 (bounded real-studio run, loop entry)**: **Given** the per-step recorded files of the kill-and-recover
   histories, **When** they are fed step by step as the thin Python step list does, **Then** the records match the old
   ones (kill points as registered, no resend on recovery). The real-shaped replies come from one bounded real-studio run
   on dev inputs, kept as sha256-pinned fixtures and rebuilt by the regeneration test.
5. **E09**: seed list handling (the `--compile-seed` sequence equals the declared seeds) holds on the overridden seed
   list.
6. **E11 (C28 shared attribute file)**: **Given** the real `lab rank` dev captures
   (`tests/r6/e11/fixtures/lab-rank-dev-*.json`, byte-unchanged), **When** the four rankers are read over each pool,
   **Then** the census matches the old test, and the attribute file shared with chore C28's test is one committed file
   used by both, never a copy.

### Edge Cases

- E32's route items are still missing on main; its old test drives only the simulated path (no runner dry run). The
  converted test keeps that scope: the route-missing `not_run` record (`route_missing: ...` with every missing item) is a
  fixture case, and no dry run is added.
- E04, E05, E08, E09 and E11 end with a dry run of the real entry through the runner on a planted root with the slot
  binaries, skipped with an honesty reason when the build lacks `midigenesis_ws`. Under T4 that part converts to a
  subprocess call of the runner and keeps the same skip reason; the argument that names `midigenesis_ws` is added only
  inside `if(TARGET midigenesis_ws)`.
- A required studio key missing from a planted fixture gives exit 5 `entry.validation.missing_key` naming the key and the
  recorded file (condition 10); an optional key missing keeps the old default exactly, with the emitter citation in the
  entry contract.
- A real-shaped fixture goes stale when the studio changes: the MG-975 regeneration test fails naming the fixture and the
  first differing JSON path; the fix is a regenerated fixture plus a new manifest hash in one commit.
- E04's old dry run reads `corpus census` and `corpus read`; any fixture of those calls uses a D corpus (the dev
  fixtures), never the registered census sources.
- A fixture derived from an R6-004 song (class I) is allowed only as a non-outcome intermediate listed in
  `tests/r6/r7/no-peek-intermediates.json` with its entry id, reason and the equal manifest path (6.4a ruling 4); a match
  with a sealed or recorded-source hash is always a violation.
- A residual assertion on an internal call whose function leaves with `analysis.py` (MG-960..965) must target a surface
  that survives (describe, a step or stage output, the thin step script); if none exists, the site is listed as
  "residual until removal" in the equivalence report and the removal feature carries its replacement C++ test (plan
  rule: moved logic gets new C++ tests) (research.md R5).
- An old assertion that cannot be copied exactly (T3, E04) keeps its file part in Python (residual), never a weaker form.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of `research.r6_e04`, `research.r6_e32`, `research.r6_e05`, `research.r6_e08`, `research.r6_e09` and
  `research.r6_e11` MUST become a C++ test program registered through `mg_r7_converted_test()` (MG-966) with its include
  and link allow-list (T1), which feeds the entry's `mg_evidence entry analyze` / `entry step` command recorded run
  folders and checks its outputs; no studio process runs for the analysis checks. Expected values MUST come only from
  hand-written constants, sha256-pinned fixtures or the retained independent oracle (`scripts/experiments/stats.py`),
  never from the code under test (T1).
- **FR-002**: The subject of each converted file MUST be named in its assertion-map header: the migrated entry command
  (`mg_evidence entry ... --entry E04|E32|E05|E08|E09|E11`), the runner (for the dry-run part, as a subprocess) and the
  residual file.
- **FR-003**: Every old assertion site MUST map one to one to a new check (assertion map per file under this feature's
  `evidence/` folder, MG-966 format; counting rule: every `expect(` call site, every `assert` statement and every
  `raise AssertionError` in the test file, plus the checks of shared helpers it calls). Old counts on main: e04 24,
  e32 37, e05 22, e08 17, e09 20, e11 22 (142). The new test never has fewer; a dropped or merged assertion returns the
  group.
- **FR-004**: E04's 24 assertions MUST be copied exactly (T3): the same constants, reason strings, tolerances and
  expected values; an assertion that cannot be expressed exactly stays in `residual_e04.py`.
- **FR-005**: Non-planted fixtures MUST be real studio outputs on D or S inputs, pinned by sha256 in the entry's
  `MANIFEST.json` and registered in `tests/r6/r7/recorded-fixtures.json` (MG-975) with their regeneration command, fixed
  clock and seed (condition 9: every key the analysis reads appears in at least one real-shaped fixture).
- **FR-006**: Every old planted callable MUST be re-expressed as a planted fixture file using the MG-975 variant mapping
  (malformed output, wrong hash, missing field, wrong count, other run id, extra or reordered call) or, for crash,
  timeout and start failure, the MG-975 stand-ins through the runner; the planted-case count per entry MUST be unchanged (`planted: <n>` in the map header)
  and each MUST fail in both old and new in the mutation run.
- **FR-007**: Each converted test MUST include the O10 planted refusals on its own entry: unlisted file, hash mismatch,
  other run id, missing file, no listing (exit 7 with the matching `recorded.*` reason, in MG-909 order), and a planted
  extra call and reordered call (call-log difference reported).
- **FR-008**: Fixtures MUST come only from D, S and P inputs or I intermediates (5.5); never registered mode, the sealed
  holdout, its backup or the sealed briefs. A committed fixture that must name the holdout MUST use the token `@HOLDOUT@`.
  The fixture manifest MUST record each file's input class; the no-peek scan (MG-975) MUST pass over these folders.
- **FR-009**: Assertions that rest on a module attribute (set or read) or an internal function call MUST live in
  `tests/r6/eNN/residual_eNN.py` (MG-975 template, `python -I`, constants only through `entry describe`), run by the C++
  test as a subprocess; every baseline site of these six entries (e04 9, e05 4, e08 6, e09 1, e11 7, e32 4) and every
  site of the fresh scan (plan section 8.5 names) MUST be in the residual file or an `unneeded` map row; a site in neither
  returns the group.
- **FR-010**: A module-attribute set of a constant that `entry describe` declares overridable MUST become a
  `--test-overrides` fixture file used in test mode only, and its map row MUST name the file; registered mode refuses
  overrides (exit 7).
- **FR-011**: Each converted test MUST keep the old CTest name, labels (`research`), timeout (e04, e05, e08, e09, e32:
  600 s; e11: 300 s), working directory, RUN_SERIAL (none) and pass expression `r6_eNN: OK`; the honesty (skip) reason of
  the dry-run part MUST stay word for word. The one declared addition is FAIL_REGULAR_EXPRESSION on the harness failure
  prefix (clarification 2).
- **FR-012**: Each converted test MUST print its OK line only after every check and the residual step held, and MUST
  carry planted failing cases (its mutation cases) proving it cannot pass silently.
- **FR-013**: The entry-specific bindings MUST each have a check group with a planted failing case: E04 C36 listing and
  the 2 refused plantings (T3); E32 C35 `mixed` declaration, planted manifest without reason, planted OverflowError,
  registered-mode refusal of input-seed overrides and the test-mode override written into result and manifest; E05
  SEED_SHIFT test mode only (refused registered, recorded in result and manifest) and `class_not_applicable`; E08 per-step
  feeding, kill points, no resend on recovery and the bounded real-studio fixture (captured on D songs, timing and clock
  pointers the only declared volatile fields); E09 seed list handling; E11 four rankers
  over each pool and the attribute file shared with C28.
- **FR-014**: Required and optional studio keys MUST follow condition 10: a planted missing required key gives exit 5
  naming key and file; an optional key keeps the old default (the entry contract cites the emitter). Planted missing-key
  inputs test only the failure.
- **FR-015**: Each old Python harness MUST stay in place as the oracle until old and new give identical verdicts on the
  same inputs (mutation log and verdict comparison); it is deleted only in the same change that adds its replacement with
  the assertion map, mutation log and property comparison.
- **FR-016**: Tests or test arguments that need `midigenesis_ws` (the dry-run part, the regeneration of this feature's
  real-shaped fixtures) MUST be registered only inside `if(TARGET midigenesis_ws)`; the fixture-fed part depends only on
  `mg_evidence` (Qt-free) and Python.
- **FR-017**: The experiment registration MUST stay byte-identical (owner "dont touch the experiment regrestration"):
  `scripts/experiments/frozen.json`, every file it pins (entry texts, `analysis.py` files, the rules files) and the
  registration rows of the deviation log. A test that needs a bounded variant edits only a planted copy in its work
  folder.
- **FR-018**: No provider or paid call, no network connection, no product source change (src/, include/, tools/), and
  mg_core stays Qt-free.
- **FR-019**: Condition 5 (required matches) MUST hold for every converted check: on the same inputs the converted
  test asserts the same outcome category, estimate sign, p, Holm input, units counted and the same not_estimable,
  not_run and technical_failure records as the old test, with result.json and run files byte-identical or within the
  `reproduction-rules.md` Track B tolerance only where floating-point order differs; where the old entry raised, the
  planted case gives a technical-failure record of the same unit class (a crash never becomes an excluded unit and an
  excluded unit never a crash).

### Key Entities

- **Converted test program**: one C++ program per entry, the oracle for the entry command; its checks carry ids from the
  assertion map.
- **Recorded fixture folder**: a run folder with listing, call files, steps.json and manifest, of class D, S, P or I.
- **Entry fixture manifest**: `tests/r6/eNN/fixtures/MANIFEST.json`, every fixture with sha256, class, origin and the
  old line it serves.
- **Override fixture**: a `--test-overrides` file standing for an old module-attribute set.
- **Residual file**: `tests/r6/eNN/residual_eNN.py`, only internal-access assertions.
- **Assertion map, mutation log, property comparison**: evidence of T2 under `specs/980-.../evidence/`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e04|research\.r6_e32|research\.r6_e05|research\.r6_e08|research\.r6_e09|research\.r6_e11|governance\.r7_residual_python)$"`
  passes.
- **SC-002**: 100% of the 142 old assertion sites are mapped (no row dropped or merged); all 24 E04 rows are kind
  `exact`.
- **SC-003**: 100% of old planted cases fail in both old and new in the mutation run, with the planted count per entry
  unchanged; zero verdict differences between old and new on the same inputs.
- **SC-004**: 6 of 6 entries carry the O10 refusal set (5 refusals plus extra and reordered call) and each fails as
  expected.
- **SC-005**: Zero fixtures of class registered; zero committed files naming the holdout, its backup or the sealed
  briefs; zero bytes changed in frozen.json, its pinned files and the deviation-log registration rows.
- **SC-006**: `ctest -N` shows no CTest name removed or added for these six entries; the property comparison shows no
  difference other than the declared FAIL expression.
- **SC-007**: The evidence reports the fixture-fed run time per entry (expected under 60 s, reported only; the
  unchanged CTest timeout is the bound).

## When implementable

Implement starts only when all of these are on main: the M5 wave MG-942 (E32) and MG-943 (E04); the M6 wave MG-945 (E05,
E08) and MG-946 (E09, E11); HA MG-966 (base; MG-967..969 per the plan's predecessor list); HB MG-970..973; HC MG-974 and
MG-975 (with rows O2, O3 and O9 passing on the stand-ins); and the chores the entry tests read: C28 (E11 lab-rank pool
form and shared attribute file; E32 manifest with C35), C29 (E11 strict `objectives` key), C35 (E32 `mixed`
declaration) and C36 (E04 refusal listing). Specify..analyze are pipelined now (schedule rule 2).

## Estimate

2.75 h (plan of record): about 0.45 h per entry for six entries, under the 3 h split rule; no split.

## Assumptions

- The migrated commands follow the MG-942/943/945/946 contracts (exits 0, 2, 3, 5, 7; `--test-overrides`; describe
  constants). If an entry command lacks an override the old test needs, the set stays residual (FR-009/FR-010).
- The MG-975 kit (planted run-folder helper, variant mapping, residual template, registry, no-peek scan) is on main.
- The old Python files stay runnable until removal: the analysis.py files are retained until MG-960..965 removes them
  after equivalence, so old and new can run side by side for the mutation run.
- Line counts on the worktree base (1,347 lines in the six files) differ slightly from the plan's 1,304 (measured at
  caac7aaba); the scope is the files, not the count.
