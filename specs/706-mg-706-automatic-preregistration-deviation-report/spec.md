# Feature Specification: Automatic preregistration-deviation report

**Feature Branch**: `706-mg-706-automatic-preregistration-deviation-report` (work branch `feat/mg-685-provider-consent-budget`, feature group of slot 6)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-706 (R6-126) Automatic preregistration-deviation report. Compare each frozen entry with what the run did, from the run manifest, attempts.jsonl, the runner's log of statistics calls and result.json: planned vs achieved n per arm; arms declared vs run; primary and secondary metrics declared vs computed; analysis functions declared vs called; exclusions outside the declared rules; stopping rule; seeds; CLI invocations that bypassed the runner's logged wrapper; analysis scripts committed after the first attempt (git log read-only); promised effect sizes or intervals missing; unit of analysis vs interval unit; set vs effective parameter values. Each finding is classed none / minor / major and written to the entry's deviations.md (generated section, hand notes kept) plus a round summary; the internal nature of the registry is stated. Acceptance: each of ten planted classes modelled on the Round 5 review (D1 comparison not run, D2 truncated diagnostics, D3 promised interval missing, D4 clustered unit with case-level interval, D5 fault-class construct shift, D6 harness committed after the run, D7 unlogged analysis run, D8 impossible predicted direction, D9 set value differs from effective value, D10 internal-only registration) is reported with the right class; a clean synthetic run reports none; ctest -R \"^(governance\.r6_deviation_report|governance\.r6_deviation_planted)\" passes."

## Clarifications

### Session 2026-12-05

Autonomous run: Q1-Q4 are the R6-126 prompt answers; Q5 is the recommended reversible default, recorded as a lead decision.

