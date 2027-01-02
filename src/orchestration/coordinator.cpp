// Agent coordination (MG-218). See include/midigenesis/orchestration/coordinator.h.
#include "midigenesis/orchestration/coordinator.h"

#include <algorithm>
#include <cmath>
#include <future>
#include <limits>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/bass_specialist.h"
#include "midigenesis/orchestration/counterpoint_specialist.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/expression_specialist.h"
#include "midigenesis/orchestration/genre_specialist.h"
#include "midigenesis/orchestration/harmony_specialist.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/orchestrator.h"
#include "midigenesis/orchestration/percussion_specialist.h"
#include "midigenesis/orchestration/revision_specialist.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/rhythm_specialist.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/theorist.h"
#include "midigenesis/orchestration/transition_specialist.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "specialists/specialist_util.h"

namespace mg::orch {

namespace {

struct RunnableRole {
    const char* id;
    SessionStage stage;
    bool optIn = false;  // MG-1589: runs only when a session lists it (never in the default session)
};
const std::vector<RunnableRole>& runnable() {
    static const std::vector<RunnableRole> r = {
        {kLeadComposerRole, SessionStage::Plan},           {kHarmonicAnalystRole, SessionStage::Analysis},
        {kRhythmicAnalystRole, SessionStage::Analysis},    {kMixTextureReviewerRole, SessionStage::Analysis},
        {kMusicTheoristRole, SessionStage::Proposal},
        // MG-1589: the remaining specialists, opt-in; each runs its own review and logs its findings
        {"harmony_specialist", SessionStage::Proposal, true},      {"percussion_specialist", SessionStage::Proposal, true},
        {"counterpoint_specialist", SessionStage::Proposal, true}, {"expression_specialist", SessionStage::Proposal, true},
        {"genre_specialist", SessionStage::Proposal, true},
        // MG-614: the generation specialists (opt-in by role list; the AI song flow lists them), task prerequisite order
        {"form_specialist", SessionStage::Proposal},       {"melody_specialist", SessionStage::Proposal},
        {"bass_specialist", SessionStage::Proposal},       {"rhythm_specialist", SessionStage::Proposal},
        {"orchestrator", SessionStage::Proposal},          {kTransitionSpecialistRole, SessionStage::Proposal},
        {kIndependentCriticRole, SessionStage::Critique},  {kRevisionSpecialistRole, SessionStage::Revision},
        {kReviewerRole, SessionStage::Review},
    };
    return r;
}

int stageIndex(SessionStage s) { return static_cast<int>(s); }

std::optional<SessionStage> stageFromName(const std::string& name) {
    for (auto s : {SessionStage::Plan, SessionStage::Analysis, SessionStage::Proposal, SessionStage::Critique, SessionStage::Revision, SessionStage::Review})
        if (sessionStageName(s) == name) return s;
    return std::nullopt;
}

// Cuts to at most `max` bytes without splitting a UTF-8 sequence.
std::string cutUtf8(std::string s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    s.resize(n);
    return s;
}

std::string joinLimited(const std::vector<std::string>& v, std::size_t max) {
    std::string s;
    for (std::size_t i = 0; i < v.size() && i < max; ++i) s += (i ? ", " : "") + v[i];
    if (v.size() > max) s += ", +" + std::to_string(v.size() - max) + " more";
    return s;
}

SessionFinding finding(const std::string& role, std::string code, FindingSeverity sev, int bar, std::vector<std::string> tracks, const std::string& text) {
    SessionFinding f;
    f.role = role;
    f.code = std::move(code);
    f.severity = findingSeverityName(sev);
    f.bar = std::max(1, bar);
    f.bars = 1;
    tracks.erase(std::remove(tracks.begin(), tracks.end(), std::string()), tracks.end());
    f.tracks = std::move(tracks);
    f.text = cutUtf8(text, kMaxRunLogMessageBytes);
    return f;
}

RoleContext offline(const RoleContext& ctx) {
    RoleContext c = ctx;
    c.provider = nullptr;
    return c;
}

// MG-4765 (ruling 412): without this answer a resumed run stops at the role: a limit, no answer in time, a server fault, a stopped request, or
// records that can't be used. Not after "Abandon", and not when the model answered something that can't be used.
bool leavesRoleOpen(const ai::ProviderFailure& f) {
    if (f.code == "toolloop.abandoned") return false;
    return f.code == "tool.budget_exhausted" || f.kind == ai::FailureKind::Cancelled || ai::noAnswerFromModel(f);
}

// Budget left for a second provider-using sub-review of the same role: calls, and output tokens of the session (MG-2975).
RoleContext remainder(const RoleContext& ctx, const Provenance& used) {
    RoleContext c = ctx;
    c.budget.maxCalls = std::max(0, ctx.budget.maxCalls - used.calls);
    if (c.budget.maxLoopOutputTokens > 0) {
        const std::int64_t left = ctx.budget.maxLoopOutputTokens - used.usage.outputTokens;
        if (left <= 0) c.provider = nullptr;
        else {
            c.budget.maxLoopOutputTokens = left;
            c.budget.maxOutputTokens = static_cast<int>(std::min<std::int64_t>(c.budget.maxOutputTokens, left));
        }
    }
    if (c.budget.maxCalls == 0) c.provider = nullptr;
    return c;
}

}  // namespace

std::string sessionStageName(SessionStage s) {
    switch (s) {
        case SessionStage::Plan: return "plan";
        case SessionStage::Analysis: return "analysis";
        case SessionStage::Proposal: return "proposal";
        case SessionStage::Critique: return "critique";
        case SessionStage::Revision: return "revision";
        case SessionStage::Review: return "review";
    }
    return "proposal";
}

std::optional<SessionStage> coordinatorStage(std::string_view roleId) {
    for (const auto& r : runnable())
        if (roleId == r.id) return r.stage;
    return std::nullopt;
}

std::vector<std::string> coordinatorRoles() {
    std::vector<std::string> v;
    for (const auto& r : runnable()) v.emplace_back(r.id);
    return v;
}

std::vector<std::string> defaultSessionRoles() {
    std::vector<std::string> v;
    for (const auto& r : runnable())
        if (r.stage != SessionStage::Plan && !isSpecialistRole(r.id) && !r.optIn) v.emplace_back(r.id);  // MG-614: specialists are opt-in
    return v;
}

std::optional<std::string> validateSessionConfig(const SessionConfig& c) {
    const auto& b = c.budget;
    if (b.maxSteps < 1 || b.maxSteps > kMaxSessionSteps) return "maxSteps must be 1..32";
    if (b.providerCallsPerRole < 0 || b.providerCallsPerRole > 4) return "providerCallsPerRole must be 0..4";
    if (b.providerCallsPerSession < 0 || b.providerCallsPerSession > 32) return "providerCallsPerSession must be 0..32";
    if (b.outputTokensPerSession < 0 || b.outputTokensPerSession > 65536) return "outputTokensPerSession must be 0..65536";
    if (b.proposalsPerRole < 1 || b.proposalsPerRole > 8) return "proposalsPerRole must be 1..8";
    if (b.proposalsPerSession < 1 || b.proposalsPerSession > 32) return "proposalsPerSession must be 1..32";
    if (b.findingsPerSession < 1 || b.findingsPerSession > 1024) return "findingsPerSession must be 1..1024";
    if (c.parallelWorkers < 1 || c.parallelWorkers > kMaxCoordinatorWorkers) return "parallelWorkers must be 1..4";
    if (!std::isfinite(c.criticThreshold) || c.criticThreshold <= 0 || c.criticThreshold > 1) return "criticThreshold must be in (0, 1]";
    std::vector<std::string> seen;
    for (const auto& r : c.roles) {
        if (r != kCoordinatorRole && !coordinatorStage(r)) return "role '" + cutUtf8(r, 32) + "' is not run by the coordinator";
        if (std::find(seen.begin(), seen.end(), r) != seen.end()) return "role '" + r + "' is listed twice";
        seen.push_back(r);
    }
    const auto order = sessionRoleOrder(c);
    const bool hasLead = std::find(order.begin(), order.end(), kLeadComposerRole) != order.end();
    if (c.brief && !hasLead) return "a brief needs the lead_composer role";
    if (!c.brief && hasLead) return "lead_composer needs a brief";
    const bool hasRevision = std::find(order.begin(), order.end(), kRevisionSpecialistRole) != order.end();
    const bool hasCritic = std::find(order.begin(), order.end(), kIndependentCriticRole) != order.end();
    if (hasRevision && !hasCritic) return "revision_specialist needs the independent_critic earlier in the session";
    return std::nullopt;
}

std::vector<std::string> sessionRoleOrder(const SessionConfig& c) {
    std::vector<std::string> roles = c.roles;
    // MG-1589: the coordinator sequences the session; listing it adds no step
    roles.erase(std::remove(roles.begin(), roles.end(), std::string(kCoordinatorRole)), roles.end());
    if (c.roles.empty()) {
        roles = defaultSessionRoles();
        if (c.brief) roles.insert(roles.begin(), kLeadComposerRole);
    }
    if (std::find(roles.begin(), roles.end(), kReviewerRole) == roles.end()) roles.emplace_back(kReviewerRole);
    std::stable_sort(roles.begin(), roles.end(), [](const std::string& a, const std::string& b) {
        const auto sa = coordinatorStage(a), sb = coordinatorStage(b);
        return stageIndex(sa.value_or(SessionStage::Review)) < stageIndex(sb.value_or(SessionStage::Review));
    });
    return roles;
}

// ---------------- footprints ----------------

std::vector<std::string> Footprint::describe() const {
    std::vector<std::string> v;
    if (whole) v.emplace_back("*");
    for (const auto& [t, b] : cells) v.push_back(t + "@" + std::to_string(b));
    for (const auto& t : tracks) v.push_back("track:" + t);
    for (int b : chordBars) v.push_back("chord@" + std::to_string(b));
    for (const auto& p : planPaths) v.push_back("plan@" + p);
    return v;
}

Footprint footprintBetween(const mgl::Project& before, const mgl::Project& after) {
    Footprint fp;
    const auto diff = mgl::diffProjects(before, after);
    struct Where {
        std::string track;
        Tick start = 0;
    };
    auto index = [](const Composition& c) {
        std::map<StableId, Where> m;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) m[n.id] = {t.name, n.start};
        return m;
    };
    const auto ib = index(before.score), ia = index(after.score);
    auto add = [&](const std::map<StableId, Where>& idx, const Composition& c, StableId id) {
        if (auto it = idx.find(id); it != idx.end()) fp.cells.insert({it->second.track, detail::barOf(c, it->second.start)});
    };
    for (auto id : diff.notesAdded) add(ia, after.score, id);
    for (auto id : diff.notesRemoved) add(ib, before.score, id);
    for (auto id : diff.notesModified) {
        add(ib, before.score, id);
        add(ia, after.score, id);
    }
    for (const auto& t : diff.tracksChanged) fp.tracks.insert(t);
    for (auto i : diff.chordsChanged) {
        if (i < before.score.chords.size()) fp.chordBars.insert(detail::barOf(before.score, before.score.chords[i].start));
        if (i < after.score.chords.size()) fp.chordBars.insert(detail::barOf(after.score, after.score.chords[i].start));
    }
    for (const auto& s : diff.sectionsChanged) fp.planPaths.insert("section:" + s);
    for (const auto& p : diff.planPaths) fp.planPaths.insert(p);
    return fp;
}

