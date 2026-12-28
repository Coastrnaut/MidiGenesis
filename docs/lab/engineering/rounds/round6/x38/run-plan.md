# X38 corpus regeneration: run plan (engineering, 2026-12-07)

Owner approvals (lead session, 2026-12-07): up to 80 USD charged to research's Evidence 500 USD share (`--share research`); owner approval 4A, given directly in the engineering session on 2026-12-08 ("Approve both"), relayed by the PM; for the
MG-286, MG-375 and MG-642 Claude arms, same prompts and parameters, hard stop at the cap; registered deviation
docs/lab/paper/deviations.md item 23 (commit 6d4cc7969). MG-201 was restored byte-exact and is not rerun.
Authoritative spec: out/research-tools/regeneration-spec.md and corpus-loss-map.md (research lead).

This is a new sample on today's build and today's model, not the record. Nothing here replaces or overwrites the old
census, X8 or taxonomy.

## Build and binaries
- Source: branch run/x38-regen at main 6d4cc7969f082dd02ec540759aef3dcf92aa0dd2, preset agent-ninja-release (Ninja, MSVC).
- Compiler: MSVC cl 19.51.36260.0 (toolset 14.51.36231, Visual Studio 18 Community, Hostx64/x64), from
  build/windows-msvc-ninja/CMakeFiles/4.4.0/CMakeCXXCompiler.cmake.
- Binaries run from a copy outside the build tree: C:\GIT\MidiGenesis\out\x38-bin\6d4cc7969\ (mg_qt_tests.exe for
  `real_validation`, midigenesis.exe for the diagnostics recompute), with sha256 of each copied binary in
  bin-manifest.sha256 in that folder and in every run folder's run-meta.json.

## Fixed parameters (all sources)
- Prompts: docs/lab/engineering/protocol/prompts/tuning.json (30 development prompts P001-P030). No holdout prompt.
  The harness loads the tuning file only (PromptMode::Development).
- Local model: qwen/qwen3.8-27b Q4_K_M in LM Studio at 127.0.0.1:1234, loaded_context_length 66048 (checked read-only
  with GET /api/v0/models before each source; LM Studio settings are never changed).
- Claude: claude-opus-5-5 (the model id returned per call is recorded from the provider answer).
- Engine fallback off (`checkPlan`, comparative_benchmark.cpp). One sample per cell.
- Turn structure: `bench::generateRealArm`, maxRepairs 2, full compiler diagnostics (at most 20 formatted errors) plus
  "Answer again with the complete corrected MGL 1 document only"; tool arms run `mgl_check` and `mgl_engines` in a tool
  loop of at most 6 iterations per attempt; a tool-loop failure ends the cell. This is the harness structure, not the
  product's one-repair structure (llm_song_plan.cpp), and is used for comparability with the record.

## What each run folder records
- cells.jsonl (per cell: arm, prompt, seed, status, error with code and position, repairs, requests, tool calls,
  tokens, stop reasons per request, model as returned, mgl_sha256, midi_sha256 (MIDI export version of this build),
  usd), mgl/ (accepted plans), result.json per invocation (kept as result-<subrun>.json).
- wire.jsonl: a dispatch and a result line per send with max_tokens per call, usage, stop reason, timing (no content).
- checkpoint.jsonl: every answer in full (text, tool calls, stop reason, usage, model, request id), keyed
  cell#ordinal with the request hash. This is where every rejected attempt's text lives.
- attempts.jsonl (written after the run, run step, no provider): for every answered direct-arm attempt its extracted
  MGL, sha256 and the diagnostics recomputed offline with midigenesis.exe `mgl validate` and `mgl compile --seed S`.
  Caveat stated up front: the CLI compiles with engine fallback on and announces fallbacks, while the harness repair turn
  used engine fallback off; the recompute lists the CLI errors and the announced fallbacks (each a refusal the harness
  counted as an error). The exact repair-turn text is reproducible from the checkpoint answer with this build.
  Every such field is labelled "recomputed offline" per attempt. The harness cannot save the in-loop diagnostics
  directly without a code change: they exist only inside the next request's user turn (direct arms) or tool result
  (tool arms), and the checkpoint keeps answers and request hashes, the wire log no content.
