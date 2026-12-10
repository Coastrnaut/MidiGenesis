# Feature Specification: Variant distinctness, reject-all and aligned switch plan

**Feature Branch**: `round8/mg-1072-1103-variants` (group G16; spec folder
`specs/1072-mg-1072-variant-distinctness-reject-all-aligned`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1072 (Round 8, handle F20-a, group G16, wave 3). Plan entry "MG-1072 — F20-a" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan §R8F20 and §6 R8F20-AC02 (diversity), R8F20-AC04
(reject all, shared execution with R8F14-AC04; distinct assertion "accepted song exact", negative "crash during preview
recovers") and the core part of R8F20-AC03 (aligned audition; the panel part is MG-1073). Scope text: "distinctness hash
and duplicate marking, reject-all with no mutation, aligned switch plan". Files: the variant job service (except the
native variant generator), the candidate store, the A/B audition plan, and the new checks `variant_distinct_check` and
`audition_align_check`. Predecessors: MG-1059 (scoped regeneration and proposals), MG-1068 (recipes: one recipe brief
composed with several seeds is the diversity input), MG-1010 (musical baseline on dev fixtures), MG-1071 (audition
pair), MG-1060 (reject and undo of one proposal; it names this feature as the owner of stored reject-all and
distinctness in the candidate store).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: How are tracks matched when two versions are compared for the key? → A: Candidates of one song are compared by
  the stable track id (the same id in base and candidate); free compositions without shared ids (recipe compositions)
  by track order in the composition. Track names never enter the key.
- Q: What does one reject-all cover? → A: The undecided candidates of one variant job when a job is named, otherwise
  every undecided candidate of the task; "undecided" means no current rejection and no patch decision
  (approve, reject or revise); a stale candidate (base no longer the head) without a decision is undecided.
- Q: What form does the key take in records and reports? → A: The text `ev1:` followed by the lowercase hex SHA-256 of
  the canonical event lines (one line per event, sorted); the version prefix changes if the canonical form ever
  changes.
- Q: How are the key and the duplicate mark stored on a variant result? → A: As two new optional members of the
  existing variant result record (the key, and the earliest index with the same key), written only for new results;
  records stored before keep their exact bytes.
- Q: How is a crash in the middle of reject-all simulated? → A: The in-memory store's existing "fail the next commit"
  test switch makes the single reject-all transaction fail; then the service is dropped and reopened over the same
  store. A crash during preview is simulated by dropping the service while the A/B copies and the aligned plan exist.

## User Scenarios & Testing *(mandatory)*

The users are a person who asks the studio for a few alternatives of one passage and auditions them before deciding,
the AI roles and agents that request variants through the same services, and the reviewer who checks the evidence
(event report, hashes, transport log).

### User Story 1 - Only materially different alternatives count (Priority: P1)

The person asks for several alternatives of the same brief (the same recipe or the same task scope with different
seeds). Two alternatives whose musical events are the same are shown as one alternative with a duplicate mark, even
when their stored records differ only in metadata (names, provenance, timestamps, note ids, model labels)
(R8F20-AC02).

**Why this priority**: offering three "alternatives" that sound the same wastes the person's listening time and
misstates diversity; it is the first exit criterion of F20 ("actual distinct playable alternatives, duplicate
handling").

**Independent Test**: compose one dev recipe brief with several seeds and run one variant job on a dev task; compute
the distinctness key of every result and write the event report; compare with planted duplicates.

**Acceptance Scenarios**:

1. **Given** one recipe brief composed with seeds 1..N, **When** the distinctness keys are compared, **Then** results
   with equal canonical events share one key, the report lists each distinct group once, and the distinct count equals
   the number of groups.
2. **Given** a variant job whose results include two candidates with equal canonical events but different record
   hashes, **When** the job finishes, **Then** the later result is marked as a duplicate of the earlier index and the
   job's distinct count excludes it.
3. **Given** a planted pair that differs only in metadata (track name, note ids, provenance, timestamps, model label,
   event order inside one tick), **When** keys are compared, **Then** the keys are equal (the metadata difference is
   not counted as distinct).
4. **Given** a planted pair that differs by one note (one tick, one pitch, one velocity step or one duration tick),
   **When** keys are compared, **Then** the keys differ.

---

### User Story 2 - Reject all leaves the accepted song exact (Priority: P1)

After auditioning several proposals based on the accepted revision, the person rejects all of them at once. The
accepted song (head revision, canonical events, locks, names) is exactly as before; every rejected candidate's
material is retained and can be reinstated; a crash during preview or during the reject-all leaves no partial
accepted edit (R8F20-AC04, shared execution with R8F14-AC04).

**Why this priority**: "no accepted state mutation before accept" is an F20 exit criterion and a constitution rule
(single mutable score, transactional changes).

**Independent Test**: a dev workspace at revision A with protected events and at least two stored candidates based on
A; audition (prepare the A/B pairs and the switch plan), reject all, then compare head, version count and canonical
event hash of the accepted song before and after; repeat with a simulated crash during preview and during the
reject-all.

**Acceptance Scenarios**:

1. **Given** revision A and three undecided candidates of one task, **When** the person rejects all, **Then** every one
   of them has a current rejection, the head is still A, the accepted song's canonical event hash is unchanged and no
   version, branch or name was created or changed.
2. **Given** one of the candidates was already rejected or approved, **When** the person rejects all, **Then** only the
   undecided ones are rejected, the others are listed as skipped with their reason, and nothing fails.
3. **Given** a simulated crash during preview (the service is dropped while A/B copies exist) **When** the workspace is
   reopened, **Then** the head is A, the accepted song is exact and every candidate is still listed and loadable.
4. **Given** a simulated crash in the middle of the reject-all (the store fails the single reject-all commit), **When** the workspace is
   reopened, **Then** either all or none of the rejections are present (one transaction), and the accepted song is
   exact.
5. **Given** a read-only workspace or a caller without permission, **When** reject-all is asked, **Then** it is refused
   with the existing service error and nothing is written.

---

### User Story 3 - Aligned switch between alternatives with a clean stop (Priority: P2)

The person selects a bar and auditions two or more alternatives from that bar. Every alternative starts at the same
musical origin (the selected bar's first beat through each alternative's own tempo map). Switching from one to another
keeps the musical position, releases every note that was sounding, and stopping or cancelling releases every note and
clears the preview (R8F20-AC03, core part; the panels are MG-1073).

**Why this priority**: comparing alternatives is only fair at a common origin; a stuck note after a switch or stop is a
real defect that ruins listening.

**Independent Test**: build an aligned plan for two dev variants at a selected bar; replay the plan's event schedule
through a recording transport stub (no audio device) with a switch and a stop; check the origin, the switch position
and that every note-on has a note-off by the stop.

**Acceptance Scenarios**:

1. **Given** two variants and a selected bar 5, **When** the aligned plan is built, **Then** both start at bar 5 beat 1
   of their own tempo map and the plan names that common origin.
2. **Given** playback of variant 1 with notes sounding at the switch time, **When** the person switches to variant 2,
   **Then** the plan releases every sounding note of variant 1 (note-off on its channel and pitch) before variant 2
   starts at the same bar and beat.
3. **Given** playback, **When** the person stops or cancels, **Then** every sounding note is released, an all-notes-off
   is sent on every channel used, and the preview is cleared (no side remains loaded, the position resets to the
   origin).
4. **Given** a selected bar beyond the end of one variant, **When** the plan is built, **Then** it is refused with a
   named code instead of starting one side elsewhere.

---

### Edge Cases

- A job with one stored result: distinct count 1, no duplicates.
- All results duplicates of the first: distinct count 1, every later stored result marked with the first index.
- A refused, failed or not-run row has no key and is not counted.
- Results stored before this feature (no key in the record): the key is computed on load from the candidate version;
  the old record bytes and hashes are unchanged.
- Notes with equal onset and pitch in one track (unison doubling) count as two events; event order within one tick
  does not matter.
- Reject-all with no undecided candidate: nothing written, a "nothing to reject" result.
- A candidate based on a revision other than the head (stale) is still rejectable; rejection never touches the head.
- Tempo maps that differ between variants: the origin is the same bar and beat, not the same second.
- A note that starts before the selected bar and sounds across it is not started mid-note at the origin (no partial
  note-on); notes are played from their onsets at or after the origin.
- A switch to the side that is already playing is a no-op with no note-off burst.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compute a distinctness key for a song or a candidate version from its canonical musical
  events only: for every note, the track's stable identity within the comparison (see the track rule at the end of this
  requirement), channel, onset tick, duration in ticks, pitch and velocity, plus the tempo map and meter events; note ids,
  names, colours, provenance, model labels, timestamps and the order of events within one tick MUST NOT change the key.
  Tracks are identified by stable track id for candidates of one song and by track order for free compositions; the
  key is the text `ev1:` plus the lowercase hex SHA-256 of the sorted canonical event lines.
- **FR-002**: The key MUST be restricted to the compared scope when a scope is given (the task's tracks and bars), so
  that equal material inside the scope is equal regardless of untouched material outside it, and MUST cover the whole
  song when no scope is given. Inside a scope, notes belong to it by onset bar; tempo and meter events are always
  included whole (they define the bars).
- **FR-003**: Each stored variant result MUST carry its distinctness key; a stored result whose key equals the key of an
  earlier stored result of the same job MUST be marked as a duplicate of the earliest such index; the existing
  record-hash `sameAs` mark is kept unchanged. Key and duplicate index are two new optional members of the variant
  result record, written only for new results.
- **FR-004**: The job view MUST report the number of distinct stored results and, for each distinct group, its
  member indices; duplicates MUST NOT be counted as distinct.
- **FR-005**: Results stored before this feature MUST keep their exact record bytes; their key is derived on load from
  the candidate version, and a key that cannot be derived is reported as unknown, never as distinct.
- **FR-006**: The diversity check MUST compose one dev recipe brief (MG-1068 recipe interface) with at least five
  seeds and one dev variant job, and write an event report (a text file in the check's work folder under the build
  tree) listing per item: seed or index, key, group, note count and, for the first member of every group after the
  first, the first canonical event line that differs from the first group's first member ("same as group N" for
  duplicates); the report contains no audio and no rating.
- **FR-007**: The system MUST offer reject-all for the undecided candidates (see Clarifications) of one variant job
  when a job is named, otherwise of one task: each receives the existing rejection record, all written in one
  transaction; other candidates are skipped with one reason each (`approved`, `revise`, `rejected` for a reject patch
  decision, `already_rejected` for a current rejection record); the rationale and actor are recorded. With nothing to
  reject, nothing is written and the result says so.
- **FR-008**: Reject-all MUST NOT create, change or delete any version, branch, name, lock or head; candidate material
  MUST stay retained and reinstatable by the existing reinstate action.
- **FR-009**: A failure during reject-all MUST leave no rejection of that request written (all or none); a failure or
  crash during preview MUST leave the accepted revision and every candidate unchanged.
- **FR-010**: Reject-all MUST be refused with the existing service errors on a read-only workspace or without
  permission, writing nothing.
- **FR-011**: The system MUST build an aligned audition plan for two to eight variants and a selected bar: the common
  origin (bar and beat) and each variant's start position through its own tempo map; a selected bar at or beyond the
  end of any variant (its last note end) is refused with `ab.align.bar`, a variant count outside 2..8 with
  `ab.align.count`, and a variant index out of range with `ab.align.index`.
- **FR-012**: The aligned plan MUST define switching between any two variants: the same musical position in the target
  through its own tempo map (never before the target's origin), the note-offs for every note of the source sounding at
  the switch position (a note sounds when its onset is at or after the origin and onset <= position < onset +
  duration), and whether to resume playing (only when it was playing). Switching to the current variant keeps the
  position and releases nothing.
- **FR-013**: The aligned plan MUST define stop and cancel: note-offs for every sounding note, all-notes-off on every
  channel used by any loaded variant, and a cleared preview state (no loaded side, position back at the origin).
- **FR-014**: Notes that start before the origin MUST NOT be started at the origin; playback from the origin plays
  notes whose onsets are at or after it.
- **FR-015**: Everything in this feature MUST be part of the Qt-free core, use no network and no provider, and
  audition and reject-all MUST never write the accepted song.
- **FR-016**: The checks MUST name their tests: `variant_distinct_check` (FR-001..006) and `audition_align_check`
  (FR-011..014) as test executables (CTest `core.variant_distinct`, `core.audition_align`), and the reject-all and
  crash cases (FR-007..010) as named cases of the variant job check (CTest `core.variant_jobs`); each case prints the
  acceptance id it covers (R8F20-AC02, AC03, AC04).

### Key Entities

- **Distinctness key**: a hash of the canonical musical events of a song or candidate within an optional scope.
- **Distinct group**: the set of variant indices (or recipe seeds) sharing one key; its first member is the
  representative.
- **Duplicate mark**: on a stored variant result, the index of the earliest result with the same key.
- **Reject-all result**: the list of rejected candidates, the list of skipped candidates with reasons, and the
  transaction outcome.
- **Aligned audition plan**: the common origin, per-variant start positions, and the switch and stop rules
  (note-offs, all-notes-off channels, resume flag, cleared state).
- **Event report**: the evidence file of the diversity check (per item key, group, note count, first difference).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the dev fixtures, 100% of planted metadata-only pairs get equal keys and 100% of planted one-event
  differences get different keys.
- **SC-002**: For a recipe brief composed with at least five seeds, the event report's distinct count equals the
  number of groups found by an independent pairwise event comparison in the test, with zero disagreement.
- **SC-003**: After reject-all on a workspace with at least two undecided candidates, the accepted song's canonical
  event hash, head and version count are identical before and after (0 differences), and every candidate is
  reinstatable.
- **SC-004**: In both simulated crash cases (during preview, during reject-all) the reopened workspace has the same head
  and accepted event hash as before, and the rejection count is either 0 or the full count.
- **SC-005**: In the transport replay with at least one switch and one stop, every note-on has a matching note-off by
  the stop (0 stuck notes), both variants start at the same bar and beat, and after cancel no side is loaded.
- **SC-006**: The new checks run offline in under 60 seconds each on the dev fixtures and make zero network or provider
  calls.

## Assumptions

- Proposals and candidates are the existing stored candidates (MG-363) and variant results (MG-457); the in-memory
  proposal set of MG-1060 is not changed by this feature.
- The diversity input uses the dev recipes shipped by MG-1068; if a recipe id changes, the check uses the catalog's
  first recipe with at least two roles.
- R8F14-AC04 is a shared execution: its accept-then-undo half (exact old revision restored) is asserted by MG-1060;
  this feature keeps the distinct R8F20-AC04 assertions (accepted song exact after audition and reject-all, recovery
  after a crash during preview).
- "Duplicates collapsed or marked" is met by marking: duplicates stay stored (material is never discarded silently) and
  are counted once.
- The transport in tests is a recording stub of the plan's events; no audio device, no real-time timing; real playback
  and its listening are not evaluated here (no fabricated listening).
- The Qt panels showing duplicates, difference, stop and refusal are MG-1073; this feature delivers the core plans they
  call.
- Velocity is part of the key (a velocity change is audible); MIDI program and volume are aligned in the A/B pair and
  are not part of the key.
