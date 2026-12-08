# Feature Specification: Convert the in-process entry tests e10, e60, e14, e15 and e26 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-980-982-entry-tests-2` (group HE; spec directory
`specs/981-mg-981-convert-entry-tests-e10-e60-e14-e15-e26`)

**Created**: 2026-12-07

**Status**: Draft (pre-specced through analyze; implement waits for the predecessors named under "When implementable")

**Input**: User description: "MG-981 (Round 7 group HE): convert the in-process entry tests tests/r6/e10, e60, e14, e15
and e26 to fixture-fed CTest tests that feed each migrated entry's C++ analysis command (mg_evidence entry analyze/step,
input-file contract row O10) recorded fixture files directly with no studio process; planted callables become planted
fixture files; residual Python files tests/r6/eNN/residual_eNN.py for module-attribute and internal-call assertions."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, group row HE (line 94), the MG-981 entry, the
section 8.5 residual table and acceptance items (g) (row O10, section 5.5) and (h) (T1, T2, T4, 6.4 conditions 1-3).
Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` sections 1 (conditions 1-10), 2 (rows E10, E14, E15,
E26, E60), 5 (row O10, 5.5) and 6 (6.1 with ruling D2, 6.2, 6.4, 6.4a). Residual baseline:
`docs/lab/round7/residual-python-baseline.md`. Shared base, used and not redefined: MG-966 (helpers,
`mg_r7_converted_test()`, allow-lists, assertion-map format, mutation driver, property snapshot, honesty-reasons rule) and
MG-975 (entry-conversion kit, planted run-folder helper, residual template, fixture registry
`tests/r6/r7/recorded-fixtures.json`, stand-ins, `governance.r7_residual_python`). Conventions shared with MG-980
(`specs/980-mg-980-convert-entry-tests-e04-e32-e05-e08-e09-e11`, same branch): one CTest name per entry with the residual
run inside it, the declared FAIL expression, the fixture layout and `MANIFEST.json` (`mg.r7.entry_fixtures/1`), override
fixtures, the `@HOLDOUT@` token and the disposition kinds. Entry contracts: MG-946 (E10) on
`feat/mg-945-946-migration-wave6`; MG-947 (E60, E14) and MG-948 (E15, E26) on `feat/mg-947-948-migration-wave7`.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (the conservative one where a no-peek or
registration rule is involved).

- Q: Which conventions does this feature share with MG-980? → A: All of MG-980's clarifications 1-7 apply unchanged (one
  CTest name with the residual as a subprocess step; `r6_eNN: OK` kept plus the declared FAIL expression; fixture folders
  and `MANIFEST.json`; `@HOLDOUT@`; union of baseline and fresh scan; overridable sets become `--test-overrides` files;
  stats fallback patches unneeded). They are restated in FR-001..FR-012 so this spec stands alone.
- Q: E26's judgement (`judge`, `control_check`, `plant_control`, `release_problems`) runs only in registered mode in the
  MG-948 contract, but tests never use registered mode. How is it tested? → A: Never in registered mode. The converted
  test feeds planted arm run folders and bundles (class P, the lead ruling "E26 planted only") to a test-mode surface the
  E26 command offers for the comparison (an `entry step` or `--mode dry` with planted arms). If MG-948 offers no
  test-mode surface, the 14 internal-call sites stay in `residual_e26.py` against the retained functions until a surface
  exists, and the gap is reported to the lead as a contract follow-up (a new Round 7 ID, never a reopen). Registered mode
  is not used in any case.
- Q: E15 also patches the runner module (`RX.subprocess.run`, `RX.bound_rows`, `RX.poll_process`,
  `RX.POLLER_START_TRIES`, `RX.POLLER_RETRY_WAIT_S`) for the C16 poller retry checks. Are those residual sites? → A: Yes:
  they are internal-access sites of the runner, an alias the baseline scan does not catch, so they join the residual list
  (the list may grow). They stay in `residual_e15.py` against the retained runner surface while it exists; when the OA
  group's C++ runner owns the poller, its own C++ tests carry the C16 checks and the map row names them. The C16 rule
  (every retry finishes before the CLI starts; attempt count in the log) keeps its exact assertion either way.
- Q: E15 runs real loopback sockets and PowerShell sweeps for the poller (Windows-only, about 950-1085 s). Does the
  conversion change that? → A: No. That part is the runner's black-box behaviour (T4: subprocess, unchanged), its
  timeout 3600 s and PROCESSORS 2 stay, and only the analysis part becomes fixture-fed. Run-varying fields are timing
  fields only (lead ruling); endpoint and canary counts, `payload_categories` and the C22 counters compare exactly.
- Q: E10's ruling says D only, while the section 2 row allows D and I. Which binds? → A: D only (the lead ruling is the
  narrower one): every E10 fixture is captured on D inputs or planted on them; no R6-004 intermediate is used.
- Q: E14 has existing fixtures `tests/r6/e14/fixtures/provider-send-mock-*.json`. → A: They stay byte-unchanged (6.2
  item 6) and join the regeneration registry as real-shaped mock captures.
- Q: E10 calls the shared helper `EP.raw_table_checks` (5 checks, C13). How are they counted? → A: In E10's map (28
  sites = 23 own + 5 helper); the helper's E39 raw-table checks convert with E10 (raw.json `mg.multiverse.raw/1` read
  from the E10 run folder), not with E39.
- Q: How many planted cases must each mutation run cover and what run-time bound applies? → A: As MG-980: every old
  planted case (`planted: <n>` in the map header) plus one inverted condition per assertion group; the unchanged CTest
  timeouts are the bound, the fixture-fed run time is reported only (expected under 60 s per entry; E15's runner part is
  not fixture-fed and keeps its time).
- Q: E26's old test builds each arm's bundle at test time with the Python `evidence.bundle()`. Where do the converted
  test's bundles come from? → A: The planted arm run folders (two entries with result, manifest and a .mid file, a
  summary and a run log, plus the planted change, extra file, host and start variants) are committed P fixtures; the
  bundles are built from them at test time with `mg_evidence bundle write` (MG-910, the successor of `evidence.bundle`),
  in the work folder. The bundle format is MG-910's own tested subject, not E26's; every expected value of the E26 checks
  (differing files, control detection) is hand-written, so no expected value round-trips through the bundle code (T1).
- Q: E60's old test shrinks the case set by patching `make_cases.__defaults__` and swapping `mod.CASES` to a temporary
  file, but the frozen `scripts/experiments/e60/cases.json` must stay untouched and PER_CLASS is not overridable. How
  does the converted test get the small case set? → A: As a planted P fixture: the small cases file (the old
  `make_cases(["main-01", "main-04"], 2)` output, pinned by sha256) sits at the cases path of a planted root passed with
  `--root`, with SONG_IDS overridden in test mode; the registered file is never written. The frozen-equality check
  (`step cases` gives `{ok: true}` on the real cases.json, and the old not_estimable record on a planted differing copy)
  runs separately. The `make_cases.__defaults__` and `CASES` sites are `unneeded` rows naming the planted root.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each entry's analysis is tested from fixture files, not a fake studio (Priority: P1)

The five tests load `analysis.py` in process with a simulated studio (E26: planted bundles and internal calls). After
conversion a C++ test program feeds `mg_evidence entry analyze` / `entry step` recorded run folders (real-shaped D/S
captures pinned by sha256 and planted P folders); no studio process runs for the analysis checks.

**Why this priority**: the owner decision "Convert all 41, scheduled last"; the tests must keep checking the analysis
after MG-960..965 removes the Python.

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e14$"` passes with `r6_e14: OK
checks=<n>`, n not below 35.

