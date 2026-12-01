# Feature Specification: MG-384 Selective merge

**Feature Branch**: `worktree-agent-aec94cfe4f4226745` (spec directory `384-mg-384-selective-merge`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-384 Selective merge: Stage region/track merge from alternative using common ancestor. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Conflicting edits reported, no auto overwrite; lock validation. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 "Persistent history and privacy" ("Three-way diff using common ancestor with
stable IDs; no automatic merge of conflicting notes/harmony/plan/locks, no history rewriting") and section 6
(collaborative work on isolated draft branches, merged explicitly by the person). Builds on MG-377 (revision graph and
nearest common ancestor), MG-378 (merge parents recorded with the version), MG-382 (branches, origin guard), MG-383
(identity rules: notes and tracks by stable ID, chords by start tick, sections by start bar, constraints by ID) and the
service's existing merge commit (change kind merge with additional parents).

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker identified.

- Q: Which item is "the same" across base, current and incoming? → A: The MG-383 identities: notes and tracks by stable
  ID, chords by start tick, sections by start bar, constraints by ID. Equality compares the whole item, lock flag included.
- Q: When is a note inside a region or track scope? → A: When on any of the three sides its track is in the chosen track
  list (empty = all) and its start tick is in [region start, region end). Chords and sections use their start; they are
  merged only when asked, constraints only when asked.
- Q: What happens to a plan changed on the incoming branch? → A: It is never merged: a plan conflict is reported and the
  target keeps its plan (a merged music change detaches an attached plan, MG-328 rules).
- Q: How are notes created independently on both branches after the fork with the same ID handled? → A: The incoming
  note gets a fresh ID from the merged score and the renumbering is reported; neither note is lost or overwritten.
- Q: How is "no auto overwrite" demonstrated? → A: A rule-table fixture per item kind plus 300 seeded fork/edit
  scenarios checked by an oracle written in the test: every item changed on both sides differently is a conflict and the
  staged result holds exactly the current value for it; the commit is refused while any conflict remains.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bring the better bass line over from an alternative (Priority: P1)

The musician worked on the "Darker chorus" alternative and wants only its bass track (or only bars 9-16) on main. They
choose the source, the tracks and/or the region; the studio prepares the merge against the version both branches share
and shows what will be taken. Committing creates one new version on main with both versions as parents; the
alternative is unchanged.

**Why this priority**: Selective reuse of alternatives is the purpose of branching.

**Independent Test**: Fork, edit the bass on the alternative and the melody on main, stage a bass-only merge: the result
has main's melody and the alternative's bass; committing records one merge version with two parents; both branches'
earlier versions stay reachable.

**Acceptance Scenarios**:

1. **Given** changes on the incoming side only inside the scope, **When** staged, **Then** they are taken and listed;
   changes outside the scope are ignored.
2. **Given** changes on the current side only, **When** staged, **Then** they are kept unchanged.
3. **Given** a staged merge without conflicts, **When** the person commits, **Then** one version of kind merge is added
   to the target with the incoming version as second parent; no existing version, head or name changes.

---

### User Story 2 - Conflicts are reported, never overwritten (Priority: P1)

When the same note, track, chord, section or constraint changed differently on both sides since the common ancestor (or
was deleted on one side and changed on the other), it is reported as a conflict with base, current and incoming values;
the current value stays; the merge cannot be committed until every conflict is resolved (MG-385).

**Independent Test**: Planted conflicts of each kind; each reported once; the staged result keeps the current values;
commit refused with the conflicts listed and nothing written.

**Acceptance Scenarios**:

1. **Given** a note changed on both sides differently, **When** staged, **Then** one conflict (both changed) and the
   current note kept.
2. **Given** a note deleted on one side and changed on the other, **When** staged, **Then** one conflict (delete/modify).
3. **Given** unresolved conflicts, **When** committing, **Then** refused (merge conflicts) and nothing is written.
4. **Given** a plan changed on the incoming side, **When** staged, **Then** a plan conflict is reported (plans are never
   merged automatically).

---

### User Story 3 - Locks hold (Priority: P1)

Incoming changes to material that is locked in the current version (locked note, locked track, locked chord or
section, region lock) are never applied; they are reported as lock conflicts. The final commit is also checked by the
workspace service's lock check.

**Independent Test**: Lock notes, a track, a chord and a region on main; change them on the alternative; stage: each is
a lock conflict, nothing locked changes; a forced commit attempt of a tampered envelope is refused by the service.

**Acceptance Scenarios**:

1. **Given** a note locked on main and changed on the alternative, **When** staged, **Then** a lock conflict and the
   locked note unchanged.
2. **Given** an incoming note added inside a region lock of main, **When** staged, **Then** a lock conflict.

### Edge Cases

- No common ancestor or its content cannot be read: refused (no ancestor); nothing staged.
- The incoming version is already contained in the target: refused as nothing to merge.
- The target moved after staging: the commit is refused as stale; stage again.
- Notes created independently on both branches after the fork with the same ID: the incoming note gets a new ID
  (reported), never overwriting the current note.
- An incoming note on a track that is not in the result (track outside the scope): a conflict (missing track).
- Read-only workspace: staging works; commit refused (read-only).
- Merging into another branch than the active one: refused by the MG-382 origin guard.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to stage a merge from any branch, version or named version (incoming) into a
  target branch (current), limited by tracks and/or a tick region, optionally including chords, sections and constraints.
- **FR-002**: The base of the comparison MUST be the nearest common ancestor of the two versions; without it the merge
  is refused.
- **FR-003**: Per item: taken from incoming only when the current side is unchanged since the base; kept when only the
  current side changed or both changed identically; otherwise a conflict with base, current and incoming values.
- **FR-004**: No conflicting edit is applied automatically; the staged result keeps the current value for every conflict.
- **FR-005**: Incoming changes to material locked in the current version MUST be lock conflicts; the commit is also
  checked by the service lock check.
- **FR-006**: The plan is never merged; an incoming plan change is reported as a plan conflict.
- **FR-007**: Committing MUST be the person's single compare-and-commit of exactly the staged envelope, kind merge, with
  the incoming version as second parent and a merge decision; refused while conflicts remain, when stale, locked or
  read-only; nothing is rewritten.
- **FR-008**: Staging writes nothing and contacts no provider.
- **FR-009**: Results are deterministic: applied items and conflicts sorted by kind and identity.
- **FR-010**: Independently created notes sharing an ID receive a new ID on merge and the renumbering is reported.

### Key Entities

- **Merge scope**: tracks, region, chords/sections/constraints flags.
- **Staged merge**: target, base/current/incoming revisions, current token, proposed envelope, applied items, conflicts,
  renumbered IDs.
- **Merge conflict**: kind, identity, reason, base/current/incoming values.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the fixture matrix (incoming-only, current-only, identical, both-changed, delete/modify, add/add for each
  item kind), 100% of outcomes match the three-way rule table; 0 conflicting edits applied.
- **SC-002**: 300 seeded random fork/edit scenarios: every non-conflicting incoming change in scope is present in the
  result, every current-only change is kept, and every item changed on both sides differently is a conflict (oracle
  written independently in the test).
- **SC-003**: 0 locked items changed by any staged merge in the lock fixture; the service refuses a tampered commit.
- **SC-004**: After a committed merge, every version of both branches remains reachable and verifiable (graph check).

## Assumptions

- Chords and sections use position identity (MG-383); a chord moved on one side appears as removal plus addition.
- Controller events are part of the track header (compared as a whole).
- The studio surface for choosing scope and resolving conflicts is defined by MG-385; this feature provides the staging
  and commit contract and a studio entry point (merge into the active branch).
- No schema migration: the merge is an ordinary version with two parents (existing revision_parents).

## Non-goals

- Automatic conflict resolution, rebasing or rewriting history; merging the plan text; audio merging.
