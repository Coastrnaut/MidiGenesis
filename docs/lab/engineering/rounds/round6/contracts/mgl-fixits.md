# Contract: MGL fix-its (MG-750)

Copy of specs/750-mg-750-machine-applicable-fixes-for-the-most-frequent-d/contracts/mgl-fixits.md (MG-750, R6-170).

Library (mg_core, Qt-free, include/midigenesis/mgl/fixits.h):
- `fixedCodes()`: the 14 covered codes, sorted.
- `computeFix(const Diagnostic&, std::string_view text) -> std::optional<Fix>`; `attachFixes(std::vector<Diagnostic>&, std::string_view text)`.
- `applyFix(std::string_view text, const Fix&) -> Result<std::string>` (errors `fix.overlap`, `fix.range`,
  `fix.form`); `applyFixJson(const Json&, const Fix&) -> Result<Json>`.
- `fixesToJson(const Diagnostic&) -> Json` array.

JSON (additive, written only when the list is non-empty), on every diagnostic of `midigenesis mgl validate --json`,
MCP `mgl_validate` and the studio plan diagnostics:

```json
"fixes": [{"rationale": "replace 'bass_octav' with the registered engine 'bass_octave'",
           "edits": [{"start": 27, "end": 37, "replacement": "bass_octave"}]}]
```

JSON input: `"edits": [{"pointer": "/tracks/0/engine", "value": "bass_octave"}]`.

Fixes are offered only: no surface applies them. Strategies: plan.md §Design 2.

Covered codes, in ranking order (research R1): taxonomy codes `mgl.sem.duplicate_name`, `mgl.sem.unknown_engine`,
`mgl.sem.unknown_param`, `mgl.arr.unknown_instrument`; then `mgl.sem.unknown_reference`, `mgl.parse.unclosed_block`,
`mgl.sem.param_range`, `mgl.sem.range`, `mgl.arr.channel_conflict`, `mgl.sem.unknown_role`, `mgl.sem.unknown_scale`,
`mgl.parse.missing_header`, `mgl.parse.duplicate_statement`, `mgl.parse.bad_enum` (14).
