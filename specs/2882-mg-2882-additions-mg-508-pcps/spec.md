# Feature Specification: Propose a track/bar subset of a candidate (MG-2882)

**Feature Branch**: `feat/r7-g131-roles`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2882. Rule-8 addition to the passed MG-508 (selective acceptance): stage a subset of a
candidate by track and bar and propose it. Locks still refuse; staged changes stay proposals until the person approves.
AC-1: compare preview hash, actual target notes, dependency failures and exactly one revision; no claim for every
cross-boundary selection."

## Clarifications

### Session 2026-12-21

- Q: What is the draft branch of a proposal called? → A: `partial-<target head sequence>` forked at the target head (the existing draft-branch naming of stored candidates, with suffix -2, -3 when taken), so several partial proposals of one song never collide.
- Q: Is the original candidate recorded as a parent of the proposal or of the approved version? → A: No, as in MG-508: only part of it was taken; the proposal's reason names the candidate, its content identity, the selection and the preview identity instead.
- Q: What counts as "the target moved on"? → A: The target branch's head token differs from the token the preview was staged against.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant proposes part of a candidate (Priority: P1)

An assistant (an in-app role or Claude Code over the song workspace) compared a candidate with the song and finds that
only the bass of bars 1-2 is worth keeping. It previews that track/bar subset (the existing MG-508 preview, which writes
nothing) and proposes it: the exact previewed result is stored as one proposal on its own draft branch. The song itself
does not change. The person later approves the proposal through the existing approval of stored candidates, and only
then does the song gain exactly one new version, equal to what was previewed.

**Why this priority**: today only the person can take part of a candidate (direct acceptance); assistants could only
propose whole scores, so a good partial idea had to be re-entered by hand.

**Independent Test**: preview Bass bars 1-2 of a candidate that also changed bar 5, propose it, and check: the
proposal's content identity equals the preview's; the song is unchanged; after the person's approval the song has one
more version whose identity equals the preview's and whose notes equal an independent expectation (the song plus only
the bass changes of bars 1-2).

**Acceptance Scenarios**:

1. **Given** a safe preview of Bass bars 1-2, **When** the assistant proposes it, **Then** exactly one new version exists,
   on a new draft branch forked from the song's current head, authored by the assistant, whose content identity equals
   the preview identity; the song's head is unchanged.
2. **Given** that proposal, **When** the person approves it on the song's branch, **Then** exactly one new version exists
   on the song, its content identity equals the preview identity, and its notes equal the independent expectation (bar
   5's change is not in it).
3. **Given** the proposal, **When** the rest of the candidate (bar 5) is previewed later, **Then** it can still be
   previewed and proposed; the candidate itself is unchanged.

---

### User Story 2 - Unsafe, stale and locked proposals are refused (Priority: P1)

**Why this priority**: a proposal must never carry a partial patch the person could not have accepted directly.

**Independent Test**: each refused case leaves the version count of every branch unchanged.

**Acceptance Scenarios**:

1. **Given** a preview with a dependency problem (conflict, moved outside the selection, chord dependency, nothing to
   take, a held note), **When** it is proposed, **Then** it is refused with `cand.partial.unsafe` naming the first
   problem, and nothing is written.
2. **Given** a safe preview, **When** the song gained a version after the preview, **Then** proposing is refused with
   `ws.service.stale` and nothing is written.
3. **Given** a candidate change to locked material, **When** it is previewed, **Then** the preview is unsafe (conflict)
   and proposing is refused; locks are never changed by an assistant.
4. **Given** a stored proposal, **When** an assistant (not the person) tries to approve it onto the song, **Then** the
   approval is refused and the song is unchanged.

---

### User Story 3 - The checks catch planted faults (Priority: P2)

**Independent Test**: a planted proposal routine that writes on the song's branch, and one that skips the safety check,
are each caught by the same comparisons.

**Acceptance Scenarios**:

1. **Given** a planted routine that stores the preview on the song's own branch, **When** the comparisons run, **Then**
   "target unchanged until approval" fails.
2. **Given** a planted routine that stores an unsafe preview, **When** the comparisons run, **Then** "unsafe refused"
   fails.

### Edge Cases

- A note that sounds across the selection's first or last bar line: handled as in MG-2802 (a note belongs to the bar in
  which it starts; held notes are listed). This feature makes no wider claim about selections that cross other
  boundaries (sections, tempo or meter changes).
- An empty selection (every track, whole song) behaves like the whole candidate restricted by the dependency checks.
- Read-only workspace: proposing is refused (`ws.service.read_only`) and nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An assistant MUST be able to propose a safe selection preview; the proposal MUST be exactly one new version
  on a new draft branch forked from the target's head at preview time, never on the target or main.
- **FR-002**: The proposal's content identity MUST equal the preview identity; the preview identity MUST also equal the
  identity of the person's approved version.
- **FR-003**: Proposing an unsafe preview MUST be refused with `cand.partial.unsafe` and MUST write nothing.
- **FR-003a**: Proposing a preview whose result no longer has the preview identity MUST be refused with
  `cand.partial.preview` and MUST write nothing (as for direct acceptance).
- **FR-004**: Proposing a preview whose target head changed since the preview MUST be refused with `ws.service.stale` and
  MUST write nothing.
- **FR-004a**: Proposing a preview whose result equals the target head MUST be refused with `ws.service.noop` before
  any version or branch is written.
- **FR-005**: Locked material MUST NOT change through a proposal: a locked change is a conflict problem in the preview,
  and the workspace refuses lock changes by assistants.
- **FR-006**: The proposal MUST stay a proposal until the person approves it through the existing stored-candidate
  approval on the target branch; an assistant's approval MUST be refused.
- **FR-007**: After approval the target MUST have exactly one more version, whose notes equal the target before plus only
  the selected candidate changes (independent expectation).
- **FR-008**: The proposal MUST record the candidate, its content identity, the selection (tracks, bars, chords,
  sections) and the preview identity in its reason, so the person sees what part was taken.
- **FR-009**: The candidate version MUST stay unchanged and its other changes MUST stay previewable.
- **FR-010**: No new MCP tool, command-line command or screen element is added by this feature.

### Key Entities

- **Selection proposal**: the stored draft-branch version, its branch, its content identity, the target branch it was
  prepared on, the selection text and the preview identity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 identities equal (preview, proposal, approved version).
- **SC-002**: 0 versions added to the target by proposing; exactly 1 added by the person's approval; exactly 1 added to
  the new draft branch by proposing.
- **SC-003**: 100% of refused cases (unsafe, changed preview, stale, locked, assistant approval, read-only) add 0
  versions anywhere.
- **SC-004**: 2 of 2 planted faults caught.

## Assumptions

- Tests: `backlog.mg_2882.ac01_propose_selection`, `backlog.mg_2882.ac01_refusals`, `backlog.mg_2882.ac01_planted`
  (the ledger row names no test).
- The assistant's identity is the workspace's agent actor; the person's approval uses the existing approval of stored
  candidates (MG-382 origin branch check).
- Exposure through MCP, the studio command line or a screen is a later feature; this one is the core behaviour.
