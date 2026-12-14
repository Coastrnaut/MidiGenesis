# Contract: selection proposal (MG-3575)

```cpp
namespace mg::edit {
Result<SelectionProposal> proposeSelectionRegeneration(const Composition& base, std::string baseToken, StableId track,
                                                       Tick selectionStart, Tick selectionEnd, std::uint64_t seed);
Result<SelectionProposal> proposeExtensionInsert(const Composition& base, std::string baseToken, StableId track,
                                                 Tick selectionStart, Tick selectionEnd, std::vector<Note> fresh);
std::string selectionProposalText(const Composition& base, const SelectionProposal& p);
}
```

Refusals (nothing proposed, `base` untouched): `regen.no_selection` (end <= start), `regen.no_track`, `regen.locked` (locked track, or locks cannot be read, or the region is fully locked), `regen.outside_scope`, `regen.lock_violation`, `extension.empty` (no note left inside the selection), and the `regenerateRegion` errors.

Window: `actionRegenerate` (Ctrl+R) and `actionGenerateExtension` make a proposal; the status-bar buttons `acceptSelectionProposal` and `discardSelectionProposal` (in the widget `selectionProposalBar`) finish it. Accept on a changed song: `selection.stale`, message "the song changed after this proposal was made; nothing was changed. Make a new proposal."
