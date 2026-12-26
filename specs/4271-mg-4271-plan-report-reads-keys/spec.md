# Feature Specification: The report on brief and plan compares keys, not the words for them (MG-4271)

**Feature Branch**: `feat/mg-2715-specfix-1253-4201-4457-4161-4271`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4271 (ledger, predecessor MG-3986). Scope: the report on brief and plan compared the key as words, so a
brief with "E" and a plan in E major gave "changed", and the status line said that they differ. Acceptance: "AC-1: E and
E major, F#m and F# minor, B-flat and Bb major, A# and Bb major are 'kept' [planted: today's comparison] | AC-2: E and E
minor, D minor and F major are 'changed' | AC-3: stored reports are read as they are and not computed again; reports of
texts that were equal before keep their bytes". MG-3986 already compares the key as a key (the same note and the same
mode); this feature names the whole rule, adds the cases that were not tested (A# against Bb major, D minor against F
major) and proves the stored-report rule.

## Clarifications

### Session 2026-12-26

Autonomous run under the owner's standing rule (decision 449): each answer is the recommended, reversible default.

- Q: When are two keys the same? → A: When the key note sounds the same (A# and Bb are one note) and the mode is the
  same; a key written without a mode is major ("E" is E major). Relative keys (D minor and F major) share their notes but
  are different keys, so they are "changed" (FR-001, FR-002).
- Q: What does the report do with a brief key that cannot be read as a key? → A: It compares the words as before; this
  feature does not change that (FR-004).
- Q: Are stored reports of earlier attempts brought up to the new rule? → A: No. A stored report is shown exactly as it
  was written, even when today's rule would give another result; only new attempts use the rule (FR-005).
- Q: How is "keeps its bytes" checked? → A: A report that compared equal texts before (for example "E major" and E
  major) is written byte for byte as before, and a stored report read and written again is byte for byte the same (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same key written another way is kept (Priority: P1)

A person writes the key of the brief as they say it ("E", "F#m", "B-flat", "A#"). The plan names the key in its own way
(E major, F# minor, Bb major). The report says the key was kept, and the status line does not say that they differ.

**Why this priority**: this is the fault: a kept key was reported as changed, so the person was told the plan ignored
the brief.

**Independent Test**: the brief-and-plan report for each pair of AC-1 gives "kept" for the key, and the report's changed
text does not name the key.

**Acceptance Scenarios**:

1. **Given** a brief key "E" and a plan in E major, **When** the report is made, **Then** the key is "kept".
2. **Given** "F#m" and F# minor, "B-flat" and Bb major, "A#" and Bb major, **When** the report is made, **Then** each key is
   "kept" and the changed text does not name the key.

---

### User Story 2 - A different key is still changed (Priority: P1)

**Why this priority**: the fix must never hide a real change of key.

**Independent Test**: the report for each pair of AC-2 gives "changed" for the key, and the changed text names it.

**Acceptance Scenarios**:

1. **Given** a brief key "E" and a plan in E minor, **When** the report is made, **Then** the key is "changed".
2. **Given** a brief key "D minor" and a plan in F major (the relative major), **When** the report is made, **Then** the
   key is "changed".

---

### User Story 3 - Stored reports stay as they were written (Priority: P2)

A person opens the history of earlier plan attempts. Each attempt shows the report it was given at the time, also when
it was made before the key was compared as a key.

**Why this priority**: P2, because it guards the stored history against a silent rewrite; it changes nothing the person
sees today.

**Independent Test**: a stored report that says "changed" for "E" and E major is read back as "changed" and written
again byte for byte; a report of equal texts made today has the same bytes as before.

**Acceptance Scenarios**:

1. **Given** a stored report with the key "changed" for "E" and E major, **When** it is read, **Then** it still says
   "changed" and, written again, has the same bytes.
2. **Given** a brief key "E major" and a plan in E major, **When** the report is made today, **Then** its bytes equal
   those of the report made before MG-3986.

### Edge Cases

- A brief key that cannot be read as a key ("E and dark") is compared as words, as before.
- A plan without a key: the brief's key is used ("brief_used"), as before.
- A different mode on the same note ("E dorian" against E minor) is "changed".
- Spelling of the key note in the report: the brief's text and the plan's text are shown as written; only the result
  is decided by the key rule.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST give "kept" for the key when the brief's key and the plan's key have the same key note
  (by sound, so A# equals Bb and Gb equals F#) and the same mode, a key without a mode counting as major.
- **FR-002**: The report MUST give "changed" for the key when the key note or the mode differs, relative keys included.
- **FR-003**: The report's changed text (the status line) MUST name the key only when the key's result is "changed".
- **FR-004**: A brief key that cannot be read as a key MUST be compared as words, as before.
- **FR-005**: Stored reports MUST be read as they were written and never computed again.
- **FR-006**: A report whose key texts were equal before MUST keep its bytes; a stored report read and written again MUST
  keep its bytes.
- **FR-007**: Tests `backlog.mg_4271.ac01` (kept), `ac02` (changed) and `ac03` (stored reports) MUST cover AC-1, AC-2 and
  AC-3; `backlog.mg_4271.ac01` MUST fail when the key is compared as words again (the plant of AC-1). The words comparison
  also gives "changed" for the AC-2 pairs and stored reports are never computed, so ac02 and ac03 stay green under that
  plant and guard their own rules. No provider, no network.

### Key Entities

- **Key row of the report**: the part "key", the brief's text, the plan's text, and the result (kept, changed or
  brief_used).
- **Stored report**: the report written with a plan attempt and shown in its history.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 4 pairs of AC-1 give "kept" and all 2 pairs of AC-2 give "changed" (6 of 6).
- **SC-002**: With the words comparison planted, at least one AC-1 pair is reported "changed" and the test fails.
- **SC-003**: 100% of the stored reports read in the test keep their result and their bytes.
- **SC-004**: The existing tests of the report (ai.plan_edit_key, core.plan_editing, ai.brief_key_text) pass unchanged.

## Assumptions

- The rule itself came with MG-3986 and is in the product already; this feature adds the missing cases and the
  stored-report proof, and changes product code only if a case fails.
- No golden song, MGL text or CHART changes.

## Dependencies

- MG-3986 (the key read as a key in the brief and in the report).
