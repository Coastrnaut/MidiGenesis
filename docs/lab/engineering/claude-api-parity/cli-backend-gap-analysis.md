# Experiment backends: Claude API and Claude Code CLI (gap analysis)

Owner request, about 17:00 EST on 2026-12-11, verbatim: "no i want to be able to execute my experiments with either claude api
like we have been, or add new support to execute them with claude code cli when we run out of spending credits."

This replaces the first framing of the same day, in-app feature parity. Goal: every paid experiment path runs the same
cells through one of two backends:

- **`api`**: the Claude Messages API, as now.
- **`cli`** (new): Claude Code headless (`claude -p`), signed in with the subscription.

Each cell records which backend ran it. This document is analysis only: no code, no MG ids, nothing gated. Part 3
proposes features for engineering. Part 4 lists the owner questions, because some rules would have to be relaxed first.

Sources:

- The code at origin/main 69bdf1c16.
- The claude-api skill (current API facts).
- Claude Code CLI behaviour from the author's knowledge only. No web pages were fetched, and no local copy of the Claude
  Code docs was found.

Every CLI flag below marked **(verify)** must be checked against `claude --help` of the installed version. Feature A1 does
that check and records it. Nothing else in this document depends on an unchecked flag.

## 1. Experiment paths that call a provider today

| Path | Where | What calls the model |
|---|---|---|
| `mg_real_run fullsong` (MG-375 variants plan_only / tool_use; GEN T arm `--tool-subset gen-t`) | `tests/tools/real_validation.cpp:2861` (`cmdFullSong`) | the provider chain from `makeChain` (`:1653-1680`); plan_only = one request per window; tool_use = in-process MG-174 loop over `windowTools` (`:2034`) |
| `mg_real_run aisong` (MG-607; lane O / P1 / P2 / P5 drivers) | `:3946`; role loops at `:4223` (in memory) and `:4228` (durable MG-494) | MG-593 plan request, then the MG-218 coordinator; each role runs a MG-611 tool loop through the `ToolLoopRunner` seam (`include/midigenesis/orchestration/role_tool_session.h:35`) |
| `mg_real_run production` (MG-642 stages S0-S8) | `:5489` | one stage request at a time; a stage reply cut at the output limit is refused (header `:11-12`) |
| `mg_real_run bench` (MG-286 real arms) | `:3353` | comparative benchmark arms, matched budgets, `--effort` (`:74`) |
| `mg_real_run resume` / `resolve` (MG-494) | `:1720`, `:1893`; loop at `:1831` | durable curated tool loop; `resolve` is the person's decision on an unknown turn |
| `mg_real_run connect` (MG-607) | `:3664` | Models API list, newest Opus, derived parameters (API only) |
| Lane drivers | `docs/lab/engineering/runs/o-run.sh:72` (`COMMON=... --provider claude --model claude-opus-5-5 ... --keys key-5 --effort high --timeout 600 --seed $s`), `p1/p2/p5-protocol.md` | shell loops over `*-order.txt` rows (row, pair, brief_id, seed, arm); spend refusal handling is in the comment at `o-run.sh:11` |
| `scripts/experiments/` | `run_experiment.py`, `studio.py`, `evidence.py:1421` | **no live provider**. They drive the offline studio CLIs and `mg_evidence`. `evidence.py` only builds, copies and hashes `mg_real_run` as a freeze tool (`FREEZE_TOOLS`). |
| studio provider commands | `src/cli/studio/studio_provider.h:1-10`, `src/mcp/studio/studio_roles.cpp:1-11` | **mock and replay only**; Claude and local providers are refused (`studio.provider.unavailable_in_cli`) |
| `mg_evidence` | `tools/evidence/**` | **no provider calls** (analysis of recorded runs) |
| The MCP tool loop | `src/ai/provider/toolloop.cpp:107-208`, `include/midigenesis/ai/toolloop.h:66-81`; registry tools projected by `src/mcp/tools/role_tools.cpp` | runs inside `mg_real_run`: the tools are in-process `ClientTool` handlers bound to a snapshot. They are not served by `midigenesis_mcp`. |

So the CLI backend has to plug into `mg_real_run` and its lane drivers. The studio, `mg_evidence` and
`scripts/experiments/` need only a backend label carried through (Group D).

