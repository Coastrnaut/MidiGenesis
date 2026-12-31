# Feature Specification: Model reference completeness against the MGL grammar (extends MG-724)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2689 (rule-8 addition to the passed MG-724; scheduling group R7-G054). AC-1 lists the MG-724 family; only
"model reference completeness" is still open. AC-2 and AC-3 are marked covered in the ledger.

## Context

MG-724 made the MGL grammar one machine-readable table, and later features covered almost every item of AC-1's list.
What is already on main (named, not respecified):

| AC-1 item | Covered by | Test(s) |
|-----------|------------|---------|
| grammar fuzz | MG-726 | `core.r6_mgl_grammar_fuzz`, `core.r6_mgl_grammar_fuzz_coverage`, `core.r6_mgl_grammar_fuzz_planted`, `cli.r6_mgl_fuzz_modes` |
| formatter idempotence | MG-734, MG-880 | `core.r6_mgl_roundtrip_*`, `core.r6_mgl_fmt_keyword_theme` |
| registry with locators and fix hints | MG-735 | `core.r6_mgl_diag_registry`, `core.r6_mgl_diag_quality`, `core.r6_mgl_diag_locators`, `governance.r6_mgl_diag_registry_fresh` |
| machine fixes | MG-750 | `core.r6_mgl_fixits`, `core.r6_mgl_fixits_no_new_errors`, `cli.r6_mgl_validate_fix_json` |
| versioning corpus | MG-727 | `core.r6_mgl_version_corpus`, `core.r6_mgl_migration_registry` |
| LLM taxonomy | MG-739 | `governance.r6_mgl_mine_diagnostics` |
| agent mgl commands | MG-751 | `cli.r6_mgl_grammar`, `cli.r6_mgl_diagnostics_explain`, `cli.r6_mgl_repair_offline` |
| MCP grammar tool | MG-751 | `mcp.r6_mgl_grammar_tool` |
| grammar conformance (table vs lexer, parser, AST) | MG-724 | `core.r6_mgl_grammar_conformance`, `core.r6_mgl_grammar_export`, `governance.r6_mgl_grammar_fresh` |
| model reference completeness | **open** | this feature |

AC-2 (an independent keyword census beside the production row-count check) and AC-3 (grammar, notes-only invariance and
AST/SMF round-trip as separate assertions) are recorded as covered in the ledger notes; this feature adds no scope for
them beyond what US1 gives.

Today the model reference (the text people, MCP clients and plan prompts 4 and 7 receive) is pinned by hash, and its
examples are lint-clean, but nothing checks that it covers the language. The grammar has 19 statements (18 when this was written; CUE
came later); the reference shows 14 of them in its examples or rule lines. CHANNELS, ARRANGE, SCALE, TUNING and CUE appear only in the full grammar page,
docs/mgl/grammar.md (the reference itself says TUNING and ANCHOR live there). That gap is deliberate, because the plan
prompt has a byte budget, but it is not recorded anywhere a check can see. A new statement could be added to the grammar
and left out of both the reference and the grammar page with no test failing.

**Smallest testable reading of "model reference completeness"**: every statement of the grammar table is either shown in
the current model reference (in an example or a rule line) or listed in one recorded "grammar page only" list, and every
statement in that list is described in docs/mgl/grammar.md. The reference text itself does not change.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the documented default, recorded as a reversible lead decision.

- Q: Is the check a test only, or also a new command people can run? → A: Test only; no new command, MCP tool or output
  field, so no public contract changes.
- Q: Does the check read the grammar from the built-in table or from the committed grammar JSON file? → A: The built-in
  table; `governance.r6_mgl_grammar_fresh` already keeps the committed file equal to it.
- Q: Where is the grammar-page-only list recorded? → A: In the Qt-free core beside the model reference, as data the
  check reads; it is not part of the reference text, so the reference bytes stay the same.
- Q (research, 2026-12-25): Which reference texts are checked? → A: both, the lint-clean one and the older one. The grammar
  has 19 statements since CUE (MG-2339): 14 are shown by the reference, 5 are on the grammar page only (CHANNELS, ARRANGE,
  CUE, SCALE, TUNING). A list entry that is no statement of the grammar fails as `unknown_entry`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A grammar statement cannot go missing from the documentation (Priority: P1)

A maintainer adds a statement to the MGL grammar table. If neither the model reference nor the full grammar page
describes it, a test fails and names the statement and the two places it was looked for.

**Why this priority**: it is the only open item of AC-1, and the one that protects AI planners and people from a language
feature nobody told them about.

**Independent Test**: run the completeness check on main (passes, naming 14 statements found in the reference and 4 on
the grammar page only); then run it on a planted grammar table with one extra statement that appears nowhere (fails,
naming that statement).

**Acceptance Scenarios**:

1. **Given** the grammar table and model reference on main, **When** the check runs, **Then** it passes and prints, per
   statement, where it was found (`reference` or `grammar_page`).
2. **Given** a planted table with an extra statement `FOO` found in neither text, **When** the check runs, **Then** it
   fails and names `FOO` with both places searched.
