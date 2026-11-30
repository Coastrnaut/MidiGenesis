# Contract: MGL preview and dry run (MG-160)

```cpp
namespace mg::mgl {
PreviewReport previewCompile(const Document& doc, const PreviewOptions& options = {});
PreviewReport previewTransaction(const Project& project, const Transaction& tx, const PreviewOptions& options = {});
}
```

1. No generator is invoked; inputs are const and unchanged.
2. `previewCompile` reports the same error codes as `compile` for invalid plans and, with `base`, the compile's lock and time-map
   refusals (`mgl.compile.locked_track`, `locked_section`, `locked_chord`, `timeline_mismatch`). `mgl.preview.too_large` (error)
   when `noteUpperBound` exceeds `limits.maxNotes`.
3. `previewTransaction` returns `ok` iff `applyTransaction` would succeed, otherwise the same error code at the same `/ops/i`,
   except failures that only generation can reveal (an engine error inside a compile), which the dry run cannot predict.
4. Deterministic; no clocks; no I/O.
