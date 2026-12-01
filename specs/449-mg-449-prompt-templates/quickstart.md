# Quickstart: MG-449

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_templates|test_template_panel"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.composer_templates
```

Expected: every built-in template passes the safety scan and renders a valid brief whose description equals the
preview; every refusal case fails with its own code. See [contracts/templates.md](contracts/templates.md).