Footprint footprintOf(const Snapshot& base, const ChangeRequest& r, std::string* failure) {
    auto fail = [&](std::string why) {
        if (failure) *failure = std::move(why);
        return Footprint{};
    };
    if (failure) failure->clear();
    Footprint fp;
    switch (r.kind) {
        case ChangeKind::Transaction: {
            if (r.transaction.ops.empty()) return fail("transaction without operations");
            const auto dry = detail::dryRun(base.project, r.transaction);
            if (!dry.ok) return fail(dry.locks.empty() ? dry.failure : "lock violation: " + joinLimited(dry.locks, 4));
            fp = footprintBetween(base.project, dry.project);
            break;
        }
        case ChangeKind::PlanRevision: {
            if (!r.plan) return fail("plan revision without a plan");
            const auto dry = detail::planDryRun(base.project, *r.plan, r.seed.value_or(1));
            if (!dry.ok) return fail(dry.locks.empty() ? dry.failure : "lock violation: " + joinLimited(dry.locks, 4));
            fp.whole = true;
            break;
        }
        case ChangeKind::Revert: fp.whole = true; break;
        case ChangeKind::ConstraintUpdate: break;
        case ChangeKind::LockUpdate: return fail("lock updates are made by the user only");
    }
    for (const auto& e : r.constraintEdits) fp.planPaths.insert("constraint:" + e.constraint.id);
    if (fp.empty()) return fail("the change has no effect");
    return fp;
}

std::vector<std::string> overlapCells(const Footprint& a, const Footprint& b) {
    if (a.whole || b.whole) return {"*"};
    std::set<std::string> out;
    for (const auto& c : a.cells) {
        if (b.cells.count(c)) out.insert(c.first + "@" + std::to_string(c.second));
        if (b.tracks.count(c.first)) out.insert("track:" + c.first);
    }
    for (const auto& c : b.cells)
        if (a.tracks.count(c.first)) out.insert("track:" + c.first);
    for (const auto& t : a.tracks)
        if (b.tracks.count(t)) out.insert("track:" + t);
    for (int x : a.chordBars)
        if (b.chordBars.count(x)) out.insert("chord@" + std::to_string(x));
    for (const auto& p : a.planPaths)
        if (b.planPaths.count(p)) out.insert("plan@" + p);
    return {out.begin(), out.end()};
}

std::string mergeDecisionName(MergeDecision d) {
    switch (d) {
        case MergeDecision::Pending: return "pending";
        case MergeDecision::Kept: return "kept";
        case MergeDecision::Conflict: return "conflict";
        case MergeDecision::Invalid: return "invalid";
        case MergeDecision::OverBudget: return "over_budget";
    }
    return "pending";
}

std::string proposalAuthorKindName(ProposalAuthorKind k) {
    switch (k) {
        case ProposalAuthorKind::OfflineEngine: return "offline_engine";
        case ProposalAuthorKind::Provider: return "provider";
        case ProposalAuthorKind::Person: return "person";
    }
    return "offline_engine";
}

std::string ProposalAuthor::label() const {
    switch (kind) {
        case ProposalAuthorKind::OfflineEngine: return "offline engine";
        case ProposalAuthorKind::Person: return "person";
        case ProposalAuthorKind::Provider: break;
    }
    return provider + " " + (model.empty() ? std::string("unreported") : model) + (mock ? " (mock)" : "");
}

Json ProposalAuthor::toJson() const {
    Json j = Json::object();
    j["kind"] = proposalAuthorKindName(kind);
    j["provider"] = provider;
    j["model"] = model;
    j["mock"] = mock;
    j["label"] = label();
    return j;
}

ProposalAuthor ProposalAuthor::person() {
    ProposalAuthor a;
    a.kind = ProposalAuthorKind::Person;
    return a;
}

ProposalAuthor ProposalAuthor::fromProvenance(const Provenance& p) {
    ProposalAuthor a;
    if (p.source == ProvenanceSource::Offline || !p.fallbackReason.empty()) return a;
    a.kind = ProposalAuthorKind::Provider;
    a.provider = p.provider;
    a.model = p.model;
    a.mock = p.source == ProvenanceSource::Mock;
    a.providerProfile = p.providerProfile;
    a.exchange = p.exchange;  // MG-4207
    return a;
}

std::optional<ws::ProviderRef> approvalProviderRef(const ProposalAuthor& author, std::string_view sessionProfile, std::string_view sessionModel) {
    switch (author.kind) {
        case ProposalAuthorKind::Person: return std::nullopt;
        case ProposalAuthorKind::OfflineEngine: return ws::ProviderRef{kOfflineEngineProfile, kOfflineEngineModel};
        case ProposalAuthorKind::Provider: break;
    }
    return ws::makeProviderRef(author.providerProfile.empty() ? sessionProfile : std::string_view(author.providerProfile), author.model.empty() ? sessionModel : std::string_view(author.model));
}

std::string proposalStatusName(ProposalStatus s) {
    switch (s) {
        case ProposalStatus::NotStaged: return "not_staged";
        case ProposalStatus::Staged: return "staged";
        case ProposalStatus::Restaged: return "restaged";
        case ProposalStatus::Withdrawn: return "withdrawn";
        case ProposalStatus::Applied: return "applied";
        case ProposalStatus::Rejected: return "rejected";
    }
    return "not_staged";
}

std::vector<SessionProposal> mergeProposals(const Snapshot& base, std::vector<SessionProposal> ps) {
    std::stable_sort(ps.begin(), ps.end(), [](const SessionProposal& a, const SessionProposal& b) {
        if (a.stage != b.stage) return stageIndex(a.stage) < stageIndex(b.stage);
        return a.order < b.order;
    });
    std::vector<std::size_t> kept;
    for (std::size_t i = 0; i < ps.size(); ++i) {
        auto& p = ps[i];
        if (p.decision == MergeDecision::OverBudget) continue;
        if (p.request.baseSequence != base.sequence || p.request.baseRevision != base.contentRevision) {
            p.decision = MergeDecision::Invalid;
            p.reason = "prepared on sequence " + std::to_string(p.request.baseSequence) + ", not the merge base " + std::to_string(base.sequence);
            continue;
        }
        std::string why;
        p.footprint = footprintOf(base, p.request, &why);
        if (!why.empty()) {
            p.decision = MergeDecision::Invalid;
            p.reason = "invalid: " + why;
            continue;
        }
        p.decision = MergeDecision::Kept;
        p.reason.clear();
        for (std::size_t k : kept) {
            const auto ov = overlapCells(ps[k].footprint, p.footprint);
            if (ov.empty()) continue;
            p.decision = MergeDecision::Conflict;
            p.reason = "conflicts with " + ps[k].id + " (" + ps[k].role + ") on " + joinLimited(ov, 8) + "; first wins";
            break;
        }
        if (p.decision == MergeDecision::Kept) kept.push_back(i);
    }
    return ps;
}

// ---------------- run log ----------------

std::string RunLog::sanitize(const std::string& message) {
    ai::StructuredRequest probe;
    probe.system = message;
    ProviderBudget b;
    b.maxPromptBytes = static_cast<std::size_t>(-1);
    if (promptMinimizationViolation(probe, b) || !mgl::isValidUtf8(message)) return "[redacted]";
    return cutUtf8(message, kMaxRunLogMessageBytes);
}

void RunLog::add(std::string role, std::string stage, std::string event, std::string message) {
    if (entries_.size() + 1 < kMaxRunLogEntries) {
        entries_.push_back({entries_.size() + 1, std::move(role), std::move(stage), std::move(event), sanitize(message)});
        return;
    }
    ++dropped_;
    const std::string marker = "log truncated (" + std::to_string(dropped_) + " dropped)";
    if (entries_.size() + 1 == kMaxRunLogEntries)
        entries_.push_back({entries_.size() + 1, kCoordinatorRole, "review", "truncated", marker});
    else
        entries_.back().message = marker;
}

Json RunLog::toJson() const {
    Json j = Json::object();
    Json a = Json::array();
    for (const auto& e : entries_) {
        Json x = Json::object();
        x["seq"] = static_cast<std::int64_t>(e.seq);
        x["role"] = e.role;
        x["stage"] = e.stage;
        x["event"] = e.event;
        x["message"] = e.message;
        a.push(x);
    }
    j["entries"] = a;
    j["dropped"] = static_cast<std::int64_t>(dropped_);
    return j;
}

