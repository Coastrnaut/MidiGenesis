# Feature Specification: The evidence bundle schema's lineage query shape names its real fields (MG-3927)

**Feature Branch**: `feat/reproduce-and-studio-effort`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Research finding, confirmed by the lead and in the file: the evidence bundle record schema
(`evidence-bundle.schema.json` in tools/evidence/record-schemas.json, MG-910) asks for exactly one of six shapes, and
the lineage query shape accepts any object.

## Background

The schema describes the results of six commands: bundle write, verify and compare, and lineage write, check and query.
A result must match exactly one shape. The lineage query shape only says "an object", so every result matches it as
well as its own shape: a valid write, verify or lineage write/check result matches two shapes and is refused, and an
unrelated object such as `{"hello": 1}` is accepted.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended default (reversible lead decision), recorded here.

- Q: Should the chain items' own fields be fixed too? → A: No; they stay "objects" (the lineage records' own schema
  governs them), so a later lineage record field does not break this shape.
- Q: Should the compare shape also forbid extra fields? → A: No; out of scope (it matches exactly one shape once
  lineage query is fixed, because its `schema` and `mode` constants differ from the others).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each result matches exactly its own shape (Priority: P1)

A reader or a check validates mg_evidence bundle and lineage results against the schema.

**Independent Test**: run the six commands on the committed lineage fixture run, and count the shapes each result
matches.

**Acceptance Scenarios**:

1. **Given** one real result of each of the six commands, **When** it is checked against the schema, **Then** it
   matches exactly one shape.
2. **Given** `{"hello": 1}`, **Then** it matches no shape.
3. **Given** a bundle write result without `content_root`, **Then** it matches no shape.

### Edge Cases

- A lineage query result whose chain is empty, or whose `missing` is null, still matches its shape.
- A lineage query result with an extra field matches no shape (the command writes none).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lineage query shape requires `id` (text), `complete` (true or false), `missing` (text or null) and
  `chain` (a list of objects).
- **FR-002**: The lineage query shape allows no other fields.
- **FR-003**: The other five shapes are unchanged.
- **FR-004**: No command output changes.
- **FR-005**: A check runs the six commands on the fixture run and fails when any result matches other than exactly one
  shape, when either invalid object matches a shape, or when the schema uses a keyword the check does not understand.

## Success Criteria *(mandatory)*

- **SC-001**: 6 of 6 real results match exactly one shape.
- **SC-002**: 0 of the 2 invalid objects match a shape.
- **SC-003**: No committed command output or recorded result changes.

## Assumptions

- Only the lineage query command writes the lineage query shape. It writes exactly the four fields. A search of the
  tests and docs/lab/engineering found no recorded lineage query output, so forbidding extra fields refuses no record.
