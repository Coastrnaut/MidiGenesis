# Feature Specification: Convert the in-process entry tests e48, e49, e39, e50, e56 and e58 to fixture-fed CTest tests

**Feature Branch**: `feat/mg-976-979-entry-tests-1` (group HD; spec directory `specs/979-mg-979-convert-entry-tests-e48-e49-e39-e50-e56-e58`)

**Created**: 2026-12-07

**Status**: Implementing on `feat/mg-978-979-entry-tests` (slot 5), cut from main 1b2de14e7 (refined 2026-12-08)

**Input**: User description: "MG-979 (Round 7 group HD): convert the in-process entry tests e48, e49, e39, e50, e56 and e58 to
fixture-fed CTest tests (round7-plan.md MG-979). Predecessors MG-940 (M4), MG-942, MG-943, MG-944 (M5), MG-967..MG-975
(HA, HB, HC); C29 item 3 and C35 for E39."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md` (group row HD, the MG-979 entry). Research acceptance:
`docs/lab/paper/v2/equivalence-checklist.md` section 1 conditions 5, 9 and 10, section 5 row O10, section 5.5 and section 6
(T1, T2, T3, T4, 6.4 conditions 1-3). Residual baseline: `docs/lab/round7/residual-python-baseline.md`. Shared base used
and not redefined: MG-966 and MG-975 (as in MG-976). Group conventions are those of MG-976
(`specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43`); each is restated here as a requirement of this feature.
Entry commands: MG-940 (E48, E49), MG-942 (E39), MG-943 (E50), MG-944 (E56, E58). Lead rulings (ROSTER): E48 load_stored
and residual list; E49 n=300 and off-list fuzz seeds; M5 OverflowError, override refusal and recording; C29 item 3; C35.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default (conservative where a no-peek or registration rule
is involved).

- Q: Where do the real-binary dry runs go, and why does E39 get no dry-run name? → A: The five that run the studio go to
  `research.r6_eNN_dry_run` under `if(TARGET midigenesis_ws)` (runner subprocess, T4; skip reason keyed in
  `tests/honesty-reasons.json`); E39's runner dry run calls no studio binary, so it stays a block of `research.r6_e39`
  (no new name, no Qt); the FAIL_REGULAR_EXPRESSION is a declared addition (FR-016).
- Q: How is the old raise record compared with the new one, including E50's statistic failure? → A: Outcome, unit class
  and technical-failure attempt must match; only the type name in `analysis_error:<Type>` differs (old OverflowError on the
  planted raise, new `studio.stats.oracle_error` through the C++ throw), declared per entry in the equivalence report.
- Q: How can E49 satisfy "fuzz seeds not on any registered seed list" when its call seeds derive from the non-overridable
  SEED0 20261203? → A: Real-shaped fuzz fixtures are captured by direct studio calls with off-list seeds; P fixtures reuse
  that content under the analysis's argv seeds (labelled with their base fixture); a check refuses any fixture manifest row
  whose capture seed is on `run_seeds`; the overlap is reported to the lead and never fixed here.
- Q: How is the E58 dry run bounded when N_SEEDS is not overridable? → A: Through a one-seed runner seed list; the analysis
  takes the first min(N_SEEDS, available) seeds, so n_units 1 and the old dry-run assertions hold without an override.
- Q: What if C29 item 3 or C35 is not on main when E39 is implemented? → A: E39 waits (only E39, moved to MG-979b if the
  wait would hold the group); its C29 and C35 plants are never asserted against behaviour main does not have.

## Implementation notes on main 1b2de14e7 (refinement 2026-12-08, reversible lead decisions)

These notes take precedence over the pre-spec text where they differ; they change layout or mechanism, not what is
tested. They are the same as MG-978's notes (spec section of the same name), restated:

- **Predecessors and divergence**: MG-940, MG-942, MG-943, MG-944, C29, C35 and MG-967..975 are merged on main. MG-970
  is still in progress in slot 3 with its shared helpers on main; nothing here needs more of it (lead decision). MG-976
  is not on main; its conventions are the ones restated here. MG-944's T013 waits on the X38 corpus regeneration: E56 and
  E58 use only planted and synthetic recorded runs (the old tests' synthetic corpora), never X38 data.
- **Recorded inputs** under `tests/r6/eNN/recorded/` (`cases/`, `blobs/`, `manifest.json`; byte-exact, `-text`), class
  P runs recorded by the entry's step list from the old test's simulated studio in its equivalence harness, machine
  paths written as `@RUN@`, `@WORK@`, `@SRC@`. `tests/r6/e39/controls/` and `tests/r6/e48/stored-fact-map.json` stay
  unchanged and are read in place.
- **Shared code** `tests/r6/r7/entry_cases.{h,cpp}` (library `r7_entry_cases`); assertion maps
  `specs/<feature>/evidence/test_eNN.assertion-map.md`.
- **Condition 5 record**: the MG-943/MG-944 test-mode hook (`__raise`, dry only) gives exit 1 `entry.analysis_error`
  "<Type>: ..."; a reply without a required key gives exit 5 `entry.validation.missing_key` naming the file.
- **O10 refusals**: a technical-failure record (`recorded.<reason>`) or exit 7 `entry.refused.recorded.<reason>`, as the
  entry reads the input (MG-975 kit).
- **Residual**: residual_e48.py stays (retained `load_stored` pin and file-assembly helpers, T4); the other entries have
  none.
- **Mutation run** as MG-978: tree copy of the old test with one planted literal changed or the oracle analysis copy
  with one constant changed, against `--case-alias` / `--plant-override` on the converted test
  (`tests/r6/r7/entry_mutation_run.cmake`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each entry is tested against its C++ analysis with recorded files, not a fake studio (Priority: P1)

Each of the six tests today loads `scripts/experiments/eNN/analysis.py` in process with a fake studio class and planted
Python callables. After the conversion each builds run folders from pinned fixture files, runs `mg_evidence entry analyze`
(with `--root` and `--stage` where the entry defines stages: E39 full, E50 seed/reachable/full with `--code`, E56 and E58
plan/full) and, for E48, `entry step --entry E48 --step stage1`, as subprocesses, and checks result, records and exit code.
No studio process runs in the fixture-fed part.

**Why this priority**: the owner's "Convert all 41, scheduled last"; the old harness cannot stay once the Python analysis
is removed.

**Independent Test**: `ctest --preset windows-msvc-release -R "^research\.r6_e(48|49|39|50|56|58)$"` prints each OK line.

**Acceptance Scenarios**:

1. **Given** the pinned real-shaped fixtures and a run folder with a same-run manifest, **When** analyze runs, **Then** the
   result fields the old test asserted have the same values and the test prints `r6_eNN: OK checks=<n>`.
2. **Given** each old planted case as a planted fixture file, **When** the test runs, **Then** each gives the old record,
   and the planted-case count equals the old count.
3. **Given** E50's staged calls (seed, reachable, full per code) and E48's stage1 step, **When** the test runs, **Then**
   each stage is fed only the files recorded up to that stage, in the step-list order (row O10).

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

T3 for E39 (19), plus the rulings for E48, E49, E50 and E39 (C29 item 3, C35).

**Why this priority**: these guard frozen entries and lead rulings.

**Independent Test**: the assertion maps list every T3 and ruling assertion as kind `exact`; the mutation run shows each
failing under its inverted condition in old and new.

**Acceptance Scenarios**:

1. **Given** the E39 map, **When** reviewed, **Then** raw.json (`mg.multiverse.raw/1`) with its sha in raw_tables (old
   124-127), a missing raw table gives mixed (old 126, 137-141), the fragile and robust controls (old 118-121, 170-172) and
   the 216 rule (old 105-109, 124-125, 131-132) are `exact`; the 512-sampling half of the rule and the 8-of-17 coverage
   (C13) have no old assertion and are new exact checks against the merged MG-942 contract.
2. **Given** a planted E39 raw table with 3 zero pairs, **When** the test runs, **Then** `zero_differences` is 3 (C29 item
   3); **Given** a planted E32 manifest that declares its table not representable with a reason, **Then** E39 lists E32 as
   mixed, and **Given** the same manifest without the reason, **Then** E39 gives not_run for E32 (C35).
3. **Given** the E48 map, **When** reviewed, **Then** `load_stored` is unchanged by hash (its source sha256 pinned in the
   test) and every logic piece that stays Python is on the residual-Python list with its reason.
4. **Given** the E49 reduced case, **When** the test runs, **Then** TARGET 300 and MAX_CASES_PER_CALL 100 come from the
   override file, and no committed fuzz fixture was captured with a seed on a registered seed list
   (`tests/fixtures/r6/manifest.json` `run_seeds` 20261203..20261212).
5. **Given** an E50 planted raising statistic, **When** analyze runs, **Then** the record is not_run with an
   `analysis_error` reason (old side OverflowError); **Given** a registered-mode run with any override (including input
   seeds), **Then** it is refused (exit 7 `entry.refused.overrides_registered`); the same planted refusal exists for E39,
   E56 and E58 (E56 and E58 have no overridable constant, so any override is refused); **Given** a test-mode override
   (E50 and E39), **Then** the `overrides` block is written into result.json and the run manifest.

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

- Five old tests (E48, E49, E50, E56, E58) have a real-binary dry run: each becomes `research.r6_eNN_dry_run`, registered
  only `if(TARGET midigenesis_ws)`, calling the runner as a subprocess (T4) with the old dry-run assertions. E39's runner
  dry run calls no studio binary and stays a block of the converted program (runner subprocess, no Qt), so E39 gets no new
  name. The old dry runs bound the run by editing the analysis source; the new ones bound it through `--test-overrides`
  with overridable constants (E48 LIMIT; E49 TARGET, MAX_CASES_PER_CALL; E50 MAX_CODES, RESAMPLES; E39 RESAMPLES) or, for
  E58 (N_SEEDS not overridable), through a one-seed runner seed list, so the analysis takes the first min(5, 1) seeds.
- E50 McNemar: the Python `stats.mcnemar_exact` cannot raise OverflowError on real inputs (integer true division); the
  planted raise uses the MG-942 R8 test-mode throw hook or a P input, and the finding goes to the lead.
- E49's analysis derives call seeds from SEED0 20261203 (not overridable), which overlaps the registered list; real-shaped
  fuzz fixtures are captured by direct studio calls with off-list seeds and used as the base content of P fixtures whose
  recorded argv carries the analysis's seeds; the overlap is reported to the lead.
- E48: `load_stored` stays Python unchanged (stored_subset import path); `stored_facts`, `item_text` and the stored arm
  stand-in stay Python as file assembly (MG-940 W5).
- Holdout path text appears in the old E48 docstring: the converted files never contain it.
- Pinned committed fixtures stay byte-identical: tests/r6/e39/controls/robust.json (sha256 a43cc4f7...4326c) and
  fragile.json (0ed0399d...1fae), tests/r6/e48/stored-fact-map.json.
- Keys always written whose old default therefore never applies on real output are still listed (condition 10) and their
  defaults kept only where the emitter can omit them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the six tests MUST become a fixture-fed test that runs the entry's C++ commands (`mg_evidence entry
  analyze --entry ENN --run DIR [--root DIR] [--stage NAME] [--code C] [--mode M] [--test-overrides FILE]`, and `entry step
  --entry E48 --step stage1 --run DIR`) on run folders built from committed fixtures, with no studio process in the
  fixture-fed part.
- **FR-002**: Fixture-fed MUST mean: every recorded file fed is hashed and listed in the run folder's manifest (path,
  sha256, argv, exit code, run id) by the MG-975 kit, and every committed fixture is listed in
  `tests/r6/eNN/fixtures/manifest.json` (path, sha256, class D/S/P/I, origin). The analysis MUST refuse unlisted files and
  hash mismatches; each converted test MUST plant the five O10 refusal cases and one extra and one reordered call.
- **FR-003**: Non-planted fixtures MUST be real studio outputs on D inputs (tests/fixtures/mgl/, tests/fixtures/album/,
  dev MGL documents) or S inputs, or I intermediates (per-unit tables, raw tables, recorded-corpus cells; never an
  outcome), appended to `tests/r6/r7/recorded-fixtures.json` with their regeneration command; at least one real-shaped
  fixture per studio call kind an entry reads (condition 9). E39 reads only result files, raw tables and registries (no
  studio call): its real-shaped inputs are the committed controls plus raw tables written by the converted entries on D
  inputs.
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
  (run_experiment.py:1503-1507). New: exit 5 (missing key or key type) or 7 (refusal), or `studio.stats.oracle_error` for
  a raising statistic, the runner's technical-failure attempt and the same `not_run` unit class; the type name in the
  reason is the only declared difference. One planted raise case per entry.
- **FR-008 (OK-line rule)**: Each converted test prints `r6_eNN: OK checks=<n>` only on a full pass and `FAIL <id>:
  <message>` per failed check; the CTest entry keeps PASS_REGULAR_EXPRESSION and adds FAIL_REGULAR_EXPRESSION
  `FAIL [A-Za-z0-9_.-]+:`; planted failing cases show the OK line suppressed in the mutation run.
- **FR-009 (T1)**: Registered with `mg_r7_converted_test()`; links only `mg_test_harness`, includes only tests/harness
  headers, runs `mg_evidence` as a subprocess; never includes or links the entry's C++ analysis or the statistics module.
  Expected values are hand-written constants or sha256-pinned fixtures; constants the old tests read from the module are
  compared against `entry describe` output.
- **FR-010 (T2)**: Same CTest names (`research.r6_e48`, `research.r6_e49`, `research.r6_e39`, `research.r6_e50`,
  `research.r6_e56`, `research.r6_e58`), LABELS research, TIMEOUT (E48 600, E49 600, E39 1800, E50 1800, E56 900, E58 600),
  no PROCESSORS, no RUN_SERIAL, working directory and pass pattern; a one-to-one assertion map per old file in this
  feature's `evidence/` before deletion, never fewer assertions than the old count on main.
- **FR-011 (T3)**: The assertions of US3 are kind `exact`; one that cannot be copied exactly stays in a residual file.
- **FR-012 (residual)**: Residual file: residual_e48.py (stored_facts, item_text, stored arm stand-in and the load_stored
  source pin; T4, the helpers stay Python). An entry with a residual site has `tests/r6/eNN/residual_eNN.py` from the
  MG-975 template, run as `python -I` subprocess whose OK line the test requires, reading constants only through
  `mg_evidence entry describe`. Every baseline and extra site of the annex is in the residual file or in an `unneeded` row
  naming the mechanism (override file, planted input, the moved logic's own C++ test, a describe check, or "speed only,
  registered value used").
- **FR-013**: The old tests stay as the oracle until old and new verdicts are identical on the same inputs (mutation run);
  each old file is deleted only in the change that adds the replacement with the proof.
- **FR-014 (registration freeze)**: No change to `scripts/experiments/frozen.json`, the files it pins,
  `scripts/experiments/multiplicity_registry.json`, `scripts/experiments/validated_methods.json`,
  `tests/r6/e39/controls/robust.json` and `fragile.json`, `tests/r6/e48/stored-fact-map.json`,
  `tests/fixtures/r6/manifest.json`, `tests/r6/mgl/taxonomy/taxonomy.json`, or the deviation-log registration rows of
  `docs/lab/paper/v2/deviation-log.md`; `freeze --check` prints OK before and after.
- **FR-015 (Qt guard)**: Test parts that need midigenesis_ws are registered only inside `if(TARGET midigenesis_ws)`: the
  five dry runs become `research.r6_eNN_dry_run` (runner subprocess, T4, old dry-run assertions). The fixture-fed tests,
  including the E39 runner block, need no Qt target.
- **FR-016 (declared property changes)**: Only: the added FAIL_REGULAR_EXPRESSION, the five new `_dry_run` names (added,
  never replacing) and the command change; listed in the props-compare allowed file.
- **FR-017 (O10 order)**: E50 stages and E48 stage1 are fed per stage in step-list order; E49, E39, E56 and E58 call
  analyze after their steps as the step lists do.
- **FR-018**: Inputs D, S and P only; no provider or paid call, no network connection, no registered-mode run (registered
  mode appears only as planted refusals); mg_core stays Qt-free; no change under src/, include/ or tools/.
- **FR-019 (estimates)**: 2.50 h in total (E39 0.55 h, E49 0.50 h, E48 0.45 h, E50 0.40 h, E58 0.30 h, E56 0.30 h); a part
  found to push the feature over 3 h is split by rule 7 (E39 first, into MG-979b).

### Entry annex (conditions 10 and 5, residual sites, T3, planted cases)

Sources: old tests and analyses on main 92e93de18; MG-940 contract (branch feat/mg-940-941-migration-wave4), MG-942..944
contracts (branch feat/mg-942-944-migration-wave5). "HD" = located by HD; "to cite" = the predecessor contract leaves the
line open (FR-006). No analysis.py of the six has an explicit `raise`, `sys.exit` or `assert`. Site counts use the rule of
lines with `expect(`, `assert ` or `check(` (the fake-studio stub and its call-shape asserts are mapped as `unneeded: fake
studio removed`).

#### E48 (180 lines, 23 sites; TIMEOUT 600)

| Key (condition 10) | Class | Emitter | Old silent default (analysis.py) |
|---|---|---|---|
| catalog `result.commands[].id` | required | studio_catalog.cpp:172 (HD) | 245 `[]` |
| critique check `result`, `matches[].label` | required on success | to cite (MG-940 contract 45) | 62 `{}`; 67, 165, 188, 214 `[]` |
| critique check `error.code` | optional | studio_core.cpp:472 (HD) | 60 `exit N` (kept) |
| `matches[].fact_id` | optional | to cite | 167 None (kept) |
| critique run `result.report.findings`, finding `value`, `metric`, `bar`, `bars` | report required; finding keys optional | to cite (contract 46) | 201 `{}`; 203 `[]`; 204 skipped; 206 `1` (kept) |
| consistency `result`, `totals`, `repeat_identity.identical`, `pairs`, `totals.unchanged`, `.flips` | required | src/cli/studio_critique_consistency.cpp:91-97 | 229-235 `{}`, False, 0 (exit 5 on planted missing keys, MG-940 W9) |

Condition 5: 41 set-manifest json, 97-104 statement keys, 183 fact keys, 206 `int(bar)`; planted raise case: a consistency
fixture without `totals` gives exit 5. Residual: item_text (146), stored_arm (142), stored_facts (134) -> residual_e48.py
(file assembly stays Python, MG-940 W5); reads RECALL_BAR, FALSE_FLAG_BAR, SONGS, SEEDS, LIMIT, FACT_MAP, STORED_DIR (82-83,
132-133) -> describe check; LIMIT source edit (159-161) -> override file in the dry run; load_stored -> residual_e48.py
source sha256 pin (unchanged by hash, ruling). Planted cases: 9 (perfect checker, contradiction-blind, over-flagging 3%,
missing commands, manifest mismatch, stored_facts conversion, stored arm stand-in, item_text, import ban -> T1 allow-list).

#### E49 (213 lines, 33 sites; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog | required | studio_catalog.cpp:172 (HD) | 137 |
| fuzz `finding_list`, finding `index`, `stage`, `kind`, `cases` | required | src/cli/studio_mgl.cpp:380-382 (MG-940) | 83 `[]`; 84-86 unclassified; 96, 115 0 |
| `valid`, `invalid`, `production_coverage`, `alternative_coverage` | optional (grammar and uniform only) | studio_mgl.cpp:201-206 | 117-122 absent (kept) |
| `parsed`, `compiled`, `refused` | optional (bytes only) | studio_mgl.cpp:178-180 | 117-122 absent (kept) |
| roundtrip `properties`, `id`, `outcome`, `reason` | required | studio_mgl.cpp:392-393 | 165 `[]`; 171 |

Condition 5: 98 `res["cases"]`, 167 unknown roundtrip id; planted raise case: a roundtrip property without `outcome`
gives exit 5. Residual: seed_documents (126, 188) -> unneeded: the step list writes `seed_documents` into steps.json (MG-940
W6), asserted from the planted steps.json; reads TARGET, SEED0, MAX_CASES_PER_CALL, UNMEASURED, DEVIATIONS (124, 152, 202)
-> describe check; TARGET source edit (98-99) -> override file. No residual file. Planted cases: 15 (clean, six planted kinds
on grammar call 7, uniform unsanitized, expectation misses, bytes timeout, bytes crash, zero-case arm, missing roundtrip,
roundtrip P2 failed, roundtrip exit 4) plus the n=300 reduced case of the ruling.

#### E39 (221 lines, 25 sites; TIMEOUT 1800; no studio binaries)

| Key (input file) | Class | Writer | Old default |
|---|---|---|---|
| validated_methods `methods.cluster_bootstrap_ci.status`, `min_clusters` | optional | MG-942 contract 29 | 218-219 |
| controls `raw`, `frozen_estimate`, `expected_label` | old defaults kept | committed controls | 222-227 `{}` |
| registry `families.*.members` | old default kept | multiplicity_registry.json | 171-175 `{}`, `[]` |
| manifest `raw_tables.not_representable` | optional | run_experiment.py raw_tables() (to cite) | 185 |
| result.json `outcome` | required | runner | 192 (absent keeps old reason) |
| result.json `primary.estimate`, `primary.p_raw`, `raw_tables."raw.json"` | optional | runner | 192, 198, 213 |
| raw `schema`, `preregistered`, `skipped`, `reference`, `rows`, row `values/status/unit` | written on every path | scripts/experiments/stats.py:1454, 1421 (MG-942 R2) | 88 `[]`; 100; 137-149 `[]` |
| raw `failure_value` | optional | stats.py | 106 |
| family table `families[].members[].id`, `adjusted_p` | optional (absent table = missing) | MG-942 contract 30 | 253, 256 |

Condition 5: 154 `abs(frozen)` without frozen_estimate, 160 non-finite JSON, 253 `m["id"]`; planted raise case: a control
without `frozen_estimate` gives the not_run record. Residual: RESAMPLES set (110 on main, 101 in the baseline) -> override
file; reads RESAMPLES, LEVELS (105-109) -> describe check; run_experiment.Run.raw_tables calls (183-187) -> unneeded: runner
block of the program (T4 subprocess) with planted manifests; freeze.result_p_problems (155) -> unneeded: the C++ result
check through the runner block. No residual file. Planted cases: 6 scenarios (main planted root with 11 primaries and 2
controls, swap root, empty registry, raw_tables declared, none, listed) plus the ruling plants (3 zero pairs, E32 with and
without reason). T3: US3 scenario 1.

#### E50 (225 lines, 30 sites; TIMEOUT 1800)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| catalog `commands[].id` | required | studio_catalog.cpp:172 (HD) | 160 |
| diagnostics --list `codes[].code`, `.severity` | required | src/mgl/diagnostic_census.cpp (to cite) | 172-173 `[]` |
| `codes[].stage` | optional | diagnostic_census.cpp (to cite) | 98 None (kept) |
| --explain `entry`, `example_kind`, `example` | optional | diagnostic_census.cpp:745 | 76-78 not_seedable (kept) |
| validate `diagnostics[].severity`, `.code` | required | src/cli/studio_mgl.cpp (to cite) | 57-58, 91 |
| validate `diagnostics[].fixes` | optional (omitted when empty) | studio_mgl.cpp:75 | 97 `[]` (kept) |
| `fixes[].edits[].start`, `.end`, `.replacement` | required in a fix | mgl::fixesToJson (to cite) | 65-66 |
| repair `errors_after`, `outcome` | required | studio_mgl.cpp:289, 318 (schema 413) | 203-204 |
| repair `reply_sha256` | optional (omitted when errors_before = 0) | studio_mgl.cpp:316 | 206 None (kept) |

Condition 5: 66 `e["start"]`, 173 `c["code"]`, 80 `entry["example"]`, McNemar (151, no natural overflow); planted raise
cases: an edit without `end` gives exit 5, and the planted raising statistic gives the oracle-error record (ruling).
Residual: RESAMPLES set (152) -> override file; MAX_CODES source edit (104-105) -> override file; reads MIN_CODES, MDE, ARMS,
RESAMPLES, TAXONOMY, DEVIATIONS (140, 150, 207, 215) -> describe check; `stats.write_raw_table` replacement through
EP.raw_table_checks -> unneeded: planted run without the raw table. No residual file. Planted cases: 10 (default, varying
code means, null, contrary, n=24, missing repair command, drops with an unreachable code, crash with worse outcome, C13
raw-table scenario, method-gate fallback).

#### E56 (260 lines, 27 sites; TIMEOUT 900; converts whole)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| recorded corpus cells `id, arm, provider, label, prompt, seed, reason, grade, status, plan_file` | required | corpus census, MG-913 | 136-156 none |
| cell `shares_plan_with`, `plan_sha256_ok` | optional | MG-913 | 97 `""`; 186 |
| snapshot `result.sha256`, `result.written` | required on --out | src/cli/studio_core.cpp:327-331 | 58-62 |
| adherence `plan_vs_brief.tempo/metre.pass` | required on --brief | src/analysis/brief_adherence.cpp:687-690 | 43 False when missing |
| adherence `realised_key.key`, `declared_key` | required | brief_adherence.cpp:735, 740 | 44-45 None |
| critique-loop `refinement` | required on the a1 path | src/evolution/lab_commands.cpp:509 | 104 `{}` on nonzero exit (kept) |
| refinement `initial`, `final`, `improvement`, `accepted` | required when refinement is present (old None led to a TypeError at 115) | lab_commands.cpp searchRunJson (to cite) | 111-112 None |

Condition 5: 115 `final - initial` with None, 143 sidecar key; planted raise case: a refinement without `final` gives
exit 5. Residual: none (baseline "none"); corpus helper calls key_met and brief_targets (178-188) -> unneeded: MG-913 corpus
commands with their own C++ tests and the planted cells. Planted cases: 6 (default, wrong_key, P005 failed, refuse, crash,
sources absent).

#### E58 (214 lines, 25 sites; TIMEOUT 600)

| Key | Class | Emitter | Old default |
|---|---|---|---|
| recorded corpus cells `plan_file, midi_sha256, grade, reason, status` | required | MG-913 | 97-143 none |
| cell `requests`, `repairs` | optional | MG-913 | 140-141 0 (kept) |
| metrics `result.values` | required on exit 0 | to cite (MG-944 U6) | 126 `{}` on nonzero exit (kept; not a missing-key path) |
| adherence `score_vs_plan.<field>.pass` | required object, pass may be null | brief_adherence.cpp:813 | 59-61 None filtered |

Condition 5: 102 grammar keywords, 108-118 cell keys, 151 `by_id[i]`; planted raise case: a cell without `midi_sha256`
gives exit 5. Residual: variance_split call (177) -> unneeded: moved to the E58 C++ analysis (pyRound6 and 9-place
rounding), covered by its C++ test and planted cells giving the drift cases; reads N_SEEDS, CAUSES, NOT_TESTABLE (138) ->
describe check; N_SEEDS source edit in the dry run -> one-seed runner seed list (Edge Cases). No residual file. Planted
cases: 6 (default, drift A cause a, drift C cause b, drift B unexplained, sources absent, crash) plus the direct
variance_split case as planted cells.

### Key Entities

- **Fixture manifest**, **planted run folder**, **assertion map**, **residual file**, **mutation log**: as defined in
  MG-976 data-model.md and used unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `ctest --preset windows-msvc-release -R "^(research\.r6_e48|research\.r6_e49|research\.r6_e39|research\.r6_e50|research\.r6_e56|research\.r6_e58|governance\.r7_residual_python)$"` passes.
- **SC-002**: 100% of old assertion sites mapped one to one (E48 23, E49 33, E39 25, E50 30, E56 27, E58 25 on main; never
  fewer than the E39 T3 count 19); every T3 and ruling assertion kind `exact`.
- **SC-003**: 52 of 52 old planted cases exist as planted fixtures (E48 9, E49 15, E39 6, E50 10, E56 6, E58 6), plus the
  ruling plants (E39 4, E49 1, E50 3, E56 1, E58 1); the mutation run shows zero disagreements.
- **SC-004**: 6 of 6 entries show the five O10 refusals, the extra/reordered call case, one missing-required-key case and
  one planted raise case.
- **SC-005**: Zero baseline or extra sites in neither a residual file nor an `unneeded` row.
- **SC-006**: Zero committed fixtures from registered mode, the holdout, its backup or the sealed briefs; zero committed
  fuzz fixtures captured with a registered seed; zero committed files with the holdout path text; the FR-014 files
  byte-identical.
- **SC-007**: Zero removed CTest names; zero property differences outside FR-016.

## Assumptions

- **When implementable**: after MG-940 (M4) and MG-942, MG-943, MG-944 (M5) are merged with their entry commands and
  equivalence reports; after HA (MG-966..969), HB (MG-970..973) and HC (MG-974..975); after M1 (MG-930..934); and, for E39,
  after chores C29 (item 3, the zero_differences test) and C35 (E32 not-representable declaration) are on main (if late,
  E39 alone moves to MG-979b).
  Specify..analyze now; implement waits.
- The old side of the mutation run is the old test on the analysis exported at the last revision before the entry's
  migration merged (`mg_evidence equiv export --old-rev`); for E39 the old side includes the C29 and C35 Python changes.
