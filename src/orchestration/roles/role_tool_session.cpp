// Role tool use in a composer session (MG-611). See include/midigenesis/orchestration/role_tool_session.h.
#include "midigenesis/orchestration/role_tool_session.h"

#include <algorithm>

namespace mg::orch {

bool RoleToolPolicy::allows(std::string_view role) const {
    if (!enabled || disabledRoles.count(std::string(role))) return false;
    return !roleToolEntries(role, ToolBinding::Session).empty();
}

int RoleToolPolicy::turns() const { return std::clamp(maxTurnsPerRole, kMinRoleToolTurns, kMaxRoleToolTurns); }

int RoleToolPolicy::callsPerTurn() const { return std::clamp(maxCallsPerTurn, kMinToolCallsPerTurn, kMaxToolCallsPerTurn); }

RoleToolSession::RoleToolSession(std::string role, SnapshotPtr snapshot, std::shared_ptr<const RoleToolPolicy> policy)
    : role_(std::move(role)), kind_(roleToolKind(role_).value_or(RoleToolKind::Offline)), snapshot_(std::move(snapshot)), policy_(std::move(policy)) {
    if (!policy_) policy_ = std::make_shared<RoleToolPolicy>();
}

std::vector<ai::ClientTool> RoleToolSession::clientTools(const std::optional<Json>& answerSchema) {
    std::vector<ai::ClientTool> out;
    for (const auto& listed : roleToolEntries(role_, ToolBinding::Session)) {
        const auto scoped = entryUnderScope(listed, policy_->contentScope);  // MG-1227
        if (!scoped) continue;
        const RoleToolEntry& e = *scoped;
        if (e.source == ToolSource::Song) {
            const SongToolSpec* spec = findSongTool(e.tool);
            if (!spec) continue;
            SongToolTarget t;
            t.snapshot = snapshot_;
            t.role = role_;
            t.answerSchema = answerSchema;
            t.scope = policy_->contentScope;
            t.namesWithheld = !policy_->trackNamesShared;
            if (e.cls == ToolClass::Propose) t.propose = [this](const ProposedChange& c) { return stage(c); };
            out.push_back(songClientTool(*spec, std::move(t)));
        } else if (policy_->registryTool) {
            if (auto tool = policy_->registryTool(e)) out.push_back(std::move(*tool));
        }
    }
    if (!fixedTools_) {
        fixedTools_.emplace();
        for (const auto& t : out) fixedTools_->push_back(t.definition);
    }
    return out;
}

bool RoleToolSession::offersFixedTools(const ai::StructuredRequest& req) const {
    if (req.tools.empty()) return true;  // the final turn without tools
    return fixedTools_ && std::equal(req.tools.begin(), req.tools.end(), fixedTools_->begin(), fixedTools_->end(), [](const auto& a, const auto& b) {
        return a.name == b.name && a.description == b.description && a.strict == b.strict && a.inputSchema.dump() == b.inputSchema.dump();
    });
}

ai::ToolLoopResult RoleToolSession::run(ai::ModelProvider& provider, const ai::StructuredRequest& req, const std::vector<ai::ClientTool>& tools,
                                        const ai::ToolLoopOptions& given) {
    peakToolsOffered_ = std::max(peakToolsOffered_, tools.size());
    ai::ToolLoopOptions opts = given;
    opts.mayTakeTurn = mayTakeTurn_;  // MG-4749
    opts.onAnswer = [this](const std::optional<ai::AnsweredBy>& by) {
        std::lock_guard<std::mutex> lock(mutex_);
        answeredBy_ = by;
    };
    auto result = policy_->runner ? policy_->runner(role_, provider, req, tools, opts)
                                  : ai::runToolLoop(provider, req, tools, opts);
    replayedTurns_ += result.replayedTurns;
    return result;
}

bool RoleToolSession::cancelled() const {
    return (policy_->cancelled && policy_->cancelled->load()) || (cancelCheck_ && cancelCheck_());
}

Result<Json> RoleToolSession::stage(const ProposedChange& c) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (stagedTotal_ >= kMaxToolProposalsPerRole)
        return Result<Json>::fail("orch.songtool.limit", "at most " + std::to_string(kMaxToolProposalsPerRole) + " proposals per role step");
    ++stagedTotal_;
    const std::string id = "t" + std::to_string(stagedTotal_);
    proposals_.push_back({c.request, "tool proposal: " + c.reason, answeredBy_});
    Json r = Json::object();
    r["staged"] = Json(true);
    r["id"] = Json(id);
    r["footprint"] = footprintForModel(c.footprint, ToolTrackNames(snapshot_->project.score, !policy_->trackNamesShared));
    r["note"] = Json("handed to the session's review; the person approves or rejects it; nothing changed yet");
    return r;
}

