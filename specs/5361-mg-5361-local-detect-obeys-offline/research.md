# Research: MG-5361

**R1. Where the check goes.**
- Decision: in the look itself (`detectLocalModels` and `LocalDetectService::start`), with a source in the options.
- Rationale: opening the page, Detect and picking a server all go through it, so no way can be forgotten. The transport already stops a running
  request when the same source refuses it (`LiveNetworkWatch` in src/qt/llm.cpp).
- Alternatives considered: a check in the page only (a running look would go on).

**R2. Which source.**
- Decision: `offlineStopsSource` (src/qt/netpolicy.cpp): a stored Offline stops the look, a lost mode counts as Offline, and any other mode or none
  leaves the look's own "this computer only" rule as it is.
- Rationale: MG-4227 made it for requests that may run before a mode was chosen.
- Alternatives considered: `perUserNetworkSettingsSource` (would also refuse when no mode was ever chosen; a new user's first look would end, which
  MG-589 allows).

**R3. The start screen and Connect AI.** Their look has the trigger `AiAccepted` and runs only after the person pressed Allow. It gets no source.

**R4. Old texts.** The tooltip of Offline (src/gui/panels.cpp) and docs/guides/ai-composer.md say "A model on this computer can still be found when you
look for it". That is from MG-4227 and MG-4438 and is no longer true for the settings page.
