# Feature Specification: Checks batch: round 4 and 5 doc checks (panel reference, A/B guides, journeys, accessibility gate)

**Feature Branch**: `feat/mg-855-checks-round4-5-docs`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-855 (R6-279) Checks batch: round 4 and 5 doc checks (panel reference, A/B guides,
journeys, accessibility gate). Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves
no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour:
unchanged verdicts in C++. Acceptance: every listed CTest name still exists and passes on main, each negative test
still fails on its planted defect, the parity record shows identical verdicts for all 5 ported scripts, `git ls-files`
no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass.
Failure that must be detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves five Round 4 and Round 5 documentation checks into it:

| Old check | New subcommand | CTest names (unchanged) |
|---|---|---|
| MG-605 panel reference generated from the IA catalogue (generator and checker) | `panel-reference` | `docs.panel_reference`, `docs.panel_reference_negative` |
| MG-625 prompt kit plan-quality A/B protocol defined before any claim | `prompt-kit-ab` | `docs.prompt_kit_ab_mg625`, `docs.prompt_kit_ab_negative` |
| MG-628 songwriter guide plan-quality A/B protocol defined before any claim | `songwriter-guide-ab` | `docs.songwriter_guide_ab_mg628`, `docs.songwriter_guide_ab_negative` |
| MG-606 Round 4 scripted journeys summary rendered from the task success record | `round4-journeys` | `docs.round4_scripted_journeys`, `docs.round4_scripted_journeys_negative` |
| MG-608 Round 4 accessibility gate report | `round4-accessibility-gate` | `governance.round4_accessibility_gate`, `governance.round4_accessibility_gate_negative` |

The Python negative harness of the panel reference (synthetic catalogue repositories with one seeded defect class
each) is folded into the subcommand's planted self-test; the other four checks carry their mutation self-tests inside,
and those cases move with them. The two generated documents (the panel reference and the scripted journeys summary)
stay byte for byte what a fresh render produces; the panel reference keeps its exact LF bytes.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The five checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the five documentation checks run as `mg_repo_check` subcommands
under their old CTest names, with the same exit codes, defect lines and summary lines as before.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(docs\.panel_reference|docs\.prompt_kit_ab_mg625|docs\.songwriter_guide_ab_mg628|docs\.round4_scripted_journeys|governance\.round4_accessibility_gate)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current IA catalogue and panel reference, **When** `docs.panel_reference` runs, **Then** it passes and
   prints `panel reference: 146 entries, 8 groups, 0 defects` (the same counts as before).
2. **Given** the current MG-625 protocol and prompt pins, **When** `docs.prompt_kit_ab_mg625` runs, **Then** it passes
   and prints `prompt kit A/B MG-625: 6 briefs, 2 arms, 2 providers, 3 seeds, 16 metrics, 4 pinned prompts, 0 defects`.
3. **Given** the current MG-628 protocol and prompt pins, **When** `docs.songwriter_guide_ab_mg628` runs, **Then** it
   passes and prints `songwriter guide A/B MG-628: 6 briefs, 2 arms, 2 providers, 3 seeds, 17 metrics, 7 pinned
   prompts, 4 capped runs, 0 defects`.
4. **Given** the current MG-606 record and summary, **When** `docs.round4_scripted_journeys` runs, **Then** it passes
   and prints `round4 scripted journeys: OK journeys=8 runs=3`.
5. **Given** the current gate test surface list and gate report, **When** `governance.round4_accessibility_gate` runs,
   **Then** it passes and prints `round4 accessibility gate: OK surfaces=18`.
6. **Given** the `--write` option, **When** `panel-reference --write` or `round4-journeys --write` runs on a valid
   input, **Then** the generated document equals, byte for byte, the document the Python generator wrote (LF line
   ends), and a following check passes; **Given** a catalogue with an input defect, **When** `panel-reference --write`
   runs, **Then** it exits 1 and leaves the document unchanged.
7. **Given** a missing or unreadable input (catalogue, record, protocol), **When** the subcommand runs, **Then** it
   reports the same verdict as before: `DEFECT input catalogue: ...` with exit 1 (panel reference), `round4 scripted
   journeys: cannot read the record (...)` with exit 2 (journeys), `prompt kit A/B MG-625: protocol missing (...)` with
   exit 1 (prompt kit), `ERROR docs/lab/engineering/rounds/round4/accessibility-gate.md: missing` with exit 1 (gate); an
   unknown option prints the usage text with exit 2 (journeys, gate).

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks one of the five documents sees the matching negative test catch it exactly as before.

**Why this priority**: a port that silently stops detecting defects is worse than no port.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(docs\.panel_reference|docs\.prompt_kit_ab|docs\.songwriter_guide_ab|docs\.round4_scripted_journeys|governance\.round4_accessibility_gate)_negative$"`
passes.

**Acceptance Scenarios**:

1. **Given** a synthetic catalogue repository with one seeded defect each (undocumented item, extra anchor, duplicate
   anchor in the catalogue or in the document, missing field, stale text, CRLF document, missing or malformed
   catalogue, unknown group, frequency or page, empty field, write refused on an input defect, missing reference),
   **When** `docs.panel_reference_negative` runs, **Then** each is reported with exit 1 and a `DEFECT <class>` line of
   the expected class, the clean repository passes with `8 entries, 2 groups, 0 defects`, a re-render is identical and
   LF only, and it prints `panel reference selftest: all 15 defects detected`.
2. **Given** the live MG-625 protocol with one mutation each (12 mutations: brief dropped, imitation wording, arm or
   provider dropped, seed dropped, too few metrics, stop rules empty, no-claim statement removed, benefit claimed,
   results section added, status changed, pinned hash drift), **When** `docs.prompt_kit_ab_negative` runs, **Then**
   every mutation is detected and it prints `self-test: 12/12 mutations detected`.
