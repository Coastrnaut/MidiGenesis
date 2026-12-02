# Implementation Plan: MG-588 Automatic provider parameters

**Branch**: `588-mg-588-automatic-provider-parameters` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/588-mg-588-automatic-provider-parameters/spec.md`

## Summary

A pure core derivation `mg::ai::deriveParameters(ModelMetadata, ParameterOverrides)` turns model metadata into nine
values, each with a source. The metadata comes from the Claude model list (`max_input_tokens`, `max_tokens`,
`capabilities`) or from the local server. The source is the provider list, the local server, the documented family table,
a default, or an override. A Qt service `mg::qt::ProviderParameterStore` keeps the following per provider kind in the
user's settings: the overrides, the derived snapshot and the metadata. It applies the derived values to
`ProviderSettings`: output limit, timeout, requests per session, Claude effort, and local context and flags. MG-587's
commit port calls it on connect. A reusable `mg::gui::ProviderParametersPanel` shows every row with its source and
offers overrides, apply and reset. The Connect Claude dialog embeds it under an "Advanced" toggle. MG-589 calls
`metadataFromLocalModel` + `ProviderParameterStore::deriveAndApply` for detected local models.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (`mg::Json`, `BudgetLimits`, `ListedClaudeModel` from MG-587), mg_qtsupport (QSettings,
ProviderSettings), mg_gui (Qt Widgets)
**Storage**: per-user QSettings group `providers/parameters/<claude|local>/` (`overrides`, `derived`, `metadata` as JSON
text, version 1); `providers/claude/effort` (new optional ProviderSettings field). No secret.
**Testing**: Qt-free `core.model_parameters` (core_standalone, every preset), QtTest `test_provider_parameters`
(store + connect integration with the MG-587 scripted mock), QtTest `test_provider_parameters_panel` (offscreen)
**Target Platform**: Windows x64
**Project Type**: desktop application
**Performance Goals**: derivation is O(1); not timed
**Constraints**: core Qt/network-free; no provider contact for parameters; overrides validated before saving
**Scale/Scope**: 9 parameters, 2 provider kinds, 15 family table rows

## Constitution Check

| Principle | Status |
|---|---|
| II Offline deterministic core | Pass: pure derivation; nothing fetched on start |
| III Safe integrations | Pass: modest caps (50 requests and 2,000,000 tokens per Claude session); effort defaults to medium |
| V Test-first | Pass: core check red against a stub first |
| VI Honest claims | Pass: table values cited (S1032/S1033); defaults labelled as defaults; no real model run |
| VII Privacy | Pass: overrides and snapshots hold no secret |
| Studio 2.0 | Pass: provider settings only; durable workspace untouched |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/ai/model_parameters.h      # core derivation (shared with MG-589)
src/ai/model_parameters.cpp
include/midigenesis/qt/provider_parameters.h   # ProviderParameterStore (settings persistence, apply)
src/qt/provider_parameters.cpp
include/midigenesis/qt/providersettings.h       # + claudeEffort (persisted providers/claude/effort), claudeConfigFrom sets effort
src/qt/providersettings.cpp
src/qt/claude_connect_service.cpp               # applyProfile derives and applies (MG-587 integration)
src/gui/provider_parameters_panel.h/.cpp        # Advanced panel
src/gui/connect_claude_dialog.h/.cpp            # Advanced toggle + panel
tests/core_standalone/model_parameters_check.cpp
tests/qt/test_provider_parameters.cpp
tests/gui/test_provider_parameters_panel.cpp
docs/round4/research/mg-588-automatic-provider-parameters.md
docs/guides/provider-operations.md              # "Automatic parameters" section
```

## Design

### Derivation order (per value)

1. An override wins when it is valid. The codes are `params.context`, `params.output`, `params.effort`,
   `params.timeout`, `params.requests` and `params.budget`.
2. Then provider-reported metadata.
3. Then the family table, keyed by the display-name family the provider reports (longest prefix at a version boundary; product sources hold no model ids, MG-172 guard). Claude only.
4. Then a conservative default.

Per-request output = min(8,192 Claude / 4,096 local, model maximum, context / 4, 64,000). Effort = "medium" if the model
offers it, else not sent. Tool use is on for Claude (S1032: all current models support it). For local models it is the
server's flag, or on by default.

### Persistence and re-validation

`ProviderParameterStore::deriveAndApply(metadata)` follows these steps:

1. Load the overrides for the kind.
2. Derive. If an override is invalid for this model, drop that override, record a notice and derive again.
3. Save the cleaned overrides, the snapshot and the metadata.
4. Write `ProviderSettings`:
   - `limits.maxOutputTokens = requestOutputTokens`
   - `limits.timeoutSeconds`, clamped to 600 for Claude
   - `limits.maxRequestsPerSession`
   - `claudeEffort` (Claude)
   - `local.contextTokens`, `local.supportsTools`, `local.supportsStructuredOutput`, `local.timeoutSeconds` (local)

`apply(overrides)` validates against the saved metadata first. An invalid override returns the error and writes
nothing. `reset()` clears the overrides and derives again.

### Threading

Everything runs on the window thread (settings I/O only, no network).

### Effort into requests

`ProviderSettings::claudeEffort` is stored in `providers/claude/effort`. Only a valid effort level is loaded.
`claudeConfigFrom` copies it into `ClaudeConfig::effort` (MG-181 sends it as `output_config.effort`). When it is empty,
the request body is byte-identical to before.

## Complexity Tracking

One edit to a shared file (`providersettings.h/.cpp`, a trailing field), justified by FR-011. It stays
backward-compatible: an absent key loads as empty.
