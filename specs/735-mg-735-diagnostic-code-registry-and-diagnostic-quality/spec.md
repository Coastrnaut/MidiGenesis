# Feature Specification: Diagnostic code registry and diagnostic-quality census

**Feature Branch**: `feat/mg-682-735-mgl-quality`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-735 (R6-169), preamble S1. Diagnostic code registry and diagnostic-quality census. Why: theme T28 (MGL language robustness and formal semantics); informs paper reasons C05-R3, C06-R1, C02-R4 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: every MGL error has a registered code and a measured share of located, hinted diagnostics, so 'fix hints' in C05-R3 is a number (C05-R3, C06-R1). Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; Becker et al. 2019, doi:10.1145/3344429.3372508. Acceptance scenarios: Every code emitted anywhere in src/mgl is in the registry (source scan); every registered code has a seed or an `unreachable` note; the census reports Q1..Q4 rates per code and per stage with Wilson intervals; tests named here pass. Failure that must be detectable: A code is emitted that the registry lacks, or Q2 is scored without a seeded span."

**Ledger scope**: A generated registry of every MGL diagnostic code (lex, parse, schema, semantic, lint, compile, patch, transaction): code, severity, stage, message template, whether a hint is emitted, the grammar production or rule it belongs to, and a seeded example; a census that seeds each code at least 25 times (R6-167 invalid mode plus hand-written seeds for codes the generator cannot reach) and scores every produced error on four quality fields: Q1 stable registered code, Q2 locator inside or adjacent to the seeded span, Q3 message names the offending token or value, Q4 non-empty hint; codes that no seed reaches are listed as unreachable or dead. Acceptance: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_diag_registry|core\.r6_mgl_diag_quality|governance\.r6_mgl_diag_registry_fresh)"` passes. Predecessors MG-726, MG-651, MG-652.

## Clarifications

### Session 2026-12-05

- Q: How is Q3 scored? → A: Mechanical: the offending token text or value appears in the message; no judgement (FR-005).
- Q: What locator tolerance does Q2 use? → A: Same line and within the seeded token span, or one token before or after; JSON pointer equal or a prefix (FR-005).
- Q: Does this feature add missing hints? → A: Not here; a later feature of this phase adds machine-applicable fixes for the most frequent codes (FR-009, Assumptions).
- Q: How are warnings and notes scored? → A: Scored separately; the primary rates cover errors only (FR-006, User Story 2 scenario 4).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-009).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every emitted MGL diagnostic code is registered (Priority: P1)

A person or agent who receives an MGL diagnostic (from `midigenesis mgl validate`, the MCP `mgl_validate` tool or the studio) can look its code up in one published registry (`docs/mgl/grammar/diagnostics.json`) and find its stage, severity, message template, whether a hint is given, the grammar production or rule it belongs to and a seeded example input. A source scan guarantees that no code is emitted that the registry lacks.

**Why this priority**: C05-R3 and C06-R1 rest on diagnostics having stable, documented codes; an unregistered code is an undocumented failure mode.

**Independent Test**: `core.r6_mgl_diag_registry`.

**Acceptance Scenarios**:

1. **Given** the MGL sources, **When** the registry check scans every diagnostic code literal in them, **Then** every scanned code is in the registry, and every registry entry names a stage, a severity, a message template, a hint flag and a production or rule.
2. **Given** a planted source text that emits a code missing from the registry (negative case, in memory), **When** the scan runs on it, **Then** the check reports that code by name as unregistered and fails.
3. **Given** the registry, **When** each entry is read, **Then** it has either a seed (an example input that produces the code) or an `unreachable` note with a reason; an entry with neither fails the check.
4. **Given** a registry entry whose stage is not one of the documented stages or a duplicate code (negative cases, in memory), **When** the check runs, **Then** it fails naming the entry.

---

### User Story 2 - Diagnostic quality is a measured number (Priority: P1)

An experiment runner reads a census table that, for every seeded code, says how many seeded instances produced the code and, for the errors produced, the share with a registered code (Q1), a locator inside or adjacent to the seeded span (Q2), a message that names the offending token or value (Q3) and a non-empty hint (Q4), each with a 95% Wilson interval, per code and per stage.

**Why this priority**: the paper's statement about "fix hints" (C05-R3) needs a rate with an interval, not an assertion.

**Independent Test**: `core.r6_mgl_diag_quality`.

**Acceptance Scenarios**:

1. **Given** the seed set, **When** the census runs, **Then** every seeded code is seeded at least 25 times (generated invalid cases from the grammar fuzzer plus hand-written seeds) and the census reports, per code and per stage, the number of seeded instances, the number that produced the code, and Q1..Q4 rates with Wilson 95% intervals.
2. **Given** a seed without a marked span (negative case), **When** the census scores it, **Then** Q2 is not scored for it (it counts in the Q2 "not scored" column, never as a hit or a miss) and the census reports the seed as malformed.
3. **Given** a seed whose expected code is not produced (negative case), **When** the census runs, **Then** the instance counts as "not reached" for that code and no Q field is scored on another code's diagnostic.
4. **Given** warnings and notes, **When** the census scores them, **Then** they are reported in a separate block; the primary Q1..Q4 rates cover errors only.
5. **Given** the same seed set twice, **When** the census runs, **Then** the report and the generated table are byte-identical.

