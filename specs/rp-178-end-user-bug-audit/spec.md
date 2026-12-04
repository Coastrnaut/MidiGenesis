# Feature Specification: End-user bug and usability audit (RP-178)

**Feature Directory**: `specs/rp-178-end-user-bug-audit`
**Created**: 2026-12-04
**Status**: Draft
**Input**: Owner request (2026-12-04): "check through the software and program again for more fixes and bugs, its needs
to be easy and fully tested for end users". Research feature (doc-only): research finds, verifies and hands over;
engineering fixes.

## Clarifications

### Session 2026-12-04

- Q: Which source tree are findings checked against before handover? → A: The current origin/main at audit time;
  the program build commit and the source commit are both recorded in each area file.
- Q: Where do the area files, the coverage map and the summary live? → A: `docs/lab/eng-support/bug-audit/`
  (`area-1-first-run.md` … `area-8-docs.md`, with the coverage map in `area-7-coverage.md`, plus `summary.md`);
  scratch output goes to the gitignored `out/rp178/<area>/`.
- Q: How is a hang or a slow command treated? → A: Every program run is limited to 120 seconds; a run that is
  killed at the limit on a path a user would take is a finding (blocker if the flow cannot finish).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find the bugs an end user would hit (Priority: P1)

The owner wants the defects that a person making songs with MidiGenesis would actually run into found before users
do: crashes, silent failures, controls that do nothing, lost work, wrong or confusing messages, and behaviour that
differs between the studio window, the command-line programs and the tool servers.

**Why this priority**: an end user judges the product by the paths they walk; a single lost song or dead control
undoes trust in the rest.

**Independent Test**: each area audit file lists findings, and every finding can be reproduced from its own
reproduction steps on the shipped programs (or traced through the cited code) by someone who did not write it.

**Acceptance Scenarios**:

1. **Given** the shipped Release programs and the eight audit areas, **When** each auditor walks the realistic
   end-user paths of its area offline, **Then** its audit file records every defect found with reproduction,
   expected versus actual behaviour, code location, severity, user impact, proposed fix and acceptance test.
2. **Given** a finding marked blocker or major, **When** the lead repeats its reproduction independently, **Then** the
   finding is kept as verified only if the lead observes the same actual behaviour; otherwise it is downgraded or
   withdrawn with the reason recorded.
3. **Given** a finding that duplicates a Round 6 feature or a chore already queued with engineering, **When** the
   dedup check runs, **Then** the finding is marked as covered with the existing id and is not handed over again.

---

### User Story 2 - Know which end-user flows have no automated test (Priority: P1)

The owner wants the product "fully tested for end users": every end-user flow should be covered by at least one
automated test that exercises it the way a user would.

**Why this priority**: bugs found once come back unless a test holds them; a coverage map shows where.

**Independent Test**: the coverage map lists every end-user flow from the area audits and, for each, the automated
tests that cover it (by test name) or "none".

**Acceptance Scenarios**:

1. **Given** the list of end-user flows, **When** the coverage auditor searches the test suites, **Then** each flow is
   marked covered (test names given), partly covered (what is missing) or not covered.
2. **Given** a flow that is not covered, **When** the gap is handed over, **Then** it carries a proposed test with a
   pass/fail observable.

---

### User Story 3 - Hand every verified finding to engineering (Priority: P2)

Engineering receives each verified finding as a ready task so fixes can start at once.

**Why this priority**: findings only help once fixed; the handoff format matches what engineering already accepts.

**Independent Test**: the summary lists every verified finding with the date and the placement it was handed over
with; engineering's reply (accepted, placement) is recorded when it arrives.

**Acceptance Scenarios**:

1. **Given** verified findings, **When** the lead sends them, **Then** each carries finding, evidence, proposed change,
   acceptance test and a suggested placement (chore now, new Round 6 id, or Round 7 backlog).

### Edge Cases

- A program cannot start in the audit environment (missing runtime, display, or file): record it as an environment
  limit, not a product defect, unless an end user would hit the same failure.
- A path needs a real model provider: use only the mock/offline providers; record the path as not exercisable and
  audit it from code and tests instead.
- A finding is already fixed on the newest main: re-check on the current tree and record it as fixed.
- Two auditors find the same defect: the lead merges them and keeps both reproductions.
- A program opens a window (the studio is a windowed program): run it only off-screen with a 120-second limit,
  never on the owner's desktop; a run killed at the limit on a user path is a finding (Clarification 3).
