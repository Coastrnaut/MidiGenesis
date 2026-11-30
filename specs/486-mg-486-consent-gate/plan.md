# Implementation Plan: MG-486 Consent gate

**Branch**: worktree branch (spec dir `486-mg-486-consent-gate`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Dependency divergence**: The nominal predecessor MG-485 (budget ledger) needs workspace persistence (MG-317+), which is still being built. The lead moved MG-486..MG-489 ahead of it. This feature uses only MG-171 (consent store), MG-482 (factory), MG-483 and MG-484, all on main.

## Summary

MG-171 already has a consent store, a consent-gated decorator, embedded consent checks in both adapters, and a factory rule (`factory.consent_missing`). The loopback exemption, however, is implicit: it lives in `localCompatibleCapabilities(remote)` (`requiresConsent = remote`) and is repeated in `listCompatibleModels`. MG-486:

1. Adds a Qt-free **consent policy** (`include/midigenesis/ai/consent_policy.h`): `LoopbackConsent {Exempt, Require}` (default Exempt), `ProviderAction {Generate, StatusCheck, ModelList}`, and one rule `consentRequired(kind, remote, policy, action)`. Status checks and model listing get no exemption. `applyConsentPolicy(caps, policy)` can only strengthen `requiresConsent`.
2. Makes every path use that rule. The OpenAI-compatible adapter's `capabilities()` and its send check, `listCompatibleModels`, `capabilitiesFor(ProviderSettings)` and the factory all evaluate it. The policy travels in `LlmEndpointConfig::consentPolicy`, and the factory also checks it itself, so a substituted (mock) adapter cannot weaken it.
3. Persists the policy in provider settings (`providers/consent/loopback` = `exempt` | `require`; missing → exempt, anything else → require) and adds a Models-panel checkbox.
4. Makes the studio compose path and the composer session ask for loopback consent under "require". Both reuse the existing dialog and grant sites. Status checks refuse without prompting.
5. Reports what the factory decided in `ChainRecord`: `consentRequired` and `consentSource` (`gate`, `embedded` or `none`).
6. Adds the architecture rule `consent-grant-user-sites-only`: `ConsentStore::grant` may be called only from the user-prompt sites (consent dialog, MainWindow compose, composer session, provider studio) and the explicitly invoked smoke tool, so no provider, orchestration or resume code can re-authorize.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (ai provider contract); Qt 6 Core/Network/Widgets in the service layer and studio
**Storage**: per-user QSettings (`providers/consent/loopback`), unchanged consent grants (`consent/<hash>`)
**Testing**: QtTest. New `tests/qt/test_consent_gate.cpp` (loopback `MockHttpServer` counting connections across every entry point, model listing, revocation, restart and policy). New `tests/unit/test_consent_policy.cpp` (Qt-free rule). `core.provider_routing`-style Qt-free check extended (`tests/core_standalone/provider_routing_check.cpp`). Settings round trip in `test_provider_settings`. `scripts/arch_check.py` rule with a negative fixture in `tests/scripts` if present.
**Target Platform**: Windows x64
**Constraints**: zero requests without consent; default behaviour unchanged (NFR-002); core Qt-free (NFR-001)

## Constitution Check

- II (local-first, offline core): the rule is pure C++ in mg_core; no network. Pass.
- III (safe optional integrations): consent required before any contact; one rule for all paths. Pass.
- V (test-first): a red-phase build log is recorded before implementation. Planned.
- VII (privacy): consent records hold only destination/provider/model; the policy is a two-value setting. Pass.
- Studio 2.0 (common consent pipeline, no automatic contact on reopen): enforced by the factory and the grant-site rule. Pass.

Post-design re-check: no violations; no complexity exemptions needed.

## Design

```cpp
namespace mg::ai {  // consent_policy.h (Qt-free)
enum class LoopbackConsent { Exempt, Require };
std::string loopbackConsentName(LoopbackConsent);          // "exempt" | "require"
LoopbackConsent parseLoopbackConsent(std::string_view v);   // "exempt" -> Exempt; anything else -> Require
struct ConsentPolicy { LoopbackConsent loopback = LoopbackConsent::Exempt; };
enum class ProviderAction { Generate, StatusCheck, ModelList };
std::string providerActionName(ProviderAction);
// Claude: always; LocalCompatible: remote, or loopback under Require; Offline/Mock: never. The action never exempts.
bool consentRequired(ProviderKind kind, bool remote, const ConsentPolicy& p, ProviderAction a = ProviderAction::Generate);
ProviderCapabilities applyConsentPolicy(ProviderCapabilities c, const ConsentPolicy& p);  // only ever sets requiresConsent
}
```

Qt service layer:
- `LlmEndpointConfig::consentPolicy` (trailing member). `OpenAiCompatibleProvider::capabilities()` returns `applyConsentPolicy(...)`, and its send check uses it.
- `listCompatibleModels`: `consentRequired(LocalCompatible, !loopback, c.consentPolicy, ModelList)`.
- `ProviderSettings::loopbackConsent`, load/save, `localConfigFrom` copies it, `capabilitiesFor` applies it.
- `ProviderFactory::build`: `required = adapter caps.requiresConsent || consentRequired(spec.kind, remote, policy, actionFor(entry))`, where `actionFor` maps ProviderStudioCheck/ModelsConnectionTest to StatusCheck. If required and no gate and no embedded check: `factory.consent_missing`. If required with a gate, the gate is forced to check even when the adapter's own capabilities would not say so (new `ConsentGatedProvider` constructor flag `alwaysRequire`).
- `ChainRecord::consentRequired`, `ChainRecord::consentSource`.

Studio:
- `ModelManager`: checkbox "Ask before contacting model servers on this computer". It edits `prov_.loopbackConsent`, persists, and `approvedLlm()` copies the policy.
- `MainWindow::composeWithLocalLlm`: when `consentRequired`, prompt via the shared `ensureConsent(request)` (extracted from the Claude path) and attach the epoch check.
- Composer session supplier: for a local route under "require", set `o.consentStore`/`o.consentRequest`/`a.request`. The panel's existing prompt then runs because the chain's capabilities report `requiresConsent`.

Thread boundaries: unchanged. `ConsentStore` is GUI-thread only; job-thread chains use the embedded epoch check.

## Project Structure

```text
include/midigenesis/ai/consent_policy.h       (new)
src/ai/consent_policy.cpp                     (new)
include/midigenesis/qt/{llm,consent,provider_factory,providersettings}.h
src/qt/{llm,localserver,consent,provider_factory,providersettings}.cpp
src/gui/{panels,mainwindow,mainwindow.h? ,panels.h}
docs/architecture/dependency-rules.json, docs/architecture/adr/0007-unified-provider-factory.md (rule note)
tests/unit/test_consent_policy.cpp            (new)
tests/qt/test_consent_gate.cpp                (new)
tests/qt/test_provider_settings.cpp           (round trip case)
tests/core_standalone/provider_routing_check.cpp (Qt-free rule smoke)
docs/guides/provider-operations.md, docs/round3/research/mg-486-consent-gate.md, docs/research/{sources.json,source-register.md}
```

## Test plan (proof)

- Zero requests on denial: for each `ProviderEntryPoint`, a chain is built with a loopback `MockHttpServer`, and its consent check returns false (Claude in LocalOnly mode against loopback, and local compatible under "require"). The result kind is ConsentRequired and `srv.connections == 0`. `listCompatibleModels` under "require" also gives 0 connections.
- Factory refusal: "require" plus no consent source gives `factory.consent_missing`; the default policy builds (MG-171 regression).
- Revocation: grant, send (1 connection), revoke, send (refused `consent.revoked`), re-grant, send again on the same chain (still refused). 1 connection in total.
- Restart: a session grant, then a new `ConsentStore` on the same file has no grant, a chain built on it is refused, and there are 0 connections. A revoked persistent grant stays absent after reopen.
- Policy persistence: round trip; a missing key loads as exempt and garbage loads as require.
- Capability agreement: `capabilitiesFor(ps)` and the adapter caps report `requiresConsent` under "require".
- Arch: the rule passes on the tree. A fixture snippet calling `.grant(` in `src/orchestration` is reported (checker self-test, if the existing test harness supports fixtures; otherwise a unit run of `arch_check.py --root` on a temp tree).

## Complexity Tracking

None.
