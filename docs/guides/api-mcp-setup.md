# API and MCP setup

MidiGenesis composes offline with its own engines. Two optional integrations connect it to language models;
both are off until you turn them on, and neither is needed for anything in the [tutorial](tutorial.md).

| Integration | Direction | Where it is configured | Reference |
|---|---|---|---|
| Model providers (Claude over the official API, a local OpenAI-compatible server such as LM Studio, approved compatible HTTPS hosts) | MidiGenesis studio calls a model | Studio, **File > Connect AI...**; advanced settings in *AI providers > Setup* (the Models panel, *View > Panels > Models*) | [provider operations](../lab/reference/guides/provider-operations.md), [security](../lab/engineering/security/security.md) |
| MCP server `midigenesis_mcp` | An MCP host (for example Claude Desktop or Claude Code) calls MidiGenesis tools | The host's MCP configuration | [MCP protocol pin and tools](../lab/reference/mcp/protocol.md) |
| MCP server `midigenesis_ws_mcp` | An MCP host reads one song workspace and, with `--grant-propose`, proposes changes to it | The host's MCP configuration | [workspace command line](workspace-cli.md) |

Mocks are used in automated tests only and are never reported as real model results. A recorded real run with a
provider is owner-run validation (MG-181: one owner-approved run with Claude and with a local Qwen model recorded).

## Model providers (studio)

1. **Connect in one step.** **File > Connect AI...** connects Claude with only your API key, or offers a model
   running on this computer; nothing is sent until you agree
   ([connect Claude in one step](../lab/reference/guides/provider-operations.md#connect-claude-in-one-step-mg-587)). The steps below are the
   advanced path.
2. **Network mode.** Networking is off by default. In *AI providers > Setup* (the Models panel) choose *Local only
   (this machine)* (a server on this computer, for example LM Studio) or *Approved remote providers (HTTPS
   allowlist)* (HTTPS hosts on the allowlist, for example the Claude API). Nothing is contacted when you only enter a URL. See [security](../lab/engineering/security/security.md#defaults).
3. **Claude.** Store an API key in Windows Credential Manager from the same panel, or load a key file you keep
   outside version control ([key files](../lab/reference/guides/provider-operations.md#claude-api-keys-from-a-key-file-mg-169mg-172-amendment)).
   Keys are shown masked and redacted from every log. Each destination and model asks for consent before the first
   request.
4. **Local model.** Any OpenAI-compatible server on this computer works. For LM Studio, start its server and choose
   the LM Studio preset ([local models with LM Studio](../lab/reference/guides/provider-operations.md#local-models-with-lm-studio-mg-178)). A
   local server needs no consent and no key. Tested example: `qwen/qwen3.8-27b` in LM Studio (MG-128, MG-181);
   license Apache-2.0 as stated on its official model card, <https://huggingface.co/Qwen/Qwen3.8-27B>.
5. **Budgets and limits.** Requests are limited by time, tokens, rate and cost; see
   [cost and rate budget](../lab/reference/guides/provider-operations.md#cost-and-rate-budget-mg-176) and
   [resilience](../lab/reference/guides/provider-operations.md#provider-resilience-mg-177). A provider is never used as a silent fallback.
6. **Privacy and audit.** What is sent, retained and logged is described in
   [privacy and retention](../lab/reference/guides/provider-operations.md#privacy-and-retention-mg-179) and
   [session audit and replay](../lab/reference/guides/provider-operations.md#session-audit-and-replay-mg-180).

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

The server currently registers <!--count:mcp-tools-->76 tools (counted from its own `tools/list` answer by the
documentation checker). Tools that change a project or write candidates need `--grant candidate.write`; rendering
and export need `--grant export.render`. Every tool, its capabilities and its side-effect class are listed in
[the protocol page](../lab/reference/mcp/protocol.md#tools-mg-183).

**Registering the server in a host.** Use absolute paths and a dedicated workspace folder; the recipe for Claude
Desktop and Claude Code is in [registering the server](../mcp/host-configuration.md).
`midigenesis_mcp --print-config claude-code|mcp-json|claude-desktop|all` prints the host configuration for you
(MG-198); tool bounds and quotas, the tool-count target and an end-to-end session are described in
[the protocol page](../lab/reference/mcp/protocol.md#bounds-quotas-and-fuzzing-mg-199).

## Status

- The role profiles (MG-203..MG-217), agent coordination, critique iteration, context compression and the composer
  session UI (MG-218..MG-221), the provider studio and the composer workbench (MG-292, MG-293) have passed their gates.
- One owner-approved real provider smoke run (MG-181) and the cloud integration regression (MG-298) have passed.
