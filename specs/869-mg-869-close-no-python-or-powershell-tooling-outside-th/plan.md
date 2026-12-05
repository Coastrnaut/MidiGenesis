# Implementation Plan: Close: no Python or PowerShell tooling outside the allowed places (reduced MG-869)

**Branch**: `feat/mg-869-close-python-tooling` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/869-mg-869-close-no-python-or-powershell-tooling-outside-th/spec.md`

## Summary

Add the guard `mg_repo_check no-python-tooling` (CTest `governance.r6_no_python_tooling` and `_selftest`) that lists
every tracked Python or PowerShell file and fails on any file outside an explicit allowlist (permanent places with
reasons; temporary entries for MG-866, MG-869b and MG-869c), plus a docs rule that fails when a guarded doc names a
script deleted here or when `scripts/README.md` misses a remaining file. Port `scripts/workspace_adr_check.py` to
`mg_repo_check workspace-adr` with a parity record. Delete the gate and slot wrappers and the unused helpers, switch
`cmake/agent_slot.cmake`'s default pre-merge command to `mg_ledger premerge`, retire `governance.run_gates_worktree`
with a recorded last verdict, write `scripts/README.md` and switch the docs.

Divergences recorded (spec Context): (1) owner 2026-12-05 pulled MG-869 forward ahead of MG-866; (2) lead split under
cycle-time rule 7 into MG-869 (this), MG-869b (ledger-family scripts and their differentials) and MG-869c (port the
remaining harnesses); (3) owner request 2026-12-05: the DAW and Hyper-V owner tools move from `scripts/daw` and
`scripts/owner` to `docs/lab/engineering/owner-tools/` (FR-014, SC-006).

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only) in `tools/repo_check/`; CMake 3.28+ scripts
**Primary Dependencies**: `mg_repo_check` helpers (file list, Reporter, TempTree, source register reader
`helpers/source_register.h`); mg_core JSON (Qt-free)
**Storage**: repository files only (read-only); evidence under `.autonomy/evidence/MG-869/`
**Testing**: CTest through `mg_add_repo_check` (cmake/RepoCheckDriver.cmake, git file list); cmake -P drivers for slots
**Target Platform**: native Windows x64 (portable code; nothing Windows-specific)
**Project Type**: repository tooling (no product source change)
**Performance Goals**: guard under 5 s on the repository
**Constraints**: Qt-free, offline, no process start in the checks, no download; portable rule (no cmd/powershell in the
new CMake)
**Scale/Scope**: about 260 Python/PowerShell files tracked, 8 deleted scripts, 9 guarded docs areas

## Design

### Guard `no-python-tooling` (tools/repo_check/checks/no_python_tooling.cpp)

- Input: `listFiles(root, ctx.files)` (git ls-files from the driver, or the pruned walk). A file is Python or
  PowerShell when its lower-cased name ends in `.py`, `.pyw`, `.ps1`, `.psm1` or `.psd1`.
- Allowlist (`struct Entry { path; folder; kind; successor; reason; }`), folder entries match whole components
  (`path` ends with `/`, file must start with it); file entries match exactly. First match wins; permanent entries
  first.
  - Permanent: `docs/lab/`, `.specify/`, `.autonomy/evidence/`, `scripts/r6/`, `tests/r6/runner/`, `tests/r6/corpus/`,
    `tests/r6/paper/`, `specs/rp-`; and, listed before `docs/lab/` so they keep their reasons, `docs/lab/engineering/owner-tools/daw/ableton/` and `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` (prefix of research
    feature folders; matched as `specs/rp-<...>/`).
  - Temporary MG-866 (folders): `tests/r6/claims_docs/`, `tests/r6/hardening/`, `tests/r6/holdout_sealed/`,
    `tests/r6/fixture_manifest/`, `tests/r6/style_bands/`, `tests/r6/critique/stored/`; file
    `tests/cli/studio/core/studio_cli_check.py`.
  - Temporary MG-869b (files): `scripts/ledger.py`, `scripts/feature_evidence.py`, `scripts/speckit_feature.py`,
    `scripts/round6_bootstrap.py`, `scripts/baseline_check.py`, `scripts/premerge_check.py`,
    `tests/ledger_cpp/fixed_now.py`, `tests/ledger_cpp/writer_form.py`, and the ledger harnesses
    `tests/scripts/test_ledger.py`, `test_ledger_wording.py`, `test_ledger_extend.py`, `test_ledger_extend_round5.py`,
    `test_ledger_extend_round6.py`, `test_round2_audit.py`, `test_round6_amend_sequence.py`.
  - Temporary MG-869c (port) (files): every other `tests/scripts/*.py` and `tests/r6/process/*.py` present at the
    feature's base (listed one by one in the source).
- Output (FR-003): DEFECT lines, then ALLOWED/PENDING/RESOLVED lines, then the summary line; exit 0/1/2.
- Stale: permanent file entries only (`docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1`).
- Docs rule (FR-005): guarded docs = `CLAUDE.md`, `CONTRIBUTING.md`, `README.md`, `docs/guides/**/*.md`,
  `docs/process/**/*.md`, `docs/architecture/**/*.md` (from the file list). Deleted names: `run-gates.ps1`,
  `preflight.ps1`, `check-repro.ps1`, `agent_slot.ps1`, `workspace_adr_check.py`, `source_register.py`,
  `register_layout_measure.py`, `repo_files.py`. Whole-word match: the preceding character is not a letter, digit,
  `_`, `-` or `.`. Defect per line. `scripts/README.md` must exist and name each Python/PowerShell file directly in
  `scripts/` and each top-level folder of `scripts/` that holds one (`scripts/r6/`)
  by its path.
- Self-test (FR-006): TempTree cases: planted `scripts/new_check.py` (fail), `tests/foo/bar.ps1` (fail),
  `tools/x/Run.PS1` (fail), `tests/x/helper.psm1` (fail), `scripts/ledger2.py` next to a pending file (fail),
  `docs/labx/a.py` (fail), each permanent place (pass with ALLOWED), `tests/r6/hardening/x.py` (pass with PENDING
  MG-866), empty temporary entry (RESOLVED), missing hyperv file (stale, fail), docs hit in `docs/guides/x.md` and
  `CLAUDE.md` (fail), `cmake/agent_slot.cmake` mention (pass), missing `scripts/README.md` (fail), README missing a
  remaining file (fail), `.pyc`/`.md` files (ignored).

### Port `workspace-adr` (tools/repo_check/checks/workspace_adr.cpp)

Line-for-line port of `scripts/workspace_adr_check.py`: same constants, regexes (std::regex, ECMAScript), section
splitting (`^## (.+?)\s*$`), first-table parsing, error strings and summary line. `--adr` default
`docs/lab/engineering/rounds/round3/adr/0001-workspace.md`, `--sources` default `docs/lab/engineering/research`;
the register is read with `sreg::loadRegister` (the C++ port of `load_register`). Input error → `ERROR cannot read
input: <msg>`, exit 2 (message text may differ from Python's exception text; only the prefix is contract). Self-test:
the real ADR passes, the negative fixture fails, planted mutations (missing section, two decision lines, source outside
range) fail with their lines. Parity: both programs on the current tree, the negative fixture and the planted
mutations; verdicts recorded in `tests/repo_check/parity/r6-293.json` (exit, defect count, digest of sorted ERROR
lines) and `.autonomy/evidence/MG-869/parity.md`.

### Registration (tests/repo_check/batches/r6-293.cmake)

`governance.r6_no_python_tooling` (PASS `no python tooling: OK`), `governance.r6_no_python_tooling_selftest` (ARGS
`--self-test`, PASS `no-python-tooling self-test: OK`), `governance.workspace_adr` (PASS `workspace_adr_check: OK`),
`governance.workspace_adr_negative` (ARGS `--adr <fixture>`, WILL_FAIL). The Python registrations in
tests/governance/CMakeLists.txt are removed in the same commit that deletes the script.

### Slot default pre-merge (cmake/agent_slot.cmake)

Default command: `MG_LEDGER` (CMake variable, then environment), else `<root>/build/windows-msvc/Release/mg_ledger.exe`
or `.../mg_ledger`, else `find_program(mg_ledger)`; none → `_slot_fail("agent_slot: no mg_ledger for the pre-merge
check (build it with cmake --build --preset windows-msvc-release --target mg_ledger, or set MG_LEDGER or
PREMERGE_COMMAND)")` before any git change. Arguments: `premerge check --repo <slot> --branch HEAD --base <BASE>
[--feature MG-NNN]`. `slot_refusals_test.cmake` default case uses `MG_LEDGER` from its environment (registration
passes `$<TARGET_FILE:mg_ledger>`), drops the copied premerge_check.py, and adds the "no mg_ledger" refusal case.
`premerge_freshness.cmake` keeps its optional Python oracle only while `scripts/premerge_check.py` exists (MG-869b).

### Deletions and callers

| Script | Callers switched |
|---|---|
| scripts/run-gates.ps1, preflight.ps1, check-repro.ps1 | CLAUDE.md, regression-and-ci.md, portability.md; tests/scripts/test_run_gates_worktree.py retired; gate.cmake comments keep "successor of run-gates.ps1" history wording |
| scripts/agent_slot.ps1 | CLAUDE.md; agent_slot.cmake comment |
| scripts/workspace_adr_check.py | tests/governance/CMakeLists.txt → r6-293.cmake |
| scripts/source_register.py | none live (r6-274/r6-278 batch comments updated) |
| scripts/repo_files.py | tests/r6/holdout_sealed/check_holdout_sealed.py imports a private copy `tests/r6/holdout_sealed/repo_files.py` (MG-866 folder) |
| scripts/register_layout_measure.py | none |

### Owner tools move (Divergence 3, FR-014)

`git mv` of `scripts/daw/ableton/MidiGenesisCheck/__init__.py`, `scripts/daw/reaper_import_check.lua` and
`scripts/owner/hyperv-clean-vm.ps1` to `docs/lab/engineering/owner-tools/` (same relative layout under `daw/`). Callers switched:
`cmake/owner/ableton_import.cmake` (copy source), `cmake/owner/reaper_import.cmake` (script path, dry-run line),
`tools/repo_check/checks/owner_scripts.cpp` (kHyperV; the no-stray-.ps1 rule covers the new folder and the former
folders; new planted case), `release_docs.cpp` (kHyperv; owner script reference pattern), `tooling_portable.cpp`
(exclusion and its planted case), `daw_reports.cpp` and batch/governance comments, `packaging.md`,
`docs/lab/owner/owner-validation.md` (lead-directed edit), `scripts/README.md`. The guard plants a file in each
former folder (not-allowed). Frozen records keep the old paths.

### Retired check

Run `ctest -R ^governance\.run_gates_worktree$ -V` once on the base (output stored as
`.autonomy/evidence/MG-869/retired/governance.run_gates_worktree.log`, home paths redacted, sha256 of LF text) and
record the row in `docs/lab/engineering/rounds/round6/retired-checks-mg869.md`; remove the registration, the harness
and the name from `tests/r6/process/test-names-before-split.txt`.

### Docs

`scripts/README.md` (new); `CLAUDE.md` engineering sections (gate rule, cycle-time rule 1, warm slots, throughput rule
1 sentence); `CONTRIBUTING.md`; `README.md`; `docs/guides/build.md`, `docs/guides/troubleshooting.md`,
`docs/guides/developer-architecture.md`; `docs/process/speckit.md`; `docs/architecture/portability.md`;
`docs/lab/engineering/process/regression-and-ci.md`. Names used: `cmake --workflow --preset gate`, `cmake
-DGATE_ACTION=run -DGATE_FEATURE=MG-NNN [-DGATE_WORKTREE=ON] [-DGATE_COMMIT=<rev>] -P cmake/gate.cmake`, `cmake
-DSLOT=N -DBRANCH=<b> -P cmake/agent_slot.cmake`, `mg_ledger record|set|validate|evidence|owner-review|bind|wording`.

## Traceability

| Spec item | Test | Evidence |
|---|---|---|
| US1-1..4, FR-001/002 | governance.r6_no_python_tooling_selftest (planted not-allowed cases) | allowlist.md |
| US2-1, SC-002 | governance.r6_no_python_tooling | allowlist.md (guard output) |
| US2-2..5, FR-003/004 | governance.r6_no_python_tooling_selftest | allowlist.md |
| US3-1..3, FR-005, FR-011 | governance.r6_no_python_tooling (+ selftest docs cases) | allowlist.md |
| US4-1..4, FR-007 | governance.workspace_adr, governance.workspace_adr_negative, governance.r6_repo_check_batch_parity | parity.md |
| US5-1/2, FR-009 | governance.r6_agent_slot_refusals | test log in evidence |
| US5-3, FR-010 | (record) retired-checks-mg869.md | retired/governance.run_gates_worktree.log |
| FR-008, SC-003 | governance.r6_no_python_tooling (docs rule) + git ls-files | allowlist.md |
| SC-005 | full Release ctest | ctest log sha256 in evidence |
| FR-014, SC-006 | governance.owner_scripts(_selftest), governance.release_docs(_selftest), governance.r6_tooling_portable(_selftest), governance.r6_owner_tools_cmake, governance.r6_no_python_tooling(_selftest) | allowlist.md |

## Assumptions

- See spec Assumptions (premerge_check.py to MG-869b; repo_files private copy; register_layout_measure deleted; new
  retired-record page; specs/rp-* permanent).
- `std::regex` is adequate for the ADR patterns (all ASCII, short texts).
- Parity cases with exit 2 compare exit code only (exception texts differ by language).
- The gate's preflight and repro steps already live in cmake/gate.cmake (MG-841); nothing calls preflight.ps1 or
  check-repro.ps1 except run-gates.ps1.
- CI (`.github/workflows/windows-ci.yml`) calls none of the deleted scripts; no workflow change is needed.

## Constitution Check

- I Native Windows toolchain: MSVC/CMake presets unchanged. PASS.
- II Offline deterministic core: no src/ change; checks Qt-free, offline, no process start. PASS.
- V Test-first: self-test cases and parity run before the deletions. PASS.
- VI Honest claims: pending entries are visible in the guard output; nothing is claimed ported that is not. PASS.
- VII Provenance/privacy: evidence redacts home paths; no credentials. PASS.
- No attribution in commits/docs. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/869-mg-869-close-no-python-or-powershell-tooling-outside-th/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/no-python-tooling.md  contracts/workspace-adr.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/no_python_tooling.cpp   (new)
tools/repo_check/checks/workspace_adr.cpp       (new)
tests/repo_check/batches/r6-293.cmake           (new)
tests/repo_check/parity/r6-293.json             (new)
tests/governance/CMakeLists.txt                 (registrations removed / slot env)
tests/r6/agent_slot/slot_refusals_test.cmake    (default case on mg_ledger)
cmake/agent_slot.cmake                          (default pre-merge)
scripts/README.md                               (new)
docs/lab/engineering/rounds/round6/retired-checks-mg869.md (new)
```

## Known issues

- Analyze round 1 (LOW): the plan's file count (about 260) is an estimate; the exact inventory is in
  .autonomy/evidence/MG-869/inventory-base.txt.

## Complexity Tracking

None.
