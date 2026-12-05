# Feature Specification: Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide)

**Feature Branch**: `feat/mg-849-checks-user-guides`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-849 (R6-273) Checks batch: user guides (guide facts, audit facts, audit fields, song
and album guide). Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim
reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the guide
checks run in C++ with unchanged verdicts. Acceptance: every listed CTest name still exists and passes on main, each
negative test still fails on its planted defect, the parity record shows identical verdicts for all 4 ported scripts,
`git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named
here pass. Failure that must be detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves the four user-guide checks into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| Round 3 guide fact checker (MG-575..577: AI composer, privacy and security, developer architecture guides) | `guide-facts` | `docs.guide_ai_composer`, `docs.guide_privacy_security`, `docs.guide_developer_architecture`, `docs.guide_facts_negative` |
| user-guide facts against recorded evidence and code (RP-178 F8-02, F8-03) | `guide-audit-facts` | `docs.guide_audit_facts`, `docs.guide_audit_facts_negative` |
| recorded-field documentation check (fix after MG-180) | `audit-fields` | `docs.audit_fields`, `docs.audit_fields_selftest` |
| song and album guide against the live product catalogues (MG-640) | `song-album-guide` | `docs.song_album_guide_mg640`, `docs.song_album_guide_negative` |

`docs.guide_facts_negative` is not among the named tests of the feature prompt but is registered on the same script;
it keeps its name and pass expression. None of the four scripts has a separate Python harness under `tests/scripts/`
(the inventory's "via harness" column is empty for all four; their negative cases are built into the scripts' own
self-tests), so the self-tests move into the subcommands' planted cases. The song and album guide check reads the live
catalogues of the built tools; starting those tools moves into a CMake script driver, so the C++ program starts no
process. Its list of pending Round 5 ids already holds only MG-633 (MG-636/637/638/641 passed and were removed
earlier); the port keeps that list.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The guide checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the four guide checks run as `mg_repo_check` subcommands under
their old CTest names, with the same exit codes, summary lines and defect lines as the Python scripts gave.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^docs\.(guide_ai_composer|guide_privacy_security|guide_developer_architecture|guide_audit_facts|audit_fields|song_album_guide_mg640)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `docs.guide_ai_composer`, `docs.guide_privacy_security` and
   `docs.guide_developer_architecture` run, **Then** each passes and prints
   `guide facts <guide>: OK (F facts, C codes, L links, P paths)` with the same F, C, L and P the Python check printed
   (53/18/11/88, 38/10/9/77 and 35/5/17/61 on the tree the feature started from).
2. **Given** the current tree, **When** `docs.guide_audit_facts` runs, **Then** it passes and prints
   `guide audit facts: 17 checks, 0 defects` as the Python check did.
3. **Given** the current tree, **When** `docs.audit_fields` runs, **Then** it passes and prints
   `audit_fields_doc_check: OK`.
4. **Given** a Release build with the CLI, the studio workspace tools and both MCP servers, **When**
   `docs.song_album_guide_mg640` runs, **Then** the tools are started by the CMake driver under a time limit, their
   catalogues are read from their live output (never from a copy), and the check prints
   `song album guide: S steps, C commands, T tools, M metrics, P presets checked; 0 defects` with the same numbers the
   Python check printed (15 steps, 31 commands, 23 tools, 10 metrics, 1 preset on the tree the feature started from).

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks one of the guides, the recorded audit field lists or the song and album guide sees the matching
negative test fail its planted defect exactly as before.

**Why this priority**: a port that silently stops detecting defects is worse than no port.

**Independent Test**: `ctest --preset windows-msvc-release -R "^docs\.(guide_facts_negative|guide_audit_facts_negative|audit_fields_selftest|song_album_guide_negative)$"` passes.

**Acceptance Scenarios**:

1. **Given** each of the three Round 3 guides with one planted defect per class (12 common classes: section, file,
   symbol, test, code, required-code, path, link, adr, claim, secret, wording; plus 4 privacy-security cases: three
   threat-table defects and one retention promise; plus 5 developer-architecture cases: four dependency-rule defects
   and one ADR index defect), **When** `guide-facts` checks the mutated guide, **Then** a finding of the planted class
   is reported, and `docs.guide_facts_negative` prints `guide facts selftest: all 45 defects detected`; the live
   guides give no finding.
2. **Given** the guide audit inputs with one planted defect each (12 cases: uncited run record, old per-song estimate,
   recorded cost above the guide figure, missing run record, no-real-run sentence, no Budget section, cannot-recover
   text, missing workspace recovery link, missing After a crash heading, uncited recovery test, missing recovery test
   source, prompt not in code), **When** `guide-audit-facts` checks them, **Then** each gives at least one defect, and
   `docs.guide_audit_facts_negative` prints `guide audit facts selftest: all 12 defects detected`.
3. **Given** the parser and comparison cases of the audit field self-test (code arrays named in comments are ignored,
   only tables under `## Recorded fields` count, a missing field, an extra field, a missing row), **When**
   `audit-fields --self-test` runs, **Then** every case holds and `docs.audit_fields_selftest` prints
   `audit_fields_doc_check: self-test OK`.