- Q: D5 and D8 are semantic; how are they automated? → A: The entry declares its fault classes (each with a predicate over a generated case's fields) and its predicted directions and invariances as fields of the declaration file; the report flags a class whose generated cases fail its declared predicate (D5) and a predicted direction on a metric whose declared invariance makes it impossible (D8).
- Q: Who writes the deviations.md prose? → A: The tool writes the generated section; an agent may add explanations outside it, never delete generated findings (regeneration restores them).
- Q: Does a major deviation fail the experiment? → A: No: it is reported with the result; the experiment still completes with its outcome and exit code, and the evidence bridge shows the deviation beside the number.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; it reads files and, read-only, the git commit time of the analysis folder.
- Q: What exit code do the regenerate and summary commands give when findings exist? → A: 0 (a report, not a gate); 2 for a usage error and 3 when a run folder cannot be read, as the runner's exit codes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every run carries a generated deviation section (Priority: P1)

An experiment runner (a person or an agent) runs a Round 6 experiment entry through the preregistered experiment runner. When the run ends, the entry's `deviations.md` holds a generated section. The section lists each difference between the frozen entry (with its declared machine-readable fields) and what the run did, with a class id, a severity (minor or major) and a one-line detail. If there is no difference, it says `none`. The section also states that the registry is internal: the entry sha256 is frozen in this repository at a known time, and no third-party registry is used.

**Why this priority**: The Round 5 review found ten deviations (D1-D10) that were disclosed only after a manual review. The paper (C20-R3, C20-R4) needs every Round 6 deviation disclosed by construction.

**Independent Test**: Run a planted clean entry through the runner and read the generated section. It says `none` and states the internal registry.

**Acceptance Scenarios**:

1. **Given** a planted entry whose run matches its declarations, **When** the runner finishes, **Then** `deviations.md` has the generated section with `none` and the internal-registry statement, and the outcome and exit code are those of the analysis.
2. **Given** a run with a major deviation, **When** the runner finishes, **Then** the deviation is listed with class and severity, and the experiment still completes with its outcome (a deviation never fails the run).

---

### User Story 2 - Ten planted classes are each reported with the right class (Priority: P1)

A lead checking the evidence runs the planted deviation suite. It has one synthetic run for each Round 5 class D1-D10 and one clean run. Each planted run is reported with exactly its class. The clean run reports nothing.

**Why this priority**: This is the acceptance criterion. A missed class or a false finding on a clean run means the feature is not done.

**Independent Test**: Run the planted test. Its output names every class and ends with OK.

**Acceptance Scenarios**:

1. **Given** the planted run for class Dk (k = 1..10), **When** the report is computed, **Then** the findings contain Dk with its documented severity, and no other D class.
2. **Given** the clean planted run, **When** the report is computed, **Then** there are no findings.

---

### User Story 3 - Regenerate later and keep hand notes (Priority: P2)

After a run, an agent may add explanations below the generated section. Later the lead regenerates the report for that run folder, for example after a later commit to the analysis. The generated section is replaced. The hand-written text is kept word for word. A generated finding can never be deleted by hand: regeneration restores it.

**Why this priority**: Clarification Q2. Explanations are welcome, but they cannot hide a finding.

**Independent Test**: Write a note under the generated section and delete a generated line. Regenerate. The note is kept and the line is restored.

**Acceptance Scenarios**:

1. **Given** a `deviations.md` with hand notes and an edited generated section, **When** the report is regenerated, **Then** the generated section equals the freshly computed one and the hand notes are unchanged.
2. **Given** a `deviations.md` without the generated markers (an earlier run), **When** the report is regenerated, **Then** the section is appended and all earlier text is kept.

---

### User Story 4 - Round summary (Priority: P3)

The lead produces one round summary over a set of run folders. It shows, per entry, the outcome, the counts of major and minor findings and the classes found. It states once that the registry is internal (repository hash and time, no third-party registry).

**Independent Test**: Summarise two planted run folders and read the table and the registry statement.

**Acceptance Scenarios**:

1. **Given** two run folders, one clean and one with findings, **When** the summary is written, **Then** it has one row per entry with the right counts and the internal-registry statement.

### Edge Cases

- No declaration file for the entry: the checks that need declared fields are reported as `not declared` in the generated section (not as findings). The checks from the run files alone (D6, D7, analysis functions) still run.
- A runner refusal (`not_run`): every declared arm counts as not run (D1). The refusal reason is quoted.
- No git history (planted roots, exported folders): D6 is reported as `not checked (no git history)`, not as a finding.
- A statistics function the analysis called through a helper: only the outermost call is logged. Descriptive helpers (mean, median, quantile, rank-biserial value) are not analysis functions.
- Malformed or missing run files: the report names the missing file in the section and never invents a finding; only a run folder that cannot be read at all stops the command with the I/O exit code.
- Several classes in one run: all are listed, sorted by class id.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST compare a frozen entry, its optional declaration file and the run files (manifest, attempt log including the statistics-call lines, result) and produce findings, each with a class id, a severity (`minor` or `major`) and a one-line detail.
- **FR-002**: The report MUST detect the ten Round 5 classes: D1 a declared arm (comparison) not run; D2 diagnostics truncated (shown fewer than the total); D3 a promised interval missing; D4 a clustered unit of analysis with an interval at another (case) unit; D5 a generated fault case failing its declared fault-class predicate (a case of an undeclared class, or a malformed predicate, also counts as failing); D6 the analysis folder's last commit time later than the run's recorded start time (both compared in UTC); D7 an analysis or CLI call not in the runner's log (manifest call count differs from the logged calls, or the attempt sequence has gaps); D8 a predicted direction on a metric declared invariant under that manipulation; D9 a set parameter value differing from the effective value; D10 an external registration claimed without a record.
- **FR-003**: The report MUST also check the other plan items: X1 achieved n below planned n per arm; X2 an exclusion whose reason is not a declared exclusion rule; X3 a statistics method called that is not among the entry's methods or fallback; X4 a declared primary or secondary metric not computed; X5 achieved units above the declared stopping maximum; X6 seeds differing from the declared seeds.
- **FR-004**: Severities MUST be fixed per class: minor for D2, D9, D10, X1 and X6, and major for all others. Clarification Q3 applies: no severity fails or blocks the run.
- **FR-005**: The runner MUST write the generated section into `deviations.md` of every run it finishes, refusals included. The section MUST sit between fixed begin and end markers, after the runner's own deviation lines and notes. Its outcome, exit code and other run files MUST stay as before.
- **FR-006**: The section and the round summary MUST state that the registry is internal: the entry sha256, the frozen file of this repository, the driving commit and the run start time, and that no third-party registry is used.
- **FR-007**: A regenerate command MUST replace only the text between the markers (or append the section when the markers are missing) and keep every other byte of `deviations.md`.
- **FR-008**: A summary command MUST write one markdown table over the given run folders (entry, outcome, major count, minor count, classes) with the registry statement.
- **FR-009**: The statistics package MUST log the outermost call of each analysis method it offers (method id) so that the runner can append one attempt line per call. Descriptive helpers are not logged.
- **FR-010**: The report MUST be deterministic and offline. It reads files and, read-only, the commit time of the analysis folder. It makes no network connection, no provider call and no studio call. Findings, sections and summaries hold repository-relative paths, ids and counts only (no absolute path, no user name).
- **FR-011**: The declaration file (`scripts/experiments/eNN/declared.json`) MUST be optional and committed with the analysis. Its fields are arms with planned n, unit, metrics with promised intervals, primary and secondary metrics, exclusion rules, seeds, stopping maximum, fault classes with predicates, predictions, invariances, parameters and registration. A field that is not declared is not checked and is listed as `not declared`.
- **FR-012**: The regenerate and summary commands MUST exit 0 whatever the findings, 2 on a usage error and 3 when a run folder cannot be read (Clarifications Q5).

### Key Entities

- **Finding**: class id (D1-D10, X1-X6), severity, detail.
- **Declaration**: the entry's machine-readable fields (FR-011), committed beside the analysis before the run.
- **Achieved block**: what the analysis reports it did (arms with n, metrics computed, units, fault cases, effective parameters, diagnostics shown and total), inside the result.
- **Generated section**: the marked part of `deviations.md` written by the tool.
- **Round summary**: a table over run folders plus the registry statement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10 of 10 planted classes are reported with exactly their class and documented severity, and the extras fixture gives each of X1-X6 once with its severity.
- **SC-002**: The clean planted run reports 0 findings, and a clean run through the runner states `none`.
- **SC-003**: After regeneration, 100% of hand-written text outside the markers is kept byte for byte, and a deleted generated finding is restored.
- **SC-004**: The two named tests pass: governance.r6_deviation_report and governance.r6_deviation_planted. The existing runner tests still pass.

## Assumptions

- The experiment entries in `docs/lab/round6/experiments-r6.md` are frozen prose. The machine-readable declarations (Clarification Q1) therefore live in an optional per-entry declaration file. Its commit time is covered by D6.
- Analyses report what they achieved in an optional `achieved` block of the result. A missing block means the declared arms are reported as not run (D1). This is the conservative reading.
- Mid-run changes to the fixture or binary hashes cannot happen inside one runner process: the runner checks them once before the analysis, and a registered run needs a clean tree. They are not a separate class; the reuse key in the manifest covers them.
- Dependencies: MG-666 (runner, passed), MG-651 and MG-652 (passed).
