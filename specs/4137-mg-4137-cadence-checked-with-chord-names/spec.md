# Feature Specification: A cadence goal is checked when the chords are given by name (MG-4137)

**Feature Branch**: `fix/check-faults`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-4137 (predecessor MG-2036; research 2026-12-22, page rp215-rp401-form-and-intent.md):
- AC-1: AUTHENTIC on Dm-F by name gives the same finding as by numeral, in validate and in effects [planted: numerals only].
- AC-2: a right cadence by name passes.
- AC-3: a chord name that can't be read in the key is named as unchecked, never as "as planned".
- AC-4: no committed plan changes its notes.

## Background

A harmony can carry a cadence goal (CADENCE AUTHENTIC, HALF, PLAGAL or DECEPTIVE). The plan check compares the goal
with the last two chords of the goal bar, but only when both chords are written as roman numerals; with chord names
(Dm, F) the goal is never compared, so `mgl validate` accepts AUTHENTIC on Dm-F in C major. `mgl effects` then reports the
cadence "as planned" because it only compares the chords it hears with the chords the plan wrote, not with the goal.
Fault confirmed by reading fb5dd0b012: the comparison is skipped for anything but two numerals, and the effects line
says "as planned" from the heard chords alone. Most real plans use chord names.

## Clarifications

### Session 2026-12-22

Autonomous run: recommended, reversible defaults.

