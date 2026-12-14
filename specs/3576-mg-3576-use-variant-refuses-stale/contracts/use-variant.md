# Contract: use variant (MG-3576)

```cpp
namespace mg::edit {
// variant.other_song, variant.unchanged, regen.lock_violation, regen.outside_scope; base untouched on refusal.
Result<ScopedProposal> adoptVariant(const Composition& base, std::string baseToken, const Composition& variant);
}
namespace mg::gui {
Status VariationBrowser::useCandidate(std::size_t i);  // variant.unknown, variant.stale, adoptVariant's codes, approve's code
}
```

Message of `variant.stale`: "the song changed after these variations were made; nothing was changed. Make variations again."
