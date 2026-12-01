# Contract: harmony lane (Qt-free, `mg::arrange`)

```cpp
HarmonyLane buildHarmonyLane(const Composition& song);
Result<ChordRef> chordRef(const Composition& song, std::size_t index);
Result<HarmonyPreview> previewHarmonyEdit(const Composition& song, const HarmonyEdit& e);
Status commitHarmonyEdit(Composition& song, const HarmonyEdit& e, const std::string& expectedFingerprint);
```

- Building the lane and previewing never modify `song`.
- Chord edit kinds (SetSymbol, SetSpan, DeleteChord, SetLock) must carry a `ChordRef`. That reference must still match
  the song (same fingerprint, and the chord at `index` has the same start, duration and symbol).
- `commitHarmonyEdit` returns `harmony.stale_preview` if the song's fingerprint differs from the expected one.
  Otherwise it sets the song to exactly the preview's result.
- The studio commits through `StudioDocument::apply(preview.label, commit)`, which is one undo step.