4. **Given** the song and album guide with one planted defect per class (11 classes: unknown command, unknown option,
   unknown tool, unknown metric, unknown preset, step without a command, missing policy statement, quality claim,
   pending id outside its section, stale generated block, missing generated block), **When** `song-album-guide
   --self-test` runs on the live catalogues, **Then** each class is detected and `docs.song_album_guide_negative`
   prints `song album guide selftest: all 11 defects detected`.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each of the four scripts, that old and new gave identical verdicts on the
current tree and on every planted negative fixture, that the old files are gone, and that no CTest name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the four scripts;
the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-849/ctest-names.diff` (lists in
   `ctest-names-before.txt` and `ctest-names-after.txt`).
3. **Given** a ported script, **When** its replacement lands, **Then** the script is deleted in the same commit that
   switches its CTest registration.
4. **Given** the user guides that name a checker command (AI composer, developer architecture, privacy and security,
   song and album guide), **When** the batch lands, **Then** they name the `mg_repo_check` subcommand instead of the
   deleted script, and every guide check still passes (product source comments are outside this batch's boundary).

### Edge Cases

- The Qt workspace tools are not built (core-only preset): the two song and album guide tests are not registered, as
  before; the other eight register wherever they did before.
- A guide or input file cannot be read: the same message and exit code as the Python check (exit 2 for an unreadable
  Round 3 guide or an unknown guide name; `missing <file>` findings for the audit field sources).
- A product tool for the song and album guide is missing, fails or exceeds its time limit (120 s per call): the check
  exits 2 with `song album guide: catalogue unavailable: ...` or `song album guide: tool not found: ...`; each of the
  two song and album tests keeps its 300 s limit.
- `--write` (regenerate the guide's reference block) refuses while other defects exist, as before; it is run by a person
  through the same CMake driver, never by a CTest.
- The blanket privacy phrase list that the guide fact checker used to load from the provider privacy checker is kept in
  the new subcommand itself, so the guide check does not depend on another batch's file.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1 | docs.guide_ai_composer, docs.guide_privacy_security, docs.guide_developer_architecture | parity.md (guide-facts current-tree) |
| US1-2 | docs.guide_audit_facts | parity.md (guide-audit-facts current-tree) |
| US1-3 | docs.audit_fields | parity.md (audit-fields current-tree) |
| US1-4 | docs.song_album_guide_mg640 | parity.md (song-album-guide current-tree) |
| US2-1 | docs.guide_facts_negative | parity.md (guide-facts planted cases) |
| US2-2 | docs.guide_audit_facts_negative | parity.md (guide-audit-facts planted cases) |
| US2-3 | docs.audit_fields_selftest | parity.md (audit-fields self-test) |
| US2-4 | docs.song_album_guide_negative | parity.md (song-album-guide planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-273.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |
| US3-4 | the guide checks of US1 | named-tests.log |

All evidence files live under `.autonomy/evidence/MG-849/`: `parity.md`, `ctest-names-before.txt`,
`ctest-names-after.txt`, `ctest-names.diff`, `named-tests.log` and `full-release-ctest.log`, each with command, exit
code, log sha256 and revision in `summary.md`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `guide-facts` (`--guide NAME`, `--self-test`),
  `guide-audit-facts` (`--self-test`), `audit-fields` (`--self-test`) and `song-album-guide` (`--catalogue DIR` with
  the catalogue files written by the driver, `--guide PATH`, `--write`, and the live-catalogue self-test as the run
  mode `self-test`, which the driver passes when the old `--self-test` was requested), each also accepting `--root`;
  parity-only options (`--text`, `--plant`) are listed in contracts/cli.md.
- **FR-002**: Each subcommand MUST print the same defect and summary lines, with the same exit codes (0 pass, 1
  defects, 2 unreadable input, missing tool or catalogue, or usage error), as the script it replaces; no new exit code
  or output channel is introduced.
- **FR-003**: Starting the product tools for the song and album guide (usage texts, MCP `tools/list` over stdio with
  pagination, a fresh workspace, the metric catalogue and the preset list), their time limits and environment MUST be
  handled by a CMake script driver; the C++ program starts no process.
- **FR-004**: The CTest registrations MUST keep the names `docs.guide_ai_composer`, `docs.guide_privacy_security`,
  `docs.guide_developer_architecture`, `docs.guide_facts_negative`, `docs.guide_audit_facts`,
  `docs.guide_audit_facts_negative`, `docs.audit_fields`, `docs.audit_fields_selftest`, `docs.song_album_guide_mg640`
  and `docs.song_album_guide_negative` and their pass expressions; `ctest -N` MUST list the same names before and
  after.
- **FR-005**: The planted defects of the four scripts' self-tests MUST become planted self-test cases of the
  subcommands, each still failing on its planted defect.
- **FR-006**: A parity record (tests/repo_check/parity, plus the full lines in the evidence `parity.md`) MUST show equal
  old and new verdicts on the current tree and on every planted negative fixture before the old files are deleted.
- **FR-007**: The four scripts MUST be deleted in the same commit that switches their registrations; the user guides
  that name a deleted script as their checker command MUST name the new subcommand (historical records under docs/lab
  are research-owned and keep their text).
- **FR-008**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download.
- **FR-009**: The e-mail, user-profile path and key-shaped text defects MUST stay detected; no committed file of this
  feature (evidence logs included) may contain a user home path or a credential; parity runs happen under the slot's
  build or out folder, or their paths are redacted before commit.

### Key Entities

- **Planted case**: a mutated in-memory copy of a guide or input with one defect, used both by the self-test and by the
  parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.
- **Live catalogue**: the commands, MCP tools, metrics and presets read from the built tools' output on every run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 10 of 10 named tests (`docs.guide_ai_composer`, `docs.guide_developer_architecture`,
  `docs.guide_privacy_security`, `docs.guide_audit_facts`, `docs.guide_audit_facts_negative`, `docs.audit_fields`,
  `docs.audit_fields_selftest`, `docs.song_album_guide_mg640`, `docs.song_album_guide_negative`,
  `governance.r6_repo_check_batch_parity`) pass in the Release suite, and the preserved `docs.guide_facts_negative`
  passes too.
- **SC-002**: 100% of parity cases (current tree of each check plus 45 + 12 + 11 planted defects and the audit field
  self-test) show identical exit codes and defect lines for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 4 replaced files remain in
  `git ls-files`.
- **SC-004**: 0 outbound connections and 0 USD during any test run of this feature.

## Assumptions

- The guides and sources checked are UTF-8; the regular expressions of the old scripts are matched with the same
  semantics on that input (ASCII classes as in the old scripts; where Python matched Unicode word characters, non-ASCII
  letters count as word characters).
- The blanket privacy phrase list is copied unchanged from the provider privacy checker (it is being ported by MG-848
  in parallel); the old fallback list is no longer needed. This is a documented reversible choice.
- The song and album guide catalogue is read by the driver into files in the test's build folder; the subcommand reads
  only those files and the guide.
