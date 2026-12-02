# Feature Specification: Round 4 integration and reconciliation (MG-610)

**Feature Branch**: `610-mg-610-round-4-integration-and-reconciliation`

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-610 Round 4 integration and reconciliation: Integration gate, readiness report, final reconciliation of all 611 IDs (MG-001..MG-610 plus owner amendment MG-611) and handoff. Round 4 summary (MG-582..MG-611 states, real sub-gates MG-607/608/609, owner-pending items NR-R4, HC-R4, AX-R4, screenshot visual review, listening, MIDI device, GPU console, clean VM, power cut, Ableton manual import; release hold), a Round 4 readiness area, a Round 4 handoff checked against the ledger and linked from the Round 3 handoff, a new checkpoint. Acceptance: every ID present; pending and blocked honest; no fake completion; the reconciliation reports incomplete while MG-607/609/610 are pending and complete once they pass."

## Clarifications

### Session 2026-12-02

Resolved autonomously with documented defaults (owner instruction: work autonomously; no owner blocker involved).

- Q: Do owner-pending real-validation sub-gates (MG-607, MG-608, MG-609 and earlier ones) keep the reconciliation from
  reaching "complete"? → A: No; as in Round 3, completion depends on feature states only; owner-pending sub-gates are
  listed separately and never counted as passed.
- Q: Where does the Round 4 handoff live? → A: A new `docs/round4/handoff.md`, linked from `docs/round3/handoff.md`;
  the Round 3 handoff stays the Round 3 record.
- Q: How is the Ableton manual import tracked when no ledger sub-gate covers it? → A: As an owner check with no mapped
  sub-gate, always owner-pending, citing the MG-295 note; it can only change when the owner records evidence.
- Q: Does the Round 4 summary include MG-611? → A: Yes, when the amendment record is in the ledger (span
  MG-582..MG-611); otherwise MG-582..MG-610.
- Q: Does a pending Round 4 feature in the readiness gate make the verdict "pending" or "no-go"? → A: "pending" for the
  Round 4 area, following the existing precedence (no-go > pending > hold > go); the overall verdict keeps the worst
  area.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner reads where Round 4 stands (Priority: P1)

The owner opens the final reconciliation report after the Round 4 campaign and sees, in one section, every Round 4
identifier (MG-582..MG-610 and the owner amendment MG-611) with its recorded state, which real-validation sub-gates are
still owner-pending, which hands-on owner checks remain (Narrator, high contrast, Axe.Windows, screenshot visual review,
listening, MIDI device, GPU console, clean VM, power cut, Ableton manual import) and that the release stays on hold.

**Why this priority**: The round cannot be closed honestly without one place that states what passed, what is pending
and what only the owner can do.

**Independent Test**: Generate the report from the live ledger; compare the Round 4 section with the ledger records.

**Acceptance Scenarios**:

1. **Given** MG-607, MG-609 and MG-610 are pending, **When** the reconciliation is verified, **Then** the overall result
   is "incomplete" (not "fail"), the Round 4 section lists those three as open and the exit status is success.
2. **Given** every Round 4 feature is recorded as pass and only the owner holds MG-010/MG-135 remain blocked, **When**
   the reconciliation is verified, **Then** the result is "complete" and the Round 4 section says complete.
3. **Given** any owner sub-gate is pending, **When** the report is generated, **Then** it is listed as owner-pending and
   never counted as passed.

---

### User Story 2 - Readiness gate covers Round 4 (Priority: P2)

The release readiness report gains a Round 4 area (MG-582..MG-611) whose status follows the same precedence as the
other areas and whose owner-pending sub-gates (MG-607, MG-608, MG-609) are listed.

**Why this priority**: Readiness is the release-facing summary; Round 4 must not be invisible there.

**Independent Test**: Run the readiness tool on the live ledger and on synthetic ledgers with and without the Round 4
declaration.

**Acceptance Scenarios**:

1. **Given** a ledger with the Round 4 declaration, **When** readiness is computed, **Then** a "round4" area appears
   with its members and status "pending" while any member is pending.
2. **Given** a ledger without the Round 4 declaration, **When** readiness is computed, **Then** no Round 4 area appears
   and no integrity error is raised.

---

### User Story 3 - Next session resumes from a checked handoff (Priority: P2)

A later session (owner or lead) reads the Round 4 handoff: what Round 4 changed, how to resume, the open work, owner
actions, real-run results with the recorded spend, and limitations. The handoff checker fails if any not-passed
Round 4 feature or pending Round 4 owner sub-gate is missing from it.

**Why this priority**: Preserves continuity across sessions without trusting memory.

