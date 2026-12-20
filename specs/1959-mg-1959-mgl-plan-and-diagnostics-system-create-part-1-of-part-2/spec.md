# Feature Specification: MGL STYLE statement and GENRE/STYLE checked against the brief

**Feature Branch**: `feat/g011-mgl`
**Created**: 2026-12-19
**Status**: Draft
**Input**: ledger MG-1959 (CAP-0408 part 1, AC-2; sources R-IDEA-43939:res1, R-IDEA-12039; nearest MG-807). AC-2: an MGL
plan can declare GENRE and STYLE; validation records them and checks them against the brief genre (test
`mgl.genre_style_field`; fail: a plan with a GENRE that contradicts the brief passes).

## Background

Since MG-1396 a plan may state `GENRE <preset id>`: an unknown id is refused, the compiled song keeps it as metadata
`mgl.genre`, and `midigenesis analyze SONG --brief BRIEF.json` reports whether it matches the brief. Since MG-3763 GENRE
also fills open tracks. Two gaps remain: a plan cannot say its style in words that are not a preset id (for example
`lofi`), and `mgl validate` never sees the brief, so a plan whose GENRE contradicts the brief validates cleanly and is
only caught, if at all, after the song is made.

## Clarifications

### Session 2026-12-19 (autonomous defaults, recorded as reversible lead decisions)

- Q: How do the brief diagnostics appear with `--json` and with `--lint`? → A: as ordinary validation diagnostics: in
  the `diagnostics` list of `--json`, in `validation` of `--lint --json`, and in the text lines and counts otherwise.
- Q: When the brief's genre names a preset, is GENRE compared by id only? → A: yes, GENRE must equal that preset id;
  STYLE is compared by the word rule against the brief text and against that preset id.
- Q: Is a plan that fails the brief check also refused by compile? → A: no; compile takes no brief (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Validation refuses a plan whose GENRE or STYLE contradicts the brief (Priority: P1)

A model or a person writes a plan for a brief and validates it with the brief before compiling.

**Why this priority**: a wrong-genre plan wastes a whole song; the check is cheap before compile.

**Independent Test**: validate planted plans against planted briefs; read the exit code and the diagnostics.

**Acceptance Scenarios**:

1. **Given** a brief whose genre is `jazz` and a plan with `GENRE POP`, **When** `mgl validate PLAN --brief BRIEF.json`
   runs, **Then** it reports the error `mgl.sem.brief_genre_mismatch` naming both genres and exits 5 (AC-2).
2. **Given** the same brief and a plan with `GENRE JAZZ`, **When** validated with the brief, **Then** it passes (exit 0)
   and the output names the matched genre.
3. **Given** a brief whose genre is `lofi`, **When** a plan with `STYLE LOFI` is validated with it, **Then** it passes;
   with `STYLE METAL` it reports `mgl.sem.brief_style_mismatch` and exits 5.
4. **Given** a brief that states no genre, **When** validated with it, **Then** nothing is compared and a note
   `mgl.sem.brief_no_genre` says so (exit unchanged).
5. **Given** any plan, **When** validated without `--brief`, **Then** the result is as today apart from STYLE being
   accepted.

### User Story 2 - STYLE is recorded with the song (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a plan with `STYLE LOFI`, **When** compiled, **Then** the song keeps metadata `mgl.style` = `lofi`, the
   compile notes that STYLE is recorded and changes no note, and the notes are identical to the same plan without
   STYLE.
2. **Given** `STYLE` written twice, **When** parsed, **Then** the second is refused as a duplicate statement.
3. **Given** a plan with STYLE, **When** formatted, **Then** `STYLE LOFI` is written right after GENRE (canonical order)
   and the JSON form carries `"style": "lofi"`.

### Edge Cases

- The brief file is missing or unreadable: an I/O error (exit 3), nothing validated.
- The brief's genre names a preset by id or name in any letter case: compared as that preset id.
- The brief's genre is free text of several words (`lofi hip hop`): GENRE or STYLE matches when it equals the whole
  text or one of its words (lower case; spaces, hyphens and underscores separate words).
- A plan states neither GENRE nor STYLE: nothing is compared; the note `mgl.sem.brief_unstated` says so.
- STYLE is any word of 1 to 32 letters, digits or underscores; it is not checked against a list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MGL MUST accept one optional `STYLE <word>` statement (1-32 letters, digits or underscores, stored lower
  case); a second STYLE is a duplicate-statement parse error, and any other word is the error `mgl.sem.bad_style`
  (exit 5).
- **FR-002**: STYLE MUST appear in the text and JSON forms, the canonical format order (after GENRE), the schema, the
  grammar export, the coverage matrix and the model reference, and be kept by compile as metadata `mgl.style`
  with a note that it changes no note.
- **FR-003**: `midigenesis mgl validate PLAN --brief BRIEF.json` MUST read the brief's genre the same way `analyze
  --brief` does and compare GENRE and STYLE with it by the matching rule in Edge Cases.
- **FR-004**: A GENRE that does not match the brief's genre MUST be the error `mgl.sem.brief_genre_mismatch`; a STYLE that
  does not match MUST be the error `mgl.sem.brief_style_mismatch`; both exit 5.
- **FR-005**: A brief with no genre MUST give the note `mgl.sem.brief_no_genre`; a plan with neither field the note
  `mgl.sem.brief_unstated`; neither changes the exit code.
- **FR-006**: The new diagnostic codes MUST be registered in the diagnostic registry and census, and the MGL guide and
  versioning record MUST describe STYLE and `--brief`, with a version-corpus note. STYLE is an addition, so the grammar
  revision becomes 6 and the schema revision 8, with a frozen revision-6 grammar copy and a revision-8 corpus document.

### Key Entities

- **Stated style**: a free style word of the plan, recorded with the song.
- **Brief genre**: the genre text of a brief (composer brief `genre`, or `hints.genre` of a brief file).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted GENRE-contradicts-brief plan is refused with `mgl.sem.brief_genre_mismatch` (test
  `mgl.genre_style_field`), and the matching plan passes.
- **SC-002**: The lofi brief passes STYLE LOFI and refuses STYLE METAL.
- **SC-003**: A plan with STYLE compiles to the same notes as without it and keeps `mgl.style`.
- **SC-004**: Plans without STYLE validate, format and compile as before.

## Assumptions

- STYLE is not checked against a vocabulary; only the brief comparison checks it (reversible decision).
- `--brief` is a validation option only; compile does not take it.
- The MCP and studio validation paths keep their behaviour; they can pass a brief later under another id.
