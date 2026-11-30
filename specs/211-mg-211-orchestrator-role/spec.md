# Feature Specification: MG-211 Orchestrator role

**Feature Branch**: `worktree-agent-a5a5dbbd49e42b48b` (spec directory `211-mg-211-orchestrator-role`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-211 Orchestrator role: Coordinate instrumental color, range, texture and doubling. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Role balance and instrument constraints. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: How is a track's instrument resolved? → A: (1) the plan track's INSTRUMENT, when it names a catalog instrument whose program equals the track's program; (2) otherwise the first catalog instrument with the track's role and program; (3) otherwise the role's default instrument. The resolution source (`plan`, `program`, `role_default`) is reported. Drum and percussion tracks resolve to the rhythm layer and are not range-checked.
- Q: Which layer is each role in? → A: Foreground: lead, winds, brass. Harmony and texture: piano, pad, chords, strings, guitar, arpeggio, other. Bass: bass. Rhythm: drums, percussion (or MIDI channel 10). A track is active in a section when a note starts in it.
- Q: What exactly are masking, crowding, missing foreground and doubling? → A: Crowded (warning): more than 2 active foreground tracks. Missing foreground (info): at least 2 active pitched tracks and no active foreground. Masking (warning): an active harmony or bass track whose median section pitch is within 3 semitones of an active foreground track's median. Doubling (info): two active pitched tracks where at least 75% of the notes of the track with fewer notes (at least 4) start with a note of the other track of the same pitch class. Section findings are linked to the section's first bar. Range (warning), polyphony (warning) and articulation (warning) findings are linked to the note's bar; polyphony is counted at each onset as in the instrument table.
- Q: How are candidates ordered, filtered and scored? → A: Registered strategies of category `orchestration`, `idiom` or `voice_leading` whose roles include the track's role, in catalog order rotated by the seed (or an explicit list, each checked); attempts pair strategies round-robin with seeds ctx.seed, ctx.seed+1, ... (at most 4 x candidates). Kept only with zero range, polyphony and articulation findings for the track in the section, no masking or crowding warning involving the track, no doubling with a foreground track unless `allowDoubling`, and Jaccard distance (tick, pitch) at least 0.1 from the current part and kept candidates. score = 0.5 x separation + 0.5 x centrality, separation = min(1, |median - foreground median| / 12) (1 without another active foreground track), centrality = 1 - |median - range centre| / (half range), clamped to 0..1.
- Q: What does a requested instrument change? → A: Its role must equal the track's role (else `orch.orc.bad_request`); the transaction sets its GM program with `adjust_track`, and the candidate is checked against that instrument. The plan's INSTRUMENT name is not rewritten (transactions cannot); resolution step 2 then picks the instrument by program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Orchestration review: instrument constraints, balance, texture and doubling (Priority: P1)

The producer asks the orchestrator to check the arrangement. The orchestrator resolves the instrument of every
track, using the plan's instrument, else the track's program, else the default for the track's role. For every
track it reports, linked to bar and track:

- **range**: notes outside the instrument's playable range;
- **polyphony**: more simultaneous notes than the instrument can play;
- **articulation**: articulations the instrument does not support.

For every section it reports the **role balance**: how many tracks are active in each layer (foreground melody,
harmony and texture, bass, rhythm). It also reports these, linked to section, bar and tracks:

- **crowded foreground**: more than two foreground tracks at once;
- **missing foreground**: a section with several pitched tracks but none in the foreground;
- **masking**: an accompanying track that sits in the foreground's register;
- **doubling**: two tracks that mostly play the same pitch classes at the same instants. This is informational,
  since doublings can be intended.

It also reports the texture: active tracks, layers, maximum simultaneous pitched notes and register span.

**Why this priority**: This is the acceptance: "role balance and instrument constraints".

**Independent Test**: on hand-built scores, each of these is reported in its bar and section:

- a violin note below its range;
- three simultaneous notes on a monophonic lead;
- a staccato pad;
- three lead tracks at once;
- a pad in the lead's register;
- an octave doubling.

A balanced, in-range arrangement produces no warnings.

**Acceptance Scenarios**:

1. **Given** a snapshot, **Then** every finding names its bar, section and track(s), and every section has a balance and texture profile.
2. **Given** a score with no pitched track, **Then** the review says so (`orch.orc.no_tracks`).

---

### User Story 2 - Recolour and re-texture a part within instrument constraints (Priority: P1)

The producer asks the orchestrator for alternatives for one track in one section, optionally with a new instrument
(instrumental colour). The orchestrator tries the catalog orchestration texture, instrument idiom and voice-leading
strategies that suit the track's role, each on a private copy of the project.

A candidate is kept only when the track's part in the section meets every requirement:

- it stays inside the instrument's range and polyphony and uses only supported articulations;
- it does not mask the foreground;
- it does not double the foreground, unless doubling is requested;
- it leaves the section's role balance free of new warnings.

A requested instrument must belong to the track's role family, and its program is set in the same transaction.

**Why this priority**: This is the generation side: "coordinate instrumental color, range, texture and doubling".

**Independent Test**:

- Every candidate, rechecked by an independent oracle against the instrument's published range values, has zero
  notes out of range and at most the instrument's polyphony.
- A violin recolouring sets program 40 and keeps every note in 55..103.
- A trumpet requested for a strings track is refused.
- The section keeps exactly the same foreground count.

**Acceptance Scenarios**:

1. **Given** the same seed, **Then** the candidates are identical.
2. **Given** a request for doubling, **Then** candidates that double the foreground may be kept; otherwise they are dropped with the reason.
3. **Given** an unknown track, section, instrument or strategy, **Then** the request is refused (`orch.orc.bad_request`).

---

### User Story 3 - Locks and proposals (Priority: P2)

A locked track or section is refused with `orch.orc.locked`. Locked notes survive every dry run and approval. A
chosen candidate becomes an MG-202 transaction proposal authored by `orchestrator`. Nothing changes before the user
approves, and the approved section equals the dry run.

### User Story 4 - Optional provider commentary (Priority: P3)

As for the earlier specialists: an optional, bounded and minimized commentary over the symbolic findings, with an
offline fallback and honest mock labelling.

### Edge Cases

- Drum and percussion tracks count in the rhythm layer only. They are not checked for pitch range, because the
  percussion specialist reviews GM keys.
- An empty section: its balance has zero counts and it has no findings.
- A track whose plan instrument and program disagree: the plan instrument wins when its program matches; otherwise
  the program within the role decides.
- The other refusal and failure cases:
  - candidates outside 1..8, a drum track as the target, or a track role that no orchestration, idiom or
    voice-leading strategy supports → `orch.orc.bad_request`;
  - no surviving candidate → `orch.orc.infeasible`, with the reasons.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The review MUST resolve every track's instrument and report range, polyphony and articulation violations by bar and track.
- **FR-002**: The review MUST report per-section role balance (foreground, harmony, bass and rhythm counts), the crowded foreground, the missing foreground, masking and doubling (informational), and a texture profile.
- **FR-003**: Candidates MUST come only from registered orchestration, idiom and voice-leading strategies suiting the track role. They MUST be dry-run on private copies and kept only with zero instrument violations, no masking, no foreground doubling (unless requested) and no new balance warnings in the section. They MUST be deterministic per seed and distinct; at most 8 are returned and at most 4 x candidates attempts are made.
- **FR-004**: A requested instrument MUST belong to the track's role family; its program MUST be set in the same transaction and its range used for every check.
- **FR-005**: Locked tracks and sections MUST be refused, and locked notes MUST survive (MG-202 lock invariant on every dry run).
- **FR-006**: Candidates MUST become MG-202 transaction proposals authored by `orchestrator`.
- **FR-007**: Provider use MUST follow the MG-203 policy.

### Key Entities

- **Instrument assignment**: track, instrument name, program, range, polyphony, articulations, how it was resolved.
- **Section balance**: section, layer counts, active tracks, texture (voices, register span).
- **Orchestration review**: assignments, sections, findings, summary, provenance.
- **Orchestration request / candidate**: track, section, instrument, doubling allowed, candidates, strategies; candidate id, strategy, seed, notes, register median, separation from the foreground, metrics, score, rationale, transaction.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of returned candidates in the tests have zero notes outside the instrument's range and no more simultaneous notes than its polyphony, by an independent recount.
- **SC-002**: 100% of returned candidates leave the section's foreground count unchanged and introduce no masking or crowding warning.
- **SC-003**: Every hand-built problem kind is reported in its bar; a balanced arrangement has no warnings.
- **SC-004**: 0 locked notes change in any dry run or approval; existing Debug, Release and core-only suites keep passing.

## Assumptions

- Instrument ranges, polyphony and articulations come from the project's existing instrument table (MG-030). They
  are general-practice playable estimates, not verified against any orchestration treatise.
- Layer grouping and masking follow orchestral grouping principles recorded in the register (S060, McAdams et al.)
  and auditory streaming (S002). The thresholds are original defaults.
- Only pitch, register, rhythm and program are coordinated. Audio timbre, mixing, panning and dynamics balance are
  non-goals; MG-212 covers dynamics.
