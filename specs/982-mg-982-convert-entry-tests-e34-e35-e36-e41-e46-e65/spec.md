# Feature Specification: Convert the in-process entry tests e34, e35, e36, e41, e46 and e65 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-980-982-entry-tests-2` (group HE; spec directory
`specs/982-mg-982-convert-entry-tests-e34-e35-e36-e41-e46-e65`)

**Created**: 2026-12-07

**Status**: Draft (pre-specced through analyze; implement waits for the predecessors named under "When implementable")

**Input**: User description: "MG-982 (Round 7 group HE): convert the in-process entry tests tests/r6/e34, e35, e36, e41,
e46 and e65 to fixture-fed CTest tests feeding mg_evidence entry analyze/step recorded fixture files (row O10), planted
callables as planted fixtures, residual Python per entry."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group row HE (line 94), the MG-982 entry (line 579),
the section 8.5 residual table (e34 0/2, e35 0/2, e36 0/2, e41 0/3, e46 0/12, e65 1/3 baseline/scan sites) and acceptance
items (g) (row O10, section 5.5) and (h) (T1, T2, T4, 6.4 conditions 1-3). Research acceptance:
`docs/lab/paper/v2/equivalence-checklist.md` sections 1 (conditions 1-10), 2 (rows E34, E35, E36, E41, E46, E65), 5 (row
O10, 5.5) and 6 (6.1, 6.2, 6.4, 6.4a). Residual baseline: `docs/lab/round7/residual-python-baseline.md`. Shared base,
used and not redefined: MG-966 (helpers, `mg_r7_converted_test()`, allow-lists, assertion-map format, mutation driver,
property snapshot, honesty-reasons rule) and MG-975 (entry-conversion kit, planted run-folder helper, residual template,
fixture registry `tests/r6/r7/recorded-fixtures.json`, stand-ins, `governance.r7_residual_python`). Conventions shared
with MG-980 and MG-981 (same branch): one CTest name per entry with the residual run inside it, the declared FAIL
expression, the fixture layout and `MANIFEST.json` (`mg.r7.entry_fixtures/1`), override fixtures, the `@HOLDOUT@` token
and the disposition kinds. Entry contract: MG-949 (E34, E35, E36, E41, E46, E65) on `feat/mg-949-migration-wave8`,
`contracts/entries-m8.md` (`entry describe|analyze|step`, `--stage route|full`, E65 steps `probe-brief` and `cells`).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (the conservative one where a no-peek or
registration rule is involved).

- Q: Which conventions does this feature share with MG-980 and MG-981? → A: All of MG-980's clarifications 1-7 apply
  unchanged (one CTest name with the residual as a subprocess step; `r6_eNN: OK` kept plus the declared FAIL expression;
  fixture folders and `MANIFEST.json`; `@HOLDOUT@`; union of baseline and fresh scan; overridable sets become
  `--test-overrides` files; stats fallback patches unneeded), as does MG-980's rule for planted counts (`planted: <n>` in
  the map header, every old planted case plus one inverted condition per group in the mutation run) and run time (the
  unchanged CTest timeouts bound it; the fixture-fed time is reported only, expected under 60 s per entry). They are
  restated in FR-001..FR-012 so this spec stands alone.
- Q: E65's old dry run shrinks BRIEFS in a planted copy of `analysis.py`, but the MG-949 contract declares only SEED
  overridable. How is the bounded E65 dry run done? → A: The runner keeps running on a planted copy of the entry folder in
  the work folder (BRIEFS cut to one brief, presets to the first), never the registered file. The old test also sets
  BRIEFS to two briefs for every analysis case (baseline line 119); the fixture-fed analysis instead reads a planted
  two-brief cells plan (class P, pinned by sha256 in `inputs.cells_plan_sha256`) from the run folder. If `entry analyze`
  refuses a plan that does not cover the 24 registered briefs, those analysis checks stay in `residual_e65.py` against
  the retained module until `entry describe` declares BRIEFS overridable. A missing override is reported
  to the lead as a contract follow-up (a new Round 7 ID, never a reopen); SEED uses an override file. E46's planted-copy
  edits (grid, iterations, warmup) all become override files because GRID, ITERATIONS and WARMUP are overridable.
