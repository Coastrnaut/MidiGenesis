# Contract: quick-start flow (MG-448)

```cpp
namespace mg::composer {
std::string quickStartToText(const QuickStartDraft& d);
Result<QuickStartDraft> parseQuickStart(std::string_view text);   // composer.quickstart.json|schema|unknown|field|limit
std::string proposeFolderName(std::string_view title);
struct LocationFacts { bool targetExists = false; bool targetNonEmpty = false; bool targetIsWorkspace = false; };
LocationCheck checkLocation(std::string_view parent, std::string_view folder, const LocationFacts& facts);
std::vector<ProviderOption> providerOptions(const ai::ProviderProfileRegistry& reg);   // offline first
Result<ai::ProviderProfile> resolveProvider(const ai::ProfileReference& ref, const ai::ProviderProfileRegistry& reg); // composer.provider.missing
std::string providerChoiceText(const ai::ProfileReference& ref);
Result<ai::ProfileReference> parseProviderChoice(std::string_view text);              // composer.provider.*
using DraftBundleSaver = std::function<Result<ws::CheckpointRecord>(const std::vector<std::pair<std::string, std::string>>&)>;
Result<ws::CheckpointRecord> storeNewSongDrafts(const QuickStartDraft& d, const DraftBundleSaver& save); // composer.quickstart.save
Result<ws::CheckpointRecord> storeNewSongDrafts(ws::WorkspaceService& s, std::string_view branch, const QuickStartDraft& d);
class QuickStartFlow { Step step(); Status next(const QuickStartDraft&, const ai::ProviderProfileRegistry&, const LocationFacts&);
                       void back(); bool canCreate() const; void cancel(); void created(); State state(); };
}
```

Wizard (`mg::gui::QuickStartWizard(StudioDocument* fresh, QSettings& settings, const ai::ProviderProfileRegistry&)`):
signals `songCreated(QString dir)` then, with plan-now, `planRequested(const composer::BriefTicket&)`. Order on Create
song: check location (filesystem facts) -> attachWorkspace -> store drafts (one stage checkpoint) -> clear kept draft ->
songCreated -> MG-447 ticket -> planRequested. Any failure before songCreated: nothing requested, kept draft unchanged.
