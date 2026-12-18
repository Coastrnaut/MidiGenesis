# Implementation Plan: Industrial weight profile v2, calibrated beside v1 (MG-3683)

**Branch**: `feat/mg-3683-3688` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3683-mg-3683-industrial-profile-calibration/spec.md`

## Summary

Add banded terms to the core weight profile (per-term tolerance and scale, empty for every existing profile so v1 math
is untouched), a calibration routine in the Qt-free core that splits the industrial titles by seed and derives a v2
profile from the calibration half (median target, IQR band, equal weights), a `studio chart calibrate` command that
writes the profile, split and report, a pinned `industrial-v2` resource loaded by name, and a profile version on every
chart analysis composite. Score-bounds (suggest) refuses banded profiles. A migration test pins v1 values for the funk
and industrial fixtures.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake

**Primary Dependencies**: mg_core only (analysis, chart dialects, embedded resources); no Qt, no network

**Storage**: files: the committed profile resource (resources/analysis/profiles/industrial-v2.json); calibration
outputs in a caller-chosen folder

**Testing**: CTest: a core unit test (band rule, quartiles, split, profile document round trip, v1 migration pins), a
CLI test (calibrate twice on planted charts, byte-identical; refusals), suggest refusal, golden updates

**Target Platform**: Windows x64 (record), Linux and macOS (dev)

**Project Type**: library + CLI

**Performance Goals**: calibrate 200 charts in under 2 minutes on the dev machine (each chart is analysed once)

**Constraints**: v1 and every built-in profile byte-identical; deterministic output bytes; private charts read by path,
never copied into the repository

**Scale/Scope**: 200 titles, 5-8 terms

## Constitution Check

- Principle I (Windows primary, platform seams): no platform code. PASS
- Qt-free core: the profile, band rule and calibration live in src/analysis (mg_core); the command is a studio command
  over the core. PASS
- Offline: no provider, no network. PASS
- Evidence and privacy: only derived numbers, titles and hashes are committed; the charts stay private. PASS
- Preserve historical numbers: v1 values are pinned by a migration test; v2 is a new version, never in place. PASS
- Spec Kit: one specs folder; MG id bound. PASS

## Project Structure

### Documentation (this feature)

```text
specs/3683-mg-3683-industrial-profile-calibration/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/calibrate-cli.md, contracts/weight-profile.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/analysis.h          # WeightProfile tolerances/scales/version/sha256; termFit(); profileVersion()
include/midigenesis/analysis/profile_calibration.h  # new: split, quartiles, profile document read/write, calibrate
src/analysis/analysis.cpp                        # compositeScore uses termFit; weightProfileFor("industrial-v2")
src/analysis/profile_calibration.cpp             # new
src/analysis/chart_analysis.cpp                  # composite.profile_version (+ profile_sha256 for a resource profile)
src/analysis/chart_headroom.cpp                  # term score through termFit (v1 identical)
src/cli/suggest.cpp                              # refuse banded profiles
src/cli/studio/studio_chart.cpp                  # `studio chart calibrate`
resources/analysis/profiles/industrial-v2.json   # the calibrated profile (derived numbers, titles, hashes)
resources/MANIFEST.json, cmake/MidiGenesisResources.cmake  # kind analysis.profile, embedded beside the guides
tests/analysis/profile_calibration_check.cpp     # core test
tests/cli/chart_calibrate.cmake                  # CLI test on planted charts
```

**Structure Decision**: the calibration is a core routine so the same code computes the committed numbers and the test
numbers; the CLI only reads files and writes outputs.

## Design notes

- Band rule (FR-010): `fit = clamp(1 - max(0, |v - target| - tolerance) / scale, 0, 1)` when the profile has a
  tolerance for the term; otherwise the existing rule (target: `1 - |v - t|`, none: raw value). One function, `termFit`,
  used by compositeScore and the headroom report, so all CHART paths agree.
- Profile version (FR-011): `profileVersion(p)` = p.version when set (resource profiles), else `<name>-v1`. The resource
  profile also carries the sha256 of its file (manifest form, CRLF folded to LF); the analysis composite prints it as
  `profile_sha256`.
- `unpitchedSoundLane` treats `industrial-v2` like `industrial` (same measurement, lanes 07 and 08 unpitched).
- Calibration is computed on the chart analysis metrics with weights `industrial` and lead from the MG-3684 map, so v2
  measures exactly what v1 measures; only the per-term scoring changes.
- The committed profile is produced by running the command on the 200 private charts (industrial/cli/built/NNN/
  song.mgchart is not committed; the list file lives in the scratchpad). The report goes to research with the split.

## Complexity Tracking

None.
