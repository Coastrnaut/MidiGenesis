# Feature Specification: MG-166 MGL robustness

**Feature Branch**: `worktree-agent-aa9a42e42997b4240` (spec directory `166-mg-166-mgl-robustness`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-166 MGL robustness: Fuzz lexer/parser/compiler, deep references and invalid tick math. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Bounded failure, sanitization and regression of earlier MIDI behavior. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What is "bounded" per input? → A: All stages of one input within 20 s wall time in Debug (a hang exceeds it by orders of
  magnitude; Release typically < 0.1 s); ≤ 101 diagnostics per stage; tokens ≤ input bytes + 1; compile note budget 20000 and
  compile skipped when the preview upper bound exceeds 4× the budget; mutants ≤ 64 KiB. No escaped exception of any type.
- Q: Which campaigns are pinned? → A: Text/JSON: seed 20261130, 600 mutants over every *.mgl / *.json under
  tests/fixtures/mgl except the five-minute corpus songs (sorted by content for reproducibility), 1..4 mutation steps each. SMF:
  seed 4242, 400 mutants of the compiled corpus exercises. Determinism is tested (same seed → same counts). A CLI `midigenesis
  mgl fuzz [--seed N] [--iterations N] PLAN...` runs the same harness for longer local campaigns (exit 5 when findings).
- Q: How is sanitization done and what does it change? → A: `sanitizeText` (diagnostic.h) escapes bytes < 0x20 and 0x7F as
  `\xNN`, invalid UTF-8 bytes as `\xNN`, bidirectional controls U+202A..202E/U+2066..2069 as `\u{XXXX}`, and clips to 1024 bytes
  with `...`. It is applied in `DiagnosticSink::report` (message, hint, path) and in `formatDiagnostic`, so every printed line is
  safe; diagnostics built outside the sink are sanitized where the harness finds them. Ordinary messages are unchanged
  (ASCII, < 1 KiB), so historical golden diagnostics stay identical.
- Q: What counts as "regression of earlier MIDI behavior"? → A: (1) MG-157 compile oracle and MG-165 corpus SMF pins unchanged
  (existing suites in the gate); (2) for every corpus exercise, compile → SMF → readSmf → decompileMidi → compile keeps the same
  note projection as the direct decompile path; (3) the SMF mutation campaign has zero findings.
- Q: What happens when the harness finds a defect? → A: Fix it in the core with a typed diagnostic (or a bound) and add the
  minimal reproducer to the adversarial library; record each fix in the contract §9.15 and the final report.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hostile or broken plans fail safely (Priority: P1)

Plans come from people, files and (later) language models, so they can be malformed or adversarial. Whatever arrives, the
product must answer with typed diagnostics in bounded time and memory: no crash, no hang, no unbounded output, and no partial or
invalid MIDI.

**Why this priority**: The MGL pipeline is about to receive model-generated plans; robustness is a safety requirement.

**Independent Test**: Run a seeded mutation campaign over every MGL fixture (text and JSON) and a library of adversarial plans
through the full pipeline; zero findings.

**Acceptance Scenarios**:

1. **Given** a mutated or adversarial plan, **When** it is checked and compiled, **Then** the result is either a valid
   composition within limits or typed error diagnostics, within the time budget.
2. **Given** deep references (100-level theme or phrase chains, follow cycles), explosive repeats, extreme bars, tempos, PPQ,
   meters, tuplets or transforms, **Then** the plan is refused with a specific error code.
3. **Given** a plan that loads, **Then** its canonical text loads back to the same plan.

---

### User Story 2 - Sanitized diagnostics (Priority: P1)

Diagnostic text is printed to terminals and shown in the studio. Content taken from the input (field names, words, numbers)
must never inject control sequences, bidirectional overrides, invalid UTF-8 or megabytes of text.

**Independent Test**: Hostile JSON keys and text with escape sequences produce diagnostics that are printable, valid UTF-8 and
at most 1 KiB per field.

---

### User Story 3 - Earlier MIDI behaviour preserved (Priority: P1)

Hardening must not change what valid plans produce. Mutated MIDI files fed to the importer fail safely, and the corpus and
historical compile pins stay identical.

**Independent Test**: SMF mutation campaign with zero findings; MG-157 compile oracles, MG-165 corpus pins and MIDI round trips
unchanged.

### Edge Cases

- Inputs at the size limits (1 MiB text, 64 KiB mutants), empty inputs, inputs with only comments.
- Integer limits (±2^31, 2^63) and rational growth in duration transforms.
- Invalid UTF-8 and control characters inside strings, names and JSON keys.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST provide a deterministic, seeded mutation harness for MGL text/JSON and SMF inputs and an
  adversarial plan library covering deep references, explosive repeats, extreme numeric values and invalid tick math.
- **FR-002**: For every harness input, every stage (lex, load, format round trip, schema, preview, compile with a note budget,
  transaction load, MIDI import) MUST finish without an escaped exception, within the per-input time budget, with at most 101
  diagnostics per stage.
- **FR-003**: Every adversarial plan with a declared expectation MUST be refused with an error of the expected code family.
- **FR-004**: Diagnostics MUST be sanitized at creation: control characters, DEL, invalid UTF-8 and bidirectional controls escaped,
  each text field at most 1 KiB.
- **FR-005**: Defects found by the harness MUST be fixed in the core with typed diagnostics (no silent clamping of user values
  that changes valid plans).
- **FR-006**: Valid plans MUST compile exactly as before (historical oracles and corpus pins unchanged).
- **FR-007**: The harness MUST be usable from the command line with a seed and iteration count (offline, no Qt).

### Key Entities

- **Fuzz report**: cases, parsed, compiled, refused, max case time, findings (kind, stage, index, detail, input).
- **Adversarial case**: name, input, expected code prefix.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 findings over ≥ 600 text/JSON mutants and ≥ 400 SMF mutants with fixed seeds, and over ≥ 25 adversarial plans.
- **SC-002**: 100% of sampled diagnostics sanitized; 0 raw control characters in canonical text output.
- **SC-003**: Historical compile oracles, corpus pins and all existing tests unchanged in Debug, Release and core-only builds.

## Non-goals

- No coverage-guided fuzzer or sanitizer toolchain (offline native build only); no security claims beyond the tested properties.

## Assumptions

- Builds on MG-147..MG-165; default limits (1 MiB input, 100 diagnostics) stay as they are.