### How the API backend works (the reference behaviour)

- **One chain per run.** The chain is: validation, audit, privacy, budget, consent, then the key-ring layer. The
  `WireGuard` sits directly around the adapter (`real_validation.cpp:1670-1671`). Before every send it writes a dispatch
  line with the request's worst-case cost and checks the share and combined caps. After the send it writes a result
  line. It stops the run after any failure (header `:17-22`).
- **The adapter.** It sends model, max_tokens, system, messages, strict tools and `output_config.effort`/`format`, with
  no temperature (`src/qt/claude.cpp:54-89`). It parses `stop_reason`, usage (including cache tokens) and refusals
  (`:91-144`), and maps HTTP and billing errors to typed failures (`:146-187`), including `SpendLimit`.
- **Checkpoint.** With `--checkpoint`, every answer is saved before the run goes on. A request that was dispatched but
  has no saved answer is never resent (`real.uncertain`, header `:49-51`).
- **Key mapping.** Keys are mapped per lane, and a spend refusal on a lane's last key stops that lane (CLAUDE.md, "Paid
  key switching").

## 2. What the CLI backend needs, path by path

Columns:

- **API today**: the reference behaviour.
- **CLI design**: what the CLI backend has to do to match it.
- **Gap**: what does not exist yet.
- **Cannot match**: recorded on every CLI cell.

### 2.1 Cell definition, prompts and tool set

| Item | API today | CLI design | Gap | Cannot match (recorded) |
|---|---|---|---|---|
| Cell (row, brief, seed, settings, order) | driver row, then `mg_real_run` options (`o-run.sh:72`) | the same driver row and options plus `--backend cli`. The engine seed (MGL compile) does not depend on the backend. | no `--backend` option (`optionNames`, `real_validation.h`) | none |
| System prompt | `req.system`, sent as `system` (`claude.cpp:72`) | `--system-prompt <text>` **(verify: it replaces the default in print mode)**. Write the text to a file and pass that file **(verify `--system-prompt-file`)** so the bytes are hashed the same way. | no CLI request builder | Claude Code may still add its own tool and environment instructions; record `system_prompt: replaced_best_effort` |
| Conversation turns | `turns` become `messages` | first user turn on stdin. Multi-turn repair asks (MG-593 repair, aisong repairs) continue the same CLI session (`--resume <session_id>`, **verify**) or flatten the earlier turns into one prompt. | none of this exists | the turn structure is not byte-identical; record `turns: resumed` or `turns: flattened` |
| Tool set (role tools, `windowTools`, GEN T arm) | strict `ClientTool`s, at most 20 per request (`toolloop.h:21`) | a per-loop **tool bridge** MCP server (Group B), passed with `--mcp-config <file> --strict-mcp-config`. `--allowedTools` names exactly `mcp__mgcell__<tool>` for each offered tool. Built-in tools are switched off (`--tools ""` or `--disallowedTools Bash,Read,Write,Edit,Glob,Grep,WebFetch,WebSearch,Task,...`, **verify**). The bridge serves the same names, descriptions and projected schemas, byte for byte. | no bridge, no CLI census | `strict: true` is not enforced by the CLI (MCP tools are not strict). The parent still validates every input against the schema (`toolloop.cpp:159`), as now. |
| No shell, file or network tools | the registry has none (`role_tools.h:1-13`) | built-in tools off; the run's working directory is an empty temp folder outside the repo; never `out/r6-holdout` | not enforced for an external program | none if enforced; the argv and env of each cell are recorded |
| Project and user context | none | run outside the repo so the project CLAUDE.md, project memory and project settings do not load; restrict setting sources (**verify `--setting-sources`**) | none | user-level settings, CLAUDE.md or hooks may still load if they cannot be switched off; record what loaded (owner question 8) |

### 2.2 Model, effort and limits

