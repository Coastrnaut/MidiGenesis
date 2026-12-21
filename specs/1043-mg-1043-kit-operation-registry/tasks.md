# Tasks: Kit operation registry, modes and paired plan (MG-1043)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement only after MG-1042 is implemented on this branch (kit reader, catalog
reader, `--trace-opens`). Tests are requested by the spec (each SC has a planted case).

## Phase 1: Setup

- [X] T001 Add `tools/evidence/kit/ops/{registry.h,registry.cpp,operations.cpp}` and `tools/evidence/kit/run/{plan.cpp,run.cpp,report.cpp}` to `tools/evidence/CMakeLists.txt` after the MG-1042 kit sources
- [X] T002 [P] Add the test-only target `mg_kit_fake_child` from `tests/evidence/kit/fake_child/fake_child.cpp` (modes: `--sleep S`, `--exit N`, `--marker FILE`, `--write-outside DIR`, `--out DIR`), Qt-free, registered in `tests/evidence/CMakeLists.txt`
- [X] T003 [P] Register `evidence.r8_kit_ops_{plan,modes,env,generate,child,parity,cancel,overhead,catalog}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/run.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600

## Phase 2: Foundational

- [X] T004 Implement the operation descriptor and registry table in `tools/evidence/kit/ops/registry.h/.cpp`: `{id, version, mechanism: "M1".."M8"|"none", route: "none"|"paid"|"loopback", input, output, uses_transport, max_output_bytes, timeout_s}`, (id, version) unique, lookup refusing `evidence.kit.operation_unknown`
- [X] T005 Implement the transport seam with the counting spy only (`mock_calls`, `real_sends` always 0; no network code linked) in `tools/evidence/kit/ops/registry.cpp`
- [X] T006 Implement `mg.kit.order/1` exactly as in contracts/cli.md (SplitMix64, Fisher-Yates from n-1 down, `j = next() mod (i+1)`, brief seed = next() XOR definition seed) in `tools/evidence/kit/run/plan.cpp`

## Phase 3: User Story 1 - seeded plan (P1)

**Independent test**: `evidence.r8_kit_ops_plan`.

- [X] T007 [P] [US1] Planted fixtures `tests/evidence/kit/plans/eight-arm.json` (arms B, C, A, R0, S, W, S-nolock, D on dev mock operations, 3 briefs, 1 seed), `tests/evidence/kit/briefs/three.json`, golden `tests/evidence/kit/goldens/eight-arm-order.json` for master seed 20261209
- [X] T008 [US1] Independent order oracle in `tests/evidence/kit/run.cmake` (SplitMix64 on two 32-bit halves held in CMake integers, since CMake `math` is signed 64-bit) confirming the golden
- [X] T009 [US1] Implement `kit plan` in `tools/evidence/kit/run/plan.cpp`: brief-set hash check (`evidence.kit.brief_set_hash`), limits (arms 1-16, briefs 1-10,000, `evidence.kit.range`), attempt id `<definition id>-<brief index>-<seed>-<arm id>`, `pair_key` per pairing, `arm_order_index`, `brief_seed`, `plan_sha256` over the canonical plan without that field
- [X] T010 [US1] Plan test mode: golden equality 3/3, byte-identical twice, different seed differs, hand-edited plan refused `plan_tampered`, range refusals

## Phase 4: User Story 2 - no-send modes (P1)

**Independent test**: `evidence.r8_kit_ops_modes`.

- [X] T011 [US2] Implement mode handling in `tools/evidence/kit/run/run.cpp`: `offline_development`, `mock`, `replay`, `dry_run` through the spy; `mock` results labelled `mock`; `dry_run` writes `not_sent` with `{calls, max_output_bytes, worst_usd: "unpriced"}`; `paid`/`local_model` refused `evidence.kit.authorization_missing` (exit 7) with every attempt `not_run` and no operation entered
- [X] T012 [US2] Modes test: real sends 0 in 4/4 modes, 2/2 refusals with 0 operations entered, a planted bin folder and key file beside the definition absent from the `--trace-opens` list

## Phase 5: User Story 3 - environment preflight (P1)

**Independent test**: `evidence.r8_kit_ops_env`.

- [X] T013 [P] [US3] Fixtures `tests/evidence/kit/env/{base,build_id,tool_version,platform,operation_versions,host,cpu_count,temp_dir}.json` (`mg.kit.environment/1`)
- [X] T014 [US3] Implement the preflight in `tools/evidence/kit/run/run.cpp`: pinned mismatch → every attempt `not_run` with `environment_mismatch: <field>`, run status `not_run`, exit 0, no operation entered; report-only difference recorded and allowed
- [X] T015 [US3] Env test: 4 pinned cases refused naming the field, 3 report-only cases run and recorded

## Phase 6: User Story 4 - native operations and child boundary (P1)

**Independent tests**: `evidence.r8_kit_ops_generate`, `evidence.r8_kit_ops_child`.

- [X] T016 [US4] Implement `generate_strategy/1` (existing strategy registry run, substream named by attempt id), `null_base/1` (M4) and `cli_export/1` (bounded child via proc.h, timeout default 300 s, cap 900 s) in `tools/evidence/kit/ops/operations.cpp`
- [X] T017 [US4] Implement `attempts.jsonl` appends through the journal append (one line per status change; status set `planned, started, ok, failed, timeout, child_failed, not_run, not_sent, cancelled`) and the run-status rule (`ok` only when every attempt is `ok`, else `completed_with_failures`) in `tools/evidence/kit/run/run.cpp`
- [X] T018 [US4] Implement child outcomes: timeout kills child and descendants, removes partial output, `timeout`; non-zero exit `child_failed` with exit code and last stderr line (evidence redaction, cut to 300 characters); output written outside the folder → `failed` `output_escape`
- [X] T019 [US4] Generate test: fixed seed twice equals golden MIDI sha256 `tests/evidence/kit/goldens/generate.sha256`; invalid parameter fails with the operation's code; planted failure at k=3 of 6 keeps 1-2 `ok`, 4-6 run, status `completed_with_failures`
- [X] T020 [US4] Child test with `mg_kit_fake_child`: sleep past a 2 s timeout (`timeout`, no child left, no partial output), exit 3 (`child_failed`, exit 3, marker file exists), write outside (`output_escape`)

## Phase 7: User Story 5 - parity and cancel (P2)

**Independent tests**: `evidence.r8_kit_ops_parity`, `evidence.r8_kit_ops_cancel`.

- [X] T021 [P] [US5] Planted old-runner result and run-folder listing in `tests/evidence/kit/old_runner/` (captured once from `mg_evidence run` on an offline dev entry fixture; the capture command line recorded in `README.txt`) and `approved.json` (`mg.kit.approved_differences/1`)
- [X] T022 [US5] Implement `kit parity` in `tools/evidence/kit/run/report.cpp` (field paths, JSON types and order; exit 5 `evidence.kit.parity` naming each unapproved difference)
- [X] T023 [US5] Implement atomic artifact write (`.part`, flush, rename, then `artifact_written` line) and `--resume` (plan sha256 must match; `started` without terminal line → `failed` `interrupted`; `ok` attempts never rerun) in `tools/evidence/kit/run/run.cpp`
- [X] T024 [US5] Parity test (pass with approved file; fail naming one planted unapproved difference) and cancel test (pause hook at the artifact write, kill with the process helper, resume: 0 partial artifacts accepted, remaining attempts complete)

## Phase 8: User Story 6 - overhead counts (P3)

**Independent test**: `evidence.r8_kit_ops_overhead`.

- [X] T025 [US6] Record `processes_started` and per-attempt `layers` (`in_process`|`child`) in the result; implement `kit overhead` in `tools/evidence/kit/run/report.cpp` (side-by-side counts; exit 5 `evidence.kit.evidence_fewer` if kit attempts, artifacts or checks are fewer)
- [X] T026 [US6] Overhead test against the planted old-runner counts

## Phase 9: Catalog and polish

- [X] T027 Implement `kit operations --out FILE` (`mg.kit.operations/1`, sorted by id, version) and the catalog test `evidence.r8_kit_ops_catalog` (unique ids; MG-1042 reader accepts the file; adding an operation leaves the order golden unchanged, FR-018)
- [X] T028 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results in this file
- [X] T029 Divergence note in plan.md if MG-1042's reader interface differs from what this plan assumed

## Dependencies

Phase 1-2 before all stories. US1 before US2-US6 (they run plans). US3 and US4 are independent of each other; US5
needs US4 (attempts and artifacts); US6 needs US5's old-runner fixture. MG-1042 implement before T001.

## Parallel examples

T002, T003 together; T007, T013, T021 (fixtures) together.

## Implementation strategy

MVP: Phases 1-5 (plan, no-send modes, environment preflight), which carry FB-011 and R8F29-AC02/AC03. Then US4, US5,
US6.

## Implementation notes (2026-12-10)

- T028: through the test token on this branch: `evidence.r8_kit_` 16/16 (9 kit_ops, 7 kit_def), `^docs\.` 49/49,
  `r6_pin_manifest` 1/1 after the pins regeneration (de6572c43), `^governance\.` 346/350 with only the 4 known integ
  failures (r6_evidence_build_record EBR-007, r8_dispositions, r8_spec_readers, r8_loc_census).
- T013, T017, T019, T021, T023, T008: done with the divergences recorded in plan.md "Divergence notes" (pins made in
  the env test, no separate artifact_written line, planted d_clean parity input, 16-bit limbs in the oracle).
- T029: plan.md "Divergence notes" (lower-case arm ids; Catalogs::briefSetHash added to the MG-1042 reader).

## Phase 10: Convergence

- [X] T030 Refuse `kit run --resume` in `tools/evidence/kit/run/run.cpp` before any operation and before any write: `evidence.kit.plan_tampered` (exit 7) when the run folder's `plan.json` has another `plan_sha256` than `--plan`, and `evidence.kit.run_dir_not_empty` (exit 7) when a non-empty folder holds no `plan.json`; assert both, and an unchanged `attempts.jsonl`, in `evidence.r8_kit_ops_cancel` per Edge Cases (resume with another plan; new or resumable folder of the same plan), FR-014 and T023 (missing)
- [X] T031 Assert in `tests/evidence/kit/run.cmake` the refusals that only the code shows: 17 arms, 0 briefs and 10,001 briefs (`evidence.kit.range`), and that the timed-out child and a child it started are gone (for example a marker each would write after the timeout stays absent) per Edge Cases, FR-012, SC-005, T010 and T020 (partial)
- [X] T032 Accept master seeds 2^63 to 2^64-1 in `kit plan` (`tools/evidence/kit/run/plan.cpp` refuses them today; the plan's `master_seed` field then needs a decimal string like `brief_seed`), or record the smaller range 0 to 2^63-1 by an amendment per Edge Cases (contradicts)
- [X] T033 Record an attempt stopped by Ctrl+C as `cancelled` on the next start (today every attempt left `started` becomes `failed` with `evidence.kit.interrupted`, as FR-014 asks for a kill), or settle the two rules by an amendment per Edge Cases (contradicts)
- T030-T033 result (2026-12-20, slot-7): T030 in run.cpp, with the refusals asserted in `evidence.r8_kit_ops_cancel`. T031 asserted in `evidence.r8_kit_ops_child` (17 arms, 0 and 10,001 briefs refused with `evidence.kit.range`; the timed-out child and the child it started are gone, via the new mg_kit_fake_child options --grandchild and --late-marker). T032 and T033 are settled by amendments/002.md (seed range 0..2^63-1, with the 2^63 refusal asserted in `evidence.r8_kit_ops_plan`; Ctrl+C is recorded like a kill). `evidence.r8_kit_ops_*` 9/9 pass through the test token.
- T030 refinement (2026-12-20, after batch B): `run_dir_not_empty` on --resume applies only to a non-empty folder with none of plan.json, attempts.jsonl, artifacts/ or work/. A run stopped before plan.json was written, or one with leftover cell folders, still resumes, so MG-1764's `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study` keeps its resume case. `plan_tampered` applies whenever plan.json is present.
