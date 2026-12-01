# Contract: candidate browser (MG-497)

```cpp
namespace mg::orch {
enum class CandidateStatus { Undecided, Approved, Rejected, Revise, Stale };
std::string_view candidateStatusName(CandidateStatus);              // undecided | approved | rejected | revise | stale
std::optional<CandidateStatus> candidateStatusFromName(std::string_view);
struct CandidateRow { ...; std::string text() const; bool operator==(const CandidateRow&) const = default; };
struct CandidateFilter { std::optional<std::string> task, branch, section, provider; std::optional<CandidateStatus> status;
                         bool matches(const CandidateRow&) const; };
struct CandidateFacets { std::vector<std::string> tasks, branches, sections, providers; std::vector<CandidateStatus> statuses; };
struct CandidateBrowser { std::vector<CandidateRow> rows; std::vector<std::string> notes; CandidateFacets facets() const; std::string text() const; };
Result<CandidateBrowser> browseCandidates(ws::WorkspaceService& song, SessionService& sessions);  // cand.record, cand.integrity, ws.store.*, ws.blob.*
CandidateBrowser filterCandidates(const CandidateBrowser& all, const CandidateFilter& filter);    // pure; notes kept
}
```

Guarantees: reads only (0 events/blobs/revisions/attempts written); deterministic order; equal output after reopen.

Qt panel `mg::gui::CandidateBrowserPanel(ws::WorkspaceService&, orch::SessionService&)`: `refresh()`, `setFilter()`,
`rowCount()`, `rowText(i)`, signal `candidateChosen(QString recordHash)` (Enter / double-click / "Open detail").
Object names: `candidateBrowserPanel`, `candidateBrowserTask|Branch|Section|Provider|Status`, `candidateBrowserTable`,
`candidateBrowserOpen`, `candidateBrowserRefresh`, `candidateBrowserStatusText` (`candidateBrowserStatus` is the status
filter).
