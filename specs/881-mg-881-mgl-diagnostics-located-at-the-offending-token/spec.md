# Feature Specification: MGL diagnostics located at the offending token

**Feature Branch**: `feat/mg-763-768-auto-cli-mglfix`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-881 (engineering amendment followups1206, no research id). Product finding of the MG-735 diagnostic-quality census (docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md): the harmony, time, patch, arrangement, motif and semantic stages locate most diagnostics at the start of the statement instead of the offending token. Census Q2 (locator inside or next to the seeded span) is 0.684 overall (2000/2925) and per stage harmony 0.000, time 0.125, patch 0.200, arrangement 0.250, motif 0.250, semantic 0.328. Each diagnostic of these stages carries the span of the token or argument that caused it (Qt-free core; the diagnostic code, message and hint stay as registered by MG-735, only the locator changes); the census is re-run and the report regenerated. Targets set from the census: overall Q2 at least 0.90; each of the six stages at least 0.80; no stage and no code below its census value; Q1, Q3 and Q4 not lower than in the census."

**Ledger scope**: Diagnostics of the harmony, time, patch, arrangement, motif and semantic stages on MGL text input point at the offending token; census re-run and report regenerated; registry unchanged; goldens change only in locator fields with a change note. Tests: `core.r6_mgl_diag_registry`, `core.r6_mgl_diag_quality`, `governance.r6_mgl_diag_registry_fresh`, `core.r6_mgl_diag_locators`. Predecessors: MG-735, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Does "next to" the offending token have its own rule, or the census rule? → A: The census rule (MG-735): same line, column from the start of the token before the span to the end of the token after it; the feature aims at the token itself and uses the adjacent keyword only where the statement grammar puts it there (FR-001; lead default, reversible).
- Q: Are warnings and notes in the targets? → A: No; they are located by the same rule but the targets and the no-regression rule cover error diagnostics, as the census tables do (FR-006, Edge Cases).
- Q: May census seeds or the scoring be changed to reach the targets? → A: No; seeds and scoring stay as MG-735 froze them (Assumptions).
- Q: Is a JSON-input diagnostic's pointer a locator field that may change? → A: No; JSON pointers stay byte-identical, only text line, column and offset change (FR-002, FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A diagnostic points at the word that is wrong (Priority: P1)

A person or an agent writes an MGL plan as text, and a later check (harmony, timing, patch, arrangement, motif or semantic) finds a mistake, for example an unknown engine name, a modulation bar outside the harmony or a tempo beat outside the bar. Today the line and column point at the start of the whole statement (`TRACK`, `HARMONY`, `TEMPO`), so the reader, or an agent repairing the plan, has to guess which word is wrong. After the change the line and column point at the offending word or number itself (or the keyword right next to it).

**Why this priority**: an agent repairs what the locator names; a statement-level locator makes repairs blind (the MG-735 census finding).

**Independent Test**: Feed a plan with one known mistake per code and compare the reported line and column with the position of the offending word.

**Acceptance Scenarios**:

1. **Given** `TRACK T { ENGINE bass_octav }`, **When** the plan is checked, **Then** `mgl.sem.unknown_engine` is reported at the column of `bass_octav`, not of `TRACK`.
2. **Given** `KEY C_MAJOR` and `HARMONY { C | F ; MODULATE A_MINOR AT BAR 9 }`, **When** checked, **Then** `mgl.harm.bar_range` is reported at the column of `9`.
3. **Given** `TEMPO 100 AT BAR 3 BEAT 5`, **When** checked, **Then** `mgl.time.beat_out_of_bar` is reported at the column of `5`.
4. **Given** a plan on several lines whose mistake is on the second line of a statement, **When** checked, **Then** the reported line is the line of the offending word.

---

### User Story 2 - The census shows the gain and nothing else moves (Priority: P1)

The engineering lead re-runs the MG-735 census after the change. The regenerated report shows Q2 at or above the targets, no stage and no code below its earlier value, and Q1, Q3 and Q4 unchanged or higher. The diagnostic registry (codes, messages, hints) is unchanged, and JSON-input diagnostics keep their JSON pointers.

**Why this priority**: the targets are the acceptance of the amendment; a locator change that alters codes or messages would break every consumer that matches on them.

**Independent Test**: Run the census in check mode and the registry freshness test; compare the report with the census values recorded in this spec.

**Acceptance Scenarios**:

1. **Given** the regenerated report, **When** read, **Then** overall error Q2 is at least 0.90 and each of the six stages is at least 0.80.
2. **Given** the per-code table, **When** compared with the census values, **Then** no code's Q2, Q1, Q3 or Q4 hit count is lower.
3. **Given** the registry freshness test, **When** it runs, **Then** it passes with no registry edit.
4. **Given** the same plan as JSON, **When** checked, **Then** each diagnostic carries the same code, message, hint and JSON pointer as before.

### Edge Cases

- A plan built from JSON or by code has no token positions: diagnostics keep their JSON pointer and any statement location they had; nothing is invented.
- A diagnostic whose cause is a whole statement or a group (for example a harmony that expands too far) points at the first token of that part, not at an arbitrary later word.
- A diagnostic about a name (an unknown parameter name) points at the name; one about a value (a parameter value that must be whole) points at the value.
- A cycle (tracks that follow each other, phrases that reference each other) points at the reference that closes the cycle in the reported statement.
- A code whose seeded span is a use in another statement than the one that reports it (`mgl.motif.too_deep`: the chain overflows in a phrase, the census marks the track that uses it) keeps its reporting statement; moving it would change what the diagnostic says, not only where it points.
- Warnings and notes are located by the same rule; they are listed apart in the census and are not part of the targets.
- Formatting, round-tripping and canonical JSON are not affected: token positions are never written to JSON or compared by document equality.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For MGL text input, every diagnostic of the harmony, time, patch, arrangement, motif and semantic stages MUST report the line and column of the token or argument that caused it, or the keyword adjacent to it, when the parser saw that token. Diagnostics of the other stages (lex, parse, schema, JSON schema, lint, migrate, transaction, decompile, limit) keep their current locations.
- **FR-002**: The diagnostic code, message, hint, severity and JSON pointer MUST stay as they are; only the line, column and offset change. The diagnostic registry MUST NOT change.
- **FR-003**: Token positions MUST be recorded by the parser for text input only, MUST NOT appear in the canonical JSON, the formatter output or document equality, and MUST NOT change any MGL grammar or version.
- **FR-004**: Where no token position is known (JSON input, documents built in code, positions of synthesized items), the existing location MUST be kept unchanged.
- **FR-005**: The MG-735 census MUST be re-run and docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md regenerated by its own `--write` mode, never by hand.
- **FR-006**: Targets on the regenerated census, error diagnostics: overall Q2 >= 0.90; Q2 of each of harmony, time, patch, arrangement, motif and semantic >= 0.80; for every stage and every code, Q1, Q2, Q3 and Q4 hits not lower than in the census (values in the Census baseline below).
- **FR-007**: Existing MGL diagnostic goldens MAY change only in their line, column or offset fields; each changed golden is listed in a change note in plan.md (file and reason).
- **FR-008**: A new test `core.r6_mgl_diag_locators` MUST check, for at least one seeded instance of every error code of the six stages (except `mgl.motif.too_deep`, see Edge Cases), that the reported location is inside or next to the offending span, and that the same plan as JSON keeps its JSON pointers; it MUST also fail if any stage's Q2 drops below its target.
- **FR-009**: The change MUST stay in the Qt-free core, offline, deterministic, with no provider, network or file access added.

### Census baseline (error Q2, hits/scored)

harmony 0/200, time 25/200, patch 25/125, arrangement 25/100, motif 50/200, semantic 110/335; overall 2000/2925 (0.684). Q1 3000/3000, Q3 1726/2020, Q4 2300/3000.

### Key Entities

- **Token position**: line, column and byte offset of a token the parser read, tied to the part of the plan it belongs to (the same part a JSON pointer names).
- **Census instance**: a seeded plan with one marked offending span and the code it must produce (MG-735).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Overall error Q2 >= 0.90 (at least 2633 of 2925) in the regenerated census.
- **SC-002**: Each of the six stages has error Q2 >= 0.80 (harmony >= 160/200, time >= 160/200, patch >= 100/125, arrangement >= 80/100, motif >= 160/200, semantic >= 268/335).
- **SC-003**: 0 stages and 0 codes with fewer Q1, Q2, Q3 or Q4 hits than the census baseline; 0 registry edits.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh|core\.r6_mgl_diag_locators)$"` passes, and the MGL suites (`mgl.*`, `cli.mgl_*`, `core.r6_mgl_*`) pass in the full Release ctest log.

## Assumptions

- The census seeds and scoring of MG-735 are fixed; this feature does not edit seeds or the scoring rule to reach the targets.
- The census scores the first diagnostic of the seeded code; that diagnostic is the one this feature relocates.
- Lead default (reversible): token positions are kept beside the plan as a side table keyed by the JSON pointer of the part they belong to, so stages that already compute JSON pointers can look them up.
