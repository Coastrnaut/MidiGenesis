# Feature Specification: RP-170 Golden and fixture churn study

**Feature Branch**: `research/paper` (no new branch; research ledger feature RP-170)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "Measure how much engineering effort goes into re-pinning goldens, oracles and hash fixtures over the last ~2000 commits of origin/main (Rounds 3-5); classify owning-test assertion kinds; write >=4 proposals with acceptance criteria; keep the paper's exact determinism tests exact."

## Clarifications

### Session 2026-12-03

- Q: Should the window be the full 2000-commit history or only Rounds 3-5? → A: Measure the full window (all 1924 non-truncated commits) and report a Rounds 3-5 subset starting at the first commit whose message names MG-302 or later; headline numbers use the Rounds 3-5 subset.
- Q: Does any modification of a fixture file count as a re-pin, even inside the feature commit that creates the behaviour? → A: Every modification of an existing fixture-class file is a re-pin event; events are split into "co-changed" (the same commit changes product code) and "separate" (the commit changes no product code); creations, deletions and renames are excluded.
- Q: Which exact-hash tests count as "relied on by the paper"? → A: Those whose fixture or test name is cited in docs/lab/paper (searched by file name and by the words determinism/hash/byte-identical); the report lists them by test name and path.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Quantify re-pin churn (Priority: P1)

The engineering lead wants to know which golden, oracle and hash fixture files are re-pinned most often and how much work each re-pin costs, so that the Round 6 plan can target the worst offenders.

**Why this priority**: Without counts there is no basis for any proposal.

**Independent Test**: Run the measuring script on origin/main; it prints a per-file re-pin table and totals that match a manual spot check of three commits.

**Acceptance Scenarios**:

1. **Given** the history of origin/main, **When** the measuring script runs, **Then** it lists every fixture-class file touched with its re-pin count and median changed lines per re-pin, sorted by count.
2. **Given** the commit messages, **When** the script runs, **Then** it reports the number of commits whose message mentions re-pinning or moved pins and the number of separate re-pin commits.

---

### User Story 2 - Understand causes and timing (Priority: P2)

The lead wants to know which product changes triggered re-pins, what fraction of feature branches needed a separate re-pin commit, and how often a re-pin landed after a failed gate.

**Why this priority**: Causes and timing show whether re-pins are planned work or rework.

**Independent Test**: The report has a trigger table (product subsystem paths co-changed with or immediately preceding the re-pin), a branch fraction with numerator and denominator, and a post-failed-gate count with the commit ids it is based on.

**Acceptance Scenarios**:

1. **Given** merge commits on origin/main, **When** the script inspects each merged feature branch, **Then** it reports how many branches contain a commit that only touches fixture-class files, out of all merged feature branches.
2. **Given** commit messages that record a failed gate or a re-gate, **When** a re-pin commit follows, **Then** it is counted as a post-failed-gate re-pin and listed.

---

### User Story 3 - Assertion kinds and proposals (Priority: P3)

The lead wants to know what the tests owning the top churners actually assert, and a set of at least four proposals, each with acceptance criteria, that would reduce re-pin effort while keeping the exact determinism tests the paper relies on.

**Why this priority**: The proposals are the actionable output, but they depend on Stories 1 and 2.

**Independent Test**: The report names the owning test of each of the top 10 churners with its assertion kind (exact byte hash, tolerance, property) and lists at least four proposals with acceptance criteria, plus a named keep-exact list.

**Acceptance Scenarios**:

1. **Given** the top 10 churning files, **When** their owning tests are read, **Then** each gets exactly one assertion kind and the test file path.
2. **Given** the proposals, **When** a reviewer reads them, **Then** each has an owner area, a problem statement backed by a measured number, and at least two checkable acceptance criteria.

### Edge Cases

