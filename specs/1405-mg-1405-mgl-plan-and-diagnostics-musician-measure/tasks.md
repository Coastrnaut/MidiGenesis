# Tasks: Tempo words set a tempo in a documented range (MG-1405, AC-4)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tempo-words.md
**Tests**: requested by the ledger (core.brief.tempo_words with a planted fault).

## Phase 1: Setup

- [X] T001 Record the MG-2603 tempo of slow/fast/upbeat for every preset (the earlier route) in specs/1405-mg-1405-mgl-plan-and-diagnostics-musician-measure/evidence/before-after.md

## Phase 2: Foundational

- [X] T002 Add `enum class TempoWordRoute { PresetBand, Ranges }`, the `route` parameter of applyTempoWords and the TempoResolution fields `rangeLow`, `rangeHigh` ("0 when the word has no range") in include/midigenesis/ai/ai.h

## Phase 3: User Story 1 - words give a tempo in a known range (P1)

**Independent test**: core.brief.tempo_words; cli.prompt_fields.*

- [X] T003 [US1] Ranges route in src/ai/ai.cpp: slow "60-80", fast "130-160", upbeat "110-130" (its own kind only on this route), value = clamp of the preset low/high/default; moderate keeps the preset default
- [X] T004 [US1] tempoAnnouncement in src/ai/ai.cpp prints `tempo word "<w>": the <lo>-<hi> BPM range, preset <id> <min>-<max> BPM` when a range is set
- [X] T005 [US1] The three `generate --prompt` callers in src/cli/main.cpp pass TempoWordRoute::Ranges
- [X] T006 [US1] Update the regexes of cli.prompt_fields.tempo_slow, tempo_fast and all_fields in tests/cli/CMakeLists.txt (old and new value in evidence)

## Phase 4: User Story 2 - stored work replays unchanged (P1)

- [X] T007 [US2] ArmRequest::tempoWords in include/midigenesis/evolution/lab_commands.h ("missing = PresetBand, \"ranges\" = Ranges, anything else is the usage error lab.usage.tempo_words"); generateLikeCli route parameter defaulting to PresetBand; runArm passes it, in src/evolution/lab_commands.cpp

## Phase 5: Tests

- [X] T008 tests/core_standalone/brief_tempo_words_mg1405_check.cpp registered as core.brief.tempo_words in tests/core/CMakeLists.txt: every preset x slow/fast/upbeat in range on Ranges; note names word and range; PresetBand equals the MG-2603 values; lab arm route checks (superseded by T011); planted fault: PresetBand on a new brief leaves the range for at least one preset

## Phase 6: Polish

- [X] T009 Build mg_core_tests and midigenesis; run `^(core\.brief\.|cli\.prompt_fields\.|cli\.prompt_tempo|cli\.mg2969)`; write results into evidence/before-after.md

## Phase 7: Lead correction 2026-12-22 (US2: a missing tempo_words is the MG-2603 reading)

- [X] T010 [US2] In include/midigenesis/evolution/lab_commands.h and src/evolution/lab_commands.cpp: ArmRequest::tempoWords defaults to "ranges" for a newly created request; runArm maps missing to TempoWordRoute::PresetBand, "ranges" to Ranges and refuses any other value with lab.usage.tempo_words; generateLikeCli takes the route without a default; the P-text/P-hint manifest writes `tempo_words` only when the request has it; add `Result<ArmRequest> armRequestFromManifest(const Json&)` (arm, prompt, prompt_id, seed, tempo_hint, genre_hint, critique_budget, tempo_words; missing stays missing; error lab.request without arm, prompt or seed)
- [X] T011 [US2] Rewrite the lab-arm block of tests/core_standalone/brief_tempo_words_mg1405_check.cpp: a stored P-text manifest without tempo_words re-run through armRequestFromManifest gives the pinned recorded MIDI sha256 and a manifest equal to the stored one (no tempo_words key); a new ArmRequest carries "ranges" and equals generateLikeCli(Ranges); "earlier" and "x" are refused; planted fault: reading a missing field as ranges changes the stored request's bytes
- [X] T012 [US1] In src/cli/main.cpp `generate --prompt --project` stores project metadata tempoWords "ranges" (shared file, small change)
- [X] T013 [US2] In tests/cli/studio/lab/r6_studio_lab_commands.cmake the P-text and P-hint parity block also checks manifest tempo_words "ranges" (both sides carry the stamp)
- [X] T014 Build mg_core_tests, midigenesis and the studio host through the build token; run `^(core\.brief\.tempo_words|cli\.prompt_fields\.|cli\.r6_studio_lab_commands|cli\.mg2969|governance\.(interface_index|r6_test_honesty))$`-style targeted tests; record results in specs/1405-mg-1405-mgl-plan-and-diagnostics-musician-measure/evidence/run.md

Correction order: T010 first; T011-T013 after T010 (T012, T013 [P] with T011); T014 last.

## Dependencies

T001, T002 first; T003-T005 after T002; T006 after T004; T007 after T002; T008 after T003-T007; T009 last.

## Implementation strategy

MVP is US1; US2 keeps stored work unchanged and lands in the same commit series.

## Phase 8: Convergence

- [X] T015 Check in tests/cli/prompt/mg2969_prompt_conflicts.cmake that `generate --prompt --project` stores project metadata tempoWords "ranges" per FR-008 (partial: implemented in src/cli/main.cpp, no test reads it)
