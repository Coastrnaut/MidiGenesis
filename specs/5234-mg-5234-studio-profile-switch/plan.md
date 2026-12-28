# Implementation Plan: MG-5234 The studio can start with a profile of its own

**Branch**: `feat/mg-5234-startup-own-profile` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5234-mg-5234-studio-profile-switch/spec.md`

## Summary

`--profile <folder>` sets one process-wide *studio profile* before any window exists. Every place that today asks the
computer for one of the person's folders, settings or keys asks one small unit instead; that unit answers with the profile's
places, or, without the switch, with the same places as before. All starts in the tests, package checks and builds get the
switch. A guard reads the sources and the starters. A proof test runs the program's own start code against a stand-in person.

## Technical Context

**Language/Version**: C++20, CMake 3.25

**Primary Dependencies**: Qt 6 (Core, Widgets); nothing new

**Storage**: files in the profile folder; keys in memory only

**Testing**: CTest; QtTest programs in `mg_qt_tests` and `mg_studio_tests`; CMake script for the guard

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: desktop application

**Performance Goals**: none; the start gets no measurable extra work

**Constraints**: `mg_core` and `mg_workspace` stay free of Qt; no starter runs the real program before the switch works

**Scale/Scope**: 13 default places in `src/gui` and `src/qt`, 1 in `src/workspace`, 10 starters

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | Same code on the three platforms; Windows outputs without the switch are the same. Pass |
| II Offline core | No Qt in core or workspace; no connection is added. Pass |
| III Safe optional integrations | Keys of an own profile live in memory; the computer's key store is not asked. Pass |
| IV MIDI correctness | Not touched. Pass |
| V Proportionate verification | Red tests first; planted cases inside the guard; the real start code against a stand-in. Pass |
| VI Honest claims | The spec names what an own profile does not cover (other programs' things). Pass |
| VII Provenance and privacy | Messages name the folder the person typed; no key is written or shown. Pass |

Checked again after the design below: unchanged.

## Design

1. **`include/midigenesis/qt/studio_profile.h`, `src/qt/studio_profile.cpp`** (new): the only place in the studio that knows
   where things are kept.
   - `profileFolderFromArguments(args)`: no switch, a folder, or a refusal (`profile.arguments`).
   - `openStudioProfile(folder)`: checks and makes the folders, or refuses (`profile.folder`, `profile.persons_place`).
   - `useStudioProfile(profile)`: sets it for the process: the default settings format and path, the workspace layer's
     settings folder, and the key store in memory.
   - `studioAppDataFolder()`, `studioAppLocalDataFolder()`, `studioDocumentsFolder()`: the profile's folders, or the
     person's as before.
   - For tests: `setPersonFoldersForTests(...)` (the stand-in person's folders) and `clearStudioProfileForTests()`.
2. **The present callers** of the person's folders (list in [research.md](research.md), R2) call these functions.
3. **`src/qt/credentials.cpp`** `makePlatformCredentialStore()`: the profile's store first, then what is there today.
4. **`src/workspace/consent_store.cpp`, `name_list.cpp`**: `setUserSettingsFolder(folder)`: when set, the default consent
   record and name list are in that folder and the two environment variables are not asked.
5. **`src/gui/studio_start.h/.cpp`** (new): the body of `main.cpp` as `runStudio(app, arguments, hooks)`, so that the test
   runs the same start as the program. `main.cpp` keeps the application object, the names and the call. The switch is handled
   first, before `--monitor` and before any window.
6. **`src/gui/mainwindow.cpp`**: the status-bar note `ownProfileNote`.
7. **Starters**: see [contracts/profile-switch.md](contracts/profile-switch.md), "Starters".
8. **Guard** `build.studio_own_profile` (`tests/cmake/studio_own_profile_test.cmake`).
9. **Proof** `test_studio_own_profile` (`tests/gui/test_studio_own_profile.cpp`), and `studio.startup_own_profile`: the real
   program started twice with one profile, checking the profile's folder, the note's text on the output line of
   `--smoke-window` and the refusals' exit codes.
10. `docs/guides/quickstart.md`: the switch, beside `--workspace` and `--monitor`.
11. **Key texts** (FR-012): `keyStoreWords(text)` in the profile unit puts the studio's memory in the place of the computer's
    key store. The texts of the window that name Windows Credential Manager go through it; without a profile they come back
    unchanged, so their wording and the checks that read it stay as they are. The consent sentence of the Connect Claude
    window is a commit of its own, waiting for the owner's yes (ruling 473); the version without the yes is kept as a patch. `adviseFailure` in `src/ai` also names it, but
    the studio doesn't show that text.
12. **Starts outside the repository** (FR-013): a rule in `docs/guides/build.md`; `cmake/drop_match.cmake` prints it for a drop
    that holds the studio.

## Project Structure

```text
specs/5234-mg-5234-studio-profile-switch/   spec, plan, research, data-model, contracts, quickstart, tasks, checklists
include/midigenesis/qt/studio_profile.h      new
src/qt/studio_profile.cpp                    new
src/gui/studio_start.h, studio_start.cpp     new; src/gui/main.cpp becomes the call
src/gui, src/qt                              the callers of the person's folders
src/workspace/consent_store.cpp, name_list.cpp
cmake/drop_match.cmake, docs/guides/build.md the rule for starts outside the repository
tests/qt/test_studio_profile.cpp             the unit: arguments, refusals, folders, key store
tests/gui/test_studio_own_profile.cpp        the proof with a stand-in person
tests/gui/studio_own_profile.cmake           registration of the tests of this feature
tests/qt/studio_startup_own_profile.cmake    the real program with an own profile
tests/cmake/studio_own_profile_test.cmake    the guard
tests/qt/CMakeLists.txt, tests/qt/studio_startup_workspace.cmake, tests/gui/studio_missing_runtime_test.cpp,
tools/repo_check/checks/offline_probe.cpp, tools/repo_check/checks/check_package.cpp,
tests/repo_check/drivers/cap0270-packaged-start-smoke.cmake, tests/macos/bundle_smoke.cmake,
.github/workflows/linux-ci.yml               the starters
```

**Structure Decision**: the profile lives in `mg_qtsupport`, because both `src/qt` and `src/gui` ask for the places.

## Order that keeps the person's things safe

The red tests are the guard, the unit test and the proof, which never start the real program. The tests that start the real
program get the switch in the same change set, but none of them is run before the switch works in the built program.

## Complexity Tracking

No violations.
