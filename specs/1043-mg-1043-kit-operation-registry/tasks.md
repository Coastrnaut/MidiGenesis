# Tasks: Kit operation registry, modes and paired plan (MG-1043)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement only after MG-1042 is implemented on this branch (kit reader, catalog
reader, `--trace-opens`). Tests are requested by the spec (each SC has a planted case).

## Phase 1: Setup

- [ ] T001 Add `tools/evidence/kit/ops/{registry.h,registry.cpp,operations.cpp}` and `tools/evidence/kit/run/{plan.cpp,run.cpp,report.cpp}` to `tools/evidence/CMakeLists.txt` after the MG-1042 kit sources
- [ ] T002 [P] Add the test-only target `mg_kit_fake_child` from `tests/evidence/kit/fake_child/fake_child.cpp` (modes: `--sleep S`, `--exit N`, `--marker FILE`, `--write-outside DIR`, `--out DIR`), Qt-free, registered in `tests/evidence/CMakeLists.txt`
- [ ] T003 [P] Register `evidence.r8_kit_ops_{plan,modes,env,generate,child,parity,cancel,overhead,catalog}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/run.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600

## Phase 2: Foundational

- [ ] T004 Implement the operation descriptor and registry table in `tools/evidence/kit/ops/registry.h/.cpp`: `{id, version, mechanism: "M1".."M8"|"none", route: "none"|"paid"|"loopback", input, output, uses_transport, max_output_bytes, timeout_s}`, (id, version) unique, lookup refusing `evidence.kit.operation_unknown`
- [ ] T005 Implement the transport seam with the counting spy only (`mock_calls`, `real_sends` always 0; no network code linked) in `tools/evidence/kit/ops/registry.cpp`
- [ ] T006 Implement `mg.kit.order/1` exactly as in contracts/cli.md (SplitMix64, Fisher-Yates from n-1 down, `j = next() mod (i+1)`, brief seed = next() XOR definition seed) in `tools/evidence/kit/run/plan.cpp`

## Phase 3: User Story 1 - seeded plan (P1)

**Independent test**: `evidence.r8_kit_ops_plan`.

- [ ] T007 [P] [US1] Planted fixtures `tests/evidence/kit/plans/eight-arm.json` (arms B, C, A, R0, S, W, S-nolock, D on dev mock operations, 3 briefs, 1 seed), `tests/evidence/kit/briefs/three.json`, golden `tests/evidence/kit/goldens/eight-arm-order.json` for master seed 20261209
- [ ] T008 [US1] Independent order oracle in `tests/evidence/kit/run.cmake` (SplitMix64 on two 32-bit halves held in CMake integers, since CMake `math` is signed 64-bit) confirming the golden
- [ ] T009 [US1] Implement `kit plan` in `tools/evidence/kit/run/plan.cpp`: brief-set hash check (`evidence.kit.brief_set_hash`), limits (arms 1-16, briefs 1-10,000, `evidence.kit.range`), attempt id `<definition id>-<brief index>-<seed>-<arm id>`, `pair_key` per pairing, `arm_order_index`, `brief_seed`, `plan_sha256` over the canonical plan without that field
- [ ] T010 [US1] Plan test mode: golden equality 3/3, byte-identical twice, different seed differs, hand-edited plan refused `plan_tampered`, range refusals

## Phase 4: User Story 2 - no-send modes (P1)

**Independent test**: `evidence.r8_kit_ops_modes`.

- [ ] T011 [US2] Implement mode handling in `tools/evidence/kit/run/run.cpp`: `offline_development`, `mock`, `replay`, `dry_run` through the spy; `mock` results labelled `mock`; `dry_run` writes `not_sent` with `{calls, max_output_bytes, worst_usd: "unpriced"}`; `paid`/`local_model` refused `evidence.kit.authorization_missing` (exit 7) with every attempt `not_run` and no operation entered
- [ ] T012 [US2] Modes test: real sends 0 in 4/4 modes, 2/2 refusals with 0 operations entered, a planted bin folder and key file beside the definition absent from the `--trace-opens` list

## Phase 5: User Story 3 - environment preflight (P1)

**Independent test**: `evidence.r8_kit_ops_env`.

- [ ] T013 [P] [US3] Fixtures `tests/evidence/kit/env/{base,build_id,tool_version,platform,operation_versions,host,cpu_count,temp_dir}.json` (`mg.kit.environment/1`)
- [ ] T014 [US3] Implement the preflight in `tools/evidence/kit/run/run.cpp`: pinned mismatch → every attempt `not_run` with `environment_mismatch: <field>`, run status `not_run`, exit 0, no operation entered; report-only difference recorded and allowed
- [ ] T015 [US3] Env test: 4 pinned cases refused naming the field, 3 report-only cases run and recorded

## Phase 6: User Story 4 - native operations and child boundary (P1)

**Independent tests**: `evidence.r8_kit_ops_generate`, `evidence.r8_kit_ops_child`.

- [ ] T016 [US4] Implement `generate_strategy/1` (existing strategy registry run, substream named by attempt id), `null_base/1` (M4) and `cli_export/1` (bounded child via proc.h, timeout default 300 s, cap 900 s) in `tools/evidence/kit/ops/operations.cpp`
- [ ] T017 [US4] Implement `attempts.jsonl` appends through the journal append (one line per status change; status set `planned, started, ok, failed, timeout, child_failed, not_run, not_sent, cancelled`) and the run-status rule (`ok` only when every attempt is `ok`, else `completed_with_failures`) in `tools/evidence/kit/run/run.cpp`
- [ ] T018 [US4] Implement child outcomes: timeout kills child and descendants, removes partial output, `timeout`; non-zero exit `child_failed` with exit code and last stderr line (evidence redaction, cut to 300 characters); output written outside the folder → `failed` `output_escape`
- [ ] T019 [US4] Generate test: fixed seed twice equals golden MIDI sha256 `tests/evidence/kit/goldens/generate.sha256`; invalid parameter fails with the operation's code; planted failure at k=3 of 6 keeps 1-2 `ok`, 4-6 run, status `completed_with_failures`
- [ ] T020 [US4] Child test with `mg_kit_fake_child`: sleep past a 2 s timeout (`timeout`, no child left, no partial output), exit 3 (`child_failed`, exit 3, marker file exists), write outside (`output_escape`)

## Phase 7: User Story 5 - parity and cancel (P2)

**Independent tests**: `evidence.r8_kit_ops_parity`, `evidence.r8_kit_ops_cancel`.

- [ ] T021 [P] [US5] Planted old-runner result and run-folder listing in `tests/evidence/kit/old_runner/` (captured once from `mg_evidence run` on an offline dev entry fixture; the capture command line recorded in `README.txt`) and `approved.json` (`mg.kit.approved_differences/1`)
- [ ] T022 [US5] Implement `kit parity` in `tools/evidence/kit/run/report.cpp` (field paths, JSON types and order; exit 5 `evidence.kit.parity` naming each unapproved difference)
- [ ] T023 [US5] Implement atomic artifact write (`.part`, flush, rename, then `artifact_written` line) and `--resume` (plan sha256 must match; `started` without terminal line → `failed` `interrupted`; `ok` attempts never rerun) in `tools/evidence/kit/run/run.cpp`
- [ ] T024 [US5] Parity test (pass with approved file; fail naming one planted unapproved difference) and cancel test (pause hook at the artifact write, kill with the process helper, resume: 0 partial artifacts accepted, remaining attempts complete)

## Phase 8: User Story 6 - overhead counts (P3)

**Independent test**: `evidence.r8_kit_ops_overhead`.

- [ ] T025 [US6] Record `processes_started` and per-attempt `layers` (`in_process`|`child`) in the result; implement `kit overhead` in `tools/evidence/kit/run/report.cpp` (side-by-side counts; exit 5 `evidence.kit.evidence_fewer` if kit attempts, artifacts or checks are fewer)
- [ ] T026 [US6] Overhead test against the planted old-runner counts

## Phase 9: Catalog and polish

- [ ] T027 Implement `kit operations --out FILE` (`mg.kit.operations/1`, sorted by id, version) and the catalog test `evidence.r8_kit_ops_catalog` (unique ids; MG-1042 reader accepts the file; adding an operation leaves the order golden unchanged, FR-018)
- [ ] T028 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results in this file
- [ ] T029 Divergence note in plan.md if MG-1042's reader interface differs from what this plan assumed

## Dependencies

Phase 1-2 before all stories. US1 before US2-US6 (they run plans). US3 and US4 are independent of each other; US5
needs US4 (attempts and artifacts); US6 needs US5's old-runner fixture. MG-1042 implement before T001.

## Parallel examples

T002, T003 together; T007, T013, T021 (fixtures) together.

## Implementation strategy

MVP: Phases 1-5 (plan, no-send modes, environment preflight), which carry FB-011 and R8F29-AC02/AC03. Then US4, US5,
US6.
