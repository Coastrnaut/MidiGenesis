# Quickstart: MG-3927

Build `mg_core_tests`, `mg_evidence`, `midigenesis` and `midigenesis_studio_core`, then:

```
ctest --preset agent-ninja-release -R "^evidence\.bundle_schema_shapes$" --output-on-failure
```

Expected: `bundle_schema_shapes: OK`. Before the fix, BSS-011 fails for bundle write, verify, lineage write and check
(2 shapes) and BSS-020 fails (`{"hello":1}` matches).
