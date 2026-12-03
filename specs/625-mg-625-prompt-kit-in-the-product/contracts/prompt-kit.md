# Contract: prompt kit (MG-625)

Header `include/midigenesis/orchestration/prompt_kit.h`, namespace `mg::orch`. Qt-free, no I/O.

```cpp
struct PromptEntry { std::string id; int version; std::string purpose, labSource, text; std::string hash() const; };
const std::vector<PromptEntry>& promptCatalogue();              // ordered by id, then version
const PromptEntry* findPrompt(std::string_view id, int version = 0);   // 0 = newest
Json promptCatalogueJson();                                      // [{id,version,purpose,labSource,hash,bytes}]
std::vector<std::string> promptPlaceholders(std::string_view text);   // sorted, unique
Result<std::string> renderPrompt(const PromptEntry&, const std::map<std::string, std::string>& values);
// errors: orch.prompt.missing_value, orch.prompt.unknown_value (message names the placeholder)

inline constexpr const char* kPlanAvoidEngines[] / kPlanUnrealised[]  // avoid list (K3/K4)
std::string formatChordSlots(const std::vector<MelodyChordSlot>&, int beatsPerBar);  // "bar 1 beat 1: Am (A C E)" lines

// Critic diff (K6)
struct CriticFact { std::string id, text; bool flagged = true; };
struct CriticDiffChange { std::string op, statement, newText, expected; std::vector<std::string> evidence; };
struct CriticDiffCheck { bool ok = false; std::vector<CriticDiffChange> changes; std::vector<std::string> reasons; };
ai::StructuredRequest criticDiffRequest(std::string_view planMgl, std::string_view revision, const std::vector<CriticFact>&,
                                        const std::vector<std::string>& locks, const std::string& model, int maxTokens);
CriticDiffCheck checkCriticDiff(const Json& reply, std::string_view planMgl, std::string_view revision,
                                const std::vector<CriticFact>&, const std::vector<std::string>& locks);

// Album and judge (K1, K2, K7) for MG-629 / MG-631
ai::StructuredRequest albumBibleRequest(std::string_view brief, int tracks, std::string_view moodWords, const std::string& model);
ai::StructuredRequest trackListRequest(std::string_view bibleJson, std::string_view formTemplates, const std::string& model);
struct JudgeRun { ai::StructuredRequest request; std::string firstLabel, secondLabel; bool swapped; };
std::array<JudgeRun, 2> pairwiseJudgeRequests(std::string_view brief, std::string_view factsA, std::string_view factsB,
                                              std::uint64_t labelSeed, const std::string& model);
```

Catalogue ids: `plan.system` v1/v2, `plan.repair` v1/v2, `melody.hooks.system` v1/v2, `critic.mgl_diff.system` v1,
`critic.mgl_diff.user` v1, `critic.mgl_diff.repair` v1, `album.bible.system` v1, `album.bible.user` v1,
`album.bible.repair` v1, `album.tracklist.system` v1, `album.tracklist.user` v1, `album.tracklist.repair` v1,
`judge.pairwise.system` v1, `judge.pairwise.user` v1, `judge.pairwise.format_repair` v1.

## Planner changes (`llm_song_plan.h`)
```cpp
struct PlanPromptOptions { int version = 2; bool enforceKit = false; std::string reasoning = "low"; };
ai::StructuredRequest llmPlanRequest(const PlanDraft&, const std::string& model, int maxTokens,
                                     const std::vector<PlanReason>& repairReasons, const PlanPromptOptions&,
                                     const std::string& lintText = {});   // new overload; old signature = v1 behaviour
struct PlanCheckOptions { bool lintErrorsRefuse = false; bool enforceKit = false; };  // advisories always computed (analyze I1)
LlmPlanCheck checkLlmPlanReply(std::string_view reply, const PlanDraft& base, const PlanCheckOptions&);
std::string planLintText(const mgl::LintReport&, std::size_t maxFindings = 20);
SongSessionPlanner::setPromptOptions(PlanPromptOptions); promptOptions();
```
The old `llmPlanRequest(base, model, maxTokens, reasons)` signature keeps building the MG-593 (v1) request byte for byte.
The planner's `begin/receive/run` use the planner's options (default v2).

Repair turn v2 text: catalogue `plan.repair` v2 rendered with `FAILED_CHECKS` (one line per reason) and `LINT_REPORT`.
