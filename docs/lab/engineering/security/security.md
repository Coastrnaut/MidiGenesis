# Security and privacy

MidiGenesis is a local desktop tool. This page lists what it trusts, what it does not, and which
tests enforce each rule.

The full threat model (MG-144) is [security/threat-model.md](../../../../tests/resources/generated/engineering/security/threat-model.md), generated from
the machine-readable [security/threat-register.json](threat-register.json). Every mitigation
it calls implemented cites a registered test, and open risks name the feature that closes them. CTest
`governance.threat_model` checks the register and the tool-surface policy: no command shells, and
process launches or network transports only in the allowlisted worker host, extension sandbox and
guarded LLM transport.

## Defaults

- **No network by default.** `mg_core` and the CLI contain no networking code. In the studio,
  networking is **off** until the user picks a mode in the *Models* panel; with the default (offline)
  every provider request is refused before any connection (`tests/qt/test_netpolicy.cpp`
  `offlineDefaultMakesZeroConnections`, `tests/gui/test_studio.cpp` `modelManagerNoNetworkAndGating`).
- **Network modes (MG-139).** *Offline* (default): nothing is contacted. *Local only*: loopback
  endpoints on this machine (`127.0.0.0/8`, `::1`, `localhost`). *Approved remote*: additionally HTTPS
  hosts the user added to an explicit allowlist; the official Anthropic API host is offered but inactive
  until added. Refused: plain-HTTP remote hosts, credentials in URLs, unlisted hosts or ports, lookalike
  hosts, and private, carrier-grade NAT, link-local, unique-local, unspecified or multicast IP literals.
  Redirects are never followed. Every refusal has a stable code (`net.offline`, `net.local_only`,
  `net.scheme`, `net.userinfo`, `net.not_allowlisted`, `net.port`, `net.private_address`, ...). The mode
  and allowlist are per-user settings, never stored in projects, exports or logs. Credentials (MG-169),
  endpoint hardening (MG-170) and network consent (MG-171) are described below.
- **Endpoint hardening (MG-170).** IP addresses must be written canonically (integer, hex, octal,
  shortened or padded spellings are refused with `net.noncanonical_address`), IPv4-mapped IPv6 is refused
  (`net.mapped_address`), host names are compared in punycode so look-alike Unicode names never match
  the allowlist, and percent-encoded names are refused. A computer on the home or studio network (for
  example LM Studio on `192.168.1.20:1234`) is reachable only through an explicitly approved *local
  profile* - an exact private address (10/8, 172.16/12, 192.168/16, fc00::/7) and port, stored per user
  under `network/localProfiles` (`net.ok_local_profile`); link-local, metadata, carrier-grade NAT and
  public addresses can never be approved that way. Before an approved host name is contacted, its
  resolved addresses are checked: a remote name resolving to any private or special address, or
  `localhost` resolving outside this machine, is refused (`net.resolved_private`) without connecting.
  Every HTTPS provider request uses peer verification with TLS 1.2 or later; the source tree contains no
  certificate-error suppression (`test_endpoint_policy`). Residual risk: the operating system may
  resolve again when connecting (no IP pinning).
- **Provider contract (MG-167).** Every model provider (offline, local OpenAI-compatible, Claude) answers
  through one contract (`include/midigenesis/ai/provider.h`, Qt-free): declared capabilities, structured
  response with tool calls, token usage (marked "not reported" when a server omits it) and a typed
  failure (`offline`, `policy_refused`, `authentication`, `rate_limited`, `overloaded`, `timeout`,
  `malformed_response`, `remote_fallback_refused`, ...) with a retryable flag. Requests needing a
  capability the provider lacks, and malformed requests, are refused before any transport is used.
  Failure text never contains prompts or credentials. The only fallback is the offline algorithmic
  planner or another non-remote provider: a remote provider is never used as a silent fallback
  (`test_provider_contract` `fallbackChainRefusesRemote`, `test_provider_local`).
