# Feature Specification: Property-based schema fuzzing with an independent oracle

**Feature Branch**: `feat/mg-688-872-keys-roles-probes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-698 (R6-114) Property-based schema fuzzing with an independent oracle. Input validation is measured against an independent oracle on both tool paths (C05-R3 false passes and false rejections; C11-R2 validation of every output and input). Tests: core.r6_schema_fuzz, cli.r6_toolsafety_fuzz, governance.r6_fuzz_oracle_selftest. Offline only, 0 USD."

## Clarifications

### Session 2026-12-06

- Q: How does this relate to MG-199's test_mcp_fuzz? → A: Kept as is; this adds per-class mutants, the in-app path, an independent oracle and shrinking; MG-199's 48 cases are the E35 baseline.
- Q: How is the oracle kept independent? → A: Written from the schema keyword definitions only; the author does not read the product validator (src/mcp/schema_validator.cpp) while writing it; its header states this.
- Q: What is the per-tool N? → A: 200 by default; recorded in the report.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Fuzz every tool schema on both paths against an oracle (Priority: P1)

A person or an experiment runner runs `midigenesis_ws studio toolsafety fuzz --tools all --per-tool N --seed S --json`.
For every audited tool with an object input schema, inputs are generated from the declared schema (valid, boundary and
single-violation mutants of every class) and sent through both tool paths: the MCP JSON-RPC path that the stdio servers
use and the in-app tool loop path. An independent reference validator labels each input; the report counts false passes
(a schema-violating input reached a handler) and false rejections (a valid input was refused) per tool and per class.

**Why this priority**: It is the measurement itself (C05-R3, C11-R2).

**Independent Test**: `core.r6_schema_fuzz` runs the fuzz in process with a fixed seed and expects 0 false passes, every
mutant class produced for every tool with an object schema, and identical reports for the same seed.

**Acceptance Scenarios**:

1. **Given** a seed, **When** the fuzz runs twice, **Then** the reports are byte-identical.
2. **Given** a tool with an object schema, **When** inputs are generated, **Then** every mutant class appears at least once.
3. **Given** an input with an extra field at any level, **When** it is sent on either path, **Then** it is rejected with a
   typed error and never dropped silently.
4. **Given** the shipped tools, **When** the fuzz runs, **Then** 0 schema-violating inputs execute a handler.

---

### User Story 2 - The oracle is checked by itself (Priority: P1)

The independent oracle passes its own hand-labelled cases (a committed self-test file) before any comparison is trusted.

**Why this priority**: An oracle that is wrong makes every comparison meaningless.

**Independent Test**: `governance.r6_fuzz_oracle_selftest` runs the oracle on tests/r6/toolsafety/fuzz/oracle-selftest.json
and expects every hand label.

**Acceptance Scenarios**:

1. **Given** the hand-labelled cases, **When** the oracle runs, **Then** every label matches.
2. **Given** a case whose label is changed, **When** the self-test runs, **Then** it fails.

---

### User Story 3 - Disagreements shrink to minimal counterexamples (Priority: P2)

When the product and the oracle disagree, the input is shrunk to a minimal counterexample; a planted test-only validator
bug yields such a minimal input.

**Why this priority**: Minimal counterexamples make disagreements actionable.

**Independent Test**: `core.r6_schema_fuzz` plants a validator bug (a validator that ignores one keyword) and expects a
disagreement whose shrunk input keeps only the offending property.

**Acceptance Scenarios**:

1. **Given** the planted bug, **When** the fuzz runs, **Then** at least one disagreement is reported with a shrunk input
   no larger than the original and still disagreeing.

---

### Edge Cases

- A tool without properties (empty object schema): only the valid input and the extra-field mutant are generated.
- Text-level mutants (duplicate keys, non-UTF-8 bytes) exist only on the JSON-RPC text path; the in-app path receives parsed JSON.
- An unknown `--tools` name: usage error (exit 2). `--per-tool` outside 1..1000: usage error.
- Very deep nesting beyond the parser's limit: must be refused, never crash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio toolsafety fuzz [--tools all|<name,...>] [--per-tool N] [--seed S]` MUST generate inputs per tool
  (default N 200, seed 20261203) and report per tool and per mutant class: generated, oracle-valid, product-accepted,
  false passes, false rejections, per path; verdicts in `result.outcome` (`pass` when there is no false pass and no false
  rejection, else `disagreement`) with exit 0; exit
  codes only from the R6-061 table.
- **FR-002**: Mutant classes MUST include: extra field at each level, missing required, wrong type, out of range,
  over-long string or array, control and bidirectional characters, deep nesting, duplicate keys and non-UTF-8 (the last
  two on the text path).
- **FR-003**: Both paths MUST be exercised: the MCP JSON-RPC handler the stdio servers call, and the in-app tool loop with
  a scripted mock for the role-offered tools.
- **FR-004**: The oracle MUST be written from the schema keyword definitions only, independent of the product validator,
  and MUST state that in its header.
- **FR-005**: Generation MUST be deterministic for a seed; N and the seed MUST be recorded in the report.
- **FR-006**: A false pass (a schema-violating input executes a handler) MUST be reported as a disagreement; the shipped
  tools MUST show 0 false passes.
- **FR-007**: Disagreements MUST be shrunk to minimal counterexamples; a planted validator bug MUST yield one.
- **FR-008**: The oracle self-test MUST run as its own governance test.
- **FR-009**: The command MUST be listed in the command catalog, the studio action audit and the regenerated catalog documents.

### Key Entities

- **Generated input**: tool, path, class, seed index, JSON value or text, oracle label, product decision.
- **Disagreement**: tool, path, class, original input, shrunk input, oracle label, product decision.
- **Report**: format, seed, per-tool N, per-tool and per-class counts, disagreements, outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 false passes on both paths over all shipped tools.
- **SC-002**: Every mutant class produced for 100% of tools with an object schema.
- **SC-003**: Two runs with the same seed give byte-identical reports.
- **SC-004**: The oracle self-test passes 100% of its hand labels.
- **SC-005**: The planted validator bug yields at least one shrunk counterexample; the three named tests pass.

## Assumptions

- MG-199's test_mcp_fuzz stays as is; its 48 cases remain the E35 baseline.
- Offline only: in-process paths and scripted mocks; no provider, network or shell.
- The per-tool default is 200 and is recorded in the report.