---

### User Story 3 - The published registry and table stay fresh (Priority: P2)

A maintainer who adds or changes a diagnostic code is told at once when the committed registry file or census table no longer matches the code, and how to regenerate it.

**Why this priority**: a stale registry would silently reintroduce unregistered codes.

**Independent Test**: `governance.r6_mgl_diag_registry_fresh` (registry file) and `core.r6_mgl_diag_quality` (census table).

**Acceptance Scenarios**:

1. **Given** the committed `docs/mgl/grammar/diagnostics.json`, **When** the freshness check regenerates the registry, **Then** both are byte-identical.
2. **Given** a one-byte difference planted in memory (negative case), **When** the check compares, **Then** it fails and prints the regeneration command.
3. **Given** the committed census table `docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md`, **When** the census test regenerates it, **Then** both are byte-identical; a stale table fails with the regeneration command.

### Edge Cases

- A code literal that is a prefix (ends in `.`) or a non-diagnostic key (compiler metadata keys) is not a diagnostic code; the scan lists the exclusions by name with a reason, so an exclusion is never silent.
- A code reachable only from input outside the census reach (a MIDI file for decompile, a workspace project for transactions, resource limits) gets an `unreachable` note with the reason instead of a seed.
- A seed that produces the code fewer than 25 times because some variants do not reach it: the shortfall is reported per code; the test fails only if a seeded code reaches fewer than 25 instances in total.
- `mgl.too_many_diagnostics` is reached by a seed that produces more than the diagnostic limit.
- An out-of-range tempo is reported as `mgl.sem.range`; `mgl.time.tempo_range` is only reachable through the timeline builder with a semantic-valid document and is seeded or noted accordingly (MG-726 note).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST keep one registry of MGL diagnostic codes covering the stages lex, parse, schema (MGL JSON), jsonschema, semantic, time, motif, harmony, arrangement, lint, compile, patch, format, migrate, decompile, transaction, value (internal value-parse results that callers wrap) and limit (the bounded-collector codes); each entry holds code, stage, severity, message template, hint flag (always, sometimes, never), production or rule, and either a seed example or an `unreachable` note with a reason.
- **FR-002**: The published registry `docs/mgl/grammar/diagnostics.json` MUST be generated from the registry and the seed set (deterministic, sorted by code, LF line ends).
- **FR-003**: A source scan MUST collect every diagnostic code literal (`mgl.*` and `lint.*`) in the MGL sources and fail on any code not in the registry; prefixes and the named non-diagnostic keys are listed exclusions; a planted unregistered code MUST be detected.
- **FR-004**: The census MUST seed every code that has a seed at least 25 times, combining the R6-167 invalid-mode cases (their labelled expected code and line range) and hand-written seeds with a marked offending span, varied deterministically.
- **FR-005**: For every produced diagnostic whose code is the seeded code, the census MUST score Q1 (code registered), Q2 (text: same line as the seeded span and the column within the span or one token before or after; JSON: pointer equal to the seeded pointer or a prefix of it), Q3 (the message contains the offending token text or value; mechanical substring test), Q4 (hint non-empty). Q2 is scored only when the seed carries a span; Q3 only when the seed names the offending text.
- **FR-006**: The census MUST report, per code and per stage, seeded instances, reached instances and Q1..Q4 hits, scored counts and Wilson 95% intervals; errors in the primary block, warnings and notes in a separate block; and list the codes with an `unreachable` note and any registered code that no seed reaches (dead or unreached).
- **FR-007**: The census MUST check that the registry's hint flag agrees with the observation (always: every reached instance has a hint; never: none has) and report disagreements as failures.
- **FR-008**: The census report and the generated table MUST be deterministic for the same seed set.
- **FR-009**: The feature MUST stay offline (zero outbound connections, 0 USD), add no new exit code and change no existing diagnostic code, message or hint; the registry code lives in the Qt-free core; the generated files hold only registry metadata and hand-written seed inputs (no credentials, user paths or private data).

### Key Entities

- **Registry entry**: code, stage, severity, message template, hint flag, production or rule, seed or `unreachable` note.
- **Seed**: expected code, input kind (MGL text or JSON, MGL JSON value for the schema validator, migration JSON, transaction JSON, format input, MIDI bytes), input template with a marked offending span or pointer, and a deterministic variant generator giving at least 25 instances.
- **Census record**: code, stage, seeded, reached, per-Q hits and scored counts, intervals.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of diagnostic code literals in the MGL sources are registered (0 unregistered codes in the scan).
- **SC-002**: 100% of registry entries have a seed or an `unreachable` note with a reason.
- **SC-003**: Every seeded code is reached by at least 25 seeded instances.
- **SC-004**: The census table gives Q1..Q4 rates with 95% Wilson intervals for every reached code and every stage.
- **SC-005**: Rerunning the census gives a byte-identical table; the committed registry file and table equal the regenerated ones.

## Assumptions

- Scope of the scan is the MGL module sources; codes produced elsewhere (workspace, CLI, MCP wrappers) are outside this feature.
- Adding missing hints or messages is out of scope (a later feature adds machine-applicable fixes); this feature measures.
- The census is a description, not a contrast: it moves no claim reason.
