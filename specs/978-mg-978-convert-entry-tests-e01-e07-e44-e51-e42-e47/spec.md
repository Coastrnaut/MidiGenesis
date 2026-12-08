# Feature Specification: Convert the in-process entry tests e01, e07, e44, e51, e42 and e47 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-976-979-entry-tests-1` (group HD; spec directory `specs/978-mg-978-convert-entry-tests-e01-e07-e44-e51-e42-e47`)

**Created**: 2026-12-07

**Status**: Implementing on `feat/mg-978-979-entry-tests` (slot 5), cut from main 1b2de14e7 (refined 2026-12-08)

**Input**: User description: "MG-978 (Round 7 group HD): convert the in-process entry tests e01, e07, e44, e51, e42 and e47 to
fixture-fed CTest tests (round7-plan.md MG-978). Predecessors MG-939 (M3), MG-940, MG-941 (M4), MG-967..MG-975 (HA, HB,
HC), C29 for E44."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md` (group row HD, the MG-978 entry). Research acceptance:
`docs/lab/paper/v2/equivalence-checklist.md` section 1 conditions 5, 9 and 10, section 5 row O10, section 5.5 and section 6
(T1, T2, T3, T4, 6.4 conditions 1-3). Residual baseline: `docs/lab/round7/residual-python-baseline.md`. Shared base used
and not redefined: MG-966 (helpers, `mg_r7_converted_test()`, assertion-map format, mutation driver) and MG-975 (planted
fixture kit, residual template, fixture registry `tests/r6/r7/recorded-fixtures.json`, `governance.r7_residual_python`,
stand-ins). Group conventions are those of MG-976 (`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43`); each
is restated here as a requirement of this feature. Entry commands: MG-939 (E01, E07, E44), MG-940 (E51), MG-941 (E42,
E47). Lead rulings (ROSTER, M4 and C29): E42 classes P and I; E51 kappa plants; E44 strict keys and label rule.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (conservative where a no-peek or registration rule
is involved).

- Q: Where do the six real-binary dry runs go, and does the added failure pattern break T2? → A: Into
  `research.r6_eNN_dry_run` CTests under `if(TARGET midigenesis_ws)` (runner subprocess, T4; skip reason keyed in
  `tests/honesty-reasons.json`); the FAIL_REGULAR_EXPRESSION is a declared addition (FR-016); names and PASS patterns are
  unchanged, as in MG-976.
- Q: How is the old raise record compared with the new one? → A: Outcome, unit class and technical-failure attempt must
  match; only the type name in `analysis_error:<Type>` differs, declared per entry in the equivalence report (FR-007).
- Q: What happens if the merged MG-941 contract gives the E42 pair-fields step no registered-mode refusal, which the lead
  ruling requires? → A: The converted test keeps the planted registered-mode case expecting a refusal (exit 7); if the
  merged step does not refuse, E42 is parked (only E42) and the gap goes to the lead as a contract fix; the case is never
  weakened or dropped.
- Q: How are the E44 strict census keys reconciled with MG-939, whose contract classes only the whole `engine_family`
  object (optional)? → A: `engine_family` stays optional with its old default; once it is present, `own_engine`,
  `fallbacks` and `notes_sha256` are required (C29 items 1-2); E44 implements only after C29 is on main, and if C29 is late
  E44 alone moves to MG-978b while the other five proceed.
- Q: Where do the E44 result-schema check and the E47 `freeze.result_p_problems` check go, given they call retained
  Python rather than the analysis? → A: Into residual_e44.py and residual_e47.py, which import the retained modules under
  T4 and read registered constants only through `entry describe`; a later C++ port of those modules moves the check in its
  own feature, not here.

## Implementation notes on main 1b2de14e7 (refinement 2026-12-08, reversible lead decisions)

These notes take precedence over the pre-spec text where they differ; every difference is a layout or mechanism change,
not a change of what is tested.

