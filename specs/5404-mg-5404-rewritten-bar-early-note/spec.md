# Feature Specification: Writing a bar again keeps the early first note of the next bar

**Feature Branch**: `feat/mg-5403-5404-early-note`

**Created**: 2026-12-31

**Status**: Draft

**Input**: MG-5404 of the ledger: "a rewritten bar takes the next bar's early first note"

## Words

The words tick, humanizing and early first note are explained in the spec of MG-5403. In addition:

- **Bar line**: the first tick of a bar.
- **To write bars again**: the program or a person replaces the notes of one track in some bars. The other bars stay.
- **Way in**: one place in the program where bars are written again: an edit of a region, a change of a plan (patch), a new motif, a
  picked take, a pasted clip, a model's answer, an evolution step.
- **Waiting proposal**: new bars that a person has not accepted yet, also a kept candidate. The song may go on meanwhile.
- **Stored change**: a change that the program has written down so that it can be made again, for example a review round.

## Clarifications

### Session 2026-12-31

Nobody could be asked. Each answer is the recommended one, chosen by the author; the lead can change it before the join.

- Q: Which rule does a new patch file or AI tool call use when it names none? → A: The new one. Only stored changes without a name use the
  old rule. A person who wants the old result of an old patch file writes the old rule into it.
- Q: What happens to a new note that meets a kept early first note of the same pitch? → A: It ends where that note starts. Leaving it out
  would lose a note, and changing the kept note would touch the bar next door.
- Q: What does a new early first note do when the bar before is locked or a kept note sounds up to the line? → A: It starts on the line,
  at most 20 ticks later than planned.
- Q: How does the program tell that an early first note stayed because of a lock? → A: In the list of kept crossing notes that a region
  edit already has. A new sentence for plan patches waits for the owner's yes and is not part of this feature.
- Q: Which rule does a waiting proposal use when it is placed on a newer version of the song? → A: The one it was made with. It names that
  rule; one that names none goes by the start tick (ruling of the lead, 2026-12-31).
- Q: What happens to a campaign whose stored settings can't be read? → A: It is refused. Its rule is unknown, and a guess could give other
  songs than the ones made so far (ruling of the lead, 2026-12-31).
- Q: Does the rule also cover the copying of a section inside the making of a new song (shared sections)? → A: No. That is composing, not
  writing a bar again, and it would change songs that `generate` makes. It is reported to the lead as a finding.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bar next door keeps its first note (Priority: P1)

A person writes bar 1 again. Bar 2 sounds as before. Today the first note of bar 2 is gone if it was played up to 20 ticks early,
because it starts inside bar 1.

**Why this priority**: it is the fault. A note is lost in a bar nobody asked to change, and no message says so.

**Independent Test**: write bar 1 of the bass again in the chorale A:3,B:5 with seed 3 and look at the A of bar 2 (tick 1918).

**Acceptance Scenarios**:

1. **Given** the chorale with an A at tick 1918 (the line is at 1920), **When** bar 1 is written again, **Then** this A has the same
   start, length, pitch and loudness.
2. **Given** the same song, **When** bar 2 is written again, **Then** the old A is gone and the new first note is there once.
3. **Given** a new last note of bar 1 with the same pitch as the kept A, **When** bar 1 is written, **Then** the new note ends where the A
   starts and is not left out.

---

### User Story 2 - Every way in gives the same answer (Priority: P1)

The person gets the same bars back from an edit, a patch, a take, a paste, a model's answer or an evolution step.

**Why this priority**: one way in with the old rule still loses notes, and the check of edits would refuse a correct result.

**Independent Test**: for each way in, write bar 1 again in the same small song and read bar 2.

**Acceptance Scenarios**:

1. **Given** the small song with an early first note in bar 2, **When** bar 1 is written again by each way in of FR-003, **Then** the note
   is unchanged each time.
2. **Given** a result that removes this note although only bar 1 was asked, **When** the edit is checked, **Then** it is refused as a
   change outside the scope.
3. **Given** a result for bar 2 whose first note starts 2 ticks early, **When** it is checked, **Then** it is accepted.
4. **Given** a proposal that writes bar 2 again and takes its old early first note, **When** the person accepts it, **Then** the song saves
   it. It is not refused as a change outside the scope.

---

### User Story 3 - Only early first notes are treated this way (Priority: P2)

