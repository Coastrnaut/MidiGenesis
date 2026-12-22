# Feature Specification: MG-2693 independent census and planted parity proof for the CLI-GUI seam map

**Feature**: `2693-mg-2693-extends-mg-732-cli-gui-service-seam-parity-map-golden-tests` · **Created**: 2026-12-22 · **Status**: Draft
**Input**: ledger AC-1..AC-3 of MG-2693 (rule-8 residual of the passed MG-732, source R8-420). AC-4 (kill-after-stage
resume) is not owned by MG-732 and is out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Legacy and experiment commands are audited and the command reference is complete (Priority: P1)

As a maintainer who scripts the studio headless, I want proof that every legacy command and every command an experiment
uses is accounted for, and that the generated command reference lists every studio command, so nothing a script needs is
missing from the documented surface (backlog.r8_420.ac01).

**Independent Test**: the census reads the committed audit and the generated references and joins them with the live
command list: 0 violations, 0 unmapped, every audit row that names a studio command names a live one, and the reference
and the catalog list exactly the live commands.

**Acceptance Scenarios**:

1. **Given** the committed studio action audit, **When** the census runs, **Then** its legacy and experiment sections
   have 0 violations and 0 unmapped rows, and every row covered by a studio command names a command of the live list.
2. **Given** the generated CLI reference and command catalog, **When** the census runs, **Then** each lists exactly the
   live studio commands (same set, same count).

### User Story 2 - A joined, independent count of the parity map (Priority: P1)

As a reviewer, I want the "0 unmapped" claim of the parity map counted against independent sources, the four MG-732
tests shown to exist, and the dry-run parity coverage named command by command (backlog.r8_420.ac02).

**Independent Test**: the census builds the IA action and dialog set from the catalogue compiled into the program and
from the catalogue file, the parity map and the audit; all four sets are equal; the command set of the live list equals
the map's; the four test names are registered; the dry-run cases and the seam commands without one are printed by name.

**Acceptance Scenarios**:

1. **Given** the four IA sources, **When** the census runs, **Then** it prints one count per source, the counts are
   equal, and any item present in one source but missing in another is printed by id (0 expected).
2. **Given** the live command list and the parity map, **When** the census runs, **Then** the two sets are equal.
3. **Given** the MG-732 test registration file, **When** the census runs, **Then** governance.r6_cli_parity,
   cli.r6_parity_execute, cli.r6_parity_golden and cli.r6_studio_repeat_identity are each registered once.
4. **Given** the dry-run cases of the repeat check, **When** the census runs, **Then** every dry-run case names a seam
   command of the map, and every seam command without a dry-run case is printed by name with the count.

### User Story 3 - Each parity property is proven by a planted fault (Priority: P2)

As a reviewer, I want each property of the parity check (mapping completeness, the shared service is called, per-command
parity) shown to fail on a planted fault, so the passing checks are not vacuous (backlog.r8_420.ac03).

**Independent Test**: planted map faults (an unmapped command, a missing seam call) fail the map check, and a planted
per-command divergence (one direct seam call given a different input) makes the golden comparison report DIFFERENT for
exactly that command.

**Acceptance Scenarios**:

1. **Given** the parity map with one command removed, **When** the map check runs on it, **Then** it reports the command
   as unmapped.
2. **Given** the parity map with one seam call renamed, **When** the map check runs on it, **Then** it reports the
   missing call.
3. **Given** the golden cases with the plan-apply direct call given another seed, **When** the golden comparison runs,
   **Then** plan apply is reported DIFFERENT and every other case equal.

### Edge Cases

- A command present in the live list but absent from the reference, or the reverse: printed by name, census fails.
- An IA item in the file but not in the compiled catalogue (a stale file): printed, census fails.
- A dry-run case naming a command that is not a seam command: printed, census fails.
- A test name registered twice: census fails.

## Clarifications

### Session 2026-12-22

- Q: How are the command names read from the two generated references? → A: the CLI reference's `### studio <name>`
  headings under `## Commands` and the command catalog's `## studio <name>` headings; nothing else in the files counts.
- Q: Which audit rows must name a live command? → A: every legacy, MCP and experiment row whose coverage is `studio`; its
  `value` is the command name (FR-003).
- Q: Where does the census read the dry-run cases from? → A: a static scan of the repeat check's source for its
  `dry.push_back({"<command>"` lines, like the parity map's own static scan; the census prints each name it found
  (FR-005).
- Q: What input does the planted per-command divergence change? → A: the plan-apply direct call compiles with seed + 1;
  the CLI side is unchanged, so exactly plan apply must be DIFFERENT (FR-006).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The census joins the live studio command list with the parity map, the command catalog and the CLI
  reference; every set equal; differences printed by name.
- **FR-002**: The census joins the IA actions and dialogs of the compiled catalogue, the catalogue file, the parity map
  and the audit; every set equal; a count line per source; differences printed by id.
- **FR-003**: The census reads the audit summary: 0 violations and 0 unmapped; every legacy, MCP and experiment row whose
  coverage is a studio command names a live command.
- **FR-004**: The census finds each of the four MG-732 test names registered exactly once in the parity test registration.
- **FR-005**: The census lists the dry-run cases and the seam commands without a dry-run case by name; every dry-run case
  is a seam command.
- **FR-006**: A planted golden mode runs the golden cases with one direct call given a different input and passes only
  when exactly that case is DIFFERENT and the others equal; the existing planted map mode keeps covering unmapped and
  missing-call faults.
- **FR-008**: Each census mode also runs in-process planted copies of its inputs and passes only when each plant is
  caught: ac01 drops one command from the reference text and renames one audit studio row's command; ac02 drops one IA id
  from the map copy and adds a second registration of one test name. The plants never touch the committed files.
- **FR-007**: Nothing committed changes: the parity map, the audit, the generated references and every golden stay
  byte-identical; no provider or network is used.

### Key Entities

- **Census source**: a named set of ids (commands or IA items) with its count.
- **Dry-run coverage**: the seam commands with a dry-run case and those without.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: backlog.r8_420.ac01, backlog.r8_420.ac02 and backlog.r8_420.ac03 pass in the agent's targeted run and the
  batch gate; governance.r6_cli_parity, governance.r6_cli_parity_planted and cli.r6_parity_golden still pass.
- **SC-002**: Census differences: 0; planted faults caught: 4 of 4 census plants (FR-008) and 3 of 3 parity plants
  (unmapped, missing call, per-command divergence).
- **SC-003**: 0 committed files regenerated or changed by the checks.

## Assumptions

- The audit (MG-694), references (MG-916) and parity map (MG-732) are proven, not rebuilt.
- "Independent" means a second source not derived from the first: the compiled catalogue and live registry are read in
  process; the files are read from disk.
- The four test names are read from the parity test registration file (static, no nested test run).
- Resume after a kill (AC-4) is out of scope (not owned by MG-732).
