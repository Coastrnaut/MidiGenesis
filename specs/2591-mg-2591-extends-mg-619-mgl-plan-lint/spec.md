# Feature Specification: Realised register collisions per section and lint purity (extends MG-619)

**Feature Branch**: `feat/g-mgl-lint` (spec dir `specs/2591-mg-2591-extends-mg-619-mgl-plan-lint`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-2591 (extends MG-619 MGL plan lint). Realised register collisions reported per section: the
register planner (`midigenesis mgl registers`, MCP `mgl.registers`) compiles the plan and today reports
arrangement.register_collisions per song and per track pair only; add a per-section breakdown of realised colliding notes
(section, pitched notes starting there, colliding notes, rate, colliding track pairs) for the current plan and the suggested
layout, whose sums equal the song totals; the CHART-read metric arrangement.register_collisions is unchanged (decision 325).
AC-2 (lint report fed into the repair turn) is already specified and tested in MG-625 and is cited, not duplicated. AC-4: a
lint purity check demonstrating function behaviour."

## Context and evidence

- Ledger acceptance (narrowed by the lead on 2026-12-20, decision 322): AC-1 realised register collisions are reported per
  section (residual after MG-619); AC-2 the lint report reaches the repair turn; AC-4 a lint purity check demonstrates the
  function's behaviour (universal caller ordering is separate). The guide-example part moved to MG-3792 and the engine
  preconditions and planner prompts moved to MG-3793.
- MG-619 lints the written plan only: its band rule (`lint.band.sustained_overlap`) compares REGISTER declarations and never
  compiles. MG-638's register planner compiles the plan and measures realised collisions, but reports them per song (rate)
  and per track pair (with the sections where both parts sound), not how many colliding notes each section holds.
- AC-2 evidence already on main: MG-625 FR-005 (`specs/625-mg-625-prompt-kit-in-the-product/spec.md`) and the mocked run in
  `tests/core_standalone/prompt_kit_plan_check.cpp` (test `core.prompt_kit_plan`), which asserts the repair turn holds
  "Lint report (MG-619): 1 error, 0 warnings" and the finding line. This feature cites that test and adds nothing for AC-2.

## Clarifications

### Session 2026-12-20

Resolved autonomously (owner rule: routine reversible decisions use documented defaults).

- Q: Which section does a colliding note belong to? → A: The section in which the note starts (its onset tick lies in
  the section's half-open bar span). A note that collides with a note of another section still counts once, in its own
  section. Notes that start outside every section are counted in an `outside sections` total, which is reported only when
  it is not zero.
- Q: What is a collision? → A: Exactly the definition of the song total arrangement.register_collisions as the register
  planner recomputes it: a note of a pitched track collides when it overlaps in time a note of another pitched track within
  2 semitones; each note counts at most once. The per-section counts are a partition of that same set, so they add up to
  the song's colliding notes.
- Q: Which composition is broken down? → A: The first seed's compiled song of the current plan ("before") and of the chosen
  layout ("after"; the same as before when nothing changed), like the track-pair overlap flags.
- Q: Does any metric or score change? → A: No. arrangement.register_collisions, the planner's choice of layout, the rates and
  the existing output fields are unchanged; the breakdown is added beside them (decision 325: no CHART-read metric change).
- Q: What does "lint purity" cover? → A: For every lint fixture and corpus plan used in the test: the plan's canonical text
  is byte-identical before and after linting; linting the same plan twice gives equal reports; linting a list of plans in
  forward and reverse order gives the same report per plan; the check runs in the Qt-free core build with no file or
  network access during linting. Whether every caller lints before compiling ("universal caller ordering") is out of scope.
- Q: Which sections get a text line, and is the "after" breakdown always printed? → A: Every section of the before
  composition gets one `section` line (also with 0 notes), in song order; the after lines are printed only when the
  planner changed the layout (otherwise after equals before and the JSON repeats it). Each line lists at most the 3 pairs
  with the most colliding notes; the JSON lists every pair (bounded by 64 per section).
- Q: How does the strict MCP output schema of `mgl.registers` change? → A: It gains the optional properties
  `sectionsBefore`, `sectionsAfter`, `outsideSectionsBefore` and `outsideSectionsAfter` (not added to `required`, so an
  error result keeps its shape); every existing property is unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See where register collisions happen (Priority: P1)

A person or an agent runs the register planner on a plan and, besides the song's collision rate and the colliding track
pairs, sees one line per section with the number of pitched notes that start there, how many of them collide, the rate and
the track pairs involved, for the plan as written and for the suggested layout.

**Why this priority**: a song total hides whether the chorus or the bridge is crowded; the section is the unit an author
edits (`IN CHORUS { MUTE }`, a section register).

**Independent Test**: run the planner on the crowded fixture; the per-section colliding notes add up to the song's
colliding notes, and a section where only one pitched part plays reports zero.

**Acceptance Scenarios**:

1. **Given** the crowded register-planner fixture, **When** `midigenesis mgl registers` runs with `--seeds 1`, **Then** the
   text output holds one `section` line per section with notes, colliding notes, rate and the colliding pairs, before the
   summary line.
2. **Given** the same plan, **When** the JSON form is printed (CLI `--json` or MCP `mgl.registers`), **Then** it carries
   `sectionsBefore` and `sectionsAfter` arrays whose colliding-note sums equal the song's colliding notes of that
   composition.
3. **Given** a plan whose second section has only one pitched part, **When** planned, **Then** that section reports 0
   colliding notes while the first reports its collisions.
4. **Given** any plan, **When** planned before and after this feature, **Then** the rates, the chosen layout, the proposed
   text and every pre-existing JSON field are identical.

---

### User Story 2 - Lint is a pure function (Priority: P2)

A developer or reviewer relies on the plan lint being a pure function of the plan, so it can be called from any caller, in
any order, without side effects.

**Independent Test**: core-only check over the lint fixtures.

**Acceptance Scenarios**:

1. **Given** each lint fixture, **When** linted, **Then** the plan's canonical text is byte-identical before and after.
2. **Given** the same plan, **When** linted twice, **Then** the two reports are equal (findings, rules run, rules skipped).
3. **Given** a list of plans, **When** linted in forward order and in reverse order, **Then** each plan's report is the same.
4. **Given** the Qt-free core build, **When** the check runs, **Then** it passes.

---

### User Story 3 - Lint report in the repair turn (Priority: P3, cited)

Already delivered by MG-625: a model's rejected plan gets a repair turn that carries the lint report. Evidence:
`core.prompt_kit_plan` (mocked run, lint report and finding line asserted). No new work.

### Edge Cases

- A plan with no pitched parts: no section lines; the existing "no pitched parts" note stays.
- A section without pitched notes: reported with 0 notes and 0 colliding notes (rate 0).
- A plan that fails to compile: no breakdown (the existing error code path is unchanged).
- Notes starting outside every section (should not happen for compiled MGL songs): counted in `outsideSections`.
- Many sections: one entry per section (MGL bounds the number of sections already).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The register planner MUST report, for the first seed's composition of the current plan and of the chosen
  layout, one entry per section in song order with: section label, pitched notes starting in the section, colliding notes
  among them, rate (colliding / pitched notes, 0 when none), and the colliding track pairs (both track names, colliding
  notes of the pair in that section), pairs ordered by colliding notes descending, then names.
- **FR-002**: A note collides under exactly the definition of the song total (overlap in time with a note of another pitched
  track within 2 semitones, each note at most once), so the per-section colliding notes plus `outsideSections` equal the
  song's colliding notes of that composition.
- **FR-003**: The text output of `midigenesis mgl registers` MUST print one `section` line per section of the current
  plan (and, when the layout changed, one `section after` line per section of the chosen layout) ahead of the summary line,
  each with notes, colliding notes, rate and at most 3 colliding pairs; the JSON output (CLI and MCP `mgl.registers`) MUST carry
  `sectionsBefore`, `sectionsAfter`, `outsideSectionsBefore` and `outsideSectionsAfter` (the MCP output schema lists them
  as optional properties; pairs bounded at 64 per section).
- **FR-004**: The rates, chosen layout, proposed text, track report, overlap flags and every pre-existing JSON field MUST be
  unchanged; arrangement.register_collisions and every metric are unchanged.
- **FR-005**: The breakdown MUST be computed in the Qt-free core with no file or network access, deterministically from the compositions the planner already compiled (no extra compile); nothing is stored, sent or applied.
- **FR-006**: A lint purity check MUST demonstrate, on the MG-619 lint fixtures: canonical text unchanged by lint, equal
  reports when linted twice, and equal reports per plan in forward and reverse call order; it runs in the Qt-free core.
- **FR-007**: AC-2 is met by the existing MG-625 test `core.prompt_kit_plan`; this feature cites it in its evidence and
  adds no duplicate test.

### Key Entities

- **Section collisions**: section label, pitched notes, colliding notes, rate, colliding pairs (track a, track b, notes).
- **Register plan report**: gains `sectionsBefore`, `sectionsAfter` and the matching `outsideSections` counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every register-planner fixture that compiles, the per-section colliding notes add up exactly (100%) to the
  song's colliding notes, before and after.
- **SC-002**: On a planted two-section plan, the crowded section reports more than 0 colliding notes and the single-part
  section reports exactly 0.
- **SC-003**: 0 changes to pre-existing register-planner outputs (rates, choice, proposed text) on the fixtures.
- **SC-004**: The lint purity check passes on 100% of the MG-619 lint fixtures (canonical text, repeat and order).
- **SC-005**: The register planner on a fixture still finishes within the existing test timeout (300 s).

## Assumptions

- The register planner is the realised-collision surface (it compiles); the lint itself stays compile-free.
- Section boundaries come from the compiled composition's sections (label, start bar, bars) and its time map.
- AC-2 needs no work (MG-625 evidence); this is recorded as a citation, not a rebind.
- Non-goals: changing the collision definition or any metric, changing the planner's choice, lint rules over realised
  notes, caller ordering of lint before compile.
