# Tasks: MG-1557 A seed that changes only the rhythm is reported

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [quickstart.md](quickstart.md)
**State**: spec ahead; every box stays open until built and run in a shared round. Tests first.
**Test**: backlog.cap_0181.ac01_engine_seed_sensitivity_reported (existing registration, tests/generators/CMakeLists.txt:304-305; regex `^backlog\.cap_0181\.ac01_engine_seed_sensitivity_reported$`).

## Phase 1: User Story 1 - A musician sees when a seed will not change the melody (P1)

### Tests (first)

- [X] T001 [US1] In tests/core_standalone/seed_note_check.cpp add check 5: a planted lead engine `toy_rhythm_only` (roles {Lead}) whose four notes keep pitches 62, 64, 66, 68 and shift their starts by `rng.range(0, 3)` ticks per note (RandomStream::range, include/midigenesis/core/random.h:23); first assert that seeds 1 and 2 give different notes for it, so an unlucky equal draw cannot pass silently; its seed note must start with "seed leaves the pitches unchanged (measured"; add a test-local copy of today's rule (whole-note fingerprint only) and assert it gives the empty note for the same engine (the planted copy that the old code would pass); update the header comment's check list
- [X] T002 [US1] In the same file's built-in loop: print each pitched engine whose note now starts with "seed leaves the pitches unchanged" (SC-002) and accept that prefix in the branch that today requires `note.empty()`, only when the pitch measurement says equal

### Implementation

- [X] T003 [US1] In include/midigenesis/generators/math.h (beside line 151) declare `std::optional<bool> measurePitchSensitivity(const GeneratorRegistry&, const std::string& id, const StrategyInput&)` with a comment (pitches in (start, pitch) order; timing, length, velocity ignored)
- [X] T004 [US1] In src/generators/catalog.cpp implement it beside `measureSeedSensitivity` (lines 1002-1007) and, in `seedIndependenceNote` (1014-1021), return "seed leaves the pitches unchanged (measured: seeds 1 and 2 give the same pitch sequence on the catalogue fixture)" + `limited` when the notes differ and the pitches do not; every other text unchanged

## Phase 2: Polish

- [X] T005 After the shared build: run the test; on the command line run the engine description for one engine T002 lists (if any) and check its `seed_note=` line (FR-004); if none is listed, record that the user's way shows the unchanged notes and the new text is proven at the function (2026-12-24, slot-6 at c93af93fd8: backlog.cap_0181.ac01 passed, C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log; it lists 5 rhythm-only engines; `midigenesis catalog rg_metric_displacement` prints `seed_note=seed leaves the pitches unchanged (measured: ...)`, group-logs/g5/mg1557-t005.log)
- [X] T006 Converge: table of FR-001..FR-004, SC-001, SC-002 and the AC to code line and assertion, by hand (2026-12-24: converge.md in this folder, first look at 92af56082b; it lists three gaps for the counting converge)

## Phase 3: Outside converge (2026-12-25)

- [x] T007 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: test_mcp_generators no. 1343 Passed, slot describeSeedNote) FR-004 on the MCP route: `generator.describe` for rg_metric_displacement returns the rhythm-only text as `seed_note` (tests/unit/test_mcp_generators.cpp, describeSeedNote) (written 2026-12-25; not built)
- [X] T008 Edge cases: an engine whose seed changes only the loudness, or only the length, gets the same text (tests/core_standalone/seed_note_check.cpp, check 6). "Several pitched tracks" can't occur: an engine run returns one note list (written 2026-12-25; 2026-12-30: backlog.cap_0181.ac01_engine_seed_sensitivity_reported Passed at 1f8ed4413d, C:/GIT/MidiGenesis-tmp/closeout/g22-a-core-green-1f8ed4413d.log)

## Dependencies

T001-T002 before T003-T004 (the test fails until they land); T005-T006 after the shared build. One story; no parallel work.
