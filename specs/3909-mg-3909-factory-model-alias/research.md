# Research: Factory CLI arms may name a model alias (MG-3909)

## R1. Does Claude Code accept an alias with `--model`, and where does it report the resolved id?

- **Decision**: pass the alias unchanged (`--model opus`); read the resolved id from the stream-json `system/init`
  event's `model` field, which the existing parser (MG-1207) already stores as `initModel`, and which the factory route
  already returns as the served model (`lastStreamModel`, MG-3719).
- **Rationale**: Claude Code documents `opus`, `sonnet` and `haiku` as model aliases; the init event names the full id.
  The lead reports that CLI 2.1.354 made claude-opus-5-6 the default and that 2.1.355 is installed.
- **Alternatives**: resolve the alias ourselves from the package scan and pass a full id (rejected: the scan is a hint,
  and a newer CLI would still need our table updated).

## R2. How is the alias kept out of the studio path?

- **Decision**: `CliInvocation.allowModelAlias` (default false). Only the factory CLI route sets it, through
  `ClaudeCodeCliConfig.allowModelAlias`. With it false, `buildCliArgs` refuses `opus` exactly as today
  (tests/qt/test_claude_cli_invoker.cpp keeps its `cli.model_invalid` case for "opus").
- **Alternatives**: accept aliases everywhere (rejected: changes the studio contract, outside the owner's ask).

## R3. Stream checks for an alias arm

- **Decision**: `CliExpectations.modelAlias`; with it set and `model` empty, the parser requires the init model to start
  with `claude-<alias>-` and every assistant message model to equal the init model; else `cli.model_swap`. Usage is read
  for the init model (the existing "pinned = initModel when model is empty" branch).

## R4. Where is the boundary state kept?

- **Decision**: `model-resolved.json` in the run folder (schema `mg.factory.model_resolved/1`): alias, current model,
  since {cell, attempt}, boundaries [{from, to, cell, attempt, at, accepted_at|null}]. Written only for alias arms.
  The runner loads it at start, updates it under the start lock after each answered cell and refuses further starts
  while a boundary is pending. `factory consent` accepts pending boundaries.
- **Rationale**: one file, readable by a person; persists across invocations and reruns (clarification 2); fixed-id
  folders never get it (byte identity).
- **Alternatives**: keep it in run.json (rejected: run.json is the approved plan; changing it would change the plan hash).

## R5. Reading the CLI package

- **Finding**: the native install is one compiled executable (`~/.local/bin/claude.exe`, about 328 MB, a byte copy of
  `~/.local/share/claude/versions/2.1.355`). Its strings include `claude-opus-5-6`, `claude-opus-5-5`, older ids, dated
  snapshot ids (`claude-opus-4-1-20250805`) and Bedrock forms (`us.anthropic.claude-opus-5-6`). An npm install is a
  `cli.js` bundle in `node_modules/@anthropic-ai/claude-code` with a `package.json` holding the version.
- **Decision**: a chunked scan (8 MiB chunks, 64-byte overlap, 512 MiB cap) for `claude-(opus|sonnet|haiku)-` followed
  by digits and hyphens; trailing hyphens trimmed. Likely resolution = highest numeric tuple among ids without an
  8-digit date part. Version: `versions/<name>` parent, else a same-size file in `../share/claude/versions`, else
  `package.json` beside `cli.js`, else "unknown". The PATH lookup only checks file existence; nothing is started.
- **Alternatives**: run `claude --version` (rejected by the brief: package files only); parse the Bun bundle format
  (rejected: undocumented and fragile).

## R6. Planted per-call models in the fake

- **Decision**: the test fake gains `FAKE_CLAUDE_FIXTURE_SEQ` (fixture paths separated by `;`) with
  `FAKE_CLAUDE_SEQ_COUNTER` (a counter file): the Nth start replays the Nth fixture (the last repeats). The factory host
  forwards those two names to the fake only.
