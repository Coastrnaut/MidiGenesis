# Feature Specification: Stakeholder needs (new requirements, level 1)

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1176-mg-1176-stakeholder-needs-new-requirements-level-1`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1176 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; wave 1; research table DV-06). Predecessors: MG-1171,
MG-1172, MG-1173, MG-1174, MG-1175 (Wave 0 accepted) and research's RP-230 (evidence-backed needs, limits and
dispositions from the paper). Scope as drafted: "Stakeholder needs, intended workflows and recovery inventory,
top-down (Q3)". Acceptance as drafted: "every need has id, source, owner and at least one system-requirement link or an
explicit 'none yet'". Sources: steer.md 11.8.3 "Recommended reverse-V method" and the V-layer table, 11.10 Q3 ("A 3
levels + optional (Rec.)"), read at 3294afcef; `docs/lab/engineering/backlog.md` Wave 1 row and DV-06 note.

**Core rule**: needs are written top-down from the owner's and users' goals; behaviour found in the code is recorded
as observed, inferred or proposed and never becomes a need just because it exists. Nothing in `specs/`, the ledgers,
the product or its tests is changed.

## User Scenarios & Testing *(mandatory)*

The users are the owner (whose goals the needs state), the engineering lead and research (who derive system
requirements from them in MG-1177), and the docs CI job (MG-1173) that rejects incomplete needs.

### User Story 1 - The product's stakeholder needs are written once, top-down (Priority: P1)

An author writes the stakeholder needs of MidiGenesis as `need` records at stakeholder level: what a musician, the
owner and research need from the product, each with a stable id, a source (owner words, CLAUDE.md, the constitution,
or a research input) and an owner role.

**Why this priority**: every system requirement (MG-1177) derives from a need; without them the V has no top.

**Independent Test**: the docs build lists every need; the rule check finds 0 needs missing id, source or owner.

**Acceptance Scenarios**:

1. **Given** the needs page, **When** the rule check runs, **Then** every `need` record has an id of the MG-1171 form,
   a title, level `stakeholder`, a source and an owner, and there are 0 findings.
2. **Given** a need whose source is owner words, **When** a reader opens it, **Then** the source names the words, the
   date and the session.
3. **Given** a planted need without a source, **When** the rule check runs, **Then** it fails naming the need.

---

### User Story 2 - Every need is linked or honestly marked "none yet" (Priority: P1)

Each need either has at least one `req` record deriving from it, or carries the explicit coverage note "none yet".
A need with neither fails.

**Why this priority**: this is the drafted acceptance; it keeps gaps visible instead of hidden.

**Independent Test**: a planted need with no deriving `req` and no note fails; adding "none yet" makes it pass.

**Acceptance Scenarios**:

1. **Given** a need with no deriving `req` and no coverage note, **When** the rule check runs, **Then** it fails with
   the finding `need-uncovered` naming the need.
2. **Given** the same need marked "none yet", **When** the rule check runs, **Then** it passes and the need is listed
   in the "none yet" count.
3. **Given** a need marked "none yet" that also has a deriving `req`, **When** the rule check runs, **Then** it fails
   (the note is stale).

---

### User Story 3 - Intended workflows and a recovery inventory (Priority: P2)

The needs page describes the intended workflows (for example: start an idea offline, hear it, explore alternatives,
protect chosen material, develop a full arrangement, export to a DAW) and links each workflow step to the needs it
serves. A recovery inventory lists behaviour found in the pilot subsystem's code, CLI/MCP and tests, each classed
observed, inferred or proposed, and either mapped to a need or marked "no need" with a reason.

**Why this priority**: workflows make needs concrete; the inventory shows what the code does that no need asks for,
and what a need asks for that the code does not do.

**Independent Test**: every workflow step names at least one need; every inventory row has a class and a need or a
"no need" reason.

**Acceptance Scenarios**:

1. **Given** the workflows section, **When** the rule check runs, **Then** each workflow step names at least one
   existing need id.
2. **Given** the recovery inventory, **When** the inventory check runs, **Then** each row has a source location, a
   class (`observed`, `inferred` or `proposed`) and either a need id or "no need" with a reason.
3. **Given** an inventory row classed `observed` that names a need, **When** a reader reads the need, **Then** the need's
   wording comes from a goal, not from the code (the inventory row is a cross-check, not the source).

### Edge Cases

- A need from research (RP-230) not yet accepted by the owner is recorded with its source as the research input and
  owner role `research`; it is not dropped.
- Two needs that say the same thing: the later one is merged into the earlier by a `supersedes` link; both ids stay.
- A need for something the product must not do (for example "no silent remote fallback") is a valid need, stated as
  the stakeholder's protection.
- A need that depends on human listening or a participant study is kept, with a note that its verification is
  `manual-acceptance` or `exploratory` and that no human study is planned (no fabricated listening).
- An empty recovery inventory for a subsystem fails: the pilot subsystem must have at least one row.
- Nothing reads `out/r6-holdout`, run folders or private evidence.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The manual MUST hold the product's stakeholder needs as `need` records at level `stakeholder` (MG-1171
  metamodel), each with id, title, source, owner and a short statement of the need in plain words.
- **FR-002**: Every need's source MUST be one of: owner words (quoted, with date and session), a CLAUDE.md rule, a
  constitution principle, a research input (RP id and file), or a recorded owner decision (OD id); a source that is only
  code or a test is refused.
- **FR-003**: Every need MUST have at least one `req` record deriving from it, or the coverage note "none yet"; a need
  with neither, or with both, MUST fail the rule check with a named finding.
- **FR-004**: The needs MUST cover at least the owner's mission goals (offline start, quick listening, meaningful
  alternatives, protected material, full arrangement, DAW-ready export), the safety and privacy goals (offline default,
  consent before any outbound connection, no silent fallback, credential safety, spend limits) and the research goals
  (honest evidence, no fabricated listening).
- **FR-005**: The manual MUST describe the intended workflows, each as ordered steps, and every step MUST name at least
  one need id.
- **FR-006**: The feature MUST hold a recovery inventory for the Wave 1 pilot subsystem: one row per behaviour found in
  its code, CLI/MCP and tests, with source location, class (`observed`, `inferred`, `proposed`) and a need id or "no
  need" with a reason.
- **FR-007**: The rule check MUST report the counts: needs, needs with a deriving `req`, needs marked "none yet",
  workflow steps, inventory rows per class.
- **FR-008**: Research inputs (RP-230) MUST be taken as sources, not copied; research-owned originals stay in place and
  the manual refers to them (steer 11.10 Q9).
- **FR-009**: The feature MUST NOT change `specs/`, the ledgers, product code, tests or test registration, and the needs
  MUST NOT be read by any product build, test or runtime.
- **FR-010**: The feature MUST ship planted fixtures: a need without source, a need with neither link nor note, a need
  with both, a workflow step naming no need, an inventory row without class.

### Key Entities

- **Need**: id, title, statement, source, owner, coverage note (empty or "none yet"), aliases.
- **Workflow**: name, ordered steps; each step names need ids.
- **Inventory row**: subsystem, source location, behaviour in plain words, class, need id or "no need" plus reason.
- **Count report**: needs total, linked, "none yet", workflow steps, inventory rows per class.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of needs have id, source and owner; 0 rule-check findings on the real manual.
- **SC-002**: 100% of needs have at least one deriving `req` or "none yet"; the "none yet" count is reported.
- **SC-003**: 100% of workflow steps name at least one need.
- **SC-004**: 100% of pilot-subsystem inventory rows have a class and a need or a "no need" reason.
- **SC-005**: Each of the 5 planted fixtures fails with its named finding.

## Assumptions

- Parked: starts only after rc.2, the owner's unpark and Wave 0 acceptance (MG-1171..MG-1175).
- The pilot subsystem is chosen in Wave 1 after a consumer audit (steer 11.8.4: MIDI I/O or the MGL parser).
- MG-1177 writes the `req` records; until then most needs are "none yet", which is allowed.
- No human study or listening is planned; needs that would need one say so.
