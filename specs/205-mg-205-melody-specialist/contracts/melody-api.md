# Contract: melody specialist (MG-205)

Header `include/midigenesis/orchestration/melody_specialist.h`, namespace `mg::orch`, mg_core.

```cpp
MelodyResult generateHooks(const MelodyRequest& req, const RoleContext& ctx = {});
MelodyResult generatePhraseArcs(const MelodyRequest& req, const RoleContext& ctx = {});
MelodyResult generateContrasts(const std::vector<mgl::MotifNote>& theme, const MelodyRequest& req, const RoleContext& ctx = {});
MelodyResult reviseTheme(const std::vector<mgl::MotifNote>& theme, const RevisionConstraints& rc, const MelodyRequest& req, const RoleContext& ctx = {});
bool headPreserved(const std::vector<mgl::MotifNote>& original, const std::vector<mgl::MotifNote>& candidate, std::size_t k);
bool lockedPreserved(const std::vector<mgl::MotifNote>& original, const std::vector<mgl::MotifNote>& candidate, const std::vector<std::size_t>& positions);
double contourCorrelation(const std::vector<mgl::MotifNote>& a, const std::vector<mgl::MotifNote>& b);
std::optional<std::vector<mgl::MotifNote>> themeNotes(const Snapshot& snapshot, const std::string& name);
ChangeRequest melodyProposal(const Snapshot& snapshot, const std::string& themeName, const MelodyCandidate& candidate);
```

Guarantees: every returned candidate satisfies its kind's constraints (spec US1, US2); results are deterministic per
`ctx.seed`; error results carry no candidates; proposals are replace_motif transactions authored by `melody_specialist`.