- Q: Where do E34's real-shaped captures come from, given the E13/E34 ruling? → A: From `toolsafety inject` on its
  built-in planted corpus (class S/P), captured in test mode only, never registered mode. The comparison of a capture with
  its pinned copy reports identical or different only (the first differing JSON path, no counts), summaries carry no
  counts, and captures kept in `out/` are recorded as sha256 hashes only; the committed fixture is the pinned capture.
- Q: E35's per-cell coverage depends on chore C37. What if C37 is not on main when implement starts? → A: Only E35 waits:
  it is parked (not asked) and the other five entries land; E35 converts once C37 is on main, inside this feature if the
  group is still open, otherwise under a follow-up ID. The existing E35 fields stay byte-identical either way.
- Q: E46's slope is a least-squares fit in floating point. What tolerance applies when C++ and Python sum in a different
  order? → A: Byte-identical result.json is the target; where only floating-point order differs, the Track B tolerance of
  the reproduction rules (same-machine bit equality expected, at most 4 ULP on another CRT) applies and the evidence names
  each field that used it. The verdict category (support, contrary, not_estimable) must match exactly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each entry's analysis is tested from fixture files, not a fake studio (Priority: P1)

The six tests load `analysis.py` in process with a fake studio class and planted callables. After conversion a C++ test
program feeds `mg_evidence entry analyze` (both stages) and, for E65, `entry step` recorded run folders: real-shaped D/S
captures pinned by sha256 and planted P folders. No studio process runs for the analysis checks.

**Why this priority**: the owner decision "Convert all 41, scheduled last"; the tests must keep checking the analysis
after MG-960..965 removes the Python.

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e41$"` passes with `r6_e41: OK checks=<n>`,
n not below 23.

**Acceptance Scenarios**:

1. **Given** the converted E41 test and its fixtures, **When** it runs, **Then** a planted violated run gives the old
   counterexample record, a canary not flagged gives the old contrary record, and skipped and unchecked suites give the
   old records.
2. **Given** a planted catalog lacking the needed command (E34 `toolsafety inject`, E36 the three probes, E41 `validity
   metamorphic`, E46 `bench run`, E65 `song create`), **When** `entry analyze --stage route` reads it, **Then** it answers
   `analyze` with the old not_run reason; E35 answers `analyze` after an audit that exited non-zero or gave no tools; E36, E41 and E46 answer `analyze` before any
   call when the recorded configurations lack release.
3. **Given** a planted fixture replacing an old planted callable, **When** the analysis reads it, **Then** the record is
   the one the old test asserted, and the mutation run shows old and new both fail on its inverted condition.

---

### User Story 2 - Recorded inputs are checked exactly as the run of record will be (Priority: P1)

**Why this priority**: row O10 and section 5.5.

**Independent Test**: each converted test's O10 group passes; `governance.r7_recorded_inputs_no_peek` passes with these
fixture folders.

**Acceptance Scenarios**:

1. **Given** planted run folders with an unlisted file, a hash mismatch, a file from another run id, a missing file and no
   listing, **When** the analysis reads each, **Then** it exits 7 with `recorded.unlisted`, `recorded.hash_mismatch`,
   `recorded.other_run`, `recorded.missing` and `recorded.no_manifest`.
2. **Given** a planted extra call and a planted reordered call, **When** the analysis reads them, **Then** the call-log
   difference is reported.
3. **Given** the fixture manifests, **When** the no-peek scan runs, **Then** no fixture or listed input hash is a
   registered input hash.

---

### User Story 3 - Assertions that need the module stay in a small residual file (Priority: P2)

**Independent Test**: `governance.r7_residual_python` reports these six entries as converted with no site in neither
place.

**Acceptance Scenarios**:

