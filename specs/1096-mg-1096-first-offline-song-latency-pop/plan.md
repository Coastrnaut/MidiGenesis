# Implementation Plan: First offline song and latency on the pop slice

**Branch**: `specs/r8-next2` (spec folder `specs/1096-mg-1096-first-offline-song-latency-pop`) | **Date**: 2026-12-11 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1096-mg-1096-first-offline-song-latency-pop/spec.md`

## Summary

Add journey assertions and one record, no product code. (1) A first-song journey test runs the studio offscreen on a
temporary clean profile under the existing offline probe (`mg_repo_check offline-probe watch`, which points proxy
variables at a counting sink, strips provider-key variables and samples the connection tables), drives quick start,
the explicit offline choice, the pop recipe (at most 8 bars), audition and MIDI export, and asserts: probe verdict
clean, in-process transport counters unchanged (`include/midigenesis/qt/transport_counters.h`), offline announcement
text seen, exported events equal the auditioned sketch through the independent SMF reader
(`tests/oracles/fileformat/smf.cpp`). A planted-call negative variant must fail. (2) A timing step, allowed only on
the measurement host inside a released quiet window, times generation, render and preview apart (1 cold + 5 warm
samples), checks timed output equals an untimed reference, and otherwise writes "not measured". (3) A human-task row
holds the owner record bound to the SHA or "not evaluated". All three go into one JSON record per candidate SHA that
MG-1097 reads.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and AppleClang dev builds), CMake/CTest

**Primary Dependencies**: Qt 6 Widgets (studio journey only, offscreen), mg_core (Qt-free) for event comparison,
mg_repo_check `offline-probe`, the independent SMF reader under tests/oracles/fileformat

**Storage**: one JSON record per candidate SHA in the feature evidence folder; temporary clean profile per run

**Testing**: CTest; journey test with `RESOURCE_LOCK qt-offscreen` and `QT_QPA_PLATFORM=offscreen`, timeout 300;
negative test (planted call); a timing driver run by hand on the measurement host (never a CTest step, never in a
gate)

**Target Platform**: Windows x64 of record; Linux/macOS run the journey as dev platforms (timing only on the
measurement host)

**Project Type**: desktop app (studio) plus CLI tools; this feature adds tests and a record only

**Performance Goals**: none claimed; the 60 s first-sketch figure is a target recorded beside observed figures

**Constraints**: zero outbound connections (constitution II); no key in the profile; timing only in released quiet
windows (start WIN); no generator, export-pack, consent or CMake preset changes (FR-012)

**Scale/Scope**: one journey test, one negative test, one record schema, one timing driver mode, one human-task
template row

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only; no Python added | pass |
| II Offline, deterministic core | journey proves zero outbound; event comparison in Qt-free mg_core types | pass |
| III Safe optional integrations | no provider path touched; AI offer refused explicitly, announced | pass |
| IV Verified MIDI correctness | exported file read by the independent SMF reader, event equality | pass |
| V Test-first evidence | negative planted-call test written before the positive journey; record bound to SHA | pass |
| VI Honest quality, no unsupported claims | 60 s is a target; "not measured"/"not evaluated" instead of invented figures | pass |
| VII Provenance and privacy | owner record is the owner's own; no transcript, no key, no personal data in the record | pass |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/1096-mg-1096-first-offline-song-latency-pop/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/first-song-record.md
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
tests/qt/test_first_offline_song.cpp          new journey test (positive + planted negative modes)
tests/qt/CMakeLists.txt                        two add_test lines (ux.first_offline_song, ux.first_offline_song_negative)
tests/fixtures/first_song_record/               record schema fixture and planted records (stale SHA, timed != untimed,
                                               60 s stated as achieved) for the record check
  (timing: `mg_studio_tests first_offline_song --timing`, same program) (refuses without the quiet-window release file)
```

**Structure Decision**: journey assertions live beside the existing studio journeys in tests/qt (owner of
ux.studio2_first_song); the record check is a mode of the same test program so no new target or preset is added.
The planning note names `journey assertions` as the only owned files; the tests/fixtures/first_song_record/ folder is data for
those assertions.

## Complexity Tracking

No violations.
