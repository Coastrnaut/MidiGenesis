# Implementation Plan: MG-4798 album check counts an order only when one was chosen

**Branch**: `feat/mg-4780-4798-group` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

`album::checkArc` gains an options argument (default: today). The two check commands pass "count the order only when
chosen"; then, for an album without `order_profile` and with the default arc template, every order-dependent rule that
could run gets the new outcome `not_chosen` and is not counted. Export bundles call `checkArc` without the option.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (composer/album) | **Storage**: album JSON unchanged
**Testing**: tests/core_standalone/album_check.cpp (core rules, test core.album), tests/cli/studio/album_export/album_export_contracts.cmake
(`studio album check` on a synthetic album, test cli.album_export_contracts) | **Target Platform**: all | **Project Type**: core + CLI
**Constraints**: export bundles, `album arc` and stored albums byte-identical | **Scale/Scope**: one core function, two callers

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: C++/CMake only, MSVC/Ninja presets, no new language |
| II Local-first, offline, deterministic core | Pass: no network, no provider; change in mg_core composer, Qt-free |
| III Modular engines | Pass: no new engine or integration |
| IV Verified MIDI correctness | Pass: no MIDI writer change; MGL 1 and CHART 1-3 songs untouched |
| V Proportionate, honest verification | Pass: a test and a plant per acceptance point; tasks ticked only from logs |
| VI Honest quality | Pass: no quality claim |
| VII Provenance, privacy, licence | Pass: synthetic data in temporary folders only |

## Change 2026-12-31

The options argument and `orderChosen` below are replaced: `orderProfileInForce(a)` names the profile, `checkArcForPerson`
(both check commands) runs `checkArc` under it and marks classic order rules `not_counted`, `sequenceAlbum` scores by it, and
`ArcReport::orderNote` carries the two sentences. Read `not_chosen` as `not_counted`.

## Design

1. include/midigenesis/composer/album.h: `enum class Outcome { Pass, Fail, NotApplicable, NotChosen }` (name
   `not_chosen`); `struct ArcCheckOptions { bool countOrderOnlyWhenChosen = false; };`; `bool orderChosen(const Album&)`
   (order_profile set, or arcTemplate != kArcTemplateClassic); `checkArc(a, readings, ArcCheckOptions = {})`.
2. src/composer/album.cpp checkArc: when the option is set and `!orderChosen(a)`, an order-dependent rule that is
   applicable gets `NotChosen` (failures and detail kept); the counting loop counts only `Fail`.
3. src/cli_ws/ws_cli.cpp:2224 and src/cli/studio/studio_album_export.cpp:1140 (the two `album check` commands) pass
   `{true}`; studio_album_export.cpp:1183 (export) and album.cpp:1206 unchanged.
4. FR-005 (text): printArc already prints each rule's outcome name, so `not_chosen` shows per line
   (FR-005).

## Plants

- P4798-1 `count-always.patch`: ignore the option -> the core case and the studio case red.

## Project Structure

include/midigenesis/composer/album.h, src/composer/album.cpp, src/cli_ws/ws_cli.cpp, src/cli/studio/studio_album_export.cpp,
tests/core_standalone/album_check.cpp, tests/cli/studio/album_export/album_export_contracts.cmake.

## Complexity Tracking

None.
