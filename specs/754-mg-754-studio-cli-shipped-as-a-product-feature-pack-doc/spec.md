# Feature Specification: Studio CLI shipped as a product feature: pack documentation

**Feature Branch**: `feat/mg-731-754-critique-cli-docs`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-754 (R6-244). Studio CLI shipped as a product feature: pack documentation. Part (d) of the Paper v2 evidence pack: a generated command reference of the `midigenesis_ws studio` family, read from the command table through `studio --help --json`, written to docs/lab/engineering/rounds/round6/evidence-release/cli.md and linked to the studio CLI guide, with a check that every studio command any registered evidence entry or experiment calls is documented and every documented command exists."

## Context

Theme T16 (autonomous evidence pipeline); informs paper reasons C20-R4 and C20-R2 and moves no claim reason. The Round 6 evidence is produced by running the studio command line. The evidence pack must say exactly which commands exist, what each one answers and which exit classes it can give, so a reader can rerun or audit any step. The studio CLI guide and the experiment cookbook (MG-738) teach the commands; the command catalog (MG-684) holds each command's full contract. This feature adds the pack's own generated reference, made from the same command table the program prints, and a check that ties it to what the evidence entries and experiments actually call.

## Clarifications

### Session 2026-12-06

- Q: Who writes the studio CLI guide? → A: MG-738 (R6-072) wrote it (docs/cli/README.md); this feature generates only the pack's reference and the completeness check, and links to the guide.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; the generator runs the studio program only for `studio --help --json`.
- Q: Which calls count as "used by an entry or feature"? → A: The studio steps of every entry of the evidence registry and every studio call written in the experiment scripts under scripts/experiments/ (command words given in the call). The cookbook recipes are already checked against the command table by MG-738 and are not collected again.
- Q: What does the reference show as a command's JSON envelope and exit classes? → A: The shared envelope (schema `mg.studio.cli/1` and its fields) once at the top; per command the top-level field names of its JSON answer (`result`) and the exit codes with their keys that the command table lists for it.
- Q: Which program does the check run? → A: The Release `midigenesis_ws` of the build being tested, passed to the test; without it (Qt-free core build) the deterministic test prints `skip: ...` and its OK line, and the completeness check compares only the used commands with the committed reference.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read one generated reference of the studio commands (Priority: P1)

An experiment runner, an agent scripting the studio, or the lead verifying evidence opens the pack's command reference. It lists every studio command with a one-line purpose, its side effect, what it needs (song folder, consent, budget), the fields of its JSON answer and the exit classes it can give. It links to the studio CLI guide for how to use the commands. The reference is generated, so regenerating it from the same program gives the same bytes.

**Why this priority**: The pack's evidence was made with these commands; without a complete reference the evidence cannot be audited.

**Independent Test**: `governance.r6_cli_reference_deterministic`.

**Acceptance Scenarios**:

1. **Given** the studio program, **When** the reference is generated twice, **Then** the two results are byte-identical and equal to the committed reference.
2. **Given** the committed reference, **When** a command is added to or removed from the command table without regenerating, **Then** the check fails and says the reference is stale.
3. **Given** the reference, **When** a reader looks up any studio command, **Then** it finds the command's JSON answer fields and exit classes and a link to the guide.

---

### User Story 2 - Every command the evidence uses is documented (Priority: P1)

The lead verifying evidence runs the completeness check. It collects every studio command that a registered evidence entry or an experiment calls and fails if any of them is missing from the reference, or if the reference names a command that does not exist.

**Why this priority**: A command used by the evidence but missing from the reference would leave a step of the evidence unexplained.

**Independent Test**: `governance.r6_cli_reference_complete`.

**Acceptance Scenarios**:

1. **Given** the committed reference, the evidence registry and the experiment scripts, **When** the check runs, **Then** it reports 0 used commands missing from the reference and 0 documented commands that do not exist.
2. **Given** a planted entry that uses a studio command the reference does not list, **When** the check runs on it, **Then** it fails and names the command and the entry.
3. **Given** a reference row naming a command that is not in the command table, **When** the check runs, **Then** it fails and names that row.

### Edge Cases

- The studio program is not built (Qt-free core build): the deterministic test prints `skip: ...` and its OK line; the completeness check still checks the used commands against the committed reference and says that the command-table comparison was skipped.
- An experiment builds its command list at run time from the catalog (catalog-driven calls): it is counted as catalog-driven and is covered because the reference lists every catalog command; it is not parsed.
- A call that asks only for help (`--help`) names no command and is not counted.
- A registered entry with no studio steps adds nothing.
- The reference is written only under docs/lab/engineering/rounds/round6/evidence-release/; docs/lab/paper/ is never written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The generator MUST build the reference only from the studio program's own command table as printed by `studio --help --json`, and write it to docs/lab/engineering/rounds/round6/evidence-release/cli.md.
- **FR-002**: The reference MUST list every command of the command table, in table order, each with its purpose, side effect, needs (song folder, consent, budget, base revision), the top-level field names of its JSON answer (`result`) and its exit classes (code and key); it MUST state the envelope schema (`mg.studio.cli/1` and its fields) and the exit-class table once, and link to the studio CLI guide (docs/cli/README.md#start-here) and the command catalog.
- **FR-003**: Generating the reference twice from the same program MUST give identical bytes; the reference holds no dates, paths, timings or host names.
- **FR-004**: `governance.r6_cli_reference_deterministic` MUST fail when two generations differ or when the committed reference differs from a fresh generation (stale), and print `skip: ...` with its OK line when the studio program is absent.
- **FR-005**: The used commands MUST be collected from every evidence registry entry's studio steps and from every experiment script call of the studio command line (scripts/experiments/) whose command words are written in the call; calls built from the catalog at run time are counted as catalog-driven and calls for help only are not counted.
- **FR-006**: `governance.r6_cli_reference_complete` MUST fail when a used command is missing from the reference (naming the command and its source), when a used command is not a studio command, or when a reference row names a command that is not in the command table; it MUST also run a planted entry using an undocumented command and fail unless that plant is caught.
- **FR-007**: This feature MUST NOT change product behaviour, contact a provider or open a network connection; it adds a generated document, a pipeline command and checks only (offline, 0 USD).

### Key Entities

- **Command reference**: the generated cli.md: header (schema, version, command count, links), the exit-class table, one section per command.
- **Used command**: a studio command named by an evidence entry's studio steps or an experiment's call, with its source (entry id or script file and line).
- **Catalog-driven call**: an experiment call whose command words come from the catalog at run time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the command table's commands appear in the reference, and 0 reference rows name an unknown command.
- **SC-002**: 100% of the used commands appear in the reference; the planted undocumented command is caught (1 of 1).
- **SC-003**: Two generations are byte-identical and equal to the committed reference (100%).
- **SC-004**: 0 outbound connections and 0 USD.
- **SC-005**: The named tests pass: `ctest --preset windows-msvc-release -R "^(governance\.r6_cli_reference_complete|governance\.r6_cli_reference_deterministic)"`; evidence log: `.autonomy/evidence/MG-754/named-tests.log` with the check's summary (command count, used commands, catalog-driven calls).

## Assumptions

- The studio command table and `studio --help --json` are those of MG-684/R6-061; the reference is regenerated whenever a merge changes the command table (like the command catalog).
- The guide (docs/cli/README.md, MG-738) explains how to use the commands; this feature does not repeat it.
- The evidence registry is scripts/experiments/evidence_registry.json; experiment scripts live under scripts/experiments/.
- The full evidence release (MG-826) later copies or links this reference from its README.
