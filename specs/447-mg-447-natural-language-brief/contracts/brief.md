# Contract: composer brief (MG-447)

```cpp
namespace mg::composer {
Result<SongBrief> parseBrief(std::string_view text);        // composer.brief.json | .schema | .field | .unknown | .limit
std::string canonicalBriefText(const SongBrief& b);          // parseBrief(canonicalBriefText(b)) == b
std::string briefHash(const SongBrief& b);                   // sha256Hex(canonicalBriefText(b))
std::vector<BriefIssue> briefIssues(const SongBrief& b);     // every range/content problem, field + code
Status validateBrief(const SongBrief& b);                    // first issue; code composer.brief.<field>
std::optional<std::string> briefArtistReference(const SongBrief& b);
orch::CompositionBrief toCompositionBrief(const SongBrief& b);
using BriefSaver = std::function<Result<ws::CheckpointRecord>(const std::string& key, const std::string& text)>;
using BriefReader = std::function<Result<std::optional<std::string>>(const std::string& key)>;
Result<BriefTicket> saveForDispatch(const SongBrief& b, std::string branch, const BriefSaver& save, const BriefReader& reread);
Result<BriefTicket> saveForDispatch(ws::WorkspaceService& s, std::string_view branch, const SongBrief& b);
Result<std::optional<SongBrief>> loadBriefDraft(ws::WorkspaceService& s, std::string_view branch); // composer.brief.stored
}
```

Order inside `saveForDispatch`: validate -> artist check -> save (checkpoint) -> re-read and compare -> ticket. Any
failure returns an error and no ticket; the caller dispatches only with a ticket. Errors: `composer.brief.<field>`,
`composer.brief.artist_reference`, `composer.brief.empty`, `composer.brief.save` (wrapping the store error),
`composer.brief.verify` (re-read differs).

Panel signal: `BriefPanel::planRequested(const mg::composer::BriefTicket&)`, emitted only after `saveForDispatch`
succeeded on the attached workspace.