- **Claude Messages API adapter (MG-168).** `ClaudeMessagesProvider` sends `POST /v1/messages` with the
  pinned `anthropic-version: 2026-10-21`, a single `Authorization: Bearer` header and a JSON body
  (model, max tokens, messages, optional system, tools and structured-output format; no sampling
  fields). There is no built-in model: the user selects it. The key comes from a caller-supplied
  credential source and is never read from settings, files or the environment by the adapter, and never
  appears in failure text. Offline mode, a host that is not allowlisted, a missing model or a missing key
  are refused before any connection. All provider traffic, local or Claude, goes through the one guarded
  transport (`guardedPostJson` in `src/qt/llm.cpp`): policy check first, redirects never followed,
  deadline, cancellation and a 4 MiB response bound. Tests talk only to a 127.0.0.1 mock with a fake key
  (`test_claude_messages`); a real call is the owner-run MG-181 step.
- **API keys (MG-169).** Keys are stored only in the Windows Credential Manager (generic credential
  `MidiGenesis/claude-api-key`, this user on this computer) - never in projects, settings, exports, logs
  or test fixtures. Keys are validated before storage (printable ASCII, no spaces, 20 to 512 characters);
  rejected values are not echoed. Deleting the key takes effect immediately: the next request fails with
  "credential missing" before any connection. Buffers holding the key are wiped after use. A
  development-only environment variable (`MIDIGENESIS_DEV_ANTHROPIC_API_KEY`) is ignored unless the
  calling code explicitly enables it; the studio does not. Diagnostic and failure text passes through
  `redactSecrets` (explicit key, `sk-ant-` tokens, `Bearer` and `x-api-key` forms -> `[REDACTED]`). Tests
  use generated fake keys and uniquely named targets that are deleted afterwards (`test_credentials`).
  The key entry field in the Models panel arrives with provider settings (MG-172).
- **Key file (MG-169/MG-172 amendment, owner decision 2026-11-30).** An owner-managed, git-ignored
  plain-text key file (`claude-api.txt`; `*.keys.txt`, `*-api-keys.txt` are ignored too) can be chosen in
  the Models panel as an explicit, opt-in key source: one account per block (e-mail line, key line).
  Precedence: explicit selection > first key-file account > Credential Manager key; only the path and the
  selected e-mail are persisted. Keys are shown masked, registered for redaction (`redactSecrets`,
  `redactText`) and never written to settings, projects, exports, logs, audit records or transcripts.
  Only 401/403 (unusable key) switch to the next account automatically, with a visible notice; usage
  limits (429, spend limits, 529) never do. The file is plaintext at rest (threat T25): keep it out of
  git (the hygiene test `policy.repo_hygiene` fails on a tracked key file or a real-looking key) and on
  your own machine. Guide: `docs/lab/reference/guides/provider-operations.md`.
- **Network consent (MG-171).** A provider that contacts another computer (Claude, an approved
  compatible HTTPS host) is wrapped in a consent gate: nothing is sent until the user chose *Allow* in
  the consent prompt, which shows the destination, provider, model, the data that would be sent (request
  text, a symbolic summary of the composition, MidiGenesis tool names and schemas; never audio, files or
  keys), the output-token and per-session request limits and a cost note. *Do not allow* is the default
  button; closing the prompt grants nothing. Consent is per destination, provider and model, either for
  this session (memory only) or always (per-user settings, identity string only). Revoking cancels the
  request in flight and every queued request (`consent.revoked`); consented limits are enforced before
  sending (`limit_exceeded`). Local providers need no prompt. The gate lives in the service layer, so a
  caller that skips the dialog still cannot send; the Claude adapter and remote compatible endpoints also refuse on their own (`consent.required`) unless their configuration carries a consent check bound to the consent store (`consentCheckFor`) (`test_consent`, `test_consent_dialog`).
- **Provider settings (MG-172).** The Models panel stores the provider choice (Offline by default), the
  model id (typed by the user; MidiGenesis ships no default model and no model version in its sources),
  the endpoint, limits (output tokens 1..64000, timeout 1..600 s, requests per session 0..10000) and an
  optional Claude workspace id in the per-user settings group `providers/` with a version marker. The
  API key field is masked and writes only to Windows Credential Manager. On start-up a migration maps
  older unversioned keys, moves any key-like value it finds in the provider settings into Credential
  Manager (only if no key is stored yet) and always erases it from the settings file; settings from a
  newer version are left untouched and the provider stays Offline. The workspace id (`wrkspc_` plus
  letters/digits, per the official API overview) is sent as `anthropic-workspace-id` only when set; an
  invalid value is refused before any connection. Studio planning with Claude shows the consent prompt
  before any job is created (`test_provider_settings`, `test_provider_panel`).
