# Claude Code CLI arm: exploratory protocol v1 (draft for PM review)

Status: draft, 2026-12-11. Owner approval of the idea (relayed by the PM, ~16:45 EST, verbatim): "yes, draft the protocol and pilot". Nothing runs until the PM has reviewed this file. This is not H1. H1 waits, per the owner ("no, the next study waits", 16:38 EST).

## 1. Question

Can headless Claude Code (`claude -p`), using MidiGenesis only through its MCP server, produce finished songs from the same briefs the API arms use? What does that cost in turns and usage? This is exploratory: no hypothesis test, no claim of superiority, no pooling with the API arms.

## 2. Briefs

- Source: `docs/lab/paper/exp/briefs.json` (24 frozen seeded briefs, prose and structured forms; RP-029).
- Pilot: the first 8 briefs in file order, prose form only. Fixed before any run, with no picking after seeing output.
- Prompt sent: one fixed task text plus the brief prose. The task text is in `task-prompt.txt` beside this file and is hashed before the first run. It asks for a complete song in the workspace, then says "done". It names no tools and gives no musical hints beyond the brief.

## 3. Command

The command runs from an empty working directory (`out/claude-code-arm/<run>/cell-NN/`), so no CLAUDE.md, project settings or skills load.

```
claude -p "<task text + brief>" \
  --model claude-opus-5-5 \
  --bare --strict-mcp-config --mcp-config mcp-midigenesis.json \
  --tools "" \
  --allowedTools "mcp__midigenesis__*" \
  --permission-mode dontAsk \
  --no-session-persistence \
  --output-format json \
  --max-budget-usd 3
```

- `--tools ""`: no built-in tools at all (no shell, file, web or agent tools).
- `--strict-mcp-config`: only the server in `mcp-midigenesis.json` loads.
- `mcp-midigenesis.json` starts `midigenesis_ws_mcp.exe --workspace <cell workspace dir>` from a copied binary folder. The binary is never run from a slot or gate tree. The lead names the sha and folder; its sha256 is recorded.
- `--permission-mode dontAsk`: any tool outside the allow list is refused, not prompted.
- The MidiGenesis MCP server itself exposes typed musical tools only: no shell, file-system or network tools; projects are addressed by opaque ids.

**Before the first song,** a check with no model call: `claude --version` and the server's `tools/list` through the copied binary. The tool list is saved with its hash. The flag set above is confirmed against `claude -p --help` of the installed version (2.1.332 today).

## 4. What is logged per cell

- `claude --version` and the requested model id.
- The JSON result: `session_id`, `num_turns`, `duration_ms`, `usage` (input, output, cache read and cache write tokens), `total_cost_usd` as reported, `is_error` and `subtype`.
- The served model id, if the JSON or stream reports one. If it reports none, the log says so; served-vs-requested is then unverifiable.
- The MCP server stderr log, and the workspace revision ids before and after.
- `cells.jsonl`: one line per cell (brief id, cell index, start and end time, exit code, outcome class from §6).

## 5. Finished song

A cell is a finished song when the run exits 0 and the workspace holds a committed revision that does both of these:
- compiles with no error diagnostics;
- exports to Standard MIDI with at least the brief's sections and one note-bearing track.

The harness (not the model) exports the final revision with the workspace CLI, to `out/claude-code-arm/<run>/songs/cell-NN.mid`. The `.mgproj` is kept beside it. Songs are never overwritten. `index.csv` records the sha256 of each `.mid` and `.mgproj`. Only hashes and paths are committed; MIDI stays in `out/`.

## 6. Outcome classes

- `finished`
- `no_revision` (the model stopped without committing)
- `invalid` (the revision does not compile or export)
- `limit` (the budget cap or a usage limit was hit)
- `tool_refused` (it tried a tool outside the allow list)
- `cli_error`

## 7. Comparability limits (stated in every write-up)

- There is no temperature, seed or sampling control. Reruns are not reproducible, and seeds mean nothing here.
- Claude Code adds its own system prompt and agent loop. The API arms use the product's prompts, plan grammar, repair turns and caps.
- The tool surface is the MCP server's tools, not the in-app per-role subsets (at most 20 tools, propose-only).
- Usage is billed against the plan's weekly limit, not an API key. Reported cost figures are Claude Code's own estimate, not provider billing.
- The model version can change under the alias. The id is pinned in the command, and the served id is logged when available.
- Results never pool with the frozen or API arms, never count as evidence for H1, and are labelled Exploratory.

## 8. Stop rules

Stop the cell:
- at the `--max-budget-usd 3` cap;
- after 30 minutes of wall time;
- on any tool refusal (logged, cell recorded as `tool_refused`).

Stop the pilot:
- after 8 cells;
- at the first usage-limit refusal (no retry on another account or key);
- if the plan's weekly usage passes the level the PM sets;
- if any outbound connection other than the CLI's own is seen;
- if the MCP server writes outside the cell workspace.

No resend of a cell. One cell runs at a time.

## 9. Timing and spend

- Runs only after the review packet is done (same weekly usage limit).
- Spends no API key budget. No provider keys are present in the cell environment.
- Pilot size: 8 songs (within the 5-10 the owner approved).

## 10. Open items for the PM

- Lead to name the binary sha and copied folder.
- The usage ceiling for the pilot.
- Whether the 3 USD per-cell cap is right, given that the cost figure is an estimate.
