# Feature Specification: Gate on Ninja + sccache presets (MG-1202)

**Feature Branch**: `feat/mg-1202-gate-ninja`

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "MG-1202 Gate on Ninja + sccache presets (chore C38 completion): a batch gate can run its
configure, build, test and core steps on the windows-msvc-ninja presets selected by -DGATE_PRESET_FAMILY=windows-msvc-ninja;
the manifest names the preset family; install and cpack stay on the Visual Studio family; a family-parity comparison
fails on any difference in per-test results or pinned-fixture hashes between a VS gate and a Ninja gate of the same
revision."

## Background

- Chore C38 (merged 4011052c1) already resolves the gate's step commands for `-DGATE_PRESET_FAMILY=windows-msvc-ninja`:
  configure, build, test and core-* steps use the Ninja presets inside the MSVC developer environment
  (`cmake -P cmake/msvc_env.cmake -- <command>`); install, stage and cpack stay on `windows-msvc`. CTest
  `governance.cmake_scripts_portable` checks the command list.
- CLAUDE.md slot rules: "Gates move to the Ninja presets only after one batch gate has passed on VS with the Ninja merge
  in place." Precondition met: gate G-R8-10 passed on VS at 280442f82205e9a03d2c0e1e5ad5ff2babd1d645 with the Ninja
  merge in place, all six default steps exit 0, worktree clean (manifest
  `.claude/worktrees/main-merge/.autonomy/evidence/MG-1000/20261212T030308Z/manifest.json`).
- Plan source: the lead's gate-time plan, row 8 (`C:/GIT/MidiGenesis-tmp/gate-time-plan.md`, not in the repository):
  "Windows output unchanged: pins-manifest fixture hashes and golden tests identical between the VS and Ninja gates;
  install/cpack stay on VS".
- Known limitation (build engineer): `cmake/gate.cmake`'s step definitions come from the checkout that invokes it, not
  from the pinned `GATE_COMMIT`. A separate backlog id will make the gate re-run itself from the pinned commit; it is out
  of scope here.

## Clarifications

### Session 2026-12-11

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: Does a test that is "Not Run" or disabled in both runs count as a match? → A: Yes for the per-test parity (FR-006,
  identical results match); no for property-check and golden tests, which must be passed in both (FR-008).
