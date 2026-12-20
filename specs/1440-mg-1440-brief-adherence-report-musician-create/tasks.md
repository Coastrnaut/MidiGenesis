# Tasks: style profile from own MIDI folder (MG-1440)

## Phase 1: Setup

- [X] T001 Confirm touched files stay outside other slots (new analysis/style_profile files, a new CLI file, src/cli/main.cpp dispatch/help/generate option, src/CMakeLists.txt, docs/cli/README.md, tests)

## Phase 2: Foundational

- [X] T002 Declare StyleSource, StyleProfile, deriveStyleProfile, styleProfileJson and styleProfileDefaults in include/midigenesis/analysis/style_profile.h (schema midigenesis.style_profile/1; "tempo (whole BPM, median of first tempos; even count: lower middle)"; "programs (up to 8 GM programs 0..127, most notes first, ties lower first; channel 10 excluded)"; "key absent when no file has pitched notes")

## Phase 3: User Story 1 - derive and use a style profile (P1)

**Independent test**: `cli.style_profile.from_own_midi`

- [X] T003 [US1] Implement the statistics, the JSON (declaration text, sources with file names only, defaults, method text "no model is trained and no weights are stored") and the reader in src/analysis/style_profile.cpp
- [X] T004 [US1] Add `midigenesis style-profile --from DIR --declare-own-files --out PROFILE.json` in src/cli/style_profile_cli.cpp (declaration checked before reading; .mid/.midi, not recursive, name order, 1..500; exits 2/3/4/5; writes only after every file is read); dispatch and help in src/cli/main.cpp; source list in src/CMakeLists.txt
- [X] T005 [US1] Add `--style-profile FILE` to `generate` in src/cli/main.cpp (fills tempo and key when absent, prints the taken defaults, exit 5 on a bad profile)
- [X] T006 [US1] Write tests/core_standalone/style_profile_check.cpp (planted songs: statistics, ties, drums excluded, no-pitch file, JSON has only the listed fields; writes three .mid files into WORK/own) and tests/cli/style_profile.cmake; register `cli.style_profile.from_own_midi` in tests/adherence.cmake

## Phase 4: Polish

- [X] T007 Document `style-profile` and `generate --style-profile` in docs/cli/README.md
- [X] T008 Run the new test and the touched CLI tests

## Dependencies

T002 → T003 → T004/T005 → T006 → T008; T007 after T005.
