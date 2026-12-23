# Feature Specification: MG-3327 Preview outcomes: identical, changed, unavailable, silent

**Feature Branch**: `feat/spec-ahead-9`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Full-review group DRAFT-05c (owner decision 297, group R7-G097). Its four acceptance criteria share one wording:
"identical, changed, unavailable and silent previews labelled apart". Source asks: CX007-0098, CX007-0144, CX015-0123 and
CX016-0012.

## Background: what exists on main

- `studio plan diff` compiles one plan at one seed and shows what would change against the head revision. It does not label
  several previews against each other.
- `studio smf diff` compares two MIDI files. MG-3335 (specified, not built) adds metadata-versus-sounding layers to it.
- MG-3331 (specified, not built) shows per-bar changes for two values of one plan control.
- Nothing labels a set of previews by outcome. Two settings that give the same notes look like two different suggestions, and
  a refused setting or a silent preview can read as "no change".

## Which source ask each criterion stands for

| AC | Source ask | What that ask adds | Covered by |
|----|-----------|--------------------|------------|
| AC-1 | CX007-0098 | Unavailable, same notes and changed notes are separate outcomes. It names three fixtures: a pair of rejected settings, two valid values that give the same notes, and files that differ only in metadata. | US1 scenarios 1, 3 and 4 |
| AC-2 | CX007-0144 | Silence, too few previews, unchanged and changed are kept apart. Fixtures: every preview failing, every preview succeeding with the same velocity, and one level with no notes. | US1 scenario 5, US2 scenarios 1 and 2 |
| AC-3 | CX015-0123 | A deliberately silent rest, or an unchanged same-value replacement, is not reported as broken just because the notes did not change. | US2 scenario 3, FR-005 |
| AC-4 | CX016-0012 | Show what really changed. A contrast that only changes the declared engine, while the same engine really plays because of a fallback, cannot count as a different output. | US1 scenario 6, FR-004 |

The draft's four rows map as follows:
- byte-identical notes from different settings are `identical`: US1 scenario 1;
- equal scores with different events are `changed`: US1 scenario 2;
- an invalid level is `unavailable`, not zero: US1 scenario 3;
- a no-note preview is `silent`, distinct from soft notes: US2 scenario 1.

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (autonomous spec-ahead run).

- Q: Is a plan input compiled against a workspace song? → A: no. Each plan is compiled on its own, at the given seed, with no
  project or head revision, so the command needs no workspace and changes none.
- Q: How are MIDI files with different resolutions compared? → A: every start and length is rescaled exactly to the least
  common multiple of the inputs' resolutions, so no rounding can make two different files look identical.
- Q: Is a preview labelled only against the reference, or grouped with all the others? → A: both. The label compares it with
  the reference, and `group` numbers the distinct note lists in input order, so two non-reference previews that match each
  other share a group.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Label each preview against the first one (Priority: P1)

A musician, or an agent, gives several previews: MGL plan files compiled at one seed, or MIDI files. The first is the
reference. Each other preview gets exactly one label: `identical`, `changed`, `unavailable` or `silent`.

**Why this priority**: a chooser that shows two same-sounding previews as two options, or a refused one as "no change",
misleads the person choosing.

**Independent Test**: fixture previews with known outcomes; read the labels.

**Acceptance Scenarios**:

1. **Given** two previews whose notes are the same (same track, start, length, pitch, velocity and channel for every note),
   **When** they are labelled, **Then** the second is `identical`, and both are grouped as one distinct output.
2. **Given** two previews with the same note count and the same mean velocity, but one different pitch, **When** they are
   labelled, **Then** the second is `changed`. No score or metric decides the label.
3. **Given** a preview that cannot be made (a plan refused by the checker, for example an out-of-range value, or an unreadable
   file), **When** it is labelled, **Then** it is `unavailable`, with the refusal code and message. It is never shown as zero
   change.
4. **Given** two MIDI files whose notes are the same but whose track names or text events differ, **When** they are labelled,
   **Then** the second is `identical`, and `metadata_differs` is true.
5. **Given** that every preview after the first is `unavailable`, **When** the set is labelled, **Then** the summary says
   `insufficient`: fewer than two previews were available, so nothing can be compared.
6. **Given** two plan previews that declare different engines for one track, where the second engine fails and the first one
   plays instead (a fallback), **When** they are labelled, **Then** the second is `identical`. The report names, per track,
   the declared engine and the engine that played, so the fallback is visible.

---

### User Story 2 - Silence and same-value results are not errors (Priority: P1)

