# MG-483 Provider profile IDs: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S403-S405). Each
was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S403 | Anthropic, Models overview | "Latest models" notes ("Claude API ID"), "Using the Models API" | Every Claude model ID is a pinned snapshot. The Models API reports per-model limits and capabilities. | The exact model ID is a stable, nonsecret identity component. Capability fields mirror what a provider can report, but MidiGenesis takes them from user configuration and never queries automatically. | Display names or aliases (not stable). | `test_provider_profile`: identity and round trip. |
| S404 | IETF RFC 6454, The Web Origin Concept | Section 4 (origin of a URI), section 6.2 (ASCII serialization) | An origin is the triple (scheme, host, port), with scheme and host lower-cased and the default port used when none is given. Its serialization is scheme "://" host, with ":" port appended only when it differs from the default. | The endpoint part of a profile is the RFC 6454 origin, never a full URL. Path, query, fragment and user info are dropped or refused, so two spellings of the same endpoint give one ID and no credential can ride along in user info. | Store the full base URL (rejected: different spellings would give different IDs, and URLs may carry tokens). | `canonicalOrigin` cases: case, default port, trailing path, user info refused. |
| S405 | OWASP, Secrets Management Cheat Sheet | Section 1 (Introduction), 8 (Detection), 8.2 (types of secrets) | Secrets often end up in plaintext source or configuration files. Detection should run before commit and cover API keys, tokens, passwords and private keys. | Profiles and references are configuration that travels with projects, so they must refuse secret-shaped values by construction (FR-003). Keys stay in Credential Manager (MG-169). | Trust callers to never pass a key (rejected: defence in depth). | Secret, e-mail and path refusal tests; settings file scan for key text. |

Limitations: living documents. RFC 6454 is a stable standard. Nothing was validated against a real provider.
