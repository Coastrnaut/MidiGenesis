# ADR 0007: One provider factory for every outbound model request

## Status
Accepted (2026-11-30, MG-482)

## Context
Before MG-482, each studio feature assembled its own provider chain (compose with Claude, compose with a local
server, the composer session, the provider studio check, the Models connection test, and the developer smoke and
hybrid-run tools). Some chains lacked the privacy filter, the budget or the audit. A new feature could construct an
adapter directly and skip any of them (SSRF guidance: one choke point, S401; failover policy: S400).

## Decision
`mg::qt::ProviderFactory` (src/qt/provider_factory.cpp) is the only production code that constructs
`ClaudeMessagesProvider` and `OpenAiCompatibleProvider`. Every chain is, outermost first: validation -> audit ->
privacy -> budget -> consent gate (when a store is given) -> account failover (Claude, 401/403 only) -> optional inner
guard -> adapter. The adapter's guarded transport (src/qt/llm.cpp) is the only code that creates Qt network objects
(S402). A provider that requires consent is refused unless a gate or an embedded consent check is present. Loopback
local endpoints need none (MG-171).

## Consequences
New entry points obtain chains from the window's factory, and tests install mock adapters through
`setAdapterBuilder`. Adapter contract tests under tests/qt and tests/gui may still construct adapters directly against
loopback fake servers, because testing the adapter itself is their purpose. The rules cover src/, include/ (network
objects) and the outbound developer tools in tests/tools.

MG-486 amendment (2026-11-30): consent grants (`ConsentStore::grant`) are written only where the user answered the
consent prompt (the consent dialog, the main window, the composer session and the provider studio) and by the explicitly
invoked owner smoke tool. Provider, orchestration, resume and recovery code can never grant or restore consent, so
reopening a project or resuming a task never re-authorizes network use. Whether consent is required is decided by the
single Qt-free rule `mg::ai::consentRequired` (loopback exempt by default, gated under the explicit "require" policy).

MG-587 amendment (2026-12-01): the one-step Claude connect (`src/qt/claude_connect_service.cpp`, called only from the
"Connect Claude" dialog after the person pressed Connect with the consent statement shown) records that answer as a
persistent grant for the official destination and the selected model; it is rolled back when the connect fails.

AI-first integration amendment (2026-12-02): the studio's AI connection route (`src/gui/ai_connection.cpp`) asks the
person with the MG-171 consent dialog (or the window's consent prompter) when the configured provider needs consent that
is not recorded, and writes the grant only from that answer, on the window's thread, in the person's AI request.

MG-654 amendment (owner decision 2026-12-04): `src/cli_ws/mcp_main.cpp` is on the allow list of
consent-grant-user-sites-only. It is not a provider consent site: it grants only the MCP `project.mutate` capability, and
only from the person's own `midigenesis_ws_mcp --grant-merge BRANCH` launch flag, so that `song.merge` and `song.promote`
can merge into that branch as the person. Without the flag nothing is granted.

## Rules
- provider-adapter-factory-only
- network-objects-transport-only
- consent-grant-user-sites-only
