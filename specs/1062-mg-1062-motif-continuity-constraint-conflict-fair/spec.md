# Feature Specification: Motif continuity, constraint conflict and fair two-arm comparison

**Feature Branch**: `round8/mg-1062-1093-faults` (group G14 item; spec folder
`specs/1062-mg-1062-motif-continuity-constraint-conflict-fair`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1062 (Round 8, handle F15-b, group G14, wave 3). Plan entry "MG-1062 — F15-b" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F15-AC03, AC05, AC06 (master plan section 6).
Dependencies MG-1043 (kit operation registry) and MG-1061 (read-only region context and the context arm). Scope: motif
continuity, constraint conflict and a fair two-arm comparison registered as kit operations; files: the selective
regeneration context arm, `variant_jobs.cpp` native generator context mode, two kit operation rows. Offline only.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which chord counts as the "locked adjacent harmony" a register can conflict with? → A: The chord sounding at the
  onset of the last fresh note when that note starts in the region's final beat (MG-1061's final-beat chord); chords are
  never edited by regeneration, so they act as locked for this check.
- Q: What fixture song do the kit arms regenerate? → A: A song built in code from the brief seed: 4 bars in C major at
  480 ticks per beat, chords C-F-G-C one per bar, a lead track with a 4-note hook in bar 1 (pitches and rhythm chosen
  from the brief seed), bars 2-3 the region, bar 4 a fixed cadence note; no copied music.
- Q: Which parameters may the two arms differ in? → A: Only `motif` and `register_low`/`register_high`, which only the
  context arm accepts (the basic arm refuses them with `evidence.kit.param`); region, track, strategy and seed come
  from the same definition fields for both.
- Q: How is the A/B order of the listening pair chosen? → A: From the plan's brief seed: even puts the basic arm in A;
  the key file (`pair-key.json`) is written beside, never inside, the pair folder.
- Q: Does a refused regeneration through the variant service count as failed or refused? → A: It stays the service's
  existing outcome for a generator error (failed, with the code), so nothing new is added to the job records.

### Session 2026-12-23

- Q: What values can the report fields take, which are the four hook shapes, and what happens when a chord tone is in reach at the final beat? → A: (reader acac, regen.md CHK005/CHK006, requirements.md #6) FR-007 lists the value sets; the four shapes are listed in FR-009 with shape = brief seed mod 4; FR-005 moves the last fresh note to the nearest chord tone in reach (ties downward). Counting that move in the report is out of scope for this id (lead, 2026-12-23: the kit's report shape stays; a count would be a new id).

## User Scenarios & Testing *(mandatory)*

The users are a songwriter who regenerates a region of a song next to a hook they want kept and echoed, and the
researcher who compares the plain regeneration (basic arm) with the context-aware one (context arm) fairly.

### User Story 1 - The regenerated region echoes the hook before it (Priority: P1)

A song has a fixed hook in the bar before the selected region. The person asks for a context-aware regeneration with
the motif option. The new notes at the start of the region repeat the hook's rhythm (onsets and lengths relative to the
bar) and its interval shape (pitch steps), starting from the generator's own first pitch, so the region is a variation,
not a copy; everything outside the region and every locked note stays unchanged (R8F15-AC03).

**Why this priority**: continuity with the material the person kept is the point of a context-aware regeneration.

**Independent Test**: a fixture song with a 4-note hook in bar 1 and an unlocked lead in bars 2-3; regenerate bars 2-3
with motif on; an independent check written from this spec (not the regeneration code) compares notes only.

**Acceptance Scenarios**:

1. **Given** the hook and motif on, **When** the region is regenerated, **Then** the independent check finds the hook's
   onset offsets, lengths and pitch steps on the first 4 in-region notes, and at least one in-region pitch differs from
   the base song's in-region notes.
2. **Given** a result whose report claims the motif was placed but whose notes were altered afterwards, **When** the
   independent check runs, **Then** it reports no match (the claim alone never counts).
3. **Given** no own notes in the bar before the region (song start or empty bar), **When** motif is requested, **Then**
   the regeneration proceeds without the motif and reports the motif as unavailable with the reason; no hook is invented.

---

