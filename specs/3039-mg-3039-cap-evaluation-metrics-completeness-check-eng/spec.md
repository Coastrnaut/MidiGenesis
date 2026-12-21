# Feature Specification: Completeness check of a song against its plan (MG-3039)

**Feature Branch**: `feat/g-reports`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3039: "New capability evaluation-metrics: completeness-check. AC-1: each planned role and section has rendered output or truthful gap; oracle: pass when this holds; planted run where it does not (test must reject)."

## Clarifications

### Session 2026-12-21

Decided with documented defaults under the standing rule for autonomous work.

- Q: Does a planned rest count as a gap? â†’ A: No. The plan promised silence there, so it is its own state and never lowers the outcome (FR-001).
- Q: Which reason wins when several apply (a missing part in a missing section)? â†’ A: The first of: section missing, part missing, part muted, no notes (FR-003).
- Q: How is a planned part found in the song? â†’ A: By the name the plan gives it, as every edit of a plan does; a renamed part is therefore reported as "part missing" and the renamed one as "not in the plan", and the report shows both (FR-004).
- Q: Does a plan kept for reference make the check invalid? â†’ A: No, the check runs and says so (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what the plan promised and the song does not have (Priority: P1)

A musician has a song made from a plan (sections, and parts that play in them). Before mixing they want to know whether
everything that was planned is really there. They run `studio song completeness` and read one line per planned part and
section: how many notes sound there, or a gap with the reason. Nothing planned is left out of the list, so a silent
chorus or a lost bass cannot go unnoticed.

**Why this priority**: It is the whole acceptance.

**Independent Test**: Take a song made from a plan with three parts and two sections, remove the bass notes of the
second section, delete one part and mute another: the report has a line for each planned part and section, the removed
places are gaps with the right reason, and every other line gives the number of notes that sound there.

**Acceptance Scenarios**:

1. **Given** a song made from its plan and not edited, **When** the musician runs the check, **Then** every part and section that the plan lets play is listed with the number of notes that sound there and the outcome is "complete".
2. **Given** the same song with the bass notes of one section removed, **When** the check runs, **Then** that part and section is a gap "no notes", the rest is unchanged and the outcome is "gaps".
3. **Given** a planned part that is missing from the song, a part that is muted, and a planned section that is not in the song, **When** the check runs, **Then** each is a gap with its own reason ("part missing", "part muted", "section missing").
4. **Given** a report that leaves out a planned part and section, or says notes sound where none do, or gives a gap where notes sound, **When** the report is checked against the plan and the song, **Then** it is rejected and the wrong line is named.

### Edge Cases

- The plan itself keeps a part silent in a section (it is not named for that section, or the plan mutes it there): this is a planned rest. It is listed as "planned rest" and is never counted as a gap, also when notes sound there (the count is shown).
- The song has no plan: the outcome is "no_plan" with a sentence that says so; no line is invented.
- The song was edited after the plan was accepted, so the plan is kept for reference only: the check still runs and says that the plan is a reference.
- Two sections of the plan have the same name: they are matched in order.
- A note that starts before a section and is still sounding in it counts as sounding there.
- A planned part was renamed in the song: it is "part missing", and the renamed part is listed as "not in the plan".
- The song has parts that the plan does not name: they are listed separately as "not in the plan" and never fill a gap.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): The report MUST hold exactly one line for every part and section of the plan, each with one of three states: sounding (with the number of notes), gap (with a reason) or planned rest.
- **FR-002** (AC-1): A line MUST be "sounding" only when at least one note of that part with a velocity above 0 sounds inside that section and the part is not muted.
- **FR-003** (AC-1): A gap MUST carry exactly one reason: section missing, part missing, part muted or no notes, tested in that order.
- **FR-004**: The report MUST name each section as the plan names it, with its first bar and length in the song, and each part with its planned role.
- **FR-005** (AC-1 oracle): A report MUST be checkable against the plan and the song: a missing line, an extra line, a wrong state, a wrong reason or a wrong count is rejected with the line named. The command checks its own report this way before it prints it.
- **FR-006**: The outcome MUST be "complete" (no gap), "gaps" (at least one) or "no_plan".
- **FR-007**: The report MUST say whether the plan is the accepted one or kept for reference only.
- **FR-008**: The check MUST be available as the studio command `studio song completeness`, read-only: it writes nothing and sends nothing.
- **FR-009**: The report MUST state its limit: it counts notes in the song; it does not listen to audio and does not judge quality.

### Key Entities

- **Planned place**: one part of the plan in one section of the plan.
- **Line**: a planned place with its state, reason and number of sounding notes.
- **Completeness report**: the outcome, the plan's state, the sections, the lines, the counts and the parts not in the plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a plan with P parts and S sections the report has exactly P times S lines (test `backlog.mg_3039.ac01_every_planned_place`).
- **SC-002**: Each of the four gap reasons is produced by a planted defect and by nothing else, in 100% of the planted cases.
- **SC-003**: 5 of 5 planted false reports (line missing, extra line, false sounding, false gap, wrong count) are rejected with the line named (test `backlog.mg_3039.ac01_false_report_refused`).
- **SC-004**: The song and the workspace are unchanged after the check, and the same song gives the same report twice.

## Assumptions

- "Rendered output" in the ledger text means notes that sound in the realised song. Audio files are not measured, because a song in the studio has notes and need not have audio.
- The plan is the one stored with the song version (accepted, or kept for reference). A plan file given as `--input` is realised first, as every studio command does, and then checked.
- Repairing a gap is not part of this feature.
