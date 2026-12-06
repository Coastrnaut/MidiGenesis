# Feature Specification: CLI-GUI service-seam parity map, golden tests and repeat identity

**Feature Branch**: `feat/mg-731-754-critique-cli-docs`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-732 (R6-071). Parity is checked at the seam both routes share, the one Song Workspace Service, not by GUI automation (lead decision D4; former experiment E23 folded in as acceptance tests). A parity map links every IA catalogue action and dialog and every studio command id to a studio CLI command and to the service or orchestration entry point both the GUI controller and the CLI handler call, or to an exemption class with a reason. `governance.r6_cli_parity` fails when an item has neither, when the map is stale, or when a static scan finds that a mapped GUI controller or CLI handler does not call the named entry point. Golden tests run every mapped command on its fixture through the CLI and through a direct call of the entry point and compare revision content hashes; repeat-identity tests run each mapped command twice in fresh processes with fixed `--clock` and `--seed` and compare stdout bytes, and compare the dry-run proposed content hash with the committed one."

## Context

Theme T15 (scriptable studio CLI for experiments). Experiments run the studio through its CLI; a result only transfers to the studio if both routes reach the same service code. This feature makes that relation explicit and checked: one map from every person-facing studio action and every studio command to the shared entry point (the "seam"), a static check that the named files really call it, and golden and repeat-identity tests for the commands that share a seam. These are verification checks (by construction): they are reported in the paper's method section and never counted as claim support.

A read-only survey of the code (2026-12-06) found that several CLI commands do not share an entry point with their GUI counterpart (for example `role run` vs the GUI's local "Make variations", `proposals reject` vs the candidate panel's rejection, CLI consent in the song vs the GUI consent store). The map must record such pairs honestly as divergent, with the reason, rather than claim parity.

## Clarifications

### Session 2026-12-06

- Q: Which items must the map cover? → A: Every IA catalogue item of kind `action` or `dialog` (docs/lab/engineering/rounds/round4/ux/ia-catalogue.json) and every command of the studio command table (`studio --help --json`). Pages, tabs, docks, menus, areas and panels are navigation containers and are out of scope.
- Q: What may an entry be? → A: Exactly one of: `seam` (a studio command, the shared entry point token, the CLI handler file and the GUI controller file(s) that call it, optionally a chain of files for a call reached through one helper), `cli_only` (a studio command with no GUI counterpart: lab, tool-safety, bench, report and record commands; the CLI handler file and the entry point it calls are still named and scanned), `divergent` (a GUI item and a CLI command that reach different entry points; both named with the reason; it is a known gap, listed in the report, never counted as parity), or `exempt` (a GUI item with no musical state to script, with an exemption class: presentation, playback, help, settings, storage, confirmation, extension, recording; the class carries its reason).
- Q: Where does the map live? → A: `docs/lab/reference/cli/parity-map.json` (hand-edited, beside the studio action audit; non-standard docs live under docs/lab per the repo layout rule) with its generated report `docs/lab/reference/cli/parity-report.md`. The R6 proposal named docs/cli/parity-map.json; the docs/lab location is a reversible lead decision.
- Q: Which commands get golden and repeat-identity tests? → A: Every command mapped as `seam` whose fixture can run offline on a single song file: the golden test compares the content hash of the revision the CLI produces (or the bytes it exports, or the result it reads) with the one the direct call of the named entry point produces on the same fixture; the repeat-identity test runs the command twice in fresh `midigenesis_ws` processes with `--clock` and `--seed` fixed and compares standard output bytes, and for writing commands compares the `--dry-run` proposed content hash with the committed one.
- Q: What is "the direct call of the entry point" in a golden case? → A: The call the GUI controller makes at the seam (for example `ws::stagePromotion` then `ws::commitPromotion` as the document layer does), on a fresh copy of the same fixture; the CLI side is the studio command run through the command core. So the golden test compares the CLI route with the GUI's route at the seam.
- Q: Does this feature change the studio action audit's coverage map where the survey found a different GUI path? → A: No. The audit (MG-694) keeps its own input; the parity map records such items as divergent and the report lists every audit mapping the parity map disagrees with, as a follow-up for engineering.
- Q: How does the static scan decide that a file "calls" an entry point? → A: The file's text contains the named call token exactly (for example `stagePromotion(`); comments count as text, so tokens are chosen with the opening parenthesis and namespace where needed. A missing file is a failure.
- Q: Which clock and seed do repeat runs use? → A: `--clock 2026-01-01T00:00:00Z --seed 1` for both runs of every command.
- Q: What does "stale" mean? → A: The map names an IA item or a studio command that no longer exists, misses one that exists, or the generated report differs from the committed one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One checked map from studio actions to the shared service seam (Priority: P1)

A maintainer or paper author looks up, for any studio action or studio command, which service entry point both routes use, or why the item has no CLI counterpart, or that the two routes diverge.

**Why this priority**: Without the map, experiment results run through the CLI cannot be related to the studio.

**Independent Test**: `governance.r6_cli_parity`.

**Acceptance Scenarios**:

