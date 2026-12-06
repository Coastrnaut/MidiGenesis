# Feature Specification: Agent-facing MGL studio commands and grammar bundle

**Feature Branch**: `feat/mg-759-751-relations-fixes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-751 (R6-173) Agent-facing MGL studio commands and grammar bundle: a `mgl` group in the studio command table (`grammar`, `diagnostics`, `fuzz`, `roundtrip`, `validate --fixes`, `repair --provider mock`), JSON in and out in the studio envelope with the studio exit classes only, batch mode through `studio run --script`, one read-only MCP tool `mgl_grammar`, and docs/mgl/README.md pointing to the bundle. Offline, 0 USD."

**Ledger scope**: as above. Acceptance: outputs byte-identical to the committed docs/mgl/grammar files; `--explain` covers every registered code; `fuzz --mode bytes` gives the same case results as the legacy `midigenesis mgl fuzz` on the same seed; `repair` refuses any provider other than mock (exit 7); the MCP tool is read-only and offline; every outcome maps to a studio exit class; no outbound connection; `ctest --preset windows-msvc-release -R "^(cli\.r6_mgl_grammar|cli\.r6_mgl_diagnostics_explain|cli\.r6_mgl_fuzz_modes|cli\.r6_mgl_repair_offline|mcp\.r6_mgl_grammar_tool)"` passes. Predecessors MG-656, MG-662, MG-724, MG-726, MG-734, MG-735, MG-750, MG-651, MG-652. Paper reasons C05-R1, C01-R2, C03-R3; theme T28.

## Clarifications

### Session 2026-12-06

- Q: What may the frozen mechanical repairer do at each information level? → A: `code`: only edits that need neither a location nor the offending text (insert a missing header, close an unclosed block at the end), else the document comes back unchanged; `locator`: additionally delete the whole line the diagnostic points at when the code is a duplicate or unknown statement; `hint`: additionally replace the offending quoted word with the hint's suggested name at its first occurrence (no location used); `fix`: apply the offered MG-750 fix. One diagnostic is repaired per turn (the first error) (FR-007).
- Q: How is a repair turn scored? → A: By error counts before and after: `repaired` (0 errors after), `improved` (fewer), `unchanged` (equal), `worse` (more); `not_applicable` when the plan has no error (FR-007).
- Q: What bounds the fuzz case count? → A: 1..5000 cases per call, default 200; outside the range exits 2 (FR-004).
- Q: What does `validate` print without `--fixes`? → A: The same diagnostics with the `fixes` field removed, so the default output is the pre-MG-750 diagnostic shape (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An agent reads the MGL grammar and the meaning of every diagnostic from one tool surface (Priority: P1)

A Claude Code session or an experiment script asks the studio for the MGL grammar (EBNF or JSON) and for the registry entry of a diagnostic code it received, so it can write valid MGL from the grammar and understand a refusal without reading source code.

**Why this priority**: C05-R1 says an agent writes valid plans from a published grammar; the grammar and registry files exist (MG-724, MG-735) but are reachable only through the legacy CLI or the repository.

**Independent Test**: `cli.r6_mgl_grammar` and `cli.r6_mgl_diagnostics_explain`.

**Acceptance Scenarios**:

1. **Given** the studio, **When** `studio mgl grammar --format ebnf --json` runs, **Then** the result carries the grammar text byte-identical to docs/mgl/grammar/mgl-1.ebnf and its sha256; with `--format json` the result carries the grammar JSON byte-identical to docs/mgl/grammar/mgl-1.grammar.json.
2. **Given** an unknown format (negative case), **When** `studio mgl grammar --format yaml` runs, **Then** it exits 2 (usage) naming the allowed formats.
3. **Given** the registry, **When** `studio mgl diagnostics --list --json` runs, **Then** it lists every registered code (the same set and order as docs/mgl/grammar/diagnostics.json).
4. **Given** any registered code, **When** `studio mgl diagnostics --explain <code> --json` runs, **Then** it returns the code's registry entry (stage, severity, hint flag, rule, template, example or unreachable note) and whether a machine-applicable fix exists for it (MG-750); every registered code is explained.
5. **Given** an unregistered code (negative case), **When** `--explain` runs, **Then** it exits 2 with the nearest registered code as a suggestion.

---

### User Story 2 - Experiments run the MGL robustness instruments through the studio (Priority: P1)

An experiment runs the fuzzers, the round-trip property check and validation with fixes through `midigenesis_ws studio mgl ...`, in one JSON envelope, alone or in a `studio run --script` batch, and gets verdicts as JSON outcomes, never as new exit codes.

**Why this priority**: C01-R2 and C03-R3 need every instrument of an experiment on one recorded surface.

**Independent Test**: `cli.r6_mgl_fuzz_modes`.

**Acceptance Scenarios**:

1. **Given** a seed and a case count, **When** `studio mgl fuzz --mode bytes --seed S --cases N --json` runs, **Then** the case results (cases, parsed, compiled, refused and the finding count, every field the legacy report prints) are identical to those of the legacy `midigenesis mgl fuzz` on the same seed, seed file and count, and each finding is listed with its kind, stage and case index.
2. **Given** a seed, **When** `studio mgl fuzz --mode grammar` and `--mode uniform` run, **Then** each returns per-mode counts (cases, accepted, refused with a diagnostic, crashes = 0) deterministically for the seed.
3. **Given** an MGL file, **When** `studio mgl roundtrip --mgl FILE --json` runs, **Then** the result lists the five properties (P1..P5) each with `holds`, `fails` or `skipped` and a reason; a failing property is an `outcome`, the exit code stays 0.
4. **Given** an MGL file with a fixable diagnostic, **When** `studio mgl validate --mgl FILE --fixes --json` runs, **Then** the diagnostics carry the MG-750 `fixes` fields; without `--fixes` they do not; an invalid plan exits 5 (validation) or 4 (parse).
5. **Given** a script of several `mgl` commands, **When** `studio run --script` runs it, **Then** each step's result and exit class are recorded in the run manifest as for any other studio command.

---

### User Story 3 - One offline repair turn at a chosen information level (Priority: P2)

An experiment measures how much the information given with a refusal helps a repair: it sends a refused document and its diagnostics, reduced to the chosen information level (code only; code and location; code, location and hint; or the full fix), to a frozen mechanical repairer behind the mock provider, then validates and scores the reply.

**Why this priority**: the information-level comparison is the paper's repair instrument; it must run offline and never reach a live provider.

**Independent Test**: `cli.r6_mgl_repair_offline`.

**Acceptance Scenarios**:

1. **Given** a refused plan, **When** `studio mgl repair --mgl FILE --provider mock --info fix --json` runs, **Then** the result records the information level, the diagnostics sent, the reply, the reply's validation and the score (errors before, errors after, `outcome` repaired | improved | unchanged | worse), labelled `mock`, 0 USD.
2. **Given** the same plan at each information level, **When** repair runs, **Then** each level gives a deterministic result, and a level never uses information above it (the code-only level gets no location, hint or fix).
3. **Given** `--provider` naming anything other than `mock` (negative case), **When** repair runs, **Then** it exits 7 (refused) and makes no provider call or outbound connection.
4. **Given** a plan without errors, **When** repair runs, **Then** the outcome is `not_applicable` and no repair turn is made.

---

### User Story 4 - The grammar through MCP (Priority: P2)

A Claude Code session connected over MCP calls the read-only tool `mgl_grammar` to get the grammar JSON, or the registry entry of a code.

**Why this priority**: sessions that only speak MCP need the same bundle.

**Independent Test**: `mcp.r6_mgl_grammar_tool`.

**Acceptance Scenarios**:

1. **Given** the MCP server, **When** `mgl_grammar` is called without a code, **Then** it returns the grammar JSON byte-identical to docs/mgl/grammar/mgl-1.grammar.json.
2. **Given** a registered code, **When** `mgl_grammar` is called with it, **Then** it returns that code's registry entry; an unknown code returns a tool error, not a protocol error.
3. **Given** the tool definition, **When** listed, **Then** it is annotated read-only and offline, and no in-app role subset changes (each stays at 20 tools or fewer).

### Edge Cases

- A grammar file changed in the repository without regenerating: the studio output follows the generator, and the existing grammar freshness test reports the stale file (no second source of truth).
- `fuzz` with a case count outside 1..5000: exit 2 (usage) naming the bound.
- `roundtrip` on a file that does not parse: exit 4, no property results.
- `repair` on a parse failure: the repair turn runs (the reply may parse); the score compares error counts.
- `diagnostics --explain` of a code marked unreachable: the entry carries the unreachable note.
- Output larger than the envelope limit: none of these outputs exceeds it (the grammar JSON is the largest).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST offer the group `mgl` with the verbs `grammar`, `diagnostics`, `fuzz`, `roundtrip`, `validate` and `repair`, each catalogued in the studio command table with its options, exit codes and side effect (all read-only; none writes the workspace).
- **FR-002**: `grammar --format ebnf|json` MUST return the generated grammar byte-identical to the committed docs/mgl/grammar files and its sha256.
- **FR-003**: `diagnostics --list` MUST list every registered code; `--explain <code>` MUST return the registry entry of every registered code plus whether a machine-applicable fix exists; an unknown code exits 2 with the nearest registered code.
- **FR-004**: `fuzz --mode grammar|uniform|bytes --seed S --cases N` (N in 1..5000, default 200) MUST run the existing generators and harnesses; for `bytes` N is the number of mutated cases and the results MUST be identical to the legacy `midigenesis mgl fuzz` on the same seed, seed file and count in every field the legacy report prints (cases, parsed, compiled, refused, the finding count), and the result MUST also list each finding's kind, stage and case index from the same fuzzer run; for `grammar` and `uniform` N caps the valid generated cases (each production at least once where reachable) and the 10 invalid mutation classes run once each.
- **FR-005**: `roundtrip --mgl FILE` MUST report the five round-trip properties of MG-734 for that file; property failures are outcomes, not exit codes.
- **FR-006**: `validate --mgl FILE [--fixes]` MUST return the validation diagnostics, with the MG-750 fix fields only when `--fixes` is given.
- **FR-007**: `repair --mgl FILE --provider mock --info code|locator|hint|fix` MUST run one offline repair turn through the frozen mechanical repairer behind the mock provider: the diagnostics are reduced to the information level, the reply is validated and scored (repaired, improved, unchanged, worse; not_applicable without errors) and labelled `provider_class: mock` with cost 0 USD, so it is never counted as a real model; the repairer rules per level are those of the Clarifications; any other provider value exits 7 with no provider call.
- **FR-008**: Every command MUST use the studio JSON envelope and only the studio exit classes (0, 2, 3, 4, 5, 7, 8, 9, 10); verdicts are `outcome` fields.
- **FR-009**: Every `mgl` command MUST run inside `studio run --script` batches with its result recorded in the run manifest.
- **FR-010**: The MCP server MUST offer one read-only offline tool `mgl_grammar` (grammar JSON, or one code's registry entry; an unknown code is a tool error naming the nearest code). It is not added to the in-app role subsets, which stay unchanged at 20 tools or fewer.
- **FR-011**: docs/mgl/README.md MUST point to the grammar bundle (EBNF, grammar JSON, diagnostic registry) and to the studio and MCP commands that serve it.
- **FR-012**: Offline only: zero outbound connections, 0 USD; no live provider is reachable from these commands.

### Key Entities

- **Grammar bundle**: the EBNF text, the grammar JSON and the diagnostic registry, each with its sha256.
- **Repair turn**: plan, information level, diagnostics sent, reply, reply validation, score and outcome.
- **Fuzz run**: mode, seed, case count, per-case results and per-mode counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The grammar outputs are byte-identical to the committed bundle files (2 of 2 formats).
- **SC-002**: 100% of registered diagnostic codes are explained.
- **SC-003**: `fuzz --mode bytes` matches the legacy fuzz case for case on the tested seed (100% equal results).
- **SC-004**: `repair` with a non-mock provider is refused in 100% of tries with exit 7 and 0 provider calls.
- **SC-005**: 0 outbound connections and 0 USD across all five tests.
- **SC-006**: Every exit code observed in the tests is one of the studio exit classes.

## Assumptions

- The grammar files, the diagnostic registry (MG-724, MG-735), the sentence generator and fuzz harness (MG-726), the round-trip checker (MG-734), the MG-166 byte fuzzer and the MG-750 fixes already exist in the core and are reused unchanged.
- The "frozen mechanical repairer" is a deterministic rule set defined in the plan that uses only the information of the chosen level; it is scripted as the mock provider's reply, so no model is involved.
- The R6-061 studio exit classes and envelope are the MG-662 ones.
