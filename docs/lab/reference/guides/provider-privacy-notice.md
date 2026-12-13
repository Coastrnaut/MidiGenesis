# Provider privacy notice

Who receives your data when you use an AI provider in MidiGenesis, what the providers themselves say they keep,
and what MidiGenesis cannot know. Checked on 2026-11-30 against the providers' own pages (sources S414..S419 at the
end). Provider pages and terms change; re-check the linked pages before relying on them. This notice is
information, not legal advice. Research and audit trail: [provider privacy review](../../engineering/research/studio-research-notes.md#mg-495-provider-privacy-review) (MG-495).

## Before you enable a provider

- MidiGenesis works offline by default. No provider is contacted until you configure one, assign it to a role and
  approve the request (consent gate and payload preview, see [provider operations](provider-operations.md)).
- Each provider is a separate recipient with its own terms. MidiGenesis makes no privacy promise on behalf of any
  provider and does not know how long a provider keeps a given request.
- Your song, history and decisions are saved by MidiGenesis on your computer; deleting provider data does not
  remove your music, and deleting music in MidiGenesis does not delete anything a provider already received.

## Claude (Anthropic API)

**Recipient:** Anthropic, through `api.anthropic.com` over HTTPS (port 443), under your own API key and your own
agreement with Anthropic. MidiGenesis is not a party to that agreement. As with any internet service, Anthropic
also sees connection metadata such as your IP address.

**What is sent:** for each approved request: the role instructions, the brief or region instructions you typed,
a minimal musical summary (tempo, meter, key, sections, chords, track roles, note counts and ranges; the song title
and track names only if you opt in), the structured-output schema and tool definitions, the model name and limits.
Text passes the redaction filter first: recognised file paths, e-mail addresses, key-like secrets and your Windows
user and computer names are replaced. The filter is pattern-based and can miss unusual formats, so read the payload
preview. Your API key travels to `api.anthropic.com` in a request header (not in the body) and to no other host.

**What is never sent:** audio, MIDI or project files, your raw transcripts, the API key inside the request body, and
requests you did not approve.

**What the provider says:**
- Anthropic states that conversation content is not retained by default, except for the models it designates as Covered Models, which require 30-day retention (S414, checked 2026-11-30).
- Anthropic states that retained data is not used for training without your express permission (S414), and its Commercial Terms say it may not train models on customer content and that you keep rights to inputs and own outputs (S416).
- Anthropic states in its commercial retention article that API inputs and outputs are deleted from its backend within 30 days of receipt or generation, with exceptions for longer-lived services, other agreed terms, Usage Policy enforcement and legal requirements (S415).
- Anthropic says flagged inputs and outputs may be kept for up to 2 years whatever the arrangement (S414), and its commercial article says classification scores may be kept up to 7 years and feedback data 5 years (S415).
- Anthropic says that with structured outputs or strict tools, which MidiGenesis uses, the JSON schema (not your prompt) is cached for up to 24 hours since last use (S414).
- Anthropic calls its per-organization arrangement "Legacy zero data retention" and says it is available on request through its sales team and does not cover every feature or the Covered Models (S414).

**What MidiGenesis does not know:** which arrangement your Anthropic organization has, whether the model you chose
is a Covered Model at the time of the request, whether a request was flagged, and therefore how long Anthropic keeps
a given request: retention is unknown to MidiGenesis. The two Anthropic pages above word the default differently
(S414 versus S415); both are shown so you can judge.

**What you can do:** keep the provider off (the default); assign it only to the roles you want; read the payload
preview before approving; leave song title and track names unshared; check your organization's data retention
settings and contract with Anthropic; choose models with their retention requirements in mind; remove the key from
Windows Credential Manager when you stop using Claude.

## Local server on this computer (LM Studio and Qwen example)

**Recipient:** whatever program listens at the endpoint you configured, by default `http://127.0.0.1:1234/v1`
(the port used in LM Studio's examples), for example LM Studio serving `qwen/qwen3.8-27b`. In "local only" mode
MidiGenesis refuses every endpoint except loopback addresses and approved local-network profiles, but it cannot
verify which program answers on that address.

**What is sent:** the same request content as for Claude (instructions, brief, redacted musical summary, schema),
over plain HTTP on the loopback interface; a server token only if you configured one.

**What is never sent:** audio, MIDI or project files, raw transcripts, your Anthropic key, and requests you did not
approve.

**What the provider says:**
- LM Studio states that with downloaded models what you type in chats stays on the device, and that its local server works without internet (S417, checked 2026-11-30).
- LM Studio says the app itself makes network requests for model search and catalog details, model and runtime downloads, and update checks at launch on Windows (S417).
- LM Studio states that Serve on Local Network binds the server to a non-localhost address reachable by other devices, warns about that exposure and recommends authentication (S418).
- LM Studio documents server settings that let API clients use MCP servers, including remote ones for a request and servers from mcp.json that can expose file systems or private data (S419).

**What MidiGenesis does not know:** what the local server logs or keeps, whether it forwards requests to other
services (a proxy, plugins or MCP settings), and which model actually produced an answer. Local server retention
is unknown to MidiGenesis; it depends on that program and its settings.

**LM Studio's own prompt log:** LM Studio may keep its own log of your prompts and replies, controlled by the
`logSensitiveData` server setting in its `http-server-config.json`. A research measurement (arXiv 2609.18526,
Tables 10-11; one Ubuntu install of LM Studio 0.4.21, Windows not measured) found that setting on in the default
configuration, with prompts still readable from LM Studio's plain-text log days later. MidiGenesis's transcript,
redaction and deletion settings cover only MidiGenesis's own records; they do not cover that log. When you select or
detect the local server, the consent text, the detection result and the AI settings privacy summary repeat this
notice. MidiGenesis reads LM Studio's server settings file read-only (it never writes, creates or locks it) from
`%USERPROFILE%\.lmstudio\.internal\http-server-config.json`, or the older
`%USERPROFILE%\.cache\lm-studio\.internal\` location, and reports `logSensitiveData` as on or off; when the file is
missing, unreadable or not understood it reports the state as unknown. Set `MIDIGENESIS_LMSTUDIO_SERVER_CONFIG` to
another file to probe that one instead, or to an empty value to probe nothing.

**What you can do:** keep Serve on Local Network off unless you need it; enable the server's authentication when it
is reachable from other devices; leave MCP options off for the server MidiGenesis uses; review the server's own
logging settings, turn `logSensitiveData` off there if you do not want prompt text in LM Studio's log, and clear that log
in LM Studio when you delete work in MidiGenesis; use MidiGenesis "local only" mode to refuse remote endpoints.

## Approved server on another computer

**Recipient:** the host you approved in the endpoint allowlist (another computer on your network or an approved
compatible HTTPS endpoint) and whoever operates it. Requests leave this computer.

**What is sent:** the same request content as above; any token you configured for that server.

**What is never sent:** audio, MIDI or project files, raw transcripts, your Anthropic key, and requests you did not
approve.

**What the provider says:** for LM Studio on another machine, LM Studio states that a server served on the network is reachable by other devices and recommends authentication (S418). For any other server MidiGenesis has no provider statement; read its operator's terms.

**What MidiGenesis does not know:** that server's logging, retention and forwarding are unknown to MidiGenesis, as
is the network path between the computers.

**What you can do:** approve only hosts you control or trust; prefer HTTPS where offered; use a token; remove the
host from the allowlist when you stop using it.

## Offline native algorithms

With no provider configured, or for roles assigned to native algorithms, no provider receives any data: composition,
analysis and evaluation run inside MidiGenesis. MidiGenesis has no telemetry and no usage pings (see
[provider operations](provider-operations.md)).

## Sources and check date

All pages were read on 2026-11-30 by read-only fetch; full entries are in the
[source register](../../../../tools/repo_check/data/research/source-register.md).

| ID | Page |
|---|---|
| S414 | Anthropic, API and data retention: <https://platform.claude.com/docs/en/manage-claude/api-and-data-retention> |
| S415 | Anthropic Privacy Center, commercial data retention article: <https://privacy.claude.com/en/articles/7996866-how-long-do-you-store-my-organization-s-data> |
| S416 | Anthropic, Commercial Terms of Service: <https://www.anthropic.com/legal/commercial-terms> |
| S417 | LM Studio, Offline Operation: <https://lmstudio.ai/docs/app/offline> |
| S418 | LM Studio, Serve on Local Network: <https://lmstudio.ai/docs/developer/core/server/serve-on-network> |
| S419 | LM Studio, Server Settings: <https://lmstudio.ai/docs/developer/core/server/settings> |