std::vector<RoleToolSession::Staged> RoleToolSession::takeProposals() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Staged> out;
    out.swap(proposals_);
    return out;
}

std::size_t RoleToolSession::proposalCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return proposals_.size();
}

std::string statisticsOnlyGuidance(bool canPropose, bool proposes) {
    std::string s = "This task shares statistics only: the song's notes, its plan text, its motifs and the metrics of a draft are not given to "
                    "you. Do not guess at them.";
    if (proposes && !canPropose)
        s += " No change can be stored here, because that needs the complete score; describe the change you suggest in your answer.";
    return s;
}

std::string roleToolGuidance(std::string_view role, const std::vector<std::string>& names, ContentScope scope) {
    const auto kind = roleToolKind(role).value_or(RoleToolKind::Offline);
    auto has = [&](const char* n) { return std::find(names.begin(), names.end(), n) != names.end(); };
    std::string list;
    for (const auto& n : names) list += (list.empty() ? "" : ", ") + n;
    const bool statisticsOnly = scope == ContentScope::StatisticsOnly;
    std::string g = "\n\nTools you can call: " + list + ".\n";
    if (statisticsOnly)
        g += statisticsOnlyGuidance(has("song_propose_change"), kind == RoleToolKind::Planning || kind == RoleToolKind::Generation) + "\n";
    g += "Work in this order:\n";
    g += "1. Inspect the current song with the song_ read tools before you write anything; never guess bars, tracks or chords.\n";
    if (kind == RoleToolKind::Analysis) {
        g += std::string("2. Measure before you claim: back every finding with song_metrics or the ") + (statisticsOnly ? "chords" : "notes and chords") +
             " you read; cite bars and tracks that exist.\n";
        if (has("song_check_draft"))
            g += "3. Check your final JSON answer with song_check_draft (kind answer) and fix every issue it reports before you answer.\n";
        g += "4. Then give the JSON answer required above. You do not change the song.";
        return g;
    }
    if (kind == RoleToolKind::Planning)
        g += has("song_plan")
                 ? "2. Draft your change as a revised MGL plan (start from song_plan) or an MGL patch, using the arrangement and MGL tools.\n"
                 : "2. Draft your change as an MGL patch or a new MGL plan, using the arrangement and MGL tools.\n";  // MG-1227
    else
        g += "2. Draft material with your generation tools (their results are only material), then write the change as an MGL patch "
             "{\"ops\":[...]} with replace_motif, revise_chord, regenerate_phrase or adjust_track, or as a revised MGL plan.\n";
    if (has("song_check_draft"))
        g += std::string("3. Check your draft with song_check_draft") + (statisticsOnly ? "" : " (and a metric family)") +
             " and fix every issue it reports before you continue.\n";
    if (has("song_propose_change"))
        g += "4. Stage the checked change with song_propose_change; it waits for the person's approval and changes nothing by itself. "
             "Never touch locked tracks, notes, chords or sections.\n";
    g += "5. Then give the JSON answer required above";
    if (has("song_check_draft")) g += ", checked with song_check_draft (kind answer)";
    g += ".";
    return g;
}

}  // namespace mg::orch
