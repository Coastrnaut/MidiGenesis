# Feature Specification: Checks batch: research register, source register and research review

**Feature Branch**: `feat/mg-854-checks-research-register`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-854 (R6-278) Checks batch: research register, source register and research review.
Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people
and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts in C++.
Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted
defect, the parity record shows identical verdicts for all 4 ported scripts, `git ls-files` no longer lists them or
their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be
detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands, and
MG-850 (R6-274) added its research source register reader. This batch moves four more checks into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| research source register structure check (MG-140) | `research-register` | `governance.research_register` |
| source register duplicate and union-merge-damage validator (RP-174) | `source-register` | `governance.source_register_duplicates`, `governance.source_register_negative` |
| Round 3 research review gate (MG-316) | `research-review` | `research.review_gate`, `research.review_gate_negative` |
| experimental-protocol checker (MG-145), with its `check`, `freeze` and `manifest` actions | `protocol` | `governance.protocol`, `governance.protocol_negative` |

Each check has a Python harness under `tests/scripts/`: the research register harness (it is the
`governance.research_register` test itself and also runs the check on the live register), the source register harness
(directory layout, Markdown rules, usage and I/O errors, reader agreement, two temporary-git-repository merge cases),
the research review negative suite and the protocol harness (temporary protocol trees, `freeze`, `manifest`). Their
cases move into the subcommands' self-tests; the two git merge cases, which need to run `git`, move into a CMake
script driver.

## Clarifications

### Session 2026-12-04

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the research register, source register, research review and
protocol checks run as `mg_repo_check` subcommands under their old CTest names, with the same exit codes, defect lines
and summary lines as the Python scripts gave.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.research_register|governance\.source_register_duplicates|research\.review_gate|governance\.protocol)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `governance.research_register` runs, **Then** the live register check passes
   with the same `OK: N sources, 165/165 features covered (S by source, R by rationale)` line as the Python check, and
   the planted cases of the former harness are all rejected.
2. **Given** the current tree, **When** `governance.source_register_duplicates` runs, **Then** it passes and prints
   the same warning lines and `source register: 0 errors, W warnings` line as the Python validator.
3. **Given** the current tree, **When** `research.review_gate` runs, **Then** it passes and prints the same
   `research review: ... 13/13 plan sources, D decisions mapped, F review findings, 0 defects` line as the Python
   gate.
4. **Given** the current tree, **When** `governance.protocol` runs, **Then** it passes and prints the same
   `protocol clean (2 version(s), frozen [1], 30 tuning + 10 holdout prompts, human evidence pending)` line as the
   Python checker.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks the register, its Markdown view, the research review or the protocol sees the matching
negative test fail its planted defect exactly as before, including the union-merge damage a git merge of the
Markdown view can cause.

**Why this priority**: a port that silently stops detecting defects is worse than no port; the union-merge damage
detection protects the shared register from silent corruption.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.research_register|governance\.source_register_negative|research\.review_gate_negative|governance\.protocol_negative)$"` passes.

**Acceptance Scenarios**:

1. **Given** copies of the register with one defect each (the 39 negative and positive cases of the former harness:
   too few sources, empty and missing fields, duplicate and malformed ids, four-digit ids accepted, five-digit ids
   rejected, duplicate and malformed DOIs, bad URLs, dates, levels and categories, uncovered and unknown features,
   Round 3/4/6 informs rules, missing sources, inconsistent informs, clearance wording, wrong schema version, Markdown
   drift, a missing file and invalid JSON), **When** `research-register` runs on each, **Then** each defect exits 1
   with its named `ERROR` text, each accepted variant exits 0, a missing or invalid file exits 2, and
   `governance.research_register` passes.
2. **Given** the 23 built-in fixtures of the validator and the 19 non-git cases of its former harness (live register, built-in fixtures, directory layout:
   duplicate id, DOI and arXiv id, similar title as a warning that fails only with `--strict`, a stray file, a parse
   error, no header, a legacy file beside the register, JSON output; every Markdown rule; CRLF input; a missing path
   exits 2 with `ERROR io:`; a bad argument exits 2 with `ERROR usage:`; the register reader gives the same data from
   the folder, the register folder and a legacy file, and the committed files are canonical), **When** the self-test
   runs, **Then** every case gives its expected lines and exit code.
