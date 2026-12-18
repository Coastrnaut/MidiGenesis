# Feature Specification: Experiment target card schema (MG-3626)

**Feature Branch**: `speckit/f-scoring` (implemented on main in b960f0b50 and 83f84a51d)

**Created**: 2026-12-17

**Status**: Implemented (gated green in batch gate 20261217T051341Z, source 4e3baefae); specification written after the fact

**Input**: User description: "MG-3626 Experiment target card schema: per-song target card in the experiment request schema: question, named terms, protections, hidden guards and a sound check where relevant; reports show which terms moved (owner decision 113). Acceptance: requests without a card keep working under mg.experiment/1; reports list the moved terms; the 0.90 gate is unchanged."

## Context

Owner decision 113 asks every experiment on a song to state, before any comparison runs, what it is trying to move:
the question, one or two named metric terms with a direction and a minimum, the protections (lead track, frozen edit
fields, locked lanes), hidden guards the editor does not see, and whether a sound check is required. Research's
target-card schema (rules 1-12, reviewed at b960f0b50) defines the card. Later owner decisions make every card label
report-only: decision 128 (timing, length, register and lead re-pitch are allowed; timing-only gains count) and decision
136 (the hook guard never blocks). Velocities below the parent lane minimum are handled by MG-3627, not by the card.
The card is an optional key of the existing `mg.experiment/1` request; the runner and its result
(`mg.experiment.result/1`) live in the experiment review tooling used by `midigenesis experiment`. Predecessor: MG-3625.
The independent acceptance tool reads `card_outcome` from results; it is a reader only and is outside this feature.

## Clarifications

### Session 2026-12-17

Questions resolved autonomously with documented defaults that follow the built code (owner standing rule: no blocking questions).

- Q: Does an open guard (not yet measurable) clear `better`? → A: No. Only a failed blocking guard clears `better`; open guards are reported as `guard_open:<id>`.
- Q: Does a card that fails the parent checks (unknown term, clamp, unreachable minimum, undeclared industrial key) refuse single rows or the whole run's recommendation? → A: The whole recommendation: `card_refused` is recorded once and the shortlist is emptied; rows are still scored and reported.
- Q: Is the CHART floor `chart_minimum_points` compared with rounded points? → A: No; with the unrounded CHART delta times 100 (`>=` the floor).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Requests without a card keep working (Priority: P1)

An experimenter runs an `mg.experiment/1` plan with no card. It is accepted and decided as before; no card fields
appear and nothing about eligibility, the shortlist or the 0.90 gate changes.

**Why this priority**: Ledger acceptance.

**Independent Test**: Validating a plan without a card returns nothing and raises nothing; a plan with `guards` but no card is refused.

**Acceptance Scenarios**:

1. **Given** a plan without `card`, **When** validated, **Then** it is accepted unchanged.
2. **Given** a plan with `guards` but no `card`, **When** validated, **Then** it is refused "guards need a card".

---

### User Story 2 - Fix the target before comparing (Priority: P1)

An experimenter adds a card (`mg.card/1`) with the question, writer, unit, one or two terms from the profile's menu,
optional terms allowed to fall, an optional minimum CHART gain in points, protections and the sound decision. The card
is validated before anything runs; a malformed card names the offending field. The card is pinned by a digest of its
canonical form, which changes with any character.

**Why this priority**: Decision 113: the question is fixed before comparisons so gains cannot be chosen after the fact.

**Independent Test**: Each malformed card variant is refused with a message naming the field; a valid card returns
its digest.

**Acceptance Scenarios**:

1. **Given** a card naming a report-only term (velocity range, syncopation, meter coherence, chromaticism, microtiming), **When** validated, **Then** it is refused "reported only".
2. **Given** three terms, a minimum of 0, an extra key, a plan question different from the card question, a lead
   different from the reference lead, a sound check not required without a reason, a required sound check without the
   plan objective and title, or a profile without a menu, **When** validated, **Then** each is refused naming the field.
3. **Given** a card with unit `linked_group` and no declared groups, **When** validated, **Then** it is refused.
4. **Given** the parent's scores, **When** the run starts, **Then** each named term must be a known term of the parent,
   not at its clamp (0 or 1 in its direction) and able to move by its minimum; otherwise the card is refused for the
   run and no choice is shortlisted.

---

### User Story 3 - Protections refuse forbidden edits before scoring (Priority: P1)

