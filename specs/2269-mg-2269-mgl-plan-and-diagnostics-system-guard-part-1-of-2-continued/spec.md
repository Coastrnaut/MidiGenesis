# Feature Specification: plan against brief - progression and declarations before compile (MG-2269)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2269 (CAP-0627), two acceptance criteria. AC-1: compare only when the brief states a progression and
its key; roman numerals resolve in the brief's key and mode (VI in B minor is G major); per bar the root and triad quality
must match, inversions and extensions ignored; a difference is flagged with its bar, advisory only; briefs without a
progression report "not stated". AC-2: before compile, the plan's declared key, tempo and metre are compared with the
brief and each mismatch is reported (test `backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile`; fail:
the check runs after compile or compares only the tempo).

## Context

`midigenesis mgl validate PLAN --brief BRIEF` today compares only the genre (MG-1959). MG-1966 (specified, not yet
built) plans the key, tempo and metre comparison before compile, with the stable codes `mgl.sem.brief_key_mismatch`,
`mgl.sem.brief_tempo_mismatch`, `mgl.sem.brief_metre_mismatch` and the notes `mgl.sem.brief_no_key`, `..._no_tempo`,
`..._no_metre`. AC-2 of this id is that same check; this id gives it its acceptance test and proves it runs before
compile and compares all three values. AC-1 is new: the brief has no progression field today.

## Clarifications

### Session 2026-12-22

- Q: Where is the progression comparison shown? → A: In `midigenesis mgl validate PLAN --brief BRIEF` (text and
  `--json`), beside the genre and declaration checks; findings are advisory notes that never change the exit code.
- Q: Is the progression compared once or cycled over the song? → A: Once, from bar 1 for the progression's length
  (smallest testable reading); cycling is a later extension.
- Q: Which plan bars are compared when sections use different harmonies? → A: The chord the plan places at each song bar
  (sections in order, each section's harmony as the plan places it), first chord of the bar.
- Q: How are triad qualities grouped? → A: major (major, dominant 7, major 7, 6, add9 ...), minor (minor, m7, m6 ...),
  diminished (dim, half-diminished, dim7), augmented, suspended (sus2, sus4); power chords (5) match major or minor.
- Q: Does a progression finding count against the plan anywhere else (AI review, CHART, flags)? → A: No; it appears only
  in this validation output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan's chords are compared with the progression the brief asked for (Priority: P1)

A musician's brief says "B minor" and asks for the progression i VI III VII. The plan's first bars hold Bm, G, D, E. The
musician wants to hear, before any note is made, that bar 4 has E major where A major was asked for.

**Why this priority**: it is the new capability of this id.

**Independent Test**: `backlog.cap_0627.ac01_brief_progression_per_bar` (planted brief and plan, no compile, no provider).

**Acceptance Scenarios**:

1. **Given** a brief in B minor with progression i VI III VII and a plan whose bars 1-4 hold Bm, G, D, E, **When** it is
   validated against the brief, **Then** one advisory finding names bar 4, the asked chord (A major, from VII) and the
   plan's chord (E major); the exit code is the same as without the finding.
2. **Given** the plan's bar 2 holds G/B or Gmaj7 instead of G, **When** validated, **Then** bar 2 matches (inversions and
   extensions ignored).
3. **Given** a brief with no progression, **When** validated, **Then** the report says the progression is "not stated"
   and no bar is compared.
4. **Given** a brief with a progression but no key, **When** validated, **Then** the report says the key is "not stated"
   and no bar is compared.

### User Story 2 - Declared key, tempo and metre are checked before compile (Priority: P1)

**Independent Test**: `backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile`.

**Acceptance Scenarios**:

1. **Given** a brief stating D minor, 90 BPM and 3/4 and a plan declaring C major, 120 BPM and 4/4, **When** validated
   against the brief, **Then** three mismatches are reported, one per value.
2. **Given** a plan that would fail compile (an error only the compile stage finds) but declares a different key than the
   brief, **When** validated, **Then** the key mismatch is still reported (the check needs no compile).

### Edge Cases

- A plan with no HARMONY: the progression comparison reports "the plan states no chords" and compares nothing.
- A progression longer than the plan's bars: the bars beyond the song's end are reported as "not reached", once.
- A bar holding two chords: the bar's first chord is compared.
- A roman numeral the brief writes that does not parse: one finding names it; the other bars are still compared.
- Secondary dominants (V/V) and borrowed chords (bVII) resolve in the brief's key as the plan language resolves them.
- Comparisons stop after 32 findings per song, with one note saying how many more there were.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A brief MAY state an optional `progression`: 1 to 64 roman numerals, one per bar from bar 1. A brief without
  it reads, stores and hashes exactly as today.
- **FR-002**: When the brief states a progression and a key, each progression bar MUST be resolved in the brief's key and
  mode and compared with the plan's chord at the same bar on root pitch class and triad quality (major, minor,
  diminished, augmented, suspended); bass notes and added tones are ignored.
- **FR-003**: Each differing bar MUST give one advisory finding `mgl.sem.brief_progression_bar` (name "progression bar
  differs from the brief") naming the bar, the asked chord and the plan's chord. It never changes the exit code or the
  validity of the plan.
- **FR-004**: When the brief states no progression, or states one without a key, the report MUST say which is "not
  stated" (note `mgl.sem.brief_no_progression`) and compare nothing.
- **FR-005**: The comparison MUST use the plan's declarations and harmony only; no notes are generated.
- **FR-006**: The key, tempo and metre comparison MUST be the MG-1966 check (codes above), run before compile, comparing
  all three values; AC-2's test exercises it with a plan that fails only at compile.
- **FR-007**: No model prompt, stored project or stored brief changes; the progression is not sent to any model.

### Key Entities

- **Brief progression**: the ordered roman numerals the brief asks for, bar 1 onwards.
- **Progression finding**: bar, asked chord, plan chord.

## Success Criteria *(mandatory)*

- **SC-001**: On a planted set of 6 brief and plan pairs (match, one differing bar, inversion, extension, no progression,
  no key) every finding and "not stated" note is as expected and no other finding appears.
- **SC-002**: The declaration check reports 3 of 3 planted mismatches, including on a plan that fails compile.
- **SC-003**: Briefs without a progression give the same validation output and exit code as before this feature, except
  the one added note `mgl.sem.brief_no_progression` ("progression not stated").

## Assumptions

- The brief's key is the key MG-1966 reads from the brief (stated in its text). A progression without a stated key is
  not compared (FR-004).
- "Per bar" means song bars from bar 1, as the plan's harmony is placed on the song's bars; the progression is compared
  once, not cycled (smallest testable reading of AC-1).

## Notes

- Depends on MG-1966 FR-005 (same codes, same reader); files shared with MG-1966: src/mgl/semantic.cpp,
  src/cli/brief_options.cpp, src/cli/mgl_cli.cpp. If MG-1966 is not built first, this id builds that check under
  MG-1966's spec text.
- The brief format gains an optional field (FR-001): a changed public contract, additive only.
- Sending the progression to the AI planner would change prompts: needs research ruling, not planned here.
- No metric registry row and no CHART change. No GUI part.
- Size about 3 h; no split proposed.
