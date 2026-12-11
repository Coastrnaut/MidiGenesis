# Feature Specification: Symbolic checks (RP-221)

**Feature Directory**: `specs/rp-221-symbolic-checks`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-221 (P3; bound 2026-12-10 from `C:/GIT/MidiGenesis-tmp/alloc-research.md`, owner 18:05 EST
"Draft and bind tonight"). steer.md 844e3741f §8 "Research order after T6 ($0)" item 12 "symbolic checks";
`steer12-6-research-input.md` §5 item 13: "Renderer-independent checks: symbolic and event-level only; acoustic checks
stay product QA (OPP-21)". Acceptance: "Check list committed (sha) before the run; each check with a planted pass and a
planted fail".

## Context

Many score errors can be found from the notes alone, without rendering audio: bars whose notes do not fill the metre,
notes outside an instrument's declared range, notes held past the song's end, broken note-on/note-off pairs, notes out
of the declared key, leaps larger than a declared limit. The research record cites such rule-checkable errors as the
kind that deterministic checks catch and language models miss (assertion outline, C05 red team). This feature fixes a
list of such renderer-independent checks on the symbolic score and the exported event stream, each proven on one
planted pass and one planted fail before it is used on any song. Audio and acoustic checks (silence, clipping, onsets)
stay product QA (OPP-21, MG-1090) and are not in this list.

This feature fixes the check list now, outcome blind; the run is later.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which checks are in the list? → A: Twelve. Event level: S01 note-on/note-off pairing, S02 zero-length notes,
  S03 overlapping same pitch on one channel, S04 velocity 1-127, S05 events after the declared end, S06 drum pitches
  within the declared drum map, S07 tempo and meter events only at tick 0 or bar starts, S08 one channel per track
  (declared drum track excepted). Score level: S09 notes within a declared track range, S10 out-of-scale onsets on a
  track declared scale-only, S11 melodic leaps above a declared limit in a monophonic track, S12 a locked track
  unchanged across an edit.
- Q: Who names each check's executor, and when? → A: Research binds each check to a released command or metric from
  the released binaries' documented commands before the list is committed; unbound checks are `not_run (no
  executor)`. Research writes no checker code.
- Q: Which songs are checked after the fixtures? → A: Only a hashed list the lead names after T6, one table per build
  and lane; none otherwise.
- Q: How are planted fixtures given? → A: As exact event tables in the protocol (ticks at 480 per quarter, pitches,
  velocities, channels), written to files at run time as research MGL test songs or MIDI files; hashes recorded.
- Q: How do these relate to registered entries (E07 export round trip, E49 grammar fuzz)? → A: Overlaps are named per
  check; results here never replace or re-report a registered entry's result.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check list fixed before any run (Priority: P1)

**Why this priority**: the acceptance needs the list committed (sha) before the run, written blind.

**Independent Test**: The protocol lists each check with id, level (score or event stream), rule, the declared input
it uses (if any), executor slot, planted-pass and planted-fail fixture definitions and labels; it holds no run value.

**Acceptance Scenarios**:

1. **Given** the list, **Then** every check is symbolic or event-level; none needs audio.
2. **Given** each check, **Then** it has exactly one planted pass and one planted fail, each defined precisely enough to
   be written as a file without further choices.
3. **Given** the protocol file, **Then** it contains no number from any run.

### User Story 2 - Prove each check, then apply it to named songs (Priority: P2)

**Why this priority**: needs T6 and the released binaries.

**Independent Test**: each check's planted pass gives `pass` and planted fail gives `fail` before any song row; each
song row cites its input hash and the executor.

**Acceptance Scenarios**:

1. **Given** a check whose planted pass and fail both give the expected label, **Then** it is `valid` and may be applied
   to the named songs.
2. **Given** a check that mislabels either planted case, **Then** it is `invalid` and is not applied.
3. **Given** a check with no released executor, **Then** it is `not_run (no executor)`.

### Edge Cases

- A check needs a declared value the song does not declare (range, key, leap limit): `not_applicable (not declared)`.
- A song from a sealed or held-out set: never read.
- Songs from different builds or lanes: separate tables, never pooled.
- An executor's verdict depends on a threshold: only a threshold fixed in this list or already frozen elsewhere.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be in `docs/lab/research-review-audit/after-t6/rp-221-symbolic-checks.md`.
- **FR-002**: Every check MUST be symbolic (score) or event-level (exported MIDI events); no audio or acoustic check.
- **FR-003**: Every check MUST have one planted pass and one planted fail defined in the protocol, and MUST label both
  correctly before it is applied to any song.
- **FR-004**: The list MUST be committed by the research lead and its sha recorded before the first check runs; an edit
  after that is a new dated version.
- **FR-005**: Labels per row: `pass`, `fail (where)`, `not_applicable (not declared)`, `not_run (reason)`; per check:
  `valid`, `invalid`, `not_run (no executor)`.
- **FR-006**: Each check's executor MUST be a released command or metric, named in the list before the commit; a check
  with none is `not_run (no executor)`; research writes no checker code. Each binding states how the executor's
  output maps to `pass` / `fail` (for example "count = 0 is pass").
- **FR-007**: Claims are limited to "check X passed / failed on k of n named songs"; no quality claim, no pooling.
- **FR-009**: The list MUST be S01-S12 of the Clarifications, each naming any overlapping registered entry; a check
  added later is a new dated version.
- **FR-010**: Executor binding is the last edit before the research lead's commit; the commit therefore follows the
  release of the binaries and precedes every fixture or song row.
- **FR-008**: Outcome blind until the run; holdout pruned and never opened; 0 USD; no build, token or commit by this
  agent; asks go to `specs/rp-221-symbolic-checks/handoff.md`.

### Key Entities

- **Check**: id, level, rule, declared input, executor, pass fixture, fail fixture, status.
- **Fixture**: id, check, planted property, expected label, sha256 (at run).
- **Row**: check, input (fixture or song with build and lane), label, location.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of checks have one planted pass and one planted fail defined.
- **SC-002**: The list sha is recorded before the first row (0 rows before it).
- **SC-003**: 0 song rows for a check that is not `valid`.
- **SC-004**: 0 audio checks and 0 quality claims in the protocol and report.

## Assumptions

- The released binaries expose enough analysis (MGL check, score summary, metrics, export) to execute most checks.
- Planted fixtures are written as research MGL test songs or small event files at run time from the definitions here.
- Times EST. Exploratory, $0.