A choice that changes a field the card freezes (pitch, start, release, velocity), or touches a locked lane, is refused
before scoring and recorded as invalid with the reason.

**Why this priority**: Protections only mean something if breaches never reach the scorer.

**Independent Test**: A bundle changing `start` under a card that freezes `start` is refused; under the industrial
profile, a METAL lane edit and an attack-time change on a non-lead (riff) lane are refused, a lead-lane start change is allowed.

**Acceptance Scenarios**:

1. **Given** a card freezing start, release and velocity, **When** a choice changes pitch and start, **Then** it is invalid "changes card-frozen fields: start".
2. **Given** the industrial profile, **When** a choice edits lane METAL, **Then** it is invalid "locked_lanes: METAL".
3. **Given** the industrial profile, **When** a choice changes start on riff lane GTR, **Then** it is invalid "riff lane GTR keeps its attack times (start frozen)".

---

### User Story 4 - Reports show which terms moved (Priority: P1)

Each scored row carries the CHART term values, the points each term moved, the edit fields the choice actually changed,
and a `card_outcome`: per named term the delta against its minimum and whether it was met, labels, guards, the sound
status, the velocity points and a `better` verdict. Labels are report-only.

**Why this priority**: Ledger acceptance: reports list the moved terms.

**Independent Test**: A velocity-only change is labelled `velocity_only`, `card_missed` and `gain_off_card` with its
velocity points; a pitch change moving motif recurrence by +0.0113 against a 0.01 minimum is `card_met` and `better`;
role separation +0.0278 against 0.03 is `card_missed`.

**Acceptance Scenarios**:

1. **Given** a row whose only changed field is velocity, **When** the outcome is built, **Then** labels include `velocity_only`.
2. **Given** only start, only release, or both changed, **When** built, **Then** labels include `timing_only`, `length_only` or `timing_and_length`.
3. **Given** a named term missing in the child, **When** built, **Then** the term row has delta null and label `term_missing:<metric>`.
4. **Given** a required sound check and a met card, **When** built, **Then** `better` is `pending_sound`.
5. **Given** any labels, **When** the run decides, **Then** `eligible`, the strict shortlist and the 0.90 gate are as without the card.

---

### User Story 5 - Guards, hidden from the editor (Priority: P2)

A plan may bind hidden guards (`guards`: profile and sha256). The editor's view of the plan omits them. Built-in
guards are reported per row: G1 hook identity (report-only; open without a hookguard verdict, pass or fail with one),
G2 motif recurrence not lower when it is not named (blocking `better`), G3 pitch entropy and range usage not lower when
motif recurrence is named (blocking; `not_measured` when the parent lacks the metric). Under the industrial profile:
I1 declared key on both sides (blocking), I4 riff onsets (open, report-only), I5 and I6 (open until defined; blocking once they can
fail), I7 tuning (open until tuning is parsed), I9 section map (report-only), and an optional MIDI gate receipt (I8).

**Why this priority**: Guards protect qualities the named terms do not measure, without letting the editor tune to them.

**Independent Test**: The editor view has no `guards`; a range usage drop under a motif card fails G3 and clears
`better`; a hook fail stays report-only and `better` stays true.

**Acceptance Scenarios**:

1. **Given** a plan with guards, **When** the editor view is made, **Then** it contains no guard binding.
2. **Given** a motif card and a child with lower range usage, **When** built, **Then** `guard_failed:G3` and `better` false.
3. **Given** a hookguard verdict fail, **When** built, **Then** G1 is fail, non-blocking, and `better` stays true.
4. **Given** industrial section maps that differ, **When** built, **Then** `guard_failed:I9` is reported, non-blocking.

### Edge Cases