- A fixture file renamed or moved: counted as one touch of the new path; renames are reported separately and not counted as re-pins.
- A commit that adds a new fixture (creation) is not a re-pin; only modifications of an existing fixture count.
- A test source file whose diff changes only 64-hex or 16-hex hash literals counts as a hash-only re-pin of that test file; any other change disqualifies it.
- Merge commits are not counted as re-pin commits themselves (their first-parent diff would double count); only non-merge commits are measured.
- Commits on history before Round 3 inside the window are included and labelled by round where the message carries an MG id; a commit without an MG id inherits the round of the nearest earlier commit that has one (or Round 1-2 if none).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The study MUST cover the non-merge commits reachable from origin/main within the last 2000 commits (the whole history if shorter), state the exact commit count and date range, and report a Rounds 3-5 subset (from the first commit naming MG-302 or later) used for headline numbers.
- **FR-002**: The study MUST classify as fixture-class: files under `tests/fixtures/`, files whose name matches `*oracle*.json`, files whose name contains `sha256`, files matching `regression/library_*.txt`, files named `corpus.json`, and test source files whose diff only changes hex hash literals.
- **FR-003**: The study MUST report re-pins per file (modifications of an existing fixture-class file) for every fixture-class file, and the top 15 in the report.
- **FR-004**: The study MUST count commits whose message matches re-pin wording (case-insensitive: `re-pin`, `repin`, `re-pinned`, `moved pins`, `pins moved`, and `golden`/`goldens` within six words of `refresh`, `regenerat`, `update` or `re-check`), and separate re-pin commits (commits with at least one re-pin event and no change to product code: nothing under `src/`, no CMake file, no preset).
- **FR-005**: The study MUST attribute triggers: for each re-pin it MUST record the top-level product directories (`src/<subsystem>`) changed in the same commit or, for a separate re-pin commit, in the nearest preceding non-fixture commit on the same feature branch or, when the commit is not on a feature branch, the nearest preceding non-fixture commit in first-parent order, and aggregate by subsystem.
- **FR-006**: The study MUST report added plus deleted lines per re-pin (median, p90, total).
- **FR-007**: The study MUST report the fraction of merged feature branches (second parents of merge commits on origin/main) that contain at least one separate re-pin commit, with numerator and denominator.
- **FR-008**: The study MUST count re-pin commits landing after a recorded failed gate, defined as a re-pin commit whose message, or one of the 5 preceding commit messages in topological order, matches `failed gate`, `gate failed`, `gate (was )?red`, `re-gate(d)?`, `second gate`, `failing gate` or `red on` (excluding the feature names `gate failure reasons`, `evaluate.gate`, `hard gate`); it MUST list the commit ids. Because failed gate runs are re-run in place and rarely committed, it MUST also report a proxy: separate re-pin commits made directly on the main first-parent line (not inside a merged feature branch), which are lead fixes after a merge.
- **FR-009**: The study MUST read the owning test of each of the top 10 churners and classify its assertion as exactly one of exact byte hash, tolerance, or property; a test that mixes kinds is classified by the strictest assertion it makes on that fixture (exact > tolerance > property).
- **FR-010**: The report MUST give an estimated engineering time cost with the formula and its per-event assumptions stated.
- **FR-011**: The report MUST contain at least four proposals, each with a problem statement citing a measured number and at least two checkable acceptance criteria.
- **FR-012**: The report MUST name the exact-hash determinism tests the paper relies on (fixture or test names cited in docs/lab/paper, or tests the paper's determinism claims depend on) and state that they stay exact under every proposal.
- **FR-013**: The study MUST change no product code, tests, CMake or scripts; it MUST make no network or provider calls; all Python runs use `python -I`; it MUST write only `docs/lab/eng-support/golden-churn.md`, `docs/lab/eng-support/tools/rp170_*.py`, `specs/rp-170-golden-churn/**` and scratch JSON under the gitignored `out/`.
- **FR-014**: The measuring script MUST be deterministic: two runs on the same origin/main revision produce byte-identical JSON output.

### Key Entities

- **Fixture-class file**: a path matching FR-002.
- **Re-pin event**: one non-merge commit modifying one existing fixture-class file; classed as co-changed (the commit also changes product code) or separate (the commit is a separate re-pin commit). Creations, deletions and renames are not re-pin events.
- **Separate re-pin commit**: a non-merge commit with at least one re-pin event that changes no product code (no path under `src/`, no `CMakeLists.txt`/`*.cmake`, no `CMakePresets.json`); evidence logs, specs and docs may change with it.
- **Feature branch**: the commits reachable from a merge commit's second parent and not from its first parent.
- **Owning test**: the test source that reads the fixture (found by searching tests/ for the fixture's file name).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The report lists the top 15 churners with counts and the totals of FR-003..FR-008, each traceable to the script's JSON output.
- **SC-002**: Three spot-checked re-pin events from the JSON match `git show --stat` by hand.
- **SC-003**: At least 10 owning tests are classified by assertion kind.
- **SC-004**: At least four proposals each have at least two acceptance criteria and none weakens a named keep-exact determinism test.
- **SC-005**: The report is under 1500 words of prose excluding tables, and the script reruns byte-identically.

## Assumptions

- origin/main has fewer than 2000 commits (1924 at the time of writing), so the window is the full history, which spans Rounds 1-5; round labels are inferred from MG ids in messages (MG-302+ is Round 3 or later).
- Time cost per re-pin event is estimated, not measured: 10 minutes per separate re-pin commit (rebuild of the test, regenerate, review diff, commit) plus 30 minutes per post-failed-gate re-pin (a second gate cycle share); the report shows the formula so others can substitute numbers.
- Hex hash literals are 16 or more hex digits.
- The gate log is not available as data; failed gates are inferred from commit messages only, which undercounts.
- Research does not implement the proposals and creates no MG ids; the proposals go to the engineering session as backlog until the owner starts a round.