| Item | API today | CLI design | Gap | Cannot match (recorded) |
|---|---|---|---|---|
| Model | `--model claude-opus-5-5`, pinned by the wire guard (`pinRefuses`, `:557`) | `--model claude-opus-5-5` (the full id, never an alias). Take the model from the stream's `system/init` event and each `assistant.message.model`, and refuse the cell when it differs (`cli.model_swap`, the CLI version of `auth.provider_swap`). | no parser | none when the id matches |
| Effort | `output_config.effort` (`claude.cpp:84`), `--effort high` in lanes | pass it if the installed CLI has an effort control (**verify** a flag or setting); otherwise record `effort: not_controlled` | unknown support | possibly effort; thinking depth is the CLI's own choice |
| Sampling | no temperature, top_p or top_k (API 2026-10-21; `claude.cpp:86`) | none | none | `sampling: not_controlled` on both backends; recorded on every CLI cell as the owner asked |
| Output limit | `max_tokens` per request (`--role-max-tokens 4096`, `--session-output-tokens 65536`) | output cap through the env setting the CLI documents (**verify `CLAUDE_CODE_MAX_OUTPUT_TOKENS`**); session output total summed from usage and enforced by stopping the process | no CLI cap | per-request `max_tokens` may be approximate; record the value used |
| Turn limit | `ToolLoopOptions::maxIterations` (`toolloop.h:67`), `--role-tool-turns` | `--max-turns N` per loop | none | the CLI counts turns its own way; record `turns_counted_by: cli` |
| stop_reason | `parseStopReason` (`claude.cpp:120-121`), refusal (`:132-141`), truncation as a typed failure | map the final `result` event: `subtype` success becomes `end_turn` (or `max_tokens` when the last assistant message says so); `error_max_turns` becomes a limit reached (`tool.loop_limit` semantics); `error_during_execution` or `is_error` becomes a typed failure; a usage-limit message becomes `cli.usage_limit` (section 2.4). Take each assistant message's `stop_reason` from the stream. | no mapping | `pause_turn` and refusal categories may not appear; record when a value is inferred |
| Final turn without tools (MG-1101) | one extra request with no tools (`toolloop.cpp:210`) | `--resume <session>` with the bridge tools disallowed | not built | record `final_turn: resumed_without_tools` |

### 2.3 Usage, cost, caps and timeouts

| Item | API today | CLI design | Gap | Cannot match (recorded) |
|---|---|---|---|---|
| Usage per request | `usage` with cache read/write (`claude.cpp:122-129`), summed per loop (`toolloop.cpp:97-105`) | from the stream-json `assistant` and `result` events' `usage` (**verify fields**) | no parser | usage is CLI-reported and may include the CLI's own overhead (its system prompt, tool definitions) |
| Cost | the official price table (`claudePrice`, `:259`) times usage; spend file and key ring | log the result's `total_cost_usd` as `cost_estimate_usd` with the label "estimate: subscription use, not billed per token" plus the API-price recomputation from usage. **Never** charge the key ring or the share spend files. A separate `cli-usage.jsonl` ledger per lane. | no ledger | dollar cost is not a real charge; record `cost_basis: estimate_subscription` |
| Per-cell cap | worst-case check before each send against `--cap` and `--allowance-usd` (header `:6-12`) | per-cell bounds the CLI can honour: max turns, output cap, wall-clock timeout, and an estimated-USD ceiling checked after each streamed message (the process is killed when it is passed). Dry run prices by turn bound times output cap. | none | a cap checked after a message, not before a send: the overshoot is at most one message; recorded |
| Timeout | `--timeout` per request (`:1652`), stream idle timeout | wall-clock timeout per process plus an idle timeout on stdout; kill only our own child PID | none | none |
| Cancellation | `cancel()` / `shouldCancel` (`claude.cpp:217`, `:228`) | kill the child process tree we started; the cell becomes response-incomplete | none | none |

### 2.4 Resume, no resend, backend switching

