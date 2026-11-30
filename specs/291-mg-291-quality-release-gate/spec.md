# Feature Specification: MG-291 Quality release gate

**Feature Branch**: `worktree-agent-a01a3329e4e92e33b` (spec directory `291-mg-291-quality-release-gate`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-291 Quality release gate: Define minimum usability and listening evidence required before claiming good music; release may remain research preview. A single gate tool/CTest aggregates the release-quality criteria that can be checked automatically (all tests green, catalog/metric/role-profile targets, regression library unchanged or versioned, performance budgets within ceilings, research/backlog/protocol/threat/ledger checks clean, MusicXML XSD validation, MCP stdio interactivity, no forbidden wording, no tracked secrets) and lists the owner-blocked criteria (human listening study, usability sessions, real-model runs, sealed holdout evaluation, clean-VM install, DAW imports) explicitly as blocked, never as passed; machine-readable report plus markdown summary under docs. The forbidden-wording check must assemble its search pattern from fragments so the repository itself stays clean. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Explicit human and technical gates, unresolved limitations shown. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Genuine blockers (recorded, never worked
around): every owner criterion (listening study, usability sessions, real-model runs, holdout evaluation,
clean-machine install, DAW imports) needs the owner.

- Q: What is the minimum listening evidence before a good-music claim? → A: The owner-run blinded study of preregistration v2 (draft): at least 8 raters (target 12), 30 holdout prompt-seed pairs per comparison, 7-point scales R1 (coherence) and R2 (prompt fit); the claim needs A1 vs A0 on R1 rejected by the preregistered Holm-corrected signed-rank test with a positive effect, and inter-rater Krippendorff alpha (interval) of at least 0.667 on R1 (project default threshold); human-evidence status "complete" and accepted by the owner.
- Q: What is the minimum usability evidence? → A: At least 5 owner-run sessions with distinct participants on a clean install, 5 core tasks (generate from a prompt, lock a track and regenerate, edit and recompile MGL, export MIDI, export MusicXML), each task completed without help by at least 4 of 5 participants, with recorded consent and no personal data in the repository (project default, reversible).
- Q: Which test run is the "all tests green" evidence? → A: A Release-configuration run recorded by the gate's run mode, excluding only the gate's own committed-report check; tests restricted to another configuration count as "not run (configuration)" and are listed; any failed or other not-run test fails the criterion.
- Q: Where is the report and how is freshness enforced? → A: `docs/release/quality-gate.json` and `docs/release/quality-gate.md`; the check (a governance CTest) recomputes the static criteria and fails when any currently registered test is missing from the recorded run.
- Q: How are the role-profile and metric counts obtained? → A: From a Qt-free probe executable linked to the core library (counts of built-in role profiles and registered metrics), so the gate never parses source code; strategies come from the catalog integration test (target 250).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One gate run that states the release status honestly (Priority: P1)

The owner wants one command that evaluates every release-quality criterion that a machine can check, writes a
machine-readable report and a readable summary, and states the release status: the technical gate result, and
whether a "good music" claim is permitted. The claim is permitted only when every human criterion has owner-run
evidence that meets its stated minimum; until then the release is a research preview.

**Why this priority**: The acceptance is "explicit human and technical gates, unresolved limitations shown"; the
report is the deliverable.

**Independent Test**: run the gate on a completed test run; the report lists every automatic criterion with
pass/fail and evidence, every owner-blocked criterion as blocked with the evidence it waits for, and the verdict
"research preview; good-music claim not permitted".

**Acceptance Scenarios**:

1. **Given** a test run with every test passing, **When** the gate runs, **Then** each automatic criterion is
   evaluated from that run and the static checks, and each owner criterion is reported as blocked.
2. **Given** a test run with one failing test, **When** the gate runs, **Then** "all tests green" fails, the
   criterion that maps the test fails, and the technical gate fails.
3. **Given** no owner evidence, **When** the gate runs, **Then** no human criterion is ever reported as passed and
   the good-music claim is "not permitted".

---

### User Story 2 - The committed report stays honest and fresh (Priority: P1)

A reviewer wants a check, run by the test suite, that rejects a committed report that marks an owner criterion as
passed, omits a criterion, disagrees with the static checks recomputed now, or was produced from a test run that
does not include every currently registered test.

**Why this priority**: Without it, the report can silently drift into an overclaim.

**Independent Test**: tamper with a copy of the report (owner criterion "pass", dropped criterion, edited static
result, missing test); each is rejected with a specific error.

**Acceptance Scenarios**:

1. **Given** the committed report, **When** the check runs in the build, **Then** it passes.
2. **Given** a report where an owner-blocked criterion says "pass", **When** checked, **Then** it fails.
3. **Given** a newly registered test absent from the recorded run, **When** checked, **Then** it fails as stale.

---

### User Story 3 - Minimum human evidence defined before any quality claim (Priority: P2)

The owner wants the minimum listening and usability evidence written down before it is collected: who rates, how
many, which scales, what result counts, and what the release may say in each outcome.

**Why this priority**: Defining the threshold after seeing data would be an unsupported claim.

**Independent Test**: the summary names, for each human criterion, the protocol source, the minimum sample, the
decision rule and the evidence file the gate reads.

**Acceptance Scenarios**:

1. **Given** the summary, **When** read, **Then** the listening criterion states raters, pairs, scales, test and
   threshold, taken from the frozen/draft protocol, and the usability criterion states sessions, tasks and success
   threshold.

### Edge Cases

- The forbidden-wording scan must not match its own source: the pattern is assembled at run time from fragments.
- A test that was not run (skipped, disabled, configuration-specific) is reported as "not run", never as passed;
  the "all tests green" criterion lists it.
- Git unavailable: tracked-file scans fall back to a file walk with the build tree excluded and say so.
- Binary files are skipped by text scans; the local key file is never opened.
- Owner evidence appears (e.g. human evidence status changes): the criterion becomes "owner review", not "pass".
- Catalog targets not yet met (active features still in progress) are reported as failing with the count, not
  hidden.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST evaluate these automatic criteria: all registered tests passed in one recorded run;
  catalog targets (>= 250 strategies, >= 100 metrics, 20 role profiles); regression library unchanged or versioned;
  performance within ceilings; research register, research backlog, protocol, threat model, ledger and owner-review
  checks clean; benchmark and validity reports reproduce; MusicXML schema validation; MCP stdio interactivity;
  architecture/offline boundaries; no forbidden wording in tracked files and commit messages; no tracked secrets.
- **FR-002**: Each automatic criterion MUST name its evidence (test names, files) and result (pass / fail / not
  run) with a reason.
- **FR-003**: The gate MUST list owner-blocked criteria: blinded listening study, usability sessions, real-model
  runs, sealed holdout final evaluation, clean-machine install, DAW imports; each with status "blocked" (or "owner
  review" when owner evidence exists), the evidence it waits for and how to unblock. None can be "pass".
- **FR-004**: The report MUST state the technical gate result, the release status ("research preview" unless every
  criterion passes and the owner accepted the human evidence) and whether a good-music claim is permitted.
- **FR-005**: The report MUST list unresolved limitations, including the open research backlog items.
- **FR-006**: The forbidden-wording pattern MUST be assembled from fragments so no tracked file contains it.
- **FR-007**: A check mode MUST reject: an owner criterion not "blocked"/"owner review", a missing criterion,
  static results that differ from a fresh recomputation, a recorded run missing a currently registered test, and a
  verdict inconsistent with the criteria.
- **FR-008**: The summary MUST define the minimum listening and usability evidence (sample, scales, decision rule,
  evidence file) before any data exist.
- **FR-009**: The gate MUST NOT run network operations, read the sealed holdout, or open the local key file.

### Key Entities

- **Criterion**: id, title, kind (automatic / owner), status, evidence, reason.
- **Test run record**: configuration, base revision, totals, failed and not-run test names.
- **Gate report**: criteria, verdicts, limitations, minimum human evidence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the FR-001 criteria and FR-003 owner criteria appear in the report.
- **SC-002**: 0 owner criteria reported as passed in any report the check accepts.
- **SC-003**: Every tamper case in the negative suite (at least 6) is rejected with a specific error.
- **SC-004**: 0 tracked files contain the forbidden wording, including the gate's own files.
- **SC-005**: The committed report's verdict is "research preview; good-music claim not permitted".

## Assumptions

- The "all tests green" evidence is a recorded Release test run produced by the gate's run mode; the check mode
  inside the test suite cannot re-run the whole suite (it would include itself), so it verifies the recorded run's
  coverage of currently registered tests instead.
- The forbidden-wording list is the owner's list of terms (kept only as fragments in the gate) plus AI attribution
  trailers in commit messages.
- Thresholds for human evidence reuse the preregistration (v1 frozen, v2 draft); usability thresholds are a
  documented default, reversible by the owner.
- Non-goals: running the human study, enabling providers, building installers, DAW testing.

## Amendment (lead, 2026-11-30)

- Owner decision: no study or usability sessions with participants will be run. Owner criteria H1 and H2 are reported as
  `not required` with that reason; every other owner criterion stays `blocked` or `owner review` and is never passed by
  automation.
- The default CTest `governance.quality_gate` checks the committed report's internal consistency only, so adding tests in
  later features does not break ordinary runs. The release check (`quality_gate.py check --build-dir ... --probe ...`)
  additionally requires every registered test in the recorded run and recomputes the live counts.
