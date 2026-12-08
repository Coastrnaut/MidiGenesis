# Feature Specification: Convert the in-process entry tests e63, e57, e52, e31, e03 and e64 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-976-979-entry-tests-1` (group HD; spec directory `specs/977-mg-977-convert-entry-tests-e63-e57-e52-e31-e03-e64`)

**Created**: 2026-12-07

**Status**: Draft (doc-only pipelined pre-spec; implement waits for the predecessors named under "When implementable")

**Input**: User description: "MG-977 (Round 7 group HD): convert the in-process entry tests e63, e57, e52, e31, e03 and e64 to
fixture-fed CTest tests (round7-plan.md MG-977). Predecessors MG-936, MG-937, MG-938 (M2, M3), MG-967..MG-975 (HA, HB, HC)."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md` (group row HD, the MG-977 entry, items (g) and (h)).
Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 1 conditions 5, 9 and 10, section 5 row O10,
section 5.5 and section 6 (T1, T2, T3, 6.4 conditions 1-3). Residual baseline: `docs/lab/round7/residual-python-baseline.md`.
Shared base used and not redefined: MG-966 (helpers, `mg_r7_converted_test()`, assertion-map format, mutation driver),
MG-975 (planted-fixture kit, residual template, fixture registry `tests/r6/r7/recorded-fixtures.json`,
`governance.r7_residual_python`, stand-ins). Group conventions are the same as MG-976
(`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43`); each is restated here as a requirement of this
feature. Entry commands: MG-936 (E63, E57), MG-937 (E52, E31), MG-938 (E03, E64).

## Divergence note (lead decision 2026-12-08, reversible)

MG-970 (bundle, clean-room, self-check and reproduce harnesses) is not passed yet. Its shared helpers (`mg_test_harness`,
`hb_test_support`) are on main, so this feature is implemented on them now; if a task needs something only MG-970 adds,
that task is parked with a note. Implementation choices recorded here:

- Planted run folders (steps.json, recorded/index.jsonl, recorded/call-NNNN.json and the run files a studio call wrote)
  are built at test time by the product-free header `tests/harness/entry_run.h`, the C++ form of the MG-975 kit.
- Registered constants are checked from the C++ test through `mg_evidence entry describe` (the single source, B1), so a
  residual Python file is written only for a site that cannot be expressed that way; every other baseline site is an
  `unneeded` row of the assertion map naming its mechanism.
- An old test file that a `research.r7_equiv_eNN` harness imports (its Sim class) is unregistered from its CTest name but
  kept on disk until those equivalence harnesses retire; the CTest name runs only the converted program.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (conservative where a no-peek or registration rule
is involved).

- Q: Where do the six real-binary dry runs go, and does the added failure pattern break T2? → A: Into
  `research.r6_eNN_dry_run` CTests under `if(TARGET midigenesis_ws)` (runner subprocess, T4; skip reason keyed in
  `tests/honesty-reasons.json`); the FAIL_REGULAR_EXPRESSION is a declared addition (FR-016); the PASS pattern and the old
  names are unchanged, as in MG-976.
- Q: How is the old raise record compared with the new one? → A: Outcome, unit class and technical-failure attempt must
  match; only the type name in `analysis_error:<Type>` differs, declared per entry in the equivalence report (FR-007).
- Q: What does the converted E31 test assert for "arms B and C identical give not_estimable", which no old assertion
  covers? → A: It copies the old B-C assertions exactly and adds one new check of the record the merged MG-937 contract
  defines for B = C; if that contract defines no not_estimable record, the check asserts the contract as merged and the gap
  is reported to research through the lead, never filled with invented behaviour.
- Q: How is E52's support path reached without overriding the non-overridable BAR_P0? → A: With a planted key-batch fixture
  whose accuracy clears the registered BAR_P0; residual_e52.py keeps only a describe check of BAR_P0.
