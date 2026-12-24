# Feature Specification: A late tool answer names what was stored (MG-4285)

**Feature Branch**: `fix/mg-4283-4285-true-messages`

**Created**: 2026-12-23

**Status**: Draft

**Input**: "An MCP tool finishing after its time limit answers mcp.tool.timeout although it already stored candidates (evolve.search can lose
its result). The answer must name what was stored, or nothing is stored. Choose the smallest honest way." Made wider by the lead on
2026-12-23: "The answer after a stored change names what was stored, whatever comes later; 'retry' is only said when nothing was stored. Go
through every tool that stores, with a table in the spec."

A tool call has 10 seconds. The server looks at the clock only when the tool has finished. If the time is over, it throws the tool's answer
away and sends `mcp.tool.timeout`, "retry with a smaller request". A tool that stores something has stored it by then. `evolve.search` stops
its search at the time limit on purpose, stores the best versions it has and answers with their ids. That answer always comes after the
limit, so it is always lost. The AI client tries again, and stored versions nobody knows of fill the session's 32 places. With `song.merge`
and `song.promote` it is worse: the song has a new version, and the AI client is told to do it again.

The time is not the only thing that comes after the storing. The answer can be too large, it can have a wrong form, and something can go wrong
inside the tool after it stored. Each of these replaces the tool's answer with a refusal that does not say what was stored.

## Clarifications

### Session 2026-12-23

No person was asked. Each answer is the careful and reversible default.

- Q: Name what was stored, or undo it? → A: name it: the tool's own answer already does (FR-001).
- Q: Does a late refusal of a storing tool stay as it is? → A: yes; it can say what was kept, for example after a part of a draft was stored
  (FR-001).
- Q: May a storing tool start when no time is left? → A: no; then nothing is stored and the answer says so (FR-002).
- Q: Does the answer get a new field "late"? → A: no; `evolve.search` already reports `stop_reason` "deadline" (FR-005).
- Q: Is a lost answer sent as a success when the change was stored? → A: no; its fields are gone, so it stays a refusal with its code, and the
  words name what was stored (FR-006).
