# Feature Specification: Mark an intended reprise in the album near-duplicate guard (MG-3338)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3338, full-review group DRAFT-07b (owner decision 297, group R7-G098). Three asks with one text,
"marked pair not reflagged; claimed reprise still checked against notes": codex-wave-010:200, CX016-0037, CX016-0097.
Cluster draft DRAFT-07b "Mark an intended reprise" (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md).

## Clarifications

### Session 2026-12-22

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: How does the person add or remove a mark? → A: A new command `studio album reprise` with `--mark` (and the two
  passages as `--from TRACK:PART:A-B --to TRACK:PART:A-B`, optional `--note`) or `--unmark N` (the mark's 1-based
  number), plus `--base TOKEN` like the other album writes; without `--mark`/`--unmark` it lists the marks.
- Q: Who may change the marks? → A: Only the person (or the system), as for every album change; an assistant is refused
  with the album's existing code (`ws.album.not_permitted`).
- Q: When does a mark cover a flag? → A: A mark covers a flag when that flag (same kind, representation and spans) is no
  longer raised after the notes starting inside the two marked passages are taken out of the marked parts. The flagged
  spans may be longer than the passages. A flag that is gone only because fewer than 8 groups are left counts as covered,
  and the mark says so. (Corrected 2027-01-01 from research's reading ZAA: the guard's spans are sections or 8-bar blocks,
  so "both spans lie inside the marked bars" could never hold for the example of this spec.)
- Q: What does "the passages really share the material" mean, exactly? → A: Compared alone, the two marked passages
  reach the span limit of each representation whose flag is lifted; for onset, which has no span limit, the whole-song
  limit 0.65 is used. Anything less is "not_in_notes"; a passage too short to compare is "too_short", because unknown is
  not "not in the notes".

## Background: what exists on main

- `studio album duplicates` (MG-746) compares every pair of album songs, whole and per track span, in three
  representations, and flags a pair whose value reaches a provisional threshold. The notes of each declared use of a
  bible motif are masked first, so a motif the album declares is never a duplicate.
