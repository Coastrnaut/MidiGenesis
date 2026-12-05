# Feature Specification: Checks batch: governance core (architecture, Qt-free core, privacy, threat model)

**Feature Branch**: `feat/mg-848-checks-gov-core-arch`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-848 (R6-272) Checks batch: governance core (architecture, Qt-free core, privacy,
threat model). Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim
reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the core
guards run in C++ with unchanged verdicts. Acceptance: every listed CTest name still exists and passes on main, each
negative test still fails on its planted defect, the parity record shows identical verdicts for all 7 ported scripts,
`git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes. Failure that
must be detectable: a guard verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves the seven governance core guards into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| architecture rules (include, link and construct rules, ADR traceability) | `architecture` | `governance.architecture`, `governance.architecture_negative` |
| Qt-free core include guard (B6) | `qt-free-core` | `governance.qt_free_core`, `governance.qt_free_core_selftest` |
| Qt forward-declaration guard | `qt-forward-decl` | `governance.qt_forward_decl`, `governance.qt_forward_decl_negative` |
| workspace database access guard (MG-322/323) | `workspace-access` | `governance.workspace_access`, `governance.workspace_access_negative`, `governance.workspace_access_negative_sql` |
| unsupported accessibility claims (MG-541) | `accessibility-claims` | `governance.accessibility_claims`, `governance.accessibility_claims_negative` |
| provider privacy notice and review (MG-495) | `provider-privacy` | `governance.provider_privacy`, `governance.provider_privacy_negative` |
| threat register, generated threat model and tool-surface policy (MG-144) | `threat-model` | `governance.threat_model`, `governance.threat_model_negative` |

The three Python negative harnesses that drive these scripts (architecture, threat model, provider privacy) are folded
into the subcommands' planted self-tests. `governance.qt_free_core` and `governance.architecture` are guards named by
the project rules (CLAUDE.md): their verdicts must not change, and the configure-time `mg_core` link check stays as it
is.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The core guards run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the seven governance core guards run as `mg_repo_check`
subcommands under their old CTest names, with the same exit codes, defect lines and pass lines as the Python scripts
gave.

**Why this priority**: it is the purpose of the feature: the guards move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.(architecture|qt_free_core|qt_forward_decl|workspace_access|accessibility_claims|provider_privacy|threat_model)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `governance.architecture` runs, **Then** it passes and prints
   `architecture clean (N source files, R rules, A ADRs, T linked targets)` with the same numbers the Python check
   printed.
2. **Given** the current tree, **When** `governance.qt_free_core` runs, **Then** it passes and prints the same covered
   directory line and `qt_free_core_check: OK (N files, no Qt or network includes)` as before.
3. **Given** the current tree, **When** `governance.qt_forward_decl` runs, **Then** it passes and prints
   `qt_forward_decl_check: OK`.
4. **Given** the current tree, **When** `governance.workspace_access` runs, **Then** it passes and prints
   `workspace_access_check: OK (N files scanned, 10 commands)` with the same N as before.
5. **Given** the current tree, **When** `governance.accessibility_claims` runs, **Then** it passes and prints
   `accessibility claims: OK (N files scanned, 0 unsupported claims)` with the same N as before.
6. **Given** the current tree, **When** `governance.provider_privacy` runs, **Then** it passes and prints
   `provider privacy: OK (3 provider sections, S sources, 0 blanket claims)` with the same S as before.
7. **Given** the current tree, **When** `governance.threat_model` runs, **Then** it passes, the regenerated threat
   model equals the committed `threat-model.md` byte for byte, and it prints
   `threat model clean (N threats, F scanned files, A allowlist entries)` with the same numbers as before.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who plants a Qt include in the core, an architecture violation, a privacy defect or a threat register
defect sees the matching negative test catch it exactly as before.

**Why this priority**: a guard port that silently stops detecting defects is worse than no port; the Qt-free core rule
is a project rule.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.(architecture_negative|qt_free_core_selftest|qt_forward_decl_negative|workspace_access_negative|workspace_access_negative_sql|accessibility_claims_negative|provider_privacy_negative|threat_model_negative)$"`
passes.

**Acceptance Scenarios**:

1. **Given** a copy of the core sources with one planted Qt or network include each (Qt class header, Qt module path,
   lower-case Qt header, generated uic file, `__has_include`, Winsock, WinHTTP, curl, POSIX socket, QtNetwork, a core
   header), **When** `qt-free-core` runs on it, **Then** each is refused with exit 1 and a `REFUSED <file>:<line>`
   line naming the header class; comments, string and raw-string literals, a repository header named like a Qt header
   and the excluded Qt header folders are not refused; a core module list without `core` or with a missing folder exits
   2; `governance.qt_free_core_selftest` prints `self-test: OK`.
