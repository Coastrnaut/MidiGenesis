# Contract: proposal overlay (mg::roll, Qt-free)

```cpp
std::uint64_t sceneFingerprint(const Scene& scene, const TimeMap* timeMap);
enum class ChangeKind : std::uint8_t { Added, Removed, Changed };
struct ProposalEntry { ChangeKind kind; StableId noteId; NoteItem before, after; bool locked; std::size_t trackOrder; };
struct ProposalDiff { std::uint64_t baseFingerprint = 0, candidateFingerprint = 0; std::vector<ProposalEntry> entries;
                      std::size_t added = 0, removed = 0, changed = 0, locked = 0, tracks = 0; bool empty() const; };
// Errors: pianoroll.proposal_invalid_base / pianoroll.proposal_invalid_candidate (message carries the scene error:
// duplicate_note_id, duplicate_track_id, too_many_notes); notes rejected by the scene domain -> pianoroll.proposal_invalid_note.
Result<ProposalDiff> diffProposal(const Composition& base, const Composition& candidate);
std::string proposalSummary(const ProposalDiff&);  // "Proposal: 3 added, 1 removed, 2 changed in 2 tracks" / "Proposal: no changes"; ", 1 locked" when any
std::vector<std::string> proposalLines(const ProposalDiff&, const Composition& names, std::size_t cap = 500);
void appendProposalOverlay(DrawList&, const ProposalDiff&, const LayerOrder&, const Viewport&, const RenderTheme&);
```

Widget: `setProposalPreview(ProposalDiff, QStringList lines)`, `clearProposalPreview()`, `hasProposalPreview()`,
`proposalNotice()`; stale rule in `setScene`.
