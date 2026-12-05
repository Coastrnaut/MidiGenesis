# Implementation Plan: Checks batch: UX baseline, wireframes and design tokens

**Branch**: `feat/mg-845-checks-ux-baseline` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/845-mg-845-checks-batch-ux-baseline-wireframes-and-design-t/spec.md`
(MG-845, R6-269, theme T34; kind build; offline, 0 USD; dependency MG-836 merged).

## Summary

Port `scripts/design_tokens.py`, `scripts/ux_wireframes.py` and `scripts/ux_baseline.py` to three `mg_repo_check`
subcommands (`design-tokens`, `ux-wireframes`, `ux-baseline`), fold their Python harnesses
(`tests/scripts/test_design_tokens.py`, `test_ux_wireframes.py`, `test_ux_baseline.py` and the palette oracle
`pianoroll_palette_oracle.py`) into the subcommands' planted self-test cases and the `design-tokens oracle` operation,
and switch the seven CTest registrations to the subcommands under the same names. Program runs (the studio replay tool,
the palette dump) move to one portable `cmake -P` driver that hands the tool's output, exit code, stderr and elapsed
time to the checker. Parity is recorded before deletion; the Python files are deleted in the switch commit.

## Technical Context

**Language/Version**: C++20 (standard library only) and CMake 3.25 script mode

**Primary Dependencies**: the `mg_repo_check` skeleton of MG-836 (registry, helpers, `mg_add_repo_check`,
`governance.r6_repo_check_batch_parity`); two new header-only helpers of this batch (`helpers/py_json.h`,
`helpers/xml_lite.h`) so no shared helper list in `tools/repo_check/CMakeLists.txt` is edited

**Storage**: files: `tests/repo_check/batches/r6-269.cmake`, `tests/repo_check/parity/r6-269.json`,
`tests/repo_check/drivers/r6-269-tool-check.cmake`; evidence under `.autonomy/evidence/MG-845/`

**Testing**: CTest; planted cases in each subcommand's `--self-test` (temporary copies of the real Round 3 folders)

**Target Platform**: Windows x64 MSVC today; portable code and CMake

**Project Type**: development tool checks (not installed)

**Performance Goals**: every test inside its existing TIMEOUT (300 s); text checks in seconds

**Constraints**: no `windows.h`, Win32, COM, `cmd` or `powershell`; the C++ code starts no process (the driver does,
with `execute_process`); Qt-free; offline; no download; no `src/` change

**Scale/Scope**: 3 subcommands, 7 CTest registrations, 7 deleted Python files

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: existing MSVC presets build the tool |
| II Offline core, Qt-free | Pass: tool links mg_core (Qt-free) only; no network |
| III Modular | Pass: tools/ and tests/ only; no product module change |
| IV MIDI correctness | n/a |
| V Test-first, evidence | Pass: planted cases written before each check body; parity and name diff under `.autonomy/evidence/MG-845/` |
| VI Honest claims | Pass: parity measured by running both implementations on the same inputs |
| VII Provenance | Pass: original code, MIT |

Post-design re-check: unchanged (pass).

## Design

### Subcommands (contract: [contracts/cli.md](contracts/cli.md))

- `design-tokens check|report|oracle` (port of design_tokens.py; `oracle --dump FILE` is the folded palette oracle).
- `ux-wireframes check|render` (port of ux_wireframes.py, including the byte-exact SVG renderer and the capability-map
  table reader it borrowed from ux_capability_check.py).
- `ux-baseline check|verify|render|write` (port of ux_baseline.py, including the MG-303 plan-table reader it borrowed
  from task_analysis_check.py). `check` and `write` read the tool output given by the driver (`--raw FILE --tool-exit
  RC --tool-stderr FILE --elapsed-s S`) instead of starting the tool.
- Every subcommand also takes `--self-test` (planted cases of the folded harness).

### Faithful Python semantics

- Ordered JSON (`helpers/py_json.h`): parse keeping key order, int/float distinction, Python `==` semantics (numeric
  cross-type equality, order-free dict equality), `json.dumps` output (indent, `ensure_ascii`), `repr`/`str` of values
  and floats (shortest round trip, `.0` for integral values, exponent form outside 1e-4..1e16), `round(x, n)` and
  `:.Nf` formatting through `std::to_chars`.
- Python exceptions are modelled as `PyError{Key|Type|Value|Index}`; each subcommand catches exactly the kinds its
  script caught (design tokens: Key, Type, Value; wireframes: Key, Value; baseline: read errors) and exits 2; the other
  kinds exit 1 with a traceback-like line, as an uncaught Python exception did.
- XML (`helpers/xml_lite.h`): elements, attributes, text and tail, entities, comments, processing instructions,
  default and prefixed namespaces as ElementTree names them (`{uri}local`).
- Strings: code-point length, slicing, `str.split()`/`strip()` whitespace and `ord` sums work on UTF-8 code points.

### CTest registrations

- `tests/repo_check/batches/r6-269.cmake`: `design.tokens`, `design.tokens_negative`, `ux.wireframes`,
  `ux.wireframes_negative`, `ux.usability_baseline_negative` through `mg_add_repo_check` (same PASS_REGULAR_EXPRESSION;
  negatives as `--self-test`).
- `cmake/MidiGenesisRepoToolCheck.cmake`: the function `mg_add_repo_tool_check` that registers a tool-then-check test
  through the driver and records it in the global registration list read by batch parity. It is a separate module
  (not in the batch file) because tests/qt/CMakeLists.txt and tests/pianoroll.cmake are read before
  tests/repo_check/, and a new file avoids editing the shared MidiGenesisRepoCheck.cmake beside MG-844.
- `tests/qt/CMakeLists.txt`: `ux.usability_baseline` through `mg_add_repo_tool_check` (same properties).
- `tests/pianoroll.cmake`: `core.pianoroll_palette_oracle` through `mg_add_repo_tool_check` (same properties).
- `tests/round3_ux.cmake`: the five moved registrations removed (its other lines belong to MG-844/MG-846).

### Generated documents

The generated sections of `design-system.md` and `usability-baseline.md` named the Python script as their generator;
after the parity run they name the replacement command and are regenerated in a separate commit (verdict unchanged).
Prose references in wireframes.md, design-system.md, screens.json and tokens.json notes are updated the same way.

## Registered analysis

n/a (build feature, no experiment).

## Assumptions

- The `_negative` tests stay single tests running the subcommand's `--self-test` (MG-836 precedent); a test per planted
  case would change the `ctest -N` list.
- Exit-2 message text is not part of the verdict; defect lines are the lines starting with `ERROR ` (excluding
  `ERROR cannot read`) for design tokens and wireframes, `DEFECT ` for the baseline, `ERROR ` for the oracle.
- `ux.usability_baseline` current-tree parity is taken from `ctest -V` logs of the test before and after the switch
  (the Qt tool runs only through CTest); planted rerun cases use a recorded raw JSON file as the tool output.
- `statistics.pstdev` is computed in double precision (Python uses exact rationals); a difference could only show at a
  rounding boundary of the first decimal (known issue, LOW).
- src/ and include/ comments that name design_tokens.py as the reference stay (P2 boundary: no src/ change).

## Known issues

- MEDIUM (analyze round 1, resolved in SC-001): the section count regex has no `$` anchor and also matches the 3 kept
  `_negative` tests (Total Tests: 7); the anchored count is 4.
- LOW: FR numbering order in spec.md (FR-012/FR-013 listed before FR-011).

- LOW: pstdev precision as above.
- LOW: comments in `src/pianoroll/palette.cpp` and `include/midigenesis/pianoroll/palette.h` still name the deleted
  reference script (P2 boundary).

## Project Structure

### Documentation (this feature)

```text
specs/845-mg-845-checks-batch-ux-baseline-wireframes-and-design-t/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/cli.md
└── checklists/
```

### Source Code (repository root)

```text
tools/repo_check/checks/design_tokens.cpp   ux_wireframes.cpp   ux_baseline.cpp
tools/repo_check/helpers/py_json.h          xml_lite.h
tests/repo_check/batches/r6-269.cmake       tests/repo_check/parity/r6-269.json
tests/repo_check/drivers/r6-269-tool-check.cmake
tests/round3_ux.cmake  tests/qt/CMakeLists.txt  tests/pianoroll.cmake
deleted: scripts/design_tokens.py scripts/ux_wireframes.py scripts/ux_baseline.py
         tests/scripts/test_design_tokens.py test_ux_wireframes.py test_ux_baseline.py pianoroll_palette_oracle.py
```

**Structure Decision**: extend the MG-836 tool with one check file per script; batch-local helpers are header-only.

## Complexity Tracking

None.