- A person who repeats a passage on purpose (a reprise of one song's chorus in a later song) has no way to say so other
  than turning the passage into a bible motif. Every re-run flags the same pair again.
- `studio album findings` (MG-1419) already reports whole uses of bible motifs as "reprise", left to the author.

So the gap is a person's own reprise mark for one flagged pair, kept with the album, that the guard honours only when
the notes agree with it.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | codex-wave-010:200 | A marked pair is not flagged again; an unmarked copy elsewhere still is. | US1, US2 scenario 1 |
| AC-2 | CX016-0037 | A claimed reprise is checked against the notes, not taken from the mark. | US2 |
| AC-3 | CX016-0097 | Same text; the displaced-return case (mark at bars 17-20, return at 21-24). | US2 scenario 2 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mark a flagged pair as an intended reprise (Priority: P1)

A musician runs the album guard, sees a flag between track "intro" (bars 1-4 of its lead) and track "finale" (bars
17-20 of its lead), and marks it as an intended reprise. The next run lists the pair as a marked reprise, not flagged,
with the mark shown. A different, unmarked copy between two other tracks stays flagged.

**Why this priority**: it is AC-1, the first half of every ask.

**Independent Test**: an album of three planted songs: A and C share a marked passage, B holds an unmarked copy of
another passage of A. After the mark: pair A-C clear with one marked reprise listed, pair A-B still flagged.

**Acceptance Scenarios**:

1. **Given** a flagged pair, **When** the person marks the two passages, **Then** a new album revision holds the mark,
   and the guard reports the pair as clear with the mark listed as honoured.
2. **Given** a marked pair, **When** another pair of the album holds an unmarked copy, **Then** that pair is still
   flagged.
3. **Given** a mark, **When** the person removes it, **Then** a new album revision holds no mark and the pair is
   flagged again.

---

### User Story 2 - A claimed reprise is checked against the notes (Priority: P1)

The mark says where the reprise is. The guard checks that the shared material really lies inside the marked passages.
When it does not, the mark is reported as not matching the notes, the pair stays flagged, and the report says where
the shared material actually is when the guard located it.

**Why this priority**: AC-2 and AC-3; without it a mark could hide any copy.

**Independent Test**: the reprise actually returns at bars 21-24 of "finale" while the mark says 17-20: the pair stays
flagged, the mark is reported "not_in_notes" with the located span bars 21-24. Planted fault: a guard that clears
every marked pair from the mark alone.

**Acceptance Scenarios**:

1. **Given** a mark whose passages hold the shared material, **When** the guard runs, **Then** the mark is "honoured".
2. **Given** a mark at bars 17-20 while the shared material is at bars 21-24, **When** the guard runs, **Then** the
   mark is "not_in_notes", the pair stays flagged and the located span (bars 21-24) is named.
3. **Given** a mark naming a track or bars that the song does not have, **When** the guard runs, **Then** the mark is
   "not_in_notes" with the reason, and the pair keeps its verdict from the notes.

### Edge Cases

- A pair with two flags (whole song and one span): the mark clears only the flags it covers; a whole-song flag is
  covered only when the whole-song value falls below its threshold once the marked notes are taken out. The level
  `worth_a_look` (MG-4196) is worked out from the flags that are left.
- Two passages return inside one span: a flag that goes away only when all agreeing marks of the pair are taken out
  together is covered by all of them, and each says so (`with_other_marks`).
- The order of the two songs in a mark doesn't matter.
- A build without this feature refuses an album with marks (unknown field). It never reads that album
  again, even after the last mark is removed, because it reads every stored revision. No work is lost; newer builds read it.
- A mark on a pair that is not flagged: kept and reported "unused" (never an error).
- A mark naming a track id that the album no longer has: reported "stale" and ignored; the album stays valid.
- Two marks for the same pair and the same passages: refused (`ws.album.reprise.duplicate`).
- An album with no marks: the album's bytes and the guard's output are unchanged.
- A song changed after the mark: the mark is checked against the current notes on every run; nothing is cached.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The album MUST be able to hold reprise marks: each names the earlier track, its part (song track name)
  and bars, the later track, its part and bars, and an optional note of at most 200 bytes. At most 16 marks (a 17th is refused, `ws.album.reprise.count`); a mark
  with a bad field is refused (`ws.album.reprise.field`), and so is a part without a name or a name that the song uses
  twice; a mark that would take the album past its 12 KiB cap is
  refused with the album's existing `ws.album.size`.
- **FR-002**: The marks MUST be written into the album only when at least one exists, so albums without marks keep
  their canonical bytes and hash.
- **FR-003**: The person MUST be able to add and remove a mark; each change is one new album revision with a reason,
  through the album's normal single-writer checks (stale base refused, assistants refused). `--mark` and `--unmark` need
  `--base`; without it they are refused and nothing changes (else `--unmark 1` could remove a mark that another program
  moved to place 1).
- **FR-004**: For a marked pair, the guard MUST report the mark "honoured" only when (a) the two marked passages,
  compared alone, reach the span limit of each representation whose flag is lifted (onset: the whole-song limit 0.65),
  and (b) after taking out the notes of both passages, the pair's covered flags are no longer raised. Then the covered flags are listed under the mark and
  the pair's verdict is taken from its remaining flags.
- **FR-005**: A mark whose passages do not share the material MUST be reported "not_in_notes", the pair MUST keep the
  verdict it has without the mark, and the span the guard located (track and bars) MUST be named when there is one;
  when the guard located none, `located` is empty and the reason says "no flagged span". `located` names the guard's own
  span, which may be longer than the passage: with sections of 4 bars it reads 21-24, without sections 17-24.
- **FR-006**: A mark on an unflagged pair MUST be reported "unused"; a mark naming a missing track MUST be reported
  "stale". Status `too_short`: a passage has fewer than 8 groups in the representation needed; no flag is lifted. Status
  `not_covering`: the passages share the material but no flag goes away. None of these changes a verdict.
- **FR-007**: Pairs without a mark MUST be compared exactly as today (no change to thresholds, representations or the
  bible-motif mask).
- **FR-008**: The guard's output for an album without marks MUST stay byte-identical; with marks it adds one list
  `reprise_marks` (each mark with its status and the located span) and the pair's verdict.
- **FR-009**: The guard stays read-only, offline and deterministic; the marks never change the songs.

### Key Entities

- **Reprise mark**: earlier track, part, bars; later track, part, bars; note.
- **Mark status**: honoured | not_in_notes | too_short | not_covering | unused | stale, with the located span when known.

## Success Criteria *(mandatory)*

- **SC-001**: On the three-song planted album, after one mark: 1 pair clear with its mark honoured, 1 unmarked pair
  still flagged (2 of 2 as expected).
- **SC-002**: The displaced-return fixture (mark 17-20, material 21-24) keeps the pair flagged and names bars 21-24;
  the planted fault (clear from the mark alone) is caught.
- **SC-003**: The guard's output and the album bytes for every existing album test without marks are byte-identical
  to before.

## Assumptions

- The guard of record is MG-746 `studio album duplicates`. `studio album findings` (MG-1419) calls the guard without
  marks: it still lists the pair and says that the album has a mark for the two songs.
- The automatic album loop reads the marks of its album and doesn't repair an honoured pair.
- Every song of the test declares sections of 4 bars; one copy has none.
- Decision 494: no planted fault is run for this feature; the displaced-return album shows the same thing as an ordinary
  test (a guard that trusted the mark would clear it).
- Bars are 1-based and inclusive, as the guard's span references are.
- The GUI is not part of this feature (studio window slot later; split noted).
- No metric or CHART reading changes; no provider is called.

## Notes

- Splits proposed: the studio window's "mark as reprise" button (studio window slot), and the checked
  status of a mark in `studio album findings` (MG-1419), each a later id.
