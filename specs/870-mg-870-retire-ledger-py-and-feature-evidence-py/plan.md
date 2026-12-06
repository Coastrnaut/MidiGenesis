# Implementation Plan: Retire ledger.py, feature_evidence.py and their Python harnesses

**Branch**: `feat/mg-870-retire-ledger-python` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/spec.md`

## Summary

mg_ledger already reproduces `scripts/ledger.py` and `scripts/feature_evidence.py`. This feature removes the two
scripts and the Python harnesses that ran them, after recording what both tools produced as fixed expected outputs.
Three ledger.py commands still in use (`current`, `real`, `summary`) are added to mg_ledger. A C++-only `cmake -P`
harness (`tests/ledger_cpp/ledger_cases.cmake`) runs each case on a ledger pinned at a main commit and compares a
fingerprint with a tracked fixture. Every CTest name stays; the seven names of the deleted Python harnesses run named
case subsets; one name is added (`governance.r6_mg_ledger_commands`). The gate, the printed hints and the guard
switch to mg_ledger. Part B (the four other ledger-family scripts) is MG-873.

## Technical Context

**Language/Version**: C++20 (MSVC, `/W4 /WX` in CI), CMake 3.28 scripts (`cmake -P`)

**Primary Dependencies**: none new; mg_ledger (`tools/ledger`), mg_repo_check (`tools/repo_check`), git (history
reads)

**Storage**: `.autonomy/ledger.json` (CRLF, `-text`), fixtures under `tests/ledger_cpp/expected/`, parity record in the
spec folder, local evidence under `.autonomy/evidence/MG-870/` (gitignored)

**Testing**: CTest (Release preset), `cmake -P` drivers; parity run once with Python on the pinned commit before the
deletion

**Target Platform**: Windows x64 (portable code: no Windows-only calls in new code)

**Project Type**: command-line tooling for the repository's governance

**Performance Goals**: each converted test under its 600 s timeout; converted tests together no slower than the
deleted harnesses (SC-006)

**Constraints**: Qt-free, offline, no download, no process start beyond mg_ledger and git inside tests, historical
record/manifest bytes unchanged, B6 (no core presets in the slot)

**Scale/Scope**: ~870 ledger records; ~120 cases across validate, record, set, lint, reports, extend, commands; 11
files deleted; ~15 files changed

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native Windows toolchain: MSVC/CMake presets unchanged; no new toolchain. PASS.
- II Offline deterministic core: no `src/` change; mg_ledger is Qt-free; fixtures pin time (`MG_LEDGER_NOW`) and the
  ledger (`LEDGER_REV`), so results are deterministic. PASS.
- III Safe optional integrations: no provider, no network. PASS.
- IV MIDI correctness: not touched. PASS.
- V Test-first, evidence-backed: the parity run on the pinned commit (both tools, every case equal) precedes the
  recording of fixtures and the deletion; the planted perturbation case proves the harness fails on a change. PASS.
- VI Honest claims: `_diff` names keep their names but their header comments and the parity record say they compare
  with fixtures now; skipped or uncovered Python tests are listed with reasons, not claimed. PASS.
- VII Provenance/privacy: fixtures and the parity record hold normalized paths (no user home path, no credentials);
  historical manifests stay byte-identical. PASS.
- Scope constraints: Python stays only where allowed (experiments; part B pending MG-873). No attribution. PASS.

Post-design re-check (after Phase 1): unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/
├── plan.md              # this file
├── research.md          # Phase 0 decisions
├── data-model.md        # case, fixture, parity record
├── quickstart.md        # validation guide
├── contracts/
│   ├── mg-ledger-commands.md   # current / real / summary
│   └── ledger-cases-harness.md # cmake -P harness interface and fixture format
├── parity.md            # parity record (written during implement)
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/            # main.cpp, commands.cpp/.h (current, real, summary; hints), round_amend6.cpp,
                         # reports_cli.cpp, validate.cpp, baseline.cpp (hint text only)
tools/repo_check/checks/ # no_python_tooling.cpp (lists, deleted names, self-test), handoff.cpp (resume hint),
                         # round6_migration.cpp (engineering amendment ids; done in step 0)
tests/ledger_cpp/        # ledger_cases.cmake (new harness), cases/*, expected/*, CMakeLists.txt,
                         # negative.cmake, roundtrip.cmake, reports_diff.cmake, round_diff.cmake
                         # (deleted: ledger_diff.cmake, fixed_now.py, writer_form.py)
tests/governance/        # CMakeLists.txt: the seven legacy names re-registered on ledger_cases.cmake
tests/r6/process/        # ledger_lint.cmake, generated_files.cmake, spec_frozen.cmake: no ledger.py side
tests/scripts/           # seven test_*.py deleted
cmake/                   # gate.cmake (ledger step, record hint), MidiGenesisLedger.cmake (helper on the new harness)
scripts/                 # ledger.py, feature_evidence.py deleted; README.md; round6_bootstrap.py two refusals
```

