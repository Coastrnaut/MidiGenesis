# Implementation Plan: `mg_evidence cleanroom`: rebuild a commit in a detached worktree and compare (MG-953)

**Branch**: `feat/mg-953-955-orchestration-2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

A port of evidence.py's clean-room driver (scripts/experiments/evidence.py:1346-1510) into the MG-906 evidence tool:

- **Compare mode**: `cleanroom --reference A --candidate B` calls MG-910's `compareReport` and `cleanroomMd` and adds
  evidence.py's compare-mode keys, so the old command line keeps its bytes.
- **Commit mode**: `checkoutState`, `step`, `cleanroomBuild` and `cleanroom`: a detached worktree of the commit under
  out/cleanroom, the build (registered mode) or the development binaries, `mg_evidence run-all` inside the worktree,
  MG-910's compare, and the worktree removal in a finally-equivalent scope guard.
- **Report**: cleanroom-report.json (pretty, `ensure_ascii=False`, final newline) and cleanroom-report.md, written
  atomically through MG-950's `atomic_write`.

The equivalence test runs evidence.py and the new tool side by side under `mg_evidence equiv` (MG-907):

- the O7 bundle pairs (identical, one content byte, volatile only) and an invalid pair, built from the MG-791 synthetic
  fixture run folder (S/P inputs);
- the development clean room on the MG-795 planted git root (entry E81, stand-in analysis, development binaries);
- the planted failures: a commit that does not exist, a planted content byte in the reference, a run-all failure, and
  two registered-mode failure records on a synthetic root (no record with a preset absent from the presets file, and a
  synthetic record whose preset is not a build preset), both stopping before any build.

## Technical Context

**Language/Version**: C++20 in tools/evidence (portable standard C++). CMake script-mode test; the two existing MG-795
Python harnesses gain a tool switch.
**Primary Dependencies**:
- mg_evidence_lib: MG-906 canonjson, files, proc and cli; MG-907 equiv and refusals; MG-910 bundle (compareReport,
  cleanroomMd, bundleVerify); MG-950 run-all (started as a child process) and journal's `atomic_write`; MG-916 build
  record reader.
- mg_core `mg::Json`.
**Storage**: `<root>/out/cleanroom/cleanroom-<stamp>-<sha10>[-n]/` (src removed at the end, bin in registered mode,
run) and the sibling `-report` folder, or `--report-dir`.
**Testing**:
- `evidence.r7_cleanroom` (new): tests/evidence/cleanroom/cleanroom.cmake.
- `governance.r6_cleanroom_compare` and `governance.r6_cleanroom_planted_diff`: existing names, with a second pass over
  the new tool.
**Target Platform**: Windows x64 (runs of record). The code is portable; the build priority wrapper is the only seam
(`cmd /c start /belownormal /wait /b` on Windows, `nice -n 10` on Linux).
**Project Type**: repository tooling CLI.
**Performance Goals**: compare mode under 2 s on the fixture pairs; the development clean room adds under 10 s to the
run-all time; the test stays within 900 s.
**Constraints**:
- Byte-equal reports to evidence.py, apart from the declared volatile run-id timestamp.
- No network library; git, cmake and run-all through the process helper only.
- Every process start is bounded: worktree add and remove 600 s, every other step 7200 s (MG-950's timed start).
- The worktree is removed on every path, including an exception between add and compare.
- No registered-mode build in tests; no holdout; no provider.
**Scale/Scope**: about 350 lines of C++, one CMake test script, one schema file, a tool switch in cleanroom_common.py.

## Research condition 10 census (keys the clean room reads from another program)

| key | file / stream | class | emitter citation | old default kept |
|---|---|---|---|---|
| the record itself | docs/lab/engineering/rounds/round6/evidence-build.json | optional | absent until MG-769; written by scripts/experiments/evidence.py:3693-3711 (`freeze_record`), new emitter MG-916 | `{}` (evidence.py:1374-1375) |
| `configurations.release` | evidence-build.json | optional | evidence.py:3739-3800 (`freeze_build` writes only the configurations that built) | `{}` |
| `configurations.release.preset` | evidence-build.json | optional (record absent) | evidence.py:3683 (`config_record` writes `preset` on every path) | `windows-msvc-release` (evidence.py:1376); finding F1: the emitter writes a configure preset here |
| `configurations.release.clis` | evidence-build.json | optional (record absent) | evidence.py:3688 (`config_record` writes `clis` on every path) | `midigenesis`, `midigenesis_studio_core` (evidence.py:1272, 1377) |
| `buildPresets[].name` / `.configurePreset` | the commit's CMakePresets.json | optional | CMakePresets.json (committed; a build preset may be absent at an old commit) | no configure preset: step configure exit 5 (evidence.py:1378-1384) |
| `rev-parse` sha | git stdout | required for commit mode | git rev-parse --verify --quiet | empty means `commit` null and step worktree_add exit 2 (evidence.py:1415-1418), kept: this is evidence.py's record, not a silent default |
| `worktree list --porcelain`, `branch --list`, `status --porcelain`, `rev-parse HEAD` | git stdout | optional | git (empty output on failure) | `""` (evidence.py:1355-1359), kept |
| `content_root` | bundle-manifest.json in each bundle | required | MG-910 census (tools/evidence/bundle.cpp `bundleWrite`; evidence.py:509-546) | n/a: a bundle without it fails verify (exit 5, MG-910) |
| run-all exit code and `<run>/run/bundle.zip` | child process | required | MG-950 run-all (exit 0 only with a written bundle on outcome complete) | missing bundle: step bundle exit 3 (evidence.py:1428-1431) |

No studio output is read by the clean room itself (run-all and the entry runner class their own keys, MG-950..952).
A missing required key exits 5 naming the key and the file (spec FR-011); in a run of record that means fix and
rerun. The equivalence report lists every silent default above with its class.

## Research condition 5 map (each raise of the old path to its record)

| old raise or failure (evidence.py) | line | new record |
|---|---|---|
| `Fail(EXIT_USAGE, "cleanroom needs --reference and exactly one of ...")` | 1488 | exit 2, same text on stderr |
| argparse error (unknown option) | 1481-1484 | exit 2 (usage text from the mg_evidence cli; declared: text differs, code equal) |
| `Fail(EXIT_IO, "bundle <name> missing")` (compare mode) | 1493 | exit 3, same text |
| `Fail(EXIT_IO, "reference bundle <name> missing")` (commit mode) | 1401 | exit 3, same text |
| `Fail(EXIT_IO/EXIT_VALIDATION)` from verify inside compare | 554, 563 | exit 3 / 5 with MG-910's text |
| `OSError` / `TimeoutExpired` in `step` | 1365-1366 | that step's exit_code -1, the run continues to the finally part |
| an unexpected exception inside the try block | 1413-1446 | the scope guard still removes the worktree and prunes; the tool then exits 3 with `error: cleanroom internal: <what>` and no report (declared difference: evidence.py printed a traceback with exit 1 after removing the worktree) |
| `OSError` writing the report | 1502-1505 | exit 3 `error: cannot write <name>` (declared difference: evidence.py died with a traceback) |

## Record identity (rule 5.3), declared before merge in the path map

- Volatile fields: the timestamp segment of `worktree` (`cleanroom-<stamp>-...`) and of the default report folder name;
  tests use `--report-dir`, so only `worktree` carries it.
- Code-identity fields: none in the report. The run-all driver inside the clean room changes from the commit's
  evidence.py to `mg_evidence run-all` and the registered build list gains `mg_evidence`; neither appears in the report
  (steps keep names and exit codes only). The run folder inside the clean room carries run-all's own 5.3 fields
  (MG-950's declaration), which reach the compare only through the bundle's environment part.
- Every other difference returns the group.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: C++ and CMake; evidence.py stays only as the oracle until MG-964 |
| II Offline, deterministic | pass: no network; reports byte-equal apart from the declared run-id timestamp |
| III Modular, safe integrations | pass: git, cmake and run-all only through the proc helper; MG-907 refusals and MG-908 secret-like refusal on every path option |
| IV Verified MIDI correctness | n/a (no songs are written by the clean room) |
| V Test-first, evidence | pass: oracle comparison on S/P inputs and a planted git root, five planted failures, worktree census before and after |
| VI Honest quality | pass: a missing required key is exit 5, never a silent default; OK line only on a full pass |
| VII Provenance, license | pass: root-relative paths only; `<external>/<name>` outside the root |

Post-design re-check: pass. No new dependency; the mg_evidence link guard keeps the tool Qt-free and network-free.

## Project Structure

### Documentation (this feature)

```text
specs/953-mg-953-mg-evidence-cleanroom/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/cleanroom-cli.md
├── equivalence.md          # written at implement: inputs, classes, per-field verdicts, planted cases
└── checklists/
```

### Source Code

```text
tools/evidence/
├── cleanroom.h / .cpp           # checkoutState, step, cleanroomBuild, cleanroom (scope-guarded removal), relTo
└── cleanroom_commands.cpp       # registers `cleanroom` (options, usage rules, exits, report writing)
docs/cli/schema/
└── evidence-cleanroom.schema.json   # cleanroom_report.v1 inside the mg.evidence.cli/1 envelope
tests/evidence/cleanroom/
└── cleanroom.cmake              # evidence.r7_cleanroom: O7 pairs, dev clean room, five planted failures, one planted failing verdict
tests/r6/pipeline/cleanroom/
└── cleanroom_common.py          # + --tool python|evidence switch (default python; the CTests run both)
tests/evidence/CMakeLists.txt    # registers evidence.r7_cleanroom inside if(... TARGET midigenesis_ws ...)
tests/r6/experiments.cmake       # passes --evidence $<TARGET_FILE:mg_evidence> to the two cleanroom CTests where the targets exist
tools/evidence/CMakeLists.txt    # + the two source files
docs/lab/round6/experiments-path-map.md                          # + cleanroom rows and the declared fields
docs/lab/engineering/rounds/round7/equivalence/orchestration.md  # clean-room part (MG-960 consolidates)
```

**Structure Decision**: one library file and one registration file, as MG-908 and MG-950. MG-954 links `checkoutState`
and `relTo`; MG-955 links nothing from here but its release check reuses MG-910 verify.

## Complexity Tracking

| Deviation | Why needed | Simpler alternative rejected because |
|---|---|---|
| Registered build list gains `mg_evidence` | the commit's own driver must run inside the clean room | running the caller's mg_evidence against an old commit would not rebuild the commit's pipeline |
| Windows build without the `& call exit %^errorlevel%` suffix | the process helper refuses arguments holding `%` | `start /wait` already returns the child's exit code through `cmd /c` (research R2), checked by a planted failing build command at implement |
