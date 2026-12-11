# Feature Specification: Architecture level (arc42, interfaces)

**Feature Branch**: `specs/r8-1171-1182` (spec folder `specs/1178-mg-1178-architecture-level-arc42-interfaces`)

**Created**: 2026-12-11

**Status**: Draft (PARKED: starts after rc.2; never deleted or archived; specified now, not implemented before then)

**Input**: MG-1178 (allocated in 155f0642d from the engineering allocation draft alloc-eng.md; phase "Parked
documentation (starts after rc.2; never deleted or archived)"; waves 1 (pilot) and 4 (rolling subsystems); research
table DV-08; predecessor MG-1177). Scope as drafted: "Component interfaces, arc42 skeleton, risk-based detailed design".
Acceptance as drafted: "each system requirement in the pilot maps to a component or an explicit gap". Sources: steer.md
11.8.3 (arc42, Diátaxis and ADR row; V-layer table), 11.8.2 DOC-V4 (risk-based depth), 11.10 Q3, read at 3294afcef;
`docs/lab/engineering/backlog.md` DV-08.

**Core rule**: the architecture describes the product as it is built and links it to the requirements; it changes no
product code, test, build file or `specs/` folder, and no product build, test or runtime reads it.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where does the "recorded interface list" come from, given the docs job never builds or runs the product? → A: A
  committed plain table `manual/architecture/interfaces.tsv` (`name<TAB>kind<TAB>tool<TAB>commit`). It is refreshed by
  hand, as a reviewed commit, from the `--list-commands` output of the built command-line tools (MG-1168) and the MCP
  tool list of a built server, with the commit they were built at; the docs job only reads the table. A stale table
  (its commit is not an ancestor of the built commit) is reported as a notice, never as a pass for a new interface.
- Q: Where do the architecture pages live within the nine-file manual target? → A: One page,
  `manual/architecture/architecture.md`, holding the arc42 headings, the component, detailed-design and decision records
  for every wave. The interface table is a structured file, counted apart from the 39 documents and the nine files.
- Q: How is a gap recorded on a requirement? → A: An optional `req` field `component_gap` holding the reason in plain
  words; the rule `req-unmapped` fails when a pilot system `req` has neither a `satisfies` link nor `component_gap`, and
  `gap-stale` fails when it has both.
- Q: Who sets a component's risk level and on what basis? → A: The lead, with a one-line reason in the record. `high`
  is required for any component that handles credentials, consent, outbound connections, spend, file writes outside the
  project, or MIDI timing arithmetic (steer 11.8.3 V-layer table); other components default to `medium` or `low`.
- Q: How does the metamodel change? → A: Version 4 with a change note naming MG-1178: `design` gains mandatory fields
  `responsibility`, `location`, `interfaces`, `risk` (`low`, `medium`, `high`) and `risk_reason` at component/interface
  level; `decision` gains mandatory `context`, `consequences` and a `status` of `proposed`, `accepted` or `superseded`;
  `req` gains optional `component_gap`; rules `req-unmapped`, `gap-stale`, `interface-unknown`, `risk-design`,
  `decision-fields`, `arc42-order`; the one rule check gains `--interfaces FILE`.

## User Scenarios & Testing *(mandatory)*

The users are engineers and reviewers who need to know which part of the product meets each system requirement and
through which interface, research when tracing a claim to code, and the docs CI job (MG-1173) that rejects unmapped
requirements.

### User Story 1 - Every pilot system requirement maps to a component or an explicit gap (Priority: P1)

Each system `req` of the pilot is satisfied by at least one component `design` record, or carries an explicit gap with
a reason. A requirement with neither fails.

**Why this priority**: this is the drafted acceptance; it closes the V between requirements and code.

**Independent Test**: remove the `satisfies` link from a planted requirement's component; the check fails naming the
requirement.

**Acceptance Scenarios**:

1. **Given** a pilot system `req` with a component that satisfies it, **When** the rule check runs, **Then** it passes.
2. **Given** a pilot system `req` with no satisfying component and no gap, **When** the rule check runs, **Then** it fails
   with `req-unmapped` naming the requirement.
3. **Given** a pilot system `req` marked as a gap with a reason, **When** the rule check runs, **Then** it passes and the
   gap is counted.

---

### User Story 2 - Components and their interfaces are described (Priority: P1)

Each component of the pilot has one `design` record at component/interface level naming its responsibility, the code
location it lives in, and its interfaces (command-line commands, MCP tools, library entry points, file formats) by their
product-facing names.

**Why this priority**: interfaces are what requirements are verified through; naming them lets tests (MG-1174) be linked.

**Independent Test**: a planted component with no interfaces fails; one naming an interface that does not exist in the
recorded interface list fails.

**Acceptance Scenarios**:

1. **Given** a component record, **When** the rule check runs, **Then** it has a responsibility, a code location and at
   least one interface.
2. **Given** a component naming a command that is not in the product's recorded command list, **When** the rule check
   runs, **Then** it fails with `interface-unknown`.

---

### User Story 3 - An arc42 skeleton and risk-based detailed design (Priority: P2)

The architecture page follows the arc42 section order (context, constraints, solution strategy, building blocks,
runtime, deployment, cross-cutting concepts, decisions, quality, risks, glossary). Architecture decisions are `decision`
records with context, decision, consequences and status. Detailed design records exist only where a component is marked
high risk.

