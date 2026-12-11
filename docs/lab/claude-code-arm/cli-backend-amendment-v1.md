# CLI backend: protocol amendment v1 (draft for PM review)

Status: draft, 2026-12-11. It replaces the exploratory-arm drafts (protocol-v1 d0661caee, protocol-v2), following the owner's correction, relayed verbatim by the PM (~17:00 EST): "no i want to be able to execute my experiments with either claude api like we have been, or add new support to execute them with claude code cli when we run out of spending credits. so i think you have it wrong".

The CLI is therefore not a separate arm. It is a second backend for running the same experiment cells: `backend=api|cli`, chosen explicitly per cell through real_validation and the drivers. Engineering builds the backend as Spec Kit features. Nothing runs until that backend exists, has passed its gate, and the PM gives a GO.

## 1. Scope

**May run on the CLI backend** (each line by a dated deviation item naming the line and the switch point):
- Exploratory paid lines whose protocol does not fix sampling settings: the RC1 exploratory lines, the supplement blocks R-1..R-6 continuations, and the P-lines and studies of the same kind (P1..P5, T1b, O, RR).
- Later studies whose protocol names `backend` as a recorded factor from the start.

**May not run on the CLI backend** without a new owner-approved protocol:
- Frozen entries and runs of record (experiments-r6.md entries, frozen.json, preregistration.json). Their protocols fix provider, model and settings.
- H1, and any confirmatory test, unless its protocol is amended before its first cell.
- Holdout cells (unchanged: no holdout access at all).

## 2. What the CLI backend must keep the same

A CLI cell keeps the same:
- cell identity: row, brief, seed label, settings, order;
- prompt text the product sends, as the user turn;
- per-role tool set: the curated MidiGenesis MCP subset, at most 20 tools and propose-only, served over MCP;
- caps (turns, time) where the CLI can enforce them;
- song output path and hashing (out/, sha256 index, never overwritten).

## 3. CLI invocation requirements

- Headless `claude -p` with the model id pinned (`--model`).
- `--strict-mcp-config` with a config that starts only the MidiGenesis MCP server, from a copied binary folder (never a slot or gate tree).
- `--tools ""` (no built-in tools), `--allowedTools` limited to the role's MidiGenesis tools, a permission mode that refuses anything else, `--no-session-persistence`, `--output-format json`, and an empty per-cell working folder.
- **No `--bare`.** Bare mode authenticates only with ANTHROPIC_API_KEY or an apiKeyHelper, which would bill an API key.
- Isolation of user-level instructions and memory without `--bare`: settings sources and environment flags chosen so no CLAUDE.md, auto-memory, skills or hooks load. The exact flags are confirmed against the installed version's docs (claude-code-guide check, pending) and recorded in the backend's spec.
- Pre-flight before every cell, with no model call:
  - ANTHROPIC_API_KEY, ANTHROPIC_AUTH_TOKEN and any apiKeyHelper are unset; the cell does not start otherwise;
  - the log records "auth: subscription";
  - `claude --version` is recorded;
  - the MCP `tools/list` hash is recorded.

## 4. Recording and analysis (comparability)

Every cell record carries:
- `backend` (api or cli);
- the requested model id, and the served model id when reported (otherwise "unverified");
- the CLI version;
- `num_turns`, `usage` tokens and `cost_estimate_usd`. On the CLI backend this is Claude Code's own estimate on a subscription. It is never booked as spend and never charged to a key's ledger.

Known differences, stated in every write-up that includes CLI cells:
- no temperature or seed control;
- Claude Code's own system prompt and agent loop wrap the product prompt;
- tool calls go over MCP rather than the product's in-process tool loop;
- reruns are not reproducible.

Analysis rules:
- CLI cells are a separate stratum. They are not pooled with API cells unless the parity check (§6) shows no material difference on the line's own outcome measures, and the PM and research then approve pooling for that line in writing.
- When not pooled, they are reported side by side, with `backend` as a named factor.
- A line that changed backend mid-way reports the switch point and both counts.

## 5. Switching (announced, never silent)

- The switch from api to cli happens only after a provider spend refusal on the line's last approved key (per-lane key rule). It is announced in the lane log and the deviation register before the first CLI cell.
- The refused cell reruns as the same cell (row, brief, seed label, settings, order) on the CLI backend as the next attempt. The refused attempt's log is kept.
- A 429 rate limit never triggers a switch, and no switch happens back and forth inside one cell.
- Weekly-usage stop, read with get_usage before each CLI cell: the line stops if weekly use has risen more than 5 points since the CLI segment started, or reaches 85% in total, whichever comes first. Both readings are logged per cell.
- Per-cell runaway stop: `--max-budget-usd` as a notional ceiling on the estimate, plus the protocol's own time limit (30 minutes if it sets none).

## 6. Validation: parity check (replaces the pilot)

The same 6 cells run on both backends:
- 3 cells on dev fixtures: no paid key, `cli` against the API path's recorded dev replay where one exists;
- 3 cells chosen in advance from an exploratory line already run, rerun on `cli` only (the API side is the existing record), so no new API spend.

Compared per cell:
- finished or not;
- outcome class;
- song validity (compiles, exports);
- turns and tool calls;
- the line's own guard metrics.

The parity check reports what differs. It does not test a hypothesis and is not H1. It runs only after the backend is gated and the PM gives a GO.

## 7. Open items

- Engineering: backend feature ids, gate, the copied binary folder and sha.
- The isolation flags (§3), from the docs check.
- PM: which current lines are named eligible first.
