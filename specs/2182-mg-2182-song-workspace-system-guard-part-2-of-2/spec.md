# Feature Specification: Song workspace guards, part 2 (confirmation scope, timing locks, merge recheck, screen objectives) (MG-2182)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2182-mg-2182-song-workspace-system-guard-part-2-of-2`)
**Created**: 2026-12-22
**Status**: Draft (spec ahead; not implemented)
**Input**: Ledger MG-2182 (CAP-0544, part 2 of 2; part 1 is MG-2181):
- AC-1: when the selected track changes after the person confirmed a change, the confirmation no longer covers the newly
  included notes and the commit is refused. Test `backlog.cap_0544.ac01_invalidate_confirmation_on_selection_change`
  [fail: the old confirmation commits the newly included notes].
- AC-2: a lock can protect note timing while still allowing velocity and timbre edits. Test
  `backlog.cap_0544.ac02_timing_lock_allows_velocity` [fail: the lock either blocks velocity edits too or lets timing
  change].
- AC-3: after a merge, the whole song is checked again, so a clash between tracks that were each valid on their own
  branch (write skew) is detected. Test `backlog.cap_0544.ac03_recheck_whole_song_after_merge` [fail: the merge is
  validated per branch only].
- AC-4: the revision loop refuses a similarity-screen metric as an objective or target, and a test shows the refusal.
  Test `backlog.cap_0544.ac04_refuse_similarity_metric_as_objective` [fail: a similarity metric is accepted as an
  objective].

## Background

- **Confirmation (AC-1)**: taking part of a compared candidate (selective acceptance) shows a preview of exactly what
  will change for the chosen tracks and bars, and the person accepts that preview. The acceptance must match the
  previewed result, but the confirmation does not record which selection it was given for, so a caller that previews
  again after the selection changed and accepts with the fresh preview's own fingerprint commits notes the person never
  saw.
- **Timing lock (AC-2)**: already on main. Region time locks (MG-1559) protect note start and length and allow velocity,
  pitch and articulation changes; controller events (sound controls such as brightness) are not protected by a time
  lock. The existing check `backlog.cap_0192.ac06_time_and_edit_locks` covers velocity and pitch. This feature adds the
  ledger's test name over that rule plus the timbre cases (articulation and a controller change). Classic .mgproj roll
  edits inside a region lock are skipped until MG-3928 lands (that id plans the classic roll matrix); MG-3931 plans one
  shared lock check for classic songs; neither is planned again here.
- **Merge recheck (AC-3)**: largely on main. A branch merge compares each item (note, track, chord, section) three ways
  and refuses conflicts and locked material, and since MG-745 it also checks the merged song as a whole against the
  target version: register collisions, parallel fifths, parallel octaves and chord-fit drops that the merged song has and
  the target does not are listed, and such a merge is stored only with the person's explicit approval. No check proves
  the write-skew case, where both sides changed since their common ancestor and each side alone is clean. This feature
  adds that proof under the ledger's test name. MG-2181 (part 1) covers clashes between parallel role jobs in a batch.
- **Screen objectives (AC-4)**: the near-literal originality screen (and the other reference-similarity screens) is a
  guard against copying, never a quality target. The revision loop accepts objectives by metric name and refuses a name
  only because it is not registered; nothing says why a screen measure must never be optimised, and a future
  registration would let one through.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, reversible default, recorded as a lead-style decision.

- Q: Does a smaller selection (a track or bar removed) also void the confirmation, or only a larger one? → A: Any
  difference voids it, smaller or larger; the person re-confirms the new preview.
- Q: Which clashes does the whole-song recheck after a merge report? → A: The existing merge check's findings (register
  collision, parallel fifths, parallel octaves, chord-fit drop) that the merged song has and the target version does not;
  write skew is the case where both sides changed since their common ancestor and neither side alone has the finding.
- Q: Does such a finding stop the merge? → A: As today: the merge is stored only with the person's explicit approval of
  the findings; nothing new refuses, and conflicts and locks still refuse as today.
- Q: Which measures are similarity-screen measures? → A: The near-literal originality screen's values and the reference
  guard's closeness values, kept in one shared list beside those screens; within-song measures (self-similarity of form,
  rhythm pattern similarity) are not on it.
- Q: What codes do the new refusals carry? → A: `cand.partial.selection_changed` for a confirmation used on another
  selection; `orch.revision.screen_objective` for a screen measure as a revision objective or target; the autonomous loop
  keeps its options refusal code (`orch.auto.loop.options`), as it does for held-out seam guards, with a sentence naming
  the screen measure; existing codes unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A confirmation covers only what was shown (Priority: P1)