### User Story 2 - A conflicting constraint is refused, never relaxed (Priority: P1)

The person also asks for a hard register (lowest and highest pitch). When the motif cannot fit the register in any
octave, or the locked chord sounding at the end of the region has no chord tone within reach inside the register, the
regeneration is refused with a typed error naming the conflict; the song, its locks and its hash are unchanged. When the
motif fits after moving the whole motif by octaves, that is the limited feasible alternative and it is reported
(R8F15-AC05).

**Why this priority**: a silent change of a requested constraint misleads the person.

**Independent Test**: the fixture with a locked final chord; a register too narrow for the motif; a register containing
no tone of the locked chord near the last note; a register that fits only one octave up.

**Acceptance Scenarios**:

1. **Given** a register of 3 semitones and a hook spanning 7, **When** regenerating with motif, **Then** the result is
   the error `regen.context_conflict` naming the motif and the register, and the song's event hash is unchanged.
2. **Given** a register holding no tone of the locked final chord within 6 semitones of the last region note, **When**
   regenerating with context, **Then** the error `regen.context_conflict` names the chord and the register, and locks
   are unchanged.
3. **Given** a register that holds the motif only one octave above the generator's first pitch, **When** regenerating,
   **Then** the motif is placed an octave up, intervals kept, and the report gives the octave shift.
4. **Given** motif or register without the context option, **When** regenerating, **Then** the request is refused with
   `regen.context_required` (the basic arm never takes context-only options).

---

### User Story 3 - Basic and context arms compared on equal terms (Priority: P2)

The researcher registers the two arms as kit operations that differ only in the context option: same brief, seed,
region, track, instrument and limits. A paired development run over the dev briefs records every attempt, failures
included, against checks named in the definition before the run; an anonymous listening pair (two files named A and B,
with the key kept outside the pair folder) is produced for the owner's listening. No seed is selected after the fact
and no preference is claimed (R8F15-AC06).

**Why this priority**: the comparison is only evidence when both arms ran on identical inputs and nothing was dropped.

**Independent Test**: plan and run a two-arm definition over three dev briefs with one seed; then the same with a
planted conflicting register on the context arm.

**Acceptance Scenarios**:

1. **Given** the two-arm definition, **When** it is planned and run, **Then** each brief has one basic and one context
   attempt with the same brief seed, all recorded, and the run result lists both operation versions.
2. **Given** a planted conflicting register on the context arm, **When** the run completes, **Then** the context
   attempts are recorded failed with `regen.context_conflict`, the basic attempts stay ok, and the run status is
   completed with failures (nothing omitted).
3. **Given** a completed pair, **When** the listening pair is made, **Then** the pair folder holds `A.mid` and `B.mid`
   whose names and bytes carry no arm id, and the key (which file is which arm, from the brief seed) lies outside it.

### User Story 4 - The variant service offers the context arm offline (Priority: P3)

The offline variant generator gains a context mode with the same options, so variants of a task can be made with the
context arm through the existing variant jobs; the default stays the basic arm, byte-identical.

**Independent Test**: the native generator with default options gives the same patch as before; with the context mode
and motif on, the patch's in-region notes match the hook relation.

### Edge Cases

- Fewer fresh notes than hook notes: the motif is placed on as many notes as exist; the report counts them.
- A hook note that would collide with a locked or retained note keeps the existing protection (left out and counted).
- Drum tracks: no motif pitch shape (rhythm only) and no chord target, as in MG-1061.
- A register outside 0..127 or with low above high is refused with `regen.bad_register`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The selective regeneration request MUST accept a motif option and an optional hard register; both
  require the context option (`regen.context_required` otherwise) and a register must satisfy 0 <= low <= high <= 127
  (`regen.bad_register`). With neither set, results are byte-identical to MG-1061.
