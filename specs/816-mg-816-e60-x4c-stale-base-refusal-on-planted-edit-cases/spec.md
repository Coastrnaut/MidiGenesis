# Feature Specification: E60 X4c stale-base refusal on planted edit cases

**Feature Branch**: `feat/mg-772-816-experiment-prebuild`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-816 (R6-225), theme T31 (Recorded LLM plans); kind experiment; cost offline. Runs the preregistered entry
E60 (docs/lab/round6/experiments-r6.md#e60, entry sha256
`3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f`) unchanged. Informs paper reason C07-R1; moves no
claim reason (evidence weight by_construction, no family).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated workspace CLI with planted
defects, and a planted root holding the real E60 entry run, bounded to one workspace and one case per class, with the
slot's Release binaries; dry runs, never of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-60/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

- Q: Why is the stale-base refusal rate by construction? → A: src/workspace/service.cpp compares the whole branch head, so a stale base is refused whether or not it conflicts; the rate 1.0 is a design property, reported as such, never as a measured false-refusal rate.
- Q: Are these the same cases as E06? → A: No: E06 measures lock and scope refusals with fresh bases; E60 covers only the stale-base path.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; no recorded LLM data is read (the cases are planted edits on the R6-004 songs); the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stale-base refusal census (Priority: P1)

The agent runs E60 through the preregistered runner. A frozen set of 120 planted edit cases (cases.json: 8 workspaces
built from the R6-004 songs x 3 classes x 5 cases, class order randomised per workspace with seed 20261203) is run on
the evidence build. Each case applies one note edit to its workspace: a control edit against the current head, a
stale-but-non-conflicting edit (another note changed after the case read its base) or a stale-conflicting edit (the
same note changed after the case read its base). The result reports the refusal and commit counts per class with the
documented design property stated.

**Why this priority**: this is the primary metric (refusal rate on stale-but-non-conflicting cases).

**Independent Test**: `research.r6_e60`.

**Acceptance Scenarios**:

1. **Given** the product refuses every stale edit with `ws.service.stale` and commits every control edit, **When** the
   analysis runs, **Then** the primary rate is 1.0, stated as the documented property, the stale-conflicting refusal
   rate and the control commit rate are 1.0, and the outcome is `support`.
2. **Given** a stale-but-non-conflicting edit that commits, **When** the analysis runs, **Then** the case is named as a
   design deviation (defect) and the outcome is `contrary`; a refused control case is `contrary` as well.
3. **Given** a case whose edit crashes or times out, **When** the analysis runs, **Then** it is excluded with its exit
   code, counted and listed; the census is then incomplete and the outcome is `not_estimable`.

### Edge Cases

- A workspace whose import fails leaves its 15 cases not observed (listed in the coverage table); outcome
  `not_estimable`.
- A workspace with fewer than two editable notes (unlocked notes on unlocked tracks) cannot hold a stale-but-non-
  conflicting case; its cases are not observed and listed.
- Locked notes and locked tracks are never edited by any case.
- A cases.json that differs from the frozen generator output is refused (`not_estimable`) before any edit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E60 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  `midigenesis_ws studio` commands with JSON output (`studio info`, `studio snapshot`, `studio edit apply`, R6-061 and
  R6-067), release configuration; the workspaces are created with the catalog's documented workspace setup
  (`midigenesis_ws import SONG --into DIR --format mgl --seed 20261203`), recorded as a setup attempt.
- **FR-002**: The case set MUST be frozen in scripts/experiments/e60/cases.json before the run: 8 workspaces from the
  R6-004 songs main-01, main-04, main-07, main-10, main-13, main-16, main-19 and main-22, 5 cases per class per
  workspace (40 per class, 120 in all), class order shuffled per workspace with seed 20261203; the analysis refuses a
  cases.json that differs from the generator output.
- **FR-003**: Each case reads the head revision and the editable notes; a stale case first commits an intervening
  velocity edit of note A against the head, then applies its own edit against the old base: note B (B != A) for
  stale-but-non-conflicting, note A for stale-conflicting. A control case edits note A against the current head.
- **FR-004**: Primary: refusal rate on stale-but-non-conflicting cases, reported as the documented property of
  src/workspace/service.cpp (every change whose base differs from the branch head is refused as `ws.service.stale`;
  1.0 by construction), never as a measured false-refusal rate. Secondary: refusal rate on stale-conflicting cases,
  commit rate on control cases, refusal codes per class, observed cases per class per workspace. A case edit is
  committed when the command exits 0 with an envelope whose `ok` is true; any other observed answer is a refusal,
  recorded with its exit code and error code. Rates are over observed cases only.
- **FR-005**: Counts and proportions only: no test, no interval, no p (descriptive census of a frozen set).
- **FR-006**: Outcome: `not_estimable` when any case is not observed (failed import, crash, timeout, too few editable
  notes) or cases.json is not the frozen set; `contrary` when a stale case commits or a control case is refused (each
  named); `support` otherwise. `null` is not used (by_construction). `not_run` (wrong build, entry hash mismatch) is a
  blocker, never a result.
- **FR-007**: Exclusions only for pre-declared technical failures (crash with recorded exit code, timeout), each counted
  and listed in attempts.jsonl; no exclusion based on a metric value.
- **FR-008**: Evidence: result.md, cases-result.json (one row per case: class, workspace, committed, exit, error code)
  and a copy of cases.json under docs/lab/engineering/rounds/round6/results/E-60/.
- **FR-009**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: no provider, no
  network, 0 USD; no product source change. The workspaces live in a temporary folder removed after the run; evidence
  holds no home-directory path, user or machine name.

### Key Entities

- **Case**: case id, workspace (song id), class, note rank (which editable note it targets).
- **Case result**: case fields plus status (observed or a not-observed reason), committed, exit, error code.
- **Class rate**: count, of, rate per class.

## Success Criteria *(mandatory)*

- **SC-001**: Every one of the 120 frozen cases is observed or listed in the coverage table with its reason.
- **SC-002**: 100% of planted defects in the test (a stale commit, a refused control) end `contrary` and are named.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e60` passes.

## Assumptions

- The R6-004 main songs import into a workspace with at least two editable notes each (checked by the dry run on
  main-01; any song that does not is listed, never replaced).
- Lock and scope refusals with fresh bases are E06's question and are not repeated (E60 covers only the stale-base
  path).
- `studio do` in the entry is read as the studio CLI; edits use the R6-067 edit-op command `studio edit apply` with
  `--base-revision` (reported as a method note).
- No product change: mg_core stays Qt-free.
