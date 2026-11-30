# Quickstart: MG-180 Session audit and replay

No network beyond 127.0.0.1 mocks; no key; no model.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_audit|core.provider_ops|test_privacy|test_local_compatible|governance.threat_model"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.provider_ops
```

Expected: `test_audit_replay::replayReproducesAcceptedScore` produces the same MIDI SHA-256 from an
encrypted, redacted transcript after the mock server is gone; divergence/exhaustion/no-transcript
are typed; audit files hold no key, paths or personal terms; encrypted files hold no readable
transcript text; the audit JSON carries the nondeterminism note.
