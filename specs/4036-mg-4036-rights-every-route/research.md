# Research: MG-4036

- **Decision**: one check in `ProviderChain::send` plus a material marker on the request.
  **Rationale**: every real adapter is made only by `ProviderFactory::build` (provider_factory.cpp:56-60, :254), so the
  chain is the one place every way passes. **Alternatives**: setting `ConsentRequest::importedOrigin` per way (rejected:
  the consent request is per connection, not per song, and the gate is absent from several chains); a check in each
  adapter (rejected: three copies).
- **Decision**: the confirmation is held per song identity in a process-wide book for the run.
  **Rationale**: AC-2 ties a grant to one song; per run is the conservative reading (assumption in the spec).
  **Alternatives**: the MG-2530 rights statement on the network grant (rejected: it covered every later song, the fault
  this feature closes); a durable per-song grant (left out: needs an owner decision).
- **Decision**: song identity = `song:<workspace id>` when the way holds the song workspace, else `score:<notes hash>`.
  **Rationale**: the workspace id survives edits and differs per song; a file-only song has no other identity.
- **Decision**: any non-empty `source` other than the two import kinds is imported of an unknown origin.
  **Rationale**: "an unknown right never counts as given"; no own song carries `source` (only smf.cpp:1029 and
  song_text.cpp:115 write it).
- **Decision**: the source check keys on `ProviderChainOptions`, the type every chain builder fills
  (studio_host.cpp, ai_connection.cpp, mainwindow.cpp, panels.cpp, provider_studio.cpp, cli_studio_route.cpp,
  factory_cli_route.cpp), and requires a marker line per file. **Alternatives**: parsing call graphs (rejected: not
  readable without regex knowledge).
- **Decision**: the MCP host checks at start and refuses to start. **Rationale**: its client is an AI; a refusal per
  tool would leak the summary tools and come late.
