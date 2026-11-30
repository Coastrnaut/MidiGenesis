# Contract: consent policy (MG-486)

- `mg::ai::consentRequired(kind, remote, policy, action)`: pure; see data-model.md.
- `mg::ai::applyConsentPolicy(caps, policy)` returns caps with `requiresConsent = caps.requiresConsent || consentRequired(caps.kind, caps.remote, policy)`; it never clears the flag.
- `ProviderFactory::build`: error `factory.consent_missing` when consent is required (adapter caps or policy) and neither `consentStore` + `consentRequest` nor an embedded `consent` check is supplied. No adapter request can happen.
- `ConsentGatedProvider(inner, store, request, alwaysRequire=false)`: when `alwaysRequire` is set, the gate checks even if the inner capabilities do not require consent.
- `listCompatibleModels`: `consent.required` when consent is required for action model_list and the check is missing or false; 0 requests.
- Settings key `providers/consent/loopback`: `exempt` | `require`.
- Architecture rule `consent-grant-user-sites-only`: `.grant(`/`->grant(` only in src/gui/consentdialog.cpp, src/gui/mainwindow.cpp, src/gui/composer_session.cpp, src/gui/provider_studio.cpp, src/qt/consent.cpp and tests/tools/provider_smoke_lib.cpp (an explicitly invoked owner tool).