**Acceptance Scenarios**:

1. **Given** the converted E14 test and its fixtures, **When** it runs, **Then** the 21 fault cells are judged against
   EXPECTED, the 10-repeat determinism check holds, a planted repeat that differs gives `contrary` naming the cell, and
   the resend rule (calls > 1 in a non-auto-resendable cell, timeout included) holds.
2. **Given** the E60 fixtures, **When** the test runs, **Then** every stale_disjoint and stale_conflict case refused with
   `ws.service.stale` gives rate 1.0 and support, and a planted committing stale case gives `contrary`; `step cases`
   confirms the frozen cases.json (the old `make_cases()` equality).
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

E26 has no studio call; its O10 group applies to its recorded pipeline steps (arms.json, control.json, bundle files),
with the same five refusals.

---

### User Story 3 - Assertions that need the module stay in a small residual file (Priority: P2)

**Independent Test**: `governance.r7_residual_python` reports these five entries as converted with no site in neither
place.

**Acceptance Scenarios**:

1. **Given** the baseline (e10 1, e60 7, e14 5, e15 4, e26 14 sites) and the fresh scan (including the `mod2`,
   `self.mod` and runner `RX` aliases), **When** the check runs, **Then** each site is in the residual file or an
   `unneeded` map row.
2. **Given** a planted residual that assigns a literal to a baseline constant, **When** the check runs, **Then** it is
   reported.

