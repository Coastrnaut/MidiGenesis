# Tasks: A/B player passage audition within the render memory limit (MG-1287)

**Input**: spec.md, plan.md, data-model.md, contracts/passage-audition.md, quickstart.md
**Tests**: requested by the acceptance (test `backlog.cap_0001.ac01_audition_section_local_render_within`).

## Phase 1: Setup

- [ ] T001 Register the test program `ab_passage_audition_check` (mg_core_tests, links mg_core) and the CTest name `backlog.cap_0001.ac01_audition_section_local_render_within` with PASS_REGULAR_EXPRESSION "ab_passage_audition_check: OK" in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare `PassageAudition` (fields per data-model.md: side, fromBar, toBar, startSeconds, endSeconds, firstFrame, frames, passageBytes, limitBytes, memoryKnown, peakMemoryBytes, steadyMemoryBytes, keptBytes, reused, audio, text) and `auditionPassage` (contract signature) in include/midigenesis/export/ab_audition.h

## Phase 3: User Story 1 - Audition only the selected passage (P1)

**Goal**: bars of one side rendered locally within the limit; report with peak and steady memory.
**Independent test**: quickstart.md.

- [ ] T003 [US1] Write tests/core_standalone/ab_passage_audition_check.cpp: bars 3-4 of B equal the whole render's frames; report fields present and the sentence names peak and steady memory; repeat reused from a RenderCache; a limit below the passage refused with `ab.audition.budget` and no audio; bad bars (`fromBar < 1`, `toBar < fromBar`, start at/after the end) refused with `ab.audition.bars`; the planted skipped step (a default report) fails the acceptance predicate
- [ ] T004 [US1] Implement `auditionPassage` in src/export/ab_audition.cpp: bar range to frames through the side's time map (start tick barToTick(from-1), end tick barToTick(to), clamp to renderFrames), "passageBytes <= limitBytes" checked before rendering, audio::renderRegion, optional RenderCache with scope `audition:A|B`, mg::platform::processMemory for peak (peakPrivateBytes) and steady (privateBytes) memory, `memoryKnown = false` when both are 0, plain sentence per the contract
- [ ] T005 [US1] Build (agent preset) and run `ctest -R "backlog\.cap_0001\."` plus `core.ab_audition` (the MG-500 check of the same file)

## Phase 4: Polish

- [ ] T006 Note the capability in the ab_audition.h header comment (MG-1287 contract path) and keep the core Qt-free (no new link)

## Dependencies

T001, T002 -> T003, T004 -> T005 -> T006. MVP = US1 (the whole item).

## Parallel opportunities

T003 and T004 touch different files and may be written side by side after T002.
