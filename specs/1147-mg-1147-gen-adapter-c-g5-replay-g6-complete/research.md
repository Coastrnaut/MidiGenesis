# Research: MG-1147 GEN adapter c

Sources: spec.md; research/paper `docs/lab/research-review-audit/agents-1210b/b19-study400-design-v2.md` §2.2-2.4
(F16 form, N = 3, repairs 2, first-attempt outcome); `b85-r6-research-input.md` §2 (per-tool census with digests,
per-window tool-call log, "tools" means offered, not used); MG-1145/1146 specs (this branch, read-only);
`src/orchestration/full_song_workflow.cpp` and `tests/tools/real_validation.cpp` (`cmdFullSong`, `--mock yes`,
`--mock-script ok|local_fail`).

## R1 Replay identity

- **Decision**: A call is identified by (tool name, canonical arguments JSON sha256, seed, snapshot revision sha256,
  handler digest). Replay loads the snapshot from the run's snapshot store by revision hash, recomputes the handler
  digest from the current build (MG-1145 rule) and refuses with `gen.replay_digest_mismatch` when it differs, then calls
  the handler and compares the output sha256 with the receipt's. Mismatch -> `gen.replay_mismatch` naming the receipt
  order number.
- **Rationale**: FR-001; a digest change means a different code path, so a byte mismatch would not be meaningful.
- **Alternatives**: replay from the full request transcript (rejected: needs the provider path and raw transcripts,
  which are opt-in).

## R2 No output cache, planted cache seam

- **Decision**: GEN dispatch calls the handler every time; there is no memo table. A test-only injection point
  (`GenDispatchHooks::beforeHandler`, compiled in all builds, unset by default) lets the test return a stored output
  from another cell. `gen.replay_no_cache` runs fixture set A then set B (same arguments, different snapshots) with the
  planted hook and asserts the replay check reports `gen.replay_mismatch` (the planted hit is caught), and without the
  hook asserts 100% byte-equal replay on both sets.
- **Rationale**: FR-002/FR-003; clarification "no output cache of any scope".
- **Alternatives**: a per-cell cache keyed with the cell id (rejected by the clarification: harder to prove).

## R3 Disjoint fixture sets

- **Decision**: `tests/fixtures/mg1147/set-a` and `set-b`: each holds 16 window snapshots (F16 form), the arguments
  and seeds for the scripted calls. Disjoint means no snapshot revision hash is shared; the test checks it.
- **Rationale**: FR-003; a replay that passes on two independent sets is not an artefact of one fixture.

## R4 Census replay

- **Decision**: Within `gen.replay_no_cache`, call MG-1145's census builder twice on the same build and planted tool
  set and compare the two documents byte for byte (FR-004). No new command; `real_validation gen-census` is MG-1145's.
- **Rationale**: allocation §8: census replay is an AC of MG-1147, not its own id.

## R5 Mock F16 script and completeness

- **Decision**: New `--mock-script` values on `real_validation fullsong --mock yes --variant tool_use --gen yes`:
  `gen_f16` (every window: call one offered read-only tool, then answer with a valid patch that uses the tool output;
  2 provider calls per attempt, well inside N = 3) and `gen_f16_fail_window` with `--mock-fail-window K` (window K
  answers invalid on every attempt, initial plus 2 repairs). The verdict object `gen_f16` in `result.json` has
  `windows_planned` 16, `windows_model_written`, `windows_accepted`, `failed_windows` [ids], `verdict`
  (`complete` | `incomplete`), `max_calls_per_attempt`, `worst_case_request_bytes`, `input_ceiling_bytes`,
  `sends_real` (spy). Exit 0 only for `complete`; `incomplete` exits 5 (MG-1023 table) and names the windows.
- A window answered by the MG-1101 final turn counts as model-written (spec edge case); native fill never counts.
- **Input ceiling**: the run's input ceiling is MG-1127's request-byte bound as applied by MG-1145 (FR-008 there); the
  verdict records the largest serialized request (all tool definitions present) and fails with `gen.input_ceiling`
  when it exceeds the bound (FR-007).
- **Rationale**: FR-005/FR-006/FR-007; b19 §2.3 F16 form; clarification "complete = 16/16 within frozen repairs".

## R6 Receipts in the MG-1134 log

- **Decision**: One receipt row per GEN tool call through MG-1134's log writer, field set in
  contracts/gen-receipt-row.md. Kept output bytes follow MG-1134's retention rule; replay compares hashes, so retention
  truncation never affects replay. Refused calls (G2 `gen.cap_exceeded`, `gen.result_too_large`; G4 codes from MG-1146)
  record the code and no output hash. The per-window receipt count is checked against `result.json`
  `windows[i].tool_calls`; a mismatch fails the run with `gen.receipt_count`.
