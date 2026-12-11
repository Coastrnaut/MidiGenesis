# Feature Specification: Scoped regeneration with locks, crossing notes, stale revision refusal and determinism

**Feature Branch**: `round8/mg-1059-1071-regen` (group G14; spec folder
`specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1059 (Round 8, handle F14-a, group G14, wave 3). Plan entry "MG-1059 — F14-a" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §R8F14 and §6 "F14 acceptance
references" (R8F14-AC01, AC02, AC03, AC05) plus the §"New explicit acceptance" F14 items (second-track failure under
the copy-on-success caller, retained same-channel/pitch collision, end-boundary note, exact accepted revision). Scope
text: "lock outside scope, crossing note, stale revision refusal, determinism; fixes the edit.cpp:144 hidden replacement
through `resolveStoredStrategy`". Predecessors MG-1010 (musical baseline, the parity arm), MG-1030 (generators unit and
moves; `edit.cpp` stays at `src/generators/edit.cpp`), MG-1038 (SMF product/oracle compare) and MG-1054 (finding record
and location format). Draft predecessor MG-1068 (stable recipe ids, later id): this feature adds only the stored-strategy
resolution seam and never renames or migrates strategy ids. Implementation starts only after the lead reports MG-1030
and MG-1054 converged.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Do locked sections protect notes during regeneration the same way region locks do? → A: Yes. A note sounding in a
  locked section (the workspace's section-lock regions) is a protected note exactly like a region-locked note, so the
  regeneration and the commit-path lock check agree on the same lock grain.
- Q: Which fields does the canonical event hash cover, and are note ids part of it? → A: Per track in ascending track
  id: track id, then each note as (start, duration, pitch, velocity) sorted by start, pitch, duration, velocity; note ids
  are excluded because they depend on allocation order, not on the music.
- Q: Does the regeneration library depend on the workspace library to build and accept proposals? → A: No. The
  proposal is a core value holding the base token as text and the scope as tracks plus a tick range; one small
  acceptance helper in the workspace layer turns it into a change request with that base token and declared scope.
- Q: Does the studio's regenerate-selection action change how it commits? → A: No. It keeps the synchronous
  copy-on-success path (its base is always the current head, so it cannot be stale); it gains the new refusal codes and
  the function's own outside-scope and lock post-check (FR-003). Proposals that can go stale use the acceptance helper.
- Q: Which notes may a fresh note collide with under the collision rule? → A: Only retained notes of the same pitch on
  the same track; fresh notes of one regeneration that overlap each other at the same pitch are resolved the same way
  (the later one is shortened or left out), so the result never holds two overlapping same-pitch notes on one track.

## User Scenarios & Testing *(mandatory)*

The users are a person who selects a few bars of one or more tracks and asks for new material there, the studio,
CLI/MCP and variant callers that run the same regeneration, and the later reject/undo (MG-1060), context (MG-1061),
motif (MG-1070) and repair (MG-1057) features that reuse its scope and proposal.

### User Story 1 - Only the selected bars change; every lock and every outside event stays exact (Priority: P1)

A person has a four-track, 16-bar song with a locked melody phrase, locked chords and a locked bass track. They select
lead bars 5-8 and regenerate. Everything outside the selection and everything locked must be exactly as before, and
only the unlocked lead notes that start inside bars 5-8 may change (R8F14-AC01).

**Why this priority**: this is the safety promise of regeneration; every later G14/G16 feature builds on it.

**Independent Test**: build the synthetic song in memory, regenerate, and compare the result with the base twice: once
in the product test and once through the independent SMF oracle (MG-1037 `--tuples`) on exported files, comparing every
tuple outside the scope and every locked tuple.

**Acceptance Scenarios**:

1. **Given** the synthetic four-track 16-bar song (lead, chords/keys, bass locked, drums), a note lock on two lead notes
   inside bars 5-8 and a region lock covering lead bar 7, **When** the lead is regenerated in bars 5-8 (half-open,
   1-based bars 5..8 = ticks [bar 5 start, bar 9 start)), **Then** every note, control event and chord outside the
   scope, every note-locked note, every region-locked note and every other track are identical field by field, and
   only unlocked lead notes whose onset lies in the scope are replaced.
2. **Given** the regenerated result, **When** the independent oracle compares base and result tuples, **Then** it
   reports zero differences outside the scope and zero differences on locked notes.
3. **Given** the result with one planted change of one tick on a note outside the scope (negative), **When** the
   result is checked against the proposal's declared scope (the workspace commit path) and by the independent
   oracle, **Then** both reject it and name the changed note.
4. **Given** a request that names a locked track, **When** regeneration is asked, **Then** it is refused with
   `regen.locked` and the song is unchanged.

---

### User Story 2 - Notes crossing the selection boundary are kept, never silently cut (Priority: P1)

A held note starts in bar 4 and sounds into bar 6; a locked note starts in bar 6 at pitch 67; the regenerated region
ends at bar 9 (R8F14-AC02 and the new explicit acceptance on same-pitch collisions and end-boundary notes).

**Why this priority**: today fresh notes can overlap a kept note of the same pitch on the same track, which an SMF reader
pairs ambiguously; and fresh notes are clipped at the region end without being reported.

**Independent Test**: hand-written golden boundary events (start, end, pitch for every note near both boundaries) and
the independent oracle's strict pairing (`--spans`) on the exported result.

**Acceptance Scenarios**:

1. **Given** a note that starts before the scope and ends inside or after it, **When** the region is regenerated,
   **Then** that note is retained unchanged (start, duration, pitch, velocity), and no fresh note of the same pitch on
   the same track overlaps it.
2. **Given** a fresh note that would overlap a retained note of the same pitch on the same track (crossing, note-locked
   or region-locked), **When** the region is regenerated, **Then** the fresh note is shortened to end at the retained
   note's start when at least the minimum length remains, otherwise it is left out; the retained note never changes,
   and the report counts the shortened and left-out notes.
3. **Given** a fresh note that would sound past the scope end, **When** the region is regenerated, **Then** it ends at
   the scope end and the report counts it as clipped (never silent).
4. **Given** the exported result, **When** the oracle pairs note-on and note-off events strictly, **Then** every note
   pairs (no open, unmatched or overlapping same-pitch pair on one channel) and the boundary notes equal the golden
   table.

---

### User Story 3 - A proposal made on an old version is refused, the newer version stays intact (Priority: P1)

A person asks for a regeneration at revision A, then edits the song (revision B) before accepting the proposal
(R8F14-AC03).

**Why this priority**: accepting an outdated proposal would silently overwrite the person's newer edit.

**Independent Test**: a workspace in memory; create proposal at A, commit an edit B, try to accept the proposal;
compare the workspace head hash before and after.

**Acceptance Scenarios**:

1. **Given** a proposal created at revision A, **When** the song has moved to revision B and the proposal is accepted,
   **Then** acceptance is refused with `ws.service.stale`, the head stays B with the same content hash, and the message
   offers the regenerate-on-current path ("regenerate on the current version").
2. **Given** the same proposal regenerated on B (same spec and seed), **When** it is accepted, **Then** it commits as
   one new version whose base is B and whose declared scope is the proposal's scope.
3. **Given** a proposal whose content changes a note outside its declared scope (planted), **When** it is accepted at
   the current revision, **Then** it is refused with `ws.service.out_of_scope` and nothing is stored (no silent
   overwrite).

---

### User Story 4 - Same request, same result; the stored strategy is never silently replaced (Priority: P2)

A person repeats a regeneration with the same seed, scope, base revision and engine version and expects the same
proposal. A song made with an engine that this build no longer knows must not be regenerated with a different engine
without saying so (R8F14-AC05; scope note on the edit.cpp:144 hidden replacement).

**Independent Test**: two runs with equal inputs compared byte for byte (canonical event hash); two runs with different
seeds give a diversity number; a track with an unknown recorded engine is regenerated without and with an explicit
strategy.

**Acceptance Scenarios**:

1. **Given** the same base song, scope, seed and build, **When** regeneration runs twice, **Then** the two proposals have
   the same canonical event hash and the same report, and an unrelated locked role is byte-identical in both.
2. **Given** two different seeds, **When** regeneration runs, **Then** the report gives a diversity diagnostic (count of
   in-scope notes that differ) and claims nothing about which is better (negative: a different seed is not
   guaranteed better).
3. **Given** a track whose recorded engine is not known to this build and no explicit strategy, **When** regeneration
   is asked, **Then** it is refused with `regen.unknown_stored_strategy` naming the recorded engine and offering an
   explicit strategy choice; the song is unchanged.
4. **Given** a track with no recorded engine and no explicit strategy, **When** regeneration runs, **Then** the role
   default is used and the report states "role default (no recorded engine)".
5. **Given** a track whose recorded engine is known, **When** regeneration runs without an explicit strategy, **Then**
   the recorded engine is used and the report names it.

### Edge Cases

- Scope at bar 0 (song start) or ending at or after the last bar: allowed; nothing before tick 0 is read; the end is the
  requested bar boundary even if no note reaches it.
- Empty scope (start bar not before end bar) or negative start: `regen.bad_region`, song unchanged.
- No track selected: `regen.no_tracks`; unknown track id: `regen.no_track`.
- Every in-scope note of the track is locked: nothing is removed; fresh notes avoid the locked notes by the collision
  rule; the report may show zero notes added.
- A region lock whose stored value cannot be read (`region:malformed`): regeneration is refused with `regen.locked`
  (fail closed), song unchanged.
- The second of two tracks fails (for example an unknown stored strategy on track 2): the direct function returns the
  error and the caller's copy is discarded; the accepted version is unchanged (copy-on-success caller contract). The
  direct function never commits; it validates every track before changing any track, so a failure leaves its input
  unchanged.
- A fresh note whose shortened length would be below the minimum note length (30 ticks): left out and counted.
- A note that starts exactly at the scope end: outside the scope, retained, and fresh notes end at or before its start.
- Drums: same rules (same pitch = same drum sound) on the percussion channel.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (scope)**: The regeneration scope MUST be the half-open tick range [start of the start bar, start of the end
  bar) on the selected tracks, using the song's own time map (any PPQ and metre). A note is in scope when its onset lies
  in the range. The scope is reported in the result as selected tracks plus the tick range, in the same form the
  workspace's declared-scope check reads.
- **FR-002 (protected notes)**: On a selected track, a note MUST be retained unchanged when any of these holds: its
  onset is outside the scope; it is note-locked; it is protected by a region lock that covers the track and has the
  notes kind, or by a locked section (sounding interval overlaps the lock or section range). Only the remaining in-scope notes are removed. Tracks not
  selected, chords, control events, section and region-lock metadata MUST stay byte-identical.
- **FR-003 (locks fail closed)**: A selected track that is locked, or a region-lock value that cannot be read, MUST
  refuse the whole request with `regen.locked` before any change. After building the result, the function MUST verify
  that the region-lock and note-lock checks report no violation and that no note outside the scope changed; any
  violation refuses with `regen.lock_violation` (or `regen.outside_scope`) naming the first offending note, and the
  input stays unchanged.
- **FR-004 (crossing and collision policy)**: Retained notes MUST never be shortened, moved or removed to resolve an
  overlap. A fresh note that would overlap a retained note of the same pitch on the same track MUST be shortened to end
  at that retained note's onset when the fresh note starts before it and at least 30 ticks remain; otherwise the fresh
  note is left out. The same rule applies between two fresh notes of one regeneration (the later onset yields), so no
  two same-pitch notes on one track overlap in the result. Fresh notes MUST end at or before the scope end (clipped). The report MUST give the counts removed,
  added, shortened for collision, left out for collision and clipped at the scope end.
- **FR-005 (atomic direct function)**: The direct regeneration function MUST validate every selected track (existence,
  lock, strategy resolution) before modifying any track, and MUST leave its input unchanged on every error. Its
  documented contract states that it mutates the composition it is given only on success and never commits a version.
- **FR-006 (proposal)**: A regeneration proposal MUST record the base revision token it was prepared against, the
  request (tracks, bars, seed, strategy as resolved per track), the resulting song, the declared scope and the report.
  Accepting a proposal MUST go through the workspace's single compare-and-commit path with that base token and that
  declared scope, so a moved head is refused with `ws.service.stale` and a change outside the scope with
  `ws.service.out_of_scope`; the stale message MUST offer regenerating on the current version. Acceptance never
  retries, rebases or merges by itself.
- **FR-007 (determinism)**: Equal base song, scope, seed, resolved strategy and build MUST give a byte-identical result
  and report. The report MUST include a canonical event hash of the in-scope result (lowercase sha256 of the canonical
  note list of the selected tracks: per track in ascending id, the track id and each note's start, duration, pitch and
  velocity sorted by those fields; note ids excluded), so two runs can be compared by hash.
- **FR-008 (diversity diagnostic)**: Given two proposals on the same base and scope, a diagnostic MUST report the number
  of in-scope notes present in one and not the other (by start, duration, pitch, velocity), without ranking them.
- **FR-009 (stored strategy resolution)**: Without an explicit strategy, the strategy for a track MUST be resolved as:
  recorded engine when known to this build; role default when the track has no recorded engine (reported as "role
  default (no recorded engine)"); refusal `regen.unknown_stored_strategy` naming the recorded engine when it is
  recorded but unknown. An explicit unknown strategy keeps `regen.unknown_strategy`. The resolution MUST be one named
  function shared by every caller (studio, CLI/MCP and the native variant generator), so no caller substitutes an
  engine silently.
- **FR-009a (engine sentinels; research rulings 2026-12-10 section 21, a7 item 2)**: the recorded "engines" `import`
  (an imported SMF track, `src/midi/smf.cpp`) and `pipeline` (a track made by the `pipeline` command,
  `src/generators/pipeline.cpp`) are track-origin markers, not engine ids. This closed list counts as "no recorded
  engine": the track gets the role default, reported as "role default (track origin: import)" or "... pipeline)" in the
  report, the log and the undo label, so the substitution is announced, never silent. The role-default table is
  Drums -> `drums_rock`, Bass -> `bass_root_fifth`, every other role -> `contour_arch`; a change to the table or the
  sentinel list is a spec change. `regen.unknown_stored_strategy` stays for every other unknown or retired engine id.
  Experiment kits (MG-1062, MG-1072) always pass an explicit strategy and record it, whatever this rule says.
- **FR-010 (callers)**: The studio's regenerate-selection action and the native variant generator MUST keep working
  through the copy-on-success contract and MUST surface the new refusal codes unchanged. Their behaviour on songs with
  no locks, no crossing notes and a known engine, no recorded engine or an engine sentinel (FR-009a) MUST stay
  byte-identical to before (parity with the MG-1010 baseline
  arm and the existing edit tests), except that a fresh note colliding with a retained same-pitch note is now shortened
  or left out.
- **FR-011 (findings location)**: Refusals that name a note (FR-003) MUST give its location in the MG-1054 location text
  form (`T<track>:<bar.beat.tick> [<start>,<end>)`).
- **FR-012 (offline)**: Regeneration MUST stay in the Qt-free core with no provider, network or file access; tests run
  on synthetic in-memory songs and generated files under the build tree only.

- **FR-013 (layering)**: The proposal MUST be a core value without workspace types; one acceptance helper in the
  workspace layer builds the change request (base token, declared scope, reason) from it. The studio action keeps its
  synchronous copy-on-success path and is not routed through proposals.
- **FR-014 (independent evidence)**: The independent comparison MUST read only exported MIDI files with the separate
  SMF oracle program (MG-1037), which links no product code; the comparison script reads the oracle's output and the
  hand-written expectations only, never product output text.

### Key Entities

- **Regeneration request**: tracks, start bar, end bar, seed, optional explicit strategy.
- **Regeneration scope**: selected tracks and the half-open tick range; the declared scope given to the commit path.
- **Regeneration report**: counts (removed, added, shortened, left out, clipped), per-track resolved strategy and its
  origin (explicit, recorded, role default), the canonical in-scope event hash and a log line per track.
- **Regeneration proposal**: base revision token, request, resolved strategies, resulting song, scope, report.
- **Protected note**: a note retained by FR-002 (outside the scope, note-locked or region-locked).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the AC01 fixture, 0 differences outside the scope and 0 differences on locked notes, found by both the
  product check and the independent oracle; the planted one-tick change is rejected in 2 of 2 checks.
- **SC-002**: In the AC02 fixture, 100% of boundary events equal the hand-written golden table; 0 overlapping same-pitch
  pairs on one channel in the exported file; every clip, shortening and leave-out appears in the report counts.
- **SC-003**: In the AC03 scenario, the stale acceptance is refused in 1 of 1 attempt and the head content hash is equal
  before and after; the planted out-of-scope proposal is refused and nothing is stored.
- **SC-004**: 2 of 2 equal-input runs give the same canonical event hash; the unrelated locked role is byte-identical in
  both; the different-seed pair reports a diversity count without a ranking.
- **SC-005**: An unknown recorded engine is refused in 1 of 1 case with the engine named; 0 silent engine substitutions
  remain in the regeneration callers.
- **SC-006**: The existing edit, variant and studio regeneration tests and the MG-1010 musical baseline cases give the
  same results as before the change.

### Evidence

- `core.regen_scope_standalone` output (`regen_scope_check: OK` and its per-case lines) and
  `core.regen_scope_oracle` output (`regen scope oracle: OK <n> files`), saved by the implement step as
  `evidence/regen-scope-ctest.log` in this feature folder.
- The hand-written `tests/core_standalone/regen_scope/boundary_golden.txt` (AC02) and the exported files under the
  build tree named in that log.
- The targeted parity run (FR-010, SC-006) saved as `evidence/parity-ctest.log`.

## Assumptions

- Bars in requests stay 0-based in the function interface (as today); user-facing text shows 1-based bars.
- The minimum fresh note length after shortening is the existing 30-tick motif minimum.
- The proposal object is a core value; the studio keeps its synchronous copy-on-success path, where the base is always
  the current head, so the stale refusal is exercised through the workspace service path used by proposals.
- Chord and control events are never regenerated by this function, so "locked chords" are protected by being
  unchanged; region locks on chords and controls are verified by the same lock check.
- MG-1068 later maps legacy engine ids through stable recipe ids inside the same resolution function; until then an
  unknown recorded engine is refused.
