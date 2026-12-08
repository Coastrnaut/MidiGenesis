# Feature Specification: Convert the bundle, clean-room, self-check and reproduce harnesses to C++/CTest

**Feature Branch**: `feat/mg-970-973-evidence-harnesses` (group HB; spec directory `specs/970-mg-970-convert-bundle-cleanroom-selfcheck`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-970 (Round 7 group HB): convert the bundle, clean-room, self-check and reproduce
harnesses under tests/r6/pipeline from Python to C++/CTest after their subjects moved to mg_evidence (MG-908, MG-910,
MG-953, MG-954), keeping the twelve CTest names and verdicts, on the HA base (MG-966). Acceptance: equivalence-checklist
section 6 T1, T2, T4 and the OK-line rule."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, acceptance item (h), group row HB and the MG-970
entry. Research acceptance: `docs/lab/paper/v2/equivalence-checklist.md` section 6 (T1, T2, T4, 6.5). Shared base:
`specs/966-mg-966-harness-conversion-base` (group HA, branch `feat/mg-966-969-harness-base`): the converted-test
registration helper with include and link allow-lists, the product-free `tests/harness/` helpers, the assertion-map
format, the mutation-run driver with its property snapshot and comparison, `governance.r7_test_oracle_allowlist`,
`governance.r7_tests_no_holdout_names` and the per-feature `evidence/` folder. This feature uses them and does not
redefine them.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is the recommended reversible lead default.

- Q: Should a converted test run the migrated `mg_evidence` command directly or keep calling evidence.py? → A: `mg_evidence` directly; evidence.py's thin-wrapper form is tested by MG-964, and the old Python harness (calling evidence.py) is the old side of the mutation run.
- Q: When is the mutation run executed relative to deleting the old harness? → A: In the same change, before the deletion: the run is logged with both sides present, the log is committed in `evidence/`, then the old file is deleted; a case whose old side cannot run is `not_run` and fails the run.
- Q: How are values the old test read from the subject module in process (evidence.py `VOLATILE_KEYS`, `ISO`, `ABS` in the volatile-split test) expressed? → A: As hand-written constants copied into the C++ test at conversion time; the map row is kind `equivalent` and states that the source changed from the subject module to a pinned copy.
- Q: How are bundle environment fields that legitimately differ between evidence.py and `mg_evidence` (the `python` field is null in `mg_evidence`) handled? → A: The converted test asserts exactly what the old test asserted (the content part, roots and zip properties); no new assertion on the environment part is added, and any old assertion touching a differing field is an `equivalent` row stating the difference.
- Q: How does the preflight test's planted outbound-probe child run? → A: The C++ test writes the same Python child text to its scratch folder and runs it with `python -I` (a planted Python fixture, T4); it stays on the host (listens on 0.0.0.0, connects to the host's own address) and never contacts another machine.

## User Scenarios & Testing *(mandatory)*

The "users" are the engineers and gate runs that rely on these twelve CTests to guard the evidence pipeline, and the
research reviewer who checks the converted group at merge against section 6 of the equivalence checklist.

### User Story 1 - The bundle and self-check guards keep their verdicts without the Python harness (Priority: P1)

The evidence bundle (canonical zip, verification, volatile split) and the pipeline self-check (preflight, postflight,
planted defects) are guarded today by Python harnesses that call `evidence.py`. After the bundle and self-check logic
moved to `mg_evidence`, the guards become C++ test programs that run `mg_evidence` as a subprocess on the same planted
inputs and judge its output only against hand-written constants and the sha256-pinned fixtures (golden-manifest.json,
planted-report.json, the committed fixture-run folder).

**Why this priority**: the bundle and self-check subjects migrate first (G1, G2), so these five tests can convert
first (six CTests); they also build the shared C++ planted-root helper the rest of HB uses.

**Independent Test**: run the six CTests `governance.r6_bundle_canonical`, `governance.r6_bundle_verify`,
`governance.r6_bundle_volatile_split`, `governance.r6_selfcheck_preflight`, `governance.r6_selfcheck_postflight` and
`governance.r6_selfcheck_planted` on a Release build; each passes with its OK line, and the mutation run shows the old
and new harness failing on every planted case.

**Acceptance Scenarios**:

1. **Given** the committed fixture-run folder, **When** `governance.r6_bundle_canonical` runs, **Then** two bundles of
   the same folder are byte-identical, their content part equals golden-manifest.json, zip entries are sorted, dated
   1980-01-01, stored and mode 0644, JSON content has sorted keys and LF, and the test prints `r6_bundle_canonical: OK`.
