# Quickstart: validating MG-487

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_payload_inspector|test_payload_inspector_dialog|test_privacy_payload|test_provider_studio|test_provider_factory|test_consent_gate|test_claude_messages|test_local_compatible|test_streaming_claude"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug
```

Expected results:
- After approval, the mock server's received body equals the preview body (same SHA-256).
- Changed, unapproved or reused approvals: 0 additional connections, and the codes are `payload.mismatch` / `payload.not_approved`.
- The rendered preview and failure messages never contain the fake key, token or registered secrets.
- In the studio, Cancel sends nothing, and a toggle change re-renders before Send.
