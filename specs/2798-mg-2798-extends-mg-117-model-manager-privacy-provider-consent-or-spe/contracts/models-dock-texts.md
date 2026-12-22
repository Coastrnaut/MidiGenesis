# Contract: Models dock texts (MG-2798)

Given a fresh `ModelManager` (temporary settings, in-memory credentials):
1. No shown text is licence-blocked (data-model.md oracle).
2. The `providerKind` list holds "Local OpenAI-compatible server" and that item is enabled.
3. `llmGateReason()` in three states (no endpoint; loopback endpoint in offline mode; loopback endpoint in local-only mode with a
   model id) never contains "licen"; the last state gives an empty reason.
4. The dock owns 0 network-access objects; no download text ("download" with "model" or "weights") offers an action.
Planted: (a) child table with the MG-117 manifest headers and a blocked Qwen row -> rule 1 fails; (b) the local provider item
disabled -> rule 2 fails.