- **FR-002**: The hook MUST be the track's own notes with an onset in the bar before the region (MG-1061's before
  window), in onset order; fewer than 2 notes means motif unavailable (reason `no_hook`, or MG-1061's side reason); when the generator gives no fresh note the reason is `no_fresh_notes`.
- **FR-003**: With motif on, the first k = min(hook size, fresh notes) fresh notes in onset order MUST take onset =
  region start + (hook onset - window start), length = hook length (clipped to the region), pitch = anchor + (hook pitch
  - first hook pitch), where the anchor is the first fresh note's pitch; later fresh notes starting before the end of
  the placed motif are left out (counted).
- **FR-004**: With a hard register, the whole motif MAY move by whole octaves (the smallest shift, ties upward) so all
  placed pitches fit; if no shift fits, the request MUST fail with `regen.context_conflict` naming the motif span and
  the register. Other fresh notes outside the register move by octaves into it, or are left out (counted) when the
  register holds no such pitch class.
- **FR-005**: With a hard register, when the last fresh note lies in the region's final beat and its pitch is not a tone of the
  chord sounding at its onset (the locked adjacent harmony, see Clarifications), and no chord tone within 6 semitones lies inside the register, the
  request MUST fail with `regen.context_conflict` naming the chord and the register. When such a chord tone exists, the last
  fresh note moves to the nearest one inside the register (ties downward); the report counts this move (final-beat
  retargets, lead 2026-12-24: FR-006 allows no relaxation without a report).
- **FR-006**: Every refusal MUST leave the song unchanged (the event hash before equals after) and never rewrite or
  unlock a lock; no constraint is relaxed without a report.
- **FR-007**: The report MUST give motif placed count, motif unavailable reason, octave shift, register folds and
  register leave-outs and final-beat retargets. The motif unavailable reason is one of no_hook, no_fresh_notes, song_start, empty_window or empty
  (motif placed); the octave shift is a multiple of 12 semitones.
- **FR-008**: The offline variant generator MUST offer a context mode with the same options; its default is the basic
  arm unchanged.
- **FR-009**: The kit MUST register two operations, `regen_basic/1` and `regen_context/1`, that build the same fixture
  song from the brief, regenerate the same region and track with the attempt seed and differ only in the context
  option (and the context-only parameters); their output is the result song as MIDI; a refusal is a failed attempt
  carrying the error code.
  The fixture's hook (bar 1, 480 ticks per beat) is one of four shapes, shape = brief seed mod 4, each as (onset, length,
  pitch): 0 (0,480,60) (480,240,64) (720,240,67) (960,960,72); 1 (0,240,67) (240,240,65) (480,480,64) (960,960,60);
  2 (0,720,64) (720,240,62) (960,480,60) (1440,480,67); 3 (0,480,72) (480,480,71) (960,480,67) (1440,480,64).
- **FR-010**: A dev test MUST plan and run the two-arm definition (three dev briefs, one seed), check pairing and
  recording of all outcomes, run the planted-conflict variant, and build the anonymous listening pair with its key
  outside the pair folder.
- **FR-011**: The kit's old-runner parity approvals MUST list the two new operation versions as approved differences
  (as MG-1046 did for its row).
- **FR-012**: All new code MUST be Qt-free and offline; no provider is called; human listening is not performed or
  claimed.

### Key Entities

- **Hook**: ordered own notes of the before window; onset offsets, lengths, pitch steps.
- **Motif placement**: k, anchor pitch, octave shift.
- **Hard register**: low and high pitch.
- **Arm**: basic or context operation with identical inputs except the context options.
- **Listening pair**: A/B files plus an outside key.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture, 4 of 4 placed notes match the hook's onset offsets, lengths and pitch steps by the
  independent check, and at least 1 in-region pitch differs from the base.
- **SC-002**: 2 of 2 planted conflicts are refused with `regen.context_conflict` and an unchanged event hash; 1 of 1
  feasible case is placed with an octave shift reported.
- **SC-003**: The paired run records 6 of 6 attempts (3 briefs x 2 arms) with equal brief seeds per pair; the planted
  conflict run records 3 failed context attempts and 3 ok basic attempts.
- **SC-004**: With options off, the basic arm's event hash equals MG-1061's on the existing context fixtures (0 changes).

## Assumptions

- The fixture song is built in code from the brief seed (no copied music).
- "Locked adjacent harmony" is the chord sounding at the region's final beat; chords are never changed by regeneration.
- The listening itself is owner-only (WIN); this feature produces the pair and claims no preference.
