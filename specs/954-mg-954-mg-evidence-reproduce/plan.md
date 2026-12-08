# Implementation Plan: `mg_evidence reproduce`: re-run everything on a build and compare (MG-954)

**Branch**: `feat/mg-953-955-orchestration-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

Part 1, a port of evidence.py's reproduce path (scripts/experiments/evidence.py:2175-2345) into the MG-906 evidence
tool:

- **Build check**: MG-916's `check_evidence_build` port over every configuration of the record.
- **Re-run**: `mg_evidence run-all --rerun-all --bin-root DIR --out <out>/pipeline --root ROOT` as a child process.
- **Compare**: the `Compare` walker (timing, volatile, exact; lists by length then element; `step` tags) over
  result.json and manifest.json of every entry, then the shadow root and the claim table and tables rendered through
  MG-911 and compared line by line.
- **Report**: reproduce-report.json in `dumps` form, exit 0 reproduced, 5 otherwise.

Part 2, the reproduction-rules.md layer (`--track A|B|C`): each exact difference of the report, plus the note hashes,
stored SMF files and raw.json, mapped to its artifact row and value class with MG-907's classifier (`tolerance`, the
causes file), a cause from the closed list and a per-entry label; written to reproduce-track.json.

The equivalence test runs evidence.py and the new tool side by side under `mg_evidence equiv` (MG-907) on the MG-823
planted root (E81, E82; synthetic evidence-build record naming the development binaries), and the track layer is
checked on planted mismatches against the frozen rules.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode test; the MG-823 Python harness
gains a tool switch.
**Primary Dependencies**:
- mg_evidence_lib: MG-906 canonjson, files, proc and cli; MG-907 refusals and the equiv classifier (`tolerance`,
  causes-file reader, exposed from equiv_compare.cpp through a small header); MG-910 volatile keys and `volatileString`;
  MG-911 claims and tables render; MG-914 experiments-file parser; MG-916 build check; MG-953 `relTo`; MG-950 run-all
  started as a child process.
- mg_core `mg::Json`.
**Storage**: `<out>/` only: pipeline/ (run-all's run folder), shadow/ (copies), reproduce-report.json and, with
`--track`, reproduce-track.json. Default `<root>/out/reproduce/<head10>-<n>`.
**Testing**:
- `evidence.r7_reproduce` (new, Part 1): tests/evidence/reproduce/reproduce.cmake.
- `evidence.r7_reproduce_tracks` (new, Part 2): tests/evidence/reproduce/tracks.cmake.
- `governance.r6_reproduce_rebuilds|planted_difference|timing_tolerated|wrong_build`: existing names, with a second pass
  over the new tool.
**Target Platform**: Windows x64 (runs of record); portable code, built by the Linux presets.
**Project Type**: repository tooling CLI.
**Performance Goals**: the test stays within its 900 s timeout; the comparison adds under 2 s to run-all on the
planted root (logged, not asserted).
**Constraints**:
- Byte-equal reproduce-report.json to evidence.py, with and without `--track`.
- No network; run-all through the process helper only; no registered-mode run on the repository in tests.
- Outputs only under `--out`; the results of record, the evidence release and earlier run folders are never written.
**Scale/Scope**: about 500 lines of C++ for Part 1 and 250 for Part 2, two CMake test scripts, two schema files, a
harness switch in test_reproduce.py.

## Research condition 10 census (keys reproduce reads from another program)

| key | file / stream | class | emitter citation | old default kept |
|---|---|---|---|---|
| `source_commit` | evidence-build.json | required | scripts/experiments/evidence.py:3702 (`freeze_record` writes it on every path); new emitter MG-916 | n/a: absent means exit 3 with evidence.py's text (evidence.py:2259-2260) |
| `configurations` | evidence-build.json | required by the build check | evidence.py:3710 | absent: wrong_build "evidence-build record missing or without configurations" (run_experiment.py:159-160) |
| `configurations.<cfg>.clis` and the five VERSION_FIELDS record keys | evidence-build.json | required | evidence.py:3683-3689 (`config_record`) | absent: wrong_build with run_experiment.py:169-184's reasons |
| `sourceCommit`, `buildType`, `fpMode`, `qt`, `compiler` | each CLI's `--version --json` | required | src/core/build_provenance.cpp:53-59 (`BuildProvenance::toJson`); MG-916 census | absent: wrong_build (the value differs from the record) |
| `outcome` (as `pipeline`) | run-all summary on stdout | required | evidence.py:970 (run_all's summary); new emitter MG-950 | no JSON on stdout: exit 3 (evidence.py:2276-2278); a summary without `outcome` exits 5 naming the key and "run-all summary" (declared difference: evidence.py wrote `pipeline` null) |
| compared result.json / manifest.json values | committed and re-run run folders | not keys: compared values | MG-951/952 run files | an absent file is one exact difference `<absent>` / `present` (evidence.py:2289-2291) |
| `primary`/numbers fields used by the renderers | re-run result.json | per MG-911's census | MG-911 | MG-911's defaults |
| `notes_sha256`, `identity_sha256`, songs/index.csv `sha256` column (Part 2) | compared run files | optional (compared only where present) | src/cli/studio_core.cpp:281 (`notes_sha256` of the mgl_plan realisation) and src/analysis/metric_seam.cpp:310,316 (`identity_sha256`), kept in run files only by analyses that write them; run_experiment.py:447-457 (index.csv with the sha256 column) | absent on both sides: not compared; on one side: a mismatch with cause unexplained |

The equivalence report lists every old silent default (`read_json(...)` returning None, `summary.get("outcome")`,
`record.get("configurations") or {}`) with its class. A missing required key exits 5 naming the key and the file; in a
run of record that means fix and rerun.

## Research condition 5 map (each raise of the old path to its record)

| old raise or failure (evidence.py) | line | new record |
|---|---|---|
| argparse: `--build-dir` missing, unknown option | 2320-2327 | exit 2 (cli usage text; declared: text differs, code equal) |
| `Fail(EXIT_IO, "... missing: no evidence build to reproduce (MG-769 pending)")` | 2259-2260 | exit 3, same text |
| `Fail(EXIT_IO, "build folder <name> missing")` | 2261-2262 | exit 3, same text |
| `Fail(EXIT_IO, "run folder <name> exists and is not empty")` | 2270-2271 | exit 3, same text |
| `Fail(EXIT_IO, "run-all could not re-run the entries (exit N): <stderr tail>")` | 2276-2278 | exit 3, same text (stderr tail from the new run-all; a declared code-identity difference when the text differs) |
| an exception in family_table / claim_table / tables_render (traceback, exit 1) | 2296-2306 | exit 3 `error: shadow render: <what>`, run folder kept (declared difference) |
| `OSError` writing the report (traceback) | 2339-2340 | exit 3 `error: cannot write reproduce-report.json` (declared difference) |
| outcome != reproduced | 2342 | exit 5 (with `--track`: the track verdict, spec Clarifications) |

## Record identity (rule 5.3), declared before merge in the path map

- Volatile: the output folder name (`run`), the shadow and pipeline folder paths; run-all's own declared fields inside
  `<out>/pipeline` (MG-950).
- Code-identity: none in reproduce-report.json. The stderr tail in a run-all failure text is declared if it differs.
- reproduce-track.json is new (no old counterpart); its schema is committed before merge.
- Every other difference returns the group.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; evidence.py stays only as the oracle until MG-964 |
| II Offline, deterministic | pass: no network; byte-equal report; the track layer is a pure function of the report and the run folders |
| III Modular, safe integrations | pass: run-all only through the proc helper; MG-907 refusals and secret-like refusal on path options |
| IV Verified MIDI correctness | pass: stored SMF bytes and note hashes compared in Part 2 (byte-identical under A and C) |
| V Test-first, evidence | pass: oracle comparison on the planted root, four existing scenarios on both tools, six planted track cases |
| VI Honest quality | pass: library_unspecified never a pass; a missing required key is exit 5; OK line only on a full pass |
| VII Provenance, license | pass: root-relative paths only; reproduction-rules.md read only, its sha256 recorded in the track document |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/954-mg-954-mg-evidence-reproduce/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/reproduce-cli.md
├── equivalence.md          # written at implement
└── checklists/
```

