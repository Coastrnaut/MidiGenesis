# Implementation Plan: Byte-equal release-folder manifest (MG-1012)

**Branch**: `round8/mg-1011-1014-buildci` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1012-mg-1012-byte-equal-release-folder-manifest/spec.md`

## Summary

1. `cmake/repro_manifest.cmake` (new, `cmake -P`): modes `write`, `compare`, `check`, `parse`, `scan`
   (contracts/repro-manifest.md). Pure CMake: `file(GLOB_RECURSE)`, `file(SHA256)`, `file(SIZE)`,
   `file(STRINGS ... REGEX)` for the Qt build string and the scan (UTF-8, and `ENCODING UTF-16LE`).
2. Option `MIDIGENESIS_REPRODUCIBLE_PATHS` (root CMakeLists.txt, default OFF). In `mg_apply_flags`
   (cmake/MidiGenesisCompilerFlags.cmake), only when ON:
   - MSVC: `/d1trimfile:<source root>` and `/d1trimfile:<binary root>` compile options (native separators);
     `/PDBALTPATH:%_PDB%` link option only for configurations that link debug information (Debug, RelWithDebInfo).
   - GCC/Clang: `-ffile-prefix-map=<source root>=.` then `-ffile-prefix-map=<binary root>=build` (the binary root is
     inside the source root; the more specific map comes last).
   - Nothing else: no optimisation, /fp, warning or define change.
3. `tests/cmake/repro_manifest_test.cmake` (new), CTest `build.repro_manifest` in tests/build.cmake: planted folders in
   WORK (contract §Planted cases) plus a source check that the option is declared OFF and the repro block adds no
   optimisation, /fp or warning flag.
4. windows-ci.yml: `workflow_dispatch` input `repro` (boolean, default false) and job `repro-release`
   (`if: github.event_name == 'workflow_dispatch' && inputs.repro`, timeout 240, no sccache): checkout into `a` and
   `repro-second-checkout-b`, Qt, MSVC environment, Python 3.12 (configure registers the tests), configure each with
   the CI Ninja preset, `-DMIDIGENESIS_SCCACHE=OFF -DMIDIGENESIS_REPRODUCIBLE_PATHS=ON`, build Release, write both
   manifests, scan both folders for both roots (information), compare (decides the job), upload manifests and report.

## Technical Context

**Language/Version**: CMake 3.25+ (script mode; `cmake_language(EXIT)` used when available, 3.29+); GitHub Actions YAML
**Primary Dependencies**: none new
**Storage**: manifest text files ("\n" endings)
**Testing**: CTest `build.repro_manifest` (planted folders in the build tree); MG-1011's `build.ci_signal_policy` must
still pass with the new job
**Target Platform**: Windows (record), Linux/macOS (script portable; flags per compiler)
**Project Type**: build configuration and a build-description tool
**Performance Goals**: the planted test under 60 s (bounded by TIMEOUT 300); not sampled
**Constraints**: option default OFF (Windows default outputs unchanged); never read out/r6-evidence, out/r6-holdout or
the freeze worktree; no CI triggered in the paid window; MG-769 record and gate repro unchanged
**Scale/Scope**: 2 new scripts, 3 edited CMake/YAML files, 1 registration

## Constitution Check

- I Native toolchains, Windows outputs byte-identical by default: option OFF; flags only under the option. PASS
- II Offline: the tool reads local files only; no download. PASS
- V Test-first: planted test written before the tool; the test fails while the tool is missing. PASS
- VI Honest quality: the repro job's result is the only reproducibility claim; the scan only localises; WIN
  localisation and any remaining difference are disclosed, not assumed. PASS
- VII Provenance: manifests contain no absolute path, host or time. PASS
- No unsafe flags: governance.r7_fp_flags still runs; the test also checks the repro block. PASS

Post-design re-check: PASS.

## Project Structure

```text
specs/1012-mg-1012-byte-equal-release-folder-manifest/  plan, research, data-model, quickstart, contracts/repro-manifest.md
cmake/repro_manifest.cmake                  new
cmake/MidiGenesisCompilerFlags.cmake        repro block in mg_apply_flags (S5, first writer)
CMakeLists.txt                              option MIDIGENESIS_REPRODUCIBLE_PATHS (S5)
tests/cmake/repro_manifest_test.cmake       new
tests/build.cmake                           build.repro_manifest registration
.github/workflows/windows-ci.yml            repro input and repro-release job (S3, after MG-1011)
```

**Structure Decision**: the tool sits with the other `cmake -P` tools in cmake/; the test with the build-description
checks. tools/evidence (S9) is not touched; the FB-014 record wiring is a named follow-up for its owner after X06.

## Complexity Tracking

None.
