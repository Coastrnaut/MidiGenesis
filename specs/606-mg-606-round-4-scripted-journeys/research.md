# Research: MG-606 Round 4 scripted journeys

No external sources are needed; decisions rest on the existing harnesses and Round 4 seams.

- **Decision**: extend the MG-552 task success harness. **Rationale**: it already measures step error and completion
  rates, interaction counts and stability, with a checker that rejects human-result claims and path leaks.
  **Alternatives**: MG-314 `ux_baseline` (counts and KLM only, no oracles over state; kept as the Round 3 reference and
  not re-recorded because J1..J6 did not change); a new framework (rejected by the lead brief).
- **Decision**: mocks at the Round 4 production seams used by `tests/gui/test_ai_connection_e2e.cpp`.
  **Rationale**: the real policy, dialogs, consent, chain layers and adapters run; only the far end is scripted.
  **Alternatives**: replacing the connection flow (would skip the code under measurement).
- **Decision**: a journey-level option for a credential store that keeps writes. **Rationale**: the Claude connection
  stores the fake key and the provider chain reads it back; the default store stays empty (MG-553 oracles unchanged).
- **Decision**: a modal already handled in this run is "known" when it returns to the front. **Rationale**: the start
  screen stays open under Connect Claude; after a fallback it is in front again. Previously that was reported as an
  unexpected dialog and rejected, which is a harness artefact, not studio behaviour.
- **Decision**: AI song via the local MOCK loopback (no tool use) and tool loop via a scripted MOCK Claude adapter.
  **Rationale**: two different provider paths; the tool-capable mock answers each first tool request of a role with one
  tool call and then an end turn, so the loop is exercised deterministically.
