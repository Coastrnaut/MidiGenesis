# Feature Specification: Every MGL guide example lints clean (MG-3792)

**Feature Branch**: `feat/g-mgl-lint` (spec dir `specs/3792-mg-3792-mgl-guide-examples-lint-clean`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-3792: every MGL example in the guides lints with 0 warnings under the plan lint (residual
after MG-619); a planted example with a register collision is reported."

## Context and evidence

- Ledger acceptance (split from MG-2591 AC-1 by the lead on 2026-12-20, decision 322): "Every guide example lints with 0
  warnings (residual after MG-619); a planted example with a register collision is reported."
- MG-619 asserts that the final P0, songs2 and corpus plans report nothing; it never lints the examples the guides show.
  MG-1258 (`core.mgl_validate_engine_preconditions`) checks that guide examples validate and compile strictly, but not
  that they are lint clean. The guides are what people and planners copy: a guide example that the lint warns about teaches
  the very mistake the lint exists to catch.
- The guide examples: the complete plan blocks of the guides (today `docs/mgl/README.md` and `docs/mgl/grammar.md`), the example
  song `examples/morning_canon.mgl`, and the MGL model reference that planner prompts embed.
- Measured before any change: 21 examples, 15 not clean, 30 lint warnings, 0 errors, 0 skipped rules.

## Clarifications

### Session 2026-12-20

Resolved autonomously (owner rule: routine reversible decisions use documented defaults).

- Q: Which blocks count as examples? → A: Every fenced block marked `mgl` or `text` whose text starts with `MGL 1` (a complete
  plan) in `README.md` and in every page under `docs/` except the research notes in `docs/lab`, plus `examples/morning_canon.mgl`. Fragments (statements shown alone) cannot be linted and
  are not counted. The check fails if fewer than 10 complete examples are found, so a moved document cannot silently empty
  the check.
- Q: What does "0 warnings" mean? → A: What `midigenesis mgl validate --lint` shows: 0 errors and 0 warnings from the plan check
  and from the lint, and every rule that needs a valid plan ran (none skipped), so "clean" is not reached by skipping rules.
- Q: What if an example is not clean today? → A (lead decision, 2026-12-20, reversible): The example is corrected in its source
  so it keeps its teaching point and becomes clean; no guide example is exempted.
- Q: What about the model reference, which is a prompt input? → A (lead decision, 2026-12-20, reversible): The copy used by plan
  prompt versions 1 to 3 stays byte-identical, with its pin. A second, corrected reference with its own pin has the same rules
  and the same examples, each clean; plan prompt version 4 (MG-3793) carries it. The check covers the corrected reference. The
  old one is listed by name as frozen for prompt-byte reasons with its exact known warnings (10: the 9 lint warnings above and
  1 plan-check warning), so the list cannot grow silently.
- Q: `examples/morning_canon.mgl` is the example of an MG-1723 test that expects 5 warnings. → A (lead decision, 2026-12-20,
  reversible): The example is fixed and lints clean. The old text is kept as a test fixture of that test, which reads the copy and
  still expects exactly 5 warnings. MG-1723's spec folder is not edited.
- Q: What is the planted collision? → A: A copy of a clean guide example with one added sustained harmony part (a pad)
  whose register overlaps an existing sustained harmony part in the same sections; the lint must report
  `lint.band.sustained_overlap` naming both tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Guide examples teach lint-clean plans (Priority: P1)

A person or a planner model copies an example from the MGL guides or the model reference. The example lints with no
findings, so copying it never starts a plan with a register, band or theme problem.

**Independent Test**: lint every complete example; each has 0 findings and no skipped rule.

**Acceptance Scenarios**:

1. **Given** the complete plan blocks of the guides, the corrected model reference and the example song, **When** each is linted,
   **Then** each reports 0 errors, 0 warnings and no skipped rule.
2. **Given** the same documents, **When** the examples are counted, **Then** at least 10 complete examples are found.
3. **Given** the frozen model reference, **When** linted, **Then** its warnings are exactly the known list; one more or one fewer
   fails the check.

---

### User Story 2 - A planted collision is reported (Priority: P1)

**Independent Test**: lint a guide example with an added overlapping sustained pad.

**Acceptance Scenarios**:

1. **Given** a clean guide example with an added sustained harmony part in the band of an existing one, sounding in the
   same section, **When** linted, **Then** a `lint.band.sustained_overlap` warning names both tracks and the section.

### Edge Cases

- An example that fails to parse: the check fails and names the document and block (a broken guide example is a defect).
- A document missing or renamed: the minimum example count, or no example in the grammar guide, fails the check.
- An example that depends on a file outside the block: not allowed; examples are self-contained plan text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every complete plan example (block marked `mgl` or `text` starting with `MGL 1`) in `README.md` and in `docs/`
  without `docs/lab`, `examples/morning_canon.mgl`, and every example of the corrected model reference MUST have 0 errors and
  0 warnings from the plan check and the lint, and no skipped rule.
- **FR-002**: A failing example MUST be reported with its document, block number and the findings, so the fix is direct.
- **FR-003**: A planted example with two sustained harmony parts in one band in one section MUST be reported with
  `lint.band.sustained_overlap` naming both tracks.
- **FR-004**: Examples that are not clean MUST be corrected in their source keeping their teaching point; no guide example is
  exempted.
- **FR-005**: The model reference of plan prompt versions 1 to 3 MUST stay byte-identical (its pin unchanged). The corrected
  reference MUST have its own pin, the same rules, and the same example ids and purposes.
- **FR-007**: The frozen reference MUST be listed by name with its exact known warnings; a new, changed or vanished warning
  MUST fail the check.
- **FR-008**: The MG-1723 test MUST keep its expectation of exactly 5 warnings on a fixture copy of the old example song.
- **FR-006**: The check MUST run in the Qt-free core with no network; it reads the documents, then lints in memory.

### Key Entities

- **Guide example**: document, block number, plan text, lint report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the complete guide examples (at least 10) and of the 8 examples of the corrected reference have 0 errors,
  0 warnings and 0 skipped rules.
- **SC-002**: The planted collision is reported (1 of 1).
- **SC-003**: 0 changed prompt pins; the frozen reference has exactly its 10 known warnings.
- **SC-004**: The whole check, all examples and the planted one, finishes within its 300-second test timeout.

## Assumptions

- The lint (MG-619 rules, plus the conditional MG-3760 rule) is the definition of clean; this feature changes no rule.
- Lab notes under docs/lab are research material, not guides.
- `midigenesis mgl examples` and the MCP guide keep the frozen reference; moving them is not part of this feature.
- Non-goals: linting fragments, changing lint rules, changing compile behaviour.