1. **Given** the committed map, **When** the parity check runs, **Then** it exits 0 and reports 0 unmapped IA actions and dialogs, 0 unmapped studio commands, and the counts per entry kind.
2. **Given** a map entry whose named CLI handler or GUI controller file does not contain the named entry-point call, **When** the check runs, **Then** it fails and names the entry, the file and the missing call.
3. **Given** a new studio command or IA item without an entry, or an entry naming one that no longer exists, **When** the check runs, **Then** it fails as stale and names it.
4. **Given** an exempt entry with an unknown exemption class or an empty reason, **When** the check runs, **Then** it fails.

---

### User Story 2 - Golden parity through the CLI and the direct service call (Priority: P1)

The same fixture goes through the CLI command and through a direct call of the named entry point; the results are equal.

**Why this priority**: The static scan shows the call exists; the golden test shows the two routes give the same content.

**Independent Test**: `cli.r6_parity_golden` (and `cli.r6_parity_execute`, which runs every mapped seam command's fixture invocation and checks its documented exit code).

**Acceptance Scenarios**:

1. **Given** each seam command with a fixture, **When** the golden test runs, **Then** the content hash from the CLI equals the content hash from the direct entry-point call for 100% of them.
2. **Given** a seam command in the map without a golden case, **When** the golden test runs, **Then** it fails and names the command.

---

### User Story 3 - Repeat identity (Priority: P1)

Running a mapped command twice with the same fixture, clock and seed gives byte-identical output; a dry run predicts the committed content.

**Why this priority**: Experiments rely on reruns giving the same bytes.

**Independent Test**: `cli.r6_studio_repeat_identity`.

**Acceptance Scenarios**:

1. **Given** each seam command, **When** it runs twice in fresh processes with fixed `--clock` and `--seed`, **Then** standard output is byte-identical (100%).
2. **Given** each writing seam command, **When** it runs with `--dry-run` and then without, **Then** the proposed and committed content hashes are equal (100%).

### Edge Cases

- A command that changes nothing (a read) has the input revision's content hash on both routes; read results are compared as canonical JSON.
- A command whose CLI path reaches the seam through one helper (for example a merge action helper) names the chain; the scan checks every hop's file.
- `midigenesis_ws` is absent (Qt-free core build): the CLI tests print `skip: ...` and their OK line; the governance check needs only files.
- A divergent entry is not a failure; it is listed in the report with its reason and counted separately.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A hand-edited parity map MUST hold one entry for every IA action and dialog and every studio command, each of kind `seam`, `cli_only`, `divergent` or `exempt` with the fields of its kind.
- **FR-002**: `governance.r6_cli_parity` MUST fail on any unmapped or stale item, any entry missing required fields, any unknown exemption class, and any named file that does not contain the named entry-point call (static scan of the CLI handler, the GUI controller and every chain hop).
- **FR-003**: The check MUST write a deterministic report (`docs/lab/reference/cli/parity-report.md`) with counts per kind and the list of divergent pairs with reasons; a stale report fails the check.
- **FR-004**: `cli.r6_parity_golden` MUST run every seam command that has a fixture through the CLI and through a direct call of its entry point and compare content hashes; a seam command without a golden case fails the test.
- **FR-005**: `cli.r6_parity_execute` MUST run every seam command's fixture invocation through `midigenesis_ws` and check the documented exit code.
- **FR-006**: `cli.r6_studio_repeat_identity` MUST run every seam command twice in fresh processes with fixed `--clock` and `--seed` and compare standard output bytes, and for writing commands compare the dry-run and committed content hashes.
- **FR-007**: These checks MUST be described as verification checks (by construction) and never as claim support.
- **FR-008**: Divergent pairs found MUST be reported with reasons so engineering can schedule follow-ups; this feature changes no product behaviour.

### Key Entities

- **Parity entry**: item id (IA id or `studio:<command>`), kind, studio command, entry point token, CLI handler file, GUI controller files, chain hops (file, token), exemption class, reason.
- **Exemption class**: name and reason (presentation, playback, help, settings, storage, confirmation, extension, recording).
- **Golden case**: command, fixture, CLI invocation, direct call, compared value (revision content hash, export bytes hash or canonical read result).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 unmapped IA actions and dialogs and 0 unmapped studio commands.
- **SC-002**: 100% of named files contain their named entry-point calls (static scan).
- **SC-003**: 100% of seam commands give equal content through the CLI and the direct call.
- **SC-004**: 100% of repeated runs are byte-identical and 100% of dry-run hashes equal committed hashes.
- **SC-005**: The named tests pass: `ctest --preset windows-msvc-release -R "^(governance\.r6_cli_parity|cli\.r6_parity_execute|cli\.r6_parity_golden|cli\.r6_studio_repeat_identity)"`; evidence logs: the parity report and the golden and repeat-identity transcripts (`r6_parity_golden_transcript.txt`, `r6_studio_repeat_identity_transcript.txt` in the test binary folder).

## Assumptions

- The studio action audit's coverage map (MG-694) stays the audit's input; the parity map is a separate, finer map and may disagree with it where the survey found a different GUI path (recorded as divergent).
- No GUI automation: GUI parity is shown by the static scan at the seam only (lead decision D4).
- Offline: no provider is contacted; fixtures are small test songs built by the tests.
