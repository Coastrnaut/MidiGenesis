# Quickstart: MG-442 Arrangement templates

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.arrangement_templates|test_arrangement_template_panel|core.section_edit|test_arrangement_templates"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R arrangement_templates
```

Expected: all pass; `core.arrangement_templates` prints `arrangement_templates_check: OK` and the measured
100,000-note adaptation time (measurement only). Main branch head token unchanged after every creation is asserted.