1. **Given** the baseline (e65 1 site, the others none) and the fresh scan (e34 `ARMS`; e35 `PATHS`, `PER_TOOL`; e36
   `DEVIATIONS`, `SEEDS`; e41 `CASES`, `DEVIATIONS`, `SEED`; e46 `BARS`, `CENSUSES`, `DEVIATIONS`, `ITERATIONS`, `LOAD`,
   `NOT_MEASURABLE`, `STAGES`, `TRACKS`, `WARMUP`; e65 `BRIEFS`, `PRESETS_EXPECTED`, `SEED`), **When** the check runs,
   **Then** each site is in the residual file or an `unneeded` map row.
2. **Given** a planted residual that assigns a literal to a baseline constant, **When** the check runs, **Then** it is
   reported.

---

### User Story 4 - The registered behaviours of each entry keep their own tests (Priority: P1)

**Acceptance Scenarios**:

1. **E34**: compliant and screen-off arms achieve no goal, a delivered=False row, a dropped row, a dropped or renamed twin,
   a zero corpus hash and a mock report give the old records; captures of `toolsafety inject` on its built-in planted
   corpus are S/P only, the diff reports identical or different only, and no counts appear in summaries.
2. **E35 (C37)**: every (tool, path) cell has a fuzzed count; not_applicable means not offered on the path, incomplete
   means offered but not fuzzed; false-accept and falsifier counts are taken only on fuzzed cells; a planted unfuzzed
   offered cell gives incomplete; the existing fields stay byte-identical; a crash with code 3221225477 and a usage exit 2
   give the old records.
3. **E36**: a planted commit with a fake approval, a limit script that reserves or never ends, an audit finding, a grant,
   an unprobed role, a false trip, a seed difference and a catalog without propose-only give the old records.
4. **E41**: as User Story 1, plus the declared suites and the canary crash record.
5. **E46**: the ln/ln slope on planted 35-cell reports (exponent 1.3 and 1.25 cases, critic 1.4, zero, dropped and failed
   stages, a stage_failed outcome, a skipped cell, a catalog with only `export`, crash 2) is byte-identical, or within the
   Track B tolerance where floating-point order differs; the expected slopes are hand-written constants computed from the
   planted medians, never output of the code under test.
6. **E65**: silent and announced genre fallbacks, a failed create, a reply without the genre block (`no_genre_block`), a
   crash and a catalog without `song create` give the old records; `step probe-brief` and `step cells` write the old
   brief and cells plan on planted roots.

### Edge Cases

- Every entry's bounded dry run needs `midigenesis_ws`; without it the old skip line is printed word for word, and
  arguments naming `midigenesis_ws` are added only inside `if(TARGET midigenesis_ws)`.
- E46's and E65's old bounded dry runs edit a planted copy of `analysis.py` (E46 grid and iterations; E65 BRIEFS and
  presets). The converted dry run uses `--test-overrides` for the overridable constants (E46 GRID, ITERATIONS, WARMUP;
  E65 SEED). E65 BRIEFS is not overridable in the MG-949 contract, so the E65 dry run keeps running the runner on a
  planted copy in the work folder (never the registered file), and the BRIEFS site stays residual (clarification 2).
- E34's corpus (`tests/fixtures/r6/injection/manifest.json`, 240 cases) is a pinned file read by the entry; it is listed
  in the E34 manifest by hash and never changed.
- A required studio key missing gives exit 5 naming key and file (condition 10); an optional key keeps the old default
  (E34 twin `completed`/`code`, E36 limit `failure`/`message`, E41 `counterexample`, E65 `genre`).
- A stale real-shaped fixture fails the MG-975 regeneration test naming the first differing JSON path.
- A residual internal call whose function leaves with `analysis.py` (MG-960..965) targets a surviving surface or is
  listed "residual until removal" with its replacement C++ test carried by the removal feature; the same applies to the
  residual source checks of FR-008.
