# Feature Specification: Checks batch: accessibility review, owner walkthrough and screenshot inventory

**Feature Branch**: `feat/mg-847-checks-a11y-walkthrough`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-847 (R6-271) Checks batch: accessibility review, owner walkthrough and screenshot
inventory. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason).
Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts
in C++. Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its
planted defect, the parity record shows identical verdicts for all 3 ported scripts, `git ls-files` no longer lists
them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be
detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves three Round 3/4 evaluation checks into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| owner Narrator and high-contrast walkthrough check (MG-540) | `accessibility-review` | `governance.accessibility_review`, `governance.accessibility_review_negative` |
| owner walkthrough checklist check (MG-569) | `owner-walkthrough` | `governance.owner_walkthrough`, `governance.owner_walkthrough_negative` |
| native screenshot inventory: manifest build, check, dry-run plan check, self-test (MG-302/431/609) | `screenshot-inventory` | `governance.screenshot_inventory`, `governance.screenshot_inventory_selftest`, `ux.screenshot_inventory_plan` |

None of the three scripts has a separate Python harness under `tests/scripts/` (their negative cases are built into
the scripts' own self-tests); the self-tests move into the subcommands' planted cases. The process-starting parts of
the screenshot inventory (the offscreen dry-run plan and the native capture) move into a CMake script driver.

## Clarifications

### Session 2026-12-04

- Q: Does a window open? → A: No: any studio run is offscreen with a timeout.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the accessibility review, owner walkthrough and screenshot
inventory checks run as `mg_repo_check` subcommands under their old CTest names, with the same exit codes and defect
lines as the Python scripts gave.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.(accessibility_review|owner_walkthrough|screenshot_inventory)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `governance.accessibility_review` runs, **Then** it passes and prints
   `accessibility review: OK (8 scripts, N expected announcements, L limitations, R records)` with the same N, L and R
   the Python check printed.
2. **Given** the current tree, **When** `governance.owner_walkthrough` runs, **Then** it passes and prints
   `owner_walkthrough_check: OK (I items, F feedback entries)` with the same numbers the Python check printed.
3. **Given** the committed MG-302 and MG-609 screenshot manifests, **When** `governance.screenshot_inventory` runs,
   **Then** it passes and prints one `<feature> manifest OK ...` line per manifest (or the MG-609 pending line) and
   `screenshot_inventory: OK (...)`, identical to the Python check's output.
4. **Given** a Release build with the studio, **When** `ux.screenshot_inventory_plan` runs, **Then** the screenshot tool
   runs once offscreen in dry-run mode under a time limit, no window is shown and no image is written, and the plan
   check prints `screenshot plan: OK ...` as before.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks the accessibility review document, the owner walkthrough checklist or a screenshot manifest sees
the matching negative test fail its planted defect exactly as before.

**Why this priority**: a port that silently stops detecting defects is worse than no port.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.(accessibility_review_negative|owner_walkthrough_negative|screenshot_inventory_selftest)$"` passes.

**Acceptance Scenarios**:

1. **Given** a copy of the accessibility review document with one defect each (16 classes: performed without record,
   record missing date, record missing revision, participant without consent, record of another walkthrough,
   compliance claim, Narrator-verified claim, forbidden outcome wording, status not allowed, script field missing,
   script missing, empty limitation category, too few announcements, e-mail address, user-profile path, marker
   missing), **When** `accessibility-review` runs on it, **Then** it exits 1 with the same `ERROR ...` lines as the
   Python check, and `governance.accessibility_review_negative` prints
   `accessibility review selftest: all 16 defects detected`; the unmodified copy exits 0.
2. **Given** a copy of the owner walkthrough checklist with one defect each (15 classes: missing section, marker, time
   estimate, bad item id, missing item, missing reference, status not pending, performed without record, feedback
   without source, feedback bad date, no feedback statement, claim, e-mail, profile path, guide link), **When**
   `owner-walkthrough` runs on it, **Then** it exits 1 with the same `ERROR ...` lines, and
   `governance.owner_walkthrough_negative` prints `owner_walkthrough_check self-test: OK (15 planted defects detected)`
   (matching the registered `self-test: OK` expression); the unmodified copy exits 0.
3. **Given** a synthetic raw capture built into an MG-609 manifest, **When** one defect is injected (hash mismatch,
   missing reason, absolute path, owner review not pending, missing Round 4 surface, missing theme, uncommitted PNG,
   budget exceeded, dry-run entry in a manifest, plan missing a surface, plan that wrote an image), **Then** each of the
   11 defects is detected and `governance.screenshot_inventory_selftest` prints
   `screenshot_inventory selftest: all 11 defects detected`; the valid synthetic manifest passes.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each of the three scripts, that old and new gave identical verdicts on the
current tree and on every planted negative fixture, that the old files are gone, and that no CTest name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the three scripts;
the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-847/ctest-names.diff` (lists in
   `ctest-names-before.txt` and `ctest-names-after.txt`).
3. **Given** a ported script, **When** its replacement lands, **Then** the script is deleted in the same commit that
   switches its CTest registration.
4. **Given** the two Python checks outside this batch that load the claim patterns of the accessibility review script
   (the accessibility claims check and the Round 4 accessibility gate check), **When** the batch lands, **Then** they
   keep working with unchanged verdicts (`governance.accessibility_claims`, `governance.accessibility_claims_negative`
   and the Round 4 accessibility gate tests pass).

### Edge Cases

- The studio is not built (core-only preset): the three screenshot inventory tests are not registered, as before; the
  accessibility review and owner walkthrough checks register wherever they did before.
- The accessibility review document or the owner walkthrough checklist cannot be read: exit 2 with the old message.
- No MG-609 manifest exists: the screenshot check reports MG-609 as pending and passes, as before; a missing MG-302
  manifest fails.
- The dry-run tool fails or exceeds its time limit (580 s): `ux.screenshot_inventory_plan` fails with
  `screenshot plan: FAIL ...`; no window is shown in any case.
- The native capture (a person runs it on purpose, never a CTest) is driven by the same CMake driver; it never runs in
  this feature's tests.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1 | governance.accessibility_review | parity.md (accessibility-review current-tree) |
| US1-2 | governance.owner_walkthrough | parity.md (owner-walkthrough current-tree) |
| US1-3 | governance.screenshot_inventory | parity.md (screenshot-inventory current-tree) |
| US1-4 | ux.screenshot_inventory_plan | parity.md (plan-run), full-release-ctest.log |
| US2-1 | governance.accessibility_review_negative | parity.md (accessibility-review planted cases) |
| US2-2 | governance.owner_walkthrough_negative | parity.md (owner-walkthrough planted cases) |
| US2-3 | governance.screenshot_inventory_selftest | parity.md (screenshot-inventory planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-271.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |
| US3-4 | governance.accessibility_claims, governance.accessibility_claims_negative, Round 4 gate tests | full-release-ctest.log |

All evidence files live under `.autonomy/evidence/MG-847/`: `parity.md`, `ctest-names-before.txt`,
`ctest-names-after.txt`, `ctest-names.diff`, `named-tests.log` and `full-release-ctest.log`, each with command, exit
code, log sha256 and revision in `summary.md`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `accessibility-review`, `owner-walkthrough` and
  `screenshot-inventory` (with its modes `build`, `check`, `plan-check` and `self-test`), with the options the old
  scripts accepted where tests or guides pass them (`--root`, `--self-test`, `--raw`, `--evidence`, `--feature`,
  `--budget-bytes`, `--manifest`, `--plan`).
- **FR-002**: Each subcommand MUST print the same defect and summary lines, with the same exit codes (0 pass, 1
  defects, 2 unreadable input or usage error), as the script it replaces.
- **FR-003**: The screenshot manifest build MUST write the same manifest content as the Python build on the same raw
  capture (same keys, order and values).
- **FR-004**: Starting the screenshot tool (dry-run plan and native capture), its time limit and environment MUST be
  handled by a CMake script driver; the C++ program starts no process. The dry run always uses the offscreen platform.
- **FR-005**: The CTest registrations MUST keep the names `governance.accessibility_review`,
  `governance.accessibility_review_negative`, `governance.owner_walkthrough`, `governance.owner_walkthrough_negative`,
  `governance.screenshot_inventory`, `governance.screenshot_inventory_selftest` and `ux.screenshot_inventory_plan`
  and their pass expressions; `ctest -N` MUST list the same names before and after.
- **FR-006**: The planted defects of the three scripts' self-tests MUST become planted self-test cases of the
  subcommands, each still failing on its planted defect.
- **FR-007**: A parity record (tests/repo_check/parity, plus the full lines in the evidence `parity.md`) MUST show equal
  old and new verdicts on the current tree and on every planted negative fixture before the old files are deleted.
- **FR-008**: The three scripts MUST be deleted in the same commit that switches their registrations; Python checks
  outside the batch that used them MUST keep their verdicts.
- **FR-009**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download.
- **FR-010**: The e-mail, user-profile path and absolute-path defects MUST stay detected; no committed file of this
  feature (evidence logs included) may contain a user home path or a credential; parity runs happen under the slot's
  build or out folder, or their paths are redacted before commit.

### Key Entities

- **Planted case**: a temporary tree or input with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.
- **Screenshot manifest**: the committed JSON record of a native capture run (shots, hashes, coverage rows).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 7 of 7 named tests (`governance.accessibility_review`, `governance.accessibility_review_negative`,
  `governance.owner_walkthrough`, `governance.owner_walkthrough_negative`, `governance.screenshot_inventory`,
  `governance.screenshot_inventory_selftest`, `governance.r6_repo_check_batch_parity`) pass in the Release suite, and
  the preserved `ux.screenshot_inventory_plan` passes too.
- **SC-002**: 100% of parity cases (current tree plus 16 + 15 + 11 planted defects) show identical exit codes and
  defect lines for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 3 replaced files remain in
  `git ls-files`.
- **SC-004**: 0 windows shown during any test run of this feature.

## Assumptions

- The documents and manifests checked are UTF-8; the regular expressions of the old scripts are matched with the same
  semantics on that input (ASCII classes as in the old scripts; non-ASCII bytes count as word characters).
- Python checks outside this batch that load the claim patterns of a deleted script get a private copy of those
  patterns until their own batch ports them (MG-848 the accessibility claims check, MG-855 the Round 4 accessibility
  gate check).
- The native capture's registry snapshot and restore (Windows-only `reg` calls) cannot be portable; the capture tool
  already isolates every setting in temporary INI files, so the driver records an empty restore list. This is a
  documented reversible choice.
