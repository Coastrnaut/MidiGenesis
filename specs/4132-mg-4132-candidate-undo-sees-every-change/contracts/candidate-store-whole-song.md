# Contract: the candidate store's whole-song rule (MG-4132, shared with MG-4133)

- `std::vector<std::string> songChanges(const Composition& from, const Composition& to)`: the kinds that differ, in the
  fixed order of data-model.md (its first ten words; `CandidateFlow::undo` adds "plan" and "intent constraints"); empty when the songs are equal except for the id counter. The chart text keys
  ("mgchart.") give "other" only when no other kind differs (data-model.md).
- `std::string songChangeText(const std::vector<std::string>& kinds)`: the kinds joined by ", ".
- `std::string songContentHash(const Composition& c)`: SHA-256 hex of the canonical JSON with the id counter left out.
- `CandidateStore::undo`: `candidate.stale` "the song changed after Apply (<kinds>); nothing was changed" when the
  current song differs from the result; "the song is not at this candidate's result" when it was not applied.
- `CandidateStore::check` / `reserve`: `candidate.stale` "the song changed after this candidate was made (<kinds>);
  nothing was changed" when the current song differs from the base; today's words when only the token differs.
- `candidate.altered` also when a set `resultContent` no longer matches the result.
- Kept candidates tab: "Refused (candidate.stale): <message>" (unchanged display).
