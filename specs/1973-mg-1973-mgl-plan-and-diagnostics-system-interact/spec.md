# Feature Specification: transition information report (MG-1973)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1973, AC-1: "Not required. Plans place a transition at a section change where the brief allows; the
check reports each song with none, as information and not as a failure. No quality claim. The frozen E17 record, whose
plans had no transition tracks, is untouched."

## Context

The engine catalogue has a `transition` category (for example a riser into a bar line, and the transition strategies the
transition specialist uses). A plan uses one by giving a track, or a track's section override, a transition engine. Nothing
today tells a person or a study whether a set of plans uses any transition at section changes.

## Clarifications

### Session 2026-12-22

- Q: What does the person give the check: files, folders or both? → A: Both; a folder is read for `*.mgl` and `*.json`
  plan files, recursively, in sorted path order, so the report order is the same on every run.
- Q: What counts as the order of section changes? → A: The sections in the order the plan writes them (a plan lists each
  section once); a change is each pair of neighbouring sections.
- Q: How large a set must the check handle? → A: At least 1,000 plans in one run, within 60 seconds on the record machine
  (it only parses and validates; it does not compile).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which songs have no transition at any section change (Priority: P1)

A researcher points the check at a set of MGL plans. It lists, per song, its section changes and which of them carry a
transition, and names each song with none. Every song with none is information, never a failure.

**Why this priority**: it is the acceptance criterion's check.

**Independent Test**: `mgl.transition_report`.

**Acceptance Scenarios**:

1. **Given** a plan with sections intro, verse, chorus and a track that plays a transition engine in the verse, **When** the
   check runs, **Then** it reports 2 section changes, the change verse to chorus (and intro to verse) as carrying a
   transition, and the song is not listed as "none".
2. **Given** a plan with three sections and no transition engine anywhere, **When** the check runs, **Then** the song is
   reported "no transition at any of its 2 section changes" as information, and the check succeeds.
3. **Given** a set of 3 plans where 2 have none, **When** the check runs, **Then** it reports all 3 songs, names the 2, and
   succeeds; the summary counts songs with and without a transition.
4. **Given** a plan with one section, **When** the check runs, **Then** it reports 0 section changes and does not list the
   song as "none".
5. **Given** a plan that fails validation, **When** the check runs, **Then** the song is reported "not checked" with the
   first error code, the other songs are still reported, and the check succeeds.

### User Story 2 - The frozen record stays as it is (Priority: P1)

**Why this priority**: the acceptance criterion names it.

**Independent Test**: `mgl.transition_report` (read-only case).

**Acceptance Scenarios**:

1. **Given** any input folder, **When** the check runs, **Then** it writes nothing beside the inputs; it writes its report
   only to standard output or to an output path the person names, and that path is refused when it is one of the inputs.
2. **Given** the repository, **When** the feature is built and tested, **Then** no file of the frozen E17 record changes
   and the test does not read it.

### Edge Cases

- A muted section override does not count, even with a transition engine.
- A section override with a transition engine counts for its section; a track's own engine counts in every section the
  track plays (not muted).
- A transition engine in the first section counts for the first change; in the last section, for the last change.
- Drum and percussion tracks count like any other track.
- A folder input is read recursively for `*.mgl` and `*.json`; other files are ignored and not reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST offer a read-only check over one or more MGL plans that reports, for each song: its section
  changes in written order and, for each change, whether a transition is present.
- **FR-002**: A transition is present at the change from section A to section B when some track plays an engine of the
  catalogue's `transition` category in A or in B (the section override's engine if set and not muted, else the track's
  engine).
- **FR-003**: A song with at least one section change and no transition at any of them MUST be reported as information
  ("no transition at any of its N section changes"), never as a warning, error or failed exit.
- **FR-004**: The check MUST succeed (exit 0) whatever it finds, including songs that fail validation, which are
  reported "not checked" with the first error code; it fails only for a usage error (no input, unreadable path, output
  path equal to an input).
- **FR-005**: The report MUST be available as text and as JSON with a versioned schema name, a per-song list and a summary
  (songs, with transition, without, not checked).
- **FR-006**: The check MUST make no quality claim: the report text says nothing about whether a transition is better.
- **FR-007**: The check MUST NOT write next to its inputs or change any file it reads; the frozen E17 record is neither
  changed nor read by the feature's tests.
- **FR-009**: The check MUST accept files and folders (folders read recursively for `*.mgl` and `*.json`, sorted) and handle at least 1,000 plans within 60 seconds without compiling them.
- **FR-008**: Placing transitions in new plans "where the brief allows" is not changed by this feature (see Notes).

### Key Entities

- **Song transition entry**: file, status (checked / not checked + code), section changes [(from, to, transition engines)],
  none flag.
- **Transition report**: schema name, entries in input order, summary counts.

## Success Criteria *(mandatory)*

- **SC-001**: On the planted set of 3 plans, the report names exactly the 2 songs without a transition and the check exits 0.
- **SC-002**: On a plan with a muted transition override only, the song is reported as having none.
- **SC-003**: The check changes no input file (byte hashes before and after are equal).

## Assumptions

- "Section change" is each pair of neighbouring sections in the order the plan writes them.
- The engine category comes from the built-in catalogue; unknown engines count as not a transition.

## Notes

- Proposed split: the planner side ("plans place a transition at a section change where the brief allows") changes the
  AI plan prompt and the plan writers, which changes prompt hashes of new requests. It needs research's ruling on prompt
  versions for its experiment arms, so it is proposed as its own MG id; this id delivers the check. Marked "needs research
  ruling" for that part only.
- Estimated about 2 h for the check.
- No metric registry row and no change to what the CHART reads.
