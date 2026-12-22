# Research: MG-1317 (part 1 of 2)

## R1 One place for every mode change

- Decision: compare the stored network settings in `StudioAiConnection::configurationChanged` (src/gui/ai_connection.cpp:511)
  with the last value the connection read, and post the alert there.
- Rationale: the Claude connect commit (claude_connect_service.cpp:176-184), the local offer (ai_connection.cpp:206-227)
  and the settings page (wiring, :796) all end there; one comparison covers every path, including disconnect.
- Alternatives: alert inside `StudioConnectCommitPort::commit` and `useLocalOffer` separately (misses the settings page;
  two texts to keep equal); alert in `saveNetworkSettings` (mg_qt has no window to post to).

## R2 Telling a damaged list from a missing one

- Decision: a new reader `readProviderProfilesState` that looks at the group directly; `readJson` unchanged.
- Rationale: `readJson` (provider_profiles.cpp:13-20) maps "no list" and "unknown version" to the same `store.absent`,
  and the routing table uses it too; changing it would change routing-table behaviour.
- Alternatives: change `loadProviderProfiles` to return a `Result` (every caller, panels.cpp:975-981 and
  claude_connect_service.cpp:174, would change).

## R3 Where to count what a destination received

- Decision: an unnamed counting wrapper directly over the adapter, fed into a factory-wide `SendDestinations` beside
  MG-3799's `SendReport`.
- Rationale: the request there is exactly what is handed to the provider (privacy applied above it; consent, budget,
  key ring and failover layers between them would have refused before it). An unnamed wrapper leaves
  `ChainRecord.layers` and the layer-order tests unchanged. The factory already owns a program-run report shown in the
  Provider studio, so the new list sits next to it.
- Alternatives: count in `ProviderChain::send` from the privacy layer (counts requests that a lower layer then refused);
  a named layer (changes every layer-list assertion); the song's provider audit (per song, not per destination; AI
  activity reads song records, not this session's sends).

## R4 What counts as notes, metadata and tool arguments

- Decision: reuse the MG-2480 consent-preview field rows (`scopedContextFields`, `summaryContextFields`,
  context_scope.cpp:322-400): note events are notes; the other rows are the song details (metadata); tool arguments are
  tool calls plus tool results.
- Rationale: the musician sees the same field names in the consent preview and in the send list; no second definition.
- Alternatives: parsing MGL or note lists from free text (no reliable marker; would guess).

## R5 Offline role count and start text

- Decision: count from `Coordinator::roleOutcomes()` by distinct role, last outcome wins, `source == "offline"`; start
  text changed in `startItems()` with a predicate for the test.
- Rationale: `RoleOutcome` already carries the source (MG-1141); the predicate lets the planted fault use the same check
  as the real text.
- Alternatives: counting fallbacks only (misses roles offline by choice); counting calls (a role with two calls would
  count twice).