3. **Given** a planted "grammar page only" list naming a statement that docs/mgl/grammar.md does not describe, **When**
   the check runs, **Then** it fails and names that statement and the page.
4. **Given** a planted list naming a statement that the reference already shows, **When** the check runs, **Then** it
   fails as a stale entry, so the list never hides a statement that moved into the reference.

---

### User Story 2 - The reference and the prompts stay byte-identical (Priority: P2)

Plan prompt versions that embed the model reference keep their recorded bytes; this feature adds a check and a recorded
list, not text.

**Why this priority**: stored projects, prompt hashes and past runs replay unchanged.

**Independent Test**: the two recorded SHA-256 hashes of the reference texts and the plan prompt version tests stay as
they are on main.

**Acceptance Scenarios**:

1. **Given** this feature, **When** the existing reference-hash and plan prompt version tests run, **Then** they pass
   unchanged.

### Edge Cases

- A statement keyword that also appears inside a block (HARMONY as a SECTION item, METER as a THEME item) counts as
  shown only under the FR-002 rule; on main HARMONY and METER are also shown as statements, so the verdict is the same.
- The statement-order rule line ("One statement per line, in this order: ...") starts with "One", so it shows no
  statement by itself.
- Contextual keywords (GENRE, STYLE, CHANNELS, ARRANGE, SCALE, TUNING are written as words, not reserved keywords)
  count like reserved ones.
- PATCH is shown in examples; a statement shown only in a rule line (GENRE, STYLE) counts as shown.
- The `document` start rule (`MGL 1`) is not a statement and is not checked here.
- Block items (TYPE, ENERGY, ENGINE, ...) are out of scope; the reference already points to `midigenesis mgl coverage`
  for every construct.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A test-only check (no new command, MCP tool or output field) MUST read, from the built-in grammar table,
  every statement (the alternatives of the `statement` production) and its leading keyword.
- **FR-002**: For each statement it MUST decide `reference` when the model reference shows the keyword as a statement,
  else `grammar_page` when the statement is in the recorded grammar-page-only list and docs/mgl/grammar.md describes it,
  else fail. "Shows as a statement" means a line of an example whose first word is the keyword, or a rule line (a line
  starting `- `) whose first word, ignoring backticks, is the keyword. "Describes" means docs/mgl/grammar.md has the
  statement's grammar line: a line starting with the production name, then `=`, then the quoted keyword (as
  `channels    = "CHANNELS" "REPEAT" ;`).
- **FR-003**: The grammar-page-only list MUST be one recorded list in the Qt-free core beside the model reference
  (today CHANNELS, ARRANGE, CUE, SCALE, TUNING), each entry with a one-line reason; it is data for the check, not reference
  text.
- **FR-004**: The check MUST fail with `missing` on a statement in neither place, with `stale` on a list entry the
  reference already shows, with `not_on_page` on a list entry the grammar page does not describe, and with
  `unknown_entry` on a list entry that is no statement of the grammar. The check runs on both reference texts.
- **FR-005**: Every failure MUST name the statement, the keyword and the places searched; the check prints one line per
  statement on success.
- **FR-006**: The model reference text, its hashes and every plan prompt version MUST stay byte-identical.
- **FR-007**: Planted inputs (an extra statement, a list entry missing from the page, a stale list entry, an unknown list entry) MUST each be
  rejected.

### Key Entities

- **Grammar statement**: one alternative of the `statement` production, with its leading keyword.
- **Grammar-page-only list**: the recorded statements the model reference leaves to docs/mgl/grammar.md, each with a
  reason (the plan prompt byte budget).
- **Coverage verdict**: per statement, `reference` or `grammar_page`, or one of three failures: `missing` (in neither
  the reference nor the list), `stale` (on the list but shown in the reference) or `not_on_page` (on the list but not
  described on the grammar page).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On main, 19 of 19 grammar statements get a verdict on both reference texts: 14 `reference`, 5 `grammar_page`
  (CHANNELS, ARRANGE, CUE, SCALE, TUNING).
- **SC-002**: Each of the 4 planted inputs is rejected, with the planted statement named in the output.
- **SC-003**: The two recorded reference hashes and every plan prompt version are unchanged: `test_mgl_schema`,
  `core.plan_prompt_version_pinned` and `mgl.served_guide_examples_lint_clean` pass with no edit to their expected
  values.

## Assumptions

- "Model reference" means the lint-clean reference people and MCP clients get (the text `midigenesis mgl examples`
  writes, the MCP resource midigenesis://guide/mgl/v1); the older reference kept for prompt versions 1-3, 5 and 6 is
  frozen, and checked as well (Clarifications).
- No MGL grammar change, no grammar revision, no prompt version change, no metric row and no CHART change.
- Offline, Qt-free core check; no provider call.

## Notes

- Dependencies: MG-724 (passed). Shared files: tests/mgl/CMakeLists.txt (with the other MGL group ids), the
  reference's source file (read only; the list is added beside it).
- Rulings needed: none (smallest reading stated in Context).
- Split: not needed (about 1.5 h).
