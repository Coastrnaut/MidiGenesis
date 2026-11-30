# Contract: MGL compiler (MG-157)

```cpp
namespace mg::mgl {
CompileResult compile(const Document& doc, const CompileOptions& options = {});
RequestProjection toComposeRequest(const Document& doc, std::uint64_t seed = 1);
}
```

Behaviour (normative; see spec Clarifications for the full rules):

1. Errors from `validateSemantics`, `buildTimeline`, `compileArrangement`, `realizeHarmony`/`applyHarmony`, `resolveMotifs`
   and `applyPatches` are returned unchanged and no composition is produced.
2. Output composition: skeleton (title, time map, key, sections, tracks), chords, generated notes per active unmuted cell,
   tiled themes, retained locked base material, patches; `seed` = options.seed; metadata `mgl.compiler=mgl-compile-1`,
   `mgl.seed`, `mgl.source_sha256` (SHA-256 hex of `dumpCanonical(doc)`).
3. Determinism: same `dumpCanonical(doc)` and seed ⇒ identical composition JSON and identical canonical MIDI bytes.
4. Locks (base given): `mgl.compile.timeline_mismatch`, `mgl.compile.locked_section`, `mgl.compile.locked_chord`,
   `mgl.compile.locked_track`; locked tracks and notes retained exactly.
5. Other errors: `mgl.compile.engine_failed`, `mgl.compile.too_large`, `mgl.compile.invalid_score`.
6. Notes: `mgl.compile.unrealized`, `mgl.compile.empty_track`, `mgl.compile.clipped`, `mgl.compile.no_sections`,
   `mgl.compile.request_lossy`.
7. No I/O, no network, no Qt.
