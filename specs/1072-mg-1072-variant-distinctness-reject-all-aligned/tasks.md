# Tasks: Variant distinctness, reject-all and aligned switch plan (MG-1072)

**Input**: Design documents from `specs/1072-mg-1072-variant-distinctness-reject-all-aligned/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: requested (constitution V test-first; spec FR-016 names the checks). Tests are written before the code they
cover.

**Gate on predecessors**: implementation (Phase 2 onward) starts only after the lead reports MG-1068 converged and its
branch (`origin/round8/mg-1068-1069-recipes`) is merged into this branch; T003 needs `include/midigenesis/generators/recipes.h`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge the converged MG-1068 branch into `round8/mg-1072-1103-variants`, resolve in one go, commit at once, and rebuild Release through the build token (quickstart step 1)
- [ ] T002 [P] Register the two new standalone checks beside the existing ones: `variant_distinct_check` (CTest `core.variant_distinct`, pass on `variant_distinct_check: OK`, TIMEOUT 300) in tests/composer_controls.cmake and `audition_align_check` (CTest `core.audition_align`, pass on `audition_align_check: OK`, TIMEOUT 300) in tests/candidate_comparison.cmake, both `mg_test_program(mg_core_tests ...)` linking mg_core only

## Phase 2: Foundational (blocks US1 and US2)

- [ ] T003 Declare the contract in include/midigenesis/orchestration/candidate_store.h: `TrackKeying { StableId, Order }`, `canonicalEventLines(const Composition&, const std::optional<IngestScope>&, TrackKeying)`, `kDistinctKeyPrefix = "ev1:"`, `distinctKey(...)`, `rejectCandidatesAtomically(...)` exactly as contracts/distinctness-and-reject-all.md
- [ ] T004 Declare in include/midigenesis/orchestration/variant_jobs.h: `VariantResult::distinctKey` (optional text, JSON `distinct`) and `distinctAs` (optional int, JSON `distinctAs`), `DistinctGroup`, `VariantJobView::distinctGroups()/distinctCount()/unknownKeys()`, `RejectAllSkip`, `RejectAllResult`, `VariantJobService::rejectAll(task, optional job, rationale, caller)`

## Phase 3: User Story 1 - Only materially different alternatives count (P1) MVP

**Goal**: distinctness key, duplicate mark and groups (R8F20-AC02). **Independent test**: `core.variant_distinct`.

- [ ] T005 [P] [US1] Write tests/core_standalone/variant_distinct_check.cpp first: planted metadata-only pairs (track name, note ids, provenance-free copy, event order in one tick, programs/controls) give equal keys; planted one-event changes (onset +1 tick, pitch +1, velocity +1, duration +1, tempo change) give different keys; scoped key ignores notes outside the scope's bars/tracks and keeps tempo/meter; key text matches `^ev1:[0-9a-f]{64}$`; prints `R8F20-AC02` with each case
- [ ] T006 [US1] Extend variant_distinct_check.cpp: compose the first builtin recipe with at least two roles (`mg::gen::RecipeCatalog::builtin()`, `composeRecipe`) with seeds 1..6 (`TrackKeying::Order`), group by key, cross-check the groups with an independent pairwise comparison of sorted (track order, channel, start, duration, pitch, velocity) tuples written in the test, and write `event-report.txt` in the work folder (argv or the current directory under the build tree): per seed key, group, note count, first differing canonical line against group 1's first member or "same as group N"; no audio, no rating
- [ ] T007 [US1] Extend variant_distinct_check.cpp with a dev variant job (in-memory store, native generator, 3 or more variants, one planted duplicate via a test generator returning the same events under another provenance) asserting `distinctAs` on the later index, `distinctCount()`, unchanged `sameAs`, and that an old-format result record (no `distinct` member) parses and re-serializes byte-identically
- [ ] T008 [US1] Implement `canonicalEventLines` and `distinctKey` in src/orchestration/candidates/candidate_store.cpp (lines `n|track|ch|start|dur|pitch|vel`, `t|tick|micros`, `m|bar|num/den`; sorted bytewise; `\n`-joined; scope by track name and onset bar 1-based inclusive; `sha256Hex` from midigenesis/core/hash.h)
- [ ] T009 [US1] In src/orchestration/variants/variant_jobs.cpp (not `nativeVariantGenerator`): `resultToJson`/`resultFromJson` write/read `distinct` and `distinctAs` only when set; `finish()` computes the key of the stored candidate version with the work scope and `StableId` and sets `distinctAs` to the earliest earlier stored index with the same key; a failure to compute leaves both unset
- [ ] T010 [US1] In variant_jobs.cpp: `load()` derives a missing key for the view only (never writes); implement `distinctGroups()` (members ascending, first = representative), `distinctCount()`, `unknownKeys()`
- [ ] T010a [US1] Implement `VariantJobService::difference(const VariantResult&)` in src/orchestration/variants/variant_jobs.cpp per contracts/distinctness-and-reject-all.md (counts from the record evaluation; bars from the patch against candidate and base versions; `orch.variant.not_stored` for a non-stored result), with a case in variant_distinct_check.cpp (one planted variant changing bars 5-6: fromBar 5, toBar 6, counts equal the evaluation)
- [ ] T011 [US1] Build and run `core.variant_distinct` and `core.variant_jobs` through the tokens; save the log under the build tree and record each check's elapsed time against the 60 s target (SC-006)

## Phase 4: User Story 2 - Reject all leaves the accepted song exact (P1)

**Goal**: one-transaction reject-all, no mutation, recovery (R8F20-AC04). **Independent test**: `core.variant_jobs`
reject-all cases.

- [ ] T012 [P] [US2] Write the cases first in tests/core_standalone/variant_jobs_check.cpp, each printing `R8F20-AC04`: `reject_all` (revision A with a locked track, 3 stored undecided candidates; after rejectAll head, version count and the accepted song's canonical event hash equal, every candidate has a current rejection, every candidate still loads and `reinstateCandidate` works), `reject_all_skips` (one already rejected, one approved via a patch decision: skipped with `already_rejected` / `approved`), `reject_all_job` (job-scoped: candidates of another job untouched), `reject_all_empty` (nothing written, `nothingToReject()`), `reject_all_commit_fails` (`failNextCommitForTest()`; zero rejection events afterwards; reopen service over the same store; head and hash unchanged), `preview_crash` (prepare MG-500 A/B pairs with `prepareAbPair` and a `planAbSwitch`, drop the service, reopen: head, hash and candidate list unchanged), `reject_all_read_only` and `reject_all_not_permitted` (existing service errors, nothing written)
- [ ] T013 [US2] Implement `rejectCandidatesAtomically` in src/orchestration/candidates/candidate_store.cpp: caller/read-only/rationale checks as MG-509, one `service.store().write()` transaction, re-read each candidate's disposition inside it (`cand.reject.already`), one `ws::kCandidateRejectedEvent` event per selection with the `mg.rejection/1` payload (candidate, candidate_hash, record, actor, rationale), one commit
- [ ] T014 [US2] Implement `VariantJobService::rejectAll` in src/orchestration/variants/variant_jobs.cpp: candidates of the job's stored results (job given) or `listCandidates(task)`; statuses from `browseCandidates` patch decisions and `candidateDisposition`; skip reasons `approved`, `revise`, `rejected`, `already_rejected`; empty → no write; otherwise `rejectCandidatesAtomically`
- [ ] T015 [US2] Build and run `core.variant_jobs`, `core.candidate_rejection_standalone` and the candidate browser tests through the tokens; record elapsed times against 60 s (SC-006)

## Phase 5: User Story 3 - Aligned switch with a clean stop (P2)

**Goal**: aligned plan, releases, stop/cancel (R8F20-AC03 core). **Independent test**: `core.audition_align`.

- [ ] T016 [P] [US3] Write tests/core_standalone/audition_align_check.cpp first, printing `R8F20-AC03`: two dev variants with different tempo maps; origin at bar 5 beat 1 in both; a recording transport stub that turns the plan into note-on/note-off/all-notes-off events (play from origin, switch mid-note, switch back, stop; and a cancel run); asserts every note-on has a note-off by the stop (0 stuck notes), no note with onset before the origin is started, switch to the current variant releases nothing, stop lists all-notes-off for every used channel ascending and `cleared` with `resetSeconds` = origin; refusals `ab.align.count` (1 and 9 variants), `ab.align.bar` (bar 0, bar at/after the end), `ab.align.index`; plus an aligned-plan crash case printing `R8F20-AC04` (build the plan over a workspace's candidates, drop the service, reopen: head and accepted event hash unchanged)
- [ ] T017 [US3] Declare `kMaxAlignedVariants`, `AlignedAudition`, `NoteRelease`, `AlignedSwitch`, `AlignedStop`, `planAlignedAudition`, `planAlignedSwitch`, `planAlignedStop` in include/midigenesis/export/ab_audition.h exactly as contracts/aligned-audition.md
- [ ] T018 [US3] Implement them in src/export/ab_audition.cpp (origin `barToTick(bar - 1)`; switch reuses `planAbSwitch` and clamps to the target origin; releases = notes with origin <= start <= tick < end, sorted (channel, pitch), unique; stop all-notes-off over every variant's channels)
- [ ] T019 [US3] Build and run `core.audition_align` and `core.ab_audition` through the tokens; record elapsed times against 60 s (SC-006)

## Phase 6: Polish and cross-cutting

- [ ] T020 [P] Confirm no Qt include or network symbol in the touched core files (`governance.qt_free_core` in the gov/docs run) and that `nativeVariantGenerator` is unchanged (`git diff` of its region is empty)
- [ ] T021 After the final `git merge` of current integ/predecessor heads, run the targeted tests (cycle-time rule 2): the feature tests, `^(governance|docs)\.`, and the tests registered from tests/core_standalone, tests/composer_controls.cmake and tests/candidate_comparison.cmake; record inherited failures against the known-failure list in the brief
- [ ] T022 Save the evidence logs (build, targeted ctest, event report) under the build tree and name them in the commit message

## Dependencies

- T001 → T003/T004 → US1 (T005..T011) and US2 (T012..T015); US3 (T016..T019) needs only T001.
- US2's `reject_all` case reads keys only indirectly; it does not depend on US1 code.
- Polish after all stories.

## Parallel examples

- T005, T012 and T016 (three test files) can be written in parallel.
- T008 (candidate_store.cpp) and T018 (ab_audition.cpp) touch different files.

## Implementation strategy

MVP = US1 (distinctness, the main AC02 evidence). Then US2 (reject-all, AC04), then US3 (aligned plan, AC03 core,
which MG-1073's panels call).
