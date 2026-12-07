# Research: MG-891

## R1. Guard entries for the seams source
- Decision: one source `src/cli/studio_analyze_seams.cpp`; two `_cli_allow` entries, `seam_metrics\.h` count 1 and
  `seamReport` count 2 (`seamReportToJson(analysis::seamReport(score))`, two matches in one expression). The same shape
  as the existing `src/cli/main.cpp` entries.
- Rationale: `guard_verdict` compares a per-pattern count per file. Any use of the report needs the include and the
  call. One entry would need the header to come through another header, which would hide the use.
- Alternatives: put the call in studio_album_export.cpp (rejected: that source also realises and writes export files);
  a header-only wrapper (rejected: hides the include).

## R2. Byte-equal comparison path
- Decision: `midigenesis mgl compile SONG --out song.mid --seed 1` (default mode), then `midigenesis analyze song.mid
  --all` and `midigenesis_ws studio analyze --all --input song.mid --json`. Read the `seams` value of each with
  CMake `string(JSON GET)`, which serialises both the same way, and compare the strings. Also compare
  `studio analyze --all --mgl SONG --seed 1` (the plan realised in studio) with the same legacy report.
- Rationale: legacy analyze reads only MIDI or project files (`loadAny`). Both CLIs import MIDI through
  `midi::smfToComposition`.
- Alternatives: comparing raw stdout (rejected: the two envelopes differ outside `seams`).
- Risk: if the studio `--mgl` route keeps section data that the MIDI route loses (or the reverse), the second
  comparison may differ. The `--input .mid` route is the binding one for FR-006. Any `--mgl` difference is reported,
  not hidden.

## R3. Engine mode reach (after MG-760)
- Decision: parse `--engine-mode` with `gen::engineModeFromName`. A bad value fails with `studio.usage.engine_mode`
  (exit 2), as reproduce does, and the message names `kEngineModeValues`. The mode is set on the MGL compile options
  used by the .mgl realisation (the studio core .mgl path through `readLegacy`, which gains an engine-mode argument
  with default `Default`) and by the `--seeds` realisation. A non-MGL input with the option is a usage error.
- Rationale: FR-002, condition 2. The analysis code never sees the mode.
- Alternatives: a global/env switch (rejected: invisible to the guard and the audit).

## R4. No peek
- Decision: the engine-mode test uses one hand-built plan written by the test script into its work directory. Every
  log line names its inputs. The seams-block test runs default mode only.
