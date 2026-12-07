# Implementation Plan: `mg_evidence equiv` (MG-907)

**Branch**: `feat/mg-906-909-evidence-core` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Four commands are added to the MG-906 command table:

- **`equiv compare A B`**: a per-file, per-field comparator over two run folders. It compares result.json and
  raw.json, the input hashes in manifest.json, songs/index.csv and the song files it lists. Values are compared on
  parsed JSON in canonical field order. The value-class tolerances come from reproduction-rules.md section 2.
  Run-specific fields are excluded by name and listed. The worst verdict wins.
- **`equiv export --old-rev REV`**: writes scripts/experiments at a revision byte for byte, read with
  `git ls-tree -r` and `git cat-file blob` through the MG-906 process helper. No checkout, no line-end conversion. It
  also writes an export manifest. B2 makes this export the oracle of every old entry test.
- **`equiv run`**:
  1. Checks every refusal before anything starts.
  2. Exports the old tree.
  3. Adds two detached git worktrees of the root's HEAD under WORK. The old one has scripts/experiments replaced by
     the export.
  4. Runs `python -I scripts/experiments/run_experiment.py Exx --dry-run|--mock --dev-bin DIR --out WORK/<side>/run
     --root <checkout> --clock <fixed>` in each worktree.
  5. Copies each run's songs folder into its run folder.
  6. Compares the two run folders.
  7. Removes both worktrees and writes the run record.
- **`equiv report`**: renders a comparison as Markdown. Statistic and outcome values are withheld.

There are two tests:

- `evidence.r7_equiv_compare` drives compare, export and report on planted pairs and on a real-shaped pair. The
  real-shaped pair is captured from a dry run of E02 with the slot binaries on dev inputs, which meets condition 9.
- `evidence.r7_equiv_refuses_registered` drives every refusal, using a stand-in python that records whether it was
  started.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode tests.
**Primary Dependencies**: mg_evidence_lib (MG-906: canonjson, files, proc, cli), mg_core `mg::Json`.
**Storage**: the run folders given on the command line, and WORK for `equiv run`. Nothing else is written.
**Testing**: CTest `evidence.r7_equiv_compare` and `evidence.r7_equiv_refuses_registered`, which use planted folders
under tests/evidence/equiv/ and a planted git repository that the test builds in its work folder.
**Target Platform**: Windows x64, with portable code for Linux.
**Project Type**: repository tooling CLI.
**Performance Goals**: compare runs in under 2 s on a run folder of 1000 songs. Export runs in under 10 s on
scripts/experiments.
**Constraints**:
- No registered mode and no holdout. Refusals happen before any process starts or any file is written.
- No network, no Qt.
- Output is deterministic and byte-identical on repeat.
- No absolute path outside the `environment` block.
**Scale/Scope**: about 900 lines of C++, about 250 lines of CMake tests, four schema files.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; the only Python started is the repository runner itself (the code under test) |
| II Offline, deterministic | pass: no network; fixed clock given to both runners; repeat identity tested |
| III Modular, safe integrations | pass: refusals of holdout, backup, sealed and R6-004 inputs and registered seeds before any start; never `--bin-root` |
| IV Verified MIDI correctness | pass: song files compared by sha256, index rows as text |
| V Test-first, evidence | pass: two named CTests; planted different cases at named paths; real-shaped pair (condition 9) |
| VI Honest quality | pass: library_unspecified never a pass; estimates withheld from the report text |
| VII Provenance, license | pass: no copied content; exports only repository files at a named revision |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/
├── equiv_compare.h / .cpp   # folder walk, field classes, tolerance, verdict order, first difference
├── equiv_export.cpp         # git ls-tree / cat-file export and manifest
├── equiv_run.cpp            # refusals, worktrees, runner starts, songs copy, record
├── equiv_report.cpp         # Markdown with withheld values
├── equiv.h / equiv_commands.cpp  # the shared declarations and the compare, export and report registrations
├── refusals.h / .cpp        # registered-input and seed refusal rules (shared later by MG-908)
└── commands.cpp             # registers the four commands
docs/cli/schema/
├── evidence-equiv-compare.schema.json   # mg.evidence.equiv.compare/1
├── evidence-export.schema.json          # mg.evidence.export/1
├── evidence-equiv-run.schema.json       # mg.evidence.equiv.run/1
└── evidence-equiv-causes.schema.json    # mg.evidence.equiv.causes/1
tests/evidence/equiv/
├── compare.cmake            # evidence.r7_equiv_compare
├── refuses.cmake            # evidence.r7_equiv_refuses_registered
├── pairs/                   # planted pairs (identical, six different cases, tolerance in/out, excluded fields)
├── real/                    # real-shaped pair captured from a dev dry run of E02 (condition 9) + capture note
└── keys.txt                 # field names the comparator treats specially (key-presence check)
```

**Structure Decision**: Each command gets its own source file in the MG-906 library. The refusal rules sit in a
shared file because MG-908 selfcheck and later G2 commands apply the same holdout and seed rules.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| git worktrees under WORK for `equiv run` | the runner reads the whole repository (entries, fixtures, freeze files) from `--root` and its git state | exporting the whole tree costs more and makes `driving_commit` null on both sides |
| Default exclusions `scripts_r6_sha256` and `driving_clean` in `equiv run` | the old side differs from the new one in exactly its scripts tree, by design (rule 5.3 code identity) | comparing them would always report `different` |
