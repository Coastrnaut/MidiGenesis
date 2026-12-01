# Quickstart: MG-505 Revision request

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.revision_request|test_revision_request_panel|core.inline_correction"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.revision_request
```

Expected: `revision_request_check: OK`; the panel test passes offscreen with a scripted sender (no provider contacted).
See [contracts/revision-request.md](contracts/revision-request.md).