- run-meta.json: build commit, compiler version, binary hashes, LM Studio model state as read, command lines, UTC
  start/end, wall time.
- MANIFEST.sha256: sha256 of every file in the source folder, written at the end; the folder is then copied to
  C:\GIT\MidiGenesis-out\x38\<source>\ at once (local copy; the lead commits and pushes in that repo).
- Kept songs (.mid, .mgproj, .mgl, index.csv) under <run folder>/songs/ (--songs-root).

## Sources, cells and commands

### 1. MG-286 local arms (Phase A, 0 USD)
Cell grid as recorded (spec section 1): seed 2026 P001-P030, seed 7 P001-P025, seed 99 P001-P004, for each of
`local-llm` and `local-llm-tools` (59 cells each, 118 in all). max_tokens 8192 per request (bench default; the census
records 8192 for every MG-286 local call), timeout 900 s, repairs 2, tool iterations 6.
One folder per arm, one sub-run per seed (the bench loop is prompt-major, so the grid needs one invocation per seed):
```
RUN=C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/regen-<UTC>-<arm>
mg_qt_tests.exe real_validation bench --provider local --arms <arm> --seeds <S> --prompts <N> \
  --out $RUN/seed-<S> --checkpoint $RUN/seed-<S>/checkpoint.jsonl --repo <slot> \
  --songs-root $RUN/songs --experiment x38-mg286 --timeout 900
```
(S, N) = (2026, 30), (7, 25), (99, 4). Expected requests: the record had 399 local calls for 118 cells; worst case
59 x 3 = 177 (local-llm) and 59 x 3 x 6 = 1062 (local-llm-tools). Cost 0 USD. Wall time: measured on the first sub-run.

### 2. MG-375 local runs at context 66048 (Phase A, 0 USD)
`real_validation fullsong --provider local --variant plan_only|tool_use --windows all` (140 study windows), max_tokens
8192 (fullsong local default; census records 8192 for every MG-375 local call), repairs 2, critique 1 (fullsong default
at the record's commit df6fd00ae and today), workers 1, timeout 900, no --rich-tools and no --check-draft (they did not
exist when the Qwen runs were made; added in cb7a46567 afterwards).
```
RUN=C:/GIT/MidiGenesis/.autonomy/evidence/MG-375/regen-<UTC>-qwen-ctx66048-<variant>
mg_qt_tests.exe real_validation fullsong --provider local --variant <variant> --windows all --out $RUN \
  --work $RUN/work --checkpoint $RUN/checkpoint.jsonl --songs-root $RUN/songs --experiment x38-mg375 --timeout 900
```
Record: 180 (plan_only) and 372 (tool_use) requests. The 8192-context variant (record 188 calls) needs an LM Studio
reload: not done by this run; the lead asks the owner. The two short 16:30 runs (real-claude-20261201T1630Z, 40 calls;
real-qwen-20261201T1630Z, 24 calls) are dropped from the regeneration, Claude side included (lead, 2026-12-07): research
confirmed no committed record of their window selection. E13's call census uses the full runs only, as covered by the
X38 deviation.

### 3. MG-642 real song (Phase B)
`real_validation production` builds a Claude lane and a Qwen lane in one campaign (S0-S8); it cannot run the local
stages without the Claude lane, so it waits for Phase B. Then:

**Warning (2026-12-25, MG-4538): the second command starts a paid run. It is a record of 2026-12-08; do not copy it.**

```
mg_qt_tests.exe real_validation production --share research --cap <remaining> --dry-run yes ...   (preflight first)
mg_qt_tests.exe real_validation production --share research --cap <remaining> --out $RUN --work $RUN/work ...
```
Record: 14 stages, 10 calls, Claude 0.93228 USD. E48 stage 2's stored-critique manifest must be rebuilt (deviation).

### 4. MG-286 Claude arms (Phase B)
`claude-direct-mgl` (seed 2026 P001-P030, seed 7 P001-P026: 56 cells) then `claude-tools` (seed 2026 P001-P030, seed 7
P001-P025: 55 cells); effort low, max_tokens 8192 (ledger: "max_tokens 8192, 2 repairs"), A4 refinement on (offline,
no request). Command as section 1 with `--provider claude --share research --cap <remaining> --effort low`, preceded
by `--dry-run yes` per sub-run. Record: 334 requests, 13.016352 USD for both arms.