- Q: Which inputs feed E31's briefs and E03's grid in the fixture-fed tests, given that the old tests read the R6-004 songs?
  → A: D inputs (tests/fixtures/album/*.mgl and tests/fixtures/mgl/genres/*.mgl) for every real-shaped fixture; the
  R6-004 songs appear only as I intermediates (note hashes, plan-set records) and in the dry-run tests, which run the real
  entry on a planted root as today.

### Session 2026-12-08

Autonomous implement-time clarifications (recommended reversible lead defaults, no question to the owner).

- Q: How does a planted Sim case of the old test become a fixture-fed run folder? → A: The C++ test builds, at test time
  with `tests/harness/entry_run.h`, the run folder the current step list would record for that Sim case (steps.json,
  recorded/index.jsonl, recorded/call-NNNN.json with the Sim's envelope bytes and exits in step-list call order, and the
  run files the studio call would have written), then runs `mg_evidence entry analyze --mode dry` (with
  `--test-overrides` for the overridable constants the old test set) and checks the old test's expected values.
- Q: What expected value applies where the old test set a constant the C++ command does not let a test override (for
  example E59 HEADLINE)? → A: The planted input is shaped to the registered value instead (E59: the planted metric ids
  are the registered headline ids, the third headline id absent from the report as `absent.metric` was), and the
  assertion map row is kind `adapted` naming that mechanism; the registered values themselves are checked through
  `entry describe` against hand-written constants.
- Q: What happens to old checks that verified step-list behaviour (call order, keep_song, argv, `--input` scoring,
  controls before scores) rather than the analysis? → A: They are not analysis assertions; each becomes an `unneeded`
  row naming its replacement (the call-log comparison of `research.r7_equiv_eNN`, the bounded dry run, or the studio
  command's own C++ test). Where the dry run keeps the check, the dry-run test asserts it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each entry is tested against its C++ analysis with recorded files, not a fake studio (Priority: P1)

Each of the six tests today loads `scripts/experiments/eNN/analysis.py` in process with a fake studio class and planted
Python callables. After the conversion each builds run folders from pinned fixture files, runs `mg_evidence entry analyze`
(and the entry's `entry step` commands: E57 `random-plans`, E52 `passages`, E31 `briefs`, E64 `perturbations` and
`writer`) as subprocesses, and checks result, records and exit code. No studio process runs in the fixture-fed part.

**Why this priority**: the owner's "Convert all 41, scheduled last"; the old harness cannot stay once the Python analysis
is removed (MG-965).

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e(63|57|52|31|03|64)$"` prints each OK line.

**Acceptance Scenarios**:

1. **Given** the pinned real-shaped fixtures and a run folder with a same-run manifest, **When** analyze runs, **Then** the
   result fields the old test asserted have the same values (constants copied exactly, 1e-9 where the old test used it)
   and the test prints `r6_eNN: OK checks=<n>`.
2. **Given** each old planted case as a planted fixture file, **When** the test runs, **Then** each gives the old record,
   and the planted-case count equals the old count.
3. **Given** E64's per-song step chain and E57's random-plan attempt loop, **When** the test runs, **Then** each step is fed
   only the files recorded up to that step, in the order the Python step list uses (row O10).

---

### User Story 2 - The analysis refuses files it was not given (Priority: P1)

**Why this priority**: fixture-fed testing is only sound if the analysis cannot read files gathered elsewhere (O10, 5.5).

**Independent Test**: the O10 block of each converted test logs five refusals and one call-log difference.

**Acceptance Scenarios**:

1. **Given** planted run folders with an unlisted file, a hash mismatch, a file from another run id, a missing file and no
   recorded listing, **When** analyze runs, **Then** it exits 7 with `recorded.unlisted`, `recorded.hash_mismatch`,
   `recorded.other_run`, `recorded.missing` and `recorded.no_manifest`, writes the technical-failure attempt line and no
   result.json.
2. **Given** a planted call log with one extra and one reordered call, **When** the recording check runs, **Then** the
   difference is reported and the case fails in old and new.

---

### User Story 3 - Registered behaviour keeps its exact assertions (Priority: P1)

T3 for E63 (29), E52 (38), E31 (35) and E03 (41).

**Why this priority**: these guard frozen entries and rulings.

**Independent Test**: the assertion maps list every T3 assertion as kind `exact`; the mutation run shows each failing
under its inverted condition in old and new.

**Acceptance Scenarios**:

1. **Given** the E63 map, **When** reviewed, **Then** "the 30 sealed briefs never read" (old lines 171-174: not_estimable,
   reason contains `holdout not verified`, no studio call; and the sealed text never in outputs, 153 and 239-240) is
   `exact`, on the synthetic stand-in only.
2. **Given** the E52 map, **When** reviewed, **Then** "the `as` arm not run" (old 120-123: refused
   `{"notes_only_as": "key.unknown_option"}`, exactly one call containing `as`, coverage `refused: key.unknown_option`) is
   `exact`.
3. **Given** the E31 map, **When** reviewed, **Then** the B-C assertions (old 142-144 and 149: `b_c_by_construction` True,
   the B-C secondary reported with its raw p) are `exact`; the plan wording "arms B and C identical give not_estimable"
   has no old assertion and is added as a new exact check of the record the merged E31 contract gives for B = C.
4. **Given** the E03 map, **When** reviewed, **Then** the ENERGY assertions (old 134, 140, 154-156, 193-195, 211-213) are
   `exact` and run on non-R6-004 fixtures (D inputs), the R6-004 songs appearing only as I intermediates.

---

### User Story 4 - Internal-access assertions move to residual Python only where needed (Priority: P2)

**Why this priority**: 6.4 condition 3.

**Independent Test**: `governance.r7_residual_python` reports the six entries converted with zero sites in neither place.

**Acceptance Scenarios**:

1. **Given** the baseline and extra sites of the annex, **When** the check runs, **Then** each is in a residual file or in
   an `unneeded` row naming its mechanism.
2. **Given** a residual file assigning a literal to a registered constant, **When** the check runs, **Then** it fails.

---

### User Story 5 - The converted tests keep their names, properties and verdicts (Priority: P1)

**Why this priority**: gates, CI shards and governance select these names.

**Independent Test**: props-compare reports no removed name and no undeclared difference; the mutation run is OK.

**Acceptance Scenarios**:

1. **Given** property snapshots before and after, **When** compared, **Then** only the FR-016 differences appear.
2. **Given** the mutation run, **When** each planted case and one inverted condition per assertion group run on old and new,
   **Then** both fail on every mutation and both pass on the baseline.

### Edge Cases

- Every one of the six old tests has a real-binary dry run: each becomes `research.r6_eNN_dry_run`, registered only
  `if(TARGET midigenesis_ws)`, calling the runner as a subprocess (T4) with the old dry-run assertions; E52's three
  dry-run phases (no validated methods, real validated file, planted validated file) stay in one dry-run test.
- E31's `album links` command does not exist on main (no emitter): its keys `rate_over_chance` and `contour_over_chance`
  can only be planted (class P, labelled "emitter absent" in the fixture manifest); the blocker path (no links command,
  not_estimable) is the real-shaped case.
- E52's fixtures-generate output: the M2 data model lists `files[].name, group, sha256`, the emitter writes `files` as a
  count and `groups{name: {files, sha256}}` (src/cli/studio_theory_fixtures.cpp:183, 196-197); the converted test asserts
  the merged contract and the difference is reported to the lead.
- Holdout path text appears in the old E03 test (an assertion string) and the old E52 docstring: the converted files never
  contain it; the E03 check that the analysis source does not name the holdout builds the text at run time from the
  `@HOLDOUT@` token.
- E63 and E57 read the committed prompt files and sidecars (tuning, holdout prompt list without brief text): E63 uses the
  synthetic stand-in for the sealed briefs only (`tests/r6/holdout` stand-in), never `out/r6-holdout` or its backup.
- Constants the old tests set but the registered run never lets a test override (E52 BAR_P0; E31 TRACKS, kept at 6)
  are never overridden: a behaviour-changing set is replaced by a planted input (E52 BAR_P0 support fixture), and the
  constant itself is checked only by a residual `entry describe` check (residual_e52.py); a set that only shortens the
  run would use the registered value (`unneeded: speed only, registered value used`); none of the six needs that row.
- Keys always written whose old default therefore never applies on real output are still listed (condition 10) and their
  defaults kept only where the emitter can omit them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six tests MUST become a fixture-fed test that runs the entry's C++ commands
  (`mg_evidence entry analyze --entry ENN --run DIR [--root DIR] [--test-overrides FILE]` and the `entry step` commands
  of US1) on run folders built from committed fixtures, with no studio process in the fixture-fed part.
- **FR-002**: Fixture-fed MUST mean: every recorded file fed is hashed and listed in the run folder's manifest (path,
  sha256, argv, exit code, run id) by the MG-975 kit, and every committed fixture is listed in
  `tests/r6/eNN/fixtures/manifest.json` (path, sha256, class D/S/P/I, origin). The analysis MUST refuse unlisted files and
  hash mismatches; each converted test MUST plant the five O10 refusal cases and one extra and one reordered call.
- **FR-003**: Non-planted fixtures MUST be real studio outputs on D inputs (tests/fixtures/mgl/, tests/fixtures/album/) or
  S inputs, or I intermediates (note hashes, per-unit metric tables, parse and compile records; never an outcome), appended
  to `tests/r6/r7/recorded-fixtures.json` with their regeneration command; at least one real-shaped fixture per studio call
  kind an entry reads (condition 9), except E31 `album links` (no emitter, Edge Cases).
- **FR-004**: Fixtures MUST come only from D, S and P inputs or I intermediates; never registered mode, `out/r6-holdout`,
  its backup or the sealed briefs. No committed fixture or test source contains the holdout path text; a test that needs
  it builds it at run time from the `@HOLDOUT@` token.
- **FR-005**: Every planted callable MUST be re-expressed as a planted fixture through the MG-975 mapping; planted-case
  counts per entry MUST equal the old counts (annex).
- **FR-006 (condition 10)**: The annex lists, per entry, every studio key read with its class from the emitter (src
  file:line). Required: a planted fixture without the key gives exit 5 (`entry.validation.missing_key`) naming key and
  recorded file, as a technical-failure record. Optional: the old default is kept exactly and a planted fixture without
  the key gives the old result. Every old silent default in the annex appears in the equivalence report as required
  (declared difference, planted inputs only) or optional (kept, with citation). Citations marked "HD" are re-verified at
  the merge-base before implement; corrections go to an amendment file, never into this spec after its gate.
- **FR-007 (condition 5)**: The annex maps each old raise site to its record. Old: `not_run analysis_error:<Type>`, exit 7
  (run_experiment.py:1503-1507). New: exit 5 (missing key or key type) or 7 (refusal), the runner's technical-failure
  attempt and the same `not_run` unit class; the type name in the reason is the only declared difference. One planted
  raise case per entry.
- **FR-008 (OK-line rule)**: Each converted test prints `r6_eNN: OK checks=<n>` only on a full pass and `FAIL <id>:
  <message>` per failed check; the CTest entry keeps PASS_REGULAR_EXPRESSION and adds FAIL_REGULAR_EXPRESSION
  `FAIL [A-Za-z0-9_.-]+:`; planted failing cases show the OK line suppressed in the mutation run.
- **FR-009 (T1)**: Registered with `mg_r7_converted_test()`; links only `mg_test_harness`, includes only tests/harness
  headers, runs `mg_evidence` as a subprocess; never includes or links the entry's C++ analysis or the statistics module.
  Expected values are hand-written constants or sha256-pinned fixtures.
- **FR-010 (T2)**: Same CTest names (`research.r6_e63`, `research.r6_e57`, `research.r6_e52`, `research.r6_e31`,
  `research.r6_e03`, `research.r6_e64`), LABELS research, TIMEOUT (E63 900, E57 900, E52 600, E31 900, E03 1200, E64 300),
  E03 PROCESSORS 2, no RUN_SERIAL, working directory and pass pattern; a one-to-one assertion map per old file in this
  feature's `evidence/` before deletion, never fewer assertions than the old count on main.
- **FR-011 (T3)**: The assertions of US3 are kind `exact`; one that cannot be copied exactly stays in a residual file.
- **FR-012 (residual)**: An entry with a residual site has `tests/r6/eNN/residual_eNN.py` from the MG-975 template, run as
  `python -I` subprocess whose OK line the test requires, reading constants only through `mg_evidence entry describe`.
  Every baseline and extra site of the annex is in the residual file or in an `unneeded` row naming the mechanism (override
  file, planted input, the moved logic's own C++ test, or "speed only, registered value used").
- **FR-013**: The old tests stay as the oracle until old and new verdicts are identical on the same inputs (mutation run);
  each old file is deleted only in the change that adds the replacement with the proof. An old file that a `research.r7_equiv_eNN` harness imports
  (its Sim class) is instead unregistered from its CTest name in that change and kept on disk until that harness
  retires (divergence note); it is never run as the CTest of that name again.
- **FR-014 (registration freeze)**: No change to `scripts/experiments/frozen.json`, the files it pins,
  `scripts/experiments/multiplicity_registry.json`, the prompt files and sidecars E63 and E57 read
  (`scripts/experiments/prompt_attributes.json`, `scripts/experiments/holdout_attributes.json`, the protocol prompt files
  `docs/lab/engineering/protocol/prompts/tuning.json` and `docs/lab/engineering/protocol/prompts/holdout.json`),
  `tests/fixtures/r6/manifest.json`, or the deviation-log registration rows of `docs/lab/paper/v2/deviation-log.md`;
  `freeze --check` prints OK before and after.
- **FR-015 (Qt guard)**: Test parts that need midigenesis_ws are registered only inside `if(TARGET midigenesis_ws)`: the
  dry runs become `research.r6_eNN_dry_run` (runner subprocess, T4, old dry-run assertions). The fixture-fed tests need no
  Qt target.
- **FR-016 (declared property changes)**: Only: the added FAIL_REGULAR_EXPRESSION, the six new `_dry_run` names (added,
  never replacing) and the command change; listed in the props-compare allowed file.
- **FR-017 (O10 loops)**: E64 per-song steps and E57 random-plan attempts are fed per step; E52, E31 and E63 call analyze
  once after their steps, as the step lists do.
- **FR-018**: Inputs D, S and P only; no provider or paid call, no network connection, no registered-mode run; mg_core
  stays Qt-free; no change under src/, include/ or tools/.
- **FR-019 (estimates)**: 2.75 h in total (E52 0.70 h, E03 0.55 h, E63 0.45 h, E64 0.40 h, E31 0.35 h, E57 0.30 h); a part
  found to push the feature over 3 h is split by rule 7 (E52 first, into MG-977b).

### Entry annex (conditions 10 and 5, residual sites, T3, planted cases)

Sources: old tests and analyses on main 112ee8c67; M2 and M3 contracts. "HD" = located by HD on main, re-verified at
implement (FR-006). No analysis.py of the six has an explicit `raise`, `sys.exit` or `assert`.

#### E63 (261 lines, 29 sites; TIMEOUT 900)

| Key (condition 10) | Class | Emitter | Old silent default (analysis.py) |
|---|---|---|---|
| envelope `result` | required on success | src/cli/studio_core.cpp:477 (HD) | 184 `or {}` |
| envelope `error.code` | optional (error path) | studio_core.cpp:472-474 (HD) | - |
| adherence `realised_key.key` | required | src/analysis/brief_adherence.cpp:738 (HD) | via E57 realised (E57 61) None |
| adherence `score_vs_plan`, `.tempo.actual`, `.metre.actual` | required | brief_adherence.cpp:816, 705/707, 711/714 via :380 (HD) | via E57 56-62 |
| lab arm `manifest.grammar` | required | src/evolution/lab_commands.cpp:239 (HD) | 185 None |
| lab arm `defaulted` | required | lab_commands.cpp:215 (HD) | 185 `[]` |

Non-studio defaults kept: 271 E57 result read -> recorded None (e57_check not_estimable); 135 `HoldoutExit` -> not_estimable
`holdout not verified: ...` with no call. Condition 5: no implicit raise on studio output beyond the key reads above;
planted raise case: an adherence fixture without `score_vs_plan` gives exit 5. Residual: RESAMPLES (36) -> unneeded:
override file (MAX_PROMPTS, SEEDS, RESAMPLES, E57_CHECK overridable); no residual file. Planted cases: 8 (support,
contrary, null, sealed with no unseal record, round1 grammar, crash P001 with refusal P031, E57 recorded of_record, E57
dry variant). Pins: sealed briefs never read; attribute rule and version as in prompt_attributes.json (sha256 pin added as
a new exact check).

#### E57 (261 lines, 26 sites; TIMEOUT 900; random-plan loop)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| adherence keys | as E63 | as E63 (HD) | 53-62 (tempo None on TypeError/ValueError) |
| lab arm `constraint_set`, `.key`, `.genre` | required (values may be null) | lab_commands.cpp:214, 52, 50 (HD) | 228 `{}`; 229 None; 240 "" |
| lab arm `manifest.grammar` | required | lab_commands.cpp:239 (HD) | 230 None |
| snapshot, reproduce | exit code and file only | studio_core.cpp:469 (HD) | 87 "refused" when no file |

Condition 5: 59 tempo parse (caught, default kept); planted raise case: a lab arm fixture without `constraint_set` gives
exit 5. Residual: derangement (188, 189) -> unneeded: moved to the C++ Sattolo derangement (M2 research R2), covered by its
C++ test and by derangement.json in the result; RANDOM_PLANS (dry-run edit) -> override file. No residual file. Planted
cases: 4 (default synthetic corpus, hint_key P004, crash A2/P010/2026, sources absent). Pins: the seed-2026 primary and
seed-7 description (old 186-187, 203-207, 214-216, 226-227).

#### E52 (254 lines, 38 sites; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id` | required | src/cli/studio_catalog.cpp:172, 95 (HD) | 199 `[]`, None |
| theory key `key` (null when undefined), `tied`, `tied_keys`, key `mode`, `tonic` | required | src/cli/studio_theory.cpp:458; src/analysis/key_estimate.cpp:161, 179, 182, 41-42 (HD) | 85 `{}`; 86 None; 87 `[]`; 80 `tonic_pc` fallback |
| `error.code` | optional (error path) | studio_core.cpp:472 (HD) | 229 None |
| key batch rows `id`, `exit`, `key`, `tied`, `tied_keys`, `error` | required (new call) | studio_theory.cpp:375, 377, 383/407, 384/408, 385/409, 386/411 (HD) | none |
| fixtures generate `groups.<g>.sha256`, `files` (count) | required (new call) | src/cli/studio_theory_fixtures.cpp:183, 196-197 (HD) | none |
| envelope `ok` | required | studio_core.cpp:469 (HD) | 234 falsy -> excluded |

Non-studio: 242 `ref.InputError` -> coverage `PID|reference refused: msg` (kept through steps.json `{refused}`).
Condition 5: 80 `k["mode"]` KeyError; planted raise case: a key fixture without `mode` gives exit 5. Residual:
upper_tail (92), mde_binomial (94), kappa (188, 190), relation (192, 193), correct (194, 195) -> unneeded: moved to the E52
C++ analysis (M2 R4, R5, FR-005), covered by its C++ tests and the result fields; materialise (175) -> unneeded:
`entry step --step passages`; scored_result (182) -> unneeded: analyze reading `context.problem`; FOLLOW_BAR (99), SPLIT
(172, 186), PRIMARY_BARS and RESAMPLES (99, extra) -> override file; BAR_P0 (134, 136) not overridable -> unneeded: a
planted key-batch fixture whose accuracy clears the registered BAR_P0 bar gives the support path, and residual_e52.py
keeps a describe check of BAR_P0; `V.plan_split` monkeypatch (174, extra) -> unneeded: planted fixtures-generate output for
the group-hash match and mismatch; `mod.stats.wilson` (96, 114, extra) -> unneeded: result fields. Planted cases: 8
(perfect, BAR_P0 support, shipped_follows, notes_follows, miss=12, commands=False, FR-002 match, FR-002 mismatch). T3: the
`as` arm not run (US3). The old docstring's holdout path text is not carried over.

#### E31 (222 lines, 36 sites on main incl. raw-table checks, 35 at caac7aaba; TIMEOUT 900)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| auto album `outcome`, `track_branches`, `checks[].items`, `log_run`, `evaluations` | required | src/cli/studio_auto.cpp:659; src/composer/autonomous_album.cpp:148, 155, 157/483, 166, 167 (HD) | 126 `{}`; 128 "None"; 134 `[]`; 135 None |
| auto log `records[].step.kind` | required | studio_auto.cpp:502; src/orchestration/autonomy_log.cpp:39; autonomy_loop.cpp:360 (HD) | 130-132 |
| `step.evaluation` | optional (non-null only) | autonomy_loop.cpp:363 (HD) | 133 pct kept |
| `evaluation.sequence_percentile` | required in album_check records, value may be null | autonomous_album.cpp:480 (HD) | 133 |
| album arc `arc.percentile` | required key, null with 0 orders | src/composer/album_metrics.cpp:528; src/cli/studio_album_arc.cpp:53 (HD) | 162 None |
| album relations `pairs[].key/.tempo/.outcome` | required | src/cli/studio_album_relations.cpp:83; src/analysis/album_relations.cpp:416, 399/413, 100 (HD) | 164-166 |
| album duplicates `report.pairs[].verdict` | required | src/cli/studio_album_duplicates.cpp:55; src/analysis/album_duplicates.cpp:401, 361 (HD) | 168-169 |
| album links `rate_over_chance`, `contour_over_chance` | no emitter on main (command absent) | - | 179-181 None (kept; blocker path) |

Condition 5: 125 `env["result"]`, 130/180 on exit 0 without envelope; planted raise case: an auto album fixture without
`outcome` gives exit 5. Residual: album_briefs (125) -> unneeded: `entry step --step briefs` output asserted; ALBUMS,
SEEDS_USED (dry-run bounds) -> override file; TRACKS stays at 6. No residual file. Planted cases: 6 (A_better, tie,
A_worse, no_auto, no_links, crash album-05|12|B with the raw-table checks). T3: B-C (US3).

#### E03 (268 lines, 41 sites; TIMEOUT 1200, PROCESSORS 2)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id` | required | studio_catalog.cpp:172, 95 (HD) | 134-135 |
| plan set `probe_track` (null when none), `sha256` | required (new call) | src/cli/studio_music_inputs.cpp:344, 356 (HD) | none |
| smf dump `ppq`, `tracks[].name`, `notes`, `input.sha256` | required (`--notes` declared) | src/midi/smf_doc.cpp:368, 378, 372; studio_music_inputs.cpp:112, 111/59 (HD) | none |
| export | exit code and file only | - | 151 excluded; 157 `no_output` |

Condition 5: smf read on malformed MIDI (old ValueError); planted raise case: a smf dump fixture without `notes` gives
exit 5. Residual: edit_plan (138-154) -> unneeded: moved to `studio plan set` (MG-918), covered by its C++ tests and the
recorded plan-set fixtures; measure (157, 159) and tension_index (160) -> unneeded: analyze result fields from smf dump
fixtures; SONGS (192) -> override file (SONGS, SEEDS, PARAMS, CROSS overridable). No residual file. Planted cases: 8 (k=8
base, flat energy, reverse swing, dead density, crash velocity|main-05-0.5|20261204, refusal cross|main-02-t1-e0|20261203,
export=False, fallback). T3: ENERGY on non-R6-004 fixtures (US3).

#### E64 (282 lines, 34 sites; TIMEOUT 300; per-song steps)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| analyze `report.metrics[].id/.value/.unknown` | required | src/analysis/registry_report.cpp:44, 47, 51, 55; src/cli/studio_album_export.cpp:389 (47 and 51 cited by M3; rest HD) | 90 direct index; `value` None |
| catalog | required | studio_catalog.cpp:172 (HD) | 55 |
| cards `cards`, `id`, `definition.formula/.scope/.unknown_when` | required | src/cli/studio_metric_cards.cpp:103; src/analysis/metric_cards.cpp:210, 222, 216, 218, 220 (HD) | 62-69 (None -> "unknown only"; "" per field; skipped) |
| export `files[].name` | required | studio_album_export.cpp:245, 123 (HD) | 98 direct index |
| smf dump `notes` | required | studio_music_inputs.cpp:112 (HD) | none |
| lab perturb `status`, `moved` | required | studio_music_inputs.cpp:471, 470 (HD) | none |

Condition 5: 90 `res["report"]["metrics"]`, 98 `res["files"][0]["name"]`; planted raise case: an export fixture without
`files` gives exit 5. Residual: rebuild (186) -> unneeded: `studio smf write` (MG-917/919), covered by its C++ tests and the
writer step; SONGS (188) and the KINDS expected-list mutations (189-191, extra) -> override file (SONGS, KINDS). No residual
file. Planted cases: 8 (default, null_move, null_unknown, cards without mean_pitch, cards absent, writer_move, crash
main-01/displace-2, catalog=False). Pin: card_inputs format-loss rule fixed before the arms (old 213-218, 247-256).

### Key Entities

- **Fixture manifest**, **planted run folder**, **assertion map**, **residual file**, **mutation log**: as defined in
  MG-976 data-model.md and used unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e63|research\.r6_e57|research\.r6_e52|research\.r6_e31|research\.r6_e03|research\.r6_e64|governance\.r7_residual_python)$"` passes.
- **SC-002**: 100% of old assertion sites mapped one to one (E63 29, E57 26, E52 38, E31 36, E03 41, E64 34 on main; never
  fewer than the T3 counts 29, 38, 35, 41); every T3 assertion kind `exact`.
- **SC-003**: 42 of 42 old planted cases exist as planted fixtures; the mutation run shows zero disagreements.
- **SC-004**: 6 of 6 entries show the five O10 refusals, the extra/reordered call case, one missing-required-key case and
  one planted raise case.
- **SC-005**: Zero baseline or extra sites in neither a residual file nor an `unneeded` row.
- **SC-006**: Zero committed fixtures from registered mode, the holdout, its backup or the sealed briefs; zero committed
  files with the holdout path text; the FR-014 files byte-identical.
- **SC-007**: Zero removed CTest names; zero property differences outside FR-016.

## Assumptions

- **When implementable**: after MG-936 and MG-937 (M2) and MG-938 (M3, parked until M1 and C29 land) are merged with their
  entry commands and equivalence reports; after HA (MG-966..969), HB (MG-970..973) and HC (MG-974..975); after M1
  (MG-930..934) because M2/M3 build on the shared entry command. Specify..analyze now; implement waits.
- E63's sealed-brief guard is tested only on the synthetic stand-in; the converted test never resolves any path under the
  real holdout folder.
- The old side of the mutation run is the old test on the analysis exported at the last revision before the entry's
  migration merged (`mg_evidence equiv export --old-rev`).
