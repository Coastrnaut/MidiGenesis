# MG-607 real provider connect check: runbook

Owner decision 2026-12-02: a spend cap of 10 USD for MG-607, so the hard cumulative Claude cap of the real-validation
tool is **71.711733 USD** (61.711733 USD already charged in `.autonomy/evidence/real-runs-20261201/spend.jsonl` plus 10).
The cap is built into the tool (`--cap` can only lower it); every Claude request's worst case is checked against the
spend file total under a cross-process lock before it is sent, and nothing more is sent after a failure or refusal.

Update 2026-12-03 (MG-642): the owner approved another 20 USD, so the tool's hard cap is now **91.711733 USD**
(`mgrv::kHardCapUsd`); see docs/lab/engineering/rounds/round5/mg642-real-run.md. The MG-607 commands below are unchanged history.

These steps are run by the lead only, from the repository root, with a Release build of `real_validation`
(`cmake --build --preset windows-msvc-release --target real_validation`). The harness itself and its tests send no
real request: the tests use a scripted model list, a scripted adapter and a loopback mock server on a random port.

## What the commands run

- `connect`: the studio's one-step Claude connect (key from `--key-file`, first account only; `GET /v1/models`; newest
  Opus by the provider's line, lifecycle and date; parameters derived from the model's metadata; consent recorded in a
  temporary consent store; settings in a temporary file). The key is stored under a **test-scoped** Credential Manager
  target `MidiGenesis/test/mg-607-connect-<pid>-<ms>` (never the studio's `MidiGenesis/claude-api-key`), deleted at the
  end, and the deletion is verified with a fresh read. No Messages request is sent; the model list request costs
  nothing. Then the studio's local auto-detect against `127.0.0.1:<port of --local-url>` only (embedding models are
  never offered): detected model, loaded context length and derived parameters. `--claude no` or `--local no` skips a part.
- `aisong`: one AI song end to end through the app's core path: brief (saved first) -> LLM plan through the MG-593
  song-session planner (one repair turn at most; the offline planner is never used, a plan failure is recorded as a
  failure of the real path) -> approval (generation plan check, adopt and start the guided durable session) -> generation
  through the MG-218 coordinator with the MG-611 role tool loop on (song tools plus the in-app registry tools; a loop is
  recorded durably on the session's task of the role when the session has one, otherwise in memory, as in the studio;
  the result reports `tool_loops` and `tool_loops_durable`) and the studio's budget of 32 provider calls, shared fairly between the roles, -> approval of every staged
  proposal -> the final song as one version of the temporary workspace. The provider chain is the shared MG-482 chain
  (response isolation/validation, audit, privacy, budget, consent) with the tool's wire guard around the adapter.

## Commands (Qwen first, then Claude)

Set `E=.autonomy/evidence/MG-607` and `RV=build/windows-msvc/Release/mg_qt_tests.exe real_validation` (the real_validation program of the mg_qt_tests test runner). LM Studio must be running
with `qwen/qwen3.8-27b` loaded. Use a scratch directory outside the repository for `--work`.

1. Local detect (no Claude):
   `RV connect --out E/real-local-connect --claude no --local-url http://127.0.0.1:1234`
2. AI song with the local model:
   `RV aisong --provider local --model qwen/qwen3.8-27b --local-url http://127.0.0.1:1234 --out E/real-local-aisong --work <scratch>/aisong-local --checkpoint E/real-local-aisong/checkpoint.jsonl`
3. Claude connect (model list only, no charge):
   `RV connect --out E/real-claude-connect --local no --key-file claude-api.txt`
4. AI song with Claude (use the model selected in step 3 if it has a confirmed price in the tool's table; otherwise the
   tool refuses before sending with `real.price_unknown`):
   `RV aisong --provider claude --model claude-opus-5-5 --key-file claude-api.txt --spend-file .autonomy/evidence/real-runs-20261201/spend.jsonl --cap 71.711733 --out E/real-claude-aisong --work <scratch>/aisong-claude --checkpoint E/real-claude-aisong/checkpoint.jsonl`

Exit codes: 0 done, 2 usage, 3 refused, blocked or real path failed (see `result.json`), 4 tool error. A rerun with the
same `--checkpoint` replays saved answers and never resends a request whose outcome is unknown.

## Evidence that lands in `.autonomy/evidence/MG-607/`

- `real-local-connect/result.json`, `real-claude-connect/result.json`: `mock: false`; Claude: selected model id, display
  name, line, date, derived parameters with their sources, masked key only, consent recorded, credential stored /
  deleted / verified absent, request and page counts; local: detect state, probed URLs, offered model, loaded context,
  derived parameters, models not offered (embedding) with the reason.
- `real-*-aisong/result.json`: `mock: false`; plan status and provenance (provider, kind, model, mock flag, attempts,
  repair turns, tokens, request digests), `real_path` ok or failed, adopted session, per-role provider calls, tool calls
  by tool name, tool loops (durable), proposals staged / approved / refused with merge decisions, tokens, charged USD,
  wall time, final version, score hash, bar / track / note counts and the symbolic metrics summary (no aesthetic
  judgement).
- `real-*-aisong/wire.jsonl`: one dispatch and one result line per request (request id, usage, stop reason, tool names,
  timing, worst case and charge; never content). Claude lines are also appended to the shared spend file.
- `real-*-aisong/checkpoint.jsonl`: saved answers for replay (model output, no credentials).

Mock runs (`--mock yes`, used only by `test_real_validation_connect`) are labelled `mock: true` with a "not a real
model result" note and never count as MG-607 evidence.