| Item | API today | CLI design | Gap | Cannot match (recorded) |
|---|---|---|---|---|
| No automatic resend | dispatch-without-result means `real.uncertain`, never resent (header `:49-51`) | a CLI process that started and ended with no `result` event is `cli.uncertain`. It is never restarted automatically; the person decides through `resolve`. | none | none |
| Checkpoint and resume | answers saved per request; a restart replays them | save each completed CLI loop's result (final text, tool log, usage, session id) as one checkpoint unit. Within a loop the CLI is **not** turn-replayable: an interrupted loop reruns only by the person's decision, as a new attempt. | none | resume granularity is per loop, not per turn; recorded |
| Durable role loops (MG-494, `durable_role_loops.h`) | every turn journaled; a resumed run replays turns | bridge tool calls go through the journal's `beforeTool`/`afterTool`. Provider turns are recorded from the stream as they arrive, marked `replayable: false`. | none | turn replay is not possible |
| Spend refusal | stop at once; the refused cell reruns as the same cell on a later approved key (CLAUDE.md, key switching; `o-run.sh:11`) | a lane may continue on `cli` only by an **announced** switch: a `backend_switch` line in the lane log and wire log, a `backend-switched.txt` marker naming lane, time and reason, and the refused cell rerun as the same cell, `attempt 2`, `backend cli`, keeping the attempt-1 log. Never inside `mg_real_run` on its own. | none | none |
| Subscription usage limit | n/a | a CLI usage-limit message stops the CLI lane (`cli.usage_limit`), like a spend refusal; no switch back to the API without an announced switch | none | none |

### 2.5 Outputs and labelling

| Item | API today | CLI design | Gap | Cannot match (recorded) |
|---|---|---|---|---|
| MIDI and hashes | `songs/*.mid` + `.mgl` + `index.csv` with sha256 (`:1094-1143`); `--keep-copy` with a verify pass (`:75-77`) | the same writer, which does not depend on the backend; `index.csv` gains a `backend` column (new version of the index schema, stated) | column missing | none: the same answers give the same MIDI bytes (parity test C4) |
| Mock labelling | `mock: true` records; mocks are never evidence (`:1499`, `:3675`) | a fake `claude` executable is a mock: `mock: true`, `backend: cli`, never real | none | none |
| Per-cell record | `provider`, `model`, `transport_spy`, `authorization` | adds `backend` (`api` or `cli`), `cli_version`, `cli_binary_sha256`, `auth_mode`, the argv with prompts replaced by hashes, and the `cli_divergences` block (all the "cannot match" items above) | none | n/a |
| Freeze | `mg_real_run` hashed at the freeze (`evidence.py:1421`) | record the `claude` binary's path, version and sha256 per run; turn auto-update off for the run (**verify** the env or setting) | none | the CLI is not built at the freeze commit |

### 2.6 Auth safety (applies to every CLI cell)

- **Never pass `--bare`.** It forces API-key auth. A repo check (D4) refuses the string in the CLI argv builder.
- **Before each run**, refuse to start when `ANTHROPIC_API_KEY` is set in the environment (`cli.api_key_env`). Also
  refuse on `ANTHROPIC_AUTH_TOKEN`, a custom `ANTHROPIC_BASE_URL`, or `CLAUDE_CODE_USE_BEDROCK` / `_VERTEX`. Write an
  auth-mode line naming which variables were checked; it never holds a value.
