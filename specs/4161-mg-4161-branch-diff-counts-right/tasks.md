# Tasks: Branch diff counts right (MG-4161)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/studio-branch.md
**Tests**: required (a test on the user's way per AC with its planted fault): the studio command family
(`studio branch diff`, `studio branch merge --dry-run`) on in-memory workspaces, as core.r6_studio_branch.
**CTest regex**: `^core\.mg4161\.` (touched-area: `^core\.r6_studio_branch$`, `^core\.workspace_(version_diff|selective_merge)`,
`^workspace\.`).

## Phase 1: Foundational

- [X] T001 Add `std::vector<std::pair<StableId, StableId>> renumbered` to VersionDiff in include/midigenesis/workspace/version_diff.h; `empty()` counts it; `summary()` adds "Renumbered: N." only when N > 0

## Phase 2: User Story 1 - renumbered equal notes (P1)

Planted fault: compare by number only (skip the pairing) -> notes_removed 1, notes_added 1 and the check fails.

- [X] T002 [US1] In diffEnvelopes (src/workspace/version_diff.cpp) pair each Removed change (note-number order) with the first unpaired Added change of equal content (track, start, duration, pitch, velocity, release velocity 0 = 64, articulation, motif, lock); move the pair to `renumbered`
- [X] T003 [US1] `counts.notes_renumbered` in cmdBranchDiff (src/cli/studio/studio_branch.cpp)

## Phase 3: User Story 2 - release velocity and settings (P1)

Planted faults: drop `release_velocity` -> the changed note is not counted; drop the setting compare -> `song` is empty.

- [X] T004 [US2] `release_velocity` in noteFields (0 = 64), after pitch, in src/workspace/version_diff.cpp
- [X] T005 [US2] `setting:pad_bass_guard` and `setting:pad_bass_one_note_riff` in VersionDiff::song (after ppq) when the stored values differ

## Phase 4: User Story 3 - merge takes or names (P2)

Planted fault: drop the outside-scope naming -> left_out lacks chord:/section: and the check fails.

- [X] T006 [US3] In mergeEnvelopes (src/workspace/selective_merge.cpp): when `!scope.chords` / `!scope.sections`, name each chord/section the other version changed and the current one did not as `chord:<tick>` / `section:<bar>` (`outside_scope`); route the two settings through `takeWhole("setting:<name>", ...)`

## Phase 5: Tests and polish

- [X] T007 tests/cli/studio/branch/mg4161_branch_diff_check.cpp: fixture main (guard on, one chord, two sections, notes) and branch idea (one note renumbered with equal content, one release velocity 0 -> 90, guard removed, chord root changed, section energy changed, one note renumbered and repitched); `studio branch diff --from main --to idea` counts (added 1, removed 1, renumbered 1, modified 1, chords 1, sections 1, song has setting:pad_bass_guard); a copy with release 0 -> 64 gives no change; `studio branch merge --from idea --branch main --dry-run` takes 5 note items (= 1+1+1+2x1), `setting:pad_bass_guard`, and names chord and section as outside_scope; identical versions empty
- [X] T008 Register `core.mg4161.branch_diff` in tests/core/CMakeLists.txt (mg_studio_cli, mg_core)
- [ ] T009 Build after the gate (token, -j 5, own targets); run the regexes above; plant each fault once and record it caught

## Dependencies

T001 -> T002/T003; T004, T005 independent; T006 independent; T007 needs all; T008 with T007; T009 last.

## Implementation strategy

MVP = US1; then US2, US3; one build with MG-4160's targets.

## Phase 6: Convergence

- [X] T010 Amend spec.md FR-003, FR-004, FR-005 and SC-002 to the merged behaviour (settings by the merge's rule; the whole-song merge takes chords and sections, a bar-range merge names those outside it) and note MG-4159 as the owner of the merge side, per SC-002 (contradicts) and FR-003 (partial)
- [X] T011 Name the possible overlap with MG-3955 (pending, same file version_diff.cpp, same field name and 0 = 64 rule) in the report to the lead, per FR-002 (partial)
- [ ] T012 Run `^core\.mg4161\.|^core\.r6_studio_branch$|^core\.workspace_(version_diff|selective_merge)|^workspace\.` from a77's q-try drop, then plant the faults of converge.md once each and record them caught, per SC-001..SC-003 (partial: written, not yet built or run)