std::string sessionStatusName(SessionStatus s) {
    switch (s) {
        case SessionStatus::Idle: return "idle";
        case SessionStatus::AwaitingApproval: return "awaiting_approval";
        case SessionStatus::Completed: return "completed";
        case SessionStatus::BudgetExhausted: return "budget_exhausted";
        case SessionStatus::Cancelled: return "cancelled";
        case SessionStatus::Failed: return "failed";
    }
    return "idle";
}

// ---------------- coordinator ----------------

struct Coordinator::StepOutput {
    std::vector<SessionFinding> findings;
    std::vector<std::pair<ChangeRequest, std::string>> proposals;
    std::vector<ProposalAuthor> authors;  // MG-834: author of proposals[i]; missing entries are the offline engine's
    std::vector<Provenance> provenance;
    std::vector<std::string> notes;
    std::optional<CriticReport> critic;
};

Coordinator::~Coordinator() = default;

std::optional<ai::ProviderFailure> Coordinator::noAnswer() const { return stopReason_; }

Coordinator::Coordinator(CompositionState& state, SessionConfig config) : state_(state), config_(std::move(config)) {
    if (auto bad = validateSessionConfig(config_)) {
        error_ = "orch.coord.bad_config: " + *bad;
        return;
    }
    order_ = sessionRoleOrder(config_);
    if (!config_.armNote.empty()) log_.add(kCoordinatorRole, "plan", "note", config_.armNote);  // MG-1593
    if (std::find(config_.roles.begin(), config_.roles.end(), kCoordinatorRole) != config_.roles.end()) {
        std::string roles;  // MG-1589: the chosen coordinator records what it sequences and the budgets it applies
        for (const auto& r : order_) roles += (roles.empty() ? "" : ", ") + r;
        log_.add(kCoordinatorRole, "plan", "note",
                 "coordinating: " + roles + "; budgets steps " + std::to_string(config_.budget.maxSteps) + ", provider calls " +
                     std::to_string(config_.budget.providerCallsPerSession) + ", proposals " + std::to_string(config_.budget.proposalsPerSession));
    }
}

bool Coordinator::cancelled(const std::string& role, SessionStage stage) {
    // MG-4749: not before the review, which sends nothing and lists what was answered.
    const auto& mayStart = config_.mayStartRole ? config_.mayStartRole : config_.mayGoOn;
    if (role != kReviewerRole && !cancelRequested_.load() && mayStart && !mayStart()) cancelRequested_ = true;
    if (!cancelRequested_.load()) return false;
    log_.add(role, sessionStageName(stage), "cancel", "cancelled by the user before " + role);
    return true;
}

RoleContext Coordinator::contextFor(const std::string& role, bool allowProvider) {
    RoleContext ctx;
    ctx.seed = config_.seed;
    ctx.model = config_.model;
    if (config_.roleClockMs) ctx.budget.nowMs = config_.roleClockMs;  // MG-4649: a test clock; empty in the product
    const auto* profile = findRoleProfile(role);
    if (!config_.provider || !allowProvider || !profile || !profile->mayUseProvider) return ctx;
    const RoleRunLimit* own = roleLimit(role);
    if (own && own->offline) {  // MG-1313
        log_.add(role, sessionStageName(*coordinatorStage(role)), "budget", "runs offline by the person's settings: " + own->reason);
        if (!answeredBefore(role, 1)) return ctx;
        // What it answered before the stop is paid for: it is used, and nothing is sent. No limit of now stands in its way.
        log_.add(role, sessionStageName(*coordinatorStage(role)), "note", "its stored answer from before the stop is used; nothing is sent");
        if (!storedOnly_) storedOnly_ = storedAnswersOnly(config_.provider->isMock());
        ctx.provider = storedOnly_.get();
        ctx.budget.storedOnly = true;
        ctx.budget.maxCalls = 32;
        ctx.budget.maxLoopOutputTokens = std::numeric_limits<std::int32_t>::max();
        recordSingles(role, ctx);
        return ctx;
    }
    const auto& b = config_.budget;
    int calls = std::min({b.providerCallsPerRole, b.providerCallsPerSession - usage_.providerCalls, std::max(1, fairCallShare())});
    const std::int64_t tokens = b.outputTokensPerSession - usage_.outputTokens;
    const bool earlier = config_.resumed || config_.looksOnly;  // MG-4765: answers of an earlier part may be stored
    if ((calls <= 0 || tokens <= 0) && !(earlier && (config_.recorder || (config_.tools && config_.tools->runner)))) {
        logProviderSpent(role, *coordinatorStage(role));
        return ctx;
    }
    if (own && own->maxRequests >= 0) calls = std::min(calls, own->maxRequests);
    if (own && own->maxOutputTokens > 0) ctx.budget.maxOutputTokens = ctx.budget.roleOutputLimit = own->maxOutputTokens;
    ctx.provider = config_.provider;
    ctx.budget.maxCalls = std::max(1, calls);
    if (config_.resumed) ctx.budget.runCallLimit = tokens > 0 ? b.providerCallsPerSession : 0;
    const int most = ctx.budget.maxOutputTokens;
    ctx.budget.maxOutputTokens = tokens > 0 ? static_cast<int>(std::min<std::int64_t>(most, tokens)) : most;
    if (earlier && config_.storedRequest && tokens < most)  // the stored answer fits only the request as it was
        if (const auto was = config_.storedRequest(role, most, 1); was && was->maxTokens > tokens) {
            ctx.budget.maxOutputTokens = was->maxTokens;
            if (config_.resumed) ctx.budget.runCallLimit = 0;
        }
    if (own && own->maxRequests >= 0 && earlier && config_.storedRequest) {  // MG-1313: what the role sent before the stop counts
        int sent = 0;
        for (const int review : {1, 2})
            if (const auto was = config_.storedRequest(role, most, review)) sent += was->sends;
        ctx.budget.newCallLimit = std::max(0, own->maxRequests - sent);
    }
    ctx.budget.maxLoopOutputTokens = std::max<std::int64_t>(0, tokens);  // MG-2975: what a second review of the same role may still use
    recordSingles(role, ctx);
    return ctx;
}

void Coordinator::recordSingles(const std::string& role, RoleContext& ctx) const {
    const ToolLoopRunner& recorder = config_.recorder || !config_.tools ? config_.recorder : config_.tools->runner;
    if (recorder)  // MG-4749: a run that can be resumed never pays twice for a single request
        ctx.budget.sendSingle = [run = recorder, mayGoOn = config_.mayGoOn, role](ai::ModelProvider& p, const ai::StructuredRequest& req, const ProviderBudget& allowed) {
            return sendRecorded(run, role, p, req, mayGoOn, allowed.runCallLimit, allowed.newCallLimit, allowed.storedOnly);
        };
}

std::optional<StoredRequest> Coordinator::answeredBefore(const std::string& role, int review) const {
    if (!(config_.resumed || config_.looksOnly) || !config_.storedRequest || !(config_.recorder || (config_.tools && config_.tools->runner))) return std::nullopt;
    auto was = config_.storedRequest(role, 1, review);
    if (was && was->answered == 0) was.reset();
    return was;
}

const RoleRunLimit* Coordinator::roleLimit(std::string_view role) const {
    const auto it = config_.roleLimits.find(role);
    return it == config_.roleLimits.end() ? nullptr : &it->second;
}

void Coordinator::logProviderSpent(const std::string& role, SessionStage stage) {
    if (providerSpentLogged_) return;
    log_.add(role, sessionStageName(stage), "budget",
             "provider budget spent (" + std::to_string(usage_.providerCalls) + " calls, " + std::to_string(usage_.outputTokens) +
                 " output tokens); later roles run offline");
    providerSpentLogged_ = true;
}

int Coordinator::fairCallShare() const {
    const int left = config_.budget.providerCallsPerSession - usage_.providerCalls;
    if (left <= 0) return 0;
    int roles = 0;
    for (std::size_t i = next_; i < order_.size(); ++i) {
        const std::string& r = order_[i];
        if (r == kReviewerRole) break;
        const auto stage = coordinatorStage(r);
        if (stage == SessionStage::Analysis && config_.parallelWorkers > 1) continue;  // the parallel analysis batch runs offline
        const auto* profile = findRoleProfile(r);
        const auto* own = roleLimit(r);
        if (profile && profile->mayUseProvider && !(own && own->offline)) ++roles;
    }
    if (roles <= 0) return left;
    return (left + roles - 1) / roles;
}