2. **Given** a synthetic repository with one architecture defect each (core includes Qt, a network header or an outer
   layer header; a front end links Qt or the studio, directly or transitively; a provider adapter, network object,
   consent grant, workspace store write or workspace open outside its allowed files; an ADR not listing its rule, not
   Accepted, or missing), **When** `architecture` runs, **Then** it exits 1 with the same `ARCH ...` or `ADR ...`
   line as the Python check; commented includes, type mentions and allowed files exit 0.
3. **Given** the forward-declaration fixtures, **When** `governance.qt_forward_decl_negative` runs, **Then** every line
   marked `// EXPECT` of the bad fixture is reported, the good fixture reports nothing, and the test prints
   `self-test: OK`.
4. **Given** the fixture repository with a direct database call in a front end, **When**
   `governance.workspace_access_negative` runs, **Then** the check exits 1 (the test expects the failure); **Given**
   the fixture with values spliced into adapter SQL, **When** `governance.workspace_access_negative_sql` runs, **Then**
   both call sites (`spliced.cpp:4` and `spliced.cpp:6`) are reported.
5. **Given** planted documents with an unsupported accessibility claim each (compliance, full accessibility,
   Narrator or high-contrast verified, conformance, a spec claim, a translatable studio string), **When**
   `governance.accessibility_claims_negative` runs, **Then** every claim is detected, negated, exempt-section, archived,
   out-of-scope-spec and quoted-mention texts are accepted, and it prints
   `accessibility claims selftest: all N claims detected, M allowed texts accepted`.
6. **Given** copies of the privacy notice, the review and the research register with one defect each (missing
   section, labelled line or unknown statement, missing source, offline section without "no provider", missing check
   date, unattributed blanket claim, unknown source, missing marker, follow-up defect, too few recipients, e-mail,
   profile path, key-shaped text), **When** `governance.provider_privacy_negative` runs, **Then** every defect is
   detected with exit 1 and its expected message, the clean copy and an attributed provider quotation pass, and it
   prints `provider privacy selftest: all N defects detected`.
7. **Given** a synthetic threat register with one defect each (missing or unregistered test, planned feature out of
   range or missing, missing field, bad category or scale, too few threats, missing category or area coverage,
   duplicate id, stale model, seeded shell call, unallowlisted process, raw socket, shell program string, allowlist
   entry without justification or unused), **When** `governance.threat_model_negative` runs, **Then** each is reported
   with exit 1 and its `THREAT`, `REGISTER`, `STALE`, `SURFACE` or `ALLOWLIST` line; the clean register, commented
   calls and unscanned studio code exit 0, and the generated model shows the weakest mitigation status.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each of the seven scripts, that old and new gave identical verdicts on the
