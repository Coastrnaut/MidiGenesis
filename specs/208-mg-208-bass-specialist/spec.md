# Feature Specification: MG-208 Bass specialist

**Feature Branch**: `worktree-agent-a21d7b05ceeb0dad6` (spec directory `208-mg-208-bass-specialist`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-208 Bass specialist: Coordinate bass movement with harmony and kick without collisions. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Register, rhythmic alignment and locked patterns. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: Which track is the bass and which notes are the kick? → A: The bass is the named track, else the first track with role bass. The kick is GM keys 35 and 36 on the named kick track, else on every drums-role or channel-10 track.
- Q: What counts as "at the chord change" and as "with the kick"? → A: A bass note counts at a chord change when it starts within a sixteenth (PPQ/4 ticks) at or after the chord start, or is already sounding at the start. A bass onset is aligned when a kick starts at exactly the same tick. A flam is a kick start 1..PPQ/8 ticks (a thirty-second note) before or after a bass onset, with no kick exactly on it.
- Q: How are the rates computed? → A: Register compliance = notes inside the register / all bass notes. Chord-tone share = chord changes with a chord tone at the change / chord changes inside the analysed range. Root share is the same with the root. Kick alignment = aligned bass onsets / bass onsets (-1 when there are no kick notes). An empty bass has all rates 0.
- Q: How are candidates generated, filtered and ranked? → A: Compatible strategies (category bass, role bass; catalog order rotated by the seed, or an explicit list) are paired round-robin with seeds ctx.seed, ctx.seed+1, ...; at most 4 x candidates attempts. Each attempt is adjust_track (engine, when different) + regenerate_phrase (section, seed), dry-run on a private copy. A candidate is dropped when any section note is outside the register, any collision of a non-locked bass note exists in the section (collisions of user-locked notes are reported, never disqualifying, because the user chose to keep them), the dry run fails (MGL or lock invariant), or it is within 0.1 Jaccard distance (over (tick, pitch) events) of the current line or a kept candidate. score = 0.35 x chord-tone share + 0.15 x root share + 0.3 x kick alignment (0.5 when not applicable) + 0.2 / (1 + flams), rounded to 4 decimals; ties keep attempt order.
- Q: What does a locked pattern mean here? → A: Any set of user-locked bass notes (for example all notes of one bar). MGL keeps them during regeneration and the MG-202 invariant checks them on every dry run; a locked bass track or section is refused before generation.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bass review against harmony, kick and register (Priority: P1)

The producer asks the bass specialist to check the bass part. For the bass track it reports:

- every note outside the bass register (the track's plan register, else E1..G3),
- every chord change where the bass does not sound a chord tone (or sounds nothing) at the change, and whether
  the root is used,
- how many bass onsets land with a kick drum hit (rhythmic alignment),
- every near miss, where bass and kick start within a thirty-second note of each other but not together (a flam),
- every collision: a bass note that sounds together with a low note (below middle C) of another pitched track at
  the same pitch, or with pitch classes a semitone apart (minor second, major seventh or their compounds); octave
  doublings are not collisions.

Each finding names its bar, the tracks and the pitches involved. Summary rates cover register compliance,
chord-tone share at changes, root share and kick alignment.

**Why this priority**: The review is the evidence for "register, rhythmic alignment" and for "without collisions".

**Independent Test**: on a hand-built score, a bass note at C1 (below the register), a bass F# under a C chord,
a bass hit 10 ticks after a kick, and a low cello note a semitone from the bass are each reported in their bar. A
clean bass on every kick with chord roots gives 100% compliance, 100% root share and 100% alignment.

**Acceptance Scenarios**:

1. **Given** a snapshot with bass and drums, **Then** each finding names a bar, the bass track and (for kick and collision findings) the other track.
2. **Given** no bass track, **Then** the review says so and returns no profile (`orch.bass.no_bass`).

---

### User Story 2 - Bass line candidates coordinated with harmony and kick (Priority: P1)

The producer asks for new bass lines for a section. The specialist offers up to eight candidates made by the
catalog's bass strategies, each with a seed. Each candidate is tried on a private copy of the project (engine change
and section regeneration) and measured. A candidate with any note outside the register, or with any collision of a non-locked bass note, is
dropped with the reason. The remaining candidates are ranked by chord-tone share at changes, root share, kick
alignment and the absence of flams. Candidates differ from each other and from the current line in at least 10% of
their (onset, pitch) events.

**Why this priority**: This is the generation side of the acceptance.

**Independent Test**: on the fixture, every returned candidate has 100% register compliance, zero collisions,
measured values that equal an independent recomputation from the dry-run notes, and a deterministic order for a
fixed seed.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** a request for a track that is not a bass track, **Then** it is refused (`orch.bass.bad_request`).

---

### User Story 3 - Locked patterns survive (Priority: P1)

A user locks the bass notes of a bar (a locked pattern) or the whole bass track. Locked notes appear unchanged in
every candidate's dry run and after an approved proposal. A locked bass track, or a locked section, is refused with
`orch.bass.locked` before anything is generated.

**Why this priority**: This is the third part of the acceptance ("locked patterns").

**Independent Test**: lock the bass notes of the first bar of the section, then propose. Every candidate keeps them
exactly; after approval they are identical; the MG-202 lock invariant reports no violation.

---

### User Story 4 - Proposals through the composition state (Priority: P2)

A chosen candidate becomes an MG-202 transaction proposal authored by `bass_specialist`. Nothing changes before user
approval, and the approved bass equals the candidate's dry run.

### User Story 5 - Optional provider commentary (Priority: P3)

As in MG-204 and MG-206: an optional, bounded and minimized commentary over the symbolic findings. Invalid answers
fall back to the offline result, and mock providers are labelled honestly.

### Edge Cases

- No drums track, or no kick notes: kick alignment is reported as not applicable (-1) and no flam is possible.
- A bass track with no notes: the rates are 0 and there are no findings beyond "empty".
- An unknown track, section or kick track, candidates outside 1..8, a non-bass strategy, or a track that does not play in the section → `orch.bass.bad_request`.
- If no candidate passes the register and collision checks within the attempt bound → `orch.bass.infeasible`, with the reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST report register violations, chord-change checks (chord tone, root, silence), kick alignment, flams and collisions, each linked to bar and tracks, plus summary rates.
- **FR-002**: The register MUST be the plan register of the bass track when set, else E1 (28)..G3 (55).
- **FR-003**: The kick MUST be GM keys 35 and 36 on the named kick track, or on every drums-role or channel-10 track.
- **FR-004**: Candidates MUST come from registered strategies of category bass that support the bass role. They MUST be dry-run on private copies, deterministic per seed, distinct (at least 0.1 Jaccard distance over (tick, pitch) events), and free of register violations and of collisions of non-locked bass notes. At most 8 are returned and at most 4 x candidates attempts are made.
- **FR-005**: Locked tracks and sections MUST be refused, and locked notes MUST survive (MG-202 lock invariant checked on every dry run).
- **FR-006**: Candidates MUST become MG-202 transaction proposals authored by `bass_specialist`.
- **FR-007**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Bass review**: bass track, kick track, register, findings, register compliance, chord-tone share, root share, kick alignment, flams, collisions, summary, provenance.
- **Bass request**: track, section, candidates, optional strategies, optional kick track.
- **Bass candidate**: id, strategy, seed, notes in the section, the measures above, distance to current, score, rationale, transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the tests stay inside the register and have zero collisions of non-locked bass notes.
- **SC-002**: The reported kick alignment equals an independent recount in the tests.
- **SC-003**: 0 locked bass notes change in any dry run or approved proposal in the tests.
- **SC-004**: Existing Debug, Release and core-only suites keep passing.

## Assumptions

- Low-register collisions consider only other pitched (non-drum) tracks below MIDI 60. The semitone interval
  class and exact unisons are treated as masking or beating risks; octave doublings are not. This is a rule of thumb from auditory
  grouping and orchestration practice (McAdams et al., S060; Huron, S061), not a perceptual measurement.
- The bass and kick relationship follows general groove practice (Witek et al., S020; Janata et al., S025). No
  transcribed bass line or artist style is used.
