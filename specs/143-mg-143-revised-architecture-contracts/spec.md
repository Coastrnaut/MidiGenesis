# Feature Specification: MG-143 Revised architecture contracts

**Feature Branch**: `main` (spec directory `143-mg-143-revised-architecture-contracts`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-143 Revised architecture contracts: specify native core, MGL, orchestration, tool service, provider transport, studio and CLI dependency boundaries. Acceptance: core remains Qt/network-free; architecture dependency tests and ADRs pass."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are link dependencies inspected — from the generated build or from the build definitions? → A: From the build definitions (`target_link_libraries` statements in the CMake files), so the check runs without a configured build and in every preset; include checks scan source and header files directly.
- Q: Which operating-system network headers are forbidden in the core? → A: winsock2.h, ws2tcpip.h, winhttp.h, wininet.h, sys/socket.h, netinet/*, arpa/inet.h, netdb.h, curl/*, and any Qt header (which also covers QtNetwork).
- Q: Where do the decision records live and what format do they use? → A: `docs/architecture/adr/NNNN-title.md`, each with front matter-style headings Status, Context, Decision, Consequences and Rules; status must be "Accepted" for rules to be enforced.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Boundaries that are written down and enforced (Priority: P1)

A contributor (human or agent) adding a round-2 module needs to know which modules may depend on
which, and needs the build to reject a forbidden dependency automatically, before it is merged.

**Why this priority**: Round 2 adds several modules in parallel worktrees; without an enforced contract the composition core could silently acquire GUI or network dependencies, breaking the offline guarantee.

**Independent Test**: Run the architecture checker on the repository (passes), then on a scratch copy where a core file includes a GUI header, the command-line tool links the GUI library, or the tool service links the studio; each case fails and names the offending file or target.

**Acceptance Scenarios**:

1. **Given** the current repository, **When** the checker runs, **Then** it reports zero violations and lists the rules it checked.
2. **Given** a core source file that includes a Qt or operating-system network header, **When** the checker runs, **Then** it fails naming the file, the header and the rule.
3. **Given** a build definition where the CLI or the core links a Qt or GUI library, or the tool service links the studio, **When** the checker runs, **Then** it fails naming the target and the forbidden dependency.

---

### User Story 2 - Decisions recorded with their reasons (Priority: P1)

A reviewer wants one short decision record per boundary (why MGL and orchestration state live in
the core, why provider transport lives only in the service layer, why the tool service is a separate
process with no listening socket) so later features follow the same reasoning.

**Why this priority**: Later features (MG-147+, MG-167+, MG-182+, MG-202+) depend on these decisions.

**Independent Test**: Each decision record exists, states context, decision, consequences and the rule identifiers it introduces, and every rule in the rules file references a decision record.

**Acceptance Scenarios**:

1. **Given** the rules file, **When** a reviewer reads any rule, **Then** it links to a decision record that exists.
2. **Given** the decision records, **When** the checker validates them, **Then** each has the required sections and an accepted status.

### Edge Cases

- A module directory that does not exist yet (e.g. the tool service before MG-184) is allowed; rules apply when it appears.
- Generated build files are ignored; only source and build-definition files are inspected.
- A header pulled in indirectly through another project header is caught because every core file is checked, not only entry points.
- Comments or strings that mention a forbidden header must not count as includes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST define module layers and allowed dependencies in one machine-readable rules file covering: core (including MGL, generators, analysis, evolution, export, orchestration state), Qt service layer (provider transport, networking policy, workers, playback, library, extensions), tool service, studio and CLI.
- **FR-002**: Core modules MUST NOT include Qt headers, GUI headers or operating-system/network socket headers, and MUST NOT include headers of the service layer, studio or tool service.
- **FR-003**: The CLI and the core library MUST NOT link Qt; the tool service MUST NOT link the studio/GUI library; only the service layer and studio may link Qt network components. Link rules apply transitively through project libraries (for example a CLI linking the GUI library also links Qt).
- **FR-008**: Allowed directions MUST be stated: core depends on nothing project-internal outside core; service layer may depend on core; tool service may depend on core and the service layer; studio may depend on core, service layer and GUI; CLI may depend on core only.
- **FR-004**: An automated checker MUST evaluate actual include directives and build-definition link dependencies against the rules and fail on any violation, naming file/target, dependency and rule.
- **FR-005**: The checker MUST run in the automated test suite in every build configuration, including the Qt-free core build.
- **FR-006**: Each boundary decision MUST be recorded in a decision record with status, context, decision, consequences and the rule identifiers it governs; every rule MUST reference an existing decision record.
- **FR-007**: The existing boundary documentation MUST be updated to describe the round-2 layers and link the decision records.

### Key Entities

- **Layer**: name, source/include paths, build targets.
- **Rule**: id, from layer, forbidden includes/targets, decision record reference.
- **Decision record**: id, title, status, context, decision, consequences, rule ids.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 violations on the current repository.
- **SC-002**: Each of at least 6 seeded violation cases (core→Qt include, core→network include, core→service-layer include, CLI→Qt link, core→Qt link, tool service→studio link) is detected, 6 of 6.
- **SC-003**: 100% of rules reference an existing accepted decision record.
- **SC-004**: The checker runs in Debug, Release and the Qt-free core build.

## Assumptions

- Orchestration (MG-202+) keeps provider-independent state and role contracts in the core and reaches providers only through an interface implemented in the service layer.
- The tool service target will be named `midigenesis_mcp` (MG-184); the rule is written now and applies when the target exists.
