# Feature Specification: Engine rule report

**Feature Branch**: `feat/g-engines` (spec folder `specs/2128-mg-2128-generation-engines-system-present-part-3`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2128 (generation engines, system: present, part 3: engine rule report; source CAP-0509; nearest MG-079,
MG-620, MG-783, MG-621). AC-3: each engine lists its rules, labels each hard or soft, marks which it guarantees, and
reports the violation count and rate of every rule for each render. Test
`backlog.cap_0509b.ac01_rule_labels_and_violation_rates` [fail: rules listed without a hard or soft label, guaranteed
rules never measured, or only a total violation count given].

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Which key and which strong beats do the soft rules use? → A: The render input's key and the MG-621 strong beat (beat 1, beat 3 in 4/4, beat 4 in 6/x, onset exactly on the beat).
- Q: What does "checked" count for the overlap rule? → A: Notes; a note is a violation when it overlaps an earlier-starting note of the same pitch.
- Q: Is the rate rounded? → A: No; the report keeps the exact ratio, and any display rounds to three decimals.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What rules does this engine keep? (Priority: P1)

A musician or an AI agent picks a generation engine and wants to know which rules its output follows: which are hard
(must never be broken), which are soft (preferences the engine may break), and which the system guarantees for every
render.

**Why this priority**: the rule list with its labels is the first half of the criterion.

**Independent Test**: ask for the rules of every built-in engine; each rule has an id, a hard or soft label, a
guaranteed flag and a one-line description.

**Acceptance Scenarios**:

1. **Given** any built-in engine, **When** its rules are listed, **Then** each rule carries an id, a description, a
   level (hard or soft) and a guaranteed flag (yes or no).
2. **Given** a pitched engine with a register at least 11 semitones wide, **When** its rules are listed, **Then** the
   register rule is hard and guaranteed; with a narrower register it is hard and not guaranteed.
3. **Given** a drum or percussion engine, **When** its rules are listed, **Then** the pitch rules (scale, chord tones on
   strong beats) are not listed.

---

### User Story 2 - How often were the rules broken in this render? (Priority: P1)

After a render, the person wants the count and rate of violations of every rule, guaranteed rules included, not only a
total.

**Why this priority**: the second half of the criterion; a guaranteed rule that is never measured cannot be trusted.

**Independent Test**: render every built-in engine on the catalogue fixture and read its report: every listed rule has
its own checked count, violation count and rate; every guaranteed rule shows 0 violations; a planted render that breaks
known rules shows the exact counts.

**Acceptance Scenarios**:

1. **Given** a render, **When** its report is read, **Then** every rule of the engine appears with checked count,
   violation count and rate (violations divided by checked, 0 when nothing was checked).
2. **Given** every built-in engine rendered on the catalogue fixture, **When** the reports are read, **Then** every
   guaranteed rule has 0 violations and was checked at least once in each non-empty render.
3. **Given** a planted note list with 2 notes outside the scale out of 8 and 1 note outside the register, **When** it
   is measured, **Then** the scale rule reports 2 of 8 (rate 0.25) and the register rule 1 of 8.
4. **Given** a planted report that drops a label, omits a guaranteed rule's measurement or gives only a total, **When**
   the report is validated, **Then** the validation fails.

### Edge Cases

- An empty render (no notes): every rule reports checked 0, violations 0, rate 0.
- A render with no chords in the context: the strong-beat chord-tone rule checks nothing (rate 0).
- An engine that refuses the input: no render, so no report; the refusal is the registry's.
- A scale the theory library does not know: the scale rule checks nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every engine MUST list its rules: id, description, level (hard or soft) and guaranteed (yes or no). The
  rule set is:
  - `span` (hard, guaranteed): every note starts inside the rendered bars and ends by their end.
  - `positive_duration` (hard, guaranteed): every note lasts at least one tick.
  - `velocity_range` (hard, guaranteed): velocity 1..127.
  - `register` (hard): pitch inside the requested register; guaranteed for pitched engines when the register spans at
    least 11 semitones, otherwise not guaranteed; drum and percussion engines do not list it.
  - `scale` (soft, pitched engines only): the pitch class belongs to the scale of the render input's key.
  - `strong_beat_chord_tone` (soft, pitched engines only): a note starting on a strong beat (MG-621 definition) under a
    chord is a tone of that chord; only such notes are checked.
  - `no_unison_overlap` (soft): no two notes of the same pitch sound at once; a note overlapping an earlier-starting
    note of the same pitch is one violation.
- **FR-002**: For each render (an engine run on one input), the system MUST report, for every listed rule, the number
  of notes checked, the number of violations and the rate (violations / checked, 0 when nothing was checked).
- **FR-003**: Guaranteed rules MUST be measured like every other rule, never assumed.
- **FR-004**: A report validator MUST refuse a report with no rules (`rules.no_rules`), a rule without an id or level
  (`rules.unlabelled`), any rule (guaranteed ones included) without its own measurement (`rules.unmeasured`, which also
  catches a report that gives only a total), or a rate that differs from violations / checked (`rules.bad_rate`).
- **FR-005**: Engine outputs and catalogue fingerprints MUST stay unchanged (the report only reads notes).
- **FR-006**: Deterministic; part of the Qt-free core.

### Key Entities

- **Engine rule**: id, description, level (hard, soft), guaranteed.
- **Rule measurement**: rule, checked, violations, rate.
- **Render rule report**: engine id, the rules with their measurements.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of built-in engines list labelled rules (each with a level and a guaranteed flag).
- **SC-002**: Across every built-in engine rendered on the catalogue fixture, guaranteed rules show 0 violations, and
  each is checked at least once per non-empty render.
- **SC-003**: The planted note list gives the exact expected counts and rates per rule.
- **SC-004**: All three planted bad reports (missing label, unmeasured guaranteed rule, total only) are refused.

## Assumptions

- "Each render" is one engine run through the registry on one input (section, register, key, chords).
- The rule set is generic over all engines (derived from role and register); engine-specific rules are a later part.
- Surfaces (studio, CLI, MCP) for the report are a later part; this part is the core report.

## Dependencies

- MG-051 registry (`run` guarantees span, duration, velocity, register folding), MG-059 catalogue fixture, MG-621
  strong-beat definition.