3. **Given** a temporary git repository whose two branches add the same source entry and feature row to the
   union-merged Markdown view, **When** they are merged and `source-register --markdown` runs on the result, **Then**
   it exits 1 with `ERROR register.duplicate_entry` and `ERROR register.duplicate_row_key`; **Given** two branches
   adding the same register file, **When** they are merged, **Then** git reports an add/add conflict on that file; and
   `governance.source_register_negative` passes only when all of this holds.
4. **Given** the committed register, review and plan with one defect each (the 20 mutations of the former suite),
   **When** the self-test runs, **Then** every mutation yields its named `ERROR <rule>` line and
   `research.review_gate_negative` prints `research review negative: 20/20 mutations rejected, 0 failures`.
5. **Given** a temporary protocol tree frozen with `protocol freeze 1`, **When** the 25 cases of the former harness
   run (an edited frozen version, a holdout hash mismatch, holdout id and text leaks, an unknown outcome metric,
   prompt overlap by id and by text, incomplete, unresolvable and valid manifests, machine-made or pending human
   evidence, the human-study status rules, ablation, fraction, count, empty prompt, predecessor, rationale and
   analysis defects, and a refused second freeze), **Then** each defect exits 1 with its expected words, each clean
   case exits 0, and `governance.protocol_negative` passes.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each ported script, that old and new gave identical verdicts on the current