2. **Given** each planted bundle damage of the old harness (changed, removed and added entry, edited content root,
   absent file, a text file, a zip without manifest, no argument, an empty folder, odd files), **When**
   `governance.r6_bundle_verify` runs, **Then** each gives the same outcome, mismatch entry and exit code (3, 3, 5, 2)
   as the old harness asserted, and the OK line is printed only when every case matched.
3. **Given** the planted self-check root (E81, E82 after E81, the slot binaries recorded as the planted evidence
   build), **When** the three self-check tests run, **Then** each preflight and postflight check and each of the planted
   defects of planted-report.json is reported failed or passed exactly as the old harness asserted.
4. **Given** a mutation case (a planted input that should fail, or a stand-in subject that prints a wrong verdict),
   **When** the HA mutation driver runs old and new, **Then** both fail and the log names the case and both verdicts.

---

### User Story 2 - The clean-room and reproduce guards keep their verdicts (Priority: P1)

The clean-room comparison (bundle pairs with planted edits, the development clean room on a planted git root) and the
reproduce check (rebuild, planted difference, timing tolerated, wrong build on a planted pipeline root) convert to C++
test programs that run `mg_evidence cleanroom` and `mg_evidence reproduce` as subprocesses, keep all four reproduce
CTest names and the two clean-room names, and judge the reports against compare-golden.json and hand-written constants.

**Why this priority**: these subjects move last in the orchestration chain (OB, MG-953 and MG-954), so they convert
after the bundle tests, but they are part of the same feature acceptance.

**Independent Test**: run `governance.r6_cleanroom_compare`, `governance.r6_cleanroom_planted_diff` and
`governance.r6_reproduce_(rebuilds|planted_difference|timing_tolerated|wrong_build)`; each passes with its OK line; the
mutation log shows both sides failing on every planted case.

**Acceptance Scenarios**:

1. **Given** the bundle pairs built from the fixture-run folder with each planted edit of the old harness, **When**
   `governance.r6_cleanroom_compare` and `governance.r6_cleanroom_planted_diff` run, **Then** the comparison outcome,
   the listed differences and the report equal compare-golden.json and the old assertions, case by case.
2. **Given** the planted pipeline root of the old reproduce harness, **When** each of the four reproduce modes runs,
   **Then** the outcome (reproduced, planted difference found, timing tolerated, wrong build refused) and every listed
   field equal the old harness's expectations, and the OK line appears only on success.
3. **Given** a planted reproduce run whose verdict is a failure, **When** the converted test sees it where an ok verdict
   is expected, **Then** it prints `FAIL` lines, never the OK line, and exits non-zero.

---

### User Story 3 - The conversion is provably equivalent and leaves no gap (Priority: P1)

For every converted file the engineer delivers, in this feature's `evidence/` folder: a one-to-one assertion map, a
mutation case file and log, and T2 property snapshots of main and of the branch. The old Python harness is deleted in
the same change that adds its C++ replacement and this proof, never earlier; a shared Python helper that other Python
tests still import stays.

**Why this priority**: verdict equivalence (T2) and oracle independence (T1) are the group acceptance; without the
evidence the group is returned at merge.

**Independent Test**: `governance.r7_test_oracle_allowlist` passes with the new registrations; the HA map lint passes
on every assertion map; the property comparison between the main snapshot and the branch snapshot reports no
difference for the twelve names.

**Acceptance Scenarios**:

1. **Given** the twelve converted registrations, **When** the allow-list check runs, **Then** each test declares its
   includes and links and none includes an `mg_evidence` source or header or links an `mg_evidence` library.
2. **Given** the assertion maps, **When** the map lint runs, **Then** each map has at least as many rows as the old
   file's assertion sites (section "Assertion inventory") and every new id exists in the new source.
3. **Given** the main snapshot taken after the branch's last `git merge main`, **When** compared with the branch
   snapshot, **Then** name, labels, RUN_SERIAL, timeout, working directory, skip condition and pass condition are equal.

### Edge Cases

- A planted Python child in the old harness (the outbound-probe child of the self-check preflight, written to the
  scratch folder and run with `python -I`; the fixture analyses e81-e87 run by the pipeline): it stays a Python fixture
  run as a subprocess (T4).
