# Implementation Plan: MG-483 Provider profile IDs

**Branch**: worktree branch (spec dir `483-mg-483-provider-profile-ids`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The predecessor MG-482 is done in this branch. MG-481 is pending. Both are moved forward as P0 provider-pipeline prerequisites (autocreator.md section 7). The workspace (MG-317+) does not exist yet, so persistence goes to settings.

## Summary

The Qt-free contract lives in `include/midigenesis/ai/provider_profile.h` and `src/ai/provider_profile.cpp` (mg_core: no Qt, no network, no I/O). It provides:

- canonical origin
- deterministic opaque IDs `pp_<16 hex>` (SHA-256 via the core's `sha256Hex`)
- profile validation that refuses secrets, e-mail addresses and paths, reusing MG-179 `redactText` detection
- JSON round trip, references, a registry and resolution with actionable missing-profile messages

The Qt adapter lives in `include/midigenesis/qt/provider_profiles.h` and `src/qt/provider_profiles.cpp`. It derives a profile from `ProviderSettings` and loads/saves the registry in `QSettings` group `providerProfiles/` (version 1, a JSON text value). `ModelManager::persistProvider()` registers the current profile.

## Technical Context

**Language/Version**: C++20 (MSVC /W4 /WX)
**Primary Dependencies**: mg_core Json, sha256Hex, privacy redaction; Qt Core (QSettings) in the adapter only
**Storage**: per-user QSettings (INI in tests); the workspace later
**Testing**: `tests/unit/test_provider_profile.cpp` (core, QtTest harness only), `tests/core_standalone/provider_routing_check.cpp` (pure core; shared with MG-484), `tests/qt/test_provider_profiles_store.cpp`, plus an added case in `tests/gui/test_provider_panel.cpp`
**Target Platform / Type**: Windows desktop; library and GUI
**Performance/Scale**: at most 256 profiles; trivial cost
**Constraints**: mg_core stays Qt- and network-free (the arch rules enforce this); no secrets

## Constitution Check

- II (Qt-free core): the contract is in mg_core and the persistence is in the service layer. Pass.
- VII (privacy, no secrets in projects): refusal is built in and tested. Pass.
- V (test-first): a red-phase log before implementation. Pass (planned).
- Studio 2.0 rule "No credentials in workspace": the reference format carries only nonsecret fields. Pass.

## Design

### Identity
`canonicalOrigin(url)`:
- accepts `http` and `https`; the host must be non-empty
- lower-cases scheme and host
- drops the default port (80/443)
- refuses user info (`profile.origin_userinfo`)
- ignores a path only when it is empty or a plain path (the `/v1` base path is dropped, because the origin names the server)
- refuses a query or fragment (`profile.origin_query`)
- offline: empty origin

`deriveProfileId(kind, origin, model)` = `"pp_" + sha256Hex("midigenesis.provider-profile/v1\n" + kindName + "\n" + origin + "\n" + model).substr(0, 16)`.

### Validation (codes)
`profile.kind`, `profile.model` (empty, more than 128 characters, or characters outside `[A-Za-z0-9._:/@-]` with an alphanumeric first character), `profile.secret` (redaction found a secret or e-mail in model or label; a path in the label; a model that starts like a path: `/`, `\` or a drive letter. Model ids legitimately contain `/`, e.g. `qwen/qwen3.8-27b`, so path detection is not applied to the rest of a model id. The origin is checked structurally instead: no user info, query or fragment) (analysis finding A1, resolved before implementation), `profile.label` (more than 80 characters), `profile.id` (bad format or mismatch), `profile.json` (wrong type), `profile.secret_field` (a JSON key matching key, token, secret, password or authorization), `profile.too_many` (more than 256), `profile.origin_*`.

### Resolution
`resolveReferences(refs, registry)` returns `{resolved, missing}`. Each missing entry carries `message`:

"Provider profile pp_… (claude at https://api.anthropic.com, model M) is not configured on this computer. Configure this provider and model in the Provider studio, or assign the affected roles to another provider or to offline; the affected work stays offline until then."

The offline profile (fixed ID, `kind offline`, model `algorithmic`) always resolves.

### Qt adapter
- `profileFromSettings(const ProviderSettings&)`: the Claude endpoint (empty means the official origin) or the local endpoint. Capabilities come from `capabilitiesFor` and `local.contextTokens`. Offline gives the offline profile.
- `loadProviderProfiles(QSettings&)`: invalid data loads as an empty registry with the offline profile.
- `saveProviderProfiles(QSettings&, registry)`.

## Project Structure

```text
include/midigenesis/ai/provider_profile.h, src/ai/provider_profile.cpp         (core)
include/midigenesis/qt/provider_profiles.h, src/qt/provider_profiles.cpp       (settings adapter)
src/gui/panels.{h,cpp}                                                          (register on persistProvider; accessor)
tests/unit/test_provider_profile.cpp, tests/qt/test_provider_profiles_store.cpp, tests/core_standalone/provider_routing_check.cpp
```

## Complexity Tracking

None.
