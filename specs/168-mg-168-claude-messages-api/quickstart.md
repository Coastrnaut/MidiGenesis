# Quickstart: MG-168 validation

No network access and no API key are needed or used. Tests use a 127.0.0.1 mock server and the fake
key `test-key-not-real-0000`.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_claude_messages|test_provider_local|test_llm_client|test_netpolicy|governance.threat_model"
```

Expected: request contract (path, `anthropic-version: 2026-10-21`, `authorization: Bearer`, no
`x-api-key`, JSON body without sampling fields), golden stop reasons, error table, zero connections
for offline/not-allowlisted/no-credential/no-model, key absent from failure text.

Real Claude call: **not part of this feature** (MG-181, owner-run with the owner's key and consent).
