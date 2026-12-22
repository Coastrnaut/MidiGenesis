# Tasks: Scoped paid request builder, modes S, W and S-nolock (MG-1109)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/builder.md, quickstart.md
**Start condition**: implement at X06 after MG-1043, MG-1044, MG-1078, MG-1079, MG-1080, MG-1081 are implemented.
Phases follow the rule-7 slices (a, c1, b1, b2, s, c2). Every test runs on a mock provider or zero transport; no
task makes a paid call.

## Phase 1: Setup

- [X] T001 Add `src/evolution/scoped_request.cpp` to mg_core sources and `include/midigenesis/evolution/scoped_request.h`; add `tools/evidence/kit/ops/scoped/{store,apply,ops}.cpp` to the evidence tool
- [X] T002 [P] Register `evolution.scoped_request` (tests/evolution/scoped_request_test.cpp) and `evidence.r8_kit_scoped_{dryrun,pair,nolock,refusal,repair,nopromote,records,safety,determinism,bench,nottest}` (`tests/evidence/kit/scoped.cmake -DMODE=<name>`), label `evidence`, TIMEOUT 600, pass on exit status only

## Phase 2: Slice a - builder and T_S (US1, P1)

- [X] T003 [US1] Implement `buildScopedRequest()` in `src/evolution/scoped_request.cpp`: shared scope-neutral system constant (wording from design-gap-routes.md 6.1 at f7dbb4411, plus `mgl::modelReference()` and the no-imitation sentence); canonical `mg.scoped.request/1` user turn with members `schema`, `prompt`, `description`, `hints`, `base_plan`, `scope`, `reply` = `revised_plan`, `instruction`; `scope` from `instructionPayload(song, instruction, base_sha256)` on the locked base; error `base_plan_missing`
- [X] T004 [US1] Implement hashes: `first_request_sha256`, `request_template_sha256` (slots blanked to "", `hints` values only), `system_prompt_sha256`
- [X] T005 [P] [US1] Dev briefs `tests/fixtures/scoped/briefs/{b1,b2}.json` and the T_S golden `tests/fixtures/scoped/T_S.golden` with its sha256
- [X] T006 [US1] Tests (study400 3.3 test 2 S part, test 11): golden match, determinism, same bytes on two branches of one base, bench template hash fails `template_mismatch`; a brief without a stored base plan fails `base_plan_missing`

## Phase 3: Slice c1 - W mode and T_W (US2, P1)

- [X] T007 [US2] Add scope mode `whole` (no `scope` member) and `scope_stripped_request_sha256` for S in `src/evolution/scoped_request.cpp`
- [X] T008 [P] [US2] T_W golden `tests/fixtures/scoped/T_W.golden` (= T_S golden minus `"scope":""`)
- [X] T009 [US2] Tests (test 2 W part, test 4): system turns equal; user turns differ only in `scope`; W first hash = S scope-stripped hash; planted instruction, dropped `base_plan`, changed `hints`, different system turn each fail `request_differs`; W with scope fails `template_mismatch`

## Phase 4: Slice b1 - stored once, S-nolock pairing (US3, P1)

- [X] T010 [US3] Implement `tools/evidence/kit/ops/scoped/store.cpp`: build S and W once per brief from the stored base and write `mg.kit.scoped_store/1` before any dispatch; S-nolock reads `S.path`; set `paired_attempt_id`
- [X] T011 [US3] Test (test 3): S-nolock first request byte-equal to S; planted one-byte change fails `request_differs`; planted S send failure leaves S-nolock bytes and hash unchanged

## Phase 5: Slice b2 - lock-free copy, no promotion (US3, P1)

- [X] T012 [US3] Implement the recorded `kit.scoped.copy_unlocked` step in `tools/evidence/kit/ops/scoped/apply.cpp`: cell-local branch, lock table L0, tag `ablation`, excluded from candidates and promotion
- [X] T013 [US3] Tests (tests 6, 7, 8): S-nolock applies a locked-note change (no `ws.service.locked`) with D_lock = 2 against the manifest L equal in product and MG-1102 oracle; one repair with the bench text and no lock line for W and S-nolock; base revision and person-facing branches unchanged, copy not a candidate

## Phase 6: Slice s - S operation and refusal code (US4, P1)

- [X] T014 [US4] Implement S apply in `tools/evidence/kit/ops/scoped/apply.cpp` through the studio plan path with lock table L; copy the plan-path error code verbatim into `refusal_code`; one repair with the T_S lock line; second failure → no output, P = 0/|L|, E = E_max; never through MCP
- [X] T015 [US4] Test (test 5): mock lock-changing reply → `refused`, `refusal_code` = `ws.service.locked`, spy delta 2, second refusal ends the cell with no output
- [X] T016 [US4] Repair-text equality test: the builder's compile-error repair constant equals the literal pieces at comparative_benchmark.cpp:602-604 (read from source)

## Phase 7: Slice c2 - W operation, records, safety (US5, P1)