**Why this priority**: gives readers a familiar map and keeps detail where it pays off (DOC-V4), not everywhere.

**Independent Test**: a component marked high risk with no detailed-design record fails; a low-risk component without one
passes.

**Acceptance Scenarios**:

1. **Given** a component with risk `high`, **When** the rule check runs, **Then** at least one `design` record at level
   detailed design refines it, otherwise the check fails with `risk-design`.
2. **Given** the architecture page, **When** a reader opens it, **Then** all arc42 section headings are present in order,
   and empty sections say "not yet written" rather than being left out.
3. **Given** a `decision` record, **When** the rule check runs, **Then** it has context, decision, consequences and status.

### Edge Cases

- A requirement met by two components: both have `satisfies` links; no gap.
- A requirement that is a pure constraint (for example "core never links Qt"): mapped to the component it constrains, and
  to the guard that enforces it as an interface of kind `check`.
- A gap that is later closed: the gap mark is removed in the same change that adds the `satisfies` link (both at once
  fail as stale).
- Wave 4 adds more subsystems; each wave's requirements must map before that wave is accepted; earlier waves stay valid.
- The arc42 template's own text is not copied; only its section names are used (its licence differs from authored
  content, steer 11.8.3).
- Nothing reads `out/r6-holdout` or run folders.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every pilot system `req` MUST be satisfied by at least one component `design` record or carry an explicit
  gap with a reason; neither MUST fail with `req-unmapped`, and both MUST fail as a stale gap.
- **FR-002**: Every component `design` record MUST name its responsibility, its code location and at least one interface
  by product-facing name and kind (command, MCP tool, library entry point, file format, check).
- **FR-003**: An interface name MUST appear in the recorded interface list `manual/architecture/interfaces.tsv`;
  otherwise the check fails with `interface-unknown`.
- **FR-004**: Every component MUST carry a risk level (`low`, `medium`, `high`) with a one-line reason; components that
  handle credentials, consent, outbound connections, spend, file writes outside the project or MIDI timing arithmetic
  MUST be `high`; a `high` component MUST be refined by at
  least one detailed-design record (`risk-design` otherwise); `low` and `medium` components need none.
- **FR-005**: The architecture page `manual/architecture/architecture.md` MUST hold the twelve arc42 section headings in
  this order: introduction and goals, constraints, context and scope, solution strategy, building block view, runtime
  view, deployment view, cross-cutting concepts, architecture decisions, quality requirements, risks and technical debt,
  and glossary (twelve headings, as arc42 numbers them); a missing or misordered heading fails with `arc42-order`; an empty section MUST
  say "not yet written".
- **FR-006**: Architecture decisions MUST be `decision` records with context, decision, consequences and status
  (`proposed`, `accepted`, `superseded`); a superseded decision keeps its id and is linked by `supersedes`; a decision missing a field or with another status word fails with
  `decision-fields`.
- **FR-007**: The rule check MUST report counts: pilot requirements, mapped, gaps, components, interfaces, high-risk
  components, detailed-design records, decisions; the rule check over the architecture page and interface table MUST
  finish in under 5 seconds for the pilot.
- **FR-008**: Each wave (1 for the pilot, 4 for each later subsystem) MUST reach 0 `req-unmapped` findings for its
  subsystem before that wave is accepted; adding a later wave MUST NOT reopen or change the accepted records of earlier
  waves (a changed earlier record is a new commit reviewed like any other and must still pass).
- **FR-009**: The feature MUST NOT change product code, tests, build files, `specs/` or the ledgers; the docs job never
  builds or runs the product; any path holding `holdout` is refused; no product build, test or runtime reads the
  architecture.
- **FR-010**: The feature MUST ship 6 planted fixtures, each failing with one named finding: an unmapped requirement
  (`req-unmapped`), a stale gap (`gap-stale`), a component without interfaces and an unknown interface (each
  `interface-unknown`), a high-risk component without detailed design (`risk-design`) and a decision missing consequences
  (`decision-fields`).
- **FR-011**: The feature MUST raise the metamodel to version 4 (the fields and rules of the clarifications) and extend
  the one rule check with `--interfaces FILE`; no second checker is written.

### Key Entities

- **Component**: `design` record at component/interface level; responsibility, code location, interfaces, risk.
- **Interface**: product-facing name and kind.
- **Detailed design**: `design` record at detailed-design level refining a high-risk component.
- **Decision**: `decision` record with context, decision, consequences, status.
- **Gap**: a mark on a `req` with a reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of pilot system requirements map to a component or an explicit gap (0 `req-unmapped`).
- **SC-002**: 100% of components name at least one known interface.
- **SC-003**: 100% of high-risk components have a detailed-design record.
- **SC-004**: All arc42 section headings are present in order.
- **SC-005**: Each of the 6 planted fixtures fails with its named finding.

## Assumptions

- Parked: starts after rc.2 and the owner's unpark; predecessors MG-1171 (metamodel, rule check), MG-1172 (docs
  command), MG-1173 (docs job), MG-1177 (pilot system requirements); MG-1168 supplies the `--list-commands` output used
  for the hand refresh.
- The pilot is the MG-1176 subsystem (MIDI input and output by default); Wave 4 repeats the work per subsystem.
- The recorded interface list is refreshed by hand from existing tool output (MG-1168 `--list-commands` and the MCP
  tool list); no new product command is added for it, and the docs job never builds or runs the product.