tree and on every planted negative fixture, that the old files are gone, and that no CTest name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the four check
scripts nor their four harnesses; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-854/ctest-names.diff`.
3. **Given** a ported script, **When** its replacement lands, **Then** the script and its harness are deleted in the
   same commit that switches its CTest registration.
4. **Given** a protocol tree, **When** `protocol freeze N` runs on a draft version that passes the check, **Then** the
   index records the same status, sha256 and fields (in the same JSON layout) as the Python `freeze` wrote; a frozen
   version or a failing check is refused with `REFUSED ...` and exit 1.

### Edge Cases

- An input cannot be read: exit 2 with the old message shape (`ERROR cannot read ...`, `ERROR input: ...`,
  `ERROR io: ...` or `error: cannot read ...`).
- The source register validator gets a single file: a legacy pretty-printed register or a JSON Lines register,
  told apart by content as before.
- The protocol check finds no human-study status record: that rule is skipped as before.
- Malformed protocol data (a missing key or a wrong type): exit 2 with `error: malformed protocol data: ...`.
- A title with non-ASCII letters: it is folded to the same comparison key as before for the characters the register
  contains (see Assumptions).
- No git on the machine: `governance.source_register_negative` cannot run its merge cases and fails, as the harness
  did.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1, US2-1 | governance.research_register | parity.md (research-register current-tree and planted cases) |
| US1-2 | governance.source_register_duplicates | parity.md (source-register current-tree) |
| US1-3 | research.review_gate | parity.md (research-review current-tree) |
| US1-4 | governance.protocol | parity.md (protocol current-tree) |
| US2-2, US2-3 | governance.source_register_negative | parity.md (source-register planted cases) |
| US2-4 | research.review_gate_negative | parity.md (research-review planted cases) |
| US2-5, US3-4 | governance.protocol_negative | parity.md (protocol planted cases, freeze) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-278.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |

All evidence files live under `.autonomy/evidence/MG-854/`: `parity.md`, `ctest-names-before.txt`,
`ctest-names-after.txt`, `ctest-names.diff`, `named-tests.log` and `full-release-ctest.log`, each with command, exit
code, log sha256 and revision in `summary.md`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `research-register` (`--file`, `--register`),
  `source-register` (`--register`, `--markdown`, `--format text|json`, `--strict`), `research-review` (`--sources`,
  `--review`, `--plan`) and `protocol` (`check`, `freeze VERSION [--by NAME]`, `manifest FILE`), each with `--root`
  and a `--self-test` for the planted cases.
- **FR-002**: Each subcommand MUST print the same defect and summary lines, on the same output stream, with the same
  exit codes (0 pass, 1 defects, 2 unreadable input or usage error), as the script it replaces; no new exit code is
  introduced.
- **FR-003**: The register MUST be read through the shared register reader of MG-850 (same precedence and data as the
  Python reader).
- **FR-004**: The union-merge damage rules of the Markdown view (conflict markers, duplicate headings, entries, fields,
  rows and row keys, broken rows) and the duplicate rules of the register (id, DOI, arXiv id, feature, header count,
  id mismatch, stray file, legacy file beside the register) MUST stay at full strength.
- **FR-005**: The git merge cases MUST run in a CMake script driver; the C++ program starts no process.
- **FR-006**: The CTest registrations MUST keep the 7 names `governance.research_register`,
  `governance.source_register_duplicates`, `governance.source_register_negative`, `research.review_gate`,
  `research.review_gate_negative`, `governance.protocol` and `governance.protocol_negative`, and their pass
  expressions where they had one; `ctest -N` MUST list the same names before and after.
- **FR-007**: The planted cases of the four harnesses MUST become planted self-test cases (or driver steps), each still
  failing on its planted defect; no harness stays in Python.
- **FR-008**: A parity record (tests/repo_check/parity/r6-278.json, plus the full lines in the evidence `parity.md`)
  MUST show equal old and new verdicts on the current tree and on every planted negative fixture before the old files
  are deleted.
- **FR-009**: The four check scripts and the four harnesses MUST be deleted in the same commit that switches their
  registrations; references in engineering docs and scripts to the deleted files MUST point at the subcommands.
- **FR-010**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download; no product source (src/, mg_core)
  changes (checks, registrations and docs only).
- **FR-011**: No committed file of this feature (evidence logs included) may contain a user home path or a credential;
  parity runs happen under the slot's out folder, or their paths are redacted before commit.

### Key Entities

- **Planted case**: a temporary tree or input with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.
- **Source register**: the research source list with its feature map and excluded candidates, stored one file per
  entry, with a union-merged Markdown view.
- **Protocol tree**: the version index, preregistrations, prompt sets, human-evidence and human-study records.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 named tests (`governance.research_register`, `governance.source_register_duplicates`,
  `research.review_gate`, `governance.protocol`, `governance.r6_repo_check_batch_parity`) pass in the Release suite,
  and the other 3 preserved names of the batch pass too.
- **SC-002**: 100% of parity cases (current tree plus every planted defect of the four checks) show identical exit
  codes and defect lines for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 4 replaced check scripts and 0 of
  the 4 harnesses remain in `git ls-files`.
- **SC-004**: 0 outbound connections and 0 processes started by the C++ program in any test of this feature.

## Assumptions

- The register, review, plan and protocol files are UTF-8. Python's Unicode-aware title folding (NFKC, casefold and
  Unicode word classes) is reproduced for the characters the register can reasonably hold (ASCII, Latin-1, Latin
  Extended-A, Greek and Cyrillic letters, common compatibility forms); the parity run on the current tree verifies it.
- The Python register reader stays: Python scripts outside this batch still import it (research backlog and workspace
  ADR check). This is the MG-850 decision, unchanged.
- One C++ register reader (reversible lead decision, lead request 2026-12-04): MG-850 and MG-851 each added a reader
  (tools/repo_check/helpers/source_register.h and tools/repo_check/checks/source_register.h). The provider-privacy and
  evaluation-protocol checks now read the register through the helper (a `loadSources` entry point added there) and the
  checks/ copy is deleted. The recorded R6-272 and R6-275 verdicts of both checks are reproduced (52/52,
  .autonomy/evidence/MG-854/reader-consolidation.log); R6-274 already used the helper. Reversible by restoring the
  deleted header from git history.
- The one-off RP-174 merge replay script imports the validator being deleted and has no caller, test or CTest; it is
  retired with the validator (it stays in git history) as a reversible lead decision.
- The research register check reads the last Round 6 MG id from the Round 6 id map exactly as the ledger tool derives
  it (the extend's last id plus every amendment id).
