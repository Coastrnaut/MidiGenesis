#pragma once
// Role tool use in a composer session (MG-611). Contract:
// specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md.
// A RoleToolPolicy says whether provider roles of a session may use their tools (default on), which roles are switched
// off, how many provider calls one role's tool loop may make (default 4, 2..8; always within the session budget), where
// registry-backed tools come from (a resolver injected by the MCP layer; the core never links it) and how a loop is run
// (a runner seam: in memory by default, durable in the studio when a task record exists). A RoleToolSession is one role
// step's binding: the session-binding tools of the role over the step's immutable snapshot, the proposals the propose
// tool staged (handed to the coordinator's review merge, never applied) and the tool names called. roleToolGuidance is
// the compact instruction appended to the role's system prompt so the model actually uses its tools. Part of mg_core:
// no Qt, no network.
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <map>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/orchestration/state.h"

namespace mg::orch {

inline constexpr int kDefaultRoleToolTurns = 4;
inline constexpr int kMinRoleToolTurns = 2;
inline constexpr int kMaxRoleToolTurns = 8;
inline constexpr std::size_t kMaxToolProposalsPerRole = 4;
// MG-1953: calls one assistant turn may make in a role tool loop (the product default; a study arm may set 1).
inline constexpr int kDefaultToolCallsPerTurn = 8;
inline constexpr int kMinToolCallsPerTurn = 1;
inline constexpr int kMaxToolCallsPerTurn = 8;

// Runs one tool loop (role id for labelling and durable records). Must honour opts and never resend on its own.
using ToolLoopRunner = std::function<ai::ToolLoopResult(std::string_view role, ai::ModelProvider& provider, const ai::StructuredRequest& req,
                                                        const std::vector<ai::ClientTool>& tools, const ai::ToolLoopOptions& opts)>;
// A registry-backed strict tool for an entry, or nullopt when unavailable (the entry is then not offered).
using RegistryToolResolver = std::function<std::optional<ai::ClientTool>(const RoleToolEntry& entry)>;

struct RoleToolPolicy {
    bool enabled = true;
    std::set<std::string> disabledRoles;
    std::map<std::string, int> inputMultiples;    // MG-1375: role id -> ProviderBudget::maxLoopInputMultiple (roleInputMultiples)
    int maxTurnsPerRole = kDefaultRoleToolTurns;  // clamped to 2..8
    // MG-1953: a per-run setting (clamped to 1..8); a turn with more calls is refused with tool.too_many_calls and the
    // role record names the setting when it is not the default 8.
    int maxCallsPerTurn = kDefaultToolCallsPerTurn;
    RegistryToolResolver registryTool;            // null: registry entries are not offered
    ToolLoopRunner runner;                        // null: ai::runToolLoop in memory
    std::string loopLabel = "in memory (not durable)";  // run-log wording of where turns are recorded
    std::shared_ptr<std::atomic<bool>> cancelled;  // set by the session's cancel; refuses further turns
    ContentScope contentScope = ContentScope::LiteralNotes;  // MG-1227: statistics_only withholds note-event tools
    // True when `role` may use tools under this policy (enabled, not switched off, has a session set).
    bool allows(std::string_view role) const;
    int turns() const;
    int callsPerTurn() const;  // MG-1953
};

class RoleToolSession {
public:
    RoleToolSession(std::string role, SnapshotPtr snapshot, std::shared_ptr<const RoleToolPolicy> policy);

    const std::string& role() const { return role_; }
    RoleToolKind kind() const { return kind_; }
    const RoleToolPolicy& policy() const { return *policy_; }
    // The session-binding tools of the role (song tools bound to the snapshot; registry tools via the resolver).
    // `answerSchema` is the role's answer shape for the draft check.
    // MG-2588: the first call fixes the list for the whole step, before the model has read anything.
    std::vector<ai::ClientTool> clientTools(const std::optional<Json>& answerSchema);
    // MG-2588: true when `req` carries no tools or exactly the fixed list (names, descriptions, input shapes, strict).
    // The role's budget guard refuses any other request before sending: orch.role.tools_changed.
    bool offersFixedTools(const ai::StructuredRequest& req) const;
    ai::ToolLoopResult run(ai::ModelProvider& provider, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                           const ai::ToolLoopOptions& opts);
    bool cancelled() const;
    // MG-4315: whether the provider that gets the answers shares track names (ModelProvider::sharesTrackNames). Set before
    // clientTools(); not set: the names are withheld.
    void setTrackNamesShared(bool shared) { namesShared_ = shared; }
    // Extra cancellation source (e.g. the coordinator's cancel), checked before every turn.
    void setCancelCheck(std::function<bool()> f) { cancelCheck_ = std::move(f); }
    // MG-4749: asked before each turn that is sent, before it is recorded (it may wait); false ends the loop unsent.
    void setMayTakeTurn(std::function<bool()> f) { mayTakeTurn_ = std::move(f); }

    struct Staged {
        ChangeRequest request;
        std::string summary;  // "tool proposal: <reason>"
        std::optional<ai::AnsweredBy> answeredBy;  // MG-4765: who staged it, when its answer is from an earlier part of the run
    };
    std::vector<Staged> takeProposals();
    std::size_t proposalCount() const;
    std::size_t peakToolsOffered() const { return peakToolsOffered_; }
    int replayedTurns() const { return replayedTurns_; }
    int toolCalls() const { return toolCalls_; }
    void addToolCalls(int n) { toolCalls_ += n; }

private:
    Result<Json> stage(const ProposedChange& c);

    std::string role_;
    RoleToolKind kind_ = RoleToolKind::Offline;
    SnapshotPtr snapshot_;
    std::shared_ptr<const RoleToolPolicy> policy_;
    mutable std::mutex mutex_;
    std::vector<Staged> proposals_;
    std::optional<std::vector<ai::ToolDefinition>> fixedTools_;  // MG-2588
    std::size_t stagedTotal_ = 0;
    std::size_t peakToolsOffered_ = 0;
    int replayedTurns_ = 0;
    std::optional<ai::AnsweredBy> answeredBy_;  // MG-4765: of the answer whose tools run now
    int toolCalls_ = 0;
    bool namesShared_ = false;  // MG-4315
    std::function<bool()> cancelCheck_;
    std::function<bool()> mayTakeTurn_;
};

// The instruction appended to a role's system prompt: names every offered tool (provider names) and the steps for the
// role's kind (inspect first; generation/planning: draft with the domain tools, check the draft and fix every issue,
// stage with the propose tool, then answer; analysis: measure before claiming, check the answer). Compact and free of
// path- or secret-like text.
// MG-1227: under StatisticsOnly it also says what the tools leave out and, when no propose tool is offered, that the
// change is described in the answer instead.
std::string roleToolGuidance(std::string_view role, const std::vector<std::string>& providerToolNames,
                             ContentScope scope = ContentScope::LiteralNotes);
// The sentence of that scope for a role's system prompt. `canPropose`: a propose tool is offered.
std::string statisticsOnlyGuidance(bool canPropose, bool proposes);

}  // namespace mg::orch
