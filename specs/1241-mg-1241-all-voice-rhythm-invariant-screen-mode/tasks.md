# Tasks: All-voice rhythm-invariant screen mode (MG-1241)

**Input**: design documents in `specs/1241-mg-1241-all-voice-rhythm-invariant-screen-mode/`
**Tests**: requested by the spec (planted pass and fail cases per acceptance row).

## Phase 1: Setup

- [X] T001 Create the shared check program tests/core_standalone/screen_modes_check.cpp (case argument, synthetic dev song builder, CHECK macro) and its registration file tests/screen_modes_core.cmake included from tests/CMakeLists.txt before mg_finalize_test_runners()

## Phase 2: Foundational

- [X] T002 Add `ScreenMode` (`top` | `all_voice`), `screenModeName`, `screenModeFromName`, `ScreenOptions` and the optional reference song `ScreenSource::score` to include/midigenesis/analysis/originality_screen.h, plus the options overload of `originalityScreenJson` (the existing signature delegates with default options)
- [X] T003 Write `mode` into every report in src/analysis/originality_screen.cpp (top mode otherwise unchanged)

## Phase 3: User Story 1 - melody in a middle voice (P1)

**Independent test**: `core.screen_all_voice`
- [X] T004 [US1] In src/analysis/originality_screen.cpp compute, in all_voice mode, the MG-743 `interval` and `contour` sets (voices all, default n) of the candidate and of each reference (its song, else a song built from its lines), one entry per source and representation: source, representation, rhythm, transposition, n, version, voices, known, reference_size, shared, containment ("shared / reference_size, 6 decimals; absent when known is false"), hit; outcome hit when top-line or any entry hits; `representation_hits`; detector `all_voice_note`
- [X] T005 [US1] Case `all_voice` part 1 in tests/core_standalone/screen_modes_check.cpp: MG-675 inner_voice planting of the dev song; candidate pad (unrelated top, planted notes middle, held bass) is clear in top mode (planted failure) and hit in all_voice

## Phase 4: User Story 2 - re-rhythmed copy named by representation (P1)

- [X] T006 [US2] Case `all_voice` part 2: MG-675 re_rhythm level 4; contour entry hit with containment 1, interval and contour listed separately with rhythm sensitive/invariant, n, version, voices all

## Phase 5: User Story 3 - unrelated stays clear, CLI (P2)

- [X] T007 [US3] Case `all_voice` part 3: unrelated dev reference has hit false in every entry for both candidates; reports byte-identical on rerun
- [X] T008 [US3] `--mode` in src/cli/studio/studio_screen.cpp (params schema, `studio.usage.mode` exit 2) and keep each reference song in `ScreenSource::score`
- [X] T009 [US3] CLI case `all_voice` in tests/cli/studio/screen/screen_modes.cmake registered as `cli.screen_all_voice` in tests/cli/CMakeLists.txt: two identical runs on tests/fixtures/screen_modes (the MG-669 song, transposed copy and unrelated line), mode all_voice, unrelated clear in every representation, `--mode nosuch` exit 2

## Phase 6: Polish

- [X] T010 (FR-007: also run governance.qt_free_core; the new code adds no include outside mg_core and no network call) Regenerate tests/fixtures/r6_screen/golden_screen.json (adds `mode: "top"`) and run core.r6_screen, cli.r6_studio_screen, mcp.r6_screen, cli.r6_studio_export_originality, core.screen_all_voice, cli.screen_all_voice

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005..T007; T008 -> T009; T010 last. US1 and US2 share T004.

## Parallel opportunities

T008 (CLI) can be written beside T005-T007 (test file) once T002 exists.

## Implementation strategy

MVP = US1 (engine mode + core check); then US2 assertions, then CLI.
