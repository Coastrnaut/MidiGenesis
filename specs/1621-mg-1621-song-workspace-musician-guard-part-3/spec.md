# Feature Specification: A merge with a theory finding waits for the person's approval

**Feature Branch**: `feat/spec-ahead-4` | **Created**: 2026-12-22 | **Status**: Draft
**Input**: MG-1621 (CAP-0225 AC-3): a merge that carries a theory finding lists the finding and is refused until the person approves; the
approval is recorded. Test `backlog.cap_0225.ac03_merge_waits_for_finding_approval` [fail: the merge proceeds with the finding unlisted].

**Already on main**: MG-745 implements the rule. The merge's theory findings (register collision, parallel fifths, parallel octaves, chord-fit
drop) are listed in the staged report and the refusal message; a merge with findings is refused (`ws.merge.semantic`) unless the person
approves; an approved merge records "merge; accept_semantic=<n>: <keys>" in the stored version. Test: `core.r6_semantic_merge_scripted_approval`
(tests/workspace/semantic_merge/semantic_merge_approval_check.cpp, registered in tests/core/CMakeLists.txt:481-485). This feature adds only
the acceptance test under the ledger name and closes one gap: with many findings the record is cut at its size limit (2000 bytes), so some
approved findings can vanish from the record without a sign.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Does an agent's approval count? â†’ A: No change from MG-745: approval is an explicit parameter of the person's merge action (never prompted,
  never inferred); agents' merges keep their own review rules
- Q: Should the record be widened instead of cut? â†’ A: No: the 2000-byte limit stays (stored schema unchanged); the record cuts on a whole key
  and says how many more
- Q: Is the new test a copy of the MG-745 check? â†’ A: No: a short check under the ledger name covering listed, refused, approved and recorded,
  plus the many-findings case; the MG-745 check stays as it is

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No merge hides a theory finding (Priority: P1)

A musician merges a branch whose music adds parallel fifths against the main line. The merge lists each finding and stores nothing. Only when
the person approves does the merge store, and the stored version says which findings were approved; when they do not all fit, it says how many
more there were.

**Why this priority**: an unlisted theory problem would enter the main line without anyone choosing it.

**Independent Test**: a planted merge with findings is refused with each finding listed, then stored with the approval recorded; a planted merge
with very many findings records the count and a visible "more" note.

**Acceptance Scenarios**:

1. **Given** a merge whose result adds a theory finding, **When** it is staged, **Then** the report lists every finding with its key.
2. **Given** the same merge without approval, **When** it is applied, **Then** it is refused, every finding key is in the message, and the song is
   unchanged.
3. **Given** the same merge with approval, **When** it is applied, **Then** it is stored and the version records the count and the keys.
4. **Given** a merge with so many findings that the keys do not fit the record, **When** it is approved, **Then** the record keeps the count, the
   keys that fit whole, and "+<m> more", never a key cut in half.
5. **Given** a merge without findings, **When** it is applied, **Then** it is stored as a plain merge with no approval note.

### Edge Cases

- Conflicts and findings together: conflicts are refused first, and the findings are still listed (as today).
- The refusal message has the same size limit; it also ends with "+<m> more" when keys are left out, so the count is always visible.
- Earlier stored versions keep their records as written; nothing is rewritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge whose result adds a theory finding MUST list every finding before it is applied.
- **FR-002**: Applying such a merge without the person's approval MUST be refused and MUST store nothing.
- **FR-003**: An approved merge MUST record the approval in the stored version: the number of findings and their keys.
- **FR-004**: When the keys do not fit the record or the message (2000 bytes each), only whole keys MUST be kept, followed by "+<m> more" for
  the rest. When everything fits, the record and the message MUST be exactly as today.
- **FR-005**: Stored projects replay unchanged; old records are read as they are.

### Key Entities

- **Theory finding**: a problem the merge adds against the target (register collision, parallel fifths or octaves, chord-fit drop), with a
  stable key.
- **Approval record**: the stored version's note of which findings the person approved.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted merge, 100% of findings are listed in the staged report and in the refusal; 0 versions are stored without approval.
- **SC-002**: With approval, exactly 1 version is stored and its record names the count and every key.
- **SC-003**: With at least 100 findings (more keys than fit in 2000 bytes), the record keeps the count, only whole keys, and a "+<m> more" where m equals the keys left out.
- **SC-004**: Planted faults (merge without approval stores; finding left out of the message; key cut in half) make the test fail.

## Assumptions

- Song kinds: workspace songs only; merges exist only between workspace branches (a classic .mgproj has no branches).
- Entry points: the CLI, MCP and studio merge all call the one merge action, so one test covers them.
- "Theory finding" means MG-745's semantic findings; promotion's advisory harmonic interference (MG-1240) is not a merge finding and stays
  advisory.
- Offline; no provider calls or spend; no metric registry rows.