- **Predecessors and divergence**: MG-939, MG-940, MG-941, C29 and MG-967..975 are merged on main. MG-970 (bundle,
  cleanroom, selfcheck, reproduce harnesses) is still in progress in slot 3; its shared helpers are on main and nothing
  here needs more of it (lead decision: implement now with this note). MG-976 is not on main: its group conventions
  are the ones restated in this spec and are implemented here first.
- **Recorded inputs**: each entry's committed inputs live under `tests/r6/eNN/recorded/` (`cases/<case>.json`,
  `blobs/`, `manifest.json` with path, sha256, class and origin per file), not `tests/r6/eNN/fixtures/`, because
  `tests/r6/e44/fixtures/` is registration-frozen (FR-014). The planted runs are the old test's simulated-studio
  scenarios as the entry's step list recorded them in its equivalence harness (`research.r7_equiv_eNN`, class P), with
  the run folder, its parent and the source root written as `@RUN@`, `@WORK@`, `@SRC@` (no machine path is committed).
  A case may name a base case and list only its differing files. The folders are byte-exact (`-text` in
  .gitattributes).
- **Shared code**: `tests/r6/r7/entry_cases.{h,cpp}` (library `r7_entry_cases`, product-free, linked through
  `ALLOW_LINKS`) builds run folders, runs `mg_evidence` as a subprocess, applies the O10 plants and the planted
  `run step call-log` checks, and runs the bounded dry runs on a planted root (`mg_evidence freeze write --root`, the
  retained runner as a subprocess).
- **Assertion maps** are `specs/<feature>/evidence/test_eNN.assertion-map.md`, the name `governance.r7_residual_python`
  reads (baseline sites as `site <line>: <name> unneeded: <reason>` rows).
- **Condition 5 record**: a raising analysis is planted with the MG-943 test-mode hook (`__raise` test override, dry
  only): exit 1 `entry.analysis_error` "<Type>: ...", the counterpart of the old `not_run analysis_error:<Type>`; a reply
  without a required key stays exit 5 `entry.validation.missing_key` naming the recorded file.
- **O10 refusals**: as the MG-975 kit states, each of the five reasons is either a technical-failure record
  (`recorded.<reason>`, exit 0) or exit 7 `entry.refused.recorded.<reason>`, as the entry reads that input.
- **E47 residual**: `freeze.result_p_problems` has the C++ command `mg_evidence freeze result-p`, so the check runs as a
  subprocess from the C++ test and residual_e47.py is not needed (site disposition `unneeded: mg_evidence freeze
  result-p`).
- **Mutation run**: old side = a tree copy of the old test with one planted-input literal changed, or the oracle
  analysis copy with one constant changed (`MG_R7_ORACLE`); new side = the converted test with `--case-alias` (the
  matching recorded planted run) or `--plant-override` (the same constant through the test overrides), driven by
  `tests/r6/r7/entry_mutation_run.cmake` over the MG-966 driver.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each entry is tested against its C++ analysis with recorded files, not a fake studio (Priority: P1)

Each of the six tests today loads `scripts/experiments/eNN/analysis.py` in process with a fake studio class and planted
Python callables. After the conversion each builds run folders from pinned fixture files, runs `mg_evidence entry analyze`
(and, for E42, `entry step --entry E42 --step pair-fields`) as subprocesses, and checks result, records and exit code. No
studio process runs in the fixture-fed part.

**Why this priority**: the owner's "Convert all 41, scheduled last"; the old harness cannot stay once the Python analysis
is removed.

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e(01|07|44|51|42|47)$"` prints each OK line.

**Acceptance Scenarios**:

1. **Given** the pinned real-shaped fixtures and a run folder with a same-run manifest, **When** analyze runs, **Then** the
   result fields the old test asserted have the same values (constants copied exactly, 1e-9 where the old test used it)
   and the test prints `r6_eNN: OK checks=<n>`.
2. **Given** each old planted case as a planted fixture file, **When** the test runs, **Then** each gives the old record,
   and the planted-case count equals the old count.
