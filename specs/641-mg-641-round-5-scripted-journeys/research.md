# Research: Round 5 scripted journeys (MG-641)

No external sources are needed; the decisions rest on the repository's existing surfaces and harness patterns. The
research evidence the journeys mirror is the lab engineering plan (docs/lab/engineering-plan.md: song stages plan ->
lint -> compile -> metrics -> critique -> revise; album bible -> tracks -> sequence -> export), read only.

## D1 - Journey host

- Decision: one Qt-free program in the `mg_core_tests` runner linking mg_mcp; plus one Python process journey over
  `midigenesis_ws` in the full preset.
- Rationale: MG-626/627 already drive the real `McpServer::handle` with the product registry in-process (same JSON-RPC
  messages as stdio, minus line framing, which MG-184 interop tests cover); the planner, critic and album service are
  mg_core APIs the studio calls. Qt-free means the journeys run in the core-only preset too. The album CLI is the only
  stage with its own executable surface, so it gets a process journey.
- Alternatives: a GUI QtTest journey (rejected: slow, serial, and Round 4 MG-606 already measures the studio UI);
  spawning `midigenesis_ws_mcp` for everything (rejected: needs Qt for SQLite, so no core-only coverage, and the album
  and planner stages have no MCP tools).

## D2 - Mock providers

- Decision: `ai::ScriptedModelProvider` (isMock true) with one script per stage; Claude-style capabilities for the
  Claude mock, a local label for the Qwen-style mock; a failure response for the provider-failure journey.
- Rationale: the planner and critic record provenance from the provider (`labelOf`, `Provenance::source == Mock`), so
  the record's mock flag comes from the product, not from the script.
- Alternatives: loopback mock HTTP server (rejected: network code, Qt; covered by Round 4 MG-606).

## D3 - Oracle content and format

- Decision: canonical JSON per journey; record statuses, codes, counts, prompt ids/versions, mock labels, content
  hashes, metrics rounded to 4 decimals; leave out ids, tokens, times, paths and request digests.
- Rationale: stable across runs and machines; prompt wording changes by MG-628 do not break journeys unless the
  musical result changes.
- Alternatives: text golden logs (rejected: brittle, hard to diff); no hashes (rejected: would not detect a changed song).

## D4 - Critic diff application

- Decision: the scripted person applies the checked diff (replace the named statement line by `new`), because the
  product checks diffs and never applies them (MG-625 contract).
- Rationale: honest representation of the current product; MG-637 may add a product step later.

## D5 - Person approval

- Decision: `ws::acceptStoredCandidate` through the person's `DocumentBridge`, labelled "TEST: simulated person
  approval" (MG-626 pattern); the record marks the step `actor: person-simulated`.

## D6 - Regeneration

- Decision: `--write-oracles DIR` writes the records; running twice gives byte-identical files (checked once in the
  evidence). Mismatch output prints the regeneration command.