3. **Given** the live MG-628 protocol with one mutation each (16 mutations, including the owner-capped runs section,
   an approved capped run, the Claude cap need and a pin row), **When** `docs.songwriter_guide_ab_negative` runs,
   **Then** every mutation is detected and it prints `self-test: 16/16 mutations detected`.
4. **Given** the live MG-606 record with one defect each (stale summary, label, journey missing, incomplete run,
   participant claim) plus a write round trip, **When** `docs.round4_scripted_journeys_negative` runs, **Then** each
   is detected, the valid record is accepted and it prints `round4 scripted journeys selftest: all 5 defects detected`.
5. **Given** the live gate report with one defect each (surface missing, surface extra, result not pass, owner row
   missing, owner row not pending, unsupported claim), **When** `governance.round4_accessibility_gate_negative` runs,
   **Then** each is detected and it prints `round4 accessibility gate selftest: all 6 defects detected`.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each of the five checks, that old and new gave identical verdicts on the
current tree and on every planted negative fixture, that the old files and the harness are gone, and that no CTest
name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the five scripts or
the harness; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-855/ctest-names.diff` (lists in
   `ctest-names-before.txt` and `ctest-names-after.txt`).
3. **Given** a ported script, **When** its replacement lands, **Then** the script (and its harness) is deleted in the
   same commit that switches the CTest registration.

### Edge Cases

- A missing catalogue or malformed JSON: `DEFECT input catalogue: ...`, exit 1, `0 entries, 0 groups`.
- A panel reference with CRLF line ends: stale (the reference is compared byte for byte).
- A record that cannot be read: exit 2 for the journeys check.
- A claim sentence that negates itself ("not fully accessible"): no defect, as before.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1, US1-6 | docs.panel_reference | parity.md (panel-reference current-tree, write cases) |
| US1-2 | docs.prompt_kit_ab_mg625 | parity.md (prompt-kit-ab current-tree) |
| US1-3 | docs.songwriter_guide_ab_mg628 | parity.md (songwriter-guide-ab current-tree) |
| US1-4, US1-6 | docs.round4_scripted_journeys | parity.md (round4-journeys current-tree) |
| US1-5 | governance.round4_accessibility_gate | parity.md (round4-accessibility-gate current-tree) |
| US1-7 | docs.panel_reference_negative, docs.round4_scripted_journeys_negative, docs.prompt_kit_ab_negative | parity.md (missing-input planted cases) |
| US2-1 | docs.panel_reference_negative | parity.md (panel-reference planted cases) |
| US2-2 | docs.prompt_kit_ab_negative | parity.md (prompt-kit-ab planted cases) |
| US2-3 | docs.songwriter_guide_ab_negative | parity.md (songwriter-guide-ab planted cases) |
| US2-4 | docs.round4_scripted_journeys_negative | parity.md (round4-journeys planted cases) |
| US2-5 | governance.round4_accessibility_gate_negative | parity.md (round4-accessibility-gate planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-279.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |

All evidence files live under `.autonomy/evidence/MG-855/`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `panel-reference`, `prompt-kit-ab`, `songwriter-guide-ab`,
  `round4-journeys` and `round4-accessibility-gate`, accepting the options the old checks accepted (`--root`,
  `--self-test`, `--write` for the two generators, `--record` and `--doc` for the journeys check).
- **FR-002**: Each subcommand MUST print the same defect and summary lines, with the same exit codes, as the script it
  replaces; the generators MUST write the same bytes.
- **FR-003**: The CTest registrations MUST keep the ten names listed in the Context table and their pass expressions;
  `ctest -N` MUST list the same names before and after.
- **FR-004**: The cases of the panel reference harness MUST become planted self-test cases of the subcommand; the
  self-tests inside the four other checks MUST keep every case; each still fails on its planted defect.
- **FR-005**: A parity record (tests/repo_check/parity/r6-279.json, plus the full defect lines in the evidence
  `parity.md`) MUST show equal old and new verdicts on the current tree and on every planted negative fixture before
  the old files are deleted.
- **FR-006**: The five scripts and the harness MUST be deleted in the same commit that switches their registrations.
- **FR-007**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download; evidence files carry no user home
  paths, credentials or e-mail addresses. The feature changes no product code (no src/ file), and changes no generated
  document byte.

### Key Entities

- **Planted case**: a temporary tree with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 named tests (`docs.panel_reference`, `docs.prompt_kit_ab_mg625`, `docs.prompt_kit_ab_negative`,
  `docs.songwriter_guide_ab_mg628`, `docs.songwriter_guide_ab_negative`, `docs.round4_scripted_journeys`,
  `docs.round4_scripted_journeys_negative`, `governance.round4_accessibility_gate`,
  `governance.r6_repo_check_batch_parity`) pass in the Release suite, and the two other batch tests
  `docs.panel_reference_negative` and `governance.round4_accessibility_gate_negative` pass too.
- **SC-002**: 100% of parity cases (current tree plus every planted fixture) show identical exit codes and defect lines
  for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 6 replaced files remain in
  `git ls-files`; 0 bytes change in the two generated documents.

## Assumptions

- The generated documents keep naming the old `python -I scripts/...` generator commands in their headers: the render
  must stay byte-identical (verdicts must not change) and earlier batches kept such headers too (the IA catalogue page).
- The two A/B checks had no `--root` option; the subcommands take the repository root from `--root` (as every
  subcommand does), which is where the scripts found their inputs.
- Historical specs, evidence and research-owned documents that mention the old scripts are not edited; the references
  are reported to the lead.