- **The child environment** is built from an allow-list. Key variables are never copied into it.
- **Never read or print** any key or credential file (Claude Code's own credential store included). The auth mode comes
  from the CLI's own status output if the installed version has one **(verify)**. Otherwise it is logged as
  "subscription (no API-key variables set)".
- **Turn off nonessential traffic** in the child environment (**verify `CLAUDE_CODE_DISABLE_NONESSENTIAL_TRAFFIC=1`**).
  Turn off session persistence if the installed version allows it (**verify `--no-session-persistence`**). Otherwise
  record where the CLI stores the transcript (owner question 7).

### 2.7 Carried over from the first framing (the shared tool loop needs these on the API backend too)

- **Thinking blocks are dropped.** `parseMessagesResponse` ignores `thinking` blocks (`claude.cpp:116`), the stream
  ignores `thinking_delta` and `signature_delta` (`stream.cpp:166`), and the loop rebuilds the assistant turn as text plus
  tool_use (`toolloop.cpp:118`). Claude Opus 5.5 always thinks, and its thinking blocks are tied to the conversation.
  Assistant turns sent back without them can fail preserved thinking's history-editing check, or lose the reasoning.
  This is an API-backend correctness item for the shared loop: send the assistant content back unchanged.
- **No prompt caching.** No `cache_control` exists anywhere in `src/`. The loops resend the same system prompt and tools
  every turn. Caching would cut API cost per cell. The CLI caches on its own; record this as a divergence.
- **Refusals and timeouts.** A refusal ends the loop with no fallback (`claude.cpp:132-141`). That is correct under "no
  silent switch"; leave it unchanged. Server-side `fallbacks` would be a silent model switch, so it is not proposed.

These items are listed for completeness. Only the first one is a feature here (B5), because the two backends cannot be
compared fairly while the API loop drops the model's reasoning between tool turns.

## 3. Proposed features (groups of about 5, files disjoint between groups)

Rules for every acceptance test: it runs offline on a fake `claude` executable (`tests/tools/fake_claude_cli.cpp`, which
replays recorded stream-json fixtures and records its argv and env) or on recorded JSON. A fake or mock never counts as
a real run: its records carry `mock: true`. Sizes are lead estimates; nothing is over 3 h.

Order: A first (the contracts the others use). B and D can start once A's interfaces are fixed. C needs A and B.

### Group A: CLI process adapter

Files: `include/midigenesis/qt/claude_cli.h`, `src/qt/claude_cli.cpp`, `src/qt/claude_cli_stream.cpp`,
`src/qt/provider_factory.cpp` (CLI entry), `include/midigenesis/ai/provider.h` (`ProviderKind::ClaudeCodeCli`),
`tests/tools/fake_claude_cli.cpp`, `tests/qt/test_claude_cli*.cpp`, `tests/fixtures/claude_cli/`.

| # | Feature | Scope (one sentence) | Offline acceptance test | Size |
|---|---|---|---|---|
| A1 | `cli-fake-and-flags` | Add the fake `claude` executable with recorded stream-json fixtures, and a no-send `claude --help`/`--version` probe that records which **(verify)** flags the installed CLI has. | the fake records argv and env; the probe, run against the fake's help text, reports each flag present or absent; `mock: true` in its output | 2 h |
| A2 | `cli-invoker` | Build the argv (`-p`, `--output-format stream-json`, `--model`, `--max-turns`, system-prompt file, `--strict-mcp-config`, `--mcp-config`, `--allowedTools`, built-in tools off; never `--bare`) and an allow-listed child env, then run it in an empty temp folder with a wall-clock and idle timeout and a kill of our own child only. | against the fake: the argv has no `--bare`; the env has no `ANTHROPIC_*` key variable; the cwd is outside the repo; a hanging fake is killed at the timeout and gives `cli.timeout` | 3 h |
| A3 | `cli-stream-parser` | Parse stream-json into a `StructuredResponse`: text, per-message usage, model id, session id, stop_reason mapping (success, `error_max_turns`, `error_during_execution`, usage limit becoming `cli.usage_limit`), and `total_cost_usd` as `cost_estimate_usd`. | recorded fixtures for each subtype map to the expected stop reason or failure code; a model mismatch gives `cli.model_swap`; truncated JSON gives `cli.uncertain` | 2.5 h |
| A4 | `cli-model-provider` | A single-turn `ModelProvider` (no tools) built only by the provider factory, for plan, stage and judge requests, with cancel and `resetCancel`. | factory-built provider against the fake: a plan_only window answer equals the recorded fixture; `isMock()` follows the fake flag; cancel kills the child | 2.5 h |
| A5 | `cli-auth-preflight` | Before any CLI run, refuse when an API-key or provider-override variable is set, and log the auth mode and CLI version and sha256, never reading a credential file. | with `ANTHROPIC_API_KEY=x` set in the test env the run refuses `cli.api_key_env` and starts no child; with it unset, the auth line names the checked variables and holds no value | 1.5 h |

### Group B: tool loop over the CLI (bridge)

Files: `tests/tools/cli_bridge/bridge_server.cpp`, `tests/tools/cli_bridge/bridge_host.{h,cpp}`,
`tests/tools/cli_bridge/cli_tool_loop.{h,cpp}`, `src/ai/provider/toolloop.cpp` + `src/qt/claude.cpp` +
`src/ai/provider/stream.cpp` (B5 only), `tests/qt/test_cli_bridge*.cpp`.

| # | Feature | Scope (one sentence) | Offline acceptance test | Size |
|---|---|---|---|---|
| B1 | `bridge-mcp-server` | A stdio MCP server (`mg_real_run tool-bridge --pipe NAME`) that answers initialize, `tools/list` and `tools/call` by forwarding to the parent over a local pipe, with no file, shell or network access. | a scripted MCP client: `tools/list` equals the parent's tool definitions byte for byte; a call to an unlisted tool is refused; nothing else is reachable | 2.5 h |
| B2 | `bridge-host` | The parent side: a local-pipe host that runs the offered `ClientTool` handlers with the same schema validation, invalid-input limit, per-turn call limit, result bound and journal hooks (`beforeTool`/`afterTool`) as `runToolLoop`. | the same scripted calls through the host and through `runToolLoop` give identical tool results and events; an invalid input is answered `is_error` and counted | 2.5 h |
| B3 | `cli-tool-loop-runner` | A `ToolLoopRunner` that runs one whole loop as one `claude -p` with the bridge, and turns the stream into a `ToolLoopResult` (log, transcript, usage, iterations, limit reached, final turn by resume without tools). | fake `claude` replaying a recorded 3-turn tool session: the result's log, staged proposals and limit flags match the same session run by the mock through `runToolLoop`; marked `mock: true` | 3 h |
| B4 | `cli-tool-census` | A no-send census that proves the CLI cell is offered the same tool names, descriptions and projected schemas as the API request (for gen-t too), and records the divergences (no `strict`). | census of the API request and of the bridge `tools/list` for every role: digests are equal; a planted extra tool fails | 2 h |
| B5 | `api-thinking-roundtrip` | API backend: keep thinking blocks and the block order of each assistant turn, and send them back unchanged in the tool loop (shared loop). | a recorded API response with thinking + text + tool_use: the next request body holds the same blocks in the same order; old fixtures without thinking give byte-identical bodies | 2.5 h |

### Group C: `mg_real_run` integration

Files: `tests/tools/real_validation.cpp`, `tests/tools/real_validation.h`, `tests/qt/test_real_validation_cli*.cpp`.
One agent works on these one after another, because they share a file.

| # | Feature | Scope (one sentence) | Offline acceptance test | Size |
|---|---|---|---|---|
| C1 | `rv-backend-option` | Add `--backend api|cli` to fullsong, aisong, production and bench (connect, resume and resolve refuse `cli` for now), with a log line and a record field naming the backend, and the `cli_divergences` block on every CLI cell. | `--backend cli --mock yes` against the fake: each cell record has `backend: cli`, the divergence block and `mock: true`; an unknown backend exits 2 | 2.5 h |
| C2 | `rv-cli-dry-run` | `--dry-run yes` for the CLI backend: per-cell bounds (turns, output cap, timeout, estimated USD from API prices) and no child started. | dry run starts zero children (transport spy plus a fake-launch counter both at 0) and prints `run worst_estimate_usd` | 2 h |
| C3 | `rv-cli-caps-ledger` | Per-cell caps (turns, output, wall time, estimated-USD ceiling checked after each streamed message) and a separate `cli-usage.jsonl` ledger labelled "estimate: subscription", never touching the key ring or share spend files. | a fake that streams past the ceiling is killed and recorded `cli.cap`; the spend files' sha256 values are unchanged after a CLI run | 2.5 h |
| C4 | `rv-cli-checkpoint` | Checkpoint per completed CLI loop or request; a child that ended without a result is `cli.uncertain` and never restarted; `resolve` decides. | kill the fake mid-stream, then restart the run: the cell is not resent, it is recorded uncertain, and the other cells continue | 2 h |
| C5 | `rv-midi-parity` | The same song writer and keep-copy for both backends, with a `backend` column in `index.csv` (a new index version) and the parity proof. | the same recorded answers through the mock API adapter and the fake CLI give identical `.mid` and `.mgl` sha256 values; the keep-copy verify passes | 2 h |

### Group D: lanes, experiment pipeline and evidence

Files: `docs/lab/engineering/runs/cli-lane.sh` (new driver template) and `runs/README` text, `scripts/experiments/evidence.py`,
`tools/evidence/` (a new check file), `tools/repo_check/checks/cli_backend.cpp`, `tests/evidence/cli_backend/`.

| # | Feature | Scope (one sentence) | Offline acceptance test | Size |
|---|---|---|---|---|
| D1 | `lane-backend-switch` | A lane driver template where the backend is per cell, with the announced switch after a spend refusal on the lane's last key (`backend_switch` log line, `backend-switched.txt`, the refused cell rerun as the same cell, attempt 2, `--backend cli`). | driver test with a fake `mg_real_run` that returns a spend refusal: the switch line and marker are written before the rerun, the rerun keeps row, brief, seed and settings, and attempt 1's log is kept; without the marker no CLI cell starts | 2.5 h |
| D2 | `evidence-backend-field` | `evidence.py` and the run manifests carry `backend`, `cli_version` and `cli_binary_sha256` per cell, and the freeze-tool hash list records the CLI binary used. | a recorded manifest with CLI cells round-trips; a CLI cell without `cli_version` is refused | 2 h |
| D3 | `evidence-backend-check` | An `mg_evidence` check that every CLI cell has the divergence block and the estimate label, and that API and CLI cells are never pooled in one analysis unless the registry declares backend as a stratum. | recorded runs: mixed pooling without the stratum fails; with it, it passes; a CLI cell missing the label fails | 2.5 h |
| D4 | `repo-check-cli-auth` | An `mg_repo_check` rule that refuses `--bare`, API-key variable names in the CLI child env builder, and any read of known credential paths in the CLI code. | planted fixtures with `--bare` and `ANTHROPIC_API_KEY` in the env builder fail the rule; the clean tree passes | 1.5 h |
| D5 | `cli-runbook` | One plain-English runbook page: how to run a lane on the CLI backend, the auth checks, what the records mean, and what cannot match. | the docs checker's links and the CLI flag names resolve against A1's recorded flag table | 1 h |

Totals: 20 features, about 45 h.

## 4. Owner questions (rules that would need an amendment; not features)

1. **Consumer-account automation.** CLAUDE.md's offline rule bans "unsupported consumer-account automation". Driving
   `claude -p` on the subscription for batch experiments is that kind of automation. It needs an owner amendment before
   any real CLI cell runs. Whether the subscription's terms allow automated batch use is also the owner's call; this
   document makes no claim about it.
2. **Network policy and consent.** The CLI opens its own outbound connections, outside MidiGenesis's endpoint policy,
   guarded transport, consent store and payload gate (MG-139, MG-171, MG-487). The CLI may also send nonessential
   traffic. Does the owner allow an external program to contact Anthropic for experiments, with nonessential traffic
   switched off as far as the CLI allows?
3. **Spend caps.** CLI use is not charged per token and sits outside the key-ring caps. Is a per-cell bound of turns,
   time and estimated USD enough? Or does the owner want a lane-level estimated-USD ceiling too?
4. **Key-switching rule.** CLAUDE.md says a spend refusal on a lane's last key stops that lane. Continuing the lane on
   the CLI (announced, as in D1) changes that rule and needs the owner's words.
5. **Evidence status.** CLI cells use another system prompt and agent loop, possibly without effort control, and with
   the CLI's own caching and thinking. Should they count as a separate arm, as exploratory only, or be poolable with a
   backend stratum? This needs a research ruling. The freeze rule is also affected: the CLI binary is not built at the
   freeze commit and can update itself.
6. **Credentials.** The subscription sign-in is stored by Claude Code, not in the MidiGenesis credential store, and
   MidiGenesis never reads it. Is that acceptable under the secure-credential rule?
7. **Transcripts on disk.** Unless session persistence can be switched off, the CLI keeps prompts and replies in its own
   unencrypted session files. That conflicts with the rule that raw transcripts are opt-in, redacted and encrypted.
8. **User-level context.** User-level settings, CLAUDE.md, memory or hooks on this machine may load into experiment
   runs if the CLI cannot exclude them. The owner's user memory holds MidiGenesis notes, so the experiment model could
   see them. Does the owner accept that, or require a separate OS user or profile for CLI lanes?

## 5. Review notes

- Every **(verify)** flag is checked by A1 before A2 depends on it. If a flag is missing, the matching item moves to the
  record-only "cannot match" list.
- `scripts/experiments/`, the studio and `mg_evidence` keep their offline-only design. They only carry the backend
  label (D2, D3).
- No feature relaxes: no shell, file, network or code tools for the experiment model; changes stay staged proposals;
  offline is the default; no silent fallback or switch; no automatic resend; mocks never count as real models.
