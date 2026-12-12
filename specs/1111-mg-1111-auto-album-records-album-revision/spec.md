# Feature Specification: Auto album records an album revision (E32 album route)

**Feature Branch**: `feat/mg-1108-1137-studio` (group branch: MG-1108, MG-1111, MG-1137)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1111 (Round 8 wave 3, G17). `studio auto album` stores an mg.album/1 album revision from its track
branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session
2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp,
src/cli/studio/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for
the MG-746 near-duplicate guard to read. The E32 step list gains the album step, and a test runs the real studio, not
the simulated one. The MG-746 guard and its exemption are unchanged. Acceptance (ledger): after `studio auto album` on
a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and
`album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the
real studio binary (not the simulated studio) proves both; no provider call.

## Clarifications

### Session 2026-12-12

Answered by the agent with reversible defaults (autonomous run; owner standing rule 2026-12-04).

- Q: When the project already holds an album, does the run replace it, refuse, or skip saving? → A: It commits the
  run's album as the next revision on top of the head; earlier revisions stay in the album history and can be
  re-read by token (append-only; nothing is overwritten). Refusing would leave E32 reruns on one project without an
  album, which is the defect being fixed.
- Q: Does the album write get its own decision-log record kind? → A: No new record kind; the `album` member travels in
  the existing `album_stop` record (which already holds the run result), so the record count per run is unchanged
  (core.r6_auto_album_loop counts 7 records for clean-4).
- Q: Does the `album_stop` record keep the revision token? → A: No, only `album.number`. Found in implement: the
  token hashes the album including the track branch ids, which are new random ids in every workspace, so keeping it
  would make the decision log of a rerun in a fresh workspace differ (core.r6_auto_album_loop compares reruns). The
  run result keeps both; `album check` reads the token from the stored head. Reversible agent default.
- Q: Is the stored album's revision token expected to be equal across reruns on fresh projects? → A: Only where branch
  ids are equal (the core test's deterministic id generator); the CLI test compares the revision number, the track
  count and the name-to-id mapping instead, because the workspace's branch ids are not part of the determinism
  contract.
- Q: Which actor writes the album? → A: The person running the command (`Actor::user()`, the same actor the run uses
  for its branches and sessions); assistants still cannot change the album.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The album an auto album run made is the workspace album (Priority: P1)

A person runs `studio auto album` on a project with an album brief. When the run ends, the project's album is the
brief's album with each track pointing at the track branch the run ended with, so the album commands (`album
duplicates`, `album check`, `album arc`, `album relations`, `album sequence`, `album motif-map`, `album export`) work
on it at once, with no manual `album create` / `album add-track`.

**Why this priority**: it is the owner's decision and the reason the E32 album route measures nothing today.

**Independent Test**: run `midigenesis_ws studio auto album` on a fresh project with the clean-4 development brief,
then `album duplicates` and `album check` on the same project; both succeed and name the run's track branches.

**Acceptance Scenarios**:

1. **Given** a fresh project with no album, **When** `studio auto album --album-brief clean-4.json --provider offline`
   ends (exit 0), **Then** the result names the album revision it stored (`album.revision` token, `album.number` 1),
   and the workspace album head is that revision, with one track per brief track, in brief order, each naming the
   branch id of the track branch listed at the same position in `track_branches`.
2. **Given** that project, **When** `studio album duplicates --project P --json` runs, **Then** it exits 0 and its
   `album` is the stored revision; `album check` also exits 0 on it.
3. **Given** a scripted run with an accepted repair (seam-1-2, provider mock), **When** it ends, **Then** the stored
   album names the repair branch (`auto-album/run-1/t2/p1`) for t2, not the pass-0 branch.
4. **Given** the same brief run twice on two fresh projects, **When** both end, **Then** outcome, final revision,
   track branches and album revision number agree; main's head is unchanged in both.

---

### User Story 2 - The E32 step list records the album step (Priority: P2)

E32 part 2 runs `auto album` per brief, guard setting and seed, then the guard. The step list records an album step
between them (`studio album check` on the run's project, unit `<brief>|<guard>|<seed>|album`, step `album`), so the
record shows the album the run stored before the guard reads it.

**Why this priority**: the ledger acceptance names it; it makes the stored album visible in the evidence.

**Independent Test**: the E32 step list (scripts/experiments/e32/analysis.py) makes the album call after a successful
`auto_album`; the C++ replay (tools/evidence/entries/e32.cpp) accepts a recorded step list with the album step and one
without it (older recordings), and grades both the same.

**Acceptance Scenarios**:

1. **Given** a recorded steps.json whose part 2 has `auto_album`, `album` and `duplicates` calls for a unit, **When**
   `mg_evidence entry analyze --entry E32` replays it, **Then** the album call is consumed and the grade equals the
   grade of the same recording without the album call.
2. **Given** a recorded steps.json without album calls (recorded before this feature), **When** it is replayed,
   **Then** the result is byte-identical to the result before this feature.

### Edge Cases

- The project already holds an album (made by a person or an earlier run): the run's album is committed as the next
  revision on top of the head; earlier revisions stay in the album history (append-only, nothing rewritten).
- Brief with no tracks (`no_tracks`): no album revision is stored (there is nothing to name); the result has no
  `album` member.
- A track whose loop produced no song version: its branch exists, so the album names it; album commands report that
  track the way they report any track without a song version (no new rule).
- Cancelled or budget stops after pass 0: the album still names the branches the run ended with.
- The album write is refused (for example a read-only workspace or a corrupt album history): the command fails with
  the album store's error code; the run's branches and decision log stay as written (no rollback, as today for any
  later failure).
- `--guard off` runs: the album is stored the same way; the guard setting only changes the album loop's checks.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When an auto album run with at least one track ends (any outcome), the album loop MUST store one album
  revision (schema mg.album.revision/1 holding the mg.album/1 album) equal to the brief's album with each track's
  `branch` set to the id of the track branch the run ended with (`track_branches`, album order), on top of the current
  album head ("" when none), authored by the person running the command, with the reason
  `studio auto album run N`.
- **FR-002**: The album is stored before the run's `album_stop` decision record, and the run result (mg.auto.album_run/1)
  gains an `album` object `{"revision": token, "number": n}`; the stop record carries it as part of the result,
  without `revision` (the token hashes the workspace's own branch ids, so the decision log stays byte-identical
  across reruns in fresh workspaces; see Clarifications).
  No other member of the result or of any other decision record changes.
- **FR-003**: A run with no tracks stores nothing and has no `album` member.
- **FR-004**: Main, the track branches' contents, the MG-746 guard (`albumDuplicates`), its intended-reuse exemption and
  the album loop's checks and repair rules MUST be unchanged; nothing is promoted.
- **FR-005**: `studio album duplicates` and the other album commands read the stored album with no option (head
  revision); the auto album command's catalog output schema documents `album`.
- **FR-006**: The E32 step list (scripts/experiments/e32/analysis.py) MUST call `studio album check --project P` after
  a successful `auto album` (unit `<unit>|album`, step `album`) before `album duplicates`; the replay
  (tools/evidence/entries/e32.cpp) consumes that call when it is the next recorded call and otherwise continues, so
  recordings without it replay byte-identically.
- **FR-007**: Offline only: no provider call; the tests use the offline and mock providers.

### Key Entities

- **Album revision**: number, hash, base token, author, reason and the mg.album/1 album (tracks with branch ids).
- **Auto album run result**: mg.auto.album_run/1, now with `album` {revision, number}.
- **E32 album step**: one `album check` call per successful auto album run in part 2.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a clean-4 run, the stored album has 4 tracks and 4 of 4 name the branch ids of the run's
  `track_branches`, and `album duplicates` and `album check` exit 0 on the project (test `cli.r6_auto_album_saves_album`
  against midigenesis_ws).
- **SC-002**: After the seam-1-2 scripted run, t2's album branch is the accepted repair branch.
- **SC-003**: The existing album-loop tests (`core.r6_auto_album_loop`, `core.r6_auto_album_locality`,
  `cli.r6_auto_album`, `cli.r6_studio_c57_e32_routes`) pass, with the core loop's rerun equality unchanged.
- **SC-004**: The E32 replay accepts step lists with and without the album step and grades them the same: new block
  E32-070..E32-072 of `research.r6_e32` (tests/r6/e32/test_e32.cpp) plants album calls into the built part-2 case
  (E32-070 result equal to the case without them, E32-071 a refused album call is excluded as `<unit>|album` and changes
  nothing else in the grade, E32-072 an album call out of place is refused as a step-list mismatch); the E32 equivalence
  test `research.r7_equiv_e32` (its simulator answers `album check`; argv compared without the new album calls) and
  `^(governance|docs)\.` pass.

## Assumptions

- "The other album commands" means every `studio album ...` read command; they already read the head revision.
- The person running `studio auto album` may change the album (the album store refuses assistants only); the run
  writes as that person.
- The E32 "album step" is `album check`: it is a read command that names the stored revision and its tracks; there is
  no `album show` command.
- Branch ids, not branch names, are stored in tracks (the mg.album/1 rule); tests map names to ids through the
  workspace's branch list.