3. **Given** the E01 and E07 per-pair `smf diff` calls declared by MG-939, **When** the test runs, **Then** each diff
   fixture is fed with the pair it belongs to and analyze is called once after the step list (row O10).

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

T3 for E44 (33), plus the rulings for E42, E51 and E44 (C29).

**Why this priority**: these guard frozen entries and lead rulings.

**Independent Test**: the assertion maps list every T3 and ruling assertion as kind `exact`; the mutation run shows each
failing under its inverted condition in old and new.

**Acceptance Scenarios**:

1. **Given** the E44 map, **When** reviewed, **Then** the four MG-897 families (old 254, 284), 480 rows in 24 clusters (old
   273, 275, 278-282) and kept-declared cells counted (old 280-281) are `exact`; "default output byte-identical" has no old
   assertion and is a new exact check (a pinned default-path validity fixture equals the pinned no-option fixture byte for
   byte in the fields both carry).
2. **Given** the E44 C29 planted cells, **When** the test runs, **Then** a cell without `own_engine`, `fallbacks` or
   `notes_sha256` gives exit 5 naming the key and file (a runner technical failure), and the label is "collapsed to
   fallback" only when fallback rows account for the family's cells, otherwise "kept declared (no own-engine pick)"; one
   planted case for each label.
3. **Given** the E51 planted agreement tables, **When** the test runs, **Then** pe = 1 gives kappa 1.0 and no pairs gives
   NaN (written as null in result.json and per-rule.json), identical in old and new.
4. **Given** the E42 class P fixtures, **When** reviewed, **Then** each planted `plan_text` equals the old test fixture
   pinned by sha256 to the old commit, and result-level fields are compared only through the diff tool; **Given** the class
   I records, **When** the test runs, **Then** it reports identical or different per record only (no values, flags, counts,
   rates, intervals or outcomes), writes its output under out/ (uncommitted), and a planted registered-mode run of the step
   is refused (exit 7; E42 is parked, never weakened, if the merged step does not refuse); the equivalence report confirms
  the 24 briefs are not sealed.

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

**Why this priority**: gates, CI shards and governance select these names (research.r6_e51 is also listed by
`governance.temp_leak`, tests/governance/CMakeLists.txt:536-538).

**Independent Test**: props-compare reports no removed name and no undeclared difference; the mutation run is OK.

**Acceptance Scenarios**:

1. **Given** property snapshots before and after, **When** compared, **Then** only the FR-016 differences appear.
2. **Given** the mutation run, **When** each planted case and one inverted condition per assertion group run on old and new,
   **Then** both fail on every mutation and both pass on the baseline.

### Edge Cases

- Every one of the six old tests has a real-binary dry run: each becomes `research.r6_eNN_dry_run`, registered only
  `if(TARGET midigenesis_ws)`, calling the runner as a subprocess (T4) with the old dry-run assertions. The old dry runs
  bound the run by editing the analysis source; the new ones bound it only through `--test-overrides` with overridable
  constants (E01 ENGINE_DIRS, SONG_IDS, N_SEEDS; E07 ENGINE_DIRS, SONG_IDS; E44 SEEDS, RESAMPLES, NULL_SHUFFLES; E51 SPLIT,
  LIMIT, SONGS, SONG_SEEDS, RESAMPLES; E47 SONGS, RESAMPLES).
- E42's old dry run bounds BRIEFS, which MG-941 makes non-overridable: the E42 dry run runs the 24 briefs on the mock
  provider with RESAMPLES overridden; the missing BRIEFS test override is reported to the lead as a gap, never added here.
- Constants the old tests set that are functions or non-overridable (E44 `control_column`, E51 `reference`, the E44 test
  global `COLLAPSE`) are replaced by planted inputs: a validity-matrix fixture whose control column is void (E44 control
  void and not_estimable), recorded reference findings that drop `vl.range` (E51 blind reference), and validity fixtures
  with own_engine 0 for the contrast family (E44 collapse).
- E47 writes `reason` only on not_estimable and null; the converted test asserts its absence on support and contrary (the
  old test read it with a default "").
