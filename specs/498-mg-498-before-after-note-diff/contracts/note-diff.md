# Contract: before/after note diff (MG-498)

```cpp
namespace mg::orch {
enum class NoteField { Track, Start, Pitch, Duration, Velocity };
std::string_view noteFieldName(NoteField);
struct LabelledNoteChange { ... };   // see data-model.md
struct NoteDiff { ...; std::string summary() const; std::string text() const; };
Result<NoteDiff> diffNotes(const Composition& before, const Composition& after, std::string beforeLabel = "before",
                           std::string afterLabel = "after");                       // pianoroll.proposal_*
struct CandidateNoteDiff { ... };
Result<CandidateNoteDiff> candidateNoteDiff(ws::WorkspaceService&, std::string_view candidate,
                                            std::string_view before = {});          // cand.*, ws.*, orch.diff.base
}
```

Summary text: `"<a> added, <r> removed, <c> changed, <u> unchanged"` plus `", <l> locked"` when any.

Qt panel `mg::gui::CandidateDiffPanel(ws::WorkspaceService&)`: `showCandidate(record, before = {})`, `showSongs(...)`,
`summaryText()`, `legendText()`, `changeRows()`, `changeText(i)`, `statusText()`, `roll()`. Object names:
`candidateDiffPanel`, `candidateDiffSummary`, `candidateDiffLegend`, `candidateDiffRoll`, `candidateDiffList`,
`candidateDiffStatus`.