- Python is not found at configure time: the converted tests stay inside the same `Python3_FOUND` guard as today, so a
  build without Python does not list them (same skip behaviour as main).
- The old harness rewrites a golden file with `--write-golden`: the converted test keeps no write mode; a golden is
  re-recorded only by a scoped change with its reason, and the pinned file stays byte-unchanged in this feature.
- A shared Python helper is still imported elsewhere: `selfcheck_common.py` (by tests/evidence/registry/oracle.py),
  `test_reproduce.py` (by tests/r6/release/test_release.py, MG-971), `tmpclean.py` and `pipeline_plant.py` (by later
  HB features) stay until their last importer is converted.
- The kill or timeout of a subprocess under load (0xC0000142 start failures): the harness helper's retry rule applies,
  as the old harness retried.
- Chore C31 changes a timeout or RUN_SERIAL on main while the group is open: the T2 snapshot is retaken from main after
  the last `git merge main`; the converted registration follows main.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the twelve CTests (`governance.r6_bundle_canonical`, `governance.r6_bundle_verify`,
  `governance.r6_bundle_volatile_split`, `governance.r6_cleanroom_compare`, `governance.r6_cleanroom_planted_diff`,
  `governance.r6_selfcheck_planted`, `governance.r6_selfcheck_postflight`, `governance.r6_selfcheck_preflight`,
  `governance.r6_reproduce_rebuilds`, `governance.r6_reproduce_planted_difference`,
  `governance.r6_reproduce_timing_tolerated`, `governance.r6_reproduce_wrong_build`) MUST be backed by a C++ test
  program (or a cmake -P script where no compiled code is needed) with the same name, labels, RUN_SERIAL, timeout,
  working directory, skip condition and pass condition as on main at implement time.
- **FR-002**: Each converted test MUST be registered through the HA converted-test helper with its subject
  (`mg_evidence` and the subcommand it checks), its allowed includes and its allowed links; no converted test MAY
  include an `mg_evidence` header or source or link an `mg_evidence` library (T1).
- **FR-003**: Expected values MUST come only from constants written into the test, the sha256-pinned fixtures
  (golden-manifest.json, compare-golden.json, planted-report.json and the files of fixture-run/) or an independent
  test-only reference; no expected value MAY be produced by running the code under test (no round trip). An
  independent test-only reference is code in the test sources (tests/, never src/, include/ or tools/) that implements
  a rule small enough to review line by line (for example the test-only zip reader), never a call to the subject.
- **FR-004**: Each converted test MUST run the migrated subject (`mg_evidence bundle`, `bundle verify`, `selfcheck`,
  `cleanroom`, `reproduce`) as a subprocess on the same planted inputs as the old harness; a planted Python child or
  fixture analysis MUST stay a Python fixture run as a subprocess (T4).
- **FR-004a**: Values the old test read from the subject module in process MUST become hand-written constants in the
  converted test, each an `equivalent` map row naming the change of source.
- **FR-005**: For each converted file, an assertion map in the HA format MUST list one row per old assertion site,
  with a declared count not below the assertion inventory of this spec, kind `exact` or `equivalent` with the
  difference stated; no assertion MAY be dropped or merged.
- **FR-006**: Every planted case and failure fixture of the old file MUST exist in the new test with the same inputs,
  and the planted-failure count MUST be unchanged.
- **FR-007**: A mutation run with the HA driver, executed in the same change before the old file is deleted, MUST cover every planted case plus one inverted condition per assertion
  group of the subject; old and new MUST both fail every mutation case and both pass the baseline; the log MUST name
  each case and both verdicts.
- **FR-008**: The OK-line rule: each converted test MUST print `r6_<name>: OK` only when every assertion held and the
  `mg_evidence` verdict it expected was observed; a failed or missing verdict MUST print `FAIL` lines and exit
  non-zero; each test MUST carry at least one planted failing case proving it does not pass silently.
- **FR-009**: Pinned fixture files under tests/r6/pipeline (golden-manifest.json, compare-golden.json,
  planted-report.json, fixture-run/) MUST stay byte-unchanged (sha256 before and after recorded in the evidence).
- **FR-010**: An old Python harness file MUST be deleted only in the same change that adds its C++ replacement, its
  assertion map and its mutation log; a Python helper still imported by an unconverted file MUST stay.
- **FR-011**: Each converted program that the test-honesty governance check lists MUST carry a reason entry in
  tests/r6/end_user_paths/honesty-reasons.json, and deleted Python file names MUST be removed from it, so
  `governance.r6_test_honesty` keeps passing.
