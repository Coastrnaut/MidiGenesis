# Quickstart: validating MG-486

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "test_consent|test_consent_gate|test_consent_policy|test_provider_factory|test_provider_settings|test_local_compatible|test_provider_entrypoints|test_composer_session|core.provider_routing|governance.arch"
python -I scripts/arch_check.py
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.provider_routing
```

Expected results:
- Every refused path reports consent_required, and the loopback fake server counts 0 connections.
- Revoke, then re-grant on the same chain: still refused; 1 connection in total.
- New store after a session grant: refused, 0 connections.
- Default policy: loopback chains build and send as before.
- The arch check is clean, and a grant call outside the user-prompt sites is reported.