void Coordinator::attachTools(const std::string& role, SessionStage stage, const SnapshotPtr& snap, RoleContext& ctx) {
    const auto& policy = config_.tools;
    if (!policy || !ctx.provider || !snap || !policy->allows(role)) return;
    if (!ctx.provider->capabilities().toolUse) {
        log_.add(role, sessionStageName(stage), "tools", "single request: the provider does not report tool use");
        return;
    }
    if (ctx.budget.storedOnly) {  // MG-1313: the changes that the model proposed through a tool are made again from the records
        if (const auto was = answeredBefore(role, 1); !was || !was->withTools) return;
        ctx.tools = std::make_shared<RoleToolSession>(role, snap, policy);
        ctx.tools->setCancelCheck([this] { return cancelRequested(); });
        return;
    }
    const auto& b = config_.budget;
    // A tool loop gets at least kMinRoleToolTurns when they are left, otherwise the role's fair share of what remains.
    int calls = std::min({std::max(b.providerCallsPerRole, policy->turns()), b.providerCallsPerSession - usage_.providerCalls,
                          std::max(kMinRoleToolTurns, fairCallShare())});
    const auto* own = roleLimit(role);  // MG-1313
    const bool ownDecides = own && own->maxRequests >= 0 && own->maxRequests < calls;
    if (ownDecides) calls = own->maxRequests;
    if (calls < kMinRoleToolTurns && (config_.resumed || config_.looksOnly) && policy->runner) {  // MG-4765: asked with tools before, or not at all
        const auto was = config_.storedRequest ? config_.storedRequest(role, ctx.budget.maxOutputTokens, 1) : std::nullopt;
        if (was ? was->withTools : calls <= 0) calls = kMinRoleToolTurns;  // the run's limit still holds
    }
    if (calls < kMinRoleToolTurns) {
        log_.add(role, sessionStageName(stage), "tools", ownDecides ? "single request: the role's saved settings allow fewer than 2 requests"
                                                                    : "single request: fewer than 2 provider calls left in the session budget");
        return;
    }
    ctx.budget.maxCalls = calls;
    ctx.budget.maxLoopOutputTokens = std::max<std::int64_t>(0, b.outputTokensPerSession - usage_.outputTokens);
    if (const auto n = policy->inputMultiples.find(role); n != policy->inputMultiples.end()) ctx.budget.maxLoopInputMultiple = n->second;  // MG-1375
    ctx.tools = std::make_shared<RoleToolSession>(role, snap, policy);
    ctx.tools->setCancelCheck([this] { return cancelRequested(); });
    ctx.tools->setMayTakeTurn(config_.mayGoOn);  // MG-4749
    log_.add(role, sessionStageName(stage), "tools",
             "tool loop offered: up to " + std::to_string(calls) + " provider call(s); turns recorded " + policy->loopLabel +
                 (policy->callsPerTurn() != kDefaultToolCallsPerTurn ? "; calls per turn " + std::to_string(policy->callsPerTurn()) : std::string()));
}

RoleOutcome roleOutcomeOf(const Provenance& p, const std::string& stage) {
    RoleOutcome o;
    o.role = p.role;
    o.stage = stage;
    o.source = provenanceSourceName(p.source);
    o.calls = p.calls;
    o.toolLoop = p.toolLoop;
    o.truncatedResponses = p.truncatedResponses;
    o.stopReasonRaw = p.stopReasonRaw;
    o.fallback = p.source == ProvenanceSource::Offline && (p.calls > 0 || !p.fallbackReason.empty());
    if (o.fallback) o.fallbackReasonCode = p.fallbackCode.empty() ? std::string(kFallbackInvalidAnswer) : p.fallbackCode;
    o.fallbackReason = p.fallbackReason;
    if (o.fallback) o.limitText = p.limitText;
    if (o.fallback) o.unusedAnswer = p.lastAnswer;
    o.toolsWithheld = p.toolsWithheld;  // MG-4554
    return o;
}

Json roleOutcomeToJson(const RoleOutcome& o) {
    Json j = Json::object();
    j["role"] = o.role;
    j["stage"] = o.stage;
    j["source"] = o.source;
    j["calls"] = o.calls;
    j["tool_loop"] = o.toolLoop;
    j["truncated"] = o.truncatedResponses > 0;
    j["truncated_responses"] = o.truncatedResponses;
    j["stop_reason_raw"] = o.stopReasonRaw;
    j["fallback"] = o.fallback;
    j["fallback_reason_code"] = o.fallbackReasonCode;
    j["fallback_reason"] = RunLog::sanitize(o.fallbackReason);
    if (o.toolsWithheld) j["tools_withheld"] = true;  // MG-4554 (absent otherwise, so earlier records are unchanged)
    return j;
}

std::vector<RoleCompletion> roleCompletions(const std::vector<std::string>& roleOrder, const SessionUsage& usage,
                                            const std::vector<RoleOutcome>& outcomes, SessionStatus status) {
    auto has = [](const std::vector<std::string>& v, const std::string& r) { return std::find(v.begin(), v.end(), r) != v.end(); };
    const bool ended = status == SessionStatus::Cancelled || status == SessionStatus::Failed;
    std::vector<RoleCompletion> out;
    for (const auto& role : roleOrder) {
        RoleCompletion c{role, true, {}};
        // The last answer of each reviewer that the role's step asked decides: a later full answer replaces a cut one of the
        // same reviewer, not one of another, which was asked something else.
        std::map<std::string, bool> cut;
        for (const auto& o : outcomes)
            if ((o.step.empty() ? o.role : o.step) == role) cut[o.role] = o.truncatedResponses > 0;
        if (has(usage.skippedRoles, role)) c.reason = "step_budget";
        else if (ended && !has(usage.startedRoles, role)) c.reason = "not_started";
        else if (usage.stoppedRole == role) c.reason = "stopped";
        else if (std::any_of(cut.begin(), cut.end(), [](const auto& r) { return r.second; })) c.reason = "answer_cut_off";
        c.finished = c.reason.empty();
        out.push_back(std::move(c));
    }
    return out;
}

std::string roleCompletionReasonText(const std::string& reason) {
    if (reason == "step_budget") return "skipped: the step budget ran out";
    if (reason == "not_started") return "not started";
    if (reason == "stopped") return "stopped before it finished";
    if (reason == "answer_cut_off") return "answer cut off";
    return reason;
}

std::string roleCompletionText(const std::vector<RoleCompletion>& roles) {
    if (roles.empty()) return {};
    std::string list;
    for (const auto& r : roles)
        if (!r.finished) list += (list.empty() ? "" : ", ") + r.role + " (" + roleCompletionReasonText(r.reason) + ")";
    return list.empty() ? "All roles finished." : "Not finished: " + list + ".";
}

std::string roleCellText(const std::string& role, bool milestone) {
    if (!role.empty()) return role;
    return milestone ? "person" : "role not recorded";
}

void Coordinator::account(const std::string& role, SessionStage stage, const std::vector<Provenance>& provs) {
    int calls = 0;
    std::int64_t out = 0;
    std::string label;
    for (const auto& p : provs) {
        calls += p.calls;
        if (p.usage.reported) {
            usage_.tokensReported = true;
            usage_.inputTokens += p.usage.inputTokens;
            usage_.outputTokens += p.usage.outputTokens;
            out += p.usage.outputTokens;
        }
        if (p.calls > 0 && label.empty()) label = p.label();
        // MG-1141: every provenance of the step is an outcome; each fallback is announced (not only the first one).
        RoleOutcome o = roleOutcomeOf(p, sessionStageName(stage));
        if (o.role.empty()) o.role = role;
        o.step = role;
        if (o.fallback)
            log_.add(o.role, o.stage, "fallback",
                     o.fallbackReasonCode + ": " + o.fallbackReason + "; stop_reason " + (o.stopReasonRaw.empty() ? "none" : o.stopReasonRaw));
        if (o.toolsWithheld)  // MG-4554
            log_.add(o.role, o.stage, "tools", "tools withheld: less than two turns of output tokens were left, so the request went without tools and asked for the answer");
        outcomes_.push_back(std::move(o));
    }
    usage_.providerCalls += calls;
    if (calls > 0)
        log_.add(role, sessionStageName(stage), "provider", std::to_string(calls) + " provider call(s), " + std::to_string(out) + " output tokens; " + label);
    // MG-2975: said at once, because the rest of this role may already run offline
    if (calls > 0 && usage_.outputTokens >= config_.budget.outputTokensPerSession) logProviderSpent(role, stage);
}

void Coordinator::collect(const std::string& role, SessionStage stage, StepOutput&& out) {
    const std::string st = sessionStageName(stage);
    for (const auto& n : out.notes) log_.add(role, st, "note", n);
    account(role, stage, out.provenance);
    std::size_t taken = 0, dropped = 0;
    for (auto& f : out.findings) {
        if (findings_.size() >= static_cast<std::size_t>(config_.budget.findingsPerSession)) {
            ++dropped;
            continue;
        }
        f.id = "f" + std::to_string(findings_.size() + 1);
        findings_.push_back(std::move(f));
        ++taken;
    }
    usage_.findings = findings_.size();
    usage_.findingsDropped += dropped;
    std::map<std::string, int> codes;
    for (std::size_t i = findings_.size() - taken; i < findings_.size(); ++i) ++codes[findings_[i].code];
    std::vector<std::string> cs;
    for (const auto& [c, n] : codes) cs.push_back(c + " x" + std::to_string(n));
    log_.add(role, st, "finding", std::to_string(taken) + " finding(s)" + (cs.empty() ? "" : ": " + joinLimited(cs, 6)));
    if (dropped) log_.add(role, st, "budget", "findings budget reached; " + std::to_string(dropped) + " finding(s) dropped");
    if (out.critic) critique_ = std::move(out.critic);
    std::string limit;  // MG-4735: goes with each offline change, so that it is stored with it while the run goes on
    for (const auto& p : out.provenance)
        if (const auto o = roleOutcomeOf(p, st); !o.limitText.empty()) limit = o.limitText;
    for (std::size_t i = 0; i < out.proposals.size(); ++i) {
        queue(role, stage, std::move(out.proposals[i].first), std::move(out.proposals[i].second),
              i < out.authors.size() ? out.authors[i] : ProposalAuthor{});
        if (queued_.back().author.kind == ProposalAuthorKind::OfflineEngine) queued_.back().limitText = limit;
    }
}

