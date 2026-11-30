# Quickstart: MG-171 validation

No network beyond 127.0.0.1; fake key; offscreen GUI.

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_consent|test_consent_dialog|test_studio|governance.threat_model"
```

Expected: zero connections before a grant; session vs persistent semantics; per destination/model;
limits enforced with exact connection counts; revoke cancels the in-flight request and the two queued
ones never start (one connection, well under the 20 s limit); dialog shows every disclosure field,
defaults to "Do not allow", names all controls; threat model clean with T09 updated.
