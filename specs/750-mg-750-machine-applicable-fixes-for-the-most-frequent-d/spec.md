# Feature Specification: Machine-applicable fixes for the most frequent MGL diagnostics

**Feature Branch**: `feat/mg-759-751-relations-fixes`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-750 (R6-170) Machine-applicable fixes for the most frequent diagnostics. Add an optional structured fix to a diagnostic (zero or more text edits: byte span plus replacement, or JSON pointer plus value, with a one-line rationale) and implement fixes for at least the 12 codes ranked highest by the R6-172 taxonomy and the R6-169 census (for example nearest-name suggestions for undeclared references and duplicate names, closing an unclosed block, clamping a value into its range, reassigning a free MIDI channel); fixes are offered, never applied automatically; applying a fix must yield a document without that diagnostic and with no new error, checked for every offered fix in the test; `midigenesis mgl validate --json`, the MCP `mgl_validate` result and the studio validation output carry the fix fields additively from one shared serialiser. Paper reasons C06-R1, C05-R3, C02-R4; theme T28. Offline, 0 USD."

**Ledger scope**: as above. Acceptance: for each of the 12+ codes, at least 95% of seeded instances receive a fix and applying it removes the diagnostic without introducing a new error; existing diagnostic text and codes are unchanged (golden test); the JSON output adds fields only; `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_fixits|core\.r6_mgl_fixits_no_new_errors|cli\.r6_mgl_validate_fix_json)"` passes. Predecessors MG-735, MG-727, MG-739, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: What closeness rule decides whether a nearest-name fix is offered? → A: The product's one nearest-name rule (the one the existing "did you mean" hints use): case-insensitive edit distance at most max(2, floor(length / 3)); ties broken by lexical candidate order (FR-007; aligned at plan time).
- Q: What are text edit offsets measured in? → A: UTF-8 byte offsets into the exact input text (BOM included), half-open [start, end) (FR-001).
- Q: How many fixes does one diagnostic offer? → A: At most one (the best candidate); the field stays an array for later fixers (FR-001).
- Q: What is the seeded set per code? → A: At least 20 plans per covered code: the MG-735 registry example plus generated variants at fixed seeds, stored as a committed fixture (FR-004).
- Q: Which studio output is "the studio validation output"? → A: The diagnostics of the studio plan commands (`studio plan show` / `studio plan lint` checks, sources `parse` and `validation`) (FR-006).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused plan comes back with a fix the author can apply (Priority: P1)

A person, Claude Code session or in-app model writes an MGL plan that is refused with one of the frequent diagnostics (for example a misspelt engine name, an undeclared theme, a duplicate section name or an unclosed block). The diagnostic now carries a structured fix: the exact edit (where in the text and what to put there) and a one-line rationale. The author, or a repair turn, applies it and the plan passes that check.

**Why this priority**: C06-R1 and C05-R3 say the language gives errors a writer can act on; the MG-739 taxonomy shows repair turns spend most of their effort on a handful of codes.

**Independent Test**: `core.r6_mgl_fixits`.

**Acceptance Scenarios**:

1. **Given** a seeded plan with a misspelt engine (`ENGINE bass_octav`), **When** it is validated, **Then** the `mgl.sem.unknown_engine` diagnostic offers one fix replacing exactly the misspelt word with the nearest registered engine, with a rationale naming both.
2. **Given** a plan with an unclosed block, **When** it is validated, **Then** the fix inserts the missing closing brace and applying it removes `mgl.parse.unclosed_block`.
3. **Given** a plan with two sections of the same name, **When** it is validated, **Then** the fix renames the later declaration to an unused name.
4. **Given** a diagnostic whose code has no fixer, or where no candidate is close enough (negative case), **When** it is validated, **Then** no fix is offered (an empty list, never a guess).
5. **Given** a plan with a fixable diagnostic, **When** it is validated, **Then** the plan text is unchanged: fixes are offered, never applied.

---

### User Story 2 - Every offered fix is safe to apply (Priority: P1)

A test applies every offered fix to its seeded plan and re-validates it: the fixed code is gone at that place and no new error code appears anywhere.

**Why this priority**: an unsafe fix would teach the repair loop wrong edits (C02-R4 asks for checked instruments).

**Independent Test**: `core.r6_mgl_fixits_no_new_errors`.

**Acceptance Scenarios**:

1. **Given** the seeded set of each covered code (at least 20 seeded plans per code), **When** each offered fix is applied, **Then** the diagnostic of that code at that place is gone and the set of error codes after the edit is a subset of the set before minus the fixed one.
2. **Given** the seeded set of each covered code, **When** fixes are counted, **Then** at least 95% of the seeded instances of that code received a fix.
3. **Given** a fix whose edits overlap or fall outside the document (negative case, planted), **When** it is applied by the shared apply function, **Then** the application is refused and the document is unchanged.

---

### User Story 3 - The fix fields appear on every validation surface, additively (Priority: P2)