current tree and on every planted negative fixture, that the old files and harnesses are gone, and that no CTest name
was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the seven scripts or
their three harnesses; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-848/ctest-names.diff` (lists in
   `ctest-names-before.txt` and `ctest-names-after.txt`).
3. **Given** a ported script, **When** its replacement lands, **Then** the script and its harness are deleted in the
   same commit that switches the CTest registration.
4. **Given** the Python guide fact check outside this batch that read the blanket privacy phrase list from the deleted
   provider privacy script, **When** the batch lands, **Then** it keeps working with unchanged verdicts (its CTests
   `docs.guide_privacy_security`, `docs.guide_ai_composer`, `docs.guide_developer_architecture` and
   `docs.guide_facts_negative` pass).

### Edge Cases

- A rules file, register, notice or review that cannot be read or parsed: exit 2, as before.
- A core module listed in the build file without a folder, or a required core module missing from the list: the
  Qt-free core guard exits 2 (layout error) instead of passing.
- A future layer or target named by an architecture rule that does not exist yet: the rule is inert, as before.
- Repository files are enumerated from the git file list passed by the CTest driver; without a list (planted trees,
  fixtures) the folder is walked with the same pruning as before.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1 | governance.architecture | parity.md (architecture current-tree) |
| US1-2 | governance.qt_free_core | parity.md (qt-free-core current-tree) |
| US1-3 | governance.qt_forward_decl | parity.md (qt-forward-decl current-tree) |
| US1-4 | governance.workspace_access | parity.md (workspace-access current-tree) |
| US1-5 | governance.accessibility_claims | parity.md (accessibility-claims current-tree) |
| US1-6 | governance.provider_privacy | parity.md (provider-privacy current-tree) |
| US1-7 | governance.threat_model | parity.md (threat-model current-tree) |
| US2-1 | governance.qt_free_core_selftest | parity.md (qt-free-core planted cases) |
| US2-2 | governance.architecture_negative | parity.md (architecture planted cases) |
| US2-3 | governance.qt_forward_decl_negative | parity.md (qt-forward-decl planted cases) |
| US2-4 | governance.workspace_access_negative, governance.workspace_access_negative_sql | parity.md (workspace-access fixtures) |
| US2-5 | governance.accessibility_claims_negative | parity.md (accessibility-claims planted cases) |
| US2-6 | governance.provider_privacy_negative | parity.md (provider-privacy planted cases) |
| US2-7 | governance.threat_model_negative | parity.md (threat-model planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-272.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |
| US3-4 | docs.guide_privacy_security, docs.guide_facts_negative | full-release-ctest.log |

All evidence files live under `.autonomy/evidence/MG-848/`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `architecture`, `qt-free-core`, `qt-forward-decl`,
  `workspace-access`, `accessibility-claims`, `provider-privacy` and `threat-model`, accepting the options the old
  scripts accepted where tests or guides pass them (`--root`, `--self-test`, and `--write` for the threat model).
- **FR-002**: Each subcommand MUST print the same defect and summary lines, with the same exit codes (0 pass, 1
  defects, 2 unreadable input or layout error), as the script it replaces.
- **FR-003**: The threat-model subcommand MUST render the threat model byte-identical to the Python renderer, so the
  committed `threat-model.md` is neither stale nor rewritten by the port.
- **FR-004**: The CTest registrations MUST keep the fifteen names listed in the Context table and their pass
  expressions; `ctest -N` MUST list the same names before and after.
- **FR-005**: The negative cases of the three Python harnesses MUST become planted self-test cases of the subcommands
  (run by the `_negative` tests), each still failing on its planted defect; the self-tests already inside the scripts
  (Qt-free core, forward declarations, accessibility claims) MUST keep every case.
- **FR-006**: A parity record (tests/repo_check/parity/r6-272.json, plus the full defect lines in the evidence
  `parity.md`) MUST show equal old and new verdicts on the current tree and on every planted negative fixture before
  the old files are deleted.
- **FR-007**: The seven scripts and three harnesses MUST be deleted in the same commit that switches their
  registrations; scripts outside the batch that used them MUST keep their verdicts.
- **FR-008**: The configure-time `mg_core` link check MUST stay unchanged, and `governance.qt_free_core` and
  `governance.architecture` MUST still fail on a planted violation (same names, same strength).
- **FR-009**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download; evidence files carry no user home
  paths, credentials or e-mail addresses.

### Key Entities

- **Planted case**: a temporary tree with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 12 of 12 named tests (`governance.architecture`, `governance.architecture_negative`,
  `governance.qt_free_core`, `governance.qt_free_core_selftest`, `governance.qt_forward_decl`,
  `governance.qt_forward_decl_negative`, `governance.workspace_access`, `governance.workspace_access_negative`,
  `governance.accessibility_claims`, `governance.provider_privacy`, `governance.threat_model`,
  `governance.r6_repo_check_batch_parity`) pass in the Release suite, and the other four negative tests of the batch
  (`governance.workspace_access_negative_sql`, `governance.accessibility_claims_negative`,
  `governance.provider_privacy_negative`, `governance.threat_model_negative`) pass too: the 15 batch tests of the
  Context table plus `governance.r6_repo_check_batch_parity`, 16 in total.
- **SC-002**: 100% of parity cases (current tree plus every planted fixture) show identical exit codes and defect lines
  for old and new.
- **SC-003**: 0 differing bytes between the C++ and the Python threat model rendering of the committed register.
- **SC-004**: 0 names differ between the before and after `ctest -N` lists; 0 of the 10 replaced files remain in
  `git ls-files`.

## Assumptions

- The inputs (sources, documents, registers) are mostly ASCII; text matching follows the old scripts' rules, with
  Python's code-point truncation and whitespace rules reproduced for the quoted excerpts in defect lines.
- The generated threat model keeps naming the old generator command in its header, because the output must stay
  byte-identical (the same choice MG-844 made for the UX inventory); the STALE hint names the `--write` option.
- Scripts outside this batch that read data from a deleted script get a private verbatim copy of that data until their
  own batch ports them (the guide fact check, MG-849, gets the blanket privacy phrase list), the same rule MG-847
  applies to the accessibility claim patterns.
- MG-847 ports the accessibility review check in parallel and gives the accessibility claims script a private copy of
  its claim patterns; this batch deletes that script, so whichever branch merges second resolves the modify/delete
  conflict by keeping the deletion. The C++ accessibility-claims subcommand holds its own verbatim copy of the patterns.