- `scale_alignment` on the industrial profile requires a declared parent key (I1), refused otherwise ("I1: ...").
- A pitch change cannot tell an octave move from the edit data; `register` is "not determinable from the edit data" unless the caller says.
- Mixed velocity and other edits that move the velocity or accent terms get `level_changed`.
- Funk has no locked lanes by default; industrial locks METAL and IMPACT by default.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `card` and `guards` MUST be optional keys of `mg.experiment/1`; a plan without a card MUST behave exactly as before, and `guards` without `card` MUST be refused.
- **FR-002**: A card MUST have keys schema (`mg.card/1`), question (1-512 characters, equal to the plan question when given), writer (claude|codex|tool|hand), unit (single|linked_group, the latter only with declared groups), terms, protections, sound, and optionally allowed_to_fall and chart_minimum_points; no other keys.
- **FR-003**: terms MUST be one or two distinct entries {metric, direction up|down, minimum > 0}, each from the profile's menu (funk: motif_recurrence, stepwise_ratio, scale_alignment, role_separation; industrial: those plus section_contrast); a profile without a menu MUST refuse any card.
- **FR-004**: allowed_to_fall MUST list 0-2 terms not named; chart_minimum_points MUST be above 0 when given. allowed_to_fall is recorded for readers and is not acted on by this feature.
- **FR-005**: protections MUST hold lead {track, optional hook_locks} matching the reference lead, frozen_fields ⊆ {pitch, start, release, velocity}, optional locked_lanes, keep_doublings, kick_bass, locks and stops ("plan" only). Only lead, frozen_fields, locked_lanes and stops are acted on by this feature; hook_locks, keep_doublings, kick_bass and locks are validated as keys and recorded for readers.
- **FR-006**: sound MUST state required (boolean); required needs the plan's objective and title; not required needs a non-empty reason.
- **FR-007**: guards MUST be exactly {profile, sha256} and MUST be omitted from the editor's view of the plan.
- **FR-008**: Before scoring, each named term MUST be known in the parent (present among its CHART term values), not at its clamp (room = 1 - value for direction up, value for direction down; room > 0) and reachable (minimum <= room); industrial `scale_alignment` MUST also need a declared key. A failure MUST be recorded as `card_refused` and MUST empty the shortlist.
- **FR-009**: Before scoring, a choice changing a frozen field or a locked lane (industrial default METAL, IMPACT), or changing attack times off the lead lane under industrial, MUST be invalid with the reason.
- **FR-010**: Each scored row MUST carry `term_values`, `points` (CHART points per term), `edit_fields` and, with a card, `card_outcome` {card_sha256, guards_profile, guards_hidden, terms [metric, delta, minimum, met], edit_fields, labels, guards, sound, velocity_points, chart_points (points moved per term against the parent), better, register; industrial also midi_gate}.
- **FR-011**: Labels MUST be report-only and MUST be added as follows: `velocity_only` when velocity is the only changed field;
  `level_changed` when velocity changed with other fields and the velocity range or accent alignment term moved;
  `timing_only`, `length_only`, `timing_and_length` when the changed fields are exactly {start}, {release}, {start, release};
  `register` when the caller states an octave move; `card_met` when every named term met its minimum, else `card_missed`;
  `gain_off_card` when the card is missed and the CHART delta is above 0; `term_missing:<m>` when a named term is
  missing on either side; `guard_failed:<id>` and `guard_open:<id>` for each failed or open guard.
- **FR-012**: `better` MUST be true only when every named term met its minimum, the optional CHART floor is met (100 x unrounded CHART delta >= chart_minimum_points) and no blocking guard failed (open guards do not count as failed); with a required sound check it MUST be `pending_sound` instead of true.
- **FR-013**: The card MUST NOT change `eligible`, the strict shortlist (except the FR-008 refusal) or the 0.90 gate.
- **FR-014**: The result MUST record `card_sha256`, the digest of the card's canonical JSON.

### Key Entities

- **Target card** (`mg.card/1`): question, writer, unit, terms, allowed_to_fall, chart_minimum_points, protections, sound.
- **Guard binding**: profile, sha256 (hidden from the editor).
- **Card outcome**: per-row record described in FR-010.
- **Guard result**: id, status (pass|fail|open|not_measured), blocking, optional metric and why.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of plans without a card are accepted unchanged.
- **SC-002**: Every malformed-card variant in the test is refused with a message naming the field.
- **SC-003**: The research acceptance examples give the stated labels: velocity-only (0.969 velocity points, card_missed, gain_off_card), motif +0.0113 vs 0.01 met, role +0.0278 vs 0.03 missed.
- **SC-004**: In every tested outcome, `eligible` and the 0.90 gate are untouched by labels.
- **SC-005**: `core.experiment_card` passes in the Release suite and the product gate.

## Assumptions

- Research's target-card schema rules 1-12 and the industrial proposal section 4 are the source of the menus and guards; they live under docs/lab and are cited, not copied.
- Hidden guard profiles are bound by hash; their content is outside this feature.
- Sound checks themselves (audio evidence) are separate features; the card only records whether one is required.