- A flow needs a provider key: use an obviously fake test string; never read or copy the real key file.
- A reproduction would write into a real user profile or the shared build output: redirect to a scratch profile
  under the gitignored output folder; if that is impossible, audit from code only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST cover eight areas, one auditor each with its own output file: (1) first run, start
  screen, provider setup, consent and offline fallback; (2) song workspace editing, locks, undo/redo, save and
  reopen, project archive, crash recovery; (3) MIDI import and export, audio render, file formats; (4) the MGL song
  language: parsing, compiling, lint, diagnostics and the guide; (5) AI orchestration: role tasks, budget,
  cancellation and error surfaces, with mock providers only; (6) the studio command line, workspace command line and
  tool servers: help text, exit codes, error messages; (7) an end-user test-coverage map across all flows; (8) user
  documentation and in-app help versus actual behaviour.
- **FR-002**: Auditors MUST exercise the shipped Release programs where the area allows it, from copies or scratch
  profiles under the gitignored output folder, and record the exact command and the observed output for each
  reproduction.
- **FR-003**: Every finding MUST carry: id, area, severity (blocker: crash, data loss or a flow that cannot be
  completed; major: wrong result or a silent failure a user would act on; minor: confusing message, inconsistency,
  missing feedback; polish: wording or presentation), user impact, reproduction, expected versus actual, code
  location (file and line), proposed fix and an acceptance test with a pass/fail observable.
- **FR-004**: A finding MUST be verified either by a reproduction on a shipped program or by a cited code path with a
  short trace showing how the user reaches it; unverified suspicions are listed separately as "leads", not findings.
- **FR-005**: Every finding MUST be checked against the 184 Round 6 features, the Round 7 backlog and the chores
  already queued with engineering (wizard sliders, calibration split v2, prompt-kit keywords, SMF key and tempo);
  duplicates are marked with the existing id.
- **FR-006**: The lead MUST independently repeat every blocker and major reproduction before handing it over and
  record the outcome (confirmed, downgraded, withdrawn).
- **FR-007**: The coverage map MUST list each end-user flow with the covering automated tests by name, or partly
  covered with the missing part, or not covered with a proposed test.
- **FR-008**: The lead MUST write a summary listing all verified findings by severity and area, the coverage map
  totals, the leads not verified, and the handoff record.
- **FR-009**: Every verified finding MUST be handed to the engineering session with a suggested placement; the
  handoff record MUST note engineering's reply when it arrives.
- **FR-010**: The audit MUST NOT change product code, build files, presets, tests, engineering specs or MG ids; MUST
  make no network connection, provider call or spend; MUST NOT read or use the real provider key file; MUST NOT use
  the local model server; and MUST NOT write into the shared build output, agent build slots or a running gate.
- **FR-011**: Auditors MUST write only their own area file; shared files are written by the lead.

### Key Entities

- **Finding**: one verified defect with the fields of FR-003, plus dedup status and verification outcome.
- **Lead**: an unverified suspicion with the reason it could not be verified.
- **Flow**: one end-user path (e.g. "open the studio for the first time with no provider") with its coverage status.
- **Area audit file**: the findings, leads and flows of one area, with the tree commit and the program build used.
- **Summary**: the merged result and handoff record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 8 area files exist, each records the tree commit and the program build it used, and each lists the
  end-user flows it walked.
- **SC-002**: 100% of findings carry every FR-003 field; 0 findings without a reproduction or a cited code path.
- **SC-003**: 100% of blocker and major findings were repeated by the lead with the outcome recorded.
- **SC-004**: 100% of end-user flows in the coverage map have a coverage status; every "not covered" flow has a
  proposed test with a pass/fail observable.
- **SC-005**: 100% of verified, non-duplicate findings appear in the handoff record with a placement.
- **SC-006**: 0 changes outside the audit's own documentation folder, its feature folder and the research ledger;
  0 network requests and 0 spend during the audit.
- **SC-007**: 0 unticked checklist items in the feature's checklists.

## Assumptions

- The Release programs in the main build output are recent enough to audit; the tree commit they were built from is
  recorded, and findings are re-checked against the current source before handover.
- The studio window is audited through its automated test programs, its command-line options and code reading where
  interactive use is not scriptable; no person is asked to use it (no human study).
- Mock and offline providers stand in for real models; paths that need a real model are audited from code and tests.
- "Fully tested" is measured as automated coverage of end-user flows; adding the tests is engineering's work.
- Finding ids use the area prefix (F1-01, F2-01, ...); they are not MG ids.