std::string Coordinator::queue(const std::string& role, SessionStage stage, ChangeRequest req, std::string summary, ProposalAuthor author) {
    SessionProposal p;
    p.author = std::move(author);
    p.id = "s" + std::to_string(++submitted_);
    p.role = role;
    p.stage = stage;
    p.order = submitted_;
    p.request = std::move(req);
    p.summary = cutUtf8(std::move(summary), kMaxRunLogMessageBytes);
    const auto fromRole = static_cast<int>(std::count_if(queued_.begin(), queued_.end(), [&](const SessionProposal& q) {
                              return q.role == role && q.decision != MergeDecision::OverBudget;
                          }) + std::count_if(proposals_.begin(), proposals_.end(), [&](const SessionProposal& q) {
                              return q.role == role && q.decision != MergeDecision::OverBudget;
                          }));
    const auto counted = usage_.proposals;
    if (fromRole >= config_.budget.proposalsPerRole) {
        p.decision = MergeDecision::OverBudget;
        p.reason = "over the per-role proposal budget (" + std::to_string(config_.budget.proposalsPerRole) + ")";
    } else if (counted >= static_cast<std::size_t>(config_.budget.proposalsPerSession)) {
        p.decision = MergeDecision::OverBudget;
        p.reason = "over the session proposal budget (" + std::to_string(config_.budget.proposalsPerSession) + ")";
    } else {
        ++usage_.proposals;
    }
    if (p.decision == MergeDecision::OverBudget) {
        ++usage_.proposalsDropped;
        log_.add(role, sessionStageName(stage), "budget", p.id + " " + p.reason);
    } else {
        log_.add(role, sessionStageName(stage), "proposal", p.id + " " + changeKindName(p.request.kind) + ": " + p.summary);
    }
    queued_.push_back(std::move(p));
    return queued_.back().id;
}

std::string Coordinator::submit(const std::string& role, ChangeRequest request, std::string summary, std::optional<ProposalAuthor> author) {
    const auto* profile = findRoleProfile(role);
    if (!profile || !profile->proposesChanges || request.author != role) {
        log_.add(kCoordinatorRole, "review", "error", "submission refused: '" + cutUtf8(role, 32) + "' is not a proposing role or not the author");
        return {};
    }
    auto stage = coordinatorStage(role);
    if (!stage) stage = stageFromName(profile->stage);
    if (summary.empty()) summary = request.rationale.empty() ? "submitted proposal" : request.rationale;
    return queue(role, stage.value_or(SessionStage::Proposal), std::move(request), std::move(summary), author.value_or(ProposalAuthor::person()));
}

// The second review of the same role gets what the first one left. MG-4765: in a resumed run an answer that the song holds for it is used,
// however little is left; the request is asked for as it was, and the recording runner sends nothing new beyond the limits.
RoleContext Coordinator::secondReview(const std::string& role, const RoleContext& ctx, const Provenance& first) const {
    if (ctx.budget.storedOnly) {  // MG-1313
        RoleContext stored = ctx;
        const auto was = answeredBefore(role, 2);
        if (!was) stored.provider = nullptr;
        if (!was || !was->withTools) stored.tools.reset();
        return stored;
    }
    RoleContext c = remainder(ctx, first);
    if (!ctx.provider || !(config_.resumed || config_.looksOnly)) return c;
    if (config_.resumed && first.failure && leavesRoleOpen(*first.failure)) {  // the run stops at this role
        c.provider = nullptr;
        return c;
    }
    const int most = ctx.budget.maxOutputTokens;
    const auto was = config_.storedRequest ? config_.storedRequest(role, most, 2) : std::nullopt;
    if (!was) return c;
    c.provider = ctx.provider;
    const auto* own = roleLimit(role);  // MG-1313: what this review has sent before counts against the role's number too
    c.budget.newCallLimit = own && own->maxRequests >= 0 ? std::max(0, c.budget.maxCalls - was->sends) : c.budget.maxCalls;
    c.budget.maxCalls = std::max(c.budget.maxCalls, was->withTools ? kMinRoleToolTurns : 1);
    if (!was->withTools)  // it went without tools because the first review, which had them, left one call
        if (const auto before = config_.storedRequest(role, most, 1); before && before->withTools) c.tools.reset();
    const std::int64_t left = ctx.budget.maxLoopOutputTokens - first.usage.outputTokens;  // of the run's output tokens
    if (left < most) {
        c.budget.maxLoopOutputTokens = std::max<std::int64_t>(0, left);
        c.budget.maxOutputTokens = was->maxTokens > 0 ? was->maxTokens : most;
        if (config_.resumed && c.budget.maxOutputTokens > left) c.budget.runCallLimit = 0;  // only the stored answer
    }
    return c;
}

// MG-4765: a second review that a resumed run can't ask the model for is not made offline without a word. run() decides: the run stops when
// its own limit is used up; otherwise the offline part is named with this reason.
void Coordinator::sayWhyOffline(const RoleContext& ctx, const RoleContext& second, const Provenance& first, Provenance& p) const {
    if (!config_.resumed || !ctx.provider || ctx.budget.storedOnly || second.provider || (first.failure && leavesRoleOpen(*first.failure))) return;
    const bool tokens = ctx.budget.maxLoopOutputTokens > 0 && ctx.budget.maxLoopOutputTokens <= first.usage.outputTokens;
    p.failure = tokens ? ai::makeFailure(ai::FailureKind::LimitExceeded, kRunLimitCode, "the run's limit of output tokens is used up; nothing was sent")
                       : ai::makeFailure(ai::FailureKind::LimitExceeded, "tool.loop_limit", "the role's calls for this run are used up");
    p.fallbackReason = p.failure->message;
    p.fallbackCode = kFallbackBudget;
}

Coordinator::StepOutput Coordinator::runRole(const std::string& role, const SnapshotPtr& snap, const RoleContext& ctx) const {
    StepOutput out;
    const Snapshot& s = *snap;
    if (role == kLeadComposerRole) {
        auto r = planComposition(*config_.brief, ctx);
        if (!r.ok()) {
            out.notes.push_back(r.error.code + ": " + r.error.message);
            return out;
        }
        out.provenance.push_back(r.plan->provenance);
        out.authors.push_back(ProposalAuthor::fromProvenance(r.plan->provenance));  // MG-834: the plan is the provider's when used
        out.proposals.push_back({leadProposal(*r.plan, s), "plan: " + std::to_string(r.plan->sections.size()) + " sections, " +
                                                              std::to_string(r.plan->totalBars) + " bars, genre " + r.plan->genre});
    } else if (role == kHarmonicAnalystRole) {
        const auto t = reviewHarmony(s, {}, ctx);
        for (const auto& f : t.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {}, f.explanation));
        const RoleContext then = secondReview(role, ctx, t.provenance);
        auto h = reviewHarmonyPlan(s, {}, then);
        sayWhyOffline(ctx, then, t.provenance, h.provenance);
        for (const auto& f : h.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        out.provenance = {t.provenance, h.provenance};
    } else if (role == kRhythmicAnalystRole) {
        const auto r = reviewRhythm(s, {}, ctx);
        for (const auto& f : r.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        const RoleContext then = secondReview(role, ctx, r.provenance);
        auto p = analysePercussion(s, {}, then);
        sayWhyOffline(ctx, then, r.provenance, p.provenance);
        if (!p.error.empty()) out.notes.push_back("percussion check: " + p.error);
        for (const auto& f : p.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        out.provenance = {r.provenance, p.provenance};
    } else if (role == kMixTextureReviewerRole) {
        const auto o = analyseOrchestration(s, {}, ctx);
        if (!o.error.empty()) out.notes.push_back("orchestration check: " + o.error);
        for (const auto& f : o.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, f.tracks, f.explanation));
        const RoleContext then = secondReview(role, ctx, o.provenance);
        auto b = analyseBass(s, {}, then);
        sayWhyOffline(ctx, then, o.provenance, b.provenance);
        if (!b.error.empty()) out.notes.push_back("bass check: " + b.error);
        for (const auto& f : b.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track, f.other}, f.explanation));
        out.provenance = {o.provenance, b.provenance};
    } else if (role == kMusicTheoristRole) {
        const auto t = reviewHarmony(s, {}, ctx);
        out.provenance.push_back(t.provenance);
        if (auto req = theoristProposal(t, s)) {
            std::size_t n = 0;
            for (const auto& f : t.findings) n += (!f.suggestion.empty() && !f.locked) ? 1 : 0;
            out.proposals.push_back({std::move(*req), "revise " + std::to_string(n) + " chord(s) per the harmonic review"});
        } else {
            out.notes.push_back("no chord revision to propose (" + std::to_string(t.findings.size()) + " review finding(s))");
        }
    } else if (role == kTransitionSpecialistRole) {
        const auto r = analyseTransitions(s, {}, ctx);
        out.provenance.push_back(r.provenance);
        if (!r.error.empty()) out.notes.push_back("transition check: " + r.error);
        for (const auto& f : r.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, f.tracks, f.explanation));
        const TrFinding* target = nullptr;
        for (const auto& f : r.findings)
            if (!f.tracks.empty() && f.boundary.find("->") != std::string::npos) {
                target = &f;
                break;
            }
        if (!target) {
            out.notes.push_back("no bridgeable boundary finding");
            return out;
        }
        TrRequest req;
        req.into = target->boundary.substr(target->boundary.find("->") + 2);
        req.track = target->tracks.front();
        req.candidates = 2;
        const auto res = proposeTransitions(s, req, offline(ctx));
        if (!res.ok() || res.candidates.empty()) {
            out.notes.push_back("no transition candidate for " + target->boundary + " (" + (res.ok() ? std::string("none kept") : res.error.code) + ")");
            return out;
        }
        const auto& cand = res.candidates.front();
        out.proposals.push_back({transitionProposal(s, cand), "bridge " + target->boundary + " on " + req.track + " with " + cand.strategy});
    } else if (role == kIndependentCriticRole) {
        CriticOptions o;
        o.flagThreshold = config_.criticThreshold;
        auto rep = critique(criticInputFrom(s), o, ctx);
        out.provenance.push_back(rep.provenance);
        if (!rep.error.empty()) out.notes.push_back("critique: " + rep.error);
        for (const auto& f : rep.findings) {
            auto sf = finding(role, f.metric, f.severity >= 0.5 ? FindingSeverity::Warning : FindingSeverity::Info, f.bar, {f.track}, f.text);
            sf.bars = std::max(1, f.bars);
            out.findings.push_back(std::move(sf));
        }
        for (const auto& u : rep.unknowns) out.notes.push_back("unknown metric " + u.metric + ": " + u.reason);
        out.critic = std::move(rep);
    } else if (role == "harmony_specialist") {  // MG-1589: the opt-in specialists run their reviews
        const auto h = reviewHarmonyPlan(s, {}, ctx);
        out.provenance.push_back(h.provenance);
        for (const auto& f : h.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        if (h.findings.empty()) out.notes.push_back("no finding: " + h.summary);
    } else if (role == "percussion_specialist") {
        const auto p = analysePercussion(s, {}, ctx);
        out.provenance.push_back(p.provenance);
        if (!p.error.empty()) out.notes.push_back("percussion review: " + p.error);
        for (const auto& f : p.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        if (p.error.empty() && p.findings.empty()) out.notes.push_back("no finding: " + p.summary);
    } else if (role == "counterpoint_specialist") {
        const auto c = analyseCounterpoint(s, {}, ctx);
        out.provenance.push_back(c.provenance);
        if (!c.error.empty()) out.notes.push_back("counterpoint review: " + c.error);
        for (const auto& f : c.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.upper, f.lower}, f.explanation));
        if (c.error.empty() && c.findings.empty()) out.notes.push_back("no finding: " + c.summary);
    } else if (role == "expression_specialist") {
        const auto e = analyseExpression(s, {}, ctx);
        out.provenance.push_back(e.provenance);
        if (!e.error.empty()) out.notes.push_back("expression review: " + e.error);
        for (const auto& f : e.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, {f.track}, f.explanation));
        if (e.error.empty() && e.findings.empty()) out.notes.push_back("no finding: " + e.summary);
    } else if (role == "genre_specialist") {
        const auto g = analyseGenre(s, {}, ctx);
        out.provenance.push_back(g.provenance);
        if (!g.error.empty()) out.notes.push_back("genre review: " + g.error);
        for (const auto& f : g.findings) out.findings.push_back(finding(role, f.code, f.severity, f.bar, f.tracks, f.explanation));
        if (g.error.empty() && g.findings.empty()) out.notes.push_back("no finding: " + g.summary);
    } else if (isSpecialistRole(role)) {  // MG-614: one (track, section) window per specialist, guard facts, native candidate
        const auto& sp = specialistRoles();
        const auto idx = static_cast<std::uint64_t>(std::find(sp.begin(), sp.end(), role) - sp.begin());
        auto so = runSpecialist(role, s, ctx, config_.seed * 31 + idx + 1);
        out.provenance.push_back(so.provenance);
        out.notes = std::move(so.notes);
        out.proposals = std::move(so.proposals);
    } else if (role == kRevisionSpecialistRole) {
        if (!critique_ || !critique_->error.empty()) {
            out.notes.push_back("no usable critique: revision skipped");
            return out;
        }
        RevisionRequest req;
        req.maxFindings = static_cast<std::size_t>(std::min(4, config_.budget.proposalsPerRole));
        req.candidatesPerFinding = 1;
        const auto res = proposeRevisions(s, *critique_, req, offline(ctx));
        out.provenance.push_back(res.provenance);
        if (!res.ok()) {
            out.notes.push_back("revision: " + res.error.code);
            return out;
        }
        for (const auto& c : res.candidates)
            out.proposals.push_back({revisionProposal(s, c), "patch " + c.track + " bars " + std::to_string(c.bar) + ".." + std::to_string(c.bar + c.bars - 1) +
                                                                 " for " + c.findingId});
    }
    return out;
}