- E44's baseline line numbers in the residual baseline are stale against main (the sites are now at test lines 158, 160,
  187-188, 286, 350-353, 373); the map uses the lines on main at the merge-base and notes the baseline lines.
- Holdout path text appears in the old E51 and E47 docstrings: the converted files never contain it.
- Keys always written whose old default therefore never applies on real output are still listed (condition 10) and their
  defaults kept only where the emitter can omit them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six tests MUST become a fixture-fed test that runs the entry's C++ commands
  (`mg_evidence entry analyze --entry ENN --run DIR [--test-overrides FILE]`, and `entry step --entry E42 --step
  pair-fields --run DIR`) on run folders built from committed fixtures, with no studio process in the fixture-fed part.
- **FR-002**: Fixture-fed MUST mean: every recorded file fed is hashed and listed in the run folder's manifest (path,
  sha256, argv, exit code, run id) by the MG-975 kit, and every committed fixture is listed in
  `tests/r6/eNN/fixtures/manifest.json` (path, sha256, class D/S/P/I, origin). The analysis MUST refuse unlisted files and
  hash mismatches; each converted test MUST plant the five O10 refusal cases and one extra and one reordered call.
- **FR-003**: Non-planted fixtures MUST be real studio outputs on D inputs (tests/fixtures/album/, tests/fixtures/mgl/,
  engine fixture folders) or S inputs, or I intermediates (note hashes, per-unit tables, parse records; never an outcome),
  appended to `tests/r6/r7/recorded-fixtures.json` with their regeneration command; at least one real-shaped fixture per
  studio call kind an entry reads (condition 9). The four committed E44 validity-matrix fixtures are registered unchanged
  as D rows.
- **FR-004**: Fixtures MUST come only from D, S and P inputs or I intermediates; never registered mode, `out/r6-holdout`,
  its backup or the sealed briefs. No committed fixture or test source contains the holdout path text; a test that needs
  it builds it at run time from the `@HOLDOUT@` token.
- **FR-005**: Every planted callable MUST be re-expressed as a planted fixture through the MG-975 mapping; planted-case
  counts per entry MUST equal the old counts (annex).
- **FR-006 (condition 10)**: The annex lists, per entry, every studio key read with its class from the emitter (src
  file:line). Required: a planted fixture without the key gives exit 5 (`entry.validation.missing_key`) naming key and
  recorded file, as a technical-failure record. Optional: the old default is kept exactly and a planted fixture without
  the key gives the old result. Every old silent default in the annex appears in the equivalence report as required
  (declared difference, planted inputs only) or optional (kept, with citation). Citations marked "HD" are re-verified, and
  those the predecessor contracts leave "to cite" are located, at the merge-base before implement; corrections go to an
  amendment file, never into this spec after its gate.
- **FR-007 (condition 5)**: The annex maps each old raise site to its record. Old: `not_run analysis_error:<Type>`, exit 7
  (run_experiment.py:1503-1507). New: exit 5 (missing key or key type) or 7 (refusal), the runner's technical-failure
  attempt and the same `not_run` unit class; the type name in the reason is the only declared difference. One planted
  raise case per entry.
- **FR-008 (OK-line rule)**: Each converted test prints `r6_eNN: OK checks=<n>` only on a full pass and `FAIL <id>:
  <message>` per failed check; the CTest entry keeps PASS_REGULAR_EXPRESSION and adds FAIL_REGULAR_EXPRESSION
  `FAIL [A-Za-z0-9_.-]+:`; planted failing cases show the OK line suppressed in the mutation run.
- **FR-009 (T1)**: Registered with `mg_r7_converted_test()`; links only `mg_test_harness`, includes only tests/harness
  headers, runs `mg_evidence` as a subprocess; never includes or links the entry's C++ analysis or the statistics module.
  Expected values are hand-written constants or sha256-pinned fixtures; constants the old tests read from the module (for
  example E47 RT_C05_1_BAR 0.25, E44 FAMILIES) are compared against `entry describe` output.
