# Tasks: kick/bass lock as an edit that never drops notes (MG-3762)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/kick-lock-cli.md, quickstart.md
**Tests**: requested (AC-1..AC-3, SC-001..SC-004).

## Phase 1: Foundational (core function)

- [x] T001 Declare `KickLockOptions` (window ticks 1..one beat; kickPitches non-empty, each 0..127, default {35, 36}), `KickLockMove`, `KickLockReport` and `lockBassToKick(Track& bass, const Track& drums, int ppq, const KickLockOptions&)` returning `Result<KickLockReport>` in include/midigenesis/generators/rhythm_guide.h
- [x] T002 Implement `lockBassToKick` in src/generators/textures/rhythm_guide.cpp: kick onsets from the drum track; nearest candidate per kick (ties earlier), one bass note per kick (nearer kick wins, ties earlier kick); notes already on a kick never move; order kept (strictly between neighbour onsets); end kept (min 1 tick) else length kept; refusals for no kick notes and window out of range

## Phase 2: User Story 1 + 2 - lock on an existing song, never break the line (P1)

**Independent test**: core.kick_lock_mg3762 on planted tracks.

- [x] T003 [US1] [US2] Write tests/core_standalone/kick_lock_check.cpp (core.kick_lock_mg3762): planted groove AC-1 (20 ticks after beat 1 moves to beat 1; onset on beat 3 stays), AC-2 (count, pitches, velocities unchanged), AC-3 (200-tick-off note and drum track unchanged), two candidates for one kick (nearer moves), order guard, end-kept length rule, no-kick refusal, window range refusal, determinism; register it in tests/core/CMakeLists.txt (where the core_standalone checks are registered)
- [x] T004 [US1] Add `cmdKickLock` to src/cli/main.cpp per contracts/kick-lock-cli.md: inputs .mid/.mgproj via the song opener, `.mgchart` with `--dialect` via readChart/expandChart/writeSmf; track by name (chart: lane code or lane name); text and `--json` report; outputs by extension (.mid, .mgproj, .mgchart through importMidi); refusals write nothing; command table and usage line
- [x] T005 [US1] Write tests/cli/kick_lock.cmake (cli.kick_lock_mg3762): planted MGL compiled with the CLI to a MIDI file, lock with window 30, check report text and JSON, rerun byte-identical, `.mgproj` output, `--kick-pitches 38` on a planted pitch-38 kick, refusals (missing track, output = input, no kicks, bad window, unknown extension) with nothing written; register in tests/cli/CMakeLists.txt

## Phase 3: User Story 3 - charts (P2)

- [x] T006 [US3] Extend tests/cli/kick_lock.cmake with a planted funk chart (KICK and BASS lanes) locked to `.mgchart`; the output reads back with the same BASS note count

## Phase 4: Polish

- [x] T007 [P] Document `kick-lock` in docs/cli/README.md
- [x] T008 Build `midigenesis` and the core check, run `ctest -R "kick_lock_mg3762|^cli\."` and the product preset (CMake files changed)

## Dependencies

T001 -> T002 -> T003; T002 -> T004 -> T005 -> T006; T007 any time; T008 last.
MVP: Phase 1 + 2.
