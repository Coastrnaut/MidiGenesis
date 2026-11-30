# Contract: provider_smoke (test tooling)

```text
provider_smoke --key-file PATH --out-root DIR [--revision SHA] [--skip-claude] [--skip-local]
               [--local-endpoint http://127.0.0.1:1234/v1] [--local-model qwen/qwen3.8-27b]
```

Exit codes: 0 completed (each section accepted or honest fallback), 2 usage, 3 a section blocked (see evidence),
4 tool error (nothing or only part written).

Library (`tests/tools/provider_smoke_lib.h`, namespace `mgsmoke`):

- `bool isApprovedClaudeModelId(const QString&)` - `claude-opus-5-5` or `claude-opus-5-5-YYYYMMDD`.
- `mg::Result<QUrl> validateClaudeBase(const QString& base, bool allowLoopbackMock)` - codes `smoke.endpoint`.
- `mg::qt::NetworkSettings claudeNetworkSettings()` - approved-remote, allowlist exactly `api.anthropic.com:443`.
- `class ScopeGuard` - `takeListing()`, `takePlanRequest()`, `close()`, counters.
- `class ScopedProvider : mg::ai::ModelProvider` - refuses with `smoke.scope_exhausted` (nothing sent) when the guard
  refuses, and with `smoke.output_cap` when a request asks for more than the cap.
- `ModelListing listClaudeModels(base, network, key, guard, cancel)` - one guarded GET; refused when the guard is spent.
- `mg::Result<SmokeOutput> runSmoke(const SmokeConfig&, const QString& outRoot)` - errors `smoke.endpoint`,
  `smoke.model_scope`, `smoke.io`, `smoke.secret_in_evidence`; refusals happen before any directory or request.
- `QStringList scanForSecrets(const QString& dir, const QStringList& secrets)` - files containing any secret,
  any e-mail address of the given list, or an `sk-ant-` token.

Requests sent to the Claude host, in order: `GET /v1/models?limit=100`, `POST /v1/messages` (plan), optionally
`POST /v1/messages` (repair). Nothing else.
