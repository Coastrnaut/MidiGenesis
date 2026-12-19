# Contract: analysis shelf (MG-1484)

```
namespace mg::ws {
struct Analyser { std::string version; std::function<Result<Json>(const Composition&)> run; };
Analyser defaultAnalyser();                                   // version = kEngineVersion, core metrics
class AnalysisShelf {
  explicit AnalysisShelf(std::filesystem::path root);
  Result<StoreOutcome> store(const AnalysisRecord&);          // ws.analysis.conflict | ws.analysis.bad_version | write error
  Result<std::vector<ShelfEntry>> list(std::string_view revision, std::string_view currentScoreHash) const;
};
Result<ReanalyseResult> reanalyse(WorkspaceService&, std::string_view revision, const Analyser&, AnalysisShelf&);
}
```
- `reanalyse` reads `snapshotAt(revision)` only; errors from it are returned unchanged; nothing is written on error.
- Listing order: by analyser version text (byte order).
- Record JSON is printed with the core canonical writer (sorted keys).
