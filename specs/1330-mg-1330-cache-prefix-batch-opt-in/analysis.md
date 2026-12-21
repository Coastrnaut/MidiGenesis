# Analysis: MG-1330

Run on 2026-12-20 through the Spec Kit analyze skill, before T004 to T019 were implemented (T001 to T003 already existed).

| ID | Category | Severity | Location | Finding | Outcome |
|---|---|---|---|---|---|
| D1 | Constitution | HIGH | spec.md Process record | The first version skipped the Spec Kit workflow | Recorded; this version followed it |
| F1 | Inconsistency | MEDIUM | SC-003, T014, T015 | SC-003 gives the AC-3 test scenarios 4 to 6, the tasks split them over two tests | Fixed after this report: one studio test holds all three |
| F2 | Inconsistency | MEDIUM | T016 | One named test cannot be both a program and a script | Fixed: the script runs the writer program, then the reader |
| F3 | Inconsistency | LOW | plan.md, tasks.md | Different test file names | Fixed: plan follows the tasks |

Added after this report, from the lead's decision of the same day and a gap found while reading the code: FR-022 with T020
(the studio control stays in this feature) and the two cache prices (FR-005, T008). Both have a task and a test.

Coverage: FR-001 T005, T008; FR-002 T002, T006; FR-003, FR-004 T001, T006; FR-005 T007; FR-006 T005; FR-007, FR-008 T003,
T010; FR-009 to FR-015, FR-021 T011; FR-016 T003; FR-017 T004, T013; FR-018 T004; FR-019 T010, T013; FR-020 T016.
SC-001 T009, T012; SC-002, SC-003 T014, T015; SC-004 T016; SC-005 T018. FR-022 T020. All 22 requirements and 5 criteria have a task;
20 tasks, 0 duplications, 0 ambiguities, 0 critical.

## Fail checks (2026-12-20 and 2026-12-21)

Each step was removed, the program built, the test run, and the step put back. Nothing of this was committed.

| Step removed | Result |
|---|---|
| The opt-in check of the batch decision | `ac01_cache_prompt_prefix_offer_batch_rout` failed ("no opt-in: refused", "US2-1 offer without opt-in", "US2-7 opt-in withdrawn"); the window test `ac01_batch_offer_control` failed too |
| The limit check of the batch decision | the same test failed ("requests: refused", "cost: refused", "US2-3 three requests over a limit of two", "US2-7 limit reached") |
| The counter in the provider window | `ac02_an_uncached_equivalent_booked_counte` and `ac03_uncached_equivalent_allowance_is_a_d` failed |
| Adding the batch to the counter | `ac03_uncached_equivalent_allowance_is_a_d` failed ("the requests would exceed the cost limit" missing) |
| The cache-write column of the usage row | `ac04_study_logs_cache_write_tokens_per_re` failed |

With every step in place all tests of this feature pass, and so did the 172 tests of the areas it touches (providers, budget,
audit, privacy, consent, settings, end-user paths).

## Prices

The repository records dated Claude cache prices only in a developer test tool. The studio builds in no prices, so both
new price fields start empty; with an empty field and a cost limit a cached request is refused.

Converge (2026-12-21): 22 requirements, 5 success criteria, the plan and the constitution checked against the code; no gap, no
task added.