A person previews taking the Lead part of a candidate for bars 5-8 and confirms. Before the commit, the selection grows
to include the Bass. The commit is refused: the confirmation was for the Lead only.

**Why this priority**: committing notes the person never saw breaks the rule that people approve exact changes.

**Independent Test**: preview Lead bars 5-8, keep that confirmation, change the selection to Lead and Bass, preview
again, and try to accept with the first confirmation; then accept the new preview after confirming it.

**Acceptance Scenarios**:

1. **Given** a confirmation for Lead bars 5-8, **When** the selection changes to Lead and Bass and the acceptance is
   tried with that confirmation, **Then** it is refused (`cand.partial.selection_changed`) with a message that the
   selection changed since the confirmation, and nothing is written.
2. **Given** the person confirms the new Lead and Bass preview, **When** it is accepted, **Then** exactly that preview is
   committed.
3. **Given** a confirmation whose selection is unchanged, **When** it is accepted, **Then** it commits as today.
4. **Given** only the bar range changes (bars 5-8 to 5-9, or to the smaller 5-7), **When** the old confirmation is used,
   **Then** it is refused the same way.

### User Story 2 - A timing lock keeps the groove but lets dynamics and sound change (Priority: P1)

A person locks the timing of the drums in bars 1-8. Velocity, articulation and sound-control changes in those bars are
accepted; a moved or lengthened note is refused, naming the lock.

**Why this priority**: it is the ledger's AC-2; the rule exists and needs its own test with the timbre cases.

**Independent Test**: on a song folder with a time lock, change velocity, articulation and a controller value (accepted),
then move and resize a note (refused).

**Acceptance Scenarios**:

1. **Given** a time lock on bars 1-8, **When** velocities in the range change, **Then** the change is accepted.
2. **Given** the same lock, **When** a note's articulation changes or a sound-control value in the range changes,
   **Then** the change is accepted.
3. **Given** the same lock, **When** a note in the range moves or changes length, **Then** the change is refused and
   the message names the lock, its kind (time lock) and its reason.

### User Story 3 - A merge checks the merged song as a whole (Priority: P2)

Two branches each add a part since their common ancestor. Each part is fine on its own branch, but together they move
in parallel fifths. The merge reports the finding between the two parts before the person commits it, and the merge is
stored only when the person accepts the finding.

**Why this priority**: per-branch checks hide the most audible merge problem.

**Independent Test**: from one base, add a part on the target and another on the incoming branch that move a fifth
apart through bars 2-3; check each branch alone against the base, then stage and commit the merge.

**Acceptance Scenarios**:

1. **Given** the two branches, each clean against the base, **When** the merge is staged, **Then** the result lists the
   finding with both parts, the bar and the beat.
2. **Given** that finding, **When** the person commits without accepting it, **Then** the commit is refused as today;
   **When** the person accepts it, **Then** the merge is stored and records the accepted finding.
3. **Given** a finding that the target version already has, **When** the merge is staged, **Then** it is not listed.

### User Story 4 - A similarity screen is never a target (Priority: P2)

A person or a script asks the revision loop to optimise the originality screen's similarity value. The loop refuses
and says the screen is a guard, never a target.

**Why this priority**: optimising against a copy screen invites gaming it.

**Independent Test**: ask the revision loop and the autonomous loop for an objective that names a screen measure.

**Acceptance Scenarios**:

1. **Given** an objective naming a similarity-screen measure, **When** the revision loop starts, **Then** it is refused
   (`orch.revision.screen_objective`) with a message that names the measure and says a screen is a guard, never a
   target, before any work.
2. **Given** an objective naming a registered within-song measure (for example a self-similarity of form), **When** the
   loop starts, **Then** it is accepted as today.
3. **Given** a similarity-screen measure named as a target range, **When** the loop starts, **Then** it is refused the
   same way.
4. **Given** the autonomous loop with a located constraint that names a similarity-screen measure, **When** it starts,
   **Then** it is refused with its options refusal and a sentence naming the measure, before any work.

### Edge Cases