### Source Code

```text
tools/evidence/
├── reproduce.h / .cpp            # Compare walker, shadowRoot, reproduce (Part 1)
├── reproduce_track.h / .cpp      # artifact rows, classes, causes, labels (Part 2)
├── reproduce_commands.cpp        # registers `reproduce` (options, usage rules, exits)
└── equiv_classes.h               # exposes MG-907's tolerance() and causes-file reader (moved from equiv_compare.cpp, unchanged)
docs/cli/schema/
├── evidence-reproduce.schema.json        # midigenesis.r6.reproduce.v1 in the envelope
└── evidence-reproduce-track.schema.json  # midigenesis.r7.reproduce_track.v1
tests/evidence/reproduce/
├── reproduce.cmake               # evidence.r7_reproduce: old vs new on the planted root, out-folder guard, one planted failing verdict
└── tracks.cmake                  # evidence.r7_reproduce_tracks: six planted track cases on A, B and C
tests/r6/pipeline/reproduce/test_reproduce.py   # + --tool python|evidence switch; both passes in the four CTests
tests/evidence/CMakeLists.txt     # registers both tests inside if(... TARGET midigenesis_ws ...)
tests/r6/experiments.cmake        # passes --evidence to the four reproduce CTests where the targets exist
docs/lab/round6/experiments-path-map.md
docs/lab/engineering/rounds/round7/equivalence/orchestration.md
```

**Structure Decision**: Part 1 and Part 2 in separate files so the proposed split (MG-954b) can land as its own change.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| MG-907's classifier moved behind equiv_classes.h | one value-class rule for Track C and reproduce | a second copy of the tolerance rule could drift from research rulings D1-D2 |
| Track document separate from the report | the report must stay byte-equal to evidence.py | adding fields to the report would break old-vs-new identity |