**Structure Decision**: one harness for all fixture tests (`ledger_cases.cmake`), registered through a CMake helper
`mg_ledger_cases_command()` in `cmake/MidiGenesisLedger.cmake` that replaces `mg_ledger_diff_command()`; every test is
still registered with a literal `add_test(NAME ...)` so the static test-name readers see it.

## Design

1. **New commands** (`contracts/mg-ledger-commands.md`): `current`, `real`, `summary`, ported from ledger.py with the
   same output and exit codes; dispatch and usage in `main.cpp`.
2. **Harness** (`contracts/ledger-cases-harness.md`): pinned ledger (`LEDGER_REV`), per-case scratch copy, one mg_ledger
   run, fingerprint, fixture compare or `RECORD=ON`. Always drops `info: local evidence not available ...`. Case files
   may come from several sets in one run; each fixture lives beside its set (`expected/<set>/<case>.txt`).
3. **Pinned commit**: the main commit merged right before recording (research R2). The CTest helper passes it as
   `LEDGER_REV`; the same value is in the parity record.
4. **Parity run**: on the pinned commit, `ledger_diff.cmake` (Python and mg_ledger) runs every carried-over case; all
   SAME (cases that differ by design, such as engineering amendments unknown to ledger.py, are listed with the
   reason and recorded from mg_ledger alone). Then `RECORD=ON` writes the fixtures, and the differential harness is
   deleted.
5. **Legacy names**: `governance.ledger_validator` (validate 01-11 and 34-36, set 03/05/06, commands 03/09),
   `governance.ledger_wording` (set 10-15, validate 28), `governance.round2_audit` (validate 15-27 and 00-real),
   `governance.ledger_extend_negative` (extend 01-11, record 10-20), `governance.ledger_extend_round5_negative`
   (extend 21-29), `governance.ledger_extend_round6` (extend 41-43), `governance.round6_amend_sequence` (extend
   61-67). Exact lists are in the CMake registration and the parity record's coverage map.
6. **Other converted tests**: `_validate_diff`, `_record_diff`, `_set_diff`, `_lint_diff` run their full sets on the
   new harness; `_evidence_diff` (reports_diff.cmake) compares the sha256 of the three generated pages with fixtures
   (its Python render and baseline_check.py sides go); `_negative` keeps the mg_ledger usage-error and perturbation
   checks without the Python loop; `_roundtrip` compares against a tracked writer-form fixture of a pinned ledger
   instead of `writer_form.py`; `governance.round6_bootstrap` runs `round_diff.cmake` without `-DPYTHON`;
   `governance.r6_ledger_lint` drops the ledger.py side.
7. **Callers and hints**: `cmake/gate.cmake` ledger step runs mg_ledger; record hint names `mg_ledger record`; printed
   hints in mg_ledger (`amend-round6`, `extend`, validate stale-note text, evidence/owner-review next steps) and
   mg_repo_check (`handoff` resume text, `round6-migration` advice) name mg_ledger. Validator error texts that tests or
   frozen reports match are changed together with their expectations.
8. **Guard**: remove the 11 files from the MG-869b list (the four part B scripts stay, successor `MG-873`), add
   `ledger.py` and `feature_evidence.py` to `deletedScripts()`, update the self-test README fixture and pending line.
9. **round6_bootstrap.py**: `dry-run` and `amend-dry-run` exit 2 with the successor command; nothing else changes.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|-----------|------------|-------------------------------------|
| `_diff` test names kept although they no longer compare two tools | gate manifests and ledger records name them | renaming would make old records point at missing tests |
