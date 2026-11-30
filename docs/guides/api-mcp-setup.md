# API and MCP setup

MidiGenesis composes offline with its own engines. Two optional integrations connect it to language models;
both are off until you turn them on, and neither is needed for anything in the [tutorial](tutorial.md).

| Integration | Direction | Where it is configured | Reference |
|---|---|---|---|
| Model providers (Claude over the official API, a local OpenAI-compatible server such as LM Studio, approved compatible HTTPS hosts) | MidiGenesis studio calls a model | Studio, *Models* panel | [provider operations](provider-operations.md), [security](../security.md) |
| MCP server `midigenesis_mcp` | An MCP host (for example Claude Desktop or Claude Code) calls MidiGenesis tools | The host's MCP configuration | [MCP protocol pin and tools](../mcp/protocol.md) |

Mocks are used in automated tests only and are never reported as real model results. A recorded real run with a
provider is owner-run validation (MG-181: one owner-approved run with Claude and with a local Qwen model recorded).

## Model providers (studio)

1. **Choose a network mode first.** Networking is off by default. In the *Models* panel choose *Local only* (a
   server on this computer, for example LM Studio) or *Approved remote* (HTTPS hosts on the allowlist, for example
   the Claude API). Nothing is contacted when you only enter a URL. See [security](../security.md#defaults).
2. **Claude.** Store an API key in Windows Credential Manager from the *Models* panel, or load a key file you keep
   outside version control ([key files](provider-operations.md#claude-api-keys-from-a-key-file-mg-169mg-172-amendment)).
   Keys are shown masked and redacted from every log. Each destination and model asks for consent before the first
   request.
3. **Local model.** Any OpenAI-compatible server on this computer works. For LM Studio, start its server and choose
   the LM Studio preset ([local models with LM Studio](provider-operations.md#local-models-with-lm-studio-mg-178)). A
   local server needs no consent and no key. Tested example: `qwen/qwen3.8-27b` in LM Studio (MG-128, MG-181);
   license Apache-2.0 as stated on its official model card, <https://huggingface.co/Qwen/Qwen3.8-27B>.
4. **Budgets and limits.** Requests are limited by time, tokens, rate and cost; see
   [cost and rate budget](provider-operations.md#cost-and-rate-budget-mg-176) and
   [resilience](provider-operations.md#provider-resilience-mg-177). A provider is never used as a silent fallback.
5. **Privacy and audit.** What is sent, retained and logged is described in
   [privacy and retention](provider-operations.md#privacy-and-retention-mg-179) and
   [session audit and replay](provider-operations.md#session-audit-and-replay-mg-180).

The command-line tool never contacts a model: `generate --prompt` uses the offline rule-based planner and reports
`engine=algorithmic` ([engines guide](engines.md#prompts)).

## MCP server

`midigenesis_mcp` is a local stdio server (newline-delimited JSON-RPC on stdin and stdout, logs on stderr). It opens no
socket, has no shell, file-system or network tools, and reads only the workspace roots named with `--root`.

```console mg-verify
$ midigenesis_mcp --version
midigenesis_mcp ...
$ midigenesis_mcp --help
usage: midigenesis_mcp [--verbose|--quiet] [--root DIR]... [--grant candidate.write] [--grant export.render]
...
```

The server currently registers <!--count:mcp-tools-->69 tools (counted from its own `tools/list` answer by the
documentation checker). Tools that change a project or write candidates need `--grant candidate.write`; rendering
and export need `--grant export.render`. Every tool, its capabilities and its side-effect class are listed in
[the protocol page](../mcp/protocol.md#tools-mg-183).

**Registering the server in a host.** Use absolute paths and a dedicated workspace folder; the recipe for Claude
Desktop and Claude Code is in [registering the server](../mcp/protocol.md#registering-the-server-windows-documented-recipe--not-exercised-against-the-real-apps-here).
A host-configuration helper, tool fuzzing and quotas, the tool-count target and an end-to-end host run are
still being implemented (MG-198..MG-201); until they land, configure the host by hand as shown there.

## What is not available yet

- Agent coordination, critique iteration, context compression and the composer session UI (MG-218..MG-221) are
  pending; the role profiles of MG-203..MG-217 are on main.
- The provider studio and composer workbench screens (MG-292, MG-293) are pending.
- Real provider smoke runs (MG-181) and cloud integration regression (MG-298) are owner-run or pending.