void Coordinator::stageKept(SessionProposal& p) {
    const auto res = state_.stage(p.request);
    const std::string st = sessionStageName(p.stage);
    if (!res.ok()) {
        p.status = ProposalStatus::NotStaged;
        p.reason = "orch.coord.state: " + res.error.code + " " + res.error.message;
        log_.add(p.role, st, "error", p.id + " not staged: " + res.error.code);
        return;
    }
    p.pendingId = res.pending->id;
    p.engineSwaps = res.pending->preview.engineSwaps;
    p.status = ProposalStatus::Staged;
    log_.add(p.role, st, "staged", p.id + " staged as " + p.pendingId + " (awaiting user approval): " + joinLimited(p.footprint.describe(), 8));
}

SnapshotPtr Coordinator::followLocks(SessionStage stage) {
    constexpr std::size_t kMaxLockedText = 240;  // a log entry holds kMaxRunLogMessageBytes
    const auto song = config_.openSong ? config_.openSong() : nullptr;
    if (song) {
        const auto was = state_.current();
        const auto taken = state_.takeLocks(*song);
        if (!taken.ok() && taken.error.code != "orch.state.empty_change")
            log_.add(kCoordinatorRole, sessionStageName(stage), "error", "locks not taken over: " + taken.error.code + " " + taken.error.message);
        if (taken.ok())
            for (auto& p : queued_) {
                if (p.request.baseSequence != was->sequence || p.request.baseRevision != was->contentRevision) continue;
                p.request.baseSequence = taken.snapshot->sequence;
                p.request.baseRevision = taken.snapshot->contentRevision;
                p.request.transaction.baseRevision = taken.snapshot->contentRevision;
            }
    }
    const auto now = state_.current();
    if (const std::string text = lockedMusicText(now->project.score, kMaxLockedText); text != lockedText_) {
        log_.add(kCoordinatorRole, sessionStageName(stage), "locks", text.empty() ? "nothing is locked any more" : "locked from here on: " + text);
        lockedText_ = text;
    }
    return now;
}

void Coordinator::review(const SnapshotPtr& snap) {
    auto merged = mergeProposals(*snap, std::move(queued_));
    queued_.clear();
    for (auto& p : merged) {
        const std::string st = sessionStageName(p.stage);
        if (p.decision == MergeDecision::Kept) {
            log_.add(kReviewerRole, "review", "decision", p.id + " kept");
            stageKept(p);
        } else if (p.decision != MergeDecision::OverBudget) {
            log_.add(kReviewerRole, "review", "decision", p.id + " " + mergeDecisionName(p.decision) + ": " + p.reason);
        }
        proposals_.push_back(std::move(p));
    }
}

// MG-4103: hands the proposals one answer added to the caller, which stores them before the next request is sent.
bool Coordinator::keepAnswer(const std::string& role, SessionStage stage, std::size_t queuedBefore, const Snapshot& base) {
    if (!config_.keepAnswer || queued_.size() <= queuedBefore) return true;
    const std::vector<SessionProposal> answer(queued_.begin() + static_cast<std::ptrdiff_t>(queuedBefore), queued_.end());
    if (auto why = config_.keepAnswer(role, base, answer)) {
        error_ = "orch.coord.keep: " + *why;
        log_.add(role, sessionStageName(stage), "error",
                 "the answer's " + std::to_string(answer.size()) + " proposal(s) could not be stored; nothing more is sent: " + *why);
        return false;
    }
    // Reader C 3: the caller stores what the session's state accepts and says the count; here only the hand-over is true.
    log_.add(role, sessionStageName(stage), "note",
             std::to_string(answer.size()) + " proposal(s) of the answer handed over to be stored before the next request");
    return true;
}

SessionStatus Coordinator::finish(SessionStatus s) {
    status_ = s;
    std::size_t staged = 0;
    for (const auto& p : proposals_) staged += (p.status == ProposalStatus::Staged) ? 1 : 0;
    std::string msg = sessionStatusName(s) + ": " + std::to_string(findings_.size()) + " finding(s), " + std::to_string(proposals_.size()) +
                      " proposal(s), " + std::to_string(staged) + " staged for approval";
    if (!error_.empty()) msg = sessionStatusName(s) + ": " + error_;
    if (std::any_of(order_.begin(), order_.end(), [](const std::string& r) { return isSpecialistRole(r); })) {
        std::string counts;  // MG-614: staged proposals per role (0 included); full map in toJson()
        for (const auto& [r, n] : stagedByRole()) counts += (counts.empty() ? "" : ", ") + r + " " + std::to_string(n);
        log_.add(kCoordinatorRole, "review", "note", "staged per role: " + counts);
    }
    log_.add(kCoordinatorRole, "review", "status", msg);
    return s;
}

// MG-4399: answers that arrived before the stop were asked for and may be paid, so they are reviewed and listed like those of a run
// that went to its end. An offline run makes the same changes again, so it lists nothing.
SessionStatus Coordinator::finishCancelled() {
    if (usage_.providerCalls > 0 && !queued_.empty()) review(followLocks(SessionStage::Review));
    return finish(SessionStatus::Cancelled);
}

bool Coordinator::planWaits() const {
    if (status_ != SessionStatus::AwaitingApproval) return false;
    for (const auto& p : state_.pending())
        if (p.id == planPending_) return p.status == PendingStatus::Pending && p.baseSequence == state_.current()->sequence;
    return false;
}

