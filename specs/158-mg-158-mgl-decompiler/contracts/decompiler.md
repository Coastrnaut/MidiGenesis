# Contract: MGL decompiler (MG-158)

```cpp
namespace mg::mgl {
DecompileResult decompile(const Composition& c);
DecompileResult decompileMidi(const std::vector<std::uint8_t>& smfBytes);
RoundtripProjection roundtripProjection(const Composition& c);
}
```

1. `compile(*decompile(c).document)` (any seed) has `roundtripProjection` equal to `roundtripProjection(c)` minus the reported
   unsupported events (dropped overlaps/duplicates/pressure/program changes/unrepresentable items, dropped harmony).
2. Diagnostics: warnings `mgl.decompile.pressure`, `program_change`, `overlap`, `duplicate_control`, `unrepresentable`, `chord`,
   `sections`; notes `mgl.decompile.lock`, `motif`, `key_change`, `mute_solo`, `engine`, `metadata`, `chord_split`, `rename`,
   `section_fill`, `import`; error `mgl.decompile.midi`. Messages give the count; `path` gives the first score location.
3. The plan validates (`validateSemantics`) and formats canonically.
4. Deterministic; no I/O; no Qt.