Other notes near a bar line go with the bar in which they start, as today.

**Why this priority**: a rule that is too wide would leave old notes of bar 1 behind.

**Independent Test**: write bar 1 again with a note 21 ticks early, a grace note before the line, and a selection between bar lines.

**Acceptance Scenarios**:

1. **Given** a note that starts 21 ticks before bar 2 and sounds past the line, **When** bar 1 is written again, **Then** it is replaced.
2. **Given** a grace note that starts 10 ticks before bar 2 and ends before or on the line, **When** bar 1 is written again, **Then** it is
   replaced.
3. **Given** a selection that ends between two bar lines, **When** it is written again, **Then** at that edge the start tick decides.

---

### User Story 4 - Locks win (Priority: P1)

A locked note, or a note that sounds in a locked bar, is never removed or changed.

**Why this priority**: a lock is a promise to the person.

**Independent Test**: lock bar 1 and write bar 2 again.

**Acceptance Scenarios**:

1. **Given** bar 1 is locked and bar 2 has an early first note, **When** bar 2 is written again, **Then** this note stays and the report
   names it.
2. **Given** the same song, **When** a new first note of bar 2 would start 5 ticks early in the locked bar, **Then** it starts on the line.

---

### User Story 5 - Stored songs and stored changes stay as they are (Priority: P1)

A song made by the earlier program opens with the same bytes, and its review rounds still lead to the recorded versions.

**Why this priority**: a stored round that gives another song is refused, and the person could not go on with it.

**Independent Test**: open a song folder of the earlier program with a kept review round that loses an early first note.

**Acceptance Scenarios**:

1. **Given** a stored round without the name of a rule, **When** the program makes it again, **Then** it uses the old rule and gives the
   recorded version.
2. **Given** a round made by the new program, **When** it is stored and made again, **Then** the change names the new rule and the version is
   the same.
3. **Given** a compose with review rounds that was killed between two rounds before the change, **When** it goes on after the change,
   **Then** the kept rounds use the old rule, the next round uses the new one, and each round names its own.
4. **Given** a waiting proposal or kept candidate for bar 1 that names no rule, **When** it is placed on a newer version, prepared again or
   edited, **Then** it goes by the start tick. One that names the new rule keeps the early first note of bar 2.
5. **Given** a campaign stored without a rule, **When** it goes on, **Then** it uses the old rule and its settings keep their bytes.
6. **Given** a new campaign that names no rule, **When** it runs, **Then** it stores the new rule and gives the songs of that rule.
7. **Given** a campaign whose stored settings can't be read, **When** it is started again, **Then** it is refused with the name of the file,
   the reason and what to do. Nothing is run or changed.
8. **Given** the list of golden values in `research.md`, **When** the tests first run with the new code, **Then** each value that differs is on
   that list.

### Edge Cases

- **The last bar of the song**: no bar follows, so a note near the end belongs to the last bar and is replaced with it.
- **Bar 1**: no line comes before it, so nothing is early for it.
- **Several bars at once**: only the first and the last line decide. An early note at a line between them lies inside.
- **A new first note that meets a kept note of the same pitch which sounds up to the line**: it starts on the line. It is not left out.
- **A note that starts 10 ticks before bar 2 and lasts for four bars**: it belongs to bar 2 and is cut only by a rewrite of bar 2.
- **A paste in insert mode**: the bars after the line move; an early first note moves with its bar.
- **A note a person moved up to 20 ticks before the line by hand**: it is treated as early too. The distance is all the song stores.
- **A chart lane with looser timing than 20 ticks**: its notes further away go by the start tick until MG-4346 gives the reach of the lane.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When bars are written again, a note MUST belong to them if it is an early first note of the first of these bars, or if it
  starts in them and is not an early first note of the bar after them.
- **FR-002**: The question "early first note" MUST be answered by the shared rule of MG-5403, with 20 ticks as its reach. One shared
  question "does this note belong to these bars" MUST be used for removing, for writing and for checking.
- **FR-003**: These ways in MUST use it: region edits, edits of a selection, motif development, pipeline output to a region, plan patches,
  section takes, paste (replace and insert), proposals placed on a newer version, a model's phrase, a model's verb answer, the evolution's
  phrase and thinning steps, crossover, the check that a local refinement left the other bars alone, and the check when a proposal is accepted.
