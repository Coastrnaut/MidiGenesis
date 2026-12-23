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
- **Decision**: every song that has a `source` field is imported; an empty or unreadable value gives the origin `unknown`.
  **Rationale**: "an unknown right never counts as given"; no own song carries `source` (only the MIDI, MusicXML and song
  text imports write it). **Alternatives**: treating an empty value as own (rejected: a damaged field would open the send).
- **Decision** (reader round 3): the origin is kept at each place that builds a song from another one, with one shared
  function. **Rationale**: a plan applied over a locked track kept the imported notes but dropped `source`, so the song
  counted as own on every way. **Alternatives**: comparing the new notes with the imported ones (rejected: a guess, and an
  edit breaks it); one copy at the store (rejected: the store does not know which song the notes came from, and it would mark
  a plan without locks, which keeps none of the notes).
- **Decision** (reader round 3): the question has two endings, one for a Yes per send and one for a Yes per run.
  **Rationale**: one ending cannot be true for both. The second names the AI verbs tab, which still asks for each send.
- **Decision** (lead ruling C and round 3): the gap of decompiled plans and of charts made by `chart-import` is named, not
  closed here. **Rationale**: the note has to survive in the plan and chart text itself, which is a new format field: MG-4320.
- **Decision**: the source check keys on `ProviderChainOptions`, the type every chain builder fills
  (studio_host.cpp, ai_connection.cpp, mainwindow.cpp, panels.cpp, provider_studio.cpp, cli_studio_route.cpp,
  factory_cli_route.cpp), and requires a marker line per file. **Alternatives**: parsing call graphs (rejected: not
  readable without regex knowledge).
- **Decision**: the MCP host checks at start and refuses to start. **Rationale**: its client is an AI; a refusal per
  tool would leak the summary tools and come late.
