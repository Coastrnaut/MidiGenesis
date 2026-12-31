# Quickstart

```bash
ctest --test-dir build/t-core -C Release -R '^core\.(mg5278_correction_link|inline_correction|revision_request)' --output-on-failure
ctest --test-dir build/t-qt -C Release -R '^test_inline_correction_panel$' --output-on-failure
```

Expected: all green. On `6ce317f03b` with only the new tests added, `core.mg5278_correction_link` and the panel's new case are red.