### 5. MG-375 Claude runs (Phase B, lowest priority)
Effort low full 140 windows plan_only and tool_use (record 393 calls, 14.768592 USD;
max_tokens 4096 inferred from the census's 435 calls at 4096), effort medium with --rich-tools yes --check-draft yes
(record 627 calls, 32.479964 USD; max_tokens 8192 inferred) last. The effort-medium pair alone exceeds the 80 USD
remainder only if the price moved; the dry run decides.

## Run requirements (research, 2026-12-08)
Phase B may start before the freeze on main at or after 17c4a82bd: deviations.md item 23 (6d4cc7969) covers the whole cell grid, Qwen arms included, and allows a later build and model snapshot. Every run manifest records the generating commit and the full compiler version. Each run folder is copied off-tree (MidiGenesis-out) with its sha256 manifest the same day (item 23's prevention clause).

Checks before each Phase B source (research, 2026-12-08): the 80 USD cap is cumulative across MG-286, MG-642 and MG-375 (each --cap is 80 minus the X38 spend so far); every cell records the regeneration-spec section 1 "Must record" fields (text and repair diagnostics of every rejected attempt, max_tokens per call, stop reason, model id as returned, tool calls by name, build commit and compiler version), checked on the first cell before the rest run; each run's census is committed the day it lands.

## Claude cost (Phase B)
Worst cases from `--dry-run yes` (chore C33 price table) are filled in below before Phase B; the record's actual spend
was 13.02 (MG-286), 0.93 (MG-642), 47.25 (MG-375) USD = 61.20 USD. Combined hard cap 80 USD. A source whose dry-run
worst case would cross the remaining cap is not started.
These 80 USD count against research's Evidence 500 share, so that share's remaining allowance for the paid supplement is 500 minus the X38 actual spend. The supplement registration states the figure.

Share: research (owner 4A, 2026-12-08). --cap is the remaining X38 allowance: 80 USD minus the X38 spend already committed in the shared spend ledger, and never more than research's remaining Evidence share. Phase B starts only when the C27 preflight passes, and it must finish before the key-ring hard stop of 2026-12-12 23:59 EST (the owner confirmed on 2026-12-08 that the five keys expire at the provider on 2026-12-13, so the Dec 16 extension was reverted).

## Dry-run worst cases (chore C33, 2026-12-08 01:05 UTC, 0 USD, nothing sent)
`real_validation bench --provider claude --effort low --dry-run yes` (max_tokens 8192, repairs 2, tool iterations 6):
| Sub-run | Cells | Requests worst per cell | Worst USD |
|---|---|---|---|
| claude-direct-mgl seed 2026 P001-P030 | 30 | 3 | 22.357455 |
| claude-direct-mgl seed 7 P001-P026 | 26 | 3 | 19.376520 |
| claude-tools seed 2026 P001-P030 | 30 | 18 | 383.859630 |
| claude-tools seed 7 P001-P025 | 25 | 18 | 319.883670 |
claude-direct-mgl fits the cap (41.73 USD worst); claude-tools does not under the "stop before a source whose dry-run
worst case would cross the remaining cap" rule (the record spent 13.02 USD on both arms together). The per-request wire
guard still refuses any single request that would cross the cap, so a run cannot overspend; whether claude-tools may
start on that per-request guard instead of the per-source worst case is for the lead and owner to decide.

## Phase A progress
- Binaries: C:\GIT\MidiGenesis\out\x38-bin\6d4cc7969 (mg_qt_tests.exe sha256 ef9541f2..., midigenesis.exe a902d2ae...,
  Qt 6.11.1 msvc2022_64 DLLs and tls/platform plugins copied beside them; bin-manifest.sha256).
- MG-286 local-llm started 2026-12-08T01:10:22Z (.autonomy/evidence/MG-286/regen-20261208T011022Z-local-llm). First
  request: 8192 max_tokens, 131 s, cap stop with 8128 reasoning tokens (the record had 327 local cap stops).
- Run scripts: run_mg286_local.sh, run_mg375_local.sh, finalize.sh (bash) and attempts.py (offline recompute) in
  C:\GIT\MidiGenesis\out\x38-tools; copies of the bash scripts are committed beside this plan at the end of Phase A.

## Phase B spend rule for claude-tools (lead decision, 2026-12-08; the lead's pre-check, not an owner rule)
The owner's rule is "hard stop at the cap", enforced by the per-request wire guard. On top of it:
1. claude-direct-mgl runs under the per-source dry-run worst-case check (41.73 USD fits).
2. claude-tools runs on the per-request wire guard (the cap is never crossed) plus a spend projection. After the first
   10 cells and every 10 cells after that: projection = spent / cells done x 55. If spent so far plus the projection
   would exceed (remaining cap - 15 USD reserved for MG-642 and MG-375), the arm stops cleanly at that cell boundary and
   is reported. Never mid-cell; an uncertain request is never resent.
   Mechanism (no code change): the arm runs in invocations of 10 cells into the same sub-run folder, `--prompts 10`,
   then 20, then 30 for seed 2026 and 10, 20, 25 for seed 7. The bench skips cells already in cells.jsonl, and the
   checkpoint replays saved answers, so each invocation adds exactly the next 10 cells. The projection is computed from
   cells.jsonl usd between invocations.
3. A stopped arm is recorded as partial (the cells done are listed), never padded.

## Phase A results so far (2026-12-08 01:55 EST)
- MG-286 local-llm: done. 59/59 cells, 33 accepted / 26 failed (record 46/13); 157 calls, all max_tokens 8192, 90 cap
  stops, model qwen/qwen3.8-27b; wall 4 h 38 min (2026-12-08T01:10:23Z-05:48:21Z). Folder
  .autonomy/evidence/MG-286/regen-20261208T011022Z-local-llm, MANIFEST.sha256 sha256
  cb8bd0b6da1eef522be15523b3b5384e37c5b50ebda98c23d0f030d530291ecb (175 files), verified copy in
  C:\GIT\MidiGenesis-out\x38\MG-286\regen-20261208T011022Z-local-llm.
- MG-286 local-llm-tools: running since 2026-12-08T05:48:36Z in
  .autonomy/evidence/MG-286/regen-20261208T054836Z-local-llm-tools (22 cells of seed 2026 done, 4 accepted, at 06:55Z).
- Remaining Phase A: finalize local-llm-tools (`finalize.sh <run> MG-286`), then MG-375 Qwen ctx66048
  (`run_mg375_local.sh plan_only <UTC>`, then tool_use; `finalize.sh <run> MG-375`).
- The run scripts (bash) are committed beside this plan; attempts.py (offline recompute) stays in
  C:\GIT\MidiGenesis\out\x38-tools (run-only Python, not repo tooling).
- MG-286 local-llm-tools: done 2026-12-08T08:34:52Z. 59/59 cells, 14 accepted / 45 failed (record 28/31): 30
  response.truncated, 15 tool.loop_limit; 228 calls, all max_tokens 8192, 30 cap stops, 478 tool calls; wall 2 h 46 min.
  MANIFEST.sha256 sha256 82d138a53a0b6986eca32cd70845d49bd4b4ae8cf1726ad7cde43a5a86ab48e7 (99 files), verified copy in
  C:\GIT\MidiGenesis-out\x38\MG-286\regen-20261208T054836Z-local-llm-tools. MG-375 Qwen runs not started.
- Lead note 2026-12-08T08:38Z: a stale lead chain ran finalize.sh a second time on MG-286 local-llm-tools at 08:36Z.
  It recomputed the offline diagnostics (seed-*/attempts.jsonl, rewritten), rewrote run-meta.json and MANIFEST.sha256,
  and re-copied the folder. cells, wire, checkpoint, results, MGL and songs are unchanged. The manifest now has sha256
  3737d66588f26ecd3481facc71ecbd3cbffd26b7caf7da3c3a15c602fff220c4 (99 files), and the source and the off-tree copy both
  verify against it; the 82d138... value above is superseded. The same chain also started a duplicate MG-375 plan_only
  run (regen-20261208T083626Z-qwen-ctx66048-plan_only). It was stopped within a minute, is marked ABORTED.txt, and is
  not a sample. The real MG-375 runs are regen-20261208T083609Z-qwen-ctx66048-plan_only, then tool_use (lead chain375.sh).