- **Rationale**: FR-008/FR-009; b85 §2 per-window tool-call log; no second log (MG-1134 owns the schema).

## R7 Predecessor seams (divergence note)

- **Decision**: MG-1145 (census builder, caps, handler digest), MG-1146 (snapshot provider, refusal codes,
  read-only guard), MG-1134 (log writer, retention rule, `result.json` per-window tool-call field), MG-1133 (F16 brief)
  and MG-1101 (final turn) are predecessors. This plan names their seams generically; implement uses their landed names.
  Until they land, implement may pre-build against stubs on the feature branch with a divergence note (schedule rule 1);
  the feature passes only after the predecessors pass.

## R8 Quiet window and frozen bin-root guard

- **Decision**: Reuse the guard MG-1145 defines for census and mock runs (start refusal while the machine-wide marker
  `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout, refusal of any input or output path under
  a protected root listed in that file or in the sibling `protected-roots.txt`; exit 7; lead decision 2026-12-10). MG-1147 adds no second guard; its
  two new entry points (`fullsong --gen yes` mock and `gen-replay`) call that guard before any work. CTest runs use
  temp folders only.
- **Rationale**: FR-010; one guard, one test of it (in MG-1145).

## R7 divergence note (implement, 2026-12-10)

- MG-1145 and MG-1146 are on the group branch and used as landed: the GEN route is `--tool-subset gen-t` with the
  required `--guard-families`/`--guard-families-sha256` (there is no `--gen yes`); the quiet-window and protected-root
  guard is `genRunRefusal` in tests/tools/real_validation.cpp, called first by both new entry points.
- MG-1133 (F16 form, snapshot provider), MG-1134 (tool-result log writer, retention rule) and MG-1127 are not on the
  branch. Stand-ins until they land: `orch::genF16SyntheticWindows` (16 windows, 4 tracks x 4 sections; there is no
  `--form F16` option yet), the run's `tool-results.jsonl` written by `orch::appendReceipt` (one `gen_receipt` JSON line
  per call; MG-1134's writer replaces it), retention = the first `kGenReceiptKeepBytes` (4096) bytes, and the input
  ceiling = MG-1145's request-byte bound (`--request-bytes`, default 262144).
- The mock F16 run is a core runner (`orch::runGenF16Mock`, src/orchestration/gen_f16_mock.cpp) that `fullsong
  --mock-script gen_f16 | gen_f16_fail_window` calls instead of the full workflow, since the workflow's study windows are
  not the F16 form before MG-1133. Its tools (`window_pitches`, `window_span`) are pure functions of the snapshot bytes,
  arguments and seed, so `gen-replay` replays them (`orch::genF16Tools`); the real harness tools become replayable once
  MG-1133's snapshot provider hands them the snapshot bytes.
- Receipt rows add the canonical arguments (`args`) beside `args_sha256`: replay needs the logged arguments (FR-001);
  they are model-chosen tool inputs, never a secret. `snapshot_sha256` is the sha256 of the stored snapshot bytes (the
  file name in `gen-snapshots/`).
- Tests are Qt test programs beside the MG-1145/1146 tests (tests/qt/gen/gen_replay_no_cache.cpp and
  gen_mock_f16_complete.cpp, mg_qt_tests), not tests/core_standalone, because the census replay (FR-004) and the two
  CLI entry points live in real_validation; the replay, receipt and verdict logic they call is Qt-free in mg_core.
- The dispatch seam (`GenDispatchHooks::beforeHandler`) lives in `orch::GenDispatcher` (gen_replay.cpp), the GEN
  dispatch of the mock F16 route, not in full_song_workflow.cpp; there is no memo table anywhere in it.
- T019 (converge): on the real GEN route (`fullsong --tool-subset gen-t`, MG-1145/1146 harness tools inside the
  workflow's tool loop) each tool handler is wrapped to write its receipt; the snapshot stored is the window job's
  validated snapshot (cell, window, revision hash, shared facts and the score as JSON). The workflow's loop does not
  expose its provider-call index or the provider's tool-use id to the handler, so on this route `request_index` is 0 and
  `call_id` is `call-<order>`; `attempt` counts the window's tool-set builds. Counts are checked per window against the
  calls the wrapper saw and in total against the report's `tool_calls`; a mismatch sets `gen.receipt_count` and exit 5.
