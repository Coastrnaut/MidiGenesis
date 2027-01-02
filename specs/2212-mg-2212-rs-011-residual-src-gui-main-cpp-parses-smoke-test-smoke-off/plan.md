# Implementation Plan: The studio starts with a profile of its own

**Branch**: `feat/specs-done-0101` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built. The work was done under MG-5234 and is on main (89f1c1d619). This plan names the code and the tests. One
proof is still to be run: two planted faults.

## Technical Context

**Language/Version**: C++20, Qt 6; CMake script tests

**Where it is**:

| Part | Place |
|---|---|
| The switch, read before anything asks for a setting or a key | `useOwnProfile` in `src/gui/studio_start.cpp` |
| The places of a profile | `include/midigenesis/qt/studio_profile.h`, `src/qt/studio_profile.cpp` |
| Keys in memory | `makePlatformCredentialStore` in `src/qt/credentials.cpp` |
| The comparison with a stand-in person | `leavesThePersonAlone`, `settingsWithoutANameAreTheProfiles`, `refusals` in `tests/gui/test_studio_own_profile.cpp` |
| The real program, started twice | `tests/qt/studio_startup_own_profile.cmake` |
| No other source file opens a person's place | `tests/cmake/studio_own_profile_test.cmake` |

**Testing**: `test_studio_own_profile`, `studio.startup_own_profile`, `build.studio_own_profile`.

**Constraints**: offline; the tests use a stand-in person and an invented key, never the real settings or key store.

## Constitution Check

No product, test or build file changes, so no principle is touched. Specs have one home: this folder links to the spec and the
contract of MG-5234 and copies nothing from them. Passes before and after design.

## Project Structure

Only this folder: spec, plan, research, quickstart, tasks and checklists. Data model and contract of the switch are MG-5234's
(`specs/5234-mg-5234-studio-profile-switch/contracts/profile-switch.md`).

## Complexity Tracking

None.