- **FR-010 (T2)**: Same CTest names (`research.r6_e01`, `research.r6_e07`, `research.r6_e44`, `research.r6_e51`,
  `research.r6_e42`, `research.r6_e47`), LABELS research, TIMEOUT (E01 600, E07 600, E44 600, E51 600, E42 900, E47 600),
  no PROCESSORS, no RUN_SERIAL, working directory and pass pattern; research.r6_e51 stays in `_mg_temp_leak_tests` and its
  work folder is removed on exit; a one-to-one assertion map per old file in this feature's `evidence/` before deletion,
  never fewer assertions than the old count on main.
- **FR-011 (T3)**: The assertions of US3 are kind `exact`; one that cannot be copied exactly stays in a residual file.
- **FR-012 (residual)**: Residual files: residual_e44.py (result schema validation, registry family lookup) and
  residual_e47.py (`freeze.result_p_problems`), both T4. An entry with a residual site has `tests/r6/eNN/residual_eNN.py` from the MG-975 template, run as
  `python -I` subprocess whose OK line the test requires, reading constants only through `mg_evidence entry describe`.
  Every baseline and extra site of the annex is in the residual file or in an `unneeded` row naming the mechanism (override
  file, planted input, the moved logic's own C++ test, a describe check, or "speed only, registered value used").
- **FR-013**: The old tests stay as the oracle until old and new verdicts are identical on the same inputs (mutation run);
  each old file is deleted only in the change that adds the replacement with the proof.
- **FR-014 (registration freeze)**: No change to `scripts/experiments/frozen.json`, the files it pins,
  `scripts/experiments/multiplicity_registry.json`, `tests/r6/e47/frozen-mapping.json` (sha256 of the mapping it pins
  fa00a4e39484b63074d96ecf38a8ffee705990789ac4f40747c15fe0a47ea247), `tests/r6/e44/fixtures/`, `tests/r6/metamorphic/briefs/`,
  `tests/r6/theory/fixtures/manifest.json`, or the deviation-log registration rows of `docs/lab/paper/v2/deviation-log.md`;
  `freeze --check` prints OK before and after.
- **FR-015 (Qt guard)**: Test parts that need midigenesis_ws are registered only inside `if(TARGET midigenesis_ws)`: the
  dry runs become `research.r6_eNN_dry_run` (runner subprocess, T4, old dry-run assertions). The fixture-fed tests need no
  Qt target.
- **FR-016 (declared property changes)**: Only: the added FAIL_REGULAR_EXPRESSION, the six new `_dry_run` names (added,
  never replacing) and the command change; listed in the props-compare allowed file.
- **FR-017 (O10 order)**: E01 and E07 per-pair `smf diff` fixtures and E42 pair-fields inputs are fed in the order of the
  step list; analyze is called once after the steps for all six.
- **FR-018**: Inputs D, S and P only; no provider or paid call, no network connection, no registered-mode run (the E42
  registered-mode case is a planted refusal); mg_core stays Qt-free; no change under src/, include/ or tools/.
- **FR-019 (estimates)**: 2.50 h in total (E44 0.65 h, E51 0.45 h, E47 0.40 h, E42 0.40 h, E07 0.35 h, E01 0.25 h); a part
  found to push the feature over 3 h is split by rule 7 (E44 first, into MG-978b).

### Entry annex (conditions 10 and 5, residual sites, T3, planted cases)

Sources: old tests and analyses on main 92e93de18; MG-939 contract (branch feat/mg-938-939-migration-wave3), MG-940 and
MG-941 contracts (branch feat/mg-940-941-migration-wave4). "HD" = located by HD, re-verified at implement; "to cite" =
the predecessor contract leaves the line open (FR-006). No analysis.py of the six has an explicit `raise`, `sys.exit` or
`assert`. Site counts use the rule of lines with `expect(`, `assert ` or `check(` (the fake-studio stub and its call-shape
asserts are listed in the map as `unneeded: fake studio removed`).

#### E01 (197 lines, 29 sites; TIMEOUT 600)

| Key (condition 10) | Class | Emitter | Old silent default (analysis.py) |
|---|---|---|---|
| catalog `result.commands[].id` | required | src/cli/studio_catalog.cpp:172, 95 (HD) | 56 `or {}`, `[]`, `c.get` |
| `result.build` and `build.compiler/fpMode/buildType/engineVersion` | required | to cite (MG-939 T029) | 104 `or {}`; 109-110 `'unknown'` |
| metrics `result.values` | required on exit 0 | to cite (MG-939 T029) | 165 `or {}`; None on nonzero exit |
| snapshot `result.output.sha256` (new) | required | to cite | none (old read SMF bytes, 82) |
| smf diff `identical`, `first_difference` (null when identical), `.track_name` (new) | required | MG-939 contract 39; emitter to cite | none |

Condition 5: 93 `smf.first_difference` on malformed SMF; planted raise case: a smf diff fixture without `identical` gives
exit 5. Residual: SONG_IDS (129) -> unneeded: override file. Reads of SONG_IDS, N_SEEDS, PERTURBATIONS, ENGINE_DIRS (127-128,
147) -> describe check. No residual file. Planted cases: 10 (baseline support, core-release velocity differ, release-repeat
differ, fp-fast-probe differ, no fp-fast-probe config, catalog without snapshot, release-only config, core-release crash,
locale counterexample, metric differ). The AST no-network check (183-187) -> unneeded: T1 allow-list and
`governance.r7_test_oracle_allowlist`.

#### E07 (271 lines, 34 sites; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id/summary` | required | studio_catalog.cpp:172, 95 (HD) | 179, 191-192 `''`, `[]` |
| export_report.json `items[]` and `target/kind/trackName/track` (file) | optional items list (absent file = []) | to cite | 73 `[]`; 120-126 `""` |
| smf diff `notes_a, notes_b, exact, lost, added, diffs, f1, tempo_identical, metre_identical, reported, unreported, drop_items` (new) | required | to cite (MG-939 T029) | none |
| export, snapshot | exit code and file only | studio_core.cpp:469 (HD) | 54 crash on None |

Condition 5: 73 malformed export_report.json, 89 `smf.read` on malformed SMF; planted raise case: a smf diff fixture
without `f1` gives exit 5. Residual: SONG_IDS (187) -> unneeded: override file; reads (184-186) -> describe check. No
residual file. Planted cases: 9 (US1-1 baseline twice, US1-2 SMF drop item, US1-3 note/tempo/metre with XML item only,
US1-4 no export, snapshot crash, RT-C08-2 duration-only, US2-3 sources absent, US2-1 recorded corpus).

#### E44 (385 lines, 42 sites; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id` | required | studio_catalog.cpp:172 (HD) | 304 |
| validity `result`, `pieces[0].piece_sha256`, `columns`, `pieces[0].values`, `skipped`, `manifest.metric_registry_size` | required on exit 0 | src/cli/studio_validity.cpp (to cite, MG-939 T029) | 67, 70, 77, 80-81 `or []`/`{}`; 358, 374 |
| `engine_family` (whole object) | optional (written only with `--engine-family`) | studio_validity.cpp:449-450 | 76 `or {}` (kept) |
| `engine_family.engine_cells, substituted, kept_declared, fallback, authored_cells` | required when engine_family present | studio_validity.cpp:531 (schema) | 78 None |
| `engine_family.own_engine`, `fallbacks`, `notes_sha256` | required when engine_family present (C29 items 1-2) | written at studio_validity.cpp:399, 411, 412 (outside the schema's required list) | 78 None, `[]`; 79 None |
| fallback `refusing_engine`, `diagnostic` | required in a fallback row | studio_validity.cpp (to cite) | 251 `fb.get` |

Condition 5: 75 `res["pieces"][0]`, 251 `fb.get` on a non-dict; planted raise case: a family cell without `notes_sha256`
gives exit 5 (C29 item 1). Residual: NULL_SHUFFLES and RESAMPLES set (286) -> override file; control_column set (350-353)
-> unneeded: planted void-control validity fixture; table_of (158) and fast_ratio (160, 373) calls -> unneeded: moved to the
E44 C++ analysis, covered by its C++ test and the result field `fast_minus_toolkit` on the planted and complete toolkit
fixtures; realise and census calls (187-188) -> unneeded: the four real fixtures fed to analyze, census asserted from the
result; COLLAPSE test global (331-336) -> unneeded: planted fixtures with own_engine 0. Imports RX.validate (24) and
freeze.load, multiplicity registry (252-253) -> residual_e44.py (retained Python under T4: result schema validation and
the registry family lookup); stats imports (158-159, 267) -> unneeded: hand-written constants. Planted cases: 9 (independent
columns at full resamples, default columns, recorded corpus, collapse contrast, broken control column, crash main-02 and
main-05, all crash, catalog=False, no-duplicates census) plus the 2 toolkit cases and the real-fixture census. T3 and C29:
US3 scenarios 1 and 2.

#### E51 (188 lines, 27 sites; TIMEOUT 600; also in governance.temp_leak)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id` | required | studio_catalog.cpp:172 (HD) | 147 `[]`; missing id -> not_estimable |
| theory fixtures generate `groups.<g>.sha256`, `files` (new) | required | src/cli/studio_theory_fixtures.cpp:213-218 (MG-940) | none |
| theory check `families.<name>`, `.error`, `cadence.chord_map`, `.findings`, `not_applicable[].tick`, `voice.findings` | optional per rule set (absent = family refused) | src/cli/studio_theory.cpp (to cite, MG-940) | 65-74 |
| finding `rule_id`, `evidence`, `subtype`, `voices`, `tick` | required in a finding | to cite | 60; validity.py:147-149 |
| `evidence.iac_reason`, `none_reason` | optional | to cite | `[]`, None |
| theory export-notes exit code and file | required | MG-940 contract 44 | excluded |

Condition 5: 53-54 `manifest[SPLIT]["groups"]`, 165-177 label-file indexing (malformed label file); planted raise case: a
finding without `rule_id` gives exit 5. Residual: PASS set (117, 119), SONG_SEEDS set (79, with SPLIT, RESAMPLES, SONGS) ->
override file; category call (148) -> unneeded: moved to the E51 C++ analysis, covered by its C++ test and per-rule.json;
kappa call (150-152) -> unneeded: planted agreement tables (pe = 1 -> 1.0, no pairs -> NaN/null, the hand 2x2 0.5) fed to
analyze; reference set (142, 145) -> unneeded: planted recorded reference findings (MG-940 keeps the reference in Python and
records its findings as listed run files); `mod.stats.wilson` read (92) -> unneeded: result fields. No residual file.
Planted cases: 6 (perfect product, missing rule vl.voice_crossing, PASS=0 control, commands=False, extra rg. false
positive, blind reference dropping vl.range) plus the two kappa plants of the ruling.

#### E42 (200 lines, 24 sites; TIMEOUT 900)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog | required | studio_catalog.cpp:172 (HD) | - |
| exit code and plan file | required | MG-941 contract 27 | 58 parse_failure |
| `result.genre.used`, `.fallback_announced` | required | src/cli/studio_song.cpp:526, schema 719 | 60-62 `{}`, None, `()` |
| `result.provider.is_mock` | optional (mock and replay only) | studio_song.cpp:363 | 100 False (kept) |
| pair-fields.json (step output) | required | MG-941 contract 6-7 | none |

Condition 5: 86 paraphrase document indexing (malformed paraphrase document), 163 sort on a None rate; planted raise case:
a paraphrase document without `paraphrases` gives exit 5. Residual: RESAMPLES set (150, 161, 163) -> override file; reads
THRESHOLD, RESAMPLES, BRIEFS, EXPLICIT (122) -> describe check; module TEXTS from the briefs (20-25, 35-44) -> unneeded: class
P fixtures pinned by sha256 to the old commit. No residual file. Planted cases: 5 (perfect parser, tempo template
syn_tempo_unit, drop template syn_lex_melody null at 10000, fail main-03-p01 with crash main-05-orig, changed set file
main-07.json). Rulings: US3 scenario 4.

#### E47 (209 lines, 26 sites plus 5 in EP.raw_table_checks; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog | required | studio_catalog.cpp:172 (HD) | 95 |
| envelope `ok`, `error.code` | ok required; error.code optional | studio_core.cpp:469-474 (HD) | 73; 74 `exit N` (kept) |
| `mapping_sha256`, `pairs`, pair `status`, `class`, `size` | required | src/cli/studio_critique_counterfactual.cpp:82 | 108 None; 110 `[]`; 111; 121 |
| pair `reason` | optional | studio_critique_counterfactual.cpp (to cite) | 112 "unknown" (kept) |
| pair `arms` | optional (absent = no arms) | studio_critique_counterfactual.cpp (to cite, MG-941) | 121 `{}` (kept) |
| arm `status`, `mentioned`, `baseline`, `persisted`, `points_away` | required in an arm (old direct index) | studio_critique_counterfactual.cpp (to cite, MG-941) | 125-183 none |

Condition 5: 100, 116 `pin["sha256"]`, 121 `p["class"]`; planted raise case: a pair without `class` gives exit 5.
Residual: RESAMPLES set (82) -> override file; reads (78, 81) -> describe check; `stats.write_raw_table` replacement in
EP.raw_table_checks -> unneeded: planted run without the raw table; `freeze.result_p_problems` (157-162) ->
residual_e47.py (retained freeze.py under T4). Planted cases: 9 (perfect, chance-level, varying MDE, blind, fallback sign
test, broken run with raw-table checks, commands=False, wrong mapping hash, class never found). Pins: frozen-mapping.json
byte-unchanged; `reason` written only on not_estimable and null.

### Key Entities

- **Fixture manifest**, **planted run folder**, **assertion map**, **residual file**, **mutation log**: as defined in
  MG-976 data-model.md and used unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e01|research\.r6_e07|research\.r6_e44|research\.r6_e51|research\.r6_e42|research\.r6_e47|governance\.r7_residual_python)$"` passes, and `governance.temp_leak` still passes with research.r6_e51 listed.
- **SC-002**: 100% of old assertion sites mapped one to one (E01 29, E07 34, E44 42, E51 27, E42 24, E47 26 plus the 5
  raw-table sites on main; never fewer than the E44 T3 count 33); every T3 and ruling assertion kind `exact`.
- **SC-003**: 48 of 48 old planted cases exist as planted fixtures (E01 10, E07 9, E44 9, E51 6, E42 5, E47 9), plus the
  ruling plants (E44 3 C29 cases, E51 2 kappa cases, E42 1 registered-mode refusal); the mutation run shows zero
  disagreements.
- **SC-004**: 6 of 6 entries show the five O10 refusals, the extra/reordered call case, one missing-required-key case and
  one planted raise case.
- **SC-005**: Zero baseline or extra sites in neither a residual file nor an `unneeded` row.
- **SC-006**: Zero committed fixtures from registered mode, the holdout, its backup or the sealed briefs; zero committed
  files with the holdout path text; the FR-014 files byte-identical; zero class I values in any committed file.
- **SC-007**: Zero removed CTest names; zero property differences outside FR-016.

## Assumptions

- **When implementable**: after MG-939 (M3, parked until M1 and C29 land), MG-940 and MG-941 (M4) are merged with their
  entry commands and equivalence reports; after HA (MG-966..969), HB (MG-970..973) and HC (MG-974..975); after M1
  (MG-930..934); and, for E44, after chore C29 items 1-2 (strict census keys and the label rule) are on main.
  Specify..analyze now; implement waits.
- The old side of the mutation run is the old test on the analysis exported at the last revision before the entry's
  migration merged (`mg_evidence equiv export --old-rev`); for E44 the old side includes the C29 Python change.