---

### User Story 4 - The registered behaviours of each entry keep their own tests (Priority: P1)

**Acceptance Scenarios**:

1. **E10 (D only)**: random-search arm budget equality holds on D fixtures; the C13 raw-table checks (identical result
   without the table, the frozen estimate within 1e-12 from E39's declaration, technical_failure rows and null values
   kept) hold on the E10 run folder.
2. **E60**: stale-base refusal (above) and `not_observed` for a workspace with fewer than two editable notes.
3. **E14**: the 21 cells, the 10-repeat determinism and the resend rule (above); a planted dropped `terminal_state` key
   gives exit 5 naming the key (condition 10).
4. **E15**: the C16 poller retry ordering (every retry finishes before the CLI starts; attempt count in the log); the C22
   items (request-sending mock command, `mg.mock_script` spec, mock consent and budget only in the mock state directory,
   `payload_categories` from the received payload with planted undeclared and missing category cases, the four emitted
   keys read without defaults); run-varying fields timing only.
5. **E26 (planted only)**: the list of differing content files per entry (path, kind, offset, pair, entry, stage, lineage)
   that feeds M-3, the positive control detected, and an impure control or an undetected control giving the old records.

### Edge Cases

- E10's dry run needs both `midigenesis` and `midigenesis_ws`; E14, E15 and E60 need `midigenesis_ws`. Without them the
  old skip line is printed word for word, and arguments naming `midigenesis_ws` are added only inside
  `if(TARGET midigenesis_ws)`. E26's runner run (`EntryRoot("E26")`) needs no studio binary and stays unconditional.
- E15's poller part is Windows-only and slow; it is not converted to fixtures (black-box runner behaviour, T4) and keeps
  its CTest timeout and PROCESSORS.
- E60's frozen `scripts/experiments/e60/cases.json` is a pinned file of the registration: the test reads it, never
  writes it; the old `mod.CASES` swap to a temporary file becomes a planted cases file in the work folder.
- A required studio key missing gives exit 5 naming key and file (condition 10); an optional key keeps the old default.
- A stale real-shaped fixture fails the MG-975 regeneration test naming the first differing JSON path.
- A residual internal call whose function leaves with `analysis.py` (MG-960..965) or the runner's Python (OA) targets a
  surviving surface or is listed "residual until removal" with its replacement C++ test carried by the removal feature.
- An I-class fixture is allowed only as listed in `no-peek-intermediates.json` (6.4a ruling 4); E10 uses none.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of `research.r6_e10`, `research.r6_e60`, `research.r6_e14`, `research.r6_e15` and `research.r6_e26`
  MUST become a C++ test program registered through `mg_r7_converted_test()` with its include and link allow-list (T1),
  feeding the entry's `mg_evidence entry analyze` / `entry step` recorded run folders; no studio process runs for the
  analysis checks. Expected values MUST come only from hand-written constants, sha256-pinned fixtures or the retained
  independent oracle (`scripts/experiments/stats.py`), never from the code under test.