SessionStatus Coordinator::run() {
    if (status_ == SessionStatus::Completed || status_ == SessionStatus::BudgetExhausted || status_ == SessionStatus::Cancelled ||
        status_ == SessionStatus::Failed)
        return status_;
    if (!error_.empty()) return finish(SessionStatus::Failed);
    // MG-221: cancellation also ends a session that awaits the plan decision (the staged plan stays decidable)
    if (status_ == SessionStatus::AwaitingApproval && cancelled(kCoordinatorRole, SessionStage::Plan)) return finish(SessionStatus::Cancelled);
    if (planWaits()) return status_;
    if (status_ == SessionStatus::AwaitingApproval) {
        std::optional<PendingInfo> info;
        for (const auto& p : state_.pending())
            if (p.id == planPending_) info = p;
        for (auto& p : proposals_)
            if (p.pendingId == planPending_) {
                p.status = !info ? ProposalStatus::Withdrawn
                          : info->status == PendingStatus::Applied ? ProposalStatus::Applied
                          : info->status == PendingStatus::Pending ? ProposalStatus::Staged
                                                                   : ProposalStatus::Rejected;
            }
        log_.add(kLeadComposerRole, "plan", "note",
                 "plan " + planPending_ + " " + (info ? pendingStatusName(info->status) : std::string("unknown")) + "; continuing on sequence " +
                     std::to_string(state_.current()->sequence));
        status_ = SessionStatus::Idle;
    }
    while (next_ < order_.size()) {
        const std::string role = order_[next_];
        const SessionStage stage = *coordinatorStage(role);
        if (role == kReviewerRole) break;
        if (cancelled(role, stage)) return finishCancelled();
        if (usage_.steps >= config_.budget.maxSteps) {
            usage_.skippedRoles.push_back(role);
            budgetHit_ = true;
            log_.add(role, sessionStageName(stage), "budget", "skipped: session step budget of " + std::to_string(config_.budget.maxSteps) + " reached");
            ++next_;
            continue;
        }
        const auto snap = followLocks(stage);
        if (stage == SessionStage::Analysis && config_.parallelWorkers > 1) {
            std::size_t end = next_;
            while (end < order_.size() && coordinatorStage(order_[end]) == SessionStage::Analysis) ++end;
            const std::size_t room = static_cast<std::size_t>(config_.budget.maxSteps - usage_.steps);
            const std::size_t runN = std::min(end - next_, room);
            log_.add(kCoordinatorRole, "analysis", "parallel",
                     std::to_string(runN) + " analysis role(s) in parallel on " + std::to_string(config_.parallelWorkers) + " worker(s), offline");
            std::vector<StepOutput> outs(runN);
            RoleContext ctx = contextFor(role, false);
            ctx.snapshot = snap;
            for (std::size_t b = 0; b < runN; b += static_cast<std::size_t>(config_.parallelWorkers)) {
                std::vector<std::future<StepOutput>> fs;
                for (std::size_t k = b; k < std::min(runN, b + static_cast<std::size_t>(config_.parallelWorkers)); ++k)
                    fs.push_back(std::async(std::launch::async, [this, &snap, &ctx, r = order_[next_ + k]]() { return runRole(r, snap, ctx); }));
                for (std::size_t k = 0; k < fs.size(); ++k) outs[b + k] = fs[k].get();
            }
            for (std::size_t k = 0; k < runN; ++k) {
                const std::string r = order_[next_ + k];
                log_.add(r, "analysis", "start", r + " on sequence " + std::to_string(snap->sequence));
                ++usage_.steps;
                usage_.startedRoles.push_back(r);
                collect(r, SessionStage::Analysis, std::move(outs[k]));
            }
            next_ += runN;
            continue;
        }
        log_.add(role, sessionStageName(stage), "start", role + " on sequence " + std::to_string(snap->sequence));
        ++usage_.steps;
        usage_.startedRoles.push_back(role);
        RoleContext ctx = contextFor(role, true);
        ctx.snapshot = snap;
        // MG-611/MG-179: every request of the step (prompts, tool loop turns) carries the song's tracks, so the privacy
        // layer of the provider chain withholds their names (tool results included) unless the person shares them.
        std::optional<ai::SongScopedProvider> scoped;
        std::optional<LockNotedProvider> noted;
        if (ctx.provider) {
            ctx.provider = &scoped.emplace(*ctx.provider, snap->project.score, config_.privateMarks);
            // MG-3947: what is locked, in front of the layer that withholds track names. Without locks no byte is added.
            if (std::string note = lockNote(snap->project.score); !note.empty()) ctx.provider = &noted.emplace(*ctx.provider, std::move(note));
        }
        attachTools(role, stage, snap, ctx);
        StepOutput out = runRole(role, snap, ctx);
        bool stop = config_.mustStop && config_.mustStop();
        std::string why;
        if (config_.resumed && ctx.provider && !ctx.budget.storedOnly && !stop && !cancelRequested_.load())  // MG-1313: an offline role stops no run
            for (auto& pv : out.provenance) {
                if (!pv.failure) continue;
                if (pv.failure->code == "tool.loop_limit") {  // it answered, but came to no end
                    int used = usage_.providerCalls;
                    for (const auto& x : out.provenance) used += x.calls;
                    if (used >= config_.budget.providerCallsPerSession)  // because the run has no calls left
                        pv.failure = ai::makeFailure(ai::FailureKind::LimitExceeded, kRunLimitCode, "the run's limit leaves no request");
                    else
                        pv.limitText = ai::withoutCountFilePath(pv.failure->message);  // the offline part is named with it (MG-4650: no path)
                }
                if (!leavesRoleOpen(*pv.failure)) continue;
                stopReason_ = pv.failure;
                why = pv.failure->code == kRunLimitCode ? pv.failure->message : pv.fallbackReason;
                stop = true;
                break;
            }
        if (stop) {  // MG-4765: the role stays open; Resume asks it again
            stoppedAt_ = usage_.stoppedRole = role;
            cancelRequested_ = true;
            out.findings.clear();
            out.proposals.clear();
            out.authors.clear();
            std::erase_if(out.provenance, [](const auto& pv) { return pv.source == ProvenanceSource::Offline && pv.calls == 0; });
            for (auto& pv : out.provenance) pv.limitText.clear();
            log_.add(role, sessionStageName(stage), "cancel", "stopped at " + role + ": its model was not asked or gave no answer; nothing was made offline in its place");
            if (!why.empty()) log_.add(role, sessionStageName(stage), "note", "why it stopped: " + why);  // MG-4735: which limit and where it is set
        }
        // MG-4399: stopped before any answer of this role arrived: what the offline engine put in its place isn't an answer.
        if (ctx.provider && cancelRequested_.load() &&
            std::none_of(out.provenance.begin(), out.provenance.end(), [](const auto& pv) { return pv.source != ProvenanceSource::Offline; })) {
            usage_.stoppedRole = role;  // MG-3013
            out.proposals.clear();
            out.authors.clear();
        }
        if (ctx.tools) {  // MG-611: proposals staged through the propose tool join the role's proposals
            auto staged = ctx.tools->takeProposals();
            // Count successful staging before review drops or combines any proposals.
            usage_.peakToolsOffered = std::max(usage_.peakToolsOffered, ctx.tools->peakToolsOffered());
            usage_.toolInvocations += ctx.tools->toolCalls();
            usage_.replayedTurns += ctx.tools->replayedTurns();
            usage_.toolProposals += staged.size();
            log_.add(role, sessionStageName(stage), "tools",
                     std::to_string(ctx.tools->toolCalls()) + " tool call(s), " + std::to_string(staged.size()) + " tool proposal(s)");
            // MG-834: the model staged these itself through the propose tool: the provider is their author.
            ProposalAuthor model;
            model.kind = ProposalAuthorKind::Provider;
            model.provider = ctx.provider->name();
            model.mock = ctx.provider->isMock();
            for (const auto& pv : out.provenance)
                if (pv.toolLoop && pv.source != ProvenanceSource::Offline) {
                    model.provider = pv.provider;
                    model.model = pv.model;
                    model.mock = pv.source == ProvenanceSource::Mock;
                    break;
                }
            out.authors.resize(out.proposals.size());
            for (auto& p : staged) {
                out.proposals.push_back({std::move(p.request), std::move(p.summary)});
                out.authors.push_back(model);
                if (p.answeredBy) {  // MG-4765
                    out.authors.back().model = p.answeredBy->model;
                    out.authors.back().provider = out.authors.back().providerProfile = p.answeredBy->provider;
                }
            }
        }
        const std::size_t queuedBefore = queued_.size();
        collect(role, stage, std::move(out));
        if (!keepAnswer(role, stage, queuedBefore, *snap)) {
            // MG-4103 (reader K 1, 2): the answer that could not be stored (a busy song file, a changed branch) is reviewed
            // with the others before the run ends, so it is listed for approval and the session's save stores it once the
            // song file takes writes again; nothing more is sent.
            review(snap);
            return finish(SessionStatus::Failed);
        }
        ++next_;
        if (role == kLeadComposerRole) {
            review(followLocks(SessionStage::Review));
            for (const auto& p : proposals_)
                if (p.role == kLeadComposerRole && p.status == ProposalStatus::Staged) planPending_ = p.pendingId;
            if (!planPending_.empty()) {
                status_ = SessionStatus::AwaitingApproval;
                log_.add(kCoordinatorRole, "plan", "status", "awaiting_approval: plan " + planPending_ + " must be approved or rejected by the user");
                return status_;
            }
            return run();  // no plan staged: continue on the current score
        }
    }
    if (cancelled(kReviewerRole, SessionStage::Review)) return finishCancelled();
    const auto snap = followLocks(SessionStage::Review);
    usage_.startedRoles.emplace_back(kReviewerRole);
    log_.add(kReviewerRole, "review", "start", "merging " + std::to_string(queued_.size()) + " proposal(s) on sequence " + std::to_string(snap->sequence));
    review(snap);
    next_ = order_.size();
    return finish(budgetHit_ ? SessionStatus::BudgetExhausted : SessionStatus::Completed);
}

