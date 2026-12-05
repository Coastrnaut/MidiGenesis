# Feature Specification: Plan directive realization (MG-637)

**Feature Branch**: `feat/mg-637-directives` (spec directory `637-mg-637-plan-directive-realization`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-637 Plan directive realization: Realize ENERGY TO, VARIATION, DEVELOPMENT, VOICING and CADENCE, or mark each in the plan editor and validator as having no effect (research EP-16). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Each directive either changes the output in a test or produces a visible no-effect warning. Preserve existing functionality and approved Round 4 decisions."

**Research basis**: docs/lab/engineering-plan.md EP-16 ("Recorded but not generated (coverage matrix)"; acceptance "Each is realized, or the plan editor marks it as having no effect").

**Predecessor / divergence**: MG-636 (per-section engine fallback) is finished on its branch but not yet merged into main or recorded in the ledger. This feature is built on top of the MG-636 branch merged with main (MG-617, MG-620, MG-621, MG-628, MG-632, MG-634); the lead records both. Update at the checklist review: MG-636 has since been merged into main (7c4713aa) and this branch was merged with that main (8def9133); the note stays for the record.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented, reversible defaults (owner rule: work autonomously; no owner approval is implied).

- Q: Should CADENCE and VOICING be generated or only warned about? → A: Warned (`mgl.compile.no_effect`). Generating them would rewrite validated harmony or engine voicings; reversible in a later feature.
- Q: Which severity and code carry "no effect"? → A: Severity warning, one code `mgl.compile.no_effect` on every surface; the lint maps it to rule `lint.directive.no_effect` (warning, never an error, so no plan is refused).
- Q: Does any realization or warning persist anything? → A: No. Directive effects are derived on every validate/compile; the plan text, AST JSON, `.mgproj` and schema are unchanged; the compiled score follows the existing durable workspace commit path.
- Q: What happens when a realized directive cannot act (no eligible notes, candidate outside the register)? → A: The note is left as is; never an error, never a compile failure. Cases detectable without generating notes (Edge Cases list) warn; runtime shortfalls (e.g. VARIATION rounding to zero moves) are silent by design and documented.
- Q: How is acceptance demonstrated? → A: One Qt-free check (`core.mgl_directives`) compiles with/without each directive and asserts a changed score or the warning; the coverage conformance suite asserts compiled/recorded status; a corpus/fixture hash table before/after is kept under `.autonomy/evidence/MG-637/` (`hashes-before.txt`, `hashes-after.txt`, and `hashes-diff.txt` listing every changed plan with old hash, new hash and the directive that caused it); the surfaces are shown by `cli.mgl_directive_no_effect`, `cli.mgl_directive_no_effect_lint`, `core.mgl_lint` and the studio editor GUI test, with the CLI capture in `cli-surfaces.log`.
- Owner blockers: none. AI prompt text changes are a non-goal (follow-up), so no prompt-version approval is needed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan directive the author writes is either heard or flagged (Priority: P1)

An author (a person in the studio, Claude, Qwen, or Claude Code over MCP/CLI) writes a plan with `ENERGY a TO b`, `VARIATION`, `DEVELOPMENT`, `VOICING` or `CADENCE`. Today all five are recorded but leave the notes unchanged, and the only trace is an informational note most authors never read. After this feature, each directive either audibly shapes the compiled song or is reported as a warning that says plainly it has no effect and what to do instead.

**Why this priority**: EP-16 found authors (including AI planners) rely on these directives for contrast and arc; silent no-ops produce flat songs and misleading plans.

**Independent Test**: Compile a minimal plan with and without each directive; either the scores differ, or the "with" compile carries a warning `mgl.compile.no_effect` at the directive's path.

**Acceptance Scenarios**:

1. **Given** a section `ENERGY 0.2 TO 0.8` with an engine track, **When** compiled, **Then** the velocities rise across the section compared with `ENERGY 0.2`, and the notes at the section start are unchanged.
2. **Given** an engine track with `VARIATION 0.5`, **When** compiled, **Then** some pitched notes move to neighbouring chord (or scale) tones within the track register, deterministically for the seed; with drums, velocities vary instead.
3. **Given** a theme with `DEVELOPMENT INVERSION` (or any value other than NONE) played on a theme track whose section holds at least two statements of the theme, **When** compiled, **Then** every second statement is the developed form.
4. **Given** a harmony with `VOICING DROP2` or `CADENCE AUTHENTIC`, **When** validated or compiled, **Then** a warning `mgl.compile.no_effect` says the directive does not change the notes, with a hint.

---

### User Story 2 - The warning is visible wherever a plan is checked (Priority: P1)

The same no-effect warning appears in `midigenesis mgl validate`, the compile diagnostics, the MG-619 plan lint (`mgl validate --lint`, MCP lint) and the studio MGL plan editor's diagnostics list (keyboard reachable, caret jumps to the directive).

**Why this priority**: A warning that appears only in one surface is the problem EP-16 names.

**Independent Test**: Run the four surfaces on one plan using `VOICING`; each shows the warning with the same path.

**Acceptance Scenarios**:

1. **Given** a plan with `VOICING OPEN`, **When** `mgl validate` runs, **Then** it prints the warning and counts it in `warnings=`.
2. **Given** the same plan, **When** linted, **Then** a finding `lint.directive.no_effect` (warning) names the harmony.
3. **Given** the plan in the studio MGL editor, **When** checked, **Then** the diagnostics list shows the warning row, reachable by keyboard, and activating it moves the caret to the directive.

---

### User Story 3 - Songs that do not use a newly realized directive stay byte-identical (Priority: P1)

Existing projects, corpus songs, examples and fixtures that do not use `ENERGY ... TO`, `VARIATION` or `DEVELOPMENT` compile to exactly the same MIDI as before.

**Why this priority**: Determinism and fixture hashes are project invariants (constitution); intended changes must be explicit.

**Independent Test**: Hash the compiled scores of the MGL corpus, model examples and compile fixtures before and after; only plans using a realized directive differ, and each difference is listed in the evidence.

**Acceptance Scenarios**:

1. **Given** the corpus songs (none use the three realized directives), **When** compiled with their seeds, **Then** their score hashes are unchanged.
2. **Given** a fixture or example that uses a realized directive (e.g. `ENERGY 0.2 TO 0.5` in a model example), **When** compiled, **Then** the change is recorded explicitly with old and new hash.

---

### Edge Cases

- `ENERGY a TO a` (same start and end): no ramp; no-effect warning.
- A section with `ENERGY ... TO` but no playing track: nothing to shape; no warning (no notes exist for any directive).
- `VARIATION 0`: no-effect warning. `VARIATION` on a track or `IN` block whose cell plays a THEME/PHRASE (no engine), or on a muted `IN` block: no-effect warning (VARIATION applies to engine material only).
- `VARIATION` with too few eligible notes to move one: the score may be unchanged for that cell (amount rounds to zero notes); not an error.
- A variation candidate outside the track register, or one that would duplicate a pitch already starting at the same tick: skipped.
- `DEVELOPMENT NONE`: no-effect warning (the theme is used as written).
- `DEVELOPMENT` on a theme that no unmuted engine-less track or `IN` block plays, or whose every playing section holds only one statement (the theme is not shorter than the section): no-effect warning.
- `DEVELOPMENT DIMINUTION` on an odd tick length: halves with integer ticks (floor, at least 1 tick).
- Developed pitches outside 0..127 are folded by octaves.
- Locked base material (`--base`) is never touched: realization runs on freshly generated cells only; locked notes stay exact.
- Plans with validation errors: no directive warnings (validation stops first), as for every later-stage diagnostic.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `ENERGY a TO b` MUST be realized: in that section, every generated note (engine or theme cell) gets its velocity scaled by a linear energy ramp from `a` at the section start to `b` at the section end, relative to the start energy; the start energy still reaches engines as today. Velocities stay in 1..127.
- **FR-002**: `VARIATION v` (track or `IN <SECTION>`; the `IN` value wins) MUST be realized on engine cells: a seed-deterministic share of pitched notes (`round(v * 0.5 * pitched notes)`) moves to the nearest other chord tone (scale tone when no chord sounds) within 7 semitones and the track register; on drum and percussion tracks velocities vary by up to `round(20 * v)` instead, clamped to 1..127. Note starts, durations and count are unchanged.
- **FR-003**: `DEVELOPMENT d` MUST be realized on theme tracks: in each section that tiles the theme, odd-numbered statements (2nd, 4th, ...) use the developed form - INVERSION (diatonic mirror around the first pitch), RETROGRADE, RETROGRADE_INVERSION, AUGMENTATION (durations x2), DIMINUTION (durations /2), FRAGMENTATION (first half of the items); SEQUENTIAL transposes statement k (counted from 0 within the section, so the first statement is unchanged) by (k mod 3) diatonic steps. DEVELOPMENT applies to THEME material only (a PHRASE has no DEVELOPMENT). FOLLOW HARMONY still applies afterwards, to the developed notes.
- **FR-004**: `VOICING` and `CADENCE` MUST produce a warning `mgl.compile.no_effect` (VOICING: chord events keep pitch classes and engines voice chords; CADENCE: checked against the chords, never generated). The existing CADENCE validation (`mgl.harm.cadence_mismatch`) is unchanged; both may be reported for the same harmony.
- **FR-005**: Every no-effect case of FR-001..FR-003 listed in Edge Cases MUST produce `mgl.compile.no_effect` (severity warning) at the directive's plan path with a fix hint. Paths use 0-based indices in plan order: `/sections/<i>/energy_to`, `/tracks/<i>/variation`, `/tracks/<i>/overrides/<k>/variation`, `/themes/<i>/development`, `/harmonies/<i>/voicing`, `/harmonies/<i>/cadences`. A warning never refuses or blocks a plan; the author decides whether to change it.
- **FR-006**: The no-effect warnings MUST be produced by one shared Qt-free analysis used by compile, validation (preview / `mgl validate` / studio editor check / MCP validate) and the plan lint (new rule `lint.directive.no_effect`), so all surfaces agree.
- **FR-007**: The informational `mgl.compile.unrealized` notes for VARIATION, DEVELOPMENT, ENERGY TO, VOICING and cadences MUST be replaced by FR-005/FR-004; other unrealized notes (FOLLOW on engine tracks, THEME ignored, modulations, unplaced phrases) are unchanged.
- **FR-008**: The MGL coverage matrix MUST mark `section.energy_to`, `track.variation`, `override.variation` and the development values other than `none` as compiled; `development.none` and the voicing values stay recorded (now with the no-effect warning); cadence values stay validated.
- **FR-009**: The model reference text MUST stop calling the three realized directives "not yet realized" and state the no-effect warning for VOICING/CADENCE; its SHA-256 pin is updated and the hash change recorded. The composed planner prompts embed this text, so their pinned hashes change too; old and new pins are recorded in the evidence (the prompt kit's own texts are unchanged).
- **FR-010**: Realization MUST be deterministic for the same plan and seed and MUST NOT change the score of any plan that does not use ENERGY ... TO, VARIATION or DEVELOPMENT.

- **FR-011**: Locks and revisions MUST be respected: realization never changes locked base notes, chords or sections (compile with a base keeps them exact); plan edits and compiled results still go through the durable workspace with stale-revision refusal (no new mutation path).
- **FR-012**: The studio MGL editor MUST show each no-effect warning as a row of its diagnostics list (reachable with the keyboard; activating the row moves the caret to the directive) and count it in the status line's warnings; the warning text and hint never contain plan content beyond names and numbers already in the plan.

### Non-functional Requirements

- **NFR-001**: All logic in mg_core (Qt-free, network-free); no new outbound connections, no provider calls.
- **NFR-002**: No grammar or schema change (the directives already parse); `.mgproj`, AST JSON and the MGL schema revision are unchanged.
- **NFR-003**: Compile cost stays linear in notes (one extra pass per affected cell).
- **NFR-004**: The studio surface adds no new named control; the existing keyboard-accessible diagnostics list carries the warning.

### Key Entities

- **Directive effect**: (directive, plan path, source location, realized or no effect, message, hint). Derived from the plan; never stored.
- **Plan (MGL document)**: owned by the durable Song Workspace; this feature only reads it. Compiled scores remain derived artifacts.

### Non-goals

- Generating cadences or chord voicings (would change validated harmony; left as an explicit warning).
- Changing the AI planner prompt texts or the orchestration plan checks; they keep advising against these directives (follow-up for research/owner). Only the embedded model reference text changes (FR-009), which changes the composed prompt hashes but not the prompt kit's own wording.
- New MGL syntax, new engine parameters, or applying VARIATION to theme tracks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the five directives, a test shows either a changed score (ENERGY TO, VARIATION, each DEVELOPMENT value except NONE) or a `mgl.compile.no_effect` warning (VOICING, CADENCE, the no-effect edge cases) - 5 of 5 covered.
- **SC-002**: The same no-effect warning appears in 4 of 4 surfaces (validate, compile, lint, studio editor).
- **SC-003**: 100% of corpus songs and plans that do not use a realized directive keep their score hash; every changed hash is listed with old value, new value and its reason (`hashes-diff.txt`).
- **SC-004**: Same plan and seed compiled twice gives identical output (0 differences).

## Assumptions

- Velocity is the existing carrier of energy in compiled notes; a linear ramp (gain 0.6 + 0.4 x energy, relative to the start) is a reasonable, documented default.
- VARIATION share (half of v) and drum velocity spread (20 x v) are documented defaults, reversible later.
- "Plan editor" in EP-16 maps to the studio MGL editor (the MG-452 brief editor has no directives).
- Adding CADENCE warnings changes the corpus warning allow-list and lint counts; recorded with reasons as MG-620 did.