- Q: How does effects show the finding for a wrong goal, given that effects compiles the plan first? → A: (lead ruling
  2026-12-22, replacing the first answer: "a wrong cadence in an existing plan becomes a named finding, never a plan
  that can't be opened") With chord names the finding is a warning with the same code and message, so the plan still
  opens and compiles; effects lists it and names the cadence `goal missed (<reason>)`. Numeral plans keep today's
  error.
- Q: Should validation warn about a goal it cannot check? → A: No; validation stays silent (no new code), and effects
  names the cadence as not checked with the reason.
- Q: What if one chord is a numeral and the other a name? → A: Each is read by its own kind in the key at the goal bar;
  the goal is checked when both are read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong cadence goal is caught when the chords have names (Priority: P1)

A person writes `KEY C_MAJOR` and `HARMONY { C | Am | Dm | F; CADENCE AUTHENTIC }`. `mgl validate` reports the same
finding (code and message) it gives for `I | vi | ii | IV; CADENCE AUTHENTIC`: the goal is authentic but Dm -> F is not a
cadence. With names it is a warning, so the plan still opens; `mgl effects` reports it and never "as planned".

**Why this priority**: the goal is the person's intent; accepting a plan that contradicts it hides a planning error.

**Independent Test**: validate and effects on the named and the numeral plan; compare the finding codes and wording.

**Acceptance Scenarios**:

1. **Given** the named plan above, **When** it is validated, **Then** it gets the cadence-mismatch warning naming the
   goal, the bar and "Dm -> F is not a cadence", and the plan still compiles.
2. **Given** the numeral plan, **When** it is validated, **Then** the finding has the same code and message form
   ("not a cadence"), with the chords as written, and stays an error as today.
3. **Given** the named plan, **When** effects is asked, **Then** it lists the same finding and names the cadence
   `goal missed (Dm -> F is not a cadence)`, never "as planned".

### User Story 2 - A right cadence by name passes (Priority: P1)

`HARMONY { C | Am | F | G; CADENCE HALF }`, `{ F | Dm | G | C; CADENCE AUTHENTIC }`, `{ C | F | C; CADENCE PLAGAL }` and
`{ C | G | Am; CADENCE DECEPTIVE }` in C major, and `{ Dm | Gm | A | Dm; CADENCE AUTHENTIC }` in D minor, all validate.

**Independent Test**: validate each plan; no cadence finding.

**Acceptance Scenarios**:

1. **Given** each plan above, **When** validated, **Then** there is no cadence finding.
2. **Given** a plan with a key change before the goal bar, **When** validated, **Then** the chords are read in the key in
   force at the goal bar.

### User Story 3 - A chord that can't be read in the key is named, not passed (Priority: P2)

`HARMONY { C | F | Bb | C; CADENCE AUTHENTIC }` in C major: Bb is not a degree of C major, so the goal cannot be compared.
Validate stays as today (no new refusal), and effects names the cadence as unchecked with the reason, never "as planned".

**Independent Test**: effects on that plan; the cadence line says the goal is not checked and names Bb and the key.

**Acceptance Scenarios**:

1. **Given** that plan, **When** effects is asked, **Then** the cadence line says the goal is not checked because Bb
   cannot be read in C major, and its structured output marks the goal as not checked.
2. **Given** a plan with no key, **When** effects is asked about a named cadence, **Then** it is named as not checked
   because there is no key.

### User Story 4 - Committed plans keep their notes (Priority: P1)

Every committed plan with a cadence goal that compiled before compiles to the same notes, and none gets a new refusal.

**Independent Test**: compile each committed plan with a cadence goal; the 19 plans that compiled before still compile to
the same notes with no cadence mismatch, and the 2 formatter fixtures of SC-004 are refused as before.

**Acceptance Scenarios**:

1. **Given** each committed plan with a cadence goal, **When** compiled, **Then** it gives the same exit code and
   the same notes as before (19 compile, the 2 formatter fixtures of SC-004 are refused as before; the change touches only
   checks and reports).

### Edge Cases

- Mixed spelling (a numeral then a name, or the reverse): each chord is read by its own kind; both read means checked.
- Slash chords and extensions (G7, G/B, Gsus4): the root decides the degree; the quality keeps a diminished leading-tone
  chord dominant as numerals do.
- A minor key: the raised leading tone (B in A minor, C# in D minor) reads as degree 7, the same as numerals realise V.
- A secondary dominant written as a name (D7 in C major) reads as degree 2, as written; it is not a cadence to I.
- A goal bar with fewer than two chords: nothing to compare, as today.
- A chord name that does not parse: reported by the existing chord rule, as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The cadence goal MUST be compared with the last two chords of the goal bar whether they are written as
  numerals or as chord names, reading names in the key in force at the goal bar.
- **FR-002**: A goal that does not match MUST give the existing cadence-mismatch finding, with the same code, the chords
  as written and the same wording for numerals and names. With numerals it stays an error; when a chord of the pair is
  a name it is a warning, so a plan that opens today still opens (lead ruling 2026-12-22).
- **FR-003**: Effects MUST report a cadence as "as planned" only when the goal was compared and matched and the heard
  chords are the planned ones.
- **FR-004**: When a chord of the goal cannot be read in the key (its root is not a degree of the key, or there is no
  key), effects MUST name the cadence as not checked with the chord and the key, in its text and structured output;
  validation adds no refusal for it.
- **FR-005**: The compiler's notes MUST NOT change; only the plan check and the effects report change.
- **FR-006**: Numeral plans MUST keep their findings and wording exactly.
- **FR-007**: Effects text for a goal not checked MUST read `: goal not checked (<reason>)` with the reason
  `<chord> cannot be read in <key>`, `there is no key` or `no chord before it in its section`; the structured output MUST
  carry `goal` (`met`, `missed` or `not_checked`) and `goal_reason` for every cadence.
- **FR-008**: A cadence whose arrival has no chord before it in its section MUST be named as goal not checked
  (`no chord before it in its section`), never "as planned"; this is a visible change from today, where such a cadence
  was "as planned" from the arrival alone.

### Key Entities

- **Cadence reading**: for a goal, either the cadence the two chords make (authentic, half, plagal, deceptive or none),
  or "not checked" with the chord and key that could not be read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The named and the numeral wrong-goal plans give the same finding code and message in validate and effects
  (4 of 4), and the named plan still compiles (1 of 1).
- **SC-002**: 5 of 5 right named cadences (four in C major, one in D minor) pass, and 1 of 1 plan with a key change is
  read in the new key.
- **SC-003**: 2 of 2 unreadable cases (borrowed chord, no key) are named as not checked; 0 say "as planned".
- **SC-004**: 19 of the 21 tracked plans with a cadence goal (listed in tests/fixtures/mgl/mg4137/base-hashes.tsv) still compile with no cadence
  mismatch and give the same notes as the compiler before this change. The other 2, the formatter fixtures
  tests/fixtures/mgl/format/extended.canonical.mgl and extended.loose.mgl (one plan in two layouts), are refused before
  and after this change, exit 5 and no MIDI: they exist to test the formatter's layout and carry a numeral half-cadence
  goal over iv -> V7/V (a half cadence ends on V, and V7/V is not V) and an unknown engine parameter (`swing` on
  `bass_walking`). That is the cadence check of numerals, unchanged by this feature, and not a fault.

## Assumptions

- Degree reading: a chord's root is placed on the key's scale; in a minor key the raised leading tone counts as
  degree 7, as numerals realise it. Anything else is unreadable.
- The 28 committed plans named by research are in the owner's song folders, which this work does not open; the
  repository's committed plans with a cadence goal stand in for them.
- No MGL grammar or schema change; no new diagnostic code; the instrument lookup the composer uses and other frozen
  items untouched. The
  registry row of `mgl.harm.cadence_mismatch` keeps severity error (its census seed uses numerals); the warning form for
  names is named in the hint and in this spec.
- This id replaces MG-152's old expectation that absolute chords carry a cadence goal "as intent (not checked)"
  (the cadence-goal case of the Qt harmony test, MG-152 plan "if both are roman numerals"): chord names are checked
  from MG-4137 on (lead 2026-12-22).
- The finding wording for names uses the names as written ("Dm -> F is not a cadence").
