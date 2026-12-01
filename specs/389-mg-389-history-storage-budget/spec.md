# Feature Specification: MG-389 History storage budget

**Feature Branch**: `worktree-agent-aff07b9121ee7c764` (spec directory `389-mg-389-history-storage-budget`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-389 History storage budget: Measure growth, compress/deduplicate immutable payloads safely. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No implicit deletion of history; user-visible storage warnings and explicit cleanup. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 ("Preserve rejected candidates by default, explicit deletion/retention and
storage quota"; "no silent deletion of unique history"; "no history rewriting"; content-addressed blobs) and MG-321
(blob store: every payload stored once under its content hash). Builds on MG-329/MG-363 (candidates saved as assistant
versions on their own draft branches), MG-388 (promotion) and MG-347 (backups may keep earlier copies).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker; one item reported to the lead (compression, below).

- Q: How is deduplication shown and kept safe? → A: Payloads are already stored once per content hash (MG-321). The report
  measures it: the bytes the versions refer to (each reference counted) against the bytes actually stored, and the
  bytes each version added when it was saved (growth per version). Nothing is rewritten to deduplicate.
- Q: Is stored content compressed? → A: Not in this feature. Compressing stored payloads changes the storage format of
  every content item (a schema migration and a new verification rule) and is reported to the lead as a follow-up
  decision; this feature measures and reports the stored size honestly instead of claiming compression.
- Q: What can explicit cleanup remove? → A: Only assistant candidates the person selects that were never accepted, merged,
  promoted, named or used as the base of other work: the candidate's own draft branch, its single version and the
  content items no other record uses. Accepted or main history is never offered. Each removal is confirmed against an
  exact preview (items and bytes) and recorded in an append-only cleanup record.
- Q: What is the default quota? → A: 2 GiB of stored content with a warning from 80%; the person can change it (stored as
  an append-only setting, newest wins). Reaching it only warns; nothing is ever removed automatically.
- Q: Which candidates are preserved by default? → A: All, including rejected ones; the cleanup list marks those with a
  recorded rejection, but selection is always the person's.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how much the history uses and how it grows (Priority: P1)

A musician whose song has hundreds of versions and many assistant candidates wants to know how much space the history
takes, what takes it (versions, candidates, drafts, transcripts) and how much content sharing saves.

**Independent Test**: A history with repeated content shows stored bytes per content kind, versions and candidates
counted, referenced bytes larger than stored bytes by exactly the shared amount, and growth per version that adds up to
the stored total of version content.

**Acceptance Scenarios**:

1. **Given** ten versions where the last restores the first, **When** the report is computed, **Then** the restored version
   adds no new bytes and the shared bytes equal the referenced bytes minus the stored bytes.
2. **Given** assistant candidates, **Then** they are counted separately with the bytes only they use.

---

### User Story 2 - Warnings before space runs out (Priority: P1)

The musician sets a storage budget (or keeps the default); when the stored content passes 80% the studio says so, and
past 100% it says the budget is exceeded, while every version stays.

**Acceptance Scenarios**:

1. **Given** a budget of 1 MiB and 0.9 MiB stored, **Then** the warning level is "approaching" with the numbers.
2. **Given** stored content over the budget, **Then** the level is "over" and nothing is removed.
3. **Given** a new budget set by the person, **When** the workspace reopens, **Then** the budget is still in effect.

---

### User Story 3 - Explicit cleanup of unwanted candidates (Priority: P2)

The musician removes assistant candidates they do not want to keep: the studio lists the eligible candidates (with
rejected ones marked), previews exactly what will be removed and how much space it frees, and removes them only after
confirmation. Everything else is untouched; the removal itself is recorded.

**Independent Test**: Preview two eligible candidates; the confirmed cleanup removes exactly their branches, versions and
unique content; every other branch head, version, name and shared content item remains and verifies; the graph check is
clean; ineligible candidates (accepted, promoted, named, merged, used as base) are refused; a preview that no longer
matches the workspace is refused.

### Edge Cases

- Content shared between a candidate and a kept version (for example an accepted candidate's score): never removed.
- A candidate that became the base of later work, a merge parent, a promoted alternative head or a named version:
  not eligible.
- Preview made, then the workspace changes: the confirmation no longer matches and nothing is removed.
- Read-only workspace: report and warnings work; cleanup is refused.
- An assistant may never clean up; only the person.
- Removal can not be undone; earlier backups may still contain the removed candidates (stated in the confirmation).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST report stored bytes and item counts per content kind, version count, candidate count and
  bytes only candidates use, checkpoint draft bytes and the total.
- **FR-002**: The system MUST report deduplication: bytes referenced by all versions (each reference counted), bytes
  stored for them, and the shared difference; and growth per version (bytes first stored with each version).
- **FR-003**: The person MUST be able to set a storage budget (bytes, warning percentage); the default is 2 GiB at 80%.
- **FR-004**: The system MUST classify the stored total against the budget as ok, approaching or over, and the studio
  MUST show the level with the numbers.
- **FR-005**: The system MUST NOT delete anything because of the budget or automatically for any reason.
- **FR-006**: Cleanup MUST list only eligible candidates (assistant version alone on its draft branch, not referenced by
  any other version, branch, decision, task, checkpoint, name or kept content), marking those with a recorded rejection.
- **FR-007**: Cleanup MUST be a preview (items, content items, bytes freed, a confirmation code) followed by a
  confirmation that names that code; any difference refuses the cleanup with nothing removed.
- **FR-008**: A confirmed cleanup MUST remove exactly the previewed branches, versions and unique content in one save and
  append a cleanup record (who, when, which branches, versions and content identities, bytes freed).
- **FR-009**: Only the person may change the budget or confirm cleanup.

### Non-functional Requirements

- **NFR-001**: Core logic Qt-free and network-free; no schema migration; removals only through the workspace service.
- **NFR-002**: The report reads one consistent snapshot and writes nothing.

### Non-goals

- Compressing stored payloads (reported to the lead); deleting main or accepted history; automatic retention; deleting
  transcripts (MG-492 already offers that); cleaning backups (MG-348 rotation).

### Error states

- `ws.storage.quota` invalid budget; `ws.cleanup.ineligible` (with the reason); `ws.cleanup.changed` (confirmation code
  differs); `ws.cleanup.empty`; `ws.service.not_permitted`; `ws.service.read_only`; `ws.store.*`.

### Data ownership

The workspace service is the only writer; removal uses new storage operations reachable only from the service.

### Key Entities

- **Storage report**: per-kind totals, versions, candidates, drafts, referenced/stored/shared bytes, growth per version.
- **Storage budget**: limit bytes, warning percent, who set it and when.
- **Cleanup preview**: candidate versions with branch, reason marks, content items, bytes freed and confirmation code.
- **Cleanup record**: append-only event of a confirmed cleanup.

## Success Criteria *(mandatory)*

- **SC-001**: For a planted history the reported shared bytes equal referenced minus stored exactly and growth per version
  sums to the stored bytes of version content.
- **SC-002**: Over-budget and approaching levels are reported at the exact thresholds and nothing is removed (stored
  content identical before and after the check).
- **SC-003**: A confirmed cleanup frees exactly the previewed bytes; every kept version still loads and verifies and the
  graph check is clean.
- **SC-004**: Every ineligible candidate and every stale confirmation is refused with nothing removed.

## Assumptions

- "Candidate" is an assistant-authored version alone on a non-main draft branch (MG-388 definition).
- A recorded rejection is a reject decision whose base is the candidate or a guided-mode patch rejection naming it.
- Freed bytes are the content items removed; the database file may shrink only after the engine reclaims pages.