std::size_t Coordinator::refresh() {
    const auto cur = state_.current();
    std::map<std::string, PendingInfo> pend;
    for (auto& p : state_.pending()) pend[p.id] = p;
    std::size_t restaged = 0;
    for (auto& p : proposals_) {
        if (p.pendingId.empty() || (p.status != ProposalStatus::Staged && p.status != ProposalStatus::Restaged)) continue;
        const auto it = pend.find(p.pendingId);
        if (it == pend.end()) continue;
        const auto& info = it->second;
        const std::string st = sessionStageName(p.stage);
        if (info.status == PendingStatus::Applied) {
            p.status = ProposalStatus::Applied;
            log_.add(p.role, st, "note", p.id + " (" + p.pendingId + ") approved by the user");
            continue;
        }
        if (info.status == PendingStatus::Rejected) {
            p.status = ProposalStatus::Rejected;
            log_.add(p.role, st, "note", p.id + " (" + p.pendingId + ") rejected by the user");
            continue;
        }
        if (info.status == PendingStatus::Pending && info.baseSequence == cur->sequence) continue;
        auto withdraw = [&](const std::string& why) {
            (void)state_.reject(p.pendingId);
            p.status = ProposalStatus::Withdrawn;
            p.reason = why;
            log_.add(p.role, st, "withdrawn", p.id + " (" + p.pendingId + ") withdrawn: " + why);
        };
        if (p.request.kind != ChangeKind::Transaction) {
            withdraw("plan revision is not rebased");
            continue;
        }
        const auto base = state_.snapshotAt(info.baseSequence);
        if (!base) {
            withdraw("base snapshot no longer retained");
            continue;
        }
        const auto ov = overlapCells(p.footprint, footprintBetween(base->project, cur->project));
        if (!ov.empty()) {
            withdraw("overlaps approved change on " + joinLimited(ov, 8));
            continue;
        }
        const std::string old = p.pendingId;
        (void)state_.reject(old);
        ChangeRequest req = p.request;
        req.baseSequence = cur->sequence;
        req.baseRevision = cur->contentRevision;
        req.transaction.baseRevision = cur->contentRevision;
        const auto res = state_.stage(req);
        if (!res.ok()) {
            p.status = ProposalStatus::Withdrawn;
            p.reason = "re-staging refused: " + res.error.code;
            log_.add(p.role, st, "withdrawn", p.id + " (" + old + ") withdrawn: re-staging refused: " + res.error.code);
            continue;
        }
        p.request = std::move(req);
        p.pendingId = res.pending->id;
        p.engineSwaps = res.pending->preview.engineSwaps;
        p.status = ProposalStatus::Restaged;
        ++restaged;
        log_.add(p.role, st, "restaged", p.id + " superseded " + old + "; re-staged as " + p.pendingId + " on sequence " + std::to_string(cur->sequence) +
                                             " (awaiting user approval)");
    }
    return restaged;
}

void Coordinator::withdrawWaiting(const std::string& reason) {
    for (auto& p : proposals_) {
        if (p.pendingId.empty() || (p.status != ProposalStatus::Staged && p.status != ProposalStatus::Restaged)) continue;
        (void)state_.reject(p.pendingId);
        p.status = ProposalStatus::Withdrawn;
        p.reason = reason;
        log_.add(p.role, sessionStageName(p.stage), "withdrawn", p.id + " (" + p.pendingId + ") withdrawn: " + reason);
    }
}

std::map<std::string, int> Coordinator::stagedByRole() const {
    std::map<std::string, int> m;
    for (const auto& r : order_)
        if (r != kReviewerRole) m[r] = 0;
    for (const auto& p : proposals_)
        if (p.status == ProposalStatus::Staged || p.status == ProposalStatus::Restaged) ++m[p.role];
    return m;
}

Json SessionUsage::roleActivity() const {
    Json j = Json::object();
    j["peak_tools_offered"] = static_cast<std::int64_t>(peakToolsOffered);
    j["tool_invocations"] = toolInvocations;
    j["provider_turns"] = providerCalls;
    j["replayed_turns"] = replayedTurns;
    j["tool_proposals"] = static_cast<std::int64_t>(toolProposals);
    j["proposals"] = static_cast<std::int64_t>(proposals);
    j["proposals_dropped"] = static_cast<std::int64_t>(proposalsDropped);
    return j;
}

Json Coordinator::roleDispatchJson() const {
    Json j = Json::object();
    j["schema"] = kRoleDispatchSchema;
    std::vector<std::string> dispatched;
    for (const auto& r : usage_.startedRoles)
        if (std::find(dispatched.begin(), dispatched.end(), r) == dispatched.end()) dispatched.push_back(r);
    Json d = Json::array();
    for (const auto& r : dispatched) d.push(r);
    j["dispatched"] = d;
    const auto has = [](const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); };
    Json nr = Json::array();
    for (const auto& p : builtinRoleProfiles()) {
        if (has(dispatched, p.id)) continue;
        std::string reason;
        if (p.id == kCoordinatorRole) reason = "dispatcher";
        else if (!coordinatorStage(p.id)) reason = "not_runnable";
        else if (!has(order_, p.id)) reason = "not_in_session";
        else if (has(usage_.skippedRoles, p.id)) reason = "step_budget";
        else if (status_ == SessionStatus::Cancelled) reason = "cancelled";
        else if (status_ == SessionStatus::AwaitingApproval) reason = "awaiting_approval";
        else if (status_ == SessionStatus::Failed) reason = "failed";
        else reason = "not_started";
        Json x = Json::object();
        x["role"] = p.id;
        x["reason"] = reason;
        nr.push(x);
    }
    j["never_run"] = nr;
    return j;
}

std::vector<std::string> roleDispatchProblems(const Json& rd) {
    std::vector<std::string> out;
    if (!rd.isObject() || !rd["dispatched"].isArray() || !rd["never_run"].isArray()) {
        out.emplace_back("role_dispatch: missing or malformed (needs dispatched and never_run lists)");
        return out;
    }
    std::map<std::string, int> seen;
    const auto known = [](const std::string& id) {
        for (const auto& p : builtinRoleProfiles())
            if (p.id == id) return true;
        return false;
    };
    const auto note = [&](const std::string& id) {
        if (!known(id)) out.push_back("role_dispatch: unknown role '" + id + "'");
        else if (++seen[id] == 2) out.push_back("role_dispatch: role '" + id + "' named more than once");
    };
    for (const auto& r : rd["dispatched"].asArray()) note(r.isString() ? r.asString() : std::string("?"));
    for (const auto& r : rd["never_run"].asArray()) {
        const std::string id = r["role"].isString() ? r["role"].asString() : std::string("?");
        note(id);
        const std::string reason = r["reason"].isString() ? r["reason"].asString() : std::string();
        bool ok = false;
        for (const char* k : kRoleNeverRunReasons) ok = ok || reason == k;
        if (!ok) out.push_back("role_dispatch: role '" + id + "' has unknown reason '" + reason + "'");
    }
    for (const auto& p : builtinRoleProfiles())
        if (!seen.count(p.id)) out.push_back("role_dispatch: role '" + p.id + "' is neither dispatched nor listed as never run");
    return out;
}

Json Coordinator::toJson() const {
    Json j = Json::object();
    Json cfg = Json::object();
    Json roles = Json::array();
    for (const auto& r : order_) roles.push(r);
    cfg["roles"] = roles;
    const auto& b = config_.budget;
    Json bj = Json::object();
    bj["max_steps"] = b.maxSteps;
    bj["provider_calls_per_role"] = b.providerCallsPerRole;
    bj["provider_calls_per_session"] = b.providerCallsPerSession;
    bj["output_tokens_per_session"] = b.outputTokensPerSession;
    bj["proposals_per_role"] = b.proposalsPerRole;
    bj["proposals_per_session"] = b.proposalsPerSession;
    bj["findings_per_session"] = b.findingsPerSession;
    cfg["budget"] = bj;
    cfg["parallel_workers"] = config_.parallelWorkers;
    cfg["seed"] = static_cast<std::int64_t>(config_.seed);
    cfg["provider"] = config_.provider ? config_.provider->name() : std::string("offline");
    cfg["brief"] = config_.brief.has_value();
    j["config"] = cfg;
    j["status"] = sessionStatusName(status_);
    j["error"] = error_;
    Json u = Json::object();
    u["steps"] = usage_.steps;
    u["provider_calls"] = usage_.providerCalls;
    u["role_activity"] = usage_.roleActivity();
    u["tokens_reported"] = usage_.tokensReported;
    u["input_tokens"] = usage_.inputTokens;
    u["output_tokens"] = usage_.outputTokens;
    u["findings"] = static_cast<std::int64_t>(usage_.findings);
    u["findings_dropped"] = static_cast<std::int64_t>(usage_.findingsDropped);
    u["proposals"] = static_cast<std::int64_t>(usage_.proposals);
    u["proposals_dropped"] = static_cast<std::int64_t>(usage_.proposalsDropped);
    Json sk = Json::array();
    for (const auto& r : usage_.skippedRoles) sk.push(r);
    u["skipped_roles"] = sk;
    j["usage"] = u;
    j["role_dispatch"] = roleDispatchJson();  // MG-2172
    Json fs = Json::array();
    for (const auto& f : findings_) {
        Json x = Json::object();
        x["id"] = f.id;
        x["role"] = f.role;
        x["code"] = f.code;
        x["severity"] = f.severity;
        x["bar"] = f.bar;
        x["bars"] = f.bars;
        Json t = Json::array();
        for (const auto& s : f.tracks) t.push(s);
        x["tracks"] = t;
        x["text"] = RunLog::sanitize(f.text);
        fs.push(x);
    }
    j["findings"] = fs;
    Json ps = Json::array();
    for (const auto& p : proposals_) {
        Json x = Json::object();
        x["id"] = p.id;
        x["role"] = p.role;
        x["stage"] = sessionStageName(p.stage);
        x["kind"] = changeKindName(p.request.kind);
        x["summary"] = RunLog::sanitize(p.summary);
        x["decision"] = mergeDecisionName(p.decision);
        x["reason"] = RunLog::sanitize(p.reason);
        x["pending_id"] = p.pendingId;
        x["status"] = proposalStatusName(p.status);
        x["author"] = p.author.toJson();  // MG-834
        Json fp = Json::array();
        for (const auto& c : p.footprint.describe()) fp.push(c);
        x["footprint"] = fp;
        gen::addEngineSwapList(x, p.engineSwaps);  // MG-4278: only with a swap, so other session records keep their bytes
        ps.push(x);
    }
    j["proposals"] = ps;
    Json sb = Json::object();  // MG-614
    for (const auto& [r, n] : stagedByRole()) sb[r] = n;
    j["staged_by_role"] = sb;
    j["log"] = log_.toJson();
    return j;
}

}  // namespace mg::orch
