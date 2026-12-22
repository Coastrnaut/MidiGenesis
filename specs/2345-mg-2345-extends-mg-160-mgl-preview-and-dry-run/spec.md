# Feature Specification: plan preview shows each section's phrase expansion (MG-2345, extends MG-160)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-2345 (R8-072), a rule-8 addition to the passed MG-160 (MGL preview and dry run). AC-1: show capped
phrase expansion at plan.sections (test `backlog.r8_072.ac01`; fail: MG-160 behaviour reverted, so the ask fails).
AC-2: preview the engine substitution fix before apply at fix-preview (test `backlog.r8_072.ac02`; same fail rule).

## Context

`midigenesis mgl inspect PLAN` (MG-160) prints a preview: resource estimate, planned changes and diagnostics, without
running a generator. A section whose track plays a PHRASE shows only counts; the musician cannot see which themes,
rests and transforms the phrase unrolls into in that section.

AC-2 is already on main. MG-2708 added `midigenesis mgl fix-preview`, which shows an offered fix, including the
replacement of a misspelled engine by the registered one, before anyone applies it. It is tested by `mgl.fix_preview`
(tests/mgl/fix_preview_check.cpp, case "a misspelled engine has a safe fix") and `cli.mgl_fix_preview`
(tests/mgl/fix_preview_cli.cmake). This id adds no new behaviour for AC-2; it names `backlog.r8_072.ac02` as a run of
that existing check.

## Clarifications

### Session 2026-12-22

- Q: Which preview outputs gain the list? → A: `midigenesis mgl inspect` JSON (key `phrase_expansion`, present only when a
  plan has phrase cells; inspect prints only JSON on stdout); the MCP tool output and the studio editor are unchanged.
- Q: Is a nested phrase listed as its own entry or unrolled? → A: Unrolled into its items, each with depth and the nested
  phrase's name as `via`, when it is referenced without transforms; a transformed nested phrase is one item with its
  transforms (its items' positions change under the transform, as the phrase resolver already treats them).
- Q: How is an item's start given? → A: In whole notes from the phrase start, written as a fraction ("3/4"), the plan
  language's own unit.
- Q: What does `backlog.r8_072.ac02` run? → A: The existing `fix_preview_check` program in a mode that runs only the
  engine-substitution case, so it fails if that fix stops being offered or previewed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a phrase unrolls into in each section (Priority: P1)

A plan's chorus plays PHRASE hook = A, A inverted, rest, B. Before compiling, the musician runs the preview and wants to
see, for the chorus and its lead track, the list "A; A invert(D5); rest 1/4; B" with where each starts.

**Independent Test**: `backlog.r8_072.ac01` (planted plans, no generator).

**Acceptance Scenarios**:

1. **Given** a plan whose chorus lead plays a phrase of four items, **When** the preview runs, **Then** the preview lists
   for (chorus, lead) the four items in order, each with what it refers to, its transforms and its start in the phrase.
2. **Given** a phrase that refers to another phrase, **When** previewed, **Then** the nested items are listed unrolled,
   each with its nesting depth.
3. **Given** a phrase that unrolls to more than 32 items, **When** previewed, **Then** 32 items are listed and the total is
   given ("32 of 180 shown").
4. **Given** a plan with no phrases, **When** previewed, **Then** the preview output is the same as today.

### User Story 2 - Preview an engine substitution fix before applying it (Priority: P2)

**Independent Test**: `backlog.r8_072.ac02`, a run of the existing `mgl.fix_preview` engine case.

**Acceptance Scenarios**:

1. **Given** a plan with the misspelled engine `bass_octav`, **When** the person asks for the fix preview, **Then** the
   preview shows the replacement `bass_octave`, the notes before and after, and writes nothing (as on main).

### Edge Cases

- A phrase that fails to resolve (a cycle, an unknown reference) is not listed; its diagnostic is shown as today.
- A section played by a THEME (not a phrase) lists nothing new.
- The same phrase in several sections is listed once per section and track that plays it.
- Over 64 listed section and track pairs, the rest are counted, not listed.
- Neither the plan nor any song changes; no note is generated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan preview MUST list, for every section and track whose cell plays a PHRASE, the phrase's unrolled
  items in order: what each refers to (theme, phrase or rest), its transforms as the plan language names them, its start
  within the phrase and its nesting depth.
- **FR-002**: Each list MUST show at most 32 items and give the total; at most 64 section and track lists are shown, with
  the count of the others.
- **FR-003**: Plans without phrases MUST give the same preview output as before this feature.
- **FR-004**: The preview MUST stay generator-free and MUST NOT change its inputs (MG-160 FR-001, FR-005).
- **FR-005**: AC-2 is met by the existing fix preview; `backlog.r8_072.ac02` MUST run that check and fail when the engine
  fix is no longer previewed.

### Key Entities

- **Phrase expansion**: section, track, phrase name, listed items, total items.
- **Expansion item**: reference or rest, transforms, start (whole notes), depth.

## Success Criteria *(mandatory)*

- **SC-001**: For 5 planted plans (flat phrase, nested phrase, over-long phrase, phrase in two sections, no phrase) the
  listed items equal the expected lists exactly.
- **SC-002**: For every plan of the current MGL version corpus (tests/r6/mgl/versions-v3, the corpus
  `core.r6_mgl_version_corpus` reads) without phrase cells, the preview has no phrase list and its JSON has no
  `phrase_expansion` key; the list step only adds fields, so every other preview field is the existing code's output.
- **SC-003**: `backlog.r8_072.ac02` passes on main and fails when the engine fix is removed from the offered fixes.

## Assumptions

- "plan.sections" in the ledger means the preview's per-section view; the list is added to the preview's output, keyed by
  section and track.
- "Capped" means a fixed bound (32 items, 64 lists), the smallest testable reading.

## Notes

- AC-2 already implemented: `src/orchestration/fix_preview.cpp` (`previewFix`), `midigenesis mgl fix-preview`
  (src/cli/mgl_cli.cpp), tests `mgl.fix_preview` and `cli.mgl_fix_preview`.
- The MCP tool reading the preview (src/mcp/tools/mgl_tools.cpp) reads only the estimate and is unchanged.
- No diagnostic code is added or changed.
- No MGL grammar change, no stored project change, no prompt change, no metric registry row, no GUI part.
- Size about 2 h; no split.
