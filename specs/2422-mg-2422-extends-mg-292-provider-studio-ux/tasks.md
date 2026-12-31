# Tasks: The whole offline journey by keyboard and screen reader (MG-2422)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/offline-journey.md

**Test regex (targeted run)**: `^(backlog\.r8_149\.ac01|backlog\.r8_149\.ac01_planted|core\.(composer_access|shell_settings|shell_levels|shell_review_hub)|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2422-mg-2422-extends-mg-292-provider-studio-ux/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-2422/RESUME.md)

## Phase 2: Foundational

- [X] T002 Declare `JourneyStep`, `JourneyVerdict`, `offlineJourney()`, `checkJourney(steps, const IaCatalogue&, const std::vector<StartItem>&, int maxActions = 16)` and `isKeyboardPath(std::string_view)` with contract comments in include/midigenesis/shell/offline_journey.h (mg_core, no Qt); `id` values "start_compose_offline | open_provider_studio | provider_offline_status | new_song | generate_offline | play | save | export_midi"; `surface` "start_screen | provider_studio | main_window"
- [X] T003 Implement `isKeyboardPath` in src/shell/offline_journey.cpp per research R2: split on ", "; reject when any part contains click, drag, hover or mouse (ASCII case-insensitive) or the text starts with "none"; accept key chords and typed-field words; make sure the file is part of mg_core (src/shell sources as listed in src/CMakeLists.txt)

## Phase 3: User Story 1 - the offline journey passes (P1)

**Independent test**: `backlog.r8_149.ac01`

- [X] T004 [US1] Implement `offlineJourney()` in src/shell/offline_journey.cpp with the 8 steps: `start:compose_offline` (control `startComposeOffline`, Alt+O from `startItems()`), `tab:dockProviders/providerStudio` (control `providerStudio`), `provider_offline_status` reading control `studioMode`/`studioStatus` with spoken names "Provider mode"/"Provider status" (src/gui/provider_studio.cpp:131-134) and announcement from `connectionStateText(OfferMode::Offline, "", false, "")` plus "nothing is contacted", `action:actionNewSong` + extra "Enter" (wizard finish, announcement "Song generated offline"), `action:actionPlay`, `action:actionSave` (announcement "Saved"), `action:actionExportProductionMidi` + extra "file name, Enter" (announcement "MIDI exported"); announcements carry no song content, paths or provider text
- [X] T005 [US1] Implement `checkJourney` in src/shell/offline_journey.cpp: resolve each path (catalogue `find` or start item id; else `journey.unknown_path`), `isKeyboardPath` on the resolved keys (`journey.no_keyboard_path`), non-empty spoken name (`journey.unnamed`) and announcement (`journey.silent`), Alt access keys against the `menu:*` items whose keys are one `Alt+<letter>` (`journey.key_clash`), action count per research R5 (`journey.too_long` above maxActions); first failure in step order
- [X] T006 [US1] In resources/ux/ia-catalogue.json set `tab:dockProviders/providerStudio` keys to "Ctrl+K, Provider studio, Enter" (the palette route, src/gui/palette_routes.cpp:221); keep `dock:dockProviders` unchanged; regenerate the generated catalogue views under tests/resources/generated/engineering/rounds/round4/ (ia-catalogue.md, panel-reference.md) if a check compares them
- [X] T007 [US1] Case `journey` in tests/core_standalone/offline_journey_check.cpp: on `embeddedIaCatalogue()` and `startItems()` the verdict is ok, 8 steps, actions <= 16, the offline words contain no "%"; no step's path is `start:compose_ai` or a provider action (`studioCheck`, `studioSwitchAccount`, `studioLoadKeyFile`) and no step's surface asks for consent (FR-007); with the start screen switched off (`shouldShowStartScreen` false) the journey without its first step passes with 7 steps (FR-009); prints "offline_journey_check: OK"

## Phase 4: User Story 2 - broken journeys fail (P1)

**Independent test**: `backlog.r8_149.ac01_planted`

- [X] T008 [US2] Add tests/resources/offline_journey/mg292-catalogue-entry.json: the MG-292-era `tab:dockProviders/providerStudio` entry with keys "Header connection status, then Provider studio" and the `dock:dockProviders` keys "Click the connection status in the header"
- [X] T009 [US2] Case `planted` in tests/core_standalone/offline_journey_check.cpp: the catalogue with the planted entry gives `journey.no_keyboard_path` at `open_provider_studio`; a step with keys "Click the header" gives `journey.no_keyboard_path`; an empty spoken name `journey.unnamed`; an empty announcement `journey.silent`; a step access key Alt+F `journey.key_clash`; maxActions 10 `journey.too_long`; an unknown catalogue id `journey.unknown_path`

## Phase 5: Polish

- [X] T010 Register in tests/privacy_provider.cmake: `mg_test_program(mg_core_tests offline_journey_check core_standalone/offline_journey_check.cpp)`, `backlog.r8_149.ac01` (arg `journey`) and `backlog.r8_149.ac01_planted` (arg `planted` and the planted file path), PASS_REGULAR_EXPRESSION "offline_journey_check: OK", TIMEOUT 300; add rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; honesty entry in tests/r6/end_user_paths/honesty-reasons.json for the new driver program
- [X] T011 Document the journey table and its codes in docs/guides/privacy-security.md (offline section) or the accessibility guide under docs/guides if one names keyboard paths
- [X] T012 Build the needed targets, run the test regex above, fill plan Results in specs/2422-mg-2422-extends-mg-292-provider-studio-ux/plan.md (2026-12-24, slot-2b at e184ec5595: steps 1 and 2 pass; step 3's two governance checks fail for causes outside this feature, named in plan.md Results; logs group-logs/g3/test-green-1.log and test-gov-2.log)

## Dependencies

T002 -> T003 -> T004 -> T005; T006 before T007; T008 before T009; T010..T012 after both stories. Parallel: T006 and
T008 touch different files [can overlap]; T007 and T009 are cases in one file (sequential).

## Strategy

MVP is US1 + US2 together (AC-1 needs both the pass and the failure on revert). Proposed split (new id, studio window
slot): `backlog.r8_149.ac01_window`, an offscreen QTest in tests/gui that walks the live window along `offlineJourney()`
by keyboard only, reads accessible names and announced texts, and counts zero transport attempts and consent prompts;
it wires any window path the walk finds missing. Not planned here.

## Phase 6: Convergence

- [x] T013 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: test_offline_journey_window no. 2010 Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f. The test allows exactly one look at 127.0.0.1:1234, as FR-007 now says; the "0 outbound connections" of this line is the older text) Add an offscreen window test that walks the 8 offlineJourney() steps in a real MainWindow by their keyboard paths (start screen Alt+O, Ctrl+K Provider studio Enter, ... Export MIDI), asserts each step's spoken name and announcement on the live widgets, and asserts 0 outbound connections and 0 consent prompts, per FR-003, FR-006, FR-007 (partial)

## Gate 4c review (2026-12-25)

- T013 open: the offscreen live-window walk of the 8 steps is not written (the window-walk split).
