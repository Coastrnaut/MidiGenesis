# Contract: MG-2469 stale palette check and late candidates

## paletteRunCheck
`std::optional<PaletteRunRefusal> paletteRunCheck(std::string_view builtAt, std::string_view current)`
- builtAt empty -> nullopt. builtAt == current -> nullopt. Otherwise -> {code `palette.stale_revision`, reason (data-model)}.

## CommandPalette (studio)
- `open()` records the presentation revision with the entries.
- `runSelected()` checks first. On a refusal: no action triggered, no route called, entries rebuilt at the current
  revision, query text kept, status line shows the reason, palette stays open, returns false.

## SessionCanceller::lateCandidates
`Result<std::vector<LateCandidate>> lateCandidates(const ws::SessionId& session)`
- No cancel record -> empty. Errors: those of `record()` and `listCandidates` (ws.store.*, cand.record).
- Never writes; never admits or dispatches.
