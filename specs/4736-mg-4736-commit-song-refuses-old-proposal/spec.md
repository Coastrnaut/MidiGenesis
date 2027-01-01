# Feature Specification: commit_song refuses a proposal made on an older song (MG-4736)

**Feature Branch**: `feat/mg-4736-4737-lost-changes`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "MCP workspace.commit_song refuses a proposal that was made on an older revision of the song. Today the
caller's base_revision is never compared with the revision the proposal was made on: proposals A and B on revision 2, commit A
(revision 3), commit B with base_revision 3 stores B's whole older song, and A's change is lost silently. Refuse as stale, name both
revisions, change nothing, say how to go on, keep the proposal. List every other path that commits a stored whole song and whether
it compares its base."

## State on main (2026-12-31)

MG-4670 delivered the refusal of FR-001 to FR-004 in `commitSong` (src/mcp/workspace.cpp, tests in core.mcp_session_song_mg3757) before this
feature reached main. Its code and its sentence stay as they are; nothing of this feature's own code is taken over. This feature brings what
MG-4670 does not hold: a check that plays the case with two parts and reads the notes of both back (stories 1 and 2, SC-001, SC-002), and the
table of every path that commits a stored whole song (FR-005, FR-006), read again on main on 2026-12-31.

## Background

An assistant that writes a song over MCP asks for a change with `workspace.revise_song` and gets a proposal. The proposal holds the
whole song as it would be after the change, not only the change. `workspace.commit_song` makes the proposal the song's new revision.

The caller names a revision when it commits. Only that named revision is checked. A caller that reads the newest revision and names it,
as the refusal for an old name tells it to, can therefore commit a proposal made before another change. The older whole song replaces the
newer one, and the other change is gone from the song without a word. The tool's own description of the revision already promises that
"a change prepared against an older one is refused" (MG-3757).

## Clarifications

### Session 2026-12-25 (autonomous defaults, recorded as reversible decisions)

- Q: Is an old proposal refused, or merged onto the current revision? → A: Refused; the caller proposes again (FR-001, Assumptions).
- Q: Is a refused old proposal kept or removed? → A: Kept, although it can never be committed, so that the same call gives the same
  answer and nothing the caller made disappears (FR-003). It keeps its place in the session's limit.
- Q: Which refusal comes first when both the proposal and the caller's revision are old? → A: The one about the proposal, because
  naming the current revision would not help (FR-001, FR-002).

- Q: What about an old score that a caller sends with a fresh revision token (research report R274)? → A: Only the caller knows which
  version such a score was made from: neither the score text nor the token says it. No check is invented. The limit is written down
  for each such route, with a proposed sentence for its help that the owner decides (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The other change stays in the song (Priority: P1)

An assistant makes two proposals, A and B, on the same revision. It commits A and then B, naming the newest revision both times. B is
refused, and the song still has A's change.

**Why this priority**: this is the lost work.

**Independent Test**: the case is played through the MCP tool calls, and the song is read back afterwards.

**Acceptance Scenarios**:

1. **Given** proposals A (raises the bass) and B (raises the lead) made on revision 2, and A committed as revision 3, **When** B is
   committed naming revision 3, **Then** the call is refused as stale, the song is still at revision 3, and the bass is still raised.
2. **Given** the same state, **When** B is committed naming revision 2, **Then** it is refused as stale in the same words.
3. **Given** one proposal and no other change, **When** it is committed naming the song's revision, **Then** it becomes the new revision,
   as before.

### User Story 2 - The refusal says how to go on (Priority: P1)

The caller reads from the refusal which revision the proposal was made on, which revision the song is at, that nothing was changed, and
that the same change has to be proposed again on the current revision.

**Why this priority**: without it, the caller repeats the call with another revision and is refused again.

**Independent Test**: the refusal text is read, its advice is followed, and both changes are in the song.

**Acceptance Scenarios**:

1. **Given** the refusal of story 1, **When** its text is read, **Then** it holds both revisions, that nothing was stored, and the tool to
   call next.
2. **Given** the refusal, **When** B's change is proposed again on revision 3 and committed naming revision 3, **Then** the song has A's
   change and B's change.
3. **Given** the refusal, **When** the same call is sent again, **Then** the answer is the same refusal, not "unknown proposal": the
   proposal was kept.

### Edge Cases

- The same proposal is committed twice: the first call commits it, the second is refused as an unknown proposal, and no second revision
  is stored (as before).
- The proposal is current but the caller names another revision: refused as stale by the existing check, and the proposal is kept.
- A session restricted to a role: refused as propose-only before anything else, as before.
- A kept proposal still counts against the session's limit of proposals until the session closes, as every proposal that is not
  committed does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Committing a proposal MUST be refused as stale when the revision it was made on is not the song's current revision,
  whichever revision the caller names.
- **FR-002**: The refusal MUST use the existing stale code (`ws.service.stale`) and MUST name the revision the proposal was made on and
  the song's current revision, say that nothing was changed, and say to propose the same change again on the current revision.
- **FR-003**: A refused commit MUST leave the song, its history and the proposal as they were.
- **FR-004**: A proposal made on the current revision MUST commit as before, and the existing refusals (unknown proposal, propose-only,
  a stale name from the caller, no change) MUST keep their codes.
- **FR-005**: The feature's research notes MUST list every product path that commits a stored whole song and say for each whether the
  base stored with the song is compared, so that no other path has this fault unnoticed.
- **FR-006**: The research notes MUST say for every path that takes a whole song or album from the caller whether the program knows the
  version it was made from. Where it knows, another version MUST be refused or merged as a difference. Where it cannot know, the
  notes MUST state the limit and hold the proposed help text. The help and the guides themselves stay unchanged until the owner decides. The check
  itself is the follow-up MG-4772: an optional argument that names the version a score was made from.

### Key Entities

- **Proposal**: a whole changed song held in the session, with the revision it was made on.
- **Song revision**: the opaque name the song tools hand out for the song's current state.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the two-proposal case, 0 of the changes already in the song are lost, whichever revision the caller names.
- **SC-002**: Following the refusal's advice once puts both changes in the song.
- **SC-003**: With the comparison taken out again, the test of story 1 fails.
- **SC-004**: Every existing check of the song tools passes unchanged.

## Assumptions

- A score sent as text with the current token is taken as the caller's complete intention. An older score sent so replaces newer notes;
  the version before it stays in the history and can be restored. This feature does not change that.
- Nothing is merged automatically: the caller proposes again. A merge of two proposals would be a new capability.
- No tool, parameter or tool description is added or changed: the description of the revision already promises this refusal. The guides
  stay as they are.
- Songs written this way live in the session's memory only (MG-3757), so there is no stored data to repair.
- Weaker spots found by the survey of FR-005 in other paths are reported to the engineering lead and not changed here.
