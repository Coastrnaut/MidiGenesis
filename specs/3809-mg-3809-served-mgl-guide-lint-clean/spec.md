# Feature Specification: The served MGL guide shows only lint-clean examples (MG-3809)

**Feature Branch**: `feat/g-critique-4` (spec dir `specs/3809-mg-3809-served-mgl-guide-lint-clean`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3809: every example served by `midigenesis mgl examples` and by the MCP guide lints with 0 warnings,
while the reference text of plan prompt versions 1 to 3 stays byte-identical. Test mgl.served_guide_examples_lint_clean."

## Context and evidence

- MG-3792 made a corrected MGL reference (same rules, same eight example ids, each example clean) and gave it to plan prompt
  version 4. The older text stayed as it was, because plan prompt versions 1 to 3 carry it and old requests must stay reproducible.
- `midigenesis mgl examples`, the published page `model-reference.md` and the MCP guide `midigenesis://guide/mgl/v1` still show the
  older text. Its examples have 10 known warnings (nine missing registers or bar sums and one note outside the key). People and MCP
  clients copy these examples, so they start with a plan the lint complains about.

## Clarifications

### Session 2026-12-21

Resolved autonomously (owner rule: routine, reversible decisions use documented defaults).

- Q: Is the served text the corrected reference of plan prompt version 4, or a third text? → A: The same text, byte for byte. A third
  text would need its own hash and could drift from what the planner reads.
- Q: Does the guide keep its address `midigenesis://guide/mgl/v1`? → A: Yes. `v1` names the language version; the description carries the
  SHA-256, which is how a client notices a new text.
- Q: Must the older text still be shown to people? → A: No. It stays inside the requests of plan prompt versions 1 to 3, 5 and 6 only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The examples people and MCP clients copy are clean (Priority: P1)

A person runs `midigenesis mgl examples`, or an MCP client reads the MGL guide, copies an example and validates it. The lint has
nothing to say.

**Why this priority**: it is the whole point of the feature.

**Independent Test**: take the two served texts, lint every example in them.

**Acceptance Scenarios**:

1. **Given** the text that `midigenesis mgl examples` writes, **When** each of its examples is checked, **Then** each has 0 errors,
   0 warnings and no skipped rule.
2. **Given** the MGL guide an MCP client reads, and the guide inside the MCP prompt that embeds it, **When** each example is
   checked, **Then** each has 0 errors, 0 warnings and no skipped rule.
3. **Given** both served texts, **When** they are compared, **Then** they are equal, and the MCP guide's description names the
   SHA-256 of exactly that text.

---

### User Story 2 - Old planner requests stay reproducible (Priority: P1)

**Why this priority**: a changed prompt byte would make recorded requests of plan prompt versions 1 to 3 impossible to rebuild.

**Independent Test**: compare the older reference text and the composed prompts with their recorded hashes.

**Acceptance Scenarios**:

1. **Given** plan prompt versions 1 to 7, **When** their system texts are built, **Then** every one has its recorded hash.
2. **Given** the older reference text, **When** it is hashed, **Then** the hash is the one recorded before this feature.

### Edge Cases

- A served text with no example, or with fewer than the eight examples: the check fails, so an empty text cannot pass.
- An example that does not parse: the check fails and names the example.
- A served text that is put back to the older one: the check fails and lists the warnings.
- Line endings: a text written by the command on Windows counts as equal when only the line endings differ.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis mgl examples` MUST print and write the corrected reference.
- **FR-002**: The MCP resource `midigenesis://guide/mgl/v1`, and every MCP prompt that embeds it, MUST serve the same text as FR-001.
  The resource address, name, title and media type stay as they are; its description names the SHA-256 of the served text.
- **FR-003**: Every example in the served texts MUST have 0 errors and 0 warnings from the plan check and the lint, and no
  skipped rule.
- **FR-004**: The reference inside plan prompt versions 1 to 3, 5 and 6 MUST stay byte-identical, and so MUST the text of versions 4
  and 7.
- **FR-005**: The published page `model-reference.md` MUST equal the output of the command.
- **FR-006**: The check MUST fail, naming the example and the finding, when a served text shows an example with a warning or shows
  fewer than eight examples.
- **FR-007**: The guide pages for people and for MCP clients MUST say which text is served and which older one is kept for old requests.
- **FR-008**: The feature MUST send nothing over the network.

### Key Entities

- **Served reference**: the rules and the eight examples in their corrected form, with one recorded SHA-256.
- **Older reference**: the text kept for old planner requests, with its own recorded SHA-256 and its list of 10 known warnings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 examples in each of the two served texts have 0 findings (before: 10 warnings in 7 examples).
- **SC-002**: 0 of the 7 plan prompt versions change a byte.
- **SC-003**: 1 of 1 planted regressions (the older text served again) is reported.

## Assumptions

- The corrected reference of MG-3792 is served as it is; this feature writes no new example and no new rule.
- The version in the guide's address is the version of the language (MGL 1), so a corrected example does not change it.
- Out of scope: the default plan prompt version, the older reference's own warnings, new lint rules.
