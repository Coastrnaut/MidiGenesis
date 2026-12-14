# Feature Specification: Generate-class tools stage proposals; a shared theme is isolated before a local edit

**Feature Branch**: `feat/mg-3575-3579-protect-writes`

**Created**: 2026-12-14

**Status**: Draft

**Input**: Codex steer d40c4f92a, "Combined decision for PM and engineering", section 1 ("Generate as proposal" and "Apply" rows) and the tool inventory at STEER.md:1219-1225: classify musical effect separately from permission to persist; even named apply tools stage candidates; isolate the draft and clone a shared pattern before a local edit; merge, promotion and document replacement only on the person's approval.

## What the code does today

Read from integ/build-1000 1ca4de95a.

| Area | Today | This feature |
|---|---|---|
| Tool side effects | Each tool declares one side effect (read only, candidate write, project change, export); role tasks admit read, analyze and the propose allow-list only | Two plain labels per tool, what it produces and what it can keep, and one check that no generate-class tool can keep anything in the active take |
| Named apply tools | arrangement.apply, rhythm.apply, harmony.apply, melody.apply_motif, generator.apply, evolve.refine_keep, evolve.search store candidates | Unchanged, and now held by the check |
| Host controls | song.merge, song.promote, edit.undo change the song | Never admissible for an AI role's tool loop (held by the check) |
| Shared theme | replace_motif retiles every track and section that plays the theme | The theme can be cloned for one cell first, so the edit stays in that cell |
| Commit | The workspace rechecks locks and base at compare-and-commit | Unchanged |
| Autonomy | Works on a draft branch and refuses to promote itself | Unchanged |

## Clarifications

### Session 2026-12-14

Answered with documented, reversible defaults (BUILD-1000 run).

- Q: Which tools are generate-class? → A: The STEER inventory rows "Generate on copies", "Preview ideas" and "Candidate storage only": generator.{run,melody,bass,drums,chords,arpeggio,apply}, harmony.{progression,cadence,modulation,substitute,voicing,apply}, melody.{motif,phrase,constrained,vary,counterpoint,apply_motif}, rhythm.{drums,groove,accent,polyrhythm,fill,apply}, arrangement.{orchestrate,sections,transition,apply}, mgl.registers, evolve.{mutate,recombine,refine,refine_keep,search}, edit.apply, candidate.create, mgl.compile_candidate, song.{propose,compose_draft}.
- Q: Which are host controls? → A: The tools that change the song or the workspace for the person: song.merge, song.promote, edit.undo, candidate.discard, every workspace.* tool and every export.* tool. Read-only tools that only return content (song.export, candidate.list, guide.read, permissions.status) are not host controls; read today on integ: song.export is declared read only.
- Q: What if a listed name is not registered (yet)? → A: The check names it as missing in its output but does not fail on it; it fails only on a generate-class tool that can change the song, and on a host control an AI role could call.
- Q: How is a theme cloned? → A: A copy of the theme with a new name (`<theme>_<track>_<section>`, with `_2`, `_3`... when taken) is added, and only the chosen track's chosen section plays the copy. The music is unchanged until the copy is edited.
- Q: When is cloning refused? → A: Unknown theme, track or section (`mgl.clone.unknown_theme`, `mgl.clone.unknown_track`, `mgl.clone.unknown_section`); the cell does not play the theme (`mgl.clone.not_used`); the cell plays it inside a phrase (`mgl.clone.via_phrase`, clone the phrase's use by hand).
- Q: Does the check stop a tool at run time? → A: No new run-time refusal: the declared side effects already keep candidate tools away from the song and host controls out of role tool loops. The check is a function the dispatch can call and a test that fails when a registration breaks the rule. The registry and dispatch are shared files of the integration lane; wiring the function into them is reported to the lead.
- Q: AI provenance? → A: Marking chart notes as AI-written is MG-3573 (another lane). This feature adds no second marking.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An AI tool cannot write the song (Priority: P1)

An AI role calls a tool named "apply".

**Why this priority**: the owner's rule: engines work on copies; only an approved change reaches the active take.

**Independent Test**: classify every registered tool; plant a generate-class tool that changes the song.

**Acceptance Scenarios**:

1. **Given** every registered tool, **When** the check runs, **Then** no generate-class tool can keep anything but a candidate.
2. **Given** a planted generate-class tool that changes the song, **When** the check runs, **Then** it is named.
3. **Given** the host controls, **When** an AI role's tool loop is built, **Then** none of them is admissible.

### User Story 2 - Change one passage of a shared theme (Priority: P1)

A theme plays in the lead and the pad in two sections. The writer wants a new motif in the lead's chorus only.

**Why this priority**: today the edit retiles every consumer, beyond what was asked.

**Independent Test**: clone for one cell, replace the clone's motif, compare every other cell.

**Acceptance Scenarios**:

1. **Given** the shared theme, **When** the consumers are listed, **Then** every (track, section) that plays it is named.
2. **Given** a clone for (lead, chorus), **When** the plan is compiled, **Then** the music is identical to before.
3. **Given** that clone, **When** its motif is replaced, **Then** only the lead's chorus notes change.

### Edge Cases

- A cell that plays the theme through a phrase: refused (`mgl.clone.via_phrase`).
- The clone's name already exists: the next free numbered name is used.
- A muted cell or a section the track does not play: `mgl.clone.not_used`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every registered tool MUST have two labels: what it produces (evidence, dry run, musical material, stored candidate, host action, output file) and what it can keep (nothing, a candidate only, the song only with the person's approval, a file).
- **FR-002**: A check MUST name every generate-class tool that could keep anything other than nothing or a candidate (that is, the song or a file). The check reads the tools' declared write effect; a generate-class tool on the list that is not registered is reported as not registered and does not fail the check.
- **FR-003**: The check MUST name every host control that the AI role admission rule (read, analyze, propose) would admit.
- **FR-004**: The consumers of a theme MUST be listable: every (track, section) pair, in plan track order then section order, where the track sounds in that section and plays the theme directly (the section's override names it, else the track's theme) or through a phrase that uses it. Muted cells and sections the track does not play are left out; an unknown theme gives an empty list.
- **FR-005**: A theme MUST be clonable for one track's section without changing the music; a later motif replacement on the clone MUST change only that cell.
- **FR-006**: Refusals of FR-005 MUST carry the named codes of the Clarifications, and leave the plan unchanged.
- **FR-008**: No second AI-provenance marking is added; marking AI-written notes stays with MG-3573.
- **FR-007**: Merge, promotion, document replacement and autonomy are unchanged (they already require the person; the workspace rechecks locks and base at commit).

### Key Entities

- **Write class**: tool name, produces label, keeps label.
- **Theme cell**: track name, section name, how it plays the theme (directly or in a phrase).

## Success Criteria *(mandatory)*

- **SC-001**: 0 generate-class tools in the registry can change the song.
- **SC-002**: 0 host controls are admissible for AI roles.
- **SC-003**: After cloning and replacing, 100% of the notes outside the chosen cell are unchanged.

## Assumptions

- Tests are written and compiled, not run, until the gate after MG-3570..3584.
- The STEER list is the source of the generate-class names; a tool added later and not on it is classified by its declared side effect only.
