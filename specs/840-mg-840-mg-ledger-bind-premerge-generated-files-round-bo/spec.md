# Feature Specification: mg_ledger bind, premerge, generated files, round bootstrap and the cutover

**Feature Branch**: `feat/mg-840-ledger-cpp-part4`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-840 (R6-264) mg_ledger bind, premerge, generated files, round bootstrap and the cutover.
Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Behaviour:
the whole ledger workflow runs on mg_ledger, and the docs name it. Acceptance: bind, premerge, generated-files and round
bootstrap/amend give byte-identical output to the Python tools on copies (differential harness); after the cutover no
file under scripts/ is named in CLAUDE.md's ledger lines, the R6-250 tests keep their names and verdicts, premerge
finishes in under 10 s on a clean branch; tests named here pass. Failure that must be detectable: a ledger command
differs from its Python output, or a doc still names a deleted script."

## Clarifications

### Session 2026-12-05

- Q: Who edits CLAUDE.md? → A: Engineering, in its own sections, command names only; any rule wording change needs the owner's own words.
- Q: What if a gate runs during the cutover? → A: The cutover is scheduled between gates; the gate worktree pins its commit, so a running gate keeps the old tools.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and the feature agents who keep the execution ledger, bind features to their Spec
Kit directories, check a branch before it is merged and add round amendments, plus the experiment runners that read
the ledger. Today four Python tools do this work; after this feature one portable program, `mg_ledger`, does it with
the same output, and the runbook and guides name that program.

### User Story 1 - Bind a feature with mg_ledger (Priority: P1)

A feature agent starts a feature with `mg_ledger bind MG-NNN` instead of the Python binding tool and gets the same
spec directory, the same printed lines, the same `.specify/feature.json` and the same `started.json`.

**Why this priority**: every feature of every round starts with this step.

**Independent Test**: governance.r6_ledger_cpp_bind_diff runs the Python tool and `mg_ledger bind` on separate copies
of a repository layout and compares exit codes, stdout and every written file byte for byte.

**Acceptance Scenarios**:

1. **Given** a copy whose ledger holds MG-NNN with a spec path, **When** `mg_ledger bind MG-NNN` runs, **Then** its exit
   code, its stdout and the written files (`.specify/feature.json`, `{spec_dir}/started.json`, the spec templates)
   equal those of the Python tool on a second copy.
2. **Given** a copy whose ledger lacks MG-NNN but whose plan has its entry, **When** bind runs, **Then** it binds from the
   plan entry and prints the same "not in the ledger yet" line as the Python tool.
3. **Given** an id in neither the ledger nor any plan, **When** bind runs, **Then** it exits 2 with the same message on
   stderr, writes nothing, and the Python tool does the same.
4. **Given** a spec directory that already has a `started.json`, **When** bind runs again, **Then** the start time is
   kept unchanged by both tools.

---

### User Story 2 - Pre-merge check with mg_ledger (Priority: P1)

