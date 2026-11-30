# Research: MG-483 Provider profile IDs

Sources: [docs/round3/research/mg-483-provider-profile-ids.md](../../docs/round3/research/mg-483-provider-profile-ids.md) (S403, S404, S405).

## R1 Deterministic vs random IDs
**Decision**: deterministic truncated SHA-256 over the versioned canonical tuple (kind, origin, model).
**Rationale**: The same configuration on another computer resolves automatically. The inputs are nonsecret, so the hash reveals nothing beyond what the descriptive fields already show. 64 bits makes collisions among at most 256 local profiles negligible.
**Alternatives**: random UUIDs (every import would be "missing"); the raw tuple as the ID (not opaque, long, and leaks formatting).

## R2 Origin, not URL (S404)
**Decision**: the RFC 6454 origin, with the default port omitted. Base paths such as `/v1` are dropped. User info, query and fragment are refused.
**Rationale**: a stable identity, and no place for tokens.

## R3 Secret detection (S405)
**Decision**: reuse MG-179 `redactText` with an empty policy. Any reported path, e-mail or secret counts as a refusal. JSON keys that look like secrets are refused on import.
**Alternatives**: a new regex set (rejected: it would duplicate the privacy layer's detection and drift).

## R4 Existing code inspected
- `mg::qt::ProviderSettings` (MG-172) and `capabilitiesFor` give kind, endpoints, models and capabilities.
- `mg::ai::sha256Hex` lives in core/project.h. The existing `qt::ModelProfile` (MG-063) is an unrelated model-parameter preset; the name `ProviderProfile` avoids a clash.
