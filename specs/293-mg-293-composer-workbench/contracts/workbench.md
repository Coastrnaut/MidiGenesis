# Contract: composer workbench core (`midigenesis/orchestration/workbench.h`, namespace `mg::orch::wb`)

Qt-free, deterministic, no I/O, no network.

```cpp
inline constexpr const char* kPlanMetadataKey = "mgl.plan";
inline constexpr std::size_t kMaxProposals = 8;

struct PlanState { std::optional<mgl::Project> project; std::vector<mgl::Diagnostic> diagnostics; bool hasPlan; };
PlanState planState(const Composition& c);                  // plan from metadata
Composition withPlan(const mgl::Project& p);                // score + metadata[mgl.plan] = canonical text
std::string fingerprint(const Composition& c);
std::string lockDigest(const Composition& c);

struct LoadResult { std::optional<Composition> composition; std::vector<mgl::Diagnostic> diagnostics; };
LoadResult loadPlan(std::string_view text, std::uint64_t seed, const Composition* current);

struct Proposal { std::string id, role, title, rationale; Provenance provenance; mgl::Transaction transaction; };
struct ProposalSet { std::vector<Proposal> proposals; std::string note; };
ProposalSet offlineProposals(const Composition& c, std::uint64_t seed);

std::string transactionDigest(const mgl::Transaction& t);

struct OpRevision { std::size_t op = 0; bool remove = false; std::optional<int> bar; std::optional<std::vector<std::string>> chords;
                    std::optional<int> velocityOffset, transpose, program; std::optional<bool> mute; std::optional<std::uint64_t> seed; };
Status revise(Proposal& p, const OpRevision& r);

struct CriticSummary { std::size_t findings = 0; std::vector<std::string> top; std::string error; };
CriticSummary criticSummary(const Composition& c);

struct Preview { bool ok; std::string proposalId, txDigest, beforeRevision, afterRevision; mgl::ScoreDiff diff;
                 std::optional<Composition> candidate; CriticSummary current, candidateCritic; std::vector<mgl::Diagnostic> diagnostics; };
Preview preview(const Composition& current, const Proposal& p);

Result<Composition> approvedComposition(const Composition& current, const Proposal& p, const std::optional<Preview>& pv);
```

Error codes: `workbench.no_plan`, `workbench.no_preview`, `workbench.refused_preview`, `workbench.stale_preview`,
`workbench.lock_changed`, `workbench.revise.bad_op`, `workbench.revise.not_applicable`, `workbench.revise.range`,
`workbench.empty_proposal` (preview diagnostic). MGL refusals keep their `mgl.tx.*` codes.

# Contract: Qt panel (`src/gui/composer_workbench.h`, `mg::gui::ComposerWorkbench`)

Dock widget content with tabs Plan / Proposals / Tools / Roles. Test hooks: `loadPlanText(QString, seed)`,
`generateProposals()`, `selectProposal(int)`, `compareSelected()`, `reviseSelected(OpRevision)`, `approveSelected()`,
`auditionCandidate()`, `auditionCurrent()`, accessors for widgets, `statusText()`, `lastError()`. Approval goes
through `StudioDocument::apply` (one undo step); every other action leaves the document untouched.
