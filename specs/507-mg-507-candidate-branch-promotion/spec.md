# Feature Specification: MG-507 Candidate branch promotion

**Feature Branch**: `worktree-agent-ac3a196cae6b5c601` (spec directory `507-mg-507-candidate-branch-promotion`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-507 Candidate branch promotion: Create named alternative from selected candidate. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Main version unchanged; origin and hash retained. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 1 (audition alternatives, the song belongs to the user), section 5 (named
alternatives and branch heads, rejected candidates preserved, no history rewriting) and section 6 (explicit user
promotion, no agent change to accepted main). This is the comparison-phase step after MG-497..MG-506 (browse, compare,
audition, rank): the musician has *selected* one candidate in the comparison and keeps it as a named alternative. It
reuses the MG-388 promotion (one save by the workspace service) and adds what the comparison needs: resolving a
selection (candidate version or MG-363 candidate record), a non-colliding suggested name, a receipt proving main and every
other branch unchanged, and a durable, verifiable origin for every alternative made from a candidate.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: How is "main version unchanged" demonstrated? → A: The receipt carries main's revision token read in the same
  service before and after the save; the test additionally compares every branch record, the history and undo state of
  main and the store's version count for main before and after, and repeats the comparison after reopening a real file.
- Q: Where is the origin persisted? → A: In the existing MG-388 `candidate.promoted` record (written in the same
  transaction as the alternative) plus the MG-363 candidate record it names; no new table or schema migration. The origin
  is derived on read and re-verified against the stored candidate content.
- Q: What if the selection is a candidate version that has an MG-363 record? → A: The newest `candidate.stored` record
  naming that version is attached automatically, so the origin carries task and base version; with no record the origin
  carries the version's own provenance (role, provider) only, and says so (`record` empty).
- Q: May the same candidate be kept twice? → A: Yes (MG-388 allows it); the receipt lists the earlier alternatives of the
  same candidate so the studio can warn, but nothing is refused.
- Q: Is a rejected candidate promotable? → A: Yes; rejection (MG-509) never removes material and promotion does not
  clear a rejection record (the rejection stays in history).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep the selected candidate as a named alternative (Priority: P1)

While comparing candidates the musician selects the one they want to keep exploring and chooses "Keep as alternative".
A name is suggested (never one already in use); the musician accepts or edits it. The song as it stands (main) does not
change at all.

**Why this priority**: This is the feature's core outcome and the acceptance gate (main unchanged; origin and hash kept).

**Independent Test**: Store two candidates for one task, select one by its candidate record, promote with the suggested
name; the new alternative's head is exactly the candidate version with the same content identity; main's head, history
and undo state, and every other branch, are byte-identical before and after.

**Acceptance Scenarios**:

1. **Given** a selected candidate (record or version), **When** the person keeps it as an alternative with the suggested
   name, **Then** a new alternative exists whose head is the candidate version, a promote decision names it, and the
   receipt reports main's revision token identical before and after.
2. **Given** the suggested name, **Then** it is unique among branch names ignoring ASCII case, and it stays unique after
   repeated promotions of candidates from the same assistant.

---

### User Story 2 - See where an alternative came from (Priority: P1)

Days later the musician opens the alternative and asks where it came from: which assistant, provider and model label,
task, base version, candidate content identity, and when and by whom it was kept. The candidate still verifies.

**Independent Test**: After promotion (and after reopening the workspace), the origin of the alternative names the
candidate version, its content hash, the assistant role, provider, task and base version of the record, the decision
and the time; the candidate content still loads and hashes to the same identity.

**Acceptance Scenarios**:

1. **Given** an alternative kept from a candidate, **When** its origin is read, **Then** every origin field is present and
   `verified` is true.
2. **Given** a branch that was not made from a candidate (main, a person's alternative), **Then** reading its origin says
   so explicitly (no invented origin).
3. **Given** one candidate kept twice under two names, **Then** both alternatives report the same origin candidate, and the
   list of alternatives of that candidate names both.

---

### User Story 3 - Refusals change nothing (Priority: P2)

Promotion is refused - with nothing stored - when the selection does not resolve to a verified candidate, the expected
content differs from what was selected, the name collides, an assistant tries to promote, or the workspace is read-only.

### Edge Cases

- Selection names a candidate record whose version was removed by an explicit MG-389 cleanup: refused (`cand.*` or
  `ws.service.revision`), nothing stored.
- Selection is a record hash and the expected hash given does not match the record's candidate content: refused.
- A person's own version selected: refused (not a candidate).
- Suggested name base already taken in several case variants: the next free number is used.
- Rejected candidates (MG-509) can still be kept as alternatives; rejection never deletes material.
- A candidate on an archived branch: still resolvable by version id or record (promotion keeps the version, not the branch).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to keep the selected candidate - identified either by its version or by its stored
  candidate record - as a new named alternative whose head and fork point are exactly the candidate version, in one save.
- **FR-002**: The system MUST suggest an alternative name derived from the assistant role that collides with no existing
  branch name (ignoring ASCII case); the person may replace it.
- **FR-003**: The promotion MUST verify the candidate's content against the identity the person selected before storing
  anything, and refuse otherwise.
- **FR-004**: The promotion MUST leave main and every pre-existing branch unchanged (head, fork point, archived state),
  and MUST return a receipt that reports main's revision token before and after and the list of unchanged branches.
- **FR-005**: The origin of an alternative MUST be readable at any time (also read-only and after reopening): candidate
  version, content hash, assistant role, provider and model label when recorded, task and base version when a candidate
  record exists, decision, actor and time, plus whether the candidate content still verifies.
- **FR-006**: The system MUST list the alternatives already made from a candidate, so the comparison can show "already
  kept as ...".
- **FR-007**: Only the person may promote; locks are untouched (an alternative does not change any branch's music);
  refusals store nothing.
- **FR-008**: The studio MUST offer "Keep as alternative" for the selected candidate from the keyboard, with spoken names,
  showing the suggested name and the origin after promotion.

### Non-functional Requirements

- **NFR-001**: Core logic is Qt-free and network-free; all writes go through the workspace service; no schema migration.
- **NFR-002**: Reading an origin scans at most the bounded candidate event window already used by candidate storage.
- **NFR-003**: Existing MG-388 promotion behaviour and its tests are unchanged.
- **NFR-004**: Origins and receipts carry only ids, content hashes, role/provider/model labels, names and times: never
  prompts, transcripts, credentials or paths.
- **NFR-005**: Evidence: red-phase log before implementation, Release build, targeted tests and the Qt-free core build
  recorded under `.autonomy/evidence/MG-507/`.

### Error states

| Situation | Code | Stored |
|---|---|---|
| Selection empty or neither a version id nor a record hash | `cand.select` | nothing |
| Record unreadable or inconsistent | `cand.record`, `cand.integrity`, `ws.blob.*` | nothing |
| Version unknown | `ws.service.revision` | nothing |
| Not an assistant's version | `ws.promote.candidate` | nothing |
| Expected content differs | `ws.promote.hash` | nothing |
| Name collides / invalid | `ws.service.name`, `ws.version.exists`, `ws.version.name` | nothing |
| Assistant or system caller | `ws.service.not_permitted` | nothing |
| Read-only workspace | `ws.service.read_only` | nothing |

### Key Entities

- **Candidate selection**: the comparison's chosen candidate (version id or candidate record hash) plus the content
  identity the person saw.
- **Promotion receipt**: new alternative, decision, candidate identity, main token before/after, unchanged branches.
- **Alternative origin**: the durable link from an alternative to the candidate it was kept from, with provenance.

### Non-goals

- Applying candidate changes to main (MG-388 staged promotion, MG-508 selective acceptance).
- Renaming or deleting alternatives; cleanup (MG-389).
- Any provider request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested promotions, main's revision token and every other branch record are identical before and
  after.
- **SC-002**: In 100% of tested promotions, the alternative's head content identity equals the selected candidate's, and
  the origin reports the same identity after reopening.
- **SC-003**: Every listed refusal stores nothing (store contents identical).
- **SC-004**: Keeping a selected candidate takes one primary action plus an optional name edit.

## Assumptions

- A candidate is an assistant's saved version (MG-329/MG-363), as defined by MG-388.
- The origin is derived from the existing `candidate.promoted` record and MG-363 candidate records; no new storage table.
- The suggested name pattern is "<role> alternative", then "<role> alternative 2", "3", ... (reversible default).
- MG-497 (candidate browser) is being built concurrently; this feature exposes a selection-based API the browser can call
  and its own minimal keyboard-accessible studio entry.