- **FR-004**: An edge that is no bar line, and the end of the song, MUST go by the start tick.
- **FR-005**: A new note of the last bar that overlaps a kept early first note of the same pitch MUST end where that note starts. A new early
  first note that overlaps a kept note of the same pitch, or that would sound in a locked bar before the line, MUST start on the line.
- **FR-006**: Locked notes and notes that sound in a locked range MUST stay. A region edit MUST name each early first note that stays for this
  reason in the list of kept crossing notes it already has.
- **FR-007**: A stored change of a phrase MUST name the rule it was made with. A stored change that names none MUST be made with the old
  rule (start tick). An unknown rule MUST be refused.
- **FR-008**: A change that comes from outside as a new request (a patch file, an AI tool call) and names no rule MUST use the new rule.
  With the old rule named, it MUST give the old result.
- **FR-009**: Reading, exporting and replaying stored songs MUST give the bytes they gave before.
- **FR-010**: The text and the tools that the program sends to a provider MUST stay the same. The patch help of the four MCP tools that take a
  patch (`edit.preview`, `edit.apply`, `candidate.create`, `workspace.revise_song`; no role of the program uses them) MUST name `early_notes`
  for `regenerate_phrase` and `replace_motif` and say what 0 and 1 mean. The feature MUST make no outbound connection.
- **FR-011**: An evolution run that was stored before the change MUST go on, and be made again, with the old rule: its stored settings name the
  rule, and none means the old one. A new run stores the new rule and uses it. A run that names no rule and is started again in its folder
  MUST go on by what the folder's stored settings say.
- **FR-012**: Every golden value that changes MUST be named before the join.
- **FR-013**: A waiting proposal MUST keep the rule it was made with, for its place on a newer version, for what counts as a change under it,
  and for its acceptance. A kept candidate MUST store the rule. One that names none MUST go by the start tick and keep its bytes and its id.
  An unknown rule MUST be refused.
- **FR-014**: A campaign whose stored settings are there but can't be read MUST be refused before anything is run or written. When the
  file with the settings is gone and the checkpoint is there, the same campaign MUST go on by the rule it was started with, as before.
- **FR-015**: Every check that asks whether a repair or a task changed something outside its bars MUST go by FR-001 at the first edge: an
  early first note of the first bar may go or come, and a change of any other note of the bar before MUST be refused, also a change of its
  articulation, motif or release velocity alone. At the last edge a change of the pitch, start, length or velocity of the early first note of
  the bar after them MUST be refused. The checks of a task's bars are stricter there than FR-001: they refuse a new, changed or removed note
  that sounds beyond the last bar, as before this feature. This holds for the
  program's own repairs (revision, transition, form, the autonomous loop, the repair arms, the count of side damage, exception bars), for the
  notes by which the bass, counterpoint, percussion and orchestration specialists judge a new line, and for the bars of a role's task, of a
  contextual action, of a person's instruction, of a revision request, of a role schedule and of a replacement in the inbox.
- **FR-016**: Two tasks of one round that change or remove the same note MUST be reported as a conflict, also when that note counts in another
  bar for each of them.

### Key Entities

- **Bars written again**: first tick, last tick, and for each edge whether the early-note rule holds there.
- **Rule of a stored change**: 0 is the start tick, 1 is the early-note rule. Absent means 0 in a stored change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the small test song, all ways in of FR-003 keep the early first note of bar 2 when bar 1 is written again.
- **SC-002**: Writing one bar again changes no note of any other bar, in every bar of the chorale A:3,B:5 seed 3.
- **SC-003**: Every stored review round in the test material leads to its recorded version.
- **SC-004**: No locked note is lost in any test case.
- **SC-005**: No golden value changes that is not named in `research.md`.

## Assumptions

- The rule goes by distance, because a note does not store the bar it was written for. A stored bar would be exact but would change the
  bytes of every song.
- New results of edits sound different at bar lines, so the owner is asked before the join. MG-5403 and this feature join together,
  never MG-5403 alone.
- The step `evolve.refine_keep` makes a refinement again from its inputs. These name no rule, so one that was shown before the change and is
  kept after it is made by the new rule. It differs only if a note starts early at an edge of its bars.