- Q: Is the parity comparison a gate step or a separate command run after both gates? → A: A separate command run by
  the lead after both gates (one gate run cannot see the other's folder); it is not added to the default steps.
- Q: Where does the comparison read the pins manifest and the committed pinned files from? → A: From git at the shared
  source revision in the invoking repository (all worktrees share one object store), never from either run's working
  tree.

### Session 2026-12-23

Repairs of the independent checklist reader (reader ae11, 2026-12-23; decision 446, A3), no questions asked.

- Q: How many planted classes does SC-003 count? → A: 10: per-test result, missing test, test step in one run only, pins
  digest, missing property-check test, golden test not passed, revision mismatch, dirty worktree, failed step, wrong family.
- Q: When does a property-check or golden test fail the comparison? → A: When it ran in only one gate, or did not pass where
  it ran (User Story 2 scenario 4); one that ran in neither is reported as information.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Lead runs a batch gate on Ninja + sccache (Priority: P1)

The lead runs the batch gate with `-DGATE_PRESET_FAMILY=windows-msvc-ninja`, from a checkout at the candidate commit.
Every default step runs on the Ninja presets with the shared sccache, the run passes, and its manifest says which preset
family produced it, so `mg_ledger record` and later readers can tell a Ninja gate from a VS gate.

**Why this priority**: it is the time saving the feature exists for (warm Ninja + sccache builds instead of cold VS).

**Independent Test**: list the commands of a Ninja gate (`GATE_ACTION=commands`) and run a planted gate with a
non-default family; the manifest carries `preset_family`, a default-family manifest does not.

**Acceptance Scenarios**:

1. **Given** a gate run with `-DGATE_PRESET_FAMILY=windows-msvc-ninja`, **When** a step finishes, **Then** the manifest
   has a top-level `"preset_family": "windows-msvc-ninja"` right after `"kind"`.
2. **Given** a gate run without the option (host default family), **When** it writes its manifest, **Then** the keys and
   key order are unchanged from today (no `preset_family` key), so `governance.r6_gate_workflow_manifest_equal` still
   passes.
3. **Given** a run recorded with one family, **When** it is resumed with another family, **Then** the gate refuses
   before any step, naming both families.
4. **Given** the Ninja family, **When** the install, stage or cpack steps are listed, **Then** they name the
   `windows-msvc` family (unchanged from C38).

---

### User Story 2 - Lead proves Windows output is unchanged between VS and Ninja (Priority: P1)

After a Ninja gate passes, the lead runs one family-parity comparison over the VS gate run folder and the Ninja gate run
folder of the same source revision. It passes only when the per-test results of the common test steps are identical,
the pinned-fixture hashes are identical (and equal to the committed content), and every property-check test named in
`tests/fixtures/pins-manifest.json` and every golden test passed in both runs. Any difference fails, naming it.

**Why this priority**: it is the acceptance condition of row 8; without it the switch to Ninja is unproven.

**Independent Test**: planted pairs of run folders: identical pair passes; a pair with one differing per-test result, one
differing pins-digest line, or a missing property-check test fails with that difference named.

**Acceptance Scenarios**:

1. **Given** two passed run folders of the same revision whose test logs list the same tests with the same results and
   whose pins digests match, **When** the comparison runs, **Then** it exits 0 and writes a parity report.
2. **Given** one test that passed in one run and failed or is absent in the other, **When** the comparison runs, **Then**
   it exits non-zero and names the test and both results.
3. **Given** a pins digest line that differs between the runs (or from the committed content), **When** the comparison
   runs, **Then** it exits non-zero naming the file.
4. **Given** a property-check or golden test that ran in only one gate, or did not pass where it ran, **When** the
   comparison runs, **Then** it exits non-zero naming it.
5. **Given** run folders of different source revisions, a dirty worktree, a failed step, or a Ninja-side manifest that
   does not record `windows-msvc-ninja`, **When** the comparison runs, **Then** it refuses, naming the reason.
6. **Given** an older VS run folder without `pins-digest.txt` (such as G-R8-10), **When** the comparison runs, **Then**
   it uses the committed content at that run's revision for the VS side and says so in the report.

---

### Edge Cases

- A test that passed only on the gate's rerun (`--repeat until-pass:2`, listed in known-flaky.txt) counts by its final
  result; the report lists each run's known-flaky tests so a flake on one side only is visible but not a failure.
- Test numbers (`Test #N`) may differ between generators; tests are matched by name only.
- Timings and the order of result lines differ between runs and are ignored.
- A repository without `tests/fixtures/pins-manifest.json` (gate self-test fixtures) writes no pins digest and the
  manifest is unchanged.
- A pins-manifest property-check test outside the default steps (research.r6_e48 is in no default test step at
  280442f82) ran in neither gate: listed, not a failure; it is a failure when it ran in only one gate or did not pass.
- A test step present in only one run (for example test-extended) is reported and fails the comparison: both gates must
  run the same test steps.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A gate run whose preset family differs from the host default family (`windows-msvc` on Windows,
  `linux-gcc` elsewhere, as cmake/host_platform.cmake defines it) MUST record it as a top-level
  manifest key `preset_family` (string) placed right after `kind`; a run on the host default family MUST write the
  manifest with today's keys and order.
- **FR-002**: Resuming a run MUST refuse, before any step, when the recorded family (`preset_family`, or the host
  default when absent) differs from the family of the resuming invocation.
- **FR-003**: Install, stage, cpack and zip-check MUST keep using the `windows-msvc` family when the gate family is
  `windows-msvc-ninja` (C38 behaviour, kept under test).
- **FR-004**: When all requested steps have passed and the executing checkout has `tests/fixtures/pins-manifest.json`,
  the gate MUST write `pins-digest.txt` in the run folder: one line `<sha256>  <path>` per file listed in the pins
  manifest, as found on disk after the run (hashed with CRLF line ends read as LF, since a worktree file's line ends
  depend on when git wrote it, not on the build), sorted by path, with `MISSING` in place of the hash for an absent file.
- **FR-005**: A family-parity comparison MUST take a VS run folder and a Ninja run folder and refuse unless both
  manifests have the same `source_revision`, `worktree_dirty` false, every step exit code 0, the VS side's family
  `windows-msvc` (recorded or default) and the Ninja side's recorded family `windows-msvc-ninja`.
- **FR-006**: The comparison MUST require the same set of test steps in both runs and, for each, identical sets of test
  names with identical final results (a result such as "Not Run" that is the same in both runs matches); any difference fails and
  is named (test, step, both results). The comparison is a separate command run after both gates, not a gate step.
- **FR-007**: The comparison MUST require both pins digests to be identical to each other and to the committed content
  of the pinned files at the source revision; a run folder without `pins-digest.txt` uses the committed digest for that
  side, labelled in the report.
- **FR-008**: The comparison MUST require every `property_check.test` named in the pins manifest (read from git) at the source revision
  and every test whose name contains `golden` to be passed in both runs' test steps when it ran in either;
  a named test that ran in neither gate (for example one in the extended tier, which the default steps do not run) is
  listed in the report as not run in either gate and is not a failure.
- **FR-009**: The comparison MUST write a plain-text report (`family-parity.txt` in the Ninja run folder by default, or
  a given path) listing the inputs, each check's result and every difference, and exit 0 only when all checks pass.
- **FR-010**: The comparison MUST use standard CMake and git only (portable rule of cmake/gate.cmake), read no holdout
  path, and write nothing outside its report and a temporary folder it removes.
- **FR-011**: The documentation MUST state that a Ninja gate is invoked from a checkout at the candidate commit (the
  gate's steps come from the invoking checkout), give the exact Ninja gate command and the parity command, and cite the
  G-R8-10 precondition.
- **FR-012**: New CTests MUST cover FR-001..FR-009 and FR-013 with planted inputs (no real build), including a negative case for
  each refusal and difference class.
- **FR-013**: The recorded-gate check (`mg_repo_check gate-evidence`, CTest governance.gate_evidence) MUST accept a
  manifest that records `preset_family` `windows-msvc-ninja` when its required steps ran the matching
  `windows-msvc-ninja*` presets, matching its test logs against the `ctest -N` lists of the same-named VS presets (the
  test names are the same), and MUST report a finding for a manifest that records another family or whose Ninja-family
  steps ran VS presets. Manifests without the key are checked exactly as today.

### Key Entities

- **Gate run folder**: `.autonomy/evidence/<feature>/<run id>/` with manifest.json, step logs, known-flaky.txt and now
  pins-digest.txt.
- **Preset family**: the configure/build/test preset prefix a gate used (`windows-msvc`, `windows-msvc-ninja`, ...).
- **Pins digest**: sorted sha256 list of the files named in tests/fixtures/pins-manifest.json after a run.
- **Parity report**: the comparison's verdict and differences.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A Ninja batch gate passes all six default steps and its manifest names `windows-msvc-ninja` (lead's gate).
- **SC-002**: The parity comparison over the G-R8-10 VS run and the Ninja run of the same revision reports zero
  differences in per-test results (all tests of test-release and core-test-release) and zero pinned-file differences.
- **SC-003**: Each of the 10 planted classes (per-test result, missing test, test step in one run only, pins digest,
  missing property-check test, golden test not passed, revision mismatch, dirty worktree, failed step, wrong family) makes
  the comparison fail: 10 of 10.
- **SC-004**: Default-family manifests are unchanged: the existing manifest key-order test passes unmodified.
- **SC-005**: Install and cpack step commands under the Ninja family name the VS family: 2 of 2.
- **SC-006**: The recorded-gate check accepts a planted Ninja-family manifest with Ninja step commands and refuses 2 of 2
  planted negatives (Ninja family with VS step commands; an unknown family).

## Assumptions

- The lead's VS gate G-R8-10 and the Ninja gate are compared on the same revision; when the Ninja gate's candidate is a
  later revision, the lead runs a VS gate on it first or compares revisions with the same tree (out of scope: tree
  equivalence is not proven by this feature, the comparison refuses different revisions).
- `mg_ledger record` and `mg_ledger validate` read named manifest keys only, so the extra key needs no ledger change;
  `mg_repo_check gate-evidence` checks the step commands by preset name and needs FR-013.
- "Golden test" means a CTest whose name contains `golden`; the full per-test parity covers every other golden-file
  comparison test as well.
- The gate's own self re-run from the pinned commit is a separate backlog id.
