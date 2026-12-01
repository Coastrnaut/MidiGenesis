# Feature Specification: MG-509 Reject and retain

**Feature Branch**: `worktree-agent-ac3a196cae6b5c601` (spec directory `509-mg-509-reject-and-retain`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-509 Reject and retain: Reject candidate without deleting its musical material by default. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Decision stored; explicit cleanup and restore options. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Preserve rejected candidates by default, explicit deletion/retention and
storage quota"; no silent deletion of unique history) and section 6 (accept/reject/revise; the person decides). Builds on
MG-363 (stored candidates), MG-389 (storage budget and explicit, previewed cleanup of unreferenced assistant candidates),
MG-507 (candidate selection) and MG-454 (approval inbox rejections of guided-mode patches, which MG-389 already marks).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Where is the decision stored? → A: As append-only workspace records `candidate.rejected` / `candidate.reinstated`
  (schema mg.rejection/1, subject = the candidate version) written in one store transaction; the disposition is their
  fold. Not a decision row (see Assumptions).
- Q: How is "decision stored" demonstrated? → A: Record count +1 exactly, payload fields asserted, every revision, branch
  and blob identical (counts and bytes) before and after, and the disposition is identical after reopening the service.
- Q: How does MG-389 learn about these rejections? → A: Its cleanup list folds the same records into its existing
  `rejected` mark; eligibility rules are unchanged (a rejection never makes a candidate ineligible or eligible).
- Q: Does promotion or partial acceptance clear a rejection? → A: No; only an explicit restore does. Both remain possible
  while rejected (decisions are the person's).
- Q: Concurrency? → A: The current disposition is re-read inside the write transaction, so a double reject from two
  panels is refused (`cand.reject.already`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Reject a compared candidate, keep its music (Priority: P1)

After comparing, the musician rejects a candidate they do not want ("too busy"). The rejection is remembered (who, when,
why), the candidate shows as rejected, and its music stays stored so nothing is lost by accident.

**Why this priority**: Triage of many candidates must be fast and safe; deletion on reject would be irreversible.

**Independent Test**: Reject a candidate; exactly one rejection record exists naming the candidate and its content identity;
the candidate's version, branch and content are byte-identical before and after; reopening shows it rejected.

**Acceptance Scenarios**:

1. **Given** a stored candidate, **When** the person rejects it with a reason, **Then** the rejection (candidate, content
   identity, reason, person, time) is stored and the candidate's music, branch and every other record are unchanged.
2. **Given** a rejected candidate, **When** the workspace is reopened, **Then** it is listed as rejected with its reason.

---

### User Story 2 - Change your mind (restore) (Priority: P1)

The musician later wants the rejected candidate back. They restore it; it is open again and both the rejection and the
restoration remain in the history.

**Acceptance Scenarios**:

1. **Given** a rejected candidate, **When** the person restores it, **Then** it is no longer rejected, its music is
   unchanged, and the history lists the rejection and the restoration in order.
2. **Given** a restored candidate, **Then** it can be rejected again, kept as an alternative (MG-507) or partly accepted
   (MG-508).

---

### User Story 3 - Explicit cleanup only (Priority: P2)

The musician sees, for a rejected candidate, whether it can be removed to free space and exactly what would be removed.
Removal happens only when they confirm that exact plan (the existing explicit MG-389 cleanup); nothing is ever removed
because of a rejection alone.

**Acceptance Scenarios**:

1. **Given** a rejected candidate that nothing else uses, **When** the person asks for options, **Then** they see "restore"
   and "clean up" with the exact plan (versions, branches, content, bytes) and its confirmation code.
2. **Given** a rejected candidate that other work uses (kept as an alternative, named, a base of other work), **Then**
   cleanup is not offered and the reasons are listed.
3. **Given** the confirmed plan, **When** the person cleans up, **Then** exactly that material is removed and the rejection
   record stays in the history.

### Edge Cases

- Rejecting an already rejected candidate, or restoring one that is not rejected: refused, nothing stored.
- Restoring a candidate whose material was cleaned up: refused (nothing to restore).
- Rejection by an assistant or on a read-only workspace: refused.
- Guided-mode patch rejections (MG-454) remain as they are; MG-389 continues to mark them.
- A rejected candidate is still listed by the candidate browser and the decisions panel, marked rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to reject a selected candidate (version or candidate record, verified against the
  content they saw) with an optional reason (at most 2000 bytes).
- **FR-002**: A rejection MUST be stored durably in one transaction as an append-only record naming the candidate, its
  content identity, the candidate record when known, the person and the reason; no music, version, branch, name or stored
  content changes.
- **FR-003**: The person MUST be able to restore a rejected candidate; restoring appends a record and never rewrites the
  rejection.
- **FR-004**: The current disposition (open or rejected) and the ordered history of rejections and restorations MUST be
  readable at any time, also read-only and after reopening.
- **FR-005**: The system MUST offer, per candidate, the explicit options: restore (when rejected), and cleanup (only when
  MG-389 allows it) with the exact previewed plan; otherwise the reasons cleanup is not possible.
- **FR-006**: Rejected candidates MUST be marked as rejected in the MG-389 cleanup list.
- **FR-007**: Removal of material MUST only happen through the explicit, confirmed MG-389 cleanup.
- **FR-008**: The studio MUST offer Reject (Alt+J) and Restore (Alt+R) with the options shown as text, keyboard accessible.

### Non-functional Requirements

- **NFR-001**: Core logic Qt-free and network-free; no schema migration.
- **NFR-002**: Rejection records hold ids, hashes, the person's label and reason only (no prompts or credentials).
- **NFR-003**: Evidence under `.autonomy/evidence/MG-509/`.

### Error states

| Situation | Code | Stored |
|---|---|---|
| Selection unresolvable or other content | MG-507 selection codes | nothing |
| Already rejected | `cand.reject.already` | nothing |
| Not rejected (restore) | `cand.reject.not_rejected` | nothing |
| Material gone (restore) | `ws.service.revision` | nothing |
| Reason over 2000 bytes | `cand.reject.text` | nothing |
| Assistant or system caller | `ws.service.not_permitted` | nothing |
| Read-only workspace | `ws.service.read_only` | nothing |

### Key Entities

- **Rejection record / restoration record**: candidate, content identity, candidate record (optional), person, reason, time.
- **Candidate disposition**: open or rejected, plus the ordered history.
- **Rejection options**: can restore, material retained, cleanup eligible, reasons, exact cleanup plan.

### Non-goals

- Automatic expiry or deletion of rejected candidates; changing the MG-389 eligibility rules beyond marking rejections.
- Any provider request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tested rejections leave every version, branch and stored content byte-identical (one record added).
- **SC-002**: 100% of tested reject/restore sequences produce the expected disposition and ordered history after reopening.
- **SC-003**: Cleanup removes exactly the previewed material in 100% of tested cases and only after confirmation.
- **SC-004**: Reject or restore is one primary action.

## Assumptions

- The rejection is an append-only workspace record (event), not a decision row: MG-389 keeps every version a decision row
  names, so a decision row would pin a rejected candidate against the person's explicit cleanup.
- "Restore" here means withdrawing the rejection; restoring removed material is not possible (backups are separate).
