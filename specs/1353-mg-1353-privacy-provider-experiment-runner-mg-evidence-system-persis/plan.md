# Implementation Plan: Durable paid-lane cell outcomes, same-cell reruns and key fences (MG-1353)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1353-mg-1353-privacy-provider-experiment-runner-mg-evidence-system-persis/spec.md`

## Summary

A new command group `mg_evidence lane-cell record|resume|rerun|streak-clear|fence|fence-check` gives a paid lane's
driver durable, never-overwritten outcome records per cell attempt and the decisions it needs between cells. It builds on
what already exists: the cell file `mg.evidence.lane_cell/1` and the lane log `word key=value` lines of MG-1220
(tools/evidence/lane_switch.cpp:33, 85..97, 136..154), the append-only attempt ledger `mg.evidence.attempt/1` with its
order, duplicate and double-halt rules (tools/evidence/attempt_ledger.{h,cpp}: `read`, `checkAppend`, `doubleHalts`,
`line`, `append`), the paid client's wire log `wire.jsonl` (tests/tools/real_validation.cpp:3307; `result` lines
1256..1290 with `ok`, `response_model`, `input_tokens`, `output_tokens`, `http_status`, `failure_code`,
`failure_message`, `failed_before_sending`) and the key ring's ledger format `mg.keyring_ledger/1`
(include/midigenesis/ai/key_ring.h:42, 75..113; JSON written by src/ai/keys/key_ring.cpp:249..291: `keys[].label`,
`keys[].removed`). Nothing in the paid client, the provider layer, the key ring or the studio changes.

**Operator boundary**: paid lanes, keys and sends are owner- or operator-run; no agent task runs a lane, uses a key or
reads MidiGenesis-out. All tests use planted run folders and mock-made records.

## Technical Context

**Language/Version**: C++20 (mg_evidence, Qt-free, network-free)

**Primary Dependencies**: tools/evidence `cli.h` (`Command`, `Args`, `Outcome`, `EvidenceError`, exit codes),
`files.h` (`readBytes`, `atomicWrite`, `pathFromUtf8`), `canonjson.h`, `attempt_ledger.h`, `run.h` (`run::utcNow`);
mg_core `midigenesis/core/json.h`, `midigenesis/core/hash.h`. The key-ring ledger is read as plain JSON (field names
above); mg_evidence does not link mg_ai.

**Storage**: files in the lane's run folder: `cells/<cell>/attempt-<N>.outcome.json` (create-only),
`attempts-ledger.jsonl` (existing, append), the lane log (append); `lane-keys.json` (operator-written, read) and
`key-fences.jsonl` (append) in a keys folder named by the operator.

**Testing**: six tests `backlog.cap_0067.ac01..ac06_*` — one cmake -P script tests/evidence/lane_cell/lane_cell.cmake
run with `-DCASE=ac01..ac06` over `$<TARGET_FILE:mg_evidence>` and planted fixtures in tests/evidence/lane_cell/fixtures/
(PASS_REGULAR_EXPRESSION "lane cell ac0N: OK"), registered in tests/evidence/CMakeLists.txt by one `foreach`.

**Target Platform**: Windows x64 of record; Linux/macOS development builds

**Project Type**: CLI tooling (research evidence tool)

**Performance Goals**: each step reads one lane folder of up to 400 cells in well under the 300 s test timeout

**Constraints**: create-only outcome records; refusals write nothing; no program, environment variable, credential or
network; records hold labels, codes, counts and hashes only (FR-010); zero outbound connections in tests

**Scale/Scope**: one source file (~450 lines), one test script, fixtures, append-only list edits

**Shared with**: sibling experiment-runner ids MG-1322/1323/1324/1326/1341/1350/1351/1352/1354 append commands to
tools/evidence/commands.cpp and commands.h, sources to tools/evidence/CMakeLists.txt and tests to
tests/evidence/CMakeLists.txt (append-only lines). MG-1220 owns lane_switch.cpp and the `lane_cell/1` cell schema
(read here, not changed); MG-2092/MG-1325 own attempt_ledger.{h,cpp} (called, not changed). This feature owns
`tools/evidence/lane_cell.cpp`, the `lane-cell` command group, schemas `mg.evidence.lane_outcome/1`,
`mg.evidence.lane_keys/1`, `mg.evidence.key_fence/1`, and `tests/evidence/lane_cell/`.

## Constitution Check

- I Native toolchains: C++/CMake; no new Python. PASS
- II Local-first, offline, deterministic: no network, no program start; time only from `--now` or `run::utcNow`;
  mg_evidence links no Qt or network library (`governance.r7_evidence_no_qt`). PASS
- III Safe optional integrations: never sends, never resends; a rerun is a written specification the operator's driver
  runs; a 429 never switches keys; no silent key switch (every rerun names its key and is logged). PASS
- V Proportionate verification: six planted cases, one per AC, with planted faults for each fail text. PASS
- VI Honest claims: mock records labelled; zero-token refusals recorded as operational, not study failures. PASS
- VII Privacy: failure messages read only for billing phrases; no message, request id, key value or path written. PASS

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1353-mg-1353-privacy-provider-experiment-runner-mg-evidence-system-persis/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/lane-cell.md
└── checklists/requirements.md, checklists/lane-cell.md
```

### Source Code (repository root)

```text
tools/evidence/lane_cell.cpp                       # lane-cell record|resume|rerun|streak-clear|fence|fence-check
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # shared lists, append only
tests/evidence/lane_cell/lane_cell.cmake           # CASE=ac01..ac06, planted lanes
tests/evidence/lane_cell/fixtures/                 # cell, wire logs (mock-made shape), lane-keys.json, key-ring ledgers
tests/evidence/CMakeLists.txt                      # foreach over the six backlog.cap_0067 tests
```

**Structure Decision**: one command file. New CLI names `mg_evidence lane-cell record`, `... resume`, `... rerun`,
`... streak-clear`, `... fence`, `... fence-check`; new schema literals above. The interface index lists no mg_evidence
commands or `mg.evidence.*` schemas today (same finding as MG-1352), so no regeneration is planned; the build agent
re-runs `governance.interface_index` in its targeted set to confirm.

## Splits

- None planned. Changing the key ring's ledger itself (removing a fenced key there) stays the operator's existing
  `studio keys remove` step (research R5); a later id may add a ledger-side fence flag if research asks for it.

## Complexity Tracking

None.
