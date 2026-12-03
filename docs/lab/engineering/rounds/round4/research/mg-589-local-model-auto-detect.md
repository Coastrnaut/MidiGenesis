# MG-589 Local model auto-detect: research notes

Sources (read-only page reads on 2026-12-01; nothing downloaded): **S1040** LM Studio, "List Models" (REST v1,
`GET /api/v1/models`); **S1041** LM Studio, "REST API v0" (`GET /api/v0/models`). Both are registered in
`docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Read the loaded context from `loaded_instances[].config.context_length` (v1) | S1040: the loaded instance's context length is separate from the model's `max_context_length` | using `max_context_length` (would overstate the window the server actually loaded) | `test_local_detect` ownerQwenV1 |
| Fall back to v0 `state` + `loaded_context_length`, then to `/v1/models` | S1041 documents `state` and `max_context_length`; the owner's LM Studio reports `loaded_context_length` (66048 for qwen/qwen3.8-27b) | v1 only (older LM Studio builds would show nothing) | ownerQwenV0Fallback, compatibleFallback |
| Exclude `embedding`/`embeddings` and `decision` types and ids containing "embed" | S1040 type values; S1041 examples; MG-178 id rule | offering every listed model | embeddingsNeverOffered |
| Probe only `127.0.0.1` on 1234 and the configured loopback port, 1500 ms per request | owner amendment 2026-12-01 (loopback only, after acceptance); S1040 examples use port 1234 | port range scan; `localhost` name lookup | detectPortsRule, everyRequestIsLoopback |
| No probe before acceptance | CLAUDE.md owner amendment (Round 4, MG-585) | probing at launch "because it is local" | plainLaunchMakesNoConnection |

Limitations:

- `loaded_context_length` on the v0 list is owner-observed, not shown on the v0 documentation page (S1041); v1 (the
  documented, recommended API since LM Studio 0.4.0) is asked first.
- No request was sent to a real LM Studio by this work: the host's LM Studio is busy with overnight real runs. Every
  test uses scripted loopback servers labelled mock; the real check is owner-optional (quickstart).
- The interim parameter derivation is replaced by MG-588's shared derivation through the `LocalParameterDeriver` seam.