- **Structured outputs (MG-173).** Model plans are requested with a published plan schema. Providers that
  support constrained output receive it as the output format (Claude: `output_config.format`); the schema is
  first checked locally against the provider's documented subset and limits, so an unsupported schema is
  refused without sending anything. Every reply is parsed with size/depth bounds, validated against the schema
  and then by the musical plan validator: a reply that matches the schema but names an unknown engine, an
  out-of-range tempo or too many tracks is rejected. One bounded repair turn is allowed; refusals, truncated
  replies and provider failures are never repaired, and the fallback is always the offline planner
  (`test_structured`, `test_structured_claude`).
- **Strict tool use (MG-174).** Tools offered to a model are declared strict and checked locally against the
  provider's documented schema subset and limits (at most 20 strict tools) before anything is sent. In the tool
  loop every call needs a unique id and must name an offered tool: a call to any other tool (for example a shell
  or file tool) runs nothing of that turn and stops the loop. Each input is validated against the tool's schema
  before the handler runs; invalid inputs get an error result (at most two per loop). Every call is answered
  exactly once, results first, in the next user turn. The loop is bounded (provider calls, calls per turn,
  result size) and stops on truncation, refusal or an unknown stop reason (`test_tool_loop`,
  `test_tool_use_claude`).
- **Streaming and cancellation (MG-175).** Claude streaming (server-sent events) is off by default and can be
  enabled in the Models panel. Streams use the same guarded transport, policy, consent and credential checks;
  every line, event, text and tool input is size-bounded, an idle stream ends after 30 s and cancelling a
  studio job stops the request within the transport's poll interval. A streamed answer is used only after the
  provider's end-of-message event; cancelled, stalled, early-closed or failing streams return a typed failure
  and their partial text is never returned or applied to the score. A cancelled plan request is not replaced
  by anything; other stream failures fall back to the offline planner (`test_stream`, `test_streaming_claude`,
  `test_streaming_studio`).
- **No telemetry, no automatic downloads.** Models, SoundFonts and datasets are never fetched or bundled.
  A SoundFont is used only after the person approves it by SHA-256 in the per-user approval manifest; a language
  model is reached only at an endpoint the person configures.

## Workspace projects (Round 3)

Provider data flow in workspace projects, optional encrypted transcripts and their retention, archive, backup and
export exclusions, credential controls and the project audit are described in the
[privacy and security guide](../../../guides/privacy-security.md) (MG-576). Its threat table maps the Round 3 register threats
(T26 to T32) to their tests and is checked against the register by CTest `docs.guide_privacy_security`.

## Untrusted inputs and how they are bounded

| Input | Protection | Test |
|---|---|---|
| Standard MIDI files | size/track/event limits, structural validation, mutation fuzz | `test_midi` (fuzz slot) |
| Project files (`.mgproj`) | JSON byte/depth/element limits, schema validation, SHA-256 content hash, atomic save + backup | `test_project`, `test_security` |
| Generation requests/settings JSON | JSON limits; `composeSong` validates every field against request limits before generating | `test_security` |
| LLM plans, phrases, critic replies | strict schema; notes outside window/range rejected; fallback to algorithmic engine | `test_ai`, `test_security` |
| SoundFont manifest | approval + license + approver required, otherwise fallback | `test_export`, `test_security` |
| Model workers | separate process, AppContainer + Job Object (memory, CPU time, process count, no network capability), message size/time limits | `test_worker_host`, `test_sandbox` |
| Extensions | manifest-only discovery, API version check, executable confined to its folder, explicit enable, worker protocol, note validation | `test_extensions` |
| Export names | sanitized file names; output stays inside the chosen root | `test_export`, `test_playback_library` |

The `test_security` fuzzer is deterministic (fixed seeds, thousands of mutants per parser), so a
failure reproduces exactly. It is a regression fuzzer, not a coverage-guided campaign; running
libFuzzer/AFL-style tools is listed as a future improvement.

## Files written

Projects, exports, autosave/recovery journals and the library database are written only to paths
the user chooses or to the per-user application data folder. Writes are atomic (temp file + rename).

## Reporting

Report vulnerabilities privately to the repository owner through GitHub's security advisory form.
