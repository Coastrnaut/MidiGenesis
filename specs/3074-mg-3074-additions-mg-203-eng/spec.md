# Feature Specification: MG-3074 cadence-goal harmony templates and ensemble asserted (additions to MG-203)

**Feature Branch**: `feat/r7-g056-evaluation` (spec folder `3074-mg-3074-additions-mg-203-eng`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3074, additions to passed MG-203 (lead composer). AC-1: the cadence-goal harmony
templates per narrative role and the ensemble (profile roles minus exclusions) are not asserted by any lead-composer
test [research_a R-IDEA-6582]. Tests only, no behaviour change; offline only."

## Clarifications

### Session 2026-12-21

- Q: How does the test make sure both the 4-chord and the 8-chord templates are reached? → A: It plans at a short and
  a long duration and records which (role, length) pairs were checked; the test fails if the statement role was not
  seen at both lengths, so a planner change that hides a variant is reported instead of passing silently.
- Q: Which modal key stands for "modal" in scenario 1.4? → A: D dorian (a minor-quality mode), the same case the
  planner's absolute-chord path handles.
- Q: Which genre profile does the ensemble case use? → A: The existing trance brief of the test (progressive_trance);
  the expected roles are read from the genre profile list at test time, not copied, so the test checks the relation
  "profile minus exclusions" rather than a frozen list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each section's harmony matches its narrative role (Priority: P1)

A musician asks the lead composer for a long-form plan. Every section gets a narrative role from its type, and the
harmony of that section follows the role's template: its chords in order and the cadence it aims for at its end. The
musician can rely on a chorus stating the hook over an authentic cadence, a verse ending open on a half cadence and a
breakdown closing plagally.

**Why this priority**: AC-1, first half. The templates exist in the passed MG-203 planner, but no test checks them.

**Independent Test**: Plan briefs in a major, a minor and a modal key with a form that uses every section type, and
compare each section against an independent table written in the test.

**Acceptance Scenarios**:

1. **Given** a brief in a major key whose form uses intro, verse, chorus, bridge, build, breakdown, climax and outro,
   **When** the plan is made, **Then** each section's narrative role is the one of its type (intro establish, verse
   develop, chorus or theme statement, bridge contrast, build rise, breakdown release, climax climax, outro resolve),
   except the planned climax section, whose role is climax.
2. **Given** that plan, **When** each section's harmony is read from the plan, **Then** its chords (roman numerals) and
   its cadence goal equal the independent table for that role and key quality: half for establish, develop, contrast
   and rise; authentic for statement, climax and resolve; plagal for release; sections of 8 or more bars use the 8-chord
   statement and climax templates, shorter ones the 4-chord templates.
3. **Given** a brief in a minor key, **When** the plan is made, **Then** the same holds with the minor templates.
4. **Given** a brief in a modal key (dorian), **When** the plan is made, **Then** no section has a cadence goal, no
   harmony in the plan carries one, and the harmony bars hold absolute chord names instead of roman numerals.
5. **Given** a plan, **When** the narrative text of a section is read, **Then** it names the section's cadence when
   there is one.

---

### User Story 2 - The ensemble is the profile minus the exclusions (Priority: P2)

A musician excludes some roles in the brief. The planned band is the genre profile's roles without the excluded ones;
an excluded role never appears as a track; each exclusion is recorded as a hard constraint owned by the user; and
excluding every role is refused with a clear code.

**Why this priority**: AC-1, second half.

**Independent Test**: Plan a brief for one genre with and without exclusions and compare the ensemble with the
genre profile's roles.

**Acceptance Scenarios**:

1. **Given** a brief with no exclusions, **When** the plan is made, **Then** the ensemble's roles are exactly the
   genre profile's roles in profile order, except tracks omitted because section energy never reaches their
   threshold, each of which has a note naming it.
2. **Given** the same brief excluding two roles, **When** the plan is made, **Then** the ensemble is the first
   ensemble without those roles, no track of the plan has an excluded role, and each excluded role has one hard
   user constraint `exclude_<role>`.
3. **Given** a brief excluding every role of the profile, **When** the plan is asked for, **Then** it is refused with
   the code `orch.lead.no_roles`.

### Edge Cases

- A repeated exclusion gives one constraint, not two.
- The climax section keeps the climax template even when its type is chorus or verse.
- Two sections with the same role and template share one harmony in the plan.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test MUST compare every planned section's narrative role, harmony chords and cadence goal with an
  independent table written in the test, in a major and a minor key, covering every narrative role.
- **FR-002**: A test MUST assert that the cadence goal is written into the plan's harmony of each section (major and
  minor) and that a modal key gives no cadence goal and absolute chord names.
- **FR-003**: A test MUST assert the ensemble against the genre profile's roles minus the brief's exclusions and the
  energy-omitted tracks (each with a note), the absence of excluded roles among tracks, one hard user constraint per
  distinct exclusion, and the refusal `orch.lead.no_roles` when every role is excluded.
- **FR-004**: No product behaviour, metric, CHART input, golden or fixture changes; the work adds cases to the
  existing lead-composer test (`test_orch_lead_composer`) only, so no CTest name is added.
- **FR-005**: The planner runs offline only; no provider is used.

### Key Entities

- **Narrative role**: establish, develop, statement, contrast, rise, climax, release or resolve.
- **Harmony template**: the chord list and cadence goal of a role in a major or minor key, in a 4- or 8-chord form.
- **Ensemble**: the plan's track names, one per kept profile role.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `test_orch_lead_composer` passes with the new cases.
- **SC-002**: All 8 narrative roles are checked in both major and minor keys, and both template lengths are checked
  for at least the statement role.
- **SC-003**: Planted fault 1: changing one template's cadence (release plagal to authentic) makes the new case fail.
- **SC-004**: Planted fault 2: ignoring the brief's exclusions makes the ensemble case fail.
- **SC-005**: Every existing `test_orch_lead_composer` case still passes and no golden or fixture changes.

## Assumptions

- The table in the test is copied from the passed MG-203 design (spec and code agree); a later change of a template
  is a new id and updates the table on purpose.
- The genre profile used is one of the historical presets with at least three roles (the test's existing trance brief).
- Planted faults are temporary local edits, reverted and never committed.