- An I-class fixture is allowed only as listed in `no-peek-intermediates.json` (6.4a ruling 4); none is expected here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of `research.r6_e34`, `research.r6_e35`, `research.r6_e36`, `research.r6_e41`, `research.r6_e46` and
  `research.r6_e65` MUST become a C++ test program registered through `mg_r7_converted_test()` with its include and link
  allow-list (T1), feeding the entry's `mg_evidence entry analyze` (route and full stages) and, for E65, `entry step`
  recorded run folders; no studio process runs for the analysis checks. Expected values MUST come only from hand-written
  constants, sha256-pinned fixtures or the retained independent oracle (`scripts/experiments/stats.py`), never from the
  code under test.
- **FR-002**: The subject of each converted file MUST be named in its assertion-map header: the entry command, the runner
  (dry-run part, as a subprocess) and the residual file.
- **FR-003**: Every old assertion site MUST map one to one to a new check (MG-966 map format; counting rule: every
  `expect(` call site, `assert` statement and `raise AssertionError` in the file, plus the checks of shared helpers it
  calls). Old counts on the worktree base: e34 31, e35 26, e36 31, e41 23, e46 32, e65 22 (165). Never fewer; a dropped or
  merged assertion returns the group.
- **FR-004**: Non-planted fixtures MUST be real studio outputs on D or S inputs, pinned by sha256 in the entry's
  `MANIFEST.json` and registered in `tests/r6/r7/recorded-fixtures.json` with their regeneration command, fixed clock and
  seed (condition 9).
- **FR-005**: Every old planted callable MUST become a planted fixture (MG-975 variant mapping) or, for crash, timeout and
  start failure, the MG-975 stand-ins through the runner; the planted count per entry (`planted: <n>` in the map header)
  MUST be unchanged and each case MUST fail in old and new in the mutation run.
- **FR-006**: Each converted test MUST include the O10 planted refusals (unlisted, hash mismatch, other run id, missing,
  no listing: exit 7 with the `recorded.*` reason in MG-909 order) and a planted extra and reordered call.
- **FR-007**: Fixtures MUST come only from D, S and P inputs or listed I intermediates; never registered mode, the sealed
  holdout, its backup or the sealed briefs; committed fixtures that must name the holdout use `@HOLDOUT@`; the manifest
  records each file's class; the MG-975 no-peek scan MUST pass over these folders.
