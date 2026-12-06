# Contract: MGL fix-its (MG-750)

Library (mg_core, Qt-free, include/midigenesis/mgl/fixits.h):
- `fixedCodes()`: the 14 covered codes, sorted.
- `computeFix(const Diagnostic&, std::string_view text) -> std::optional<Fix>`; `attachFixes(std::vector<Diagnostic>&, std::string_view text)`.
- `applyFix(std::string_view text, const Fix&) -> Result<std::string>` (errors `mgl.fix.overlap`, `mgl.fix.range`,
  `mgl.fix.form`); `applyFixJson(const Json&, const Fix&) -> Result<Json>`.
- `fixesToJson(const Diagnostic&) -> Json` array.

JSON (additive, written only when the list is non-empty), on every diagnostic of `midigenesis mgl validate --json`,
MCP `mgl_validate` and the studio plan diagnostics:

```json
"fixes": [{"rationale": "replace 'bass_octav' with the registered engine 'bass_octave'",
           "edits": [{"start": 27, "end": 37, "replacement": "bass_octave"}]}]
```

JSON input: `"edits": [{"pointer": "/tracks/0/engine", "value": "bass_octave"}]`.

Fixes are offered only: no surface applies them. Covered codes and strategies: plan.md §Design 2.