An agent reads the diagnostics from `midigenesis mgl validate --json`, from the MCP `mgl_validate` tool or from the studio validation output and gets the same fix fields, produced by one shared serialiser. Existing fields, codes and messages are unchanged.

**Why this priority**: agents use all three surfaces; the fix must not change what earlier consumers read.

**Independent Test**: `cli.r6_mgl_validate_fix_json`.

**Acceptance Scenarios**:

1. **Given** a seeded plan, **When** `midigenesis mgl validate --json` runs, **Then** each diagnostic with a fix carries a `fixes` array of `{rationale, edits: [{start, end, replacement} | {pointer, value}]}` and every earlier field keeps its value.
2. **Given** the same plan, **When** the MCP `mgl_validate` tool runs, **Then** its diagnostics carry the same `fixes` value byte for byte.
3. **Given** the same plan in a studio plan check, **When** it runs, **Then** the validation diagnostics carry the same `fixes` value.
4. **Given** a plan with no fixable diagnostic (negative case), **When** validated on any surface, **Then** the output is byte-identical to the output before this feature (golden).

### Edge Cases

- JSON plan input: fixes use the JSON-pointer form (pointer plus replacement value) where the diagnostic has a JSON path; nearest-name fixes only.
- Several diagnostics of one code in one plan: each gets its own fix; fixes are independent and each is checked alone.
- A nearest name tie: the first candidate in the registry's sorted order wins (deterministic).
- Non-ASCII or very long tokens: no fix (the lexer refuses them first; nothing is guessed).
- The diagnostic list was bounded (`mgl.too_many_diagnostics`): diagnostics after the bound get no fix.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A diagnostic MAY carry zero or more fixes (this feature offers at most one per diagnostic); a fix is a one-line rationale and one or more edits; an edit is either a half-open UTF-8 byte span `[start, end)` of the exact input text (BOM included) with a replacement string, or a JSON pointer with a replacement value.
- **FR-002**: Fixes are offered only; no validation path changes the document or applies a fix by itself.
- **FR-003**: Fixes MUST be implemented for at least 12 codes, chosen first from the codes of the MG-739 taxonomy that a mechanical edit can fix, then from the codes the spec examples name (undeclared references, duplicate names, unclosed blocks, value ranges, MIDI channels); the chosen list and its ranking are recorded in the contract (contracts/mgl-fixits.md).
- **FR-004**: Each covered code has at least 20 seeded plans (registry example plus generated variants at fixed seeds, a committed fixture); for each covered code at least 95% of seeded instances receive a fix; applying an offered fix removes that diagnostic and introduces no new error code.
- **FR-005**: Existing diagnostic codes, messages, hints, locations and their order are unchanged; JSON outputs only add the `fixes` field, and only when a diagnostic has at least one fix; the MCP `mgl_validate` output schema gains `fixes` as an optional property (no required field added).
- **FR-006**: `midigenesis mgl validate --json`, MCP `mgl_validate` and the studio plan commands (`studio plan show|lint` diagnostics, sources parse and validation) serialise fixes through one shared core function, so the three outputs are byte-identical for the fix field.
- **FR-007**: Fixes are deterministic: the same document gives the same fixes byte for byte; nearest-name ties break by sorted candidate order; a candidate must be within the product's nearest-name rule (case-insensitive edit distance at most max(2, floor(length / 3))) or no fix is offered; where the diagnostic already suggests a name, the fix uses that suggestion.
- **FR-008**: A shared apply function applies a fix to a text document; it refuses overlapping or out-of-range edits and leaves the document unchanged.
- **FR-009**: Offline only, zero outbound connections, 0 USD; the fixer stays in the Qt-free core.

### Key Entities

- **Fix**: rationale (one line), edits (one or more).
- **Edit**: text form (byte start, byte end, replacement) or JSON form (pointer, value).
- **Fix coverage report**: per code: seeded instances, instances with a fix, fixes applied cleanly, new errors (0).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 12 codes are covered, and each has a fix on at least 95% of its seeded instances.
- **SC-002**: 100% of offered fixes, applied alone, remove their diagnostic and add no new error code.
- **SC-003**: For plans without a fixable diagnostic, validation output is byte-identical before and after the feature on all three surfaces.
- **SC-004**: The fix field is byte-identical across the three surfaces for the same plan.
- **SC-005**: 0 documents are changed by validation (fixes are never applied automatically).

## Assumptions

- The taxonomy has 10 observed codes (MG-739 report), of which several cannot be fixed by one mechanical edit (`mgl.parse.unexpected_token`, `mgl.compile.engine_failed`, `mgl.patch.overlap`); the remaining slots are filled from the MG-735 registry codes named in the scope examples.
- Lint findings (`lint.*`) are a separate output (`mgl lint`, MCP `mgl_lint`) and are not validation diagnostics; `lint.range.role_gate` is therefore out of scope here and recorded as a follow-up.
- Seeded instances come from the MG-735 registry examples plus generated variants (misspellings, duplicates, ranges) at fixed seeds.