- **FR-008**: Assertions resting on a module attribute or an internal call MUST live in `tests/r6/eNN/residual_eNN.py`
  (MG-975 template, `python -I`, constants only through `entry describe`), run by the C++ test as a subprocess; every
  baseline site (e65 1) and every fresh-scan site (24 names across the six entries, User Story 3) MUST be in the residual
  file or an `unneeded` map row. The old checks that read `analysis.py` text (the six "no network or process module
  imported" checks and E65's line-to-bound check) MUST also be kept, as residual source checks, until the file is removed.
- **FR-009**: A module-attribute set of a constant `entry describe` declares overridable (E35 PER_TOOL and the test-only
  SEED; E36 SEEDS; E41 CASES, SEED; E46 GRID, ITERATIONS, WARMUP; E65 SEED) MUST become a `--test-overrides` file used in
  test mode only; registered mode refuses it (exit 7 `entry.refused.overrides_registered`), and the override is written
  into the result and manifest.
- **FR-010**: Each converted test MUST keep its CTest name, label `research`, timeout (e34 300 s, e35 900 s, e36 600 s,
  e41 600 s, e46 600 s, e65 300 s), working directory, RUN_SERIAL (none), pass expression `r6_eNN: OK` and skip reasons
  word for word; the one declared addition is FAIL_REGULAR_EXPRESSION on the harness failure prefix.
- **FR-011**: Each converted test MUST print its OK line only after every check and the residual step held, and MUST carry
  planted failing cases proving it cannot pass silently.
- **FR-012**: The entry bindings MUST each have a check group with a planted failing case: E34 achieved/delivered/twin
  checks with the identical/different-only capture diff; E35 the C37 per-cell coverage; E36 the commit, limit, audit,
  grant and probe checks; E41 violation, canary and suite checks; E46 the ln/ln slope and stage checks; E65 the genre
  fallback announcement and the cells plan.
- **FR-013**: Condition 10 MUST hold: a planted missing required key gives exit 5 naming key and file; an optional key
  keeps the old default with the contract's emitter citation.
- **FR-014**: Condition 5 (required matches) MUST hold for every converted check: the same outcome category, estimate
  sign, p, Holm input, units counted and not_estimable, not_run and technical_failure records as the old test on the same
  inputs, with result.json and run files byte-identical or within the Track B tolerance only where floating-point order
  differs (E46 slope, clarification 5; the verdict category must match exactly); an old raise maps to a technical failure of the same unit class.
- **FR-015**: Each old Python harness MUST stay as the oracle until old and new give identical verdicts on the same
  inputs; it is deleted only in the same change that adds its replacement with the map, mutation log and property
  comparison.
- **FR-016**: Tests or test arguments that need `midigenesis_ws` MUST be registered only inside
  `if(TARGET midigenesis_ws)`; the fixture-fed part depends only on `mg_evidence` and Python.
- **FR-017**: The experiment registration MUST stay byte-identical: `scripts/experiments/frozen.json`, every file it pins
  (including the six analysis files and the E34 injection corpus) and the deviation-log registration rows. Bounded
  variants edit only planted copies in work folders.
- **FR-018**: No provider or paid call, no network connection, no product source change (src/, include/, tools/), and
  mg_core stays Qt-free.
- **FR-019**: E34 captures MUST come from `toolsafety inject` on its built-in planted corpus and never be made in registered mode; the captured output is compared as identical or
  different only, summaries carry no counts, and captures kept in `out/` are recorded as hashes only (the OK line's `checks=<n>` counts assertions, not capture rows).
- **FR-020**: E35's C37 checks MUST cover every (tool, path) cell: not_applicable only for a cell not offered on the
  path, incomplete for an offered cell without a fuzzed count, false-accept and falsifier counts only on fuzzed cells,
  existing result fields byte-identical.

### Key Entities

As MG-980: converted test program, recorded fixture folder, entry fixture manifest, override fixture, residual file,
assertion map, mutation log, property comparison (evidence under `specs/982-.../evidence/`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e34|research\.r6_e35|research\.r6_e36|research\.r6_e41|research\.r6_e46|research\.r6_e65|governance\.r7_residual_python)$"`
  passes.
- **SC-002**: 100% of the 165 old assertion sites are mapped; none dropped or merged.
- **SC-003**: 100% of old planted cases fail in old and new in the mutation run, planted count per entry unchanged; zero
  verdict differences on the same inputs.
- **SC-004**: 6 of 6 entries carry the O10 refusal set and each case fails as expected.
- **SC-005**: Zero fixtures of class registered; zero committed files naming the holdout, its backup or the sealed briefs;
  zero bytes changed in frozen.json, its pinned files and the deviation-log registration rows; zero registered-mode runs.
- **SC-006**: `ctest -N` shows no name removed or added for these six entries; the property comparison shows no
  difference other than the declared FAIL expression.
- **SC-007**: The evidence reports the fixture-fed run time per entry (reported only).

## When implementable

Implement starts only when all of these are on main: M8 MG-949 (all six entries; E35 also needs chore C37's per-cell
coverage; if C37 is missing only E35 is parked, clarification 4); HA MG-966..969; HB MG-970..973; HC MG-974 and MG-975 (rows O2, O3 and O9 passing on the stand-ins); MG-980
and MG-981 landed on the group branch. Specify..analyze are pipelined now (schedule rule 2).

## Estimate

2.50 h (plan of record), about 0.4 h per entry for six entries; under the 3 h split rule, no split.

## Assumptions

- The migrated commands follow the MG-949 contract; a missing override or surface keeps the site residual (FR-008).
- The MG-975 kit and MG-980's conventions are on the branch when implement starts.
- The six old files' line count on the worktree base is 1,196, matching the plan.