The lead (and the slot script's pre-merge hook) runs `mg_ledger premerge check|order|frozen` and gets the verdicts
of the R6-250 rules: STALE gated spec files, UNTICKED checklists, golden-last merge order, FROZEN-DRIFT,
AMENDMENT-UNREFERENCED and NO-REVISION, with the same lines and exit codes as the Python tool.

**Why this priority**: it guards every merge; the slot script's hook must be able to call it with its existing
arguments `check --repo <slot> --branch HEAD --base <BASE> [--feature MG-NNN]`.

**Independent Test**: governance.r6_premerge_freshness, governance.r6_merge_order and governance.r6_spec_frozen_at_gate
run the planted branches of R6-250 against `mg_ledger premerge` and expect the same verdicts as before.

**Acceptance Scenarios**:

1. **Given** a planted repository whose branch edits a gated feature's spec.md, **When** `mg_ledger premerge check`
   runs, **Then** it prints `STALE <id> <path> (changed after gated revision <rev10>)`, the FAIL summary and exits 1.
2. **Given** a branch that leaves an open checklist item in its feature's checklist, **When** check runs with
   `--feature`, **Then** it reports `UNTICKED` with the open-item count and exits 1.
3. **Given** a clean branch, **When** check runs on the real repository, **Then** it exits 0 and finishes in under 10 s.
4. **Given** branches where some touch golden files, **When** `premerge order` runs, **Then** golden-touching branches
   come last, input order kept, generated paths listed, as the Python tool prints.
5. **Given** a pass feature whose spec directory changed after its gated revision, **When** `premerge frozen` runs,
   **Then** FROZEN-DRIFT is reported, a ledger-noted amendment file is accepted, an unnoted one gives
   AMENDMENT-UNREFERENCED, and a pass without a revision gives NO-REVISION.
6. **Given** a bad feature id, an unknown revision or a non-repository directory, **When** premerge runs, **Then** it
   exits 2 with `premerge_check: ERROR ...` on stderr as the Python tool does.
7. **Given** any planted case, **When** both tools run with `--json` or plain output, **Then** stdout is equal byte for
   byte apart from the elapsed-seconds figure of the summary.

---

### User Story 3 - Generated files check with mg_ledger (Priority: P2)

The lead runs `mg_ledger generated-files list|check [--root DIR] [--all]` to list generated files with their
regeneration command and to detect a generated file that was resolved by hand.

**Why this priority**: it prevents hand-merged generated files; used after each merge.

**Independent Test**: governance.r6_generated_files_regenerated runs the planted drift cases against the C++ command.

**Acceptance Scenarios**:

1. **Given** the committed UX inventory pair, **When** `generated-files check` runs, **Then** it prints
   `generated_files check: OK` and exits 0.
2. **Given** a copy whose inventory Markdown was edited by hand, **When** check runs with `--root <copy>`, **Then** it
   prints `GENERATED-DRIFT <path> (...)`, the FAIL line and exits 1.
3. **Given** a copy missing a file, **When** check runs, **Then** it exits 2 with `generated_files: ERROR missing ...`.
4. **Given** `list`, **When** it runs, **Then** each generated kind, path and command is printed, naming mg_ledger
   commands for the ledger-derived pages.

---

### User Story 4 - Round bootstrap and amendment with mg_ledger (Priority: P2)

The lead previews and applies Round 6 amendments (`mg_ledger round amend map|section|apply|dry-run`) and inspects the
bootstrap mapping (`mg_ledger round bootstrap map|plan-section|dry-run`) with the same output and written files as the
Python bootstrap tool, without touching the repository ledger.

**Why this priority**: amendments are rare but every one rewrites the plan documents and the id map.

**Independent Test**: governance.round6_bootstrap compares both tools on copies of the proposal, the id map and the two
plan documents, including the refusal cases.

**Acceptance Scenarios**:

1. **Given** the committed proposal and id map, **When** `round amend map` and `round bootstrap map` run, **Then** their
   stdout and exit code equal the Python tool's.
2. **Given** copies of the id map and both plan documents with one amendment not yet applied, **When** `round amend apply`
   runs, **Then** the three written files equal those the Python tool writes on its own copies.
3. **Given** an amendment that is already applied, unknown, or out of order, **When** apply runs, **Then** both tools print
   the same REFUSED lines, exit 1 and write nothing.
4. **Given** a copy of the ledger, **When** `round amend dry-run` or `round bootstrap dry-run` runs, **Then** the dry-run
   files and the printed report equal the Python tool's and the repository ledger is untouched.

---

### User Story 5 - Cutover of the docs and tests (Priority: P3)

After the ports are proven, CLAUDE.md's ledger lines (validate, evidence, owner review, Spec Kit binding),
CONTRIBUTING.md and docs/guides/build.md name `mg_ledger` commands; the R6-250 tests keep their CTest names and
verdicts but run on `mg_ledger`, and governance.ledger_extend_negative runs its binding cases on `mg_ledger bind` (its
extend cases keep testing ledger.py while that file stays); every Python file this feature retires is deleted only after
its parity is recorded.

**Why this priority**: it is the visible switch; it depends on Stories 1-4.

**Independent Test**: the docs checks plus `ctest -N` name lists before and after, and a search of CLAUDE.md's ledger
lines for `scripts/`.

**Acceptance Scenarios**:

1. **Given** the cutover commit, **When** CLAUDE.md's ledger, evidence, owner-review and Spec Kit binding lines are
   searched, **Then** none names a file under `scripts/`.
2. **Given** the full Release test list before and after the feature, **When** they are compared, **Then** the only
   difference is the added governance.r6_ledger_cpp_bind_diff (recorded diff).
3. **Given** a deleted Python file, **When** the repository docs outside history records are searched, **Then** no guide
   or runbook names it, and parity.md records its replacement's verdicts on the real tree and on every planted fixture.
4. **Given** a ledger command that is changed so its output differs from the Python tool, **When** the differential tests
   run, **Then** they fail.

### Edge Cases

- A branch that predates a feature's merge is not blamed for that feature's spec files (the merge result is compared).
- A spec.md/plan.md edit accepted by a wording note is not stale and not frozen drift.
- A feature bound on the branch but not yet in the ledger owns its checklists by its `specs/NNN-mg-NNN-` prefix.
- Non-ASCII text in plan names and notes is written as UTF-8 exactly as the Python tools write it.
- CRLF checkouts: plan documents and the id map are compared as the Python tools read them (LF-normalised where they
  normalise).
- A Python file still imported by a kept check cannot be deleted; it stays and is named in parity.md with the reason.
- A gate running while the cutover merges keeps the old tools, because the gate worktree pins its commit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_ledger bind MG-NNN` MUST produce the same exit code, stdout, stderr message and written files as
  `python -I scripts/speckit_feature.py MG-NNN` on an equal copy; the Spec Kit template scripts it starts stay the
  Spec Kit's own.
- **FR-002**: `mg_ledger premerge check|order|frozen` MUST accept the Python tool's options (`--repo`, `--branch`,
  `--base`, `--ledger-ref`, `--ledger`, repeated `--feature`, `--all`, `--from`, `--json`, `--rev`, branch lists) and
  print byte-identical output apart from the elapsed-seconds figure; exit codes 0 no finding, 1 findings, 2 usage,
  repository or ledger error.
- **FR-003**: `mg_ledger premerge check --repo <slot> --branch HEAD --base <BASE> [--feature MG-NNN]` MUST work as the
  slot script's pre-merge hook command, and `check` MUST finish in under 10 s on a clean branch of this repository.
- **FR-004**: `mg_ledger generated-files list|check [--root DIR] [--all]` MUST give the Python tool's verdict lines and
  exit codes; the UX inventory rendering MUST equal the Python rendering byte for byte.
- **FR-005**: `mg_ledger round bootstrap map|plan-section|dry-run` and `mg_ledger round amend map|section|apply|dry-run`
  MUST equal the Python bootstrap tool's stdout, exit codes and written files on copies, and MUST never write the
  repository ledger.
- **FR-006**: Differential tests MUST compare each new command with its Python tool on scratch copies and fail on any
  difference; they never write the live ledger, the real generated reports or real specs.
- **FR-007**: The R6-250 tests (governance.r6_premerge_freshness, governance.r6_merge_order, governance.r6_ledger_lint,
  governance.r6_generated_files_regenerated, governance.r6_spec_frozen_at_gate), governance.round6_bootstrap and
  governance.ledger_extend_negative MUST keep their names and verdicts; the Python harnesses of the R6-250 tests and of
  governance.round6_bootstrap become `cmake -P` drivers; governance.ledger_extend_negative keeps its Python harness while
  scripts/ledger.py stays, with its binding cases run on `mg_ledger bind`.
- **FR-008**: The new governance.r6_ledger_cpp_bind_diff MUST be the only added CTest name; the before/after name lists
  and their diff MUST be recorded.
- **FR-009**: A Python file MUST be deleted only in the commit that switches its CTest registration, after its
  replacement's verdicts (exit code and defect lines) on the current tree and every planted fixture are recorded in
  `.autonomy/evidence/MG-840/parity.md`; a file still imported by a kept check or still named by a live runbook step
  outside this feature's files stays, with the reason recorded.
- **FR-010**: CLAUDE.md (engineering-owned ledger, evidence, owner-review and Spec Kit binding lines; command names
  only, no rule wording change), CONTRIBUTING.md and docs/guides/build.md MUST name the mg_ledger commands, with the
  docs checks that assert those paths changed in the same commit.
- **FR-011**: The new code and its CMake MUST be standard C++20, CMake and CTest only: no Windows-only headers, Win32,
  COM, .NET, `cmd` or `powershell`; Qt-free; offline; no download; no provider contact; 0 USD.

### Key Entities

- **Ledger**: `.autonomy/ledger.json`, the feature records with state, spec path and source revision.
- **Plan documents**: the active AutoCreator plan and the round plan, whose entries bind planned features.
- **Id map**: the Round 6 R6-to-MG mapping with its amendment header.
- **Planted fixture**: a scratch git repository or file copy built by a test to show one verdict.
- **Parity record**: `.autonomy/evidence/MG-840/parity.md`, both tools' verdicts per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of differential cases for bind, premerge, generated-files and round bootstrap/amend give equal exit
  codes, stdout and written files (elapsed seconds masked), shown in `.autonomy/evidence/MG-840/ledger-diff.md`.
- **SC-002**: The 7 named tests pass in the Release suite and the full Release suite passes.
- **SC-003**: `mg_ledger premerge check` on a clean branch of this repository finishes in under 10 s.
- **SC-004**: 0 files under `scripts/` named in CLAUDE.md's ledger, evidence, owner-review and Spec Kit binding lines.
- **SC-005**: The Release test name list differs from the pre-feature list by exactly one added name.
- **SC-006**: Every deleted file has a parity row; 0 docs outside history records name a deleted file.

## Assumptions

- The Python tools stay the reference while they exist; byte equality is measured against them on the same inputs.
- `scripts/ledger.py` and `scripts/round6_bootstrap.py` are imported by kept Python checks and remain until those are
  ported; only their command-line roles move to mg_ledger here (reversible lead decision, recorded).
- The engineering session edits only its own CLAUDE.md sections; the research-owned docs/lab files are not edited.
- Runs on Windows x64 with the existing presets; offline only.