- **FR-002**: The subject of each converted file MUST be named in its assertion-map header: the entry command, the runner
  (dry-run part and E15's poller part, as subprocesses) and the residual file.
- **FR-003**: Every old assertion site MUST map one to one to a new check (MG-966 map format; counting rule: every
  `expect(` call site, `assert` statement and `raise AssertionError` in the file, plus the checks of shared helpers it
  calls). Old counts on main: e10 28 (23 + 5 from `raw_table_checks`), e60 23, e14 35, e15 38, e26 21 (145). Never fewer;
  a dropped or merged assertion returns the group.
- **FR-004**: Non-planted fixtures MUST be real studio outputs on D or S inputs (E10: D only), pinned by sha256 in the
  entry's `MANIFEST.json` and registered in `tests/r6/r7/recorded-fixtures.json` with their regeneration command, fixed
  clock and seed (condition 9). The E14 mock fixtures stay byte-unchanged.
- **FR-005**: Every old planted callable MUST become a planted fixture (MG-975 variant mapping) or, for crash, timeout and
  start failure, the MG-975 stand-ins through the runner; the planted count per entry (`planted: <n>` in the map header)
  MUST be unchanged and each case MUST fail in old and new in the mutation run.
- **FR-006**: Each converted test MUST include the O10 planted refusals (unlisted, hash mismatch, other run id, missing,
  no listing: exit 7 with the `recorded.*` reason in MG-909 order) and a planted extra and reordered call.
- **FR-007**: Fixtures MUST come only from D, S and P inputs or listed I intermediates; never registered mode, the sealed
  holdout, its backup or the sealed briefs; committed fixtures that must name the holdout use `@HOLDOUT@`; the manifest
  records each file's class; the MG-975 no-peek scan MUST pass over these folders.
- **FR-008**: Assertions resting on a module attribute or an internal call (of `analysis.py` or of the runner module)
  MUST live in `tests/r6/eNN/residual_eNN.py` (MG-975 template, `python -I`, constants only through `entry describe`), run
  by the C++ test as a subprocess; every baseline site (e10 1, e60 7, e14 5, e15 4, e26 14) and every fresh-scan site
  (aliases `mod2`, `self.mod`, `RX` included) MUST be in the residual file or an `unneeded` map row.
- **FR-009**: A module-attribute set of a constant `entry describe` declares overridable (E10 SONG_IDS, SEEDS; E60
  SONG_IDS) MUST become a `--test-overrides` file used in test mode only; registered mode refuses it (exit 7).
- **FR-010**: Each converted test MUST keep its CTest name, label `research`, timeout (e10 900 s, e60 600 s, e14 300 s,
  e15 3600 s, e26 1800 s), PROCESSORS (e15 2), working directory, RUN_SERIAL (none), pass expression `r6_eNN: OK` and
  skip reasons word for word; the one declared addition is FAIL_REGULAR_EXPRESSION on the harness failure prefix.
- **FR-011**: Each converted test MUST print its OK line only after every check and the residual step held, and MUST carry
  planted failing cases proving it cannot pass silently.
- **FR-012**: The entry bindings MUST each have a check group with a planted failing case: E10 arm budget equality and
  the C13 raw-table checks (D only); E60 stale-base refusal and `not_observed`; E14 the 21 cells, 10-repeat determinism and
  resend rule; E15 C16 retry ordering and attempt count, the C22 items, timing-only run-varying fields; E26 the
  differing-content-file list, the positive control and its impure and undetected cases, planted inputs only.
- **FR-013**: Condition 10 MUST hold: a planted missing required key gives exit 5 naming key and file; an optional key
  keeps the old default with the contract's emitter citation.
- **FR-014**: Condition 5 (required matches) MUST hold for every converted check: the same outcome category, estimate
  sign, p, Holm input, units counted and not_estimable, not_run and technical_failure records as the old test on the same
  inputs, with result.json and run files byte-identical or within the Track B tolerance only where floating-point order
  differs; an old raise maps to a technical failure of the same unit class.
- **FR-015**: Each old Python harness MUST stay as the oracle until old and new give identical verdicts on the same
  inputs; it is deleted only in the same change that adds its replacement with the map, mutation log and property
  comparison.
- **FR-016**: Tests or test arguments that need `midigenesis_ws` (and E10's `midigenesis`) MUST be registered only inside
  `if(TARGET midigenesis_ws)`; the fixture-fed part depends only on `mg_evidence` and Python.
- **FR-017**: The experiment registration MUST stay byte-identical: `scripts/experiments/frozen.json`, every file it pins
  (including `scripts/experiments/e60/cases.json` and the analysis files) and the deviation-log registration rows
  (including the E15 C22 row). Bounded variants edit only planted copies in work folders.
- **FR-018**: No provider or paid call, no network connection beyond E15's planted loopback sockets, no product source
  change (src/, include/, tools/), and mg_core stays Qt-free.
- **FR-019**: E26 MUST NOT run registered mode in any test; its judgement is tested through a test-mode surface on planted
  inputs, or stays residual (clarification 2); its bundles are built at test time from committed planted run folders.
- **FR-020**: E60's small case set MUST come from a planted cases file at a planted root (`--root`), never from writing
  the registered `scripts/experiments/e60/cases.json`; the frozen-equality check runs on the real file.

### Key Entities

As MG-980: converted test program, recorded fixture folder, entry fixture manifest, override fixture, residual file,
assertion map, mutation log, property comparison (evidence under `specs/981-.../evidence/`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e10|research\.r6_e60|research\.r6_e14|research\.r6_e15|research\.r6_e26|governance\.r7_residual_python)$"`
  passes.
- **SC-002**: 100% of the 145 old assertion sites are mapped; none dropped or merged.
- **SC-003**: 100% of old planted cases fail in old and new in the mutation run, planted count per entry unchanged; zero
  verdict differences on the same inputs.
- **SC-004**: 5 of 5 entries carry the O10 refusal set and each case fails as expected.
- **SC-005**: Zero fixtures of class registered; zero committed files naming the holdout, its backup or the sealed briefs;
  zero bytes changed in frozen.json, its pinned files and the deviation-log registration rows; zero registered-mode runs.
- **SC-006**: `ctest -N` shows no name removed or added for these five entries; the property comparison shows no
  difference other than the declared FAIL expression.
- **SC-007**: The evidence reports the fixture-fed run time per entry (reported only).

## When implementable

Implement starts only when all of these are on main: M6 MG-946 (E10); M7 MG-947 (E60, E14; E60 also needs MG-922's lock
cases) and MG-948 (E15, E26; E15 also needs chore C22 and the C30 rule); HA MG-966..969; HB MG-970..973; HC MG-974 and
MG-975 (rows O2, O3 and O9 passing on the stand-ins). The E15 poller rows also wait for the OA runner (MG-950..952) where
the poller moves to C++. Specify..analyze are pipelined now (schedule rule 2).

## Estimate

2.50 h (plan of record), about 0.5 h per entry for five entries; under the 3 h split rule, no split. If implement shows E15
alone above 1.5 h (C16/C22 residual work), E15 moves to a follow-up Round 7 ID (cycle-time rule 7) and the other four
land first.

## Assumptions

- The migrated commands follow the MG-946/947/948 contracts; a missing override or test-mode surface keeps the site
  residual (FR-008, FR-019).
- The MG-975 kit and MG-980's conventions are on the branch when implement starts (MG-980 lands first in the group).
- The five old files' line count on the worktree base is 1,240 (plan: 1,125 at caac7aaba; E15 grew with chores C8, C16,
  C22).