- Q: Is it also said when nothing was stored? → A: yes; then the client knows that a new call does no harm (FR-007).
- Q: What if the server cannot see what is stored? → A: it says so; it never guesses (FR-007).
- Q: Do the refusals of a merge that moved or has conflicts change? → A: no; they already say that nothing was written (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A search that ran out of time still gives its result (Priority: P1)

An AI client starts a search that needs more than the time limit. It wants the best versions found so far.

**Why this priority**: the work is done and stored; only the answer is lost.

**Independent Test**: a real `evolve.search` call to the server with a short time limit and a large search; compare the ids in the answer with
`candidate.list`.

**Acceptance Scenarios**:

1. **Given** a search that reaches the time limit after it accepted a version, **When** the answer comes, **Then** it is a result, says that
   the search stopped at the deadline, and names every stored candidate.
2. **Given** a search that reaches the time limit before it accepted a version, **When** the answer comes, **Then** it is
   `mcp.tool.timeout` and says that nothing was stored.

---

### User Story 2 - No storing tool hides what it stored (Priority: P1)

The same holds for every tool that can store a candidate or change the song.

**Why this priority**: the check that loses the answer is one place for all tools.

**Independent Test**: a test tool that stores a candidate and finishes after the limit.

**Acceptance Scenarios**:

1. **Given** a storing tool that finishes late with a result, **When** the answer comes, **Then** the tool's own result is sent.
2. **Given** a storing tool that finishes late with a refusal, **When** the answer comes, **Then** the tool's own refusal is sent, because it
   says what was or was not kept.
3. **Given** a time limit that is over before a storing tool starts, **When** it is called, **Then** the tool does not run, and the answer is
   `mcp.tool.timeout` and says that nothing was stored.

---

### User Story 3 - Reading tools keep their time limit (Priority: P2)

A tool that only reads or exports loses nothing when its late answer is refused.

**Why this priority**: it keeps the rule that existing clients and tests know.

**Independent Test**: the existing check with a slow reading tool.

**Acceptance Scenarios**:

1. **Given** a tool that only reads or exports, **When** it finishes late, **Then** the answer is `mcp.tool.timeout`, as before.

---

### User Story 4 - A merge is never done twice because its answer was lost (Priority: P1)

An AI client merges a branch into the branch that the person allowed. The song has a new version. Whatever happens after that, the client
must learn it.

**Why this priority**: this is the person's song, not a temporary candidate.

**Independent Test**: a real song in memory, the server started for merges, and `song.merge` with a clock that is over when the merge is
stored; compare the version in the answer with the head of the branch.

**Acceptance Scenarios**:

1. **Given** a merge that is stored after the time limit, **When** the answer comes, **Then** it is the merge's own result and names the new
   version and its revision token.
2. **Given** a storing tool whose answer is too large, has a wrong form, or is lost by an unexpected error, **When** the refusal comes,
   **Then** it says which of these happened, names everything that was stored during the call, says not to send the call again, and has no
   advice to retry.
3. **Given** the same three failures of a storing tool that stored nothing, **When** the refusal comes, **Then** it says that nothing was
   stored.
4. **Given** a draft of a whole song that fails after its first stage was stored, **When** the refusal comes, **Then** it keeps its own reason
   and names the drafts that are there.
5. **Given** a merge refused because the song moved or has conflicts, **When** the refusal comes, **Then** it is the same as before.
6. **Given** a patch of a chart that was kept with the song, **When** its answer is lost, or the tool says "refused" because the storing was
   reported as failed, **Then** the answer names the kept candidate and says not to send the call again.

### Edge Cases

- `melody.harmonize` checks the clock itself before it stores and says "nothing was stored": this answer now reaches the client unchanged.
- A tool that stores and then removes its candidates again, because a later check failed: nothing is left, so nothing is named.
- A tool that removes something (`candidate.discard`, `edit.undo`, `workspace.close_session`): what is no longer there is named.
- The server cannot read what is stored, for example because the disk fails: the refusal says that it is not known and that the client must
  look before it sends the call again.
- More than 20 stored things: 20 are named, and the number of the others is given.
- The person changes the same song in another program at the same moment: the refusal says "stored during this call", which stays true.

## Every tool that stores

"Lost" is what could replace the answer after the storing before this feature: the time limit (T), the size limit (S), a wrong form (F), an
unexpected error (E), or the tool's own refusal after storing (R).

| Tool | What it stores | What its own answer names | Lost |
|------|----------------|---------------------------|------|
| `song.merge`, `song.promote` with `apply` | a new version of the granted branch | `result.revision`, `result.token` | T S F E, R: the new version could not be read back |
| `song.propose` | a draft branch with one version | `candidate_revision`, `candidate_hash`, `candidate_branch` | T S F E |
| `song.compose_draft` | a draft branch for each stage and kept round | `proposal_branch`, `composed_branch`, number of stages | T S F E, R: a later stage failed |
| `mgl.compile_candidate`, song | a draft branch with one version | `candidate_revision`, `candidate_hash`, `candidate_branch` | T S F E |
| `mgl.compile_candidate`, session | a candidate, and a session project when none was given | `candidate_id`, `project_id` | T S F E |
| `chart.patch` | a kept candidate in the song's list, no branch | `candidate` | T F E, R: the save was reported as failed |
| `evolve.search` | up to `keep` candidates | `stored`, one id each | T (always, when the time ends the search) S F E |
| `edit.apply`, `generator.apply`, `harmony.apply`, `melody.apply_motif`, `melody.harmonize`, `rhythm.apply`, `arrangement.apply`, `evolve.refine_keep` | one candidate | `candidate_id`, `revision` | T S F E |
| `candidate.create` | one candidate | `candidate_id`, `revision` | T F E |
| `workspace.create_song` | a song with its first version | `song_id`, `revision` | T F E, R: the new song could not be read back |
| `workspace.revise_song` | a proposal | `proposal_id` | T F E |
| `workspace.commit_song` | a new version of a session song | `revision` | T F E, R: the new version could not be read back |
| `workspace.open_session` | a session | `session_id` | T F E |
| `edit.undo`, `candidate.discard`, `workspace.close_session` | nothing; they remove | the undone candidate; `discarded`; `closed` | T F E |

R also holds for every tool that writes a version of the song (`song.merge`, `song.promote`, `song.propose`, `song.compose_draft`,
`mgl.compile_candidate` with a song): the save can be reported as failed although it was stored. This feature does not repair those five
answers (not done); MG-4300 owns them.

`workspace.open_project` counts as reading: it loads a file into the session, and the same call again gives the same project. So its "retry"
stays right.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a tool that can store a candidate or change the song finishes after its time limit, the server MUST send the tool's own
  answer, whether result or refusal.
- **FR-002**: When the time limit is over before such a tool starts, the server MUST NOT run it and MUST answer `mcp.tool.timeout` with the
  statement that nothing was stored.
- **FR-003**: Tools that only read or export MUST answer `mcp.tool.timeout` when they finish late, as before.
- **FR-004**: `evolve.search` MUST answer `mcp.tool.timeout`, with the statement that nothing was stored, when the time ended before it accepted
  a version. It MUST keep `mcp.evolve.no_candidate` for a search that ended for another reason.
- **FR-005**: No answer's fields, no time limit and no size limit changes. Tool descriptions change only through MG-4283.
- **FR-006**: When the answer of a storing tool is lost because it is too large, has a wrong form or an unexpected error came, the refusal
  MUST keep its code, name each thing that was stored or removed during the call, and say not to send the call again. It MUST NOT advise to
  retry or to ask for less.
- **FR-007**: In the cases of FR-006 with nothing stored, the refusal MUST say that nothing was stored. In the cases of FR-006 and FR-008, when
  the server cannot find out, it MUST say that this is not known.
- **FR-008**: When a storing tool refuses by itself and something it stored is still there, the refusal MUST keep its own words and name what is
  there. This includes a merge or promotion that was stored although its new version could not be read back or the storing was reported as
  failed, and a `chart.patch` whose result says "refused" although the patch was kept.
- **FR-009**: A refusal of a storing tool that stored nothing MUST stay as it is, for example a merge into a song that moved.
- **FR-010**: A stored song version MUST be named with its branch or song id and its revision token, a candidate, kept candidate,
  proposal, song, project or session with its id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a search that ran out of time, the ids in the answer and in `candidate.list` are the same set and not empty.
- **SC-002**: In every tested case with `mcp.tool.timeout`, `candidate.list` is as it was before the call.
- **SC-003**: With the fault put back, the check of SC-001 fails.
- **SC-004**: In 4 of 4 tested ways to lose the answer of a stored `song.merge` (time, size, form, error), the answer holds the revision token
  that the branch has afterwards.
- **SC-005**: No tested answer that names something stored holds the word "retry".
- **SC-006**: The recorded tool lists differ only by the texts of MG-4283.

## Assumptions

- Whether a tool stores is taken from the tool's own declaration, which the permission check already uses.
- Undoing the stored work instead was rejected: the search result is good and was asked for.
- A late answer has already been waited for; sending it costs no more time than sending the refusal.
- What was stored is found by comparing the session, the song's branches and the song's kept candidates before and after the call. No tool has
  to report it.
