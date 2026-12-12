# Feature Specification: The five input-builder step scripts stay readable and first in order (MG-2766)

**Feature Branch**: `feat/mg-1083-2739-python-retire`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2766, extends the passed MG-965 (rule 8; source R8-493: R-IDEA-0032,
docs/lab/round7/python-simplification-input.md lines 26-32, and R-IDEA-0043, baseline-readiness-note.md N1). AC-1:
size and exemptions are tested (governance.r7_experiment_scripts), but the readability and the ordering of the
original five input-builder migrations (research: 'start with e02, e06, e17, e29 and e59') are not guaranteed.
AC-2: the MG-965 wording note (test backlog.r8_493.ac02)."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader follows each of the five input-builder scripts top to bottom (Priority: P1)

A researcher opens one of the five scripts research named first (E02, E06, E17, E29, E59: the ones that built their
inputs in Python before Round 7) and reads it top to bottom: a short opening description says it is "the step list",
names the C++ file that now holds the analysis and says that `entry analyze` writes the result; the script is 50-120
lines and imports no private statistics, SMF, validity or process helper.

**Why this priority**: research's target shape (load, call the CLI per arm, one statistic call, write the result) is
only useful if a reader can see where each part went.

**Independent Test**: `backlog.r8_493.ac01` passes on the tree and refuses the planted copies.

**Acceptance Scenarios**:

1. **Given** the five scripts, **When** the check runs, **Then** each is 50-120 lines, its opening description holds
   "the step list", its own `tools/evidence/entries/eNN.cpp` path (which exists) and "entry analyze", and none imports
   stats, smf, validity or subprocess.
2. **Given** a planted copy over 120 lines, or with an opening description lacking its C++ path, **When** the check
   runs on it, **Then** it is refused with the rule named (`lines`, `cpp-file`).

---

### User Story 2 - The five migrations came first, in research's order (Priority: P1)

A reviewer checks that the five input builders were the first Round 7 entry migrations, in research's order: E02,
E06, E17, E29, E59 name MG-930, MG-931, MG-932, MG-933 and MG-934, and every other entry script names a later
migration id.

**Why this priority**: the suggested order put the hardest scripts first; the record should show it was kept.

**Independent Test**: the same test's ordering part; planted swapped ids and a later entry naming a lower id fail.

**Acceptance Scenarios**:

1. **Given** the tree, **When** the check runs, **Then** the five ids are MG-930..934 in that order and every other
   `eNN/analysis.py` names a first Round 7 id above MG-934.
2. **Given** a planted set with E06 and E17 ids swapped, or another entry naming MG-929, **When** the check runs,
   **Then** it is refused with `order` named.

---

### User Story 3 - The MG-965 wording note is checked under this feature's id too (Priority: P2)

`backlog.r8_493.ac02` runs MG-2765's wording-note check on the same note and ledger record (same AC text).

**Independent Test**: `backlog.r8_493.ac02` passes.

### Edge Cases

- E48 and other named exemptions of `governance.r7_experiment_scripts` are not among the five; this check adds no
  exemption and reads no exemption file.
- A script's "first Round 7 id" is the first `MG-93x` or `MG-94x` in its opening description; ids of shared
  commands (MG-909, MG-917..920) are below 930 and ignored.
- An entry script without any such id is refused (`order`: no migration id).

## Clarifications

### Session 2026-12-12

- Q: What is a script's "opening description"? → A: the text between the first two triple-quote markers (`"""`) at the top of the file (lead default, reversible).
- Q: How is an import detected without parsing Python? → A: a line that starts with `import X` or `from X import`, or a comma list after `import` naming X, for X in stats, smf, validity, subprocess (plain text, no pattern language).
- Q: Does the order rule read git history? → A: no; it reads the ids the scripts name (git history order differs from id order because E59 landed first, which research's list does not constrain).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST hold each of the five scripts to 50-120 physical lines (rule `lines`).
- **FR-002**: Each of the five opening descriptions MUST contain "the step list" (`steps`), its own
  `tools/evidence/entries/eNN.cpp` path, which MUST exist (`cpp-file`), and "entry analyze" (`analyze`).
- **FR-003**: None of the five MAY import stats, smf, validity or subprocess (`import`).
- **FR-004**: The five MUST name MG-930..934 as first Round 7 id in the order E02, E06, E17, E29, E59, and every other
  `scripts/experiments/eNN/analysis.py` MUST name a first Round 7 id above MG-934 (`order`).
- **FR-005**: Planted inputs (one per rule above: lines, cpp-file, steps, analyze, import, order-swap, order-low) MUST
  each be refused with their rule named; the test passes only when all are.
- **FR-006**: `backlog.r8_493.ac02` MUST run the MG-2765 wording-note check (FR-003/FR-004 of MG-2765).
- **FR-007**: No experiment script, registration, frozen pin, exemption file or MG-965 gated spec file changes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 input-builder scripts pass every rule; every other entry script (37) passes the order rule.
- **SC-002**: 7 of 7 planted inputs refused with the right rule.
- **SC-003**: 0 bytes change under `scripts/`, `specs/965-*`, `tests/governance/portability/`.

## Assumptions

- "Readable top to bottom" is checked by the opening description naming where each part went plus the size bound;
  a human readability judgement beyond that is not automated (recorded, not claimed).
- Research's order is the list order in python-simplification-input.md step 1; the ids MG-930..934 were allocated
  in that order (round7-plan.md).
- Offline; no Python is run (the scripts are read as text).
