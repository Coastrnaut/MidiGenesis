# Feature Specification: MG-162 MGL studio editor

**Feature Branch**: `worktree-agent-aa9a42e42997b4240` (spec directory `162-mg-162-mgl-studio-editor`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-162 MGL studio editor: Add syntax highlighting, completion, diagnostics, plan preview and reversible apply. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Qt tests exercise valid/invalid edits and undo. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline, local, no new dependency).

- Q: When are diagnostics computed? → A: Automatically 400 ms after the last keystroke (debounced, on the GUI thread; plans are
  bounded to 1 MiB by the lexer) and immediately on the Check action. Checking = parse (text or JSON) → semantic validation →
  generator-free preview; the diagnostics list shows the union in that order, capped at 100 (the core limit). Tests call the
  synchronous check directly.
- Q: Which rule decides how Apply treats locks? → A: If the open composition holds any lock (locked track, note, chord or
  section) the plan is compiled over it as the base composition, so the compiler keeps every lock exactly or refuses
  (`mgl.compile.locked_*`, `mgl.compile.timeline_mismatch`); otherwise the composition is replaced by the plan's compile. A
  refusal is shown in the diagnostics list and changes nothing. The editor never edits notes itself.
- Q: How is a stale preview detected? → A: A preview records the revision of (plan, composition) using the core transaction
  revision function. Apply recomputes it; if it differs (the text or the composition changed since the preview) Apply is
  refused with `mgl.editor.stale_preview`, a fresh preview is shown, and the user applies again.
- Q: How is highlighting produced without a second grammar? → A: Each text line is classified by the core lexer (keyword,
  identifier, number, string, symbol); `//` and `/* ... */` comments are classified by the same comment rules, carrying an
  "inside block comment" state to the next line. Lines with lexical errors still highlight the valid tokens.
- Q: How do the studio tests demonstrate valid/invalid edits and undo? → A: A new offscreen GUI test suite types edits into the
  editor (valid plan, syntax error, semantic error, fix), checks the diagnostics list and Apply enablement, applies a valid
  plan and compares the composition with a direct core compile (same seed), undoes (composition equals the pre-apply copy),
  redoes, and checks refusals (invalid plan, locked track missing from the plan, stale preview) leave the composition and undo
  availability unchanged. The existing accessibility smoke covers the new panel inside the main window.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Edit a plan with live diagnostics (Priority: P1)

A composer opens the MGL editor in the studio, types or pastes a plan and sees, without leaving the editor, every
problem the shared MGL checker finds (syntax and meaning) with its line, column, code and message. Selecting a
problem moves the caret to its location. Problem locations are marked in the text.

**Why this priority**: Without trustworthy diagnostics the other editor features cannot be used safely.

**Independent Test**: Load a valid plan (no errors listed), introduce a syntax error and a semantic error (each listed with
the same code and location the command line reports), fix them (list clears).

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** it is checked, **Then** no error is listed and the status says the plan is valid.
2. **Given** a plan with a syntax error, **When** it is checked, **Then** the error is listed with line and column and the
   apply action is disabled.
3. **Given** a listed problem, **When** the user activates it, **Then** the caret moves to the reported line and column.

---

### User Story 2 - Preview and apply a plan reversibly (Priority: P1)

The composer previews what applying the plan would do (bars, duration, tracks, estimated notes, planned changes, refusals)
and applies it to the open composition as one undoable step. Undo restores the previous composition exactly; redo
re-applies it. Locked material is never changed: if the open composition holds locks, applying either keeps them exactly
or is refused with the reason, and the composition is left unchanged.

**Why this priority**: Applying is the reason to edit a plan in the studio; reversibility and locks are safety requirements.

**Independent Test**: Apply a valid plan to a document, compare to the command-line compile with the same seed, undo
(previous composition restored byte-identically), redo; try to apply an invalid plan (refused, nothing changes); apply over a
composition with a locked track whose plan lacks that track (refused, unchanged).

**Acceptance Scenarios**:

1. **Given** a valid plan, **When** previewed, **Then** the preview lists bars, seconds, tracks and an upper bound of notes.
2. **Given** a valid plan, **When** applied, **Then** the composition equals the compile of the plan with the editor seed, and
   one undo restores the previous composition.
3. **Given** an invalid plan, **When** apply is requested, **Then** it is refused, the reason is shown and the composition
   and undo history are unchanged.
4. **Given** the composition changed after the last preview, **When** apply is requested, **Then** the stale preview is
   detected and the editor previews again before applying (never applies against an unseen state).

---

### User Story 3 - Syntax highlighting and completion (Priority: P2)

Keywords, names, numbers, strings, pitches/chords and comments are visually distinguished; the composer can request
completion, which offers keywords and, after context words, the names that are valid there (declared sections, tracks,
themes, harmonies; registered engine identifiers; instruments; roles).

**Why this priority**: Speeds editing; not required for correctness.

**Independent Test**: Check the highlight category of chosen characters; request completion after `ENGINE ` and after
`SECTIONS ` and check the candidates.

### Edge Cases

- Empty text, text with only comments, unterminated string or block comment spanning lines.
- Oversized text beyond the language input limit (reported as a diagnostic, never a crash).
- JSON plans (accepted, same diagnostics with JSON paths).
- Undo after the editor text changed again (undo restores the composition; the text is not touched).
- Apply when the composition holds locked tracks, notes, chords or sections.
- Many diagnostics (bounded by the language diagnostic limit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST provide an MGL editor panel containing a text editor, a diagnostics list, a preview view and
  actions Check, Format, Preview, Apply.
- **FR-002**: Diagnostics MUST come from the shared core MGL checks (parse, validation, preview) and be identical in code,
  severity and location to the command line's `mgl validate`/`inspect` for the same input.
- **FR-003**: Activating a diagnostic MUST move the caret to its location (text input).
- **FR-004**: The editor MUST highlight keywords, identifiers, numbers, strings, pitch/chord symbols and comments using the
  core lexer rules (no second grammar).
- **FR-005**: Completion MUST be context-aware, computed by a Qt-free core function, and work on incomplete or invalid text.
- **FR-006**: Format MUST replace the text with the canonical form only when the plan is valid; otherwise the text is unchanged
  and diagnostics are shown.
- **FR-007**: Preview MUST show the resource estimate, planned changes and refusals without generating notes or changing the
  composition.
- **FR-008**: Apply MUST compile the plan with the editor's seed and replace the composition as one undoable document step;
  undo and redo MUST restore the exact previous/next composition.
- **FR-009**: Apply MUST never change locked material: when the composition holds any lock it compiles over it (locks kept
  exactly or the apply is refused); refusals leave the composition and history unchanged.
- **FR-010**: Apply MUST refuse when the plan text or the composition changed since the last preview (stale,
  `mgl.editor.stale_preview`) and show a fresh preview; diagnostics refresh automatically 400 ms after the last edit.
- **FR-011**: Every interactive control MUST have an accessible name; the core library MUST remain free of GUI dependencies.
- **FR-012**: Existing studio behaviour, tests and gates MUST remain unchanged.

### Key Entities

- **Editor session**: current text, seed, last check result, last preview (with the composition revision it was made
  against), last applied plan.
- **Completion request**: text, caret offset → replacement range and ordered candidates with a kind.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Automated studio tests exercise at least one valid edit, one syntax-invalid edit and one semantic-invalid edit,
  and apply → undo → redo with exact composition comparison.
- **SC-002**: 100% of refused applies (invalid plan, lock conflict, stale preview) leave the composition identical.
- **SC-003**: Completion after each supported context word returns the expected names in tests.
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds.

## Non-goals

- No network, assistant or model calls from the editor; no automatic apply while typing.
- No new MGL syntax; no separate grammar for highlighting.
- No file management beyond the existing studio (plans are edited in the panel).

## Assumptions

- Builds on MG-147..MG-161 (lexer, parser, validation, formatter, preview, compiler, transaction revision).
- Undo uses the existing studio document history (one step per apply).
- Default seed 1 (as the command line).