- [X] T017 [US5] Register operations `scoped_S`, `scoped_S_nolock`, `scoped_W` (version 1) in `tools/evidence/kit/ops/scoped/ops.cpp` with MG-1043 modes; write the MG-1044 fields (`route`, `lock_table_sha256`, `request_template_sha256`, `context_sha256` K0, `regen_scope_sha256` X or G, `first_request_sha256`, `paired_attempt_id`, `reply_kind`, `repairs` 0-1, `refusal_code`); refusals before send `model_mismatch`, `effort_mismatch`, `request_too_large` (profile `max_request_bytes`, default 400000)
- [X] T018 [P] [US5] Planted records `tests/fixtures/scoped/records/` for S (S9-7), W (S9-8), S-nolock (S9-9): one pass and one record per failing field (12 codes)
- [X] T019 [US5] Tests (tests 1, 9, 10): dry-run spy deltas 0 on `attempts`, `hostLookups`, `networkObjects`, `sent` 0, `worst_usd` per cell, records `not_sent`; planted records pass/fail on the MG-1044 checker; mock marked and refused as a result; reserve shortfall refuses before send; uncertain charged and not resent after restart; consent denied sends nothing; planted secret and private path absent from logs, records and manifests; a refused S cell is never replaced by an S-nolock, W, E0, bench or Qwen output (no substitute written)
- [X] T020 [US5] Tests (tests 12, 13): bench tests and goldens pass unchanged and `git diff` of comparative_benchmark.cpp and real_validation.cpp is empty; the CTest list has no test that dispatches the route (only `mg_real_run` reaches it)

## Phase 8: Polish

- [X] T021 Report the slice layout and the recorded T_S/T_W hashes to the PM for P06 (research registers them)
- [X] T022 Run the targeted tests through the test token: `^evolution\.scoped_request`, `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here
  Results 2026-12-10 (slot-1, test token, Release Ninja, head after da5adfc94): r8_kit_ plus evolution.scoped_request 39/39 passed; docs 49/49 passed; governance 350 run: the 16 wrong_build stale-binary failures (r6_runner_*, r6_pipeline_reuse, r6_selfcheck_*, r6_reproduce_*, r6_release_*, r6_evidence_build_configurations) pass on a fresh full build (rerun 16/17), r6_model_ref_single_source fixed and passing, quality_gate and quality_gate_negative pass after the T11 fake-key fix (da5adfc94); remaining failures are the known integ ones not to fix: EBR-007 (r6_evidence_build_record), r8_dispositions, r8_spec_readers, r8_loc_census.

## Dependencies

Slice a, then c1 (lands with a). b1 after a. b2 and s after b1. c2 last. US2-US5 depend on US1.

## Parallel examples

Fixtures T005, T008, T018 together; b2 and s in parallel after b1.

## Implementation strategy

MVP: slices a + c1 (the registered templates for P06). Then b1, b2, s, c2.

## Phase 9: Convergence

- [X] T023 Complete slices b1, b2, s and c2 (the kit part of T001 and T002, T010-T020: stored-once requests, lock-free copy, S apply with `refusal_code`, W operation, planted records, dry-run and safety tests) once MG-1078..MG-1081 and MG-1102 are on this branch (now on round8/mg-1078-1101-paidroute) per FR-006, FR-007, FR-008, FR-010, FR-012, FR-013 (missing)
- [X] T024 Have research confirm in P06 that FR-005's "T_W = T_S minus `"scope":""`" is checked on the template request line (the S-only lock-refusal line follows it, as the Clarifications require) and that the system turn enters the template by its sha256 per FR-005 (partial)

## Research rulings 2026-12-10 section 21 (branch round8/r8-rulings-a5a7)

T024 closed by the ruling (a5 item 6a): engineering's reading is correct and FR-005 is replaced by the draft's text
(line 1 equality without `,"scope":""`, repair lines as stated). P06's registration of the system text and its sha256
(4539a655...229c) is research's, not a task here; `first_request_sha256` stays over the full system text (plan.md).

## Phase 10: Convergence

- [X] T025 Add the pure pre-send check `checkScopedBeforeSend(request, registeredTemplateSha256, storedS)` to include/midigenesis/evolution/scoped_request.h and src/evolution/scoped_request.cpp: `template_mismatch` when the request's template bytes do not hash to its own `request_template_sha256` or that hash is not the registered digest the caller supplies (the study profile's frozen value, never recomputed by the builder); `request_differs` when an S_nolock request's first-request bytes are not the stored S bytes, or a W request's `first_request_sha256` is not the stored S `scope_stripped_request_sha256` (or no stored S is given); tests in tests/evolution/scoped_request_test.cpp with the committed `.sha256` file as the registered digest, a planted changed pin, planted one-byte and instruction changes, and a guarded spy provider whose send count stays 0 on every refusal per FR-006, SC-003 (missing)
  (Done 2026-12-21, slot 2: scoped_request_test OK on the Release Ninja build; 9 new checks, spy count 3 on the passing requests and 0 on the 7 refusals. Open by design: T001-T002 kit part, T010-T021, T023 - see the proposed split in the lead report.)

(Done 2026-12-21, slot 6, by MG-3842: T001-T002 kit part, T010-T015, T017-T021 and T023 are built and tested in
specs/3842-mg-3842-mg-1109-kit-operations; operation ids scoped_s, scoped_s_nolock and scoped_w per MG-1042.)
