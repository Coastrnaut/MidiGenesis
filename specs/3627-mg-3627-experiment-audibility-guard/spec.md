# Feature Specification: Experiment audibility guard (MG-3627)

**Feature Branch**: `speckit/f-scoring` (implemented on main in 857ae5b1a and 8408dde6b)

**Created**: 2026-12-17

**Status**: Implemented (gated green in batch gate 20261217T051341Z, source 4e3baefae); specification written after the fact

**Input**: User description: "MG-3627 Experiment audibility guard: experiments refuse to credit a velocity cell that has no passing MG-3608 audibility receipt (decisions 108 and 110); a proposal using a cell without a receipt, or with a failing one, is refused with the cell named."

## Context

Owner decisions 108 and 110 allow a note softer than anything the parent song used on that track only when a REAPER
calibration receipt proves the cell is audible (peak above -60 dBFS and enough momentary loudness; MG-3608). MG-3608
built the receipts and the product command `studio audibility check` (src/cli/studio/studio_audibility.cpp over
src/analysis/audibility.cpp), which lists a candidate's new low velocities and refuses any cell without a passing
receipt on the same pinned template, kit and REAPER version. This feature makes the experiment runner (the workspace
flow behind `midigenesis experiment`) apply that guard to every shortlisted choice before it is recommended. Owner
decision 140 adds a kit key map: newly silent notes or notes on unprobed keys refuse the choice unless MG-3608 key
receipts from the same receipts folder clear them. The independent acceptance tool reads these records as a reader
only; its own rules are outside this feature. Predecessor: MG-3608.

## Clarifications

### Session 2026-12-17

Questions resolved autonomously with documented defaults that follow the built code and the ledger acceptance (owner standing rule: no blocking questions).

- Q: Which tracks define the "parent lane minimum" when a song has several tracks with the same name? → A: Tracks are matched by name; the minimum is taken over the parent's notes on that name, and a child track whose name is absent from the parent has no minimum (no receipt needed under this rule).
- Q: When the receipt check itself cannot run, must the refusal still name the cells? → A: Yes. The ledger acceptance says every refusal names the cell, so the guard lists each new low note with its track, tick, key, velocity and parent minimum, and the reason "audibility check failed".
- Q: Are choices outside the shortlist checked? → A: No. The guard runs on shortlisted choices only, because only they can be recommended; the ranking is reported unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No new low velocity, no receipt needed (Priority: P1)

A shortlisted choice whose notes are all at or above the parent's quietest velocity on the same track passes the
guard with no receipts.

**Why this priority**: The guard must not block ordinary choices.

**Independent Test**: A child that only raises velocities gives outcome "ok", 0 new low notes, 0 receipts needed.

**Acceptance Scenarios**:

1. **Given** a parent with velocities 60, 70, 80 on track Bass and a child with 60, 90, 80, **When** the guard runs,
   **Then** the outcome is ok with no receipt needed.

---

### User Story 2 - A low cell without a passing receipt is refused, named (Priority: P1)

A shortlisted choice with a note softer than the parent's lane minimum is refused and leaves the shortlist unless a
passing receipt proves that cell. The refusal names each refused cell (cell id and reason) when receipts are checked,
or each note (track, tick, key, velocity, parent minimum) when no receipts are bound.

**Why this priority**: Ledger acceptance.

**Independent Test**: With no binding, the child with a velocity-50 note on Bass (parent minimum 60) is refused naming
key 40, velocity 50. With receipts, the check's per-cell status decides: "no receipt for this cell" and "no passing
receipt (fail)" refuse with the cell id; "proven" passes.

**Acceptance Scenarios**:

1. **Given** no `audibility` binding and a new low note, **When** the guard runs, **Then** the outcome is refused,
   reason "no audibility receipts bound", each note listed with status refused and reason "no receipt for this cell".
2. **Given** a binding and a cell without a receipt, **When** the check runs, **Then** refused, the note row carries the cell id and "no receipt for this cell".
3. **Given** a binding and a failing receipt, **When** the check runs, **Then** refused with "no passing receipt (fail)" and the cell id.
4. **Given** a binding and a passing receipt, **When** the check runs, **Then** outcome ok and the choice stays shortlisted.
5. **Given** a refused shortlisted choice, **When** the run decides, **Then** it is removed from the shortlist and not recommended.

---

### User Story 3 - Receipts are bound safely (Priority: P1)

The plan binds `audibility` = {setup pinned by path and sha256, receipts folder}. The binding is local only; a binding
missing a part, a setup whose hash does not match, or a remote (MCP) request is refused.

**Why this priority**: A receipt only means something on the exact setup it was made with.

**Independent Test**: A binding without receipts, and one whose setup sha256 is wrong, are both refused.

**Acceptance Scenarios**:

1. **Given** `audibility` without `receipts`, **When** the guard runs, **Then** it is refused as malformed.
2. **Given** a setup hash mismatch, **When** bound, **Then** it is refused as stale.
3. **Given** the check tool fails to run, **When** the guard runs, **Then** the choice is refused ("audibility check failed: ..."), never credited.

---

### User Story 4 - Kit key map: newly silent and unprobed notes (decision 140) (Priority: P2)

With a pinned key map (`keymap`: path, sha256, optional report_only), each shortlisted choice is checked for notes that
became silent on the kit or sit on keys the map has not probed. Such notes refuse the choice (codes silent_new,
needs_probe with counts) unless MG-3608 key receipts from the plan's receipts folder prove them; with report_only the
result is reported but does not refuse.

**Why this priority**: A note on a key the instrument does not sound is a silent cell, the same failure as an inaudible velocity.

**Independent Test**: A note moved off the mapped keys gives silent_new 1, refused, codes [silent_new], receipts "none
supplied"; with report_only it is not refused; an unchanged pair has silent_new 0.

**Acceptance Scenarios**:

1. **Given** a key map with keys 40-42 on Bass and a child moving a note to key 30, **When** checked without receipts, **Then** silent_new 1 and refused.
2. **Given** the same with report_only, **When** checked, **Then** not refused.
3. **Given** a refused key-map check on a shortlisted choice, **When** the run decides, **Then** its audibility outcome becomes refused with reason "decision 140: silent_new 1" and it leaves the shortlist.

### Edge Cases

- A track absent from the parent has no lane minimum, so its velocities need no receipt under this rule.
- Only shortlisted choices are guarded; non-shortlisted rows are not checked.
- A receipt on a different template, kit/FX state or REAPER version does not count (reason names the difference; MG-3608).
- Receipts that disagree for one cell refuse it ("receipts disagree for this cell").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The runner MUST compute, for each shortlisted choice, the notes whose velocity is below the parent's minimum velocity on the track with the same name.
- **FR-002**: With no such note, the guard MUST return outcome ok, new_low_notes 0, receipts_needed 0.
- **FR-003**: With such notes and no `audibility` binding, the guard MUST refuse with reason "no audibility receipts bound" and list every note (track, tick, key, velocity, parent_min) with status refused.
- **FR-004**: With a binding, the guard MUST require exactly {setup, receipts}, a setup matching its sha256 and a local (non-remote) request, and MUST ask `studio audibility check CHILD --parent PARENT --setup SETUP --receipts DIR --json`.
- **FR-005**: The guard MUST return the check's outcome, new_low_notes, proven and refused counts, and every non-proven note with its cell id and reason.
- **FR-006**: If the check cannot run or exits with an error, the guard MUST refuse with reason "audibility check failed: ..." and MUST name every new low note (track, tick, key, velocity, parent_min) so the refused cells stay identifiable.
- **FR-007**: A choice whose guard outcome is not ok MUST be removed from the shortlist and MUST NOT be recommended.
- **FR-008**: The plan keys `audibility` and `keymap` MUST be optional; plans without them keep working, and choices without new low notes need nothing.
- **FR-009**: With `keymap` = {path, sha256, optional report_only boolean}, the runner MUST record per shortlisted choice the silent-note report, refuse the choice when it is refused (codes silent_new / needs_probe with counts in the reason), and clear cells only with MG-3608 key receipts from the plan's receipts folder (local runs only).
- **FR-010**: The guard MUST NOT change scores, eligibility, the ranking or the 0.90 gate; it only removes shortlisted choices.
- **FR-011**: The guard MUST run offline on local files and MUST NOT render audio or start REAPER.

### Key Entities

- **Audibility binding**: setup {path, sha256}, receipts (folder path, local).
- **Low note**: track, tick, key, velocity, parent_min.
- **Audibility record** (per shortlisted row): outcome ok|refused, new_low_notes, receipts_needed or proven/refused, reason, notes [low note + cell_id, status, reason].
- **Key map binding**: path, sha256, report_only.
- **Silent report**: silent_new, unknown_new, refused, codes, receipts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of refused low-velocity cells in the tests are named (cell id with receipts, note fields without).
- **SC-002**: 0 choices with a new low note reach the shortlist without a passing receipt in the tests.
- **SC-003**: Choices with no new low note pass with 0 receipts needed.
- **SC-004**: `core.experiment_audibility_guard` passes in the Release suite and the product gate.

## Assumptions

- Receipt validity (thresholds, pinned template, kit, REAPER version, gate length) is decided by MG-3608's `studio audibility check`; this feature trusts its per-cell verdict.
- The test stubs the check with its documented result shape; MG-3608's own tests (`cli.audibility`, `analysis.audibility_*`) cover the command.
- The private receipts and setups live outside the repository.
