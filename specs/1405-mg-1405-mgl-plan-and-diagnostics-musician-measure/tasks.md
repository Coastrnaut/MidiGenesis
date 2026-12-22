# Tasks: Tempo words set a tempo in a documented range (MG-1405, AC-4)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tempo-words.md
**Tests**: requested by the ledger (core.brief.tempo_words with a planted fault).

## Phase 1: Setup

- [ ] T001 Record the MG-2603 tempo of slow/fast/upbeat for every preset (the earlier route) in specs/1405-mg-1405-mgl-plan-and-diagnostics-musician-measure/evidence/before-after.md

## Phase 2: Foundational

- [ ] T002 Add `enum class TempoWordRoute { PresetBand, Ranges }`, the `route` parameter of applyTempoWords and the TempoResolution fields `rangeLow`, `rangeHigh` ("0 when the word has no range") in include/midigenesis/ai/ai.h

## Phase 3: User Story 1 - words give a tempo in a known range (P1)

**Independent test**: core.brief.tempo_words; cli.prompt_fields.*

- [ ] T003 [US1] Ranges route in src/ai/ai.cpp: slow "60-80", fast "130-160", upbeat "110-130" (its own kind only on this route), value = clamp of the preset low/high/default; moderate keeps the preset default
- [ ] T004 [US1] tempoAnnouncement in src/ai/ai.cpp prints `tempo word "<w>": the <lo>-<hi> BPM range, preset <id> <min>-<max> BPM` when a range is set
- [ ] T005 [US1] The three `generate --prompt` callers in src/cli/main.cpp pass TempoWordRoute::Ranges
- [ ] T006 [US1] Update the regexes of cli.prompt_fields.tempo_slow, tempo_fast and all_fields in tests/cli/CMakeLists.txt (old and new value in evidence)

## Phase 4: User Story 2 - stored work replays unchanged (P1)

- [ ] T007 [US2] ArmRequest::tempoWords in include/midigenesis/evolution/lab_commands.h ("missing = PresetBand, \"ranges\" = Ranges, anything else is the usage error lab.usage.tempo_words"); generateLikeCli route parameter defaulting to PresetBand; runArm passes it, in src/evolution/lab_commands.cpp

## Phase 5: Tests

- [ ] T008 tests/core_standalone/brief_tempo_words_mg1405_check.cpp registered as core.brief.tempo_words in tests/core/CMakeLists.txt: every preset x slow/fast/upbeat in range on Ranges; note names word and range; PresetBand equals the MG-2603 values; lab arm without the field takes Ranges (as generate), with "earlier" keeps PresetBand, another value is refused; planted fault: PresetBand on a new brief leaves the range for at least one preset

## Phase 6: Polish

- [ ] T009 Build mg_core_tests and midigenesis; run `^(core\.brief\.|cli\.prompt_fields\.|cli\.prompt_tempo|cli\.mg2969)`; write results into evidence/before-after.md

## Dependencies

T001, T002 first; T003-T005 after T002; T006 after T004; T007 after T002; T008 after T003-T007; T009 last.

## Implementation strategy

MVP is US1; US2 keeps stored work unchanged and lands in the same commit series.
