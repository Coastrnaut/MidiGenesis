# Research: MG-4227

- **Decision**: end a handed-in run through MG-4105's existing key check, by noting the key in the handed-in branch of
  `chooseProvider`. **Rationale**: one place covers both callers (the song flow's startFromPlanText and resumeRun) and reuses the
  tested cancel. **Alternatives**: the song flow listening to the Models panel itself (two cancel paths, misses resumeRun).
- **Decision**: the Offline wording comes from a separate offline source (the Models panel's stored mode), not from parsing the
  key. **Rationale**: the key is opaque by design. **Alternatives**: comparing keys for "Offline" text (fragile).
- **Decision**: the studio factory route refuses per send in the route's sender, before the chain is built.
  **Rationale**: the runner, the Ask view and the Run page all send through it; nothing starts. **Alternatives**: cancelling the
  runner from the window (no such hook in the shared factory runner; Music's command-line lanes share it).
- **Decision**: layer 2 sets MG-2335's `liveNetwork` at every studio chain build. **Rationale**: the adapters already judge each
  request against it on that branch (claude.cpp, llm.cpp, localserver.cpp), so a held old chain refuses after Offline.
  **Alternatives**: rebuilding chains on change (already done; misses held chains).
- Found by reading: provider_factory.cpp:164 resets a chain's cancel after the request it stopped, so a held chain sends again;
  composer_session.cpp:303-307 never noted the key for a handed-in provider; the studio factory resolvers check Offline only when
  a run starts.