- A selection changed back to the confirmed one is the same selection; the confirmation still covers it.
- Track order in the selection does not matter; the same set of tracks is the same selection.
- Time lock with no notes in range: nothing to protect; edits elsewhere are unaffected.
- Additions and removals of notes in a time-locked range stay refused (MG-1559 rule).
- A merge that brings no notes (only metadata): no finding can be new; the list is empty.
- A screen measure name is compared exactly as listed; an unknown name is still refused as unregistered.
- Song kinds: AC-1 and AC-3 apply to song folders (branches, candidates); AC-2 applies to song folders and every
  versioned path, while classic .mgproj roll edits in region locks are skipped until MG-3928; AC-4 applies wherever the
  loops run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A confirmation of a selective acceptance MUST record the selection it was given for (tracks as a set, bar
  range, chords, sections) together with the previewed result.
- **FR-002**: Acceptance MUST be refused, and nothing written, when the selection at the time of acceptance differs in
  any way (larger or smaller) from the confirmed one (`cand.partial.selection_changed`), or when the result differs from
  the confirmed result (the existing refusal); the message says which.
- **FR-003**: The timing lock rule of MG-1559 MUST keep allowing velocity, pitch, articulation and controller changes in
  its range and refusing start or length changes, additions and removals; this feature adds the ledger test over it,
  including articulation and controller cases.
- **FR-004**: Staging a branch merge MUST keep checking the merged song as a whole (the existing merge check) and list
  each finding the merged song has and the target version does not, with both parts, bar and beat, also when both sides
  changed since the common ancestor and neither side alone has it (write skew).
- **FR-005**: A merge with such findings MUST keep being stored only with the person's explicit approval, as today;
  conflicts and locks refuse as today.
- **FR-006**: The revision loop MUST refuse any objective or target that names a similarity-screen measure with the
  refusal `orch.revision.screen_objective` naming the measure, and the autonomous loop MUST refuse a located constraint
  that names one with its options refusal and a sentence naming the measure; both before any work.
- **FR-007**: The set of similarity-screen measures MUST be one shared list kept beside the screens (the near-literal
  originality screen's values and the reference guard's closeness values), so every loop uses the same rule; within-song
  measures are not on it.
- **FR-008**: Everything here MUST stay offline and contact no provider; refusals write nothing.
- **FR-009**: Existing behaviour MUST be unchanged where these rules do not apply: an unchanged selection commits as
  today, merges without new findings report as today, registered within-song measures stay accepted, and the existing
  acceptance that checks only the previewed result stays available to callers that do not yet hold a confirmation.

### Key Entities

- **Confirmation**: the previewed result plus the selection it was given for.
- **Merge finding**: a musical problem between two parts (register collision, parallel fifths or octaves, chord-fit
  drop) that the merged song has and the target version does not.
- **Similarity-screen measure**: a measure of how close a song is to reference material (near-literal screen and the
  reference guard), as opposed to a within-song measure.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A confirmation used after a track or bar change is refused in 2 of 2 planted cases; an unchanged one
  commits (1 of 1).
- **SC-002**: Under a time lock, 3 of 3 allowed edit kinds (velocity, articulation, controller) are accepted and 2 of 2
  timing edit kinds (move, resize) are refused naming the lock.
- **SC-003**: The planted write-skew merge (each side clean against the base) reports exactly one finding between the
  two new parts; a finding already in the target is not reported (0 false findings); the commit is refused without
  approval and stored with it (2 of 2).
- **SC-004**: A similarity-screen measure as objective, target or located constraint is refused in 2 of 2 loops; a registered within-song
  measure is accepted.
- **SC-005**: Existing checks for selective acceptance, time and edit locks, the semantic merge check, the revision
  specialist and the autonomous loop pass unchanged.

## Assumptions

- "The revision loop" is read as the revision specialist's objective list and the autonomous loop's objective list, the
  two places that accept objective names; the lab ranking command keeps its own rules (reversible lead decision).
- "Timbre" is read as articulation and sound-control (controller) values, the parts of a note's sound the song stores.
- AC-2 is already built (MG-1559); only the test name and the timbre cases are new. Classic .mgproj song kinds are covered
  by MG-3928 and MG-3931, which are not planned again here.
- AC-3's whole-song recheck is MG-745's merge check; only the write-skew proof is new. Adding the minor-second line clash
  (the rule MG-2181 uses for parallel jobs) as a merge finding would refuse more merges and change MG-745's contract, so
  it is not done here (a possible new id).
- The person-facing panels that show and hold a confirmation are in the studio window; their part (clearing a held
  confirmation when the selection changes) is a split for the studio window slot; until it lands the studio keeps
  today's behaviour (it accepts with the fresh preview's own result check).
