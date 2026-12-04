# Feature Specification: RP-172 Python check profile

**Feature Branch**: research/paper (no new branch)
**Feature directory**: specs/rp-172-python-check-profile
**Created**: 2026-12-03
**Status**: Draft
**Input**: Research ledger feature RP-172. Profile the slowest Python governance, docs and policy checks that RP-166 found (top 15 of the MG-638 test-release log, governance.threat_model, governance.owner_scripts and the `*_negative` self-tests), name a root cause per check, explain the governance.owner_scripts CI failures, and propose a concrete fix per check with an expected saving and an acceptance test. Research-only: no product code, no MG ids.

## Clarifications

### Session 2026-12-03

Answered by the research agent with documented defaults (all reversible, no owner question needed).

- Q: How is the expected saving of a fix computed? → A: Projected post-fix time = MG-638 time x (1 - share of the profiled run spent in the work the fix removes, from cProfile cumulative time or launch counts); saving = MG-638 time - projected time, rounded to 5 s. The acceptance ceiling is the projected time plus 50% headroom, at least 5 s.
- Q: Which failed CI runs are read for governance.owner_scripts? → A: The most recent 2-3 failed windows-ci runs whose `--log-failed` output names governance.owner_scripts, plus one run after fix commit 483cd629 if one exists, to say whether the cause persists.
- Q: What counts as a whole-repo walk or scan? → A: Any `git ls-files`/`git grep` launch, any `os.walk`/`rglob`/recursive glob rooted at the repository root, or a directory-listing count above 1000 in one run; each is reported with its count.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know why each slow check is slow (Priority: P1)

The engineering lead wants, for every slow check, its measured time and one named root cause backed by evidence (top cumulative functions, number of files opened, number of subprocess and `git` launches, directory walks), so the lead can fix the cause instead of guessing.

**Why this priority**: RP-166 measured that these checks take 67% of serial test time and grew 3-7x in a day; the cause was not measured.

**Independent Test**: Open docs/lab/eng-support/python-check-profile.md and find one row per selected check with plain time, root cause and the evidence counts, each traceable to a file under out/eng-support/rp172/.

**Acceptance Scenarios**:

1. **Given** the selected check list (FR-001), **When** the timing tool runs each check with the exact CTest arguments, **Then** the report lists wall time and exit code per check next to the RP-166 MG-638 time.
2. **Given** a cProfile run with the audit hook, **When** the report names a root cause, **Then** it cites at least one of: a top cumulative function, the file-open count, the launch count by kind, or the directory-listing count from that check's trace.

---

### User Story 2 - Know why governance.owner_scripts fails in CI (Priority: P2)

The lead wants the cause of the governance.owner_scripts failures in windows-ci, classified as Windows PowerShell 5.1 against PowerShell 7, a timeout, or another environment difference.

**Why this priority**: It failed in 11 CI runs and kept CI red.

**Independent Test**: The report has an owner_scripts section naming 2-3 failed run ids, quoting at most one short log line per run, and stating the classification.

**Acceptance Scenarios**:

1. **Given** `gh run list --workflow windows-ci --status failure`, **When** 2-3 runs whose failed log mentions governance.owner_scripts are read with `gh run view <id> --log-failed`, **Then** the report states the cause class and the evidence line for each run.

---

### User Story 3 - Get a concrete fix per check (Priority: P3)

The lead wants a concrete fix per check with the expected saving in seconds and an acceptance test (same verdict on a named fixture set and a runtime ceiling), plus the total expected saving.

**Why this priority**: Turns the diagnosis into backlog items engineering can adopt.

**Independent Test**: Each table row has a fix, a saving and an acceptance test; a total line sums the savings.

**Acceptance Scenarios**:

1. **Given** a root cause, **When** the report proposes a fix, **Then** the fix names the code location (script and function) and an acceptance test with a verdict condition and a time ceiling in seconds.

### Edge Cases

- A check cannot run in the research worktree (missing build tree or probe binary): the report runs what it can, marks skipped cases and says so; it never invents a time.
- The machine is shared with an engineering gate: times are labelled as measured under possible contention, at below-normal priority, at most 2 checks at once.
- A check fails in the worktree: the verdict is recorded as measured and does not change the root-cause analysis unless the failure shortens the run.
- The in-process traced run differs from the CTest form (unittest cases serial instead of 4 workers): both times are reported and labelled.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The study MUST cover these checks: the top 15 of the RP-166 MG-638 top-30 table, governance.threat_model, governance.owner_scripts and every `*_negative` test of RP-166 section 3 (21 distinct checks).
- **FR-002**: Each check MUST be timed with the exact CTest command line (interpreter flags, arguments, mg_unittest_parallel.py wrapper) taken from the test CMake files.
- **FR-003**: Each Python check MUST be profiled with cProfile and an audit hook that counts file opens, subprocess launches by kind (git, python, PowerShell, cmake, other) and directory listings; the `cmake -P` hygiene check MUST be analysed by counting the files its globs and tracked-file loop visit.
- **FR-004**: Each check MUST get one named root cause citing evidence from FR-002/FR-003 output.
- **FR-005**: The governance.owner_scripts CI cause MUST be classified from 2-3 failed windows-ci logs read with read-only `gh run view --log-failed`.
- **FR-006**: Each check MUST get a concrete fix (script and function), an expected saving in seconds relative to the RP-166 MG-638 time computed as in Clarifications, and an acceptance test with a verdict condition (same pass/fail on the current tree and, for negative tests, every seeded defect still detected) and a time ceiling.
- **FR-007**: The report MUST give the total expected saving in serial seconds and an estimate of the test-release wall-time effect.
- **FR-008**: All tools MUST be re-runnable from the repository root and write only to out/eng-support/rp172/.
- **FR-009**: The study MUST NOT change product code, tests, CMake, presets or scripts/, create MG ids, call any provider, or use the network other than read-only `gh run list`/`gh run view`.

### Key Entities

- **Check**: CTest name, script, arguments, wrapper flag, RP-166 time.
- **Trace**: wall time, exit code, file opens (total, unique, by directory), launches by kind, directory listings, cProfile file.
- **Finding**: check, root cause, evidence, fix, expected saving, acceptance test.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 21 of 21 selected checks have a measured time or an explicit skip reason, and a root cause.
- **SC-002**: Every root cause cites at least one measured number from that check's trace or timing.
- **SC-003**: The owner_scripts cause is supported by 2-3 named CI run ids.
- **SC-004**: Every fix has a saving in seconds and an acceptance test with a time ceiling; a total saving line exists.
- **SC-005**: The report is under 3000 words in its main body and every number names its source file.

## Assumptions

- The research worktree has the same scripts as main at its HEAD; measured times are from this worktree, whose tree is smaller than the shared checkout (no `.claude/worktrees` slots inside it), and the report says where that matters.
- No mg_core_tests probe is built in the worktree, so governance.quality_gate_negative cases that need MG_BUILD_DIR skip; this is recorded.
- Savings are stated against the RP-166 MG-638 times, the latest full-suite numbers.