- Reading a range without writing (metrics, reports, displays) stays as it is: no note is lost there.
- Copying a section while a new song is made (shared sections) stays as it is.
- Some things can differ after the upgrade, always because something is made again and never because something is opened or replayed: an old
  patch file that names no rule and is applied again; `evolve.refine_keep` (above); and a paid test run stopped before the change
  (`real_validation fullsong --checkpoint`). Its offline parts are made by the new rule. If a request then differs, the saved answer is
  refused with `real.replay_diverged` and nothing is sent again, so that run can't go on past this point.
- A chart (`chart_patch.cpp`) names no rule, so its proposals go by the start tick, as before.
- The reports of `lab critic-ablation` and `lab critique-loop --mode a1` get the field `early_notes`.
- A merge that is limited to bars (`selective_merge.cpp`) still goes by the start tick. When a draft wrote bar 2 again and only bar 2 of
  it is merged, the old early first note starts in bar 1 and stays, the new one comes in, and both sound. This is a known limit; it
  stands in the row for an id of its own ("an early first note belongs to the bar it opens").
- The number in a stored candidate is not covered by the hash of its record, so that the ids of stored candidates stay. If only this
  field is lost from the file, the candidate goes by the start tick without a word. Its song and its base are still checked; only the
  check of its edited versions differs.
- Deleting, moving and copying a section (`arrange/section_edit.cpp`) go by the start tick. When section A is deleted, the early first note of
  B goes too; when B is moved or copied, its early first note stays behind. A known limit. No two-line mend: the note would have to be looked up
  by its own bar in four places, beside locks, cut lengths and controllers.
- Copying bars (`pianoroll/clipboard.cpp`) takes the first bar of the clip from the start tick. Bar 2 copied with its early first note becomes a
  clip of bars 1-2, and pasting it with "replace" clears one bar too many. A known limit. No two-line mend: the clip would start before its first
  bar, and pasting into bar 1 would need a rule for a start before the song.
- MGL `PATCH ... CLEAR` (`mgl/patch.cpp`) clears notes that lie wholly inside its bars. The early first note of the bar after them stays, as it
  should. The early first note of its own first bar stays too, and it should go. A known limit; about two lines, but a stored plan with such
  a patch would give another song.
- A drum fill before a section, when a song is made from a source (`arrange/song_from_source.cpp`), clears by the start tick and takes the early
  first drum note of that section. A known limit; about two lines, but it changes songs that are made. It belongs with the finding of R7.
- Restyling a bar (`generators/restyle.cpp`) picks its notes by the start tick. A known limit.
- An instruction for bars, or a correction by a person, does not reach the early first note of its own first bar: the notes it may change are
  listed by the start tick, and that list is part of the request text (FR-010). The early first note of the bar after them is still in that
  list; a model that changes it is refused, as before. The offline correction leaves it alone.
- The key that tells whether two variants are the same goes by the start tick. Two variants that differ only in the early first note of their
  first bar count as the same.
- The rhythm specialist ranks its lines by the distance to the present one, counted by the start tick. The early first note of the next section is
  counted in both, so the distance can shift a little. Only a line
  just at the limit of "too close to the present one" can come out differently.
- Two tasks of one round can still overlap without a word in one rare case: one removes the early first note and adds another, the other adds
  a note of its own in the same ticks, with another pitch or another start. They share no note, and each counts its note in another bar. A
  known limit; the same pitch at the same start is refused (`ingest.duplicate_note`). When two tasks do collide on an early first note, the
  message names the bar it starts in, one bar before the bar it opens.
- A task may still change the articulation, motif or release velocity of the early first note of the bar after its last bar: that note starts
  in its last bar, and only these three are outside what a patch carries. So it was before this feature. A known limit.
- Two kinds of stored work are looked at by this rule when they go on; nothing stored is rewritten. A candidate that waits in the inbox is
  checked again when a person asks to see it on a newer version, and can be offered there although it was refused before; the person still
  decides. A critique loop that was stopped before the change and is resumed makes its kept rounds again exactly as recorded and
  unchecked, and judges only its new rounds, and the bars marked as an exception in them, by this rule. Such a loop holds rounds of both rules
  and does not say so. A known limit: its record has no rule number.
- Reports of what a specialist found (fills, pickups, similar sections, onsets, the orchestrator's
  review of a whole song) read by the start tick. Nothing is refused or removed there.
- MG-5403 comes first; it brings the shared rule and the number 20.
