# Feature Specification: Convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-976-979-entry-tests-1` (group HD; spec directory `specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43`)

**Created**: 2026-12-07

**Status**: Draft (doc-only pipelined pre-spec; implement waits for the predecessors named under "When implementable")

**Input**: User description: "MG-976 (Round 7 group HD): convert the in-process entry tests e02, e06, e17, e29, e59 and e43 to
fixture-fed CTest tests (round7-plan.md MG-976, items (g) and (h); equivalence-checklist.md section 5 row O10, section 5.5
and section 6). Predecessors MG-930..MG-935 (M1, M2) and MG-967..MG-975 (HA, HB, HC)."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md` (group row HD, the MG-976 entry, items (g) and (h)).
Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 1 conditions 5, 9 and 10, section 5 row O10,
section 5.5 and section 6 (T1, T2, T3, 6.4 conditions 1-3, 6.4a, D2 ruling in 6.1). Residual baseline:
`docs/lab/round7/residual-python-baseline.md`. Shared base used here and not redefined: MG-966 (helpers, registration
allow-lists, assertion-map format, mutation driver), MG-975 (planted-fixture kit, residual template, fixture registry
`tests/r6/r7/recorded-fixtures.json`, `governance.r7_residual_python`, runner failure stand-ins). Entry commands: the
migration features MG-930 (E02), MG-931 (E06), MG-932 (E17), MG-933 (E29), MG-934 (E59), MG-935 (E43) and their
contracts `mg_evidence entry describe|step|analyze`.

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

Autonomous run: each answer is the recommended reversible lead default (the conservative one where a no-peek or
registration rule is involved), recorded here and in the commit.

- Q: Where do the real-binary dry runs of the old tests go, given that the core gate build has no midigenesis_ws? → A: Into
  separate CTests `research.r6_eNN_dry_run` (E29 keeps its existing one) registered only `if(TARGET midigenesis_ws)`; they
  call the runner as a subprocess (T4). The fixture-fed `research.r6_eNN` keeps the old name and runs in every build. The
  old in-test skip text becomes the registration guard, recorded in `tests/honesty-reasons.json` under the dry-run name.
- Q: Does adding FAIL_REGULAR_EXPRESSION break T2 property equality? → A: It is a declared addition (FR-016) listed in the
  props-compare allowed file; the PASS_REGULAR_EXPRESSION stays unchanged, so gate and governance regexes are unaffected.
- Q: How is the old raise record compared, given that old gives `not_run analysis_error:<PythonType>` and new gives the
  runner's `not_run analysis_error:RuntimeError` after exit 5? → A: The outcome, unit class and technical-failure attempt
  must match; the type name in the reason is a declared difference listed per entry in the equivalence report (FR-007).
- Q: What happens to an old attribute set that only shortened the run (for example a smaller RESAMPLES) when the C++ command
  does not allow that override? → A: The converted test runs the registered value (C++ is fast enough within the old
  TIMEOUT); the site is an `unneeded` row "speed only, registered value used". A set that changed behaviour is reached by a
  planted input, else the assertion stays in the residual file reading the value through describe.
- Q: Which inputs may the real-shaped fixtures be captured on, since the old tests read the R6-004 songs? → A: Real-shaped
  fixtures are captured on D inputs (the development genre and album fixtures under tests/fixtures/mgl/ and
  tests/fixtures/album/) or S inputs from non-registered seeds; the R6-004 songs and recorded LLM data appear only as I
  intermediates (note hashes, per-unit metric tables, parse and compile records), and no statistic or outcome is computed
  from a fixture that holds them.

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

The "users" are the research reviewer who checks the converted tests at merge (T1, T2, T3, O10, 5.5), the lead who gates
the group, and the engineers who keep the six entries correct after the Python analyses are removed.

### User Story 1 - Each entry is tested against its C++ analysis with recorded files, not a fake studio (Priority: P1)

Today each of the six tests loads `scripts/experiments/eNN/analysis.py` in process, hands it a fake studio object and
plants faults as Python callables. After the conversion, each test builds run folders from pinned fixture files (real
studio outputs on development or synthetic inputs, and planted files), runs `mg_evidence entry analyze` (and `entry step`
for the loop entries) on them, and checks the result, the records and the exit code. No studio process runs in the
fixture-fed part.

**Why this priority**: it is the owner's "Convert all 41, scheduled last" for these six entries; the old harness cannot
stay once the Python analysis is removed (MG-965).

**Independent Test**: run `ctest --preset windows-msvc-release -R "^research\.r6_e(02|06|17|29|59|43)$"` on a Release
build; each prints its OK line and every planted case is logged with its verdict.

**Acceptance Scenarios**:

1. **Given** the pinned real-shaped fixtures of an entry and a run folder built from them with a same-run manifest,
   **When** the converted test runs the entry's analyze command, **Then** the result fields the old test asserted have the
   same values (constants copied exactly, tolerance 1e-9 where the old test used it) and the test prints
   `r6_eNN: OK checks=<n>`.
2. **Given** each planted case of the old test re-expressed as a planted fixture file (malformed output, wrong hash,
   missing field, wrong count, file from another run id, extra or reordered call), **When** the converted test runs,
   **Then** each gives the record the old planted callable gave (outcome, reason string, excluded or technical-failure
   entry), and the count of planted cases equals the old count.
3. **Given** a loop entry (E06 apply then read back, E17 per seed), **When** the converted test runs, **Then** the
   per-step recorded files are fed per step through `entry step` in the order the Python step list uses, never all up
   front (row O10).

---

### User Story 2 - The analysis refuses files it was not given (Priority: P1)

Row O10 and section 5.5: the analysis reads only files listed in the run manifest with a matching sha256. The converted
test of each entry proves the five refusals on planted run folders and the call-log check on an extra or reordered call.

**Why this priority**: fixture-fed testing is only sound if the analysis cannot read files gathered elsewhere.

**Independent Test**: the O10 block of each converted test logs five refusals and one call-log difference per entry.

**Acceptance Scenarios**:

1. **Given** a planted run folder with an unlisted file, a hash mismatch, a file from another run id, a missing file and
   no recorded listing, **When** analyze runs, **Then** it exits 7 with `recorded.unlisted`, `recorded.hash_mismatch`,
   `recorded.other_run`, `recorded.missing` and `recorded.no_manifest` respectively, writes the technical-failure attempt
   line and no result.json.
2. **Given** a planted call log with one extra call and one reordered call, **When** the recording check compares it with
   the expected call list for the entry, **Then** the difference is reported and the case is logged as failing in both old
   and new.

---

### User Story 3 - Registered behaviour keeps its exact assertions (Priority: P1)

T3 for E17, E29, E59 and E43: the assertions that encode frozen entries, pre-run rows or rulings are copied exactly.
An assertion that cannot be copied exactly stays in Python (residual file).

**Why this priority**: these guard the run of record; a weakened copy would let a frozen rule change silently.

**Independent Test**: the assertion maps list every T3 assertion as kind `exact`, and the mutation run shows each one
failing under its inverted condition in old and new.

**Acceptance Scenarios**:

1. **Given** the E17 assertion map, **When** research reviews it, **Then** every one of the old sites (73 on main, at least
   the 58 counted at caac7aaba) is mapped one to one, and the pinned behaviours (`--seed S` on every call and no
   `--seeds`; `realisation_ok`; `notes_sha256_mismatch` and `m4a_assertion_missing` give not_estimable; MG-766
   attribution and `mg766_changed`; `mg766_differs` None without `transition_counts` (C14); sep/1 missing gives
   not_estimable with strata and out-of-scope songs excluded and listed (MG-890); TRANSITION variants exploratory)
   are kind `exact`.
2. **Given** the E29, E59 and E43 maps, **When** reviewed, **Then** the seed-sensitivity census and tie count (E29), the
   byte-identical trivial controls, the composite read from the studio result only (D7) and MG-895 composite parity
   (E59), and stratum M against the v1 frozen manifest giving `level_set_mismatch`, the v1 level-set paths and stratum H
   never run before the unseal (E43) are kind `exact`.

---

### User Story 4 - Internal-access assertions move to small residual Python files (Priority: P2)

Assertions that rest on a module attribute (set or read) or an internal function call stay in
`tests/r6/eNN/residual_eNN.py`, which reads registered constants only through `mg_evidence entry describe` (research B1).
`governance.r7_residual_python` confirms every baseline site is in the residual file or shown unneeded in the map.

**Why this priority**: condition 3 of 6.4; it keeps the residual small and checkable.

**Independent Test**: `governance.r7_residual_python` reports the six entries as converted with zero sites in neither place.

**Acceptance Scenarios**:

1. **Given** the baseline rows and the extra sites found by the HD scan (alias, tuple and post-caac7aaba sites), **When**
   the check runs, **Then** each site is in the residual file or in an `unneeded` row naming the replacing mechanism
   (override file, planted fixture, or the moved logic's own C++ test).
2. **Given** a residual file that assigns a literal to a registered constant, **When** the check runs, **Then** it fails.

---

### User Story 5 - The converted tests keep their names, properties and verdicts (Priority: P1)

T2: the same CTest names (`research.r6_e02`, `research.r6_e06`, `research.r6_e17`, `research.r6_e29`,
`research.r6_e29_dry_run`, `research.r6_e59`, `research.r6_e43`), labels, timeouts, working directory and pass pattern, so
governance and gate regexes are unchanged; the old and new verdicts agree on the same inputs.

**Why this priority**: gates, CI shards and governance checks select these names.

**Independent Test**: the HA `props-compare` mode reports no removed name and no changed property other than the declared
additions (see FR-016).

**Acceptance Scenarios**:

1. **Given** a property snapshot before and after, **When** compared, **Then** no name is removed and the only differences
   are the declared ones.
2. **Given** the mutation run, **When** each planted case and one inverted condition per assertion group runs on old and
   new, **Then** both fail on every mutation and both pass on the baseline, and the log names each case and both verdicts.

### Edge Cases

- A test part that needs the real studio (the bounded dry runs of E02, E06, E29, E59 and E43 through the runner with the
  slot binaries): it is not fixture-fed; it keeps calling the runner as a subprocess (T4) and is registered only
  `if(TARGET midigenesis_ws)`, because the core gate build lacks that target (FR-015). E17 has no dry run.
- A key the emitter never writes on real output (E06 lock `id`/`lock_id` and promote `semantic`; E17 `voice_separation`
  and `transition_counts`; E29 `evaluation.seams`): the old default applies on every real input; the planted fixture that
  carries the key is kept as a planted (P) case and labelled so in the fixture manifest (condition 9 lesson).
- A constant the old test sets that the entry command does not let a test override (E06 `SIZES`, `CASES`; E17
  `VARIANT_SET_SHA256`; E29 `CASES`; E59 `RESAMPLES`, `HEADLINE`; E43 `control_value`): the behaviour is reached by a
  planted input where one exists (for example a planted cases.json, a planted variant-set hash file, a planted level
  table), otherwise the assertion stays in the residual file reading the constant through describe.
- An old test assertion whose literal text names the holdout path (none of the six today; E43 uses the stand-in): any
  holdout path text needed at run time is built from the `@HOLDOUT@` token, never committed.
- A required key missing in a real-shaped fixture: impossible by construction (fixtures are captured from the real
  studio); planted missing-key fixtures test only the exit 5 path (condition 10).
- The old harness file and its replacement must not coexist as two definitions of one CTest name: the old file is
  deleted in the same change that adds the replacement with the proof (equivalence report, mutation log, assertion map).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six tests MUST become a fixture-fed test that runs the entry's C++ command
  (`mg_evidence entry analyze --entry ENN --run DIR [--test-overrides FILE]`, and `entry step` for E06 and E17) on run
  folders built from committed fixture files, with no studio process in the fixture-fed part.
- **FR-002**: Fixture-fed MUST mean: every recorded file the test feeds is hashed and listed in the run folder's manifest
  (path, sha256, argv, exit code, run id) by the MG-975 kit helper, and every committed fixture is listed in
  `tests/r6/eNN/fixtures/manifest.json` (path, sha256, input class D, S, P or I, origin). The analysis MUST refuse unlisted
  files and hash mismatches; the converted test MUST plant the five O10 refusal cases (unlisted, hash mismatch, other run
  id, missing, no manifest) and one extra and one reordered call, per entry.
- **FR-003**: Non-planted fixtures MUST be real studio outputs on D or S inputs (or I intermediates: realised-note hashes,
  per-unit metric tables, parse and compile records, never an outcome; the R6-004 songs and recorded LLM data only in this
  I role), captured on the development fixtures under tests/fixtures/mgl/ and tests/fixtures/album/ or on S inputs, appended to `tests/r6/r7/recorded-fixtures.json`
  with their regeneration command so `governance.r7_fixture_regeneration` rebuilds them; at least one real-shaped fixture
  per studio call kind the entry reads (condition 9).
- **FR-004**: Fixtures MUST come only from D, S and P inputs or I intermediates. They MUST NOT come from registered mode,
  `out/r6-holdout`, its backup or the sealed briefs. Committed fixtures and test sources MUST NOT contain the holdout path
  text; where a test needs it, it is built at run time from the `@HOLDOUT@` token, and `governance.r7_tests_no_holdout_names`
  (MG-966) covers the new files.
- **FR-005**: Every planted Python callable of the old test MUST be re-expressed as a planted fixture file through the
  MG-975 mapping (malformed output, wrong hash, missing field, wrong count, other run id, extra or reordered call, and the
  MG-975 stand-ins for crash, timeout and start failure); the planted-case count per entry MUST equal the old count.
- **FR-006 (condition 10)**: For each entry, the spec annex below lists every studio key the analysis reads with its class
  taken from the C++ emitter (src file:line). Required keys: a planted fixture without the key MUST give exit 5
  (`entry.validation.missing_key`) naming the key and the recorded file, as a technical-failure record. Optional keys: the
  old default MUST be kept exactly, and a planted fixture without the key MUST give the old result. Every old silent default
  listed in the annex MUST appear in the equivalence report as required (declared difference, seen only on planted inputs)
  or optional (kept, with the emitter citation). The citations marked "located by HD" MUST be re-verified at the merge-base
  before implement and corrected in an amendment file, never by editing this spec after its gate.
- **FR-007 (condition 5)**: The annex maps each old raise site of the entry's analysis.py to its record. Old: the runner
  records `not_run` with reason `analysis_error: <Type>`, exit 7, plus the deviation line. New: the C++ analysis exits 5
  (missing key or key type) or 7 (recorded refusal); the runner writes the technical-failure attempt and the same `not_run`
  unit class. The reason text differs only in the type name (`RuntimeError` instead of the Python type); this is a declared
  difference in the equivalence report. Each entry MUST carry at least one planted raise case showing the record.
- **FR-008 (OK-line rule)**: Each converted test MUST print `r6_eNN: OK checks=<n>` (and `r6_e29_dry_run: OK ...` for
  that test) only when every check passed, and `FAIL <id>: <message>` for each failed check. Its CTest entry MUST keep the
  old PASS_REGULAR_EXPRESSION and add `FAIL_REGULAR_EXPRESSION "FAIL [A-Za-z0-9_.-]+:"`. Each test MUST carry planted failing
  cases, and the mutation run MUST show the OK line suppressed when any check fails.
- **FR-009 (T1)**: Each converted test MUST be registered with `mg_r7_converted_test()` naming its allow-lists: it may link
  only `mg_test_harness` and include only tests/harness headers; it runs `mg_evidence` as a subprocess; it MUST NOT include
  or link the entry's C++ analysis or `paired_stats`/the evidence statistics module. Expected values MUST be hand-written
  constants or sha256-pinned fixtures, never a value computed by the code under test.
- **FR-010 (T2)**: Each converted file MUST keep the CTest name, LABELS, TIMEOUT, RUN_SERIAL (none), PROCESSORS (none),
  working directory and pass pattern; a one-to-one assertion map per old file (MG-966 format) MUST be committed in this
  feature's `evidence/` folder before the old file is deleted, with never fewer assertions than the old count on main.
- **FR-011 (T3)**: The assertions named in User Story 3 MUST be kind `exact` (same constants, reason strings, tolerances);
  one that cannot be copied exactly stays in the residual file.
- **FR-012 (residual)**: Each entry with a residual site MUST have `tests/r6/eNN/residual_eNN.py` built from the MG-975
  template, run by the converted test as `python -I` subprocess whose OK line it requires; it reads registered constants
  only through `mg_evidence entry describe --entry ENN`. Every baseline site and every extra site of the annex MUST be in
  the residual file or in an `unneeded` row of the map naming the replacing mechanism (override file, planted input, the
  moved logic's own C++ test, or "speed only, registered value used" for a set that only shortened the run).
- **FR-013**: The old Python tests MUST stay as the oracle until old and new verdicts are identical on the same inputs: the
  mutation run (MG-966 driver) runs old and new on every planted case and the baseline; the old file is deleted only in
  the change that adds the replacement with this proof. An old file that a `research.r7_equiv_eNN` harness imports
  (its Sim class) is instead unregistered from its CTest name in that change and kept on disk until that harness
  retires (divergence note); it is never run as the CTest of that name again.
- **FR-014 (registration freeze)**: The change MUST NOT modify `scripts/experiments/frozen.json`, any file it pins,
  `scripts/experiments/multiplicity_registry.json`, the deviation-log registration rows or the pinned fixture JSONs
  (`tests/r6/e17/fixtures/seams-01_ignition.json` stays byte-identical); `freeze --check` prints OK before and after, and
  the deviation-log registration rows of `docs/lab/paper/v2/deviation-log.md` are unchanged (quickstart step 7).
- **FR-015 (Qt guard)**: Any test part that needs a Qt-dependent binary (midigenesis_ws, midigenesis_ws_mcp) MUST be
  registered only inside `if(TARGET midigenesis_ws)` (E06 also `AND TARGET midigenesis_ws_mcp`). The bounded dry runs become
  `research.r6_eNN_dry_run` (E29 keeps its existing `research.r6_e29_dry_run`), call the runner as a subprocess (T4), and
  keep the old dry-run assertions; the fixture-fed `research.r6_eNN` needs no Qt target and runs in the core build.
- **FR-016 (declared property changes)**: The only allowed T2 property differences are: the added FAIL_REGULAR_EXPRESSION
  (FR-008), the new `research.r6_eNN_dry_run` names for E02, E06, E59 and E43 (added, never replacing), and the command
  change from `python -I test_eNN.py` to the converted program; each is listed in the props-compare ADDED/allowed file.
- **FR-017 (O10 loops)**: E06 and E17 MUST be fed per step: E06 plan, propose and row steps per case in case order; E17
  the record step per unit; each step reads only the files listed up to that step.
- **FR-018**: Inputs D, S and P only; no provider or paid call, no network connection, no registered-mode run; mg_core
  stays Qt-free; no product source under src/, include/ or tools/ changes in this feature (moved logic is tested by the
  migration features' own C++ tests).
- **FR-019 (estimates)**: The work MUST fit the plan's 3.00 h (E17 1.00 h, E06 0.50 h, E02 0.50 h, E29 0.40 h, E59 0.30 h,
  E43 0.30 h); a part found to exceed 3 h at implement is split by cycle-time rule 7 (E17 first into MG-976b).

### Entry annex (conditions 10 and 5, residual sites, T3, planted cases)

Sources: old tests and analyses on main 112ee8c67; migration contracts on the M1 and M2 branches. "HD" means located by
HD on main and re-verified at implement (FR-006). Old record for every implicit raise: `not_run analysis_error:<Type>`,
exit 7 (run_experiment.py:1503-1507). No analysis.py of the six contains an explicit `raise`, `sys.exit` or `assert`.

#### E02 (old test 308 lines, 36 sites on main incl. the Sim `check` stub; TIMEOUT 900)

| Key (condition 10) | Class | Emitter | Old silent default (analysis.py) |
|---|---|---|---|
| envelope `result` | required | src/cli/studio_core.cpp:476-477 (HD) | 244 `or {}` |
| `cards`, `cards[].id`, `.family`, `.definition.units` | required | src/cli/studio_metric_cards.cpp:103; src/analysis/metric_cards.cpp:210, 211, 217/222 (HD) | 535 `or []`; 536 family ""; 537 units "" |
| adherence `realised_key.key` | required | src/analysis/brief_adherence.cpp:738 (HD) | 277 None |
| `score_vs_plan.tempo/metre/sections.pass` | required key, value may be null | brief_adherence.cpp:705/707, 711/714, 785/787, pass at :381 (HD) | 276 `or {}`; 280-281 None |
| metrics `values` | required, null per id | src/cli/studio_album_export.cpp:434 (HD) | 289 `or {}`, non-numbers dropped |
| form-score `boundaries`, `labels`, `count_ok`, `order_ok`, `score` | required (new call) | src/cli/studio_analyze_form_score.cpp:91-92; form_score.cpp:114-116 (HD) | none |
| lab perturb `status`, `out`, `sha256` | required (new call) | src/cli/studio_music_inputs.cpp:471, 474/485, 475/486 (HD) | none |
| mgl ablate `kind`, `status`, `sections_before/after`, `out`, `sha256` | required (new call) | studio_music_inputs.cpp:291-299, 306-307 (HD) | none |

Condition 5: 536 KeyError (card without id), 448 OSError (sidecar), 460 tuning sidecar, 462-476 corpus keys, RuntimeError
without release binaries; planted raise case: a cards fixture without `id` gives exit 5 naming `cards[].id`.
Residual: baseline 0; alias sites through `MOD` (statements, sections, flat, looped, no_theme, no_register at 198-208 ->
unneeded: moved to `studio mgl ablate`; segment, form_score at 209-213 -> unneeded: `studio analyze form-score`;
swap_notes at 215 -> unneeded: `studio lab perturb`; brief_order at 212 -> residual_e02.py, the function stays in the step list). Overrides:
MAX_UNITS (dry run). Planted cases: 17 (rewrites, segment, brief_order/form_score, RT-C17-1 swap, effect, same, reverse,
fallback, theme, key_shift, refused register, corpus absent, crash main-03.flat, raw-table checks, MG-286 corpus with
P002 sha mismatch, p-key scan, offline scan). Section 2 pins: ablation kinds as registered; FOLLOW HARMONY not ablated (no
old assertion: added as a new exact check against describe ABLATIONS); notes-only segmentation.

#### E06 (330 lines, 32 sites; TIMEOUT 900; loop entry)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| `--help` `commands`, `commands[].id` | required | src/cli/studio_catalog.cpp:172, 94 (HD) | 496 `[]`, None |
| info `head.revision` | required | src/cli/studio_commands.cpp:47 (HD) | 247 None |
| snapshot `time`, `time.ppq`, `time.meters[]` | required | src/core/score.cpp:119, 101, 118 (HD) | 93 `{}`, 94 480, 95 4/4 |
| `tracks`, `tracks[].id/.role/.notes`, `chords[]` | required | score.cpp:195, 167, 170, 186, 154 (HD) | `[]`, role "" |
| lock add `lock` | required | src/cli/studio_edit.cpp:466 (HD) | - |
| lock add `id`, `lock_id` | optional, never written | studio_edit.cpp:276-280, 465-466 (HD) | 333 None (kept) |
| envelope `ok`; `error.code` | required; optional (error path) | studio_core.cpp:469; 470-474 (HD) | 271 False; 237 None |
| MCP `data.revision_token`, `candidate_revision`, `candidate_hash`, `applied`, `conflicts[].reason` | required | src/mcp/song_workspace_tools.cpp:92, 134-135; src/workspace/merge_action.cpp:15, 32/35 (HD) | 280/296 direct; 308 `[]` |
| MCP `data.score` | optional (only with include_score; E06 passes it) | song_workspace_tools.cpp:94 (HD) | 280 direct |
| MCP `data.semantic` | optional, never written for promote | merge_action.cpp:44-48 (HD) | 305 0 (kept) |
| lab lock-cases `cases`, `cases_sha256` | required (new call) | src/cli/studio_lab_lock_cases.cpp:29, 28 (HD) | none |

Condition 5: 280 `r["data"]["revision_token"]`/score JSON, 294 `r["error_code"]`, 296 candidate keys, 255 snapshot JSON,
491 cases read; planted raise case: an MCP read fixture without `revision_token` gives exit 5. Residual: make_cases
(181, 204, 207, 211, 212) and refusal_class (192-194) -> unneeded: moved to `studio lab lock-cases` and the e06 row
step, covered by their C++ tests and by the planted cases.json; SIZES (198, 239, 247, 264) not overridable -> unneeded: planted run folders whose recorded case list has the old
size (20, 400 and the two later sizes), a planted input; CASES (205) -> unneeded: planted tampered cases.json; alias
`ns["make_cases"]` (297, dry run) -> unneeded: the dry run is bounded by the runner pair bound. E06 then needs a residual
file only for any site the implementer cannot express this way, listed with its reason. Planted cases: 9 (geometry,
n=20 null, n=400 support, fifth, lose, disjoint, catalog missing, crash E06-0003, tampered cases.json) plus offline scan.
Pins: lock-case geometry; CLI and MCP principals both exercised; refusal classes.

#### E17 (516 lines, 73 sites on main, 58 at caac7aaba; TIMEOUT 600; no binaries, no dry run; loop entry)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| `commands[].id`, `params_schema.properties`, snapshot `engine_mode.enum` | required | studio_catalog.cpp:94, 102 (HD) | 150-151, 158 `[]` |
| snapshot `realisation` | optional (only for MGL realisation) | studio_commands.cpp:97 (HD) | 175, 249 `{}` |
| realisation `notes_sha256`, `source`, `seed`, `engine_mode`, `humanize`, `groove` | required inside realisation | studio_core.cpp:280-285 (HD) | 251 source "mgl_plan" |
| `output.overlap_rewrites` | optional (mid only) | studio_commands.cpp:95 (HD) | 263 None |
| analyze `seams` | optional (only with `--all`; E17 always passes it) | studio_album_export.cpp:392 (HD) | 247 `{}` |
| `seams.boundaries[]` (`index`, `tick`, `section_after`, `values`, `cadence_subtype`) | required | src/analysis/metric_seam.cpp:276, 258, 259, 262, 271, 273 (HD) | 212-222 |
| `seams.cadence_scope`, `cadence_scope_flags`, `cadence_voice_separation` | required | metric_seam.cpp:296, 299, 303 (HD) | 265, 268, 267 |
| `seams.voice_separation` | optional, never written | - (HD) | 267 None (kept) |
| `seams.scored_notes` (`notes_sha256`, `tracks[].name/identity_sha256/notes_sha256`) | required | metric_seam.cpp:319, 317, 314, 308-311 (HD) | 248-261 |
| `report.metrics[]` (`id`, `value`, `unknown`) | required | src/analysis/registry_report.cpp:55, 44, 47, 51 (HD) | 87-90 |
| `transition_counts` | optional, never written by analyze | studio_album_export.cpp:355-400 (HD) | 274 None (kept; C14 path) |
| analyze `realisation` | optional (MGL input) | studio_album_export.cpp:393 (HD) | 250 `{}` |
| envelope `warnings` | required | studio_core.cpp:482 (HD) | 276 `[]` |

Condition 5: 248 non-dict seams, 199 `song["ppq"]` on bad SMF bytes, strategies.md read in plan_scan; planted raise
case: an analyze fixture without `seams.scored_notes` gives exit 5 naming it. Residual (main lines; baseline lines are
caac7aaba): realise (291, 369) -> unneeded: `entry step --step record`; plan_engines (441, 442; extra) -> unneeded: e17
C++ plan scan test; VARIANT_SET_SHA256 (461, 464, 484, 488) not overridable -> unneeded: the "hash differs -> refused" and "tampered plan
-> refused" cases use a planted modified copy of the variant set, the "planted hash -> run" case uses the committed
variant set docs/lab/round6/e17-transition-variants/ (D) whose hash equals the describe value; residual_e17.py keeps
only a describe check of VARIANT_SET_SHA256 against that committed set. Override: SEEDS. T3: the nine pinned behaviours at old lines 249-255,
330-340, 283/358-365/385-399, 368-380/436-438, 405-408, 413-433, 284/459-487 and the condition 9 key check at 500-506,
all `exact`. Fixture: `tests/r6/e17/fixtures/seams-01_ignition.json` stays byte-identical and is registered in the fixture
registry as a D fixture. Planted cases: 31 (listed in the assertion map).

#### E29 (309 lines, 39 sites; TIMEOUT 600; `research.r6_e29_dry_run` TIMEOUT 900)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| auto run `run`, `outcome`, `branch` | required | src/cli/studio_auto.cpp:229, 232, 233 (HD) | 96 direct; 111, 108 None |
| `error.code` | optional | studio_core.cpp:472 (HD) | 64 None |
| auto log `records[].step.kind` | required | studio_auto.cpp:502; src/orchestration/autonomy_log.cpp:39; autonomy_loop.cpp:360 (HD) | 101 `[]`/`{}` |
| `step.evaluation` | optional (non-null only) | autonomy_loop.cpp:363 (HD) | 102 step skipped (kept) |
| evaluation `checks[].id/.satisfied`, `revision`, `satisfied_hard`, `failed_distance`, `guard_flagged` | required | autonomy_log.cpp:24-27, 21-23; autonomy_loop.cpp:212-220 (HD) | 69-78 |
| evaluation `seams` | optional, never written | autonomy_log.cpp:21 (HD) | 71 `{}` (kept) |
| `step.fault`, `fault.code` | optional | autonomy_loop.cpp:364, 226-227 (HD) | 105 `{}`/None |
| auto log `--trace` `trace` and fields | required (new call) | studio_auto.cpp:523; src/analysis/auto_trace.cpp:121-136 (HD) | none |
| auto curve `points` | required | studio_auto.cpp:561 (HD) | 110 `[]` |

Condition 5: 96 KeyError on `result.run`, 74-79 `c["id"]`, 322 tuning sidecar, corpus keys; planted raise case: an auto
run fixture without `run` gives exit 5. Residual: corpus (135, 147) -> residual (selection stays in the step list via
corpus.py); SONG_IDS (175) -> unneeded: override file; CASES (176) not overridable -> residual. T3: census before the
arms (180-181, 225-227), ties reported (220-222, 239-240), anytime AUC trace (183-190) `exact`; the old pin "ties
reported" whose result writes no tie count (research proposal G4/L9) is checked as the old test checks it. Planted cases:
11.

#### E59 (257 lines, 35 sites; TIMEOUT 300)

| Key | Class | Emitter (cited in the M1 equivalence section e59.md) | Old default |
|---|---|---|---|
| `result`, `result.report`, `report.metrics[].id/.value` | required | studio_album_export.cpp:355-400, 389; registry_report.cpp:55, 44, 47 | 165 `{}`; 166 `no_report`; 169 None |
| `result.composite`, `composite.score` | required (with `--composite`, research D9) | studio_album_export.cpp:398, 345 | 150-155 fallback dropped (D9, declared) |
| `cards[].id/.kind` | required | studio_metric_cards.cpp:103; metric_cards.cpp:210, 212 | 174 `[]`; 175 "none" |
| lab control `shape.tempo_usec/.metre/.quarters`, `sha256` | required | studio_music_inputs.cpp:395-402 | none |

Condition 5: 166 AttributeError (report not a dict) -> exit 5 `entry.validation.key_type`, runner not_run (same unit class,
reason type differs, declared); RuntimeError without binaries; 299 `shape()` on bad SMF; crash -> identical exclusion
`crash exit 3`. Residual: write_smf (61) -> unneeded: `studio lab control`; rank_auc (159) -> unneeded: e59 C++ test;
RESAMPLES (167) not overridable -> unneeded: speed only, registered value used; HEADLINE (168) not overridable -> residual; SONGS, SEEDS (167, tuple, extra) -> unneeded: override
file; corpus (172, 241) -> residual (loader stays in the step script). T3: trivial controls byte-identical SMF (189-195),
composite from the studio result only (221-223), MG-895 composite parity (no old assertion: new exact check on a pinned
fixture pair). Planted cases: 8.

#### E43 (258 lines, 29 sites on main, 27 at caac7aaba; TIMEOUT 900)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| `result`, `levels`, `pieces`, `pieces[].construct/.level/.status/.label/.piece_sha256` | required | studio_core.cpp:476-477; src/cli/studio_validity.cpp:378, 379, 326, 327, 352, 354, 355 (HD) | 92 `{}`, 108 LEVELS, 109 `[]`, 111 None |
| `label.output_sha256`, `.eligible`, `.planted` | required | src/analysis/transform_suite_constructs.cpp:421, 410, 411 (HD) | 113-115 |
| `song.<construct>.<metric>[]` | required, null per level | studio_validity.cpp:380 (HD) | 116-119 |

Condition 5: 110 piece KeyError/ValueError, 116 non-dict, 284 unseal-record JSON, RuntimeError without binaries; planted
raise case: a piece without `level` gives exit 5. Non-studio defaults kept: 242-246 frozen manifest unreadable, 278-281
holdout not verified, 292-296 cluster minimum 12. Residual: RESAMPLES (33) -> unneeded: override file; control_value
(156, 160) not overridable -> unneeded: a planted `validity levels` fixture whose control series makes the control fail
(void), a planted input; residual_e43.py keeps a describe check of THRESHOLD and LEVELS; of_record
(179, 184; extra, C20) -> unneeded: planted `context.mode` in steps.json. T3: M against the v1 frozen manifest gives
`level_set_mismatch` (121-122, 163-167), the v1 level-set paths (65-67, 209-210), H never run before the unseal (144-153)
`exact`. The holdout is the synthetic stand-in only (tests/r6/holdout stand-in; never out/r6-holdout). Planted cases: 12.

### Key Entities

- **Fixture manifest** (`tests/r6/eNN/fixtures/manifest.json`): path, sha256, input class, origin of each committed fixture.
- **Planted run folder**: a run folder realising one planted variant, built at test time by the MG-975 kit helper.
- **Assertion map** (`specs/976-.../evidence/assertion-map-eNN.md`): one row per old assertion site.
- **Residual file** (`tests/r6/eNN/residual_eNN.py`): internal-access assertions only.
- **Mutation log**: one line per case with old and new verdicts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e02|research\.r6_e06|research\.r6_e17|research\.r6_e29|research\.r6_e59|research\.r6_e43|governance\.r7_residual_python)$"`
  passes, and `research.r6_e29_dry_run` passes or is absent only where midigenesis_ws is absent.
- **SC-002**: 100% of old assertion sites are mapped one to one (E02 36, E06 32, E17 73, E29 39, E59 35, E43 29 on main;
  never fewer than the T3 counts 58, 39, 35, 27), and every T3 assertion is kind `exact`.
- **SC-003**: 100% of old planted cases exist as planted fixtures with unchanged counts, and the mutation run shows old and
  new both failing on every case and both passing on the baseline (zero disagreements).
- **SC-004**: 6 of 6 entries show the five O10 refusals and the extra/reordered call case; 6 of 6 show one missing-required-key
  case (exit 5 naming key and file) and one planted raise case.
- **SC-005**: Zero baseline or extra sites in neither the residual file nor an `unneeded` row.
- **SC-006**: Zero committed fixtures from registered mode, the holdout, its backup or the sealed briefs; zero committed
  files containing the holdout path text; `frozen.json`, its pinned files and the deviation-log registration rows
  byte-identical.
- **SC-007**: Zero removed CTest names and zero property differences outside FR-016.

## Assumptions

- **When implementable**: after MG-930, MG-931, MG-932, MG-933, MG-934 (M1) and MG-935 (M2) are merged with their entry
  commands and equivalence reports; after HA (MG-966..MG-969: helpers, registration, mutation driver, oracle allow-list),
  HB (MG-970..MG-973) and HC (MG-974..MG-975: kit, stand-ins, fixture registry, residual check) are merged; and after the
  chores that change these entries' behaviour (C20, C21 for E17 and E43, C29 item 5 for E17) are on main, so the old
  oracle and the new command agree. Pipelined Spec Kit: specify..analyze now; implement waits for these.
- The M1/M2 contract differences found on the wave branches (required `--mode dry|registered`, exit 5
  `override_name`/`override_fixed` against the E43 spec's exit 7 `not_overridable`) are settled by the migration features;
  this feature asserts whatever the merged contract states and records the code in the map.
- The old side of the mutation run is the old test on the old analysis exported at the last revision before the entry's
  migration merged (`mg_evidence equiv export --old-rev`, MG-907), as in MG-975.
