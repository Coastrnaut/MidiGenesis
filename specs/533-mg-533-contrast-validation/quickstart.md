# Quickstart: MG-533

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "contrast_audit|test_studio|focus_traversal|accessible_naming|design\."
```

Expected: 0 non-exempt pairs below target in light, dark and high contrast; the document equals the live audit; no conformance claim. Owner (optional): Accessibility Insights Color Contrast Analyzer on the running studio, recorded separately.