**Why this priority**: two of the asks require silence and "unchanged" to be told apart from failure and from soft notes.

**Independent Test**: fixtures with no notes and with very soft notes.

**Acceptance Scenarios**:

1. **Given** a preview with no notes, **When** it is labelled, **Then** it is `silent`, and the label is not `changed` or
   `unavailable`. A preview whose notes all have velocity 1 is `changed` or `identical`, never `silent`.
2. **Given** twelve previews that all succeed with the same notes, **When** they are labelled, **Then** all eleven others are
   `identical`, the summary has one distinct output, and the command still succeeds.
3. **Given** a preview set where a rest was meant to be silent, or a value was replaced with the same value, **When** it is
   labelled, **Then** the outcome is `silent` or `identical`. The command exits 0, because these labels describe the music
   and are not errors.

### Edge Cases

- The reference preview itself is `unavailable` or `silent`. The other previews are still labelled against each other's notes:
  the reference becomes the first preview that is neither unavailable nor silent (FR-002), and the report says which one it is.
- Previews of different lengths: compared by notes only, so a longer one with extra notes is `changed`.
- Programs, controllers or the tempo map differ while the notes are the same. The label stays `identical`, and the report lists
  `other_sounding_differs` with the layers (programs, controllers, tempo). This keeps the four labels about notes, as the
  draft scope says.
- Stored projects are never changed. Plan previews are compiled in memory only.
- No per-bar detail: that is MG-3331.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio preview outcomes --input F1 --input F2 [...] [--seed N]` MUST take 2 to 32 inputs. Each input is an MGL
  plan (compiled at the seed, default 1) or a MIDI file.
- **FR-002**: Each preview MUST get exactly one label:
  - `unavailable`: it could not be made, with the refusal code and message;
  - `silent`: it has no notes;
  - `identical`: its notes equal the reference's notes;
  - `changed`: otherwise.

  The rules apply in this order: unavailable, silent, reference, identical, changed.

  The reference is the first available, non-silent preview, and is labelled `reference`.
- **FR-003**: Notes MUST be compared as a sorted list of (track index, start tick, length, pitch, velocity, channel), with the
  ticks rescaled exactly to the least common multiple of the inputs' resolutions. Track names, text, markers and key or time signature text are metadata, reported as
  `metadata_differs`. Programs, controllers and tempo are reported as `other_sounding_differs`.
- **FR-004**: For plan inputs, the report MUST list per track the declared engine and the engine that played (after any
  fallback).
- **FR-005**: The summary MUST give the count per label, the number of distinct outputs (distinct note lists among available,
  non-silent previews), and `insufficient` when fewer than two previews are available. The exit code is 0 for any labels, 2 for
  a usage error (fewer than 2 or more than 32 inputs, or an unknown file type: `studio.usage.input`; a common resolution too large
  to compare exactly: `studio.usage.resolution`), and never 5 for a label. A preview is available when it is not `unavailable`;
  a silent preview is available.
- **FR-006**: No score, metric or registry row (decision 325) is used to label. No provider call, no network and no writes.
  Repeated runs are byte-identical. The core part stays Qt-free.

### Key Entities

- **Preview**: input name, kind (plan or midi), label, refusal (code, message), note count, metadata_differs,
  other_sounding_differs (layer list), engines (track, declared, played), group (index of its distinct output).
- **Outcome report**: schema `mg.preview.outcomes/1`, seed, reference, previews, summary (counts, distinct_outputs,
  insufficient).

## Success Criteria *(mandatory)*

- **SC-001**: On a fixture set holding one example of each case, all four labels and `reference` are given correctly, 5 of 5.
- **SC-002**: The "equal scores, different events" fixture is `changed`, and the "soft notes" fixture is not `silent`: 2 of 2.
- **SC-003**: Two runs on the same inputs give the same bytes. No file is written, and there is no outbound connection.

## Assumptions

- Smallest testable reading of the four asks, which share one wording: a CLI labeller over a set of previews. The chooser in
  the studio window is a GUI split, MG-3327b (studio window slot).
- The engine fallback in US1 scenario 6 comes from the generator's own record of which engine played each section. A planted fixture engine that always
  fails is needed for the test.
- Estimate: about 3 h. Splits: MG-3327 (core labeller and CLI); MG-3327b (the studio preview chooser shows the labels, GUI).
- Shared code with MG-3335 (the SMF note and metadata layers) and MG-3331 (plan compile at a seed). Whichever lands first
  owns the shared helper, and the other reuses it.
