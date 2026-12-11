# Feature Specification: Audition panels: duplicates, difference, stop and refusal journey

**Feature Branch**: `round8/mg-1072-1103-variants` (group G17; spec folder
`specs/1073-mg-1073-audition-panels-duplicates-difference-stop`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1073 (Round 8, handle F20-b, group G17, wave 3). Plan entry "MG-1073 — F20-b" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F20 and §6 R8F20-AC03 (aligned audition, UI part;
the core part is MG-1072) and R8F20-AC05 (AI refusal; started PRE, its transport-spy assertion is X06 through MG-1078).
Scope text: "panels show duplicates and factual difference; stop/cancel all-notes-off; AI refusal journey". Files: the
studio's A/B audition controller and panel, the compare dock, the candidate decisions panel and the variant generation
panel. Predecessor MG-1072 (distinctness key and duplicate mark on variant results, distinct groups, reject-all,
aligned audition plan with switch and stop releases), whose contracts are fixed for this feature.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: What can be loaded as the two sides when comparing alternatives? → A: Side A is the task's base version (as today)
  or, by the person's choice in the compare dock, another stored candidate of the same task; side B is the opened
  candidate. The panel labels state which is which in words.
- Q: Which keys operate the new controls? → A: "&Stop" (Alt+S), "&Quit preview" for Cancel (Alt+Q, and Escape while
  the panel has focus; accessible name "Cancel preview") and "Start at bar n&umber" (Alt+U, a spin box); existing
  mnemonics (P, A, B, W, M, R, I, O, L, C) and Ctrl+T are unchanged. Implement-time correction (lead-agent default,
  reversible): the first answer used Alt+N and Alt+T, which are the Transport and Tools menu-bar access keys.
- Q: How does the variant panel learn the provider state? → A: The host sets it on the panel (available, unavailable
  with a reason, consent denied) whenever its consent or provider service changes; the panel never queries a provider
  itself; with the native engine the state is ignored.
- Q: What does "changed" mean in the difference text, and where do the bars come from? → A: "Changed" = notes present
  in both base and candidate with a different pitch, timing, length or velocity (the stored evaluation's modified
  count); the bar range is the first to last bar touched by the candidate's stored patch.
- Q: Does Cancel in the A/B panel also cancel a running variant job? → A: No; it only stops and clears the audition. The
  variant panel's existing Cancel stops remaining variants.

## User Scenarios & Testing *(mandatory)*

The users are a person who generates a few alternatives of a passage, auditions them and decides; a keyboard-only or
screen-reader user doing the same; and the reviewer who checks the UI state and transport evidence.

### User Story 1 - See which alternatives are really different and how (Priority: P1)

After a variant job, the person sees, for every alternative, whether it is a duplicate of an earlier one ("same notes
as variant 1") and a factual difference in words (notes added, removed and changed against the base, and the bars
they fall in). The number of distinct alternatives is stated. The same duplicate mark appears where the candidate is
listed for decisions.

**Why this priority**: the person decides which alternatives to hear; duplicates and unexplained differences waste
listening time and mislead.

**Independent Test**: a panel test with a dev job of three variants, one planted duplicate; read the row texts and the
summary text.

**Acceptance Scenarios**:

1. **Given** a finished job with variants 0..2 where variant 2 has the same notes as variant 0, **When** the panel
   shows it, **Then** row 2 reads "duplicate of variant 1" in text (variants are numbered from 1 as in the Variant
   column, so index 0 is "variant 1"), the summary reads "2 distinct of 3 stored", and no
   information is given by colour alone.
2. **Given** a stored variant, **When** its row is shown, **Then** its difference column states the added, removed and
   changed note counts against the base and the bar range they cover, from stored data only.
3. **Given** a variant whose key is unknown (an old record whose candidate cannot be read), **When** shown, **Then** it
   reads "distinctness unknown" and is not counted as distinct.
4. **Given** the candidate decisions panel, **When** a candidate is a duplicate of another, **Then** its row text says
   so and names the other candidate.

---

### User Story 2 - Audition two alternatives from the same bar, switch and stop cleanly (Priority: P1)

The person picks two alternatives (or the base and one alternative), chooses a start bar and plays. Both start at that
bar's first beat; switching keeps the musical position and releases every sounding note; stop releases everything and
sends all-notes-off; cancel also unloads the pair and clears the preview (R8F20-AC03, UI part).

**Why this priority**: a fair comparison needs a common origin, and a stuck note ruins the audition.

**Independent Test**: a controller and panel test with a recording transport stub and a recording MIDI output stub (no
audio device): play from bar 5, switch twice, stop; then cancel; inspect the recorded events and the panel state.

**Acceptance Scenarios**:

1. **Given** a loaded pair and start bar 5, **When** the person presses Play, **Then** the active side starts at bar 5
   beat 1 and the panel states "from bar 5" in words.
2. **Given** playback with notes sounding, **When** the person switches (button or Ctrl+T), **Then** a note-off is
   sent for every sounding note of the outgoing side before the other side starts at the same bar and beat.
3. **Given** playback, **When** the person presses Stop (button or keyboard), **Then** every sounding note is released,
   all-notes-off is sent on every channel of the pair, and the position returns to the start bar.
4. **Given** a loaded pair, **When** the person presses Cancel, **Then** playback stops as in scenario 3, the pair is
   unloaded, Play is disabled with the reason "nothing loaded", and the panel says the preview was cleared.
5. **Given** a start bar beyond the end of either side, **When** chosen, **Then** the panel refuses it with the reason in
   words and keeps the previous start bar.
6. **Given** the compare dock with a candidate opened, **When** the person chooses another candidate of the same task
   as side A, **Then** the pair is loaded with that candidate as A, both side labels say which candidate each side is,
   and choosing "base version" again restores the default.

---

### User Story 3 - A refused AI engine is explained and offline is an explicit choice (Priority: P2)

The person picks a provider engine for variants, but the provider is unavailable (not configured, unreachable) or the
person has denied consent. The panel shows the reason, sends nothing, does not retry, and offers an explicit "Use the
offline engine instead" button; nothing switches engines by itself (R8F20-AC05).

**Why this priority**: the offline default and "no silent fallback / no silent retry" are constitution rules; the
person must understand why nothing was generated.

**Independent Test**: a panel test with a counting mock generator and the provider state set to unavailable, then to
consent denied; press Generate; read the UI state and the generator call count; press the offline button and generate.

**Acceptance Scenarios**:

1. **Given** a provider engine whose state is "unavailable: <reason>", **When** the panel is shown, **Then** Generate is
   disabled, the reason is shown in words, and the offline choice is offered.
2. **Given** consent denied, **When** the person presses Generate (or its keyboard equivalent), **Then** nothing is
   requested from the provider (the counting mock reports 0 calls), no job record is written, and the reason "consent
   denied" is shown.
3. **Given** a provider variant that failed with a provider error during a job, **When** the job stops, **Then** the row
   shows the error code, nothing is sent again by itself, and the offline choice is offered.
4. **Given** the person presses "Use the offline engine instead", **When** the engine changes, **Then** the panel states
   "offline native engine (no provider request)" and the change was the person's action; a following Generate uses the
   offline engine.

---

### Edge Cases

- A job with only refused/failed rows: summary "0 distinct of 0 stored", no difference text.
- All stored variants duplicates of the first: "1 distinct of N stored".
- Switching to the side already playing: nothing is released, nothing restarts.
- External MIDI output disconnected during stop: the stop is still completed in-app and the panel names the output
  error; the preview is still cleared on cancel.
- The song or a candidate changes while a pair is loaded: the existing stale rule applies (play refused until reload);
  stop/cancel still release notes.
- Provider state changes from unavailable to available while the panel is open: Generate becomes enabled only by the
  host's new state; nothing is sent until the person presses Generate.
- Cancel in the A/B panel during a running variant job: only the audition stops and clears; the job continues.
- A read-only project: generation disabled with the read-only reason (existing), which takes precedence over provider
  reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The variant generation panel MUST show, per stored variant row, the duplicate mark in text ("duplicate of
  variant N") or "distinct", or "distinctness unknown", from the MG-1072 results, in a column headed "Duplicate"
  whose accessible description explains the mark.
- **FR-002**: The variant generation panel MUST show a summary "D distinct of S stored" (and the unknown count when
  non-zero) for the selected job.
- **FR-003**: The variant generation panel MUST show, per stored variant, a factual difference in words: added,
  removed and changed note counts against the task's base and the bar range covered, from stored candidate data only
  (no rating, no quality word); "changed" is the stored evaluation's modified count and the bars are the first to last
  bar touched by the stored patch. The column is headed "Difference" and its cells carry an accessible description
  spelling out "A notes added, R removed, M changed, bars F to T".
- **FR-004**: The candidate decisions panel rows and the compare dock's status for the opened candidate MUST state,
  in text, when a candidate has the same notes as another candidate of the same task with the same base version (equal
  MG-1072 key) and name the earliest such candidate by its short hash.
- **FR-004a**: The compare dock MUST let the person choose side A as the base version (default) or another stored
  candidate of the same task, and state the choice in words on both side labels.
- **FR-005**: The A/B audition controller MUST support a start bar for the loaded pair: both sides start at that bar's
  first beat through their own tempo maps (MG-1072 aligned plan); a start bar beyond either side is refused with the
  reason and the previous start bar kept.
- **FR-006**: Switching sides MUST release (note-off) every sounding note of the outgoing side, on the in-app transport
  and on an external MIDI output, before the other side starts at the same bar and beat; switching to the active side
  releases nothing.
- **FR-007**: Stop MUST release every sounding note, send all-notes-off on every channel of the pair (external MIDI
  output) and reset the in-app transport, and return the position to the start bar.
- **FR-008**: Cancel MUST do everything Stop does and then unload the pair and clear the preview; Play and Switch are
  then refused with the reason "nothing loaded" until a pair is loaded again.
- **FR-009**: The A/B panel MUST offer the start bar ("Start at bar n&umber", Alt+U), Play/Pause, Switch, Stop ("&Stop",
  Alt+S) and Cancel ("&Quit preview", accessible name "Cancel preview", Alt+Q and Escape) as labelled controls with keyboard equivalents, and state the active side, the start bar, the state (playing, stopped, cleared) and the last
  release count in words.
- **FR-010**: The variant generation panel MUST accept a provider state set by the host (available, unavailable with a
  reason, consent denied) for a provider engine, never querying a provider itself (the state is ignored for the native
  engine); when not available, Generate and Continue are disabled, the reason is
  shown in words, and the generator is never called. If the host sets a not-available state while a provider-backed
  job is running, the panel stops the job before its next variant (remaining rows not run, reason cancelled) and shows
  the reason; nothing is resent.
- **FR-011**: The panel MUST never retry a provider request by itself and never switch engines by itself; the only way
  to the offline engine is the person's explicit "Use the offline engine instead" action, which is announced in the
  status text.
- **FR-012**: A provider-backed job that stops on a provider error MUST show the error code on the row and offer the
  offline choice; interrupted provider variants still need the existing charged-request acknowledgement.
- **FR-013**: Nothing in these panels MUST write the accepted song: auditions, stops, cancels, duplicate marks and
  refusal states write nothing; decisions go through the existing decision actions only.
- **FR-014**: Tests MUST use only recording stubs for the transport and MIDI output and a counting mock generator; no
  provider, no network, no audio device; Qt tests run offscreen with a timeout.
- **FR-015**: The AC05 transport-spy assertion (zero bytes on the network transport while refused) is delivered at X06
  through MG-1078; this feature's AC05 evidence is the UI state and the mock call count, and its test names the X06
  follow-up.

### Key Entities

- **Variant row view**: index, seed, state, candidate, duplicate mark, difference text.
- **Job summary**: distinct count, stored count, unknown count.
- **Aligned A/B state**: start bar, active side, playing/stopped/cleared, last release count, last refusal reason.
- **Provider state**: available | unavailable(reason) | consent denied, supplied by the host for a provider engine.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the dev job with one planted duplicate, 100% of rows show the correct duplicate/distinct text and the
  summary count equals the core's distinct count.
- **SC-002**: In the recorded audition (start bar, two switches, stop), 0 notes remain on without a note-off after the
  stop, both sides start at the same bar and beat, and all-notes-off is recorded on every channel of the pair.
- **SC-003**: After Cancel, no side is loaded and Play is refused with a stated reason in 100% of runs.
- **SC-004**: With the provider unavailable or consent denied, the generator is called 0 times and 0 job records are
  written; the reason is visible in the panel text.
- **SC-005**: Every new control is reachable and operable by keyboard alone, and every new state is stated in text
  (no colour-only cue), checked by the panel tests.

## Assumptions

- The host (studio shell) supplies the provider state from the existing consent and provider services; this feature
  adds only the panel input and display, not the consent or provider logic (MG-1078 owns the authorization record).
- The difference counts come from the stored candidate evaluation (added, removed, modified) and the task scope bars.
- Listening quality is not evaluated; no rating or preference is produced by these panels.
- The compare dock keeps its single transport rule (song, instrument preview and A/B never play at once).