- **FR-012**: The C++ planted pipeline-root helper (the counterpart of pipeline_plant.py) MUST be product-free (only
  the HA helpers and the standard library) and MUST be reusable by MG-971 and MG-973.
- **FR-013**: Converted tests MUST use D, S and P inputs only, never registered mode, out/r6-holdout or its backup;
  they MUST pass `governance.r7_tests_no_holdout_names`; nothing MAY make a provider call or a network connection
  beyond the loopback-and-host probe child of the old preflight test, mg_core MUST stay Qt-free, and no product
  source (src/, include/, tools/) MAY change.

### Key Entities

- **Converted test**: CTest name, C++ program or script, subject command, allow-lists, fixtures, old harness path.
- **Assertion inventory**: per old file, the count of assertion sites by the rule below.
- **Assertion map, mutation case file and log, property snapshots**: per converted file, in `evidence/`.
- **Planted pipeline root**: a scratch git root holding the fixture entries, the fixture analyses, the binaries
  recorded as the planted evidence build, built by the shared C++ helper.

### Assertion inventory (old files, counted on main 2026-12-07)

Rule: every call site of `expect(`, `f.append(`/`fails.append(`, `c.check(`, `c.outcome(`, `self.assert*`, `assert`,
`fail(` or `check(` outside a `def` line. Implement recounts on main at implement time; the declared count of each map
is never below the larger of the two.

| Old file | Sites | CTest |
|---|---:|---|
| tests/r6/pipeline/bundle/test_bundle_canonical.py | 9 | governance.r6_bundle_canonical |
| tests/r6/pipeline/bundle/test_bundle_verify.py | 10 | governance.r6_bundle_verify |
| tests/r6/pipeline/bundle/test_bundle_volatile_split.py | 7 | governance.r6_bundle_volatile_split |
| tests/r6/pipeline/cleanroom/test_cleanroom_compare.py | 11 | governance.r6_cleanroom_compare |
| tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py | 14 | governance.r6_cleanroom_planted_diff |
| tests/r6/pipeline/selfcheck/test_selfcheck_planted.py | 2 (looped over planted-report.json) | governance.r6_selfcheck_planted |
| tests/r6/pipeline/selfcheck/test_selfcheck_postflight.py | 6 | governance.r6_selfcheck_postflight |
| tests/r6/pipeline/selfcheck/test_selfcheck_preflight.py | 11 | governance.r6_selfcheck_preflight |
| tests/r6/pipeline/reproduce/test_reproduce.py | 30 | governance.r6_reproduce_{rebuilds,planted_difference,timing_tolerated,wrong_build} |
| helpers: cleanroom_common.py, selfcheck_common.py, pipeline_plant.py | 0 | (setup only) |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All twelve CTests pass on a Release build:
  `ctest --preset windows-msvc-release -R "^(governance\.r6_bundle_canonical|governance\.r6_bundle_verify|governance\.r6_bundle_volatile_split|governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff|governance\.r6_selfcheck_planted|governance\.r6_selfcheck_postflight|governance\.r6_selfcheck_preflight|governance\.r6_reproduce_.*)$"`.
- **SC-002**: 100% of old assertion sites appear in the assertion maps (100 sites in 9 files), with zero dropped or
  merged rows.
- **SC-003**: 100% of mutation cases fail on both sides and 100% of baseline cases pass on both sides in the logged run.
- **SC-004**: The property comparison of the twelve names between main and the branch shows zero differences, and the
  `ctest -N` list diff shows no name removed.
- **SC-005**: Zero converted tests include or link the code they check (`governance.r7_test_oracle_allowlist` passes)
  and zero name the holdout (`governance.r7_tests_no_holdout_names` passes).
- **SC-006**: The pinned fixture files have identical sha256 before and after the change.

## Assumptions

- The subject of each converted test is the migrated `mg_evidence` command; the converted test calls it directly, not
  through evidence.py (whose thin-wrapper form is MG-964's to test).
- The planted root's setup may use other product commands (for example the freeze writer) when they are not the subject
  of the test; their outputs are never used as expected values.
- MG-966 (HA base) has merged before implement starts; the plan predecessors MG-954, MG-908 and MG-910 gate the
  conversion (each harness family converts only after its subject migrated).
- Python stays available at test time for the old side of the mutation run, the fixture analyses and the probe child.
