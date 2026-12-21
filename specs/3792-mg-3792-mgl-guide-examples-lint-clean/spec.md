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
- The guide examples: the complete plan blocks of `docs/mgl/README.md` and `docs/mgl/grammar.md`, the generated MGL model
  reference `tests/resources/generated/reference/mgl/model-reference.md` (the text every planner prompt embeds), and the
  example song `examples/morning_canon.mgl`.

## Clarifications

### Session 2026-12-20

Resolved autonomously (owner rule: routine reversible decisions use documented defaults).

- Q: Which blocks count as examples? → A: Every fenced block marked `mgl` whose text starts with `MGL 1` (a complete plan),
  in the three documents above, plus `examples/morning_canon.mgl`. Fragments (statements shown alone) cannot be linted and
  are not counted. The check fails if fewer than 10 complete examples are found, so a moved document cannot silently empty
  the check.
- Q: What does "0 warnings" mean? → A: The plan lint reports no finding at all for the example: 0 errors and 0 warnings,
  and every rule that needs a valid plan ran (none skipped), so "clean" is not reached by skipping rules.
- Q: What if an example is not clean today? → A: The example is corrected in its source (the document, or the model
  reference's source examples) so it keeps its teaching point and becomes clean; no example is exempted.
- Q: What about the model reference, which is a prompt input? → A: If it must change, the change is versioned explicitly:
  the reference's pinned SHA-256 is updated with a note naming this feature, the composed prompt pins (which mask the
  reference) stay unchanged, and the generated copy is regenerated. If no reference example needs a change, the reference
  and every prompt stay byte-identical.
- Q: What is the planted collision? → A: A copy of a clean guide example with one added sustained harmony part (a pad)
  whose register overlaps an existing sustained harmony part in the same sections; the lint must report
  `lint.band.sustained_overlap` naming both tracks.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Guide examples teach lint-clean plans (Priority: P1)

A person or a planner model copies an example from the MGL guides or the model reference. The example lints with no
findings, so copying it never starts a plan with a register, band or theme problem.

**Independent Test**: lint every complete example; each has 0 findings and no skipped rule.

**Acceptance Scenarios**:

1. **Given** the complete plan blocks of the guides, the model reference and the example song, **When** each is linted,
   **Then** each reports 0 errors, 0 warnings and no skipped rule.
2. **Given** the same documents, **When** the examples are counted, **Then** at least 10 complete examples are found.

---

### User Story 2 - A planted collision is reported (Priority: P1)

**Independent Test**: lint a guide example with an added overlapping sustained pad.

**Acceptance Scenarios**:

1. **Given** a clean guide example with an added sustained harmony part in the band of an existing one, sounding in the
   same section, **When** linted, **Then** a `lint.band.sustained_overlap` warning names both tracks and the section.

### Edge Cases

- An example that fails to parse: the check fails and names the document and block (a broken guide example is a defect).
- A document missing or renamed: the minimum example count fails the check.
- An example that depends on a file outside the block: not allowed; examples are self-contained plan text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every complete plan example (block marked `mgl` starting with `MGL 1`) in `docs/mgl/README.md`,
  `docs/mgl/grammar.md` and `tests/resources/generated/reference/mgl/model-reference.md`, and `examples/morning_canon.mgl`,
  MUST lint with 0 findings and no skipped rule.
- **FR-002**: A failing example MUST be reported with its document, block number and the findings, so the fix is direct.
- **FR-003**: A planted example with two sustained harmony parts in one band in one section MUST be reported with
  `lint.band.sustained_overlap` naming both tracks.
- **FR-004**: Examples that are not clean MUST be corrected in their source keeping their teaching point; none is exempted.
- **FR-005**: Any change to the model reference MUST update its pinned SHA-256 with a note; the composed planner prompt pins
  (reference masked) MUST stay unchanged.
- **FR-006**: The check MUST run in the Qt-free core with no network; it reads the documents, then lints in memory.

### Key Entities

- **Guide example**: document, block number, plan text, lint report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the complete guide examples (at least 10) lint with 0 findings and 0 skipped rules.
- **SC-002**: The planted collision is reported (1 of 1).
- **SC-004**: The whole check, all examples and the planted one, finishes within its 300-second test timeout.
- **SC-003**: The composed planner prompt pins are unchanged; the model reference changes only if an example in it needed a
  fix, with its pin updated.

## Assumptions

- The lint (MG-619 rules, plus the conditional MG-3760 rule) is the definition of clean; this feature changes no rule.
- The guide set is the MGL documentation and the model reference; lab notes under docs/lab are research material, not
  guides.
- Non-goals: linting fragments, changing lint rules, changing compile behaviour.