**Independent Test**: Run the handoff checker and its self-test (mutations: dropped open item, dropped owner row,
missing link).

**Acceptance Scenarios**:

1. **Given** the Round 4 handoff omits a pending Round 4 feature, **When** the checker runs, **Then** it reports an error.
2. **Given** the Round 3 handoff does not link the Round 4 handoff, **When** the checker runs, **Then** it reports an
   error.

### Edge Cases

- Ledger without a Round 4 declaration (older checkouts and fixtures): Round 4 sections are absent; existing MG-301 and
  MG-580 behaviour is unchanged.
- MG-611 absent from a Round 4 ledger (before the amendment): the Round 4 summary spans MG-582..MG-610.
- An owner check maps to a ledger ID that is missing: an integrity error, not a silent skip.
- A Round 4 feature blocked or failed: reported with its blocker; the round is not complete.
- A real sub-gate passed with mock evidence: already rejected by the existing rules; still applies to Round 4 IDs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reconciliation MUST include a Round 4 summary whenever the ledger declares Round 4: the ID span, state
  counts, passed count, the list of not-passed IDs with state, and a Round 4 result (complete/incomplete).
- **FR-002**: The Round 4 summary MUST list every real-validation sub-gate defined for a Round 4 ID with its state and
  note, and count owner-pending sub-gates separately from passes.
- **FR-003**: The Round 4 summary MUST list the owner hands-on checks NR-R4, HC-R4, AX-R4, screenshot visual review,
  listening, MIDI device, GPU console, clean VM, power cut and Ableton manual import, each mapped to the ledger IDs
  whose sub-gates track it and with a derived state (owner-pending unless every mapped sub-gate has passed).
- **FR-004**: An owner check mapped to an ID absent from the ledger MUST be an integrity error.
- **FR-005**: The Round 4 summary MUST state the release hold (OD-4) and MUST NOT report a release as possible.
- **FR-006**: The overall reconciliation result MUST remain "incomplete" while any Round 4 feature is pending and MUST
  become "complete" when all features pass except the owner holds MG-010 and MG-135, with no integrity error.
- **FR-007**: The readiness gate MUST add a Round 4 area (MG-582..last Round 4 ID including recorded amendments) with
  owner sub-gates MG-607, MG-608 and MG-609, only when the ledger declares Round 4.
- **FR-008**: A Round 4 handoff document MUST exist, linked from the Round 3 handoff, covering status, resume commands,
  one-shot prompt, what changed, open work, owner actions, real-run results with spend, known limitations and backlog.
- **FR-009**: The handoff checker MUST verify the Round 4 handoff against the ledger (every not-passed Round 4 ID, every
  pending Round 4 real sub-gate) and the link from the Round 3 handoff; its self-test MUST detect these defects.
- **FR-010**: A new checkpoint MUST link the Round 4 handoff with the first resume command and carry a next-action line.
- **FR-011**: Generated reports MUST be produced only by their scripts; tools MUST NOT edit the ledger, create tags or
  contact a network service.

### Key Entities

- **Round 4 summary**: span, states, not-passed list, real sub-gates, owner checks, release hold, round result.
- **Owner check**: key (e.g. NR-R4), title, mapped ledger IDs, source document, derived state.
- **Round 4 handoff**: the session-continuity document checked against the ledger.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 611 IDs appear in the reconciliation scope; 30 Round 4 IDs appear in the Round 4 summary.
- **SC-002**: With the live ledger at writing time (MG-607, MG-609, MG-610 pending) the result is "incomplete" with 0
  integrity errors; on a synthetic ledger where they pass it is "complete".
- **SC-003**: 10 owner checks listed, none shown as done while a mapped sub-gate is pending.
- **SC-004**: The handoff checker self-test detects every injected Round 4 defect (at least 3 new cases).
- **SC-005**: All existing governance and docs checks stay green.

## Assumptions

- MG-607 and MG-609 are built by other agents; MG-610 is recorded by the lead after them, so this work prepares the
  tools and documents and does not record any feature.
- Owner-check mapping (documented default): NR-R4/HC-R4/AX-R4 -> MG-608; screenshot visual review -> MG-609 (and the
  historical MG-302/MG-431); listening -> MG-092, MG-127, MG-294; MIDI device -> MG-521, MG-523; GPU console -> MG-429;
  clean VM -> MG-123, MG-299, MG-579; power cut -> MG-351; Ableton manual import -> MG-295 is recorded as pass with the
  Ableton Live 12 check noted as separate, so it is tracked as an owner item whose state comes from the handoff (always
  owner-pending until the owner records it).
- Spend figures in the handoff are a dated snapshot; the spend ledger file is authoritative.
- No native build is needed (scripts and documents only).
