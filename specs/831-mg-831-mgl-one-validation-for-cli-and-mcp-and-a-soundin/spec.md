# Feature Specification: MGL one validation for CLI and MCP, and a sounding PICKUP

**Feature Branch**: `feat/mg-831-mgl-validate-pickup`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-831 (R6-255), preamble S1. MGL: one validation for CLI and MCP, and a sounding PICKUP. Why: theme T33 (End-user reliability); informs paper reasons C01-R2, C05-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: a plan that validates over MCP compiles, and a pickup sounds where the guide says. Acceptance scenarios: for every plan in the RP-178 MGL corpus (53 mistake plans plus the guide examples) the MCP and CLI validate results agree on ok and on the set of (code, severity, line); the pickup_melody example compiles with its first note before bar 2's downbeat; tests named here pass. Failure that must be detectable: MCP says ok for a plan the CLI refuses, or the pickup bar is silent."

Source findings: RP-178 audit `docs/lab/eng-support/bug-audit/area-4-mgl.md`, F4-01 (MCP `mgl.validate` says ok for plans the compiler refuses) and F4-04 (PICKUP leaves the pickup bar silent; the model-reference `pickup_melody` example plays its pickup note on the downbeat).

## Clarifications

### Session 2026-12-04

- Q: Does the MGL language change? → A: Only PICKUP placement; existing goldens that depend on it are re-pinned with the change listed. (Applied in FR-005, FR-006, FR-007, FR-008: the PICKUP change is where pickup notes are documented and warned about; the goldens procedure lists every re-pinned file.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD. (Applied in FR-009.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One validation answer for the CLI and MCP (Priority: P1)

An agent (Claude Code over MCP, the in-app tool loop) or a person validates an MGL plan, then compiles it. Today the MCP tool
`mgl.validate` (in both MCP hosts, `midigenesis_mcp` and `midigenesis_ws_mcp`) runs fewer checks than
`midigenesis mgl validate`: it answers `ok: true` for a plan that the CLI refuses with exit 5 and that the compiler then
refuses. After this feature both entry points give the same verdict and the same diagnostics.

**Why this priority**: a contradictory "ok" wastes a turn for every model that follows the guide's validate-then-compile
loop, and is the major finding of the two.

**Independent Test**: `unit.r6_mcp_validate_matches_cli` runs every plan of the RP-178 MGL corpus and every guide example
through `midigenesis mgl validate` and through `mgl.validate` in both MCP hosts and compares the results.

**Acceptance Scenarios**:

1. **Given** a plan the CLI refuses at a compile stage (for example 16 tracks without CHANNEL, `mgl.arr.too_many_tracks`,
   CLI exit 5), **When** it is sent to `mgl.validate` in `midigenesis_mcp` and in `midigenesis_ws_mcp`, **Then** each answers
   `ok: false` with an error diagnostic `mgl.arr.too_many_tracks` at the same line as the CLI.
2. **Given** any plan of the corpus (the RP-178 mistake plans and the guide examples), **When** it is validated by the CLI and
   by both MCP hosts, **Then** `ok` is true exactly when the CLI exits 0, and the multiset of diagnostics (code, severity,
   line, column, message, hint) is identical.
3. **Given** a guide example that the CLI validates with compile-stage warnings (for example `mgl.compile.no_effect`,
   `mgl.compile.theme_loop`), **When** it is sent to `mgl.validate`, **Then** the same warnings are returned and `ok` stays
   true.
4. **Given** a plan with an unknown engine, **When** it is sent to `mgl.validate`, **Then** the diagnostic carries the same fix
   hint as the CLI (for example "did you mean bass_octave?").
5. **Given** a source the MCP transport cannot carry as plan text (empty, not valid UTF-8, or over the tool's size bound of
   262144 characters), **When** it is sent to `mgl.validate`, **Then** it never answers `ok: true`: empty and oversize
   sources are refused by the input schema (`isError`), not-valid-UTF-8 sources are refused or answered `ok: false`; for
   empty and not-valid-UTF-8 files the CLI also exits non-zero (negative case). The CLI's own file-size
   limit is separate, so an oversize but valid plan may pass the CLI.
6. **Given** an MCP client listing tools, **When** it reads the `mgl.validate` entry, **Then** its description says it runs
   the same checks as `midigenesis mgl validate`, including the compile stages, and the committed tool catalogue equals the
   generated one.

---

### User Story 2 - A pickup that sounds (Priority: P2)

A person or model writes `PICKUP 1/4` expecting an anacrusis. Today sections, themes and engines start at bar 1, so the
pickup bar stays silent without any diagnostic, and the model-reference `pickup_melody` example (the language description
sent to Claude and Qwen) puts its intended pickup note on the first downbeat. After this feature the reference shows the one
way to write pickup notes (a PATCH on bar 0), its example sounds a note inside the pickup, and the compiler and validator warn
when a plan sets PICKUP but nothing sounds in the pickup bar.

**Why this priority**: the reference example teaches every AI-written plan a wrong pattern; fixing it and warning on the
silent case closes F4-04 without changing the meaning of existing plans.

**Independent Test**: `core.r6_mgl_pickup_sounds` compiles the pickup example and pickup plans with and without bar-0 notes;
`docs.r6_model_reference_pickup` checks the published model reference.

**Acceptance Scenarios**:

1. **Given** the model-reference `pickup_melody` example, **When** it is compiled with any seed, **Then** at least one note
   starts inside the pickup (before the first downbeat of bar 1, which is the second bar of the file), and its first note
   starts before that downbeat.
2. **Given** a plan with `PICKUP 1/4` and no note written into bar 0, **When** it is validated (CLI or MCP) or compiled,
   **Then** a warning `mgl.compile.pickup_empty` names the silent pickup and hints at `PATCH TRACK <name> BAR 0 { NOTE ... AT
   BAR 0 BEAT ... }`; validation still succeeds (warning only, CLI exit 0, MCP `ok: true`).
3. **Given** a plan with `PICKUP 1/4` and a PATCH note in bar 0, **When** it is validated or compiled, **Then** no
   `mgl.compile.pickup_empty` warning appears and the compiled file has a note inside the pickup.
4. **Given** a plan without PICKUP, **When** it is validated or compiled, **Then** no `mgl.compile.pickup_empty` warning
   appears (negative case).
5. **Given** `docs/mgl/model-reference.md`, **When** the docs check runs, **Then** the file equals the generated reference,
   it states that pickup notes are written with `PATCH ... BAR 0`, and its `pickup_melody` example contains such a PATCH.

### Edge Cases

- Sources over the MCP size bound or empty are refused at the tool boundary; not-valid-UTF-8 sources are refused or
  answered `ok: false`; all count as "not ok" (User Story 1, scenario 5).
- More than 100 diagnostics: both entry points apply the same bound and cap marker.
- Canonical JSON plans: the MCP tool and the CLI load JSON plans with the same rules (first non-space character `{`).
- PICKUP whose bar-0 PATCH contains only non-note operations: still silent, still warned.
- A PATCH note in bar 0 that lies before the pickup starts is already an error (`mgl.time.before_start`); no extra warning.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: MCP `mgl.validate` in `midigenesis_mcp` and `midigenesis_ws_mcp` MUST run the same load and compile-stage
  checks as `midigenesis mgl validate` (load, semantic validation, timeline, arrangement, harmony, motifs and the
  compile-stage warnings) through one shared core entry.
- **FR-002**: MCP `mgl.validate` MUST return `ok: false` whenever `midigenesis mgl validate` on the same text exits non-zero
  (4 or 5), and `ok: true` whenever it exits 0.
- **FR-003**: Each MCP `mgl.validate` diagnostic MUST carry the same code, severity, line, column, message and path as the CLI
  and an optional `hint` field with the CLI's fix hint (additive output schema change; `mgl.format` diagnostics get the same
  optional field).
- **FR-004**: The `mgl.validate` tool description MUST say it runs the compile-stage checks (arrangement, channel budget,
  compile warnings), and the committed MCP tool catalogue (`docs/mcp/tool-catalog.md`) and the MCP interop catalogue golden
  MUST be regenerated to match.
- **FR-005**: The compiler and the validator (CLI, MCP, studio check) MUST warn `mgl.compile.pickup_empty` when a plan sets
  PICKUP and no NOTE is written into bar 0; the hint MUST name the `PATCH TRACK <name> BAR 0` form. Plans without PICKUP or
  with a bar-0 note MUST NOT get the warning. The warning MUST NOT change any exit code or `ok` value.
- **FR-006**: The `pickup_melody` example of the model reference MUST write its pickup note with a PATCH on bar 0 and a theme
  that starts on the downbeat, so the compiled example sounds a note inside the pickup; `docs/mgl/model-reference.md` MUST
  be regenerated and state that PATCH on bar 0 is the only way to sound a pickup; the coverage note for PICKUP MUST say the
  same.
- **FR-007**: Existing goldens or pinned hashes that change because of FR-005/FR-006 MUST be re-pinned through the MG-651
  goldens procedure (`scripts/update_goldens.py` with a reason) with every changed file listed; `governance.r6_pin_manifest`
  MUST stay green.
- **FR-008**: The only MGL language change is PICKUP placement as stated in FR-005 and FR-006 (pickup notes are placed with
  PATCH on bar 0, the silent pickup is warned): no new keyword, no change in where sections, themes or engines start, no
  change in compiled notes of any plan other than the edited reference example.
- **FR-009**: The checks run offline with zero outbound connections, no provider calls and 0 USD spend; `mg_core` stays
  Qt-free.

### Key Entities

- **Validation result**: verdict (`ok` / CLI exit), ordered list of diagnostics (code, severity, line, column, path, message,
  hint).
- **Parity corpus**: the RP-178 area-4 mistake plans and the guide examples copied as test fixtures under
  `tests/r6/mgl_parity/`.
- **Pickup**: the bar-0 anacrusis declared by `PICKUP <duration>`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the parity corpus, the MCP verdict (both hosts) equals the CLI verdict, and the diagnostic multisets
  are identical; today at least one plan (`huge_sections`) disagrees.
- **SC-002**: 0 plans in the corpus get `ok: true` over MCP while the CLI exits non-zero.
- **SC-003**: The compiled `pickup_melody` example has at least 1 note starting before the first downbeat; today it has 0.
- **SC-004**: 100% of PICKUP plans with no bar-0 note get exactly one `mgl.compile.pickup_empty` warning; 0 plans without
  PICKUP or with a bar-0 note get it.
- **SC-005**: The three named tests `unit.r6_mcp_validate_matches_cli`, `core.r6_mgl_pickup_sounds` and
  `docs.r6_model_reference_pickup` pass, and the full Release test suite stays green apart from the failures known on main.

## Assumptions

- The RP-178 corpus is copied from the research worktree's `out/rp178/area4/{err,ex}` into tracked fixtures; the 2.6 MB
  `huge_themes.mgl` limit plan is left out (it exceeds the MCP source bound and the repository size budget, and the MCP
  side refuses it at the tool boundary, which scenario 5 covers with a generated oversize source).
- "Agree on ok" for sources refused at the MCP tool boundary means both sides report not ok.
- The pickup is fixed by the documented alternative of the round plan (reference states PATCH on bar 0, compiler warns);
  letting a first-section THEME start in the pickup is a later language change with its own MG id.
- Offline only, 0 USD, no provider; no change to the ledger, the paper or evidence indexes by this feature.
