# Tasks: Seam row attribution (MG-3356)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/seam-row-attribution.md
**Tests**: requested (SC-001..SC-004 name planted checks)

## Phase 1: Setup

- [ ] T001 Create specs/3356-mg-3356-full-review-group-draft-01/RESUME.md (current step, next step) and keep it until the last commit of this id

## Phase 2: Foundational

- [ ] T002 Pass the scored Composition into boundaryRows in src/analysis/seam_table.cpp (signature change only; existing fields untouched)

## Phase 3: User Story 1 - pitch-jump tracks (P1)

**Independent test**: a two-lead plan names both tracks.

- [ ] T003 [US1] In src/analysis/seam_table.cpp compute the section spans (startBar/bars through the time map), the melody line (analysis::melodyNotes), the last note in [before.start, B) and the first in [B, after.end); add `pitch_jump_from_track`, `pitch_jump_to_track` ("string or null") and `pitch_jump_attribution` ("reproduced", "not_reproduced" or "no_jump"); the track is the first melody track (melodySource order) holding a note with that start and pitch
- [ ] T004 [US1] Add mode `attribution` to tests/cli/studio/analyze_outputs/seam_table_check.cpp: an inline two-lead plan; every row with a known jump names the planted from/to tracks and |to - from| equals pitch_jump_semitones; a row without a jump is "no_jump" with null tracks
- [ ] T005 [US1] Register backlog.mg3356.ac01_pitch_jump_tracks in tests/cli/studio/analyze_outputs/analysis_outputs.cmake

## Phase 4: User Story 2 - density track (P2)

- [ ] T006 [US2] In src/analysis/seam_table.cpp add `density_step_track` and `density_step_track_signed` from the SMF view per track (SMF track i+1 = score track i; name or role name): largest absolute change, ties to the earlier track, "null when density_step_signed is null", track null and change 0 when no track changed
- [ ] T007 [US2] Extend mode `attribution` in seam_table_check.cpp: the planted thinning track is named with a negative change and the per-track changes sum to density_step_signed; register backlog.mg3356.ac02_density_track

## Phase 5: User Story 3 - audition bars (P3)

- [ ] T008 [US3] Add `audition_from_bar` = "max(1, bar - 1)" and `audition_to_bar` = "bar" in src/analysis/seam_table.cpp; check them in mode `attribution`; register backlog.mg3356.ac03_audition_bars

## Phase 6: Polish

- [ ] T009 Planted faults in seam_table_check.cpp: `planted-swap` (from/to swapped) and `planted-guess` (a track named when not reproduced) must fail; register backlog.mg3356.planted_swap_caught and planted_guess_caught (PASS on the failure count)
- [ ] T010 Run core.r7_seam_table*, cli.r7_seam_table and the seam section-end tests unchanged (SC-003); governance.r6_seam_contract_frozen still passes (frozen files untouched)
- [ ] T011 Delete RESUME.md in the last commit of this id

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006 and T008 after T002 (same file, sequential); T009 after T004; T010 last.
Parallel: none in code (one source file); spec-only work may run beside the build.

## Implementation Strategy

MVP = US1 (25 of the 27 asks). Then US2 (CX013-0044), US3 (CX015-0185). The studio panel and mute audition are a proposed split.
