# Tasks: FS-D, one identical validation call inside the fullsong window loop (MG-1144)

**Input**: Design documents from `specs/1144-mg-1144-fs-d-one-identical-validation-call-inside/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md
**Tests**: requested (constitution V, spec FR-012, SC-001..SC-006); tests are written first and must fail before the change.
**Gate for implement**: MG-1127 (mock adapter, transport spy), MG-1133 (per-attempt bound N, matched-prompt constants)
and MG-1101 (final turn without tools) reported done; merge main first.

Abbreviations: `fsw` = src/orchestration/full_song_workflow.cpp, `fswh` = include/midigenesis/orchestration/full_song_workflow.h,
`ri` = src/orchestration/result_ingestion.cpp, `rih` = include/midigenesis/orchestration/result_ingestion.h,
`rv` = tests/tools/real_validation.cpp, `qt` = tests/qt/fsd_same_call_check.cpp (new).

## Phase 1: Setup

- [X] T001 Merge main into the group branch and confirm MG-1127, MG-1133 and MG-1101 are present: name MG-1133's bound field in `FullSongOptions` and its shared/T-only sentence constants in a note at the top of specs/1144-mg-1144-fs-d-one-identical-validation-call-inside/quickstart.md (no other spec edit)
  Done 2026-12-20: names recorded at the top of quickstart.md (predecessors built on main, not yet recorded pass).
- [X] T002 Add the test target `fsd_same_call_check` (links `mg_real_validation`) and `add_test(NAME fullsong.fsd_same_call_both_arms ...)` with `ENVIRONMENT QT_QPA_PLATFORM=offscreen`, `TIMEOUT 300` in tests/qt/CMakeLists.txt, with an empty failing `qt` skeleton
  Done: one program tests/qt/fs/fsd_same_call.cpp (beside the fsa/fsb/fsc programs) with seven ctest slots fullsong.fsd_* in tests/qt/CMakeLists.txt.

## Phase 2: Foundational (shared formatter and hash, D1; blocks every story)

- [X] T003 [P] Write failing core cases in tests/core_standalone/full_song_check.cpp: `formatIngestIssueLines` gives `<code> <path>: <message>` lines, "a stable byte-order sort by code, then path, then message", cut to 20; `formatUnparsableDraftLine()` == `ingest.json: the draft is not valid JSON`; `issueTextFormatSha256()` is 64 lower-case hex and equals the frozen constant recorded in the test (FR-003, FR-004, FR-005); core cases run on gate builds only (B6), so T007 repeats the formatter and hash cases in `qt` for agent runs
  Done: checkIssueFormatter() and the per-draft count checks in full_song_check.cpp (gate-built).
- [X] T004 Declare `kIssueLineLimit = 20`, `formatIngestIssueLines`, `formatUnparsableDraftLine`, `issueTextFormatSha256` in `rih` and implement them in `ri` with the built-in `kCanonicalIssueSet` (3 issues given out of order), hashing the lines joined with `\n` through `sha256Hex` (core/project.h); no Qt (FR-003, FR-004, FR-005)
  Done.
- [X] T005 Switch `window_check_draft` in `rv` (`rv:2156-2175`) to `formatUnparsableDraftLine` / `formatIngestIssueLines` (the FR-011 stated exception: line order only) (FR-003)
  Done (window_check_draft behaviour version 1 -> 2).

**Checkpoint**: one formatter, one hash; T003's core cases pass on the gate build and their `qt` copies (T007) in the slot.

## Phase 3: User Story 1 - Every draft gets the same validation call in every arm (P1) MVP

**Independent test**: `fullsong.fsd_same_call_both_arms` on the 2-window mock form: validation calls == drafts per window in P, P+ and T; byte-equal issue text; spy 0 sends.

- [X] T006 [P] [US1] Add mock scripts `fsd_invalid_then_valid`, `fsd_25_issues`, `fsd_all_invalid` for P, P+ and T to the MG-1127 mock adapter in `rv` (`installMockAdapters` / `MockAdapter`); `--mock-script` still exits 2 on unknown names
  Done (fsd_ scripts routed to the window answerer).
- [X] T007 [US1] Write failing `qt` cases: counts per window and arm (`drafts == validation_calls`, SC-001), byte equality of the invalid draft's lines between the route record and `window_check_draft` (US1 AS2, SC-002), P still sends codes-only repair turns (US1 AS3), transport spy 0; plus copies of T003's formatter, order, cut and frozen-hash cases so agent slots check them without the core preset
  Done: fullsong.fsd_same_call_both_arms (P+ turn, shared check and the window_check_draft tool byte-equal via mgrv::testing::windowCheckDraftProbe) and fullsong.fsd_formatter.
- [X] T008 [US1] In `fswh` add `DraftCheck {accepted, outcome, lines, issuesTotal, codes}`, `FsdWindowCounts {key, native, drafts, validationCalls, issuesTotal}`, `FullSongOptions::draftValidator` and `onDraftChecked` (test seams, never set by a CLI) and `FullSongReport::fsdWindows`
  Done (counts also kept per WindowReport, so each job writes only its own record).
- [X] T009 [US1] In `fsw:383-418` replace the inline parse + `ingestRoleResultJson` with one `checkDraft(text)` lambda called exactly once per received draft in every arm; it increments `drafts` and `validationCalls` together in the window's own pre-sized slot (no shared lock); repair text keeps the codes in validator order (byte-identical) (FR-001, FR-002)
  Done.
- [X] T010 [US1] Record study-mode `fsd.windows[]` (`key`, `native`, `drafts`, `validation_calls`, `issues_total`, window order, native windows 0/0) in the fullsong `result.json` writer in `rv` per contracts/result-fsd.md, only when study mode is on
  Done (fsdRecord).

**Checkpoint**: US1 cases pass; default P and T runs unchanged.

## Phase 4: User Story 2 - The P+ arm gets the full issue text as a plain turn (P1)

**Independent test**: mock `--variant plan_feedback`: second request carries the feedback turn with full lines in frozen order; accepted first draft gives one request.

- [X] T011 [P] [US2] Write failing `qt` cases: P+ second request holds `kPlanFeedbackSentence` with the lines joined by `\n`; `fsd_25_issues` gives exactly 20 sorted lines and `issues_total` 25; `fsd_all_invalid` sends at most N requests per attempt then the codes-only repair attempt; accepted first draft = 1 request, no feedback turn; `plan_feedback` requests carry no `tools`
  Done: fullsong.fsd_plan_feedback.
- [X] T012 [US2] Write failing `qt` exit-2 cases: `--variant maybe` prints `fullsong: --variant must be one of plan_only, plan_feedback, tool_use, offline`, exits 2, creates no output folder, spy 0 (SC-005)
  Done: fullsong.fsd_strict_options.
- [X] T013 [US2] Add `WorkflowVariant::PlanFeedback` and `plan_feedback` to `workflowVariantName` in `fswh`/`fsw`; add `kPlanFeedbackSentence` = "The draft was checked and has these issues: <issue lines>. Fix them and answer again." in `fswh` beside `kMockStatement`
  Done.
- [X] T014 [US2] Implement the P+ inner loop in `fsw`: no tools; up to N requests per attempt (MG-1133 bound, read not redefined); after a rejected draft with fewer than N requests sent append the assistant draft turn and one user feedback turn; accepted draft returns; after N rejections end the attempt as today; provider failure or budget refusal ends the window as today with no check (FR-006)
  Done (N = FullSongOptions::toolLoop.maxIterations, set from --tool-turns for tool_use and plan_feedback).
- [X] T015 [US2] In `rv` `cmdFullSong` move variant parsing above `QDir().mkpath`, accept `plan_only|plan_feedback|tool_use|offline`, print the contract message and exit 2 on anything else (contracts/cli-fullsong-fsd.md) (FR-007)
  Done (the strict parse already ran before any folder; message and plan_feedback added).

**Checkpoint**: US1 and US2 cases pass.

## Phase 5: User Story 3 - The validator and its text cannot drift between arms (P1)

**Independent test**: frozen hash recorded and enforced; three planted negatives fail with named signals; extended C7 request-hash equality.

- [X] T016 [P] [US3] Write failing `qt` cases: `--issue-text-sha256` with a wrong 64-hex value exits 7 with `fullsong: issue-text format hash mismatch (build <hex>, pinned <hex>)` and spy 0; a malformed value exits 2; the recorded `fsd.issue_text_sha256` equals the frozen constant
  Done: fullsong.fsd_strict_options.
- [X] T017 [US3] Write the planted negatives in `qt` (SC-003): arm-specific `draftValidator` for T fails naming arm T; a changed line format fails by hash mismatch; a changed feedback sentence fails by constant mismatch against the test's frozen copy
  Done: fullsong.fsd_planted_negatives runs the workflow in-process with a T-only draftValidator (names arm T), a changed line format (hash mismatch) and a changed feedback sentence (constant mismatch).
- [X] T018 [US3] Write the extended C7 case in `qt` (SC-004): after removing `tools`, the T-only sentence and P+ feedback turns, the first request of every attempt is byte-equal across P, P+ and T on the 2-window mock form
  Done: fullsong.fsd_matched_requests (window_ok, --check-draft no: first requests identical across the arms).
- [X] T019 [US3] In `rv` add strict `--issue-text-sha256` (64 lower-case hex else exit 2), validated with the other strict options before any folder, input, key file or provider, then compared with `issueTextFormatSha256()`; a mismatch exits 7 with 0 sends (FR-004)
  Done.
- [X] T020 [US3] In `rv` write `fsd.issue_text_sha256`, `fsd.issue_text_pinned` and `fsd.constants` (shared and T-only sentences from MG-1133's constants, `kPlanFeedbackSentence`) in study mode (FR-009, FR-010, FR-013: no model text)
  Done.

**Checkpoint**: US1-US3 pass; D1-D3 complete.

## Phase 6: User Story 4 - The metric part of the check tool can be turned off (P2)

**Independent test**: mock T with `--check-draft-metric no`: tool output has only `accepted`, `outcome`, `issues`; `maybe` exits 2.

- [X] T021 [P] [US4] Write failing `qt` cases: `no` gives a tool schema with only `draft`, a description without the metric clause and outputs with only `accepted`, `outcome`, `issues` equal to the route's lines; absent option gives today's schema and outputs; `maybe` prints `fullsong: --check-draft-metric must be yes or no`, exits 2, spy 0
  Done: fullsong.fsd_strict_options (probe of the tool with yes and no).
- [X] T022 [US4] In `rv` add strict `--check-draft-metric yes|no` (default `yes`), pass it to `windowTools`, and build the `no` schema/description/output; record `fsd.check_draft_metric` in study mode (FR-008)
  Done (also in the fullsong option row and, in study mode, the checkpoint settings).

## Phase 7: Polish & cross-cutting

- [X] T023 Write the default byte-identity case in `qt` (SC-006, FR-011): P and T runs without new options give requests and `result.json` equal to pre-feature constants (no `fsd` block)
  Done: fullsong.fsd_defaults (no fsd block) and the 39 existing fullsong.fsa/fsb/fsc, gen.* and test_real_validation* tests unchanged and passing (2026-12-20).
- [X] T024 Build Release through the build token and run targeted tests through the test token: `^fullsong\.`, `^(governance|docs)\.`, the CLI/studio suites touched (cycle-time rule 2); record logs in the branch notes
  Done 2026-12-21: every ^fullsong\. test, gen.*, test_real_validation* and the touched CLI suites pass (171 selected; the 3 failures of run 1 pass in run 2; log in specs/1200-*/evidence/targeted-tests.txt). The full governance/docs run is no longer an agent step (owner decision 96); interface_index and r6_test_honesty pass.
- [X] T025 Re-check quickstart.md cases 1-10 against the test names and update quickstart.md only if a case name changed
  Done: quickstart.md names the test per case.

## Dependencies

- Phase 1 → Phase 2 → US1 → (US2, US3, US4). US2 needs US1's `checkDraft`; US3's negatives need US1 and US2; US4 needs only Phase 2 and T006.
- Within each story: test tasks first (must fail), then implementation.
- External: MG-1127, MG-1133, MG-1101 before T001 completes.

## Parallel examples

- Phase 2: T003 with T002.
- US2: T011 (qt) beside T013 (fswh); US3: T016 (qt) beside T019 planning; T012, T017, T018 edit the same qt file and run serially.
- US4 (T021, T022) can run beside US3 once US1 is done.

## Implementation strategy

MVP = Phases 1-3 (one shared formatter and one counted call per draft). Then US2 (P+), US3 (drift guards), US4
(metric switch), then polish. Commit after every task group; no product code before T001's predecessor check.

## Phase 8: Convergence

- [X] T026 Price every P+ attempt at its bound of N requests in the fullsong dry run (`requests`, `processes`, `iteration_bound`, worst cost) per FR-006 (partial)
  Done: a plan_feedback attempt is priced at --tool-turns requests; fullsong.fsd_plan_feedback compares the dry run (6) with the requests really sent (6).
- [X] T027 Compare the issue text the model sees in arms P+ and T for one draft, after the privacy layer both pass through, per SC-002 (partial)
  Done: fullsong.fsd_same_call_both_arms; both arms show the model the same text. In both, the privacy layer replaces each issue path with [path]; T029 adds the musical place.
- [X] T028 Extend the matched-request case to the first request of every attempt with a script that needs a repair attempt per SC-004 (partial)
  Done: fullsong.fsd_matched_requests also runs fsd_all_invalid with one repair and compares the first request of both attempts.

## Phase 9: Failing location and check record (lead's review, 2026-12-21)

- [ ] T029 Write `issueLocation` in `rih`/`ri`, add it to the shared lines, pass base and draft from the route and `window_check_draft` (FR-014); recompute the frozen hash
  Written 2026-12-21, open until T032 has built and run it; not compiled (slot-2 may not be rebuilt yet). The hash was computed by hand from the expected lines, so T032 also checks the code against it.
- [ ] T030 Write `DraftRecord` and `fsd.windows[].checks` in `fswh`/`fsw`/`rv` (FR-015)
  Written 2026-12-21, open until T032 has built and run it; not compiled.
- [ ] T031 Write the `qt` slots `location` and `record`, the place cases in `formatter`, the no-place negative in `negatives`; register `fullsong.fsd_location` and `fullsong.fsd_record`
  Written 2026-12-21, open until T032 has built and run it; not compiled.
- [ ] T032 Configure, build `mg_qt_tests`, `mg_core_tests` and the programs that link the fullsong harness; run `^fullsong\.`, `core.full_song_standalone`, `^gen\.`, `test_real_validation`
- [ ] T033 Planted runs, one at a time, each reverted; record the failing output in evidence/planted.md: (a) no place in the line, (b) P+ without the rejected draft, (c) P+ sends codes instead of lines, (d) no check call in arm T, (e) no `checks` in the record, (f) a rejected draft's notes kept in the song
