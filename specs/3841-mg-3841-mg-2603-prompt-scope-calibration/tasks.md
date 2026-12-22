# Tasks: Prompt word scope, weight profiles shown, generated alias page and calibration (MG-3841)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/aliases-cli.md, quickstart.md
**Tests**: requested by the spec (FR-005, FR-006).

## Phase 1: Setup

- [ ] T001 Add `std::string_view promptWordScope()` with its comment in include/midigenesis/generators/preset_alias.h

## Phase 2: Foundational

- [ ] T002 Implement promptWordScope() (one fixed text: English genre, style and form names; mostly Western popular, dance, jazz and art-music traditions as covered by the catalogue; other traditions, languages or spellings select no preset and the fallback is announced; never translated or guessed; coverage, not a judgement of any music) in src/generators/preset_alias.cpp

## Phase 3: User Story 1 - scope shown (P1)

- [ ] T003 [US1] Add `aliases --scope` to cmdAliases with exclusive-option handling (two options or a positional: usage, exit 2) and the usage line in src/cli/main.cpp
- [ ] T004 [P] [US1] Add tests cli.aliases_scope and cli.aliases_options_exclusive in tests/cli/CMakeLists.txt

## Phase 4: User Story 2 - weight profiles shown (P1)

- [ ] T005 [US2] Add `aliases --profiles` (`<preset>\t<basis>\t<metric>=<w.www>,...`, largest weight first then metric id, three decimals, last line `<n> profiles`) in src/cli/main.cpp
- [ ] T006 [P] [US2] Add tests cli.aliases_profiles (boom_bap derived:lofi_hiphop, folk_waltz neutral, `59 profiles`) in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - generated page and stale check (P1)

- [ ] T007 [US3] Add `aliases --page` (begin marker, scope paragraph, alias table, `Total: <n> aliases.`, profile table, `Profiles: <a> authored, <d> derived, <n> neutral.`, end marker) in src/cli/main.cpp
- [ ] T008 [US3] Add `aliases --check-page FILE` (CR stripped per line; exit 0 `alias page current: FILE`; exit 6 `[aliases.page_stale] line <k>: page "<old>", generated "<new>"` with `(no line)` for a missing line; exit 6 `[aliases.page_markers]`; exit 3 unreadable) in src/cli/main.cpp
- [ ] T009 [US3] Replace the hand-written Alias table subsection with the generated block in docs/guides/engines.md
- [ ] T010 [P] [US3] Add planted pages tests/cli/fixtures/aliases_page/stale_row.md and no_markers.md
- [ ] T011 [US3] Add tests cli.aliases_page, cli.aliases_page_current, cli.aliases_page_stale_planted, cli.aliases_page_markers_planted in tests/cli/CMakeLists.txt

## Phase 6: User Story 4 - calibration examples (P2)

- [ ] T012 [US4] Write tests/core_standalone/profile_calibration_examples_check.cpp: fixed metric values; neutral folk_waltz expected from common weights (sum 15) and derived boom_bap expected from lofi_hiphop emphases (sum 20), both as hand-worked fractions; boom_bap equals lofi_hiphop; planted one-weight change no longer matches; every preset profile's unrounded weights sum to 1 within 0.001 (SC-002)
- [ ] T013 [US4] Register program and test core.profile_calibration_examples in tests/core/CMakeLists.txt

## Phase 7: Polish

- [ ] T014 Correct the out-of-date tempo-word sentence (tempo words are read by `generate --prompt` since MG-2603 part 1) in docs/guides/engines.md
- [ ] T015 Regenerate the interface index if the CLI interface list changes; add core-step dropped rows for new cli.* tests in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops them
- [ ] T016 Build midigenesis and mg_core_tests; run `ctest -R "^(cli\.aliases|core\.profile_calibration_examples|governance\.(interface_index|r6_test_honesty))"`; record results in research.md

## Dependencies

T001-T002 first; US1-US4 independent after that (US3 uses the scope text); T014-T016 last.

## Parallel examples

T004, T006 and T010 touch disjoint files and can be written together.

## Implementation strategy

MVP is US1 + US3 (statement and the stale check); US2 and US4 follow in the same slot.
