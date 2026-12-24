// Approval inbox (MG-454). See include/midigenesis/orchestration/approval_inbox.h.
#include "midigenesis/orchestration/approval_inbox.h"
#include "midigenesis/orchestration/reimport_candidate.h"

#include "midigenesis/orchestration/run_policy.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/collaborative_mode.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/stale_edit.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string modeName(ws::SessionMode m) {
    switch (m) {
        case ws::SessionMode::Guided: return "guided";
        case ws::SessionMode::Collaborative: return "collaborative";
        case ws::SessionMode::Autonomous: return "autonomous";
    }
    return "guided";
}
std::string_view areaOf(ws::SessionMode m) {
    switch (m) {
        case ws::SessionMode::Guided: return "guided";
        case ws::SessionMode::Collaborative: return "collab";
        case ws::SessionMode::Autonomous: return "auto";
    }
    return "guided";
}
bool open(ws::SessionStatus s) {
    return s == ws::SessionStatus::Active || s == ws::SessionStatus::Paused || s == ws::SessionStatus::Interrupted;
}

std::string regionText(const InboxItem& i) {
    if (i.kind == InboxItemKind::Plan) return "whole plan";
    if (i.kind == InboxItemKind::Milestone) return "milestone '" + i.milestone + "'";
    if (i.wholeSong) return "whole song";
    return "bars " + std::to_string(i.fromBar) + "-" + std::to_string(i.toBar);
}

// MG-2468: the guided analysis line of one candidate, offline: the stored evaluation (recomputed in memory when a record
// stored before kept no measures), the tracks touched and the lock check against the candidate's base.
void analyse(InboxItem& it, const CandidateRecord& rec, const Composition* base, const Composition* candidate, const std::string& failure) {
    if (!base || !candidate) {
        it.analysisFailed = true;
        it.analysis = "Analysis not available: " + failure + ". You can reject this candidate; it is not approved by default.";
        return;
    }
    CandidateEvaluation ev = rec.evaluation;
    if (!ev.metricsAvailable) ev = evaluateCandidate(*base, *candidate, Footprint{});
    std::string t = "Analysis: " + std::to_string(ev.added) + " added, " + std::to_string(ev.removed) + " removed, " +
                    std::to_string(ev.modified) + " changed; tracks ";
    if (it.tracks.empty()) t += "none";
    for (std::size_t i = 0; i < it.tracks.size(); ++i) t += (i ? ", " : "") + it.tracks[i];
    const Status locks = checkLocksBeforeSaving(*base, *candidate);
    t += locks.ok() ? std::string("; locks ok") : "; locks refused: " + locks.error().message;
    if (!ev.metricsAvailable || ev.baseMetrics.size() != ev.candidateMetrics.size()) {
        t += "; measures not available.";
    } else {
        std::size_t known = 0, changed = 0;
        for (std::size_t i = 0; i < ev.baseMetrics.size(); ++i) {
            const auto& b = ev.baseMetrics[i].second;
            const auto& c = ev.candidateMetrics[i].second;
            if (b && c) ++known;
            if (b != c) ++changed;
        }
        t += "; symbolic measures: " + std::to_string(known) + " measured, " + std::to_string(changed) + " changed.";
    }
    it.analysis = t;
}

std::set<std::string> tracksOf(const Composition& base, const NotePatch& p) {
    std::set<std::string> out;
    for (const auto& a : p.add) out.insert(a.track);
    std::map<StableId, std::string> where;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes) where[n.id] = t.name;
    for (auto id : p.remove)
        if (where.count(id)) out.insert(where[id]);
    for (const auto& m : p.modify)
        if (where.count(m.id)) out.insert(where[m.id]);
    return out;
}

}  // namespace

std::string_view inboxItemKindName(InboxItemKind k) {
    switch (k) {
        case InboxItemKind::Plan: return "plan";
        case InboxItemKind::Patch: return "patch";
        case InboxItemKind::Milestone: return "milestone";
    }
    return "patch";
}

DurableSessionStage stageForTaskKind(TaskKind k) {
    switch (k) {
        case TaskKind::Form:
        case TaskKind::Harmony:
        case TaskKind::Motif: return DurableSessionStage::Foundation;
        case TaskKind::Bass:
        case TaskKind::Rhythm: return DurableSessionStage::Sections;
        case TaskKind::Orchestration:
        case TaskKind::Expression: return DurableSessionStage::Arrangement;
        case TaskKind::Review: return DurableSessionStage::Review;
    }
    return DurableSessionStage::Review;
}

int stageOrder(DurableSessionStage s) {
    switch (s) {
        case DurableSessionStage::Plan: return 0;
        case DurableSessionStage::Foundation: return 1;
        case DurableSessionStage::Sections: return 2;
        case DurableSessionStage::Arrangement: return 3;
        case DurableSessionStage::Review: return 4;
        case DurableSessionStage::Approval: return 5;
        case DurableSessionStage::Done: return 6;
    }
    return 6;
}

std::string InboxItem::title() const {
    std::string t = std::string(inboxItemKindName(kind));
    t[0] = static_cast<char>(t[0] - 'a' + 'A');
    if (kind == InboxItemKind::Patch) t += " - " + role + " - " + taskKey + " - " + regionText(*this);
    else t += " - " + regionText(*this);
    if (stale) t += " - STALE (base changed)";
    return t;
}

std::string InboxItem::text() const {
    std::string t = title() + ". Stage " + std::string(durableSessionStageName(stage)) + ", " + modeName(mode) + " session " +
                    session.str() + " on branch " + branch + ".";
    if (kind == InboxItemKind::Patch) {
        t += " Changes: " + std::to_string(added) + " added, " + std::to_string(removed) + " removed, " + std::to_string(modified) +
             " modified";
        if (!tracks.empty()) {
            t += " on ";
            for (std::size_t i = 0; i < tracks.size(); ++i) t += (i ? ", " : "") + tracks[i];
        }
        t += ". Source: " + (mock ? std::string("scripted test result (mock), ") : std::string()) + "profile " + providerProfile +
             (model.empty() ? "" : ", model " + model) + ".";
        if (stale && equivalentHead)  // MG-2010
            t += " The song is back to the version this was prepared on: it is carried onto the newest version for you to approve.";
        else if (stale) t += " The song changed since this was prepared: approving it is refused; ask for a new candidate.";
        if (!harmony.empty()) t += " " + harmony;
        if (recovered) t += " RECOVERED after an interruption: not approved; promote it to a branch to review it.";
        if (!replacedBy.empty()) t += " Replaced by " + replacedBy.substr(0, 12) + " on a newer version.";
        if (!replaces.empty()) t += " Replaces " + replaces.substr(0, 12) + ".";
        if (!editedFrom.empty()) t += " Edited by you from " + role + "'s candidate " + editedFrom.substr(0, 12) + ".";
        if (superseded) t += " Superseded by a newer edit of the same candidate.";
        if (!analysis.empty()) t += " " + analysis;
    }
    if (kind == InboxItemKind::Plan && lastPlanChoice) t += " Last decision on this plan: " + std::string(decisionChoiceName(*lastPlanChoice)) + ".";
    return t;
}

std::string ApprovalInbox::text() const {
    std::string t = items.empty() ? "Nothing is waiting for your decision.\n" : std::to_string(items.size()) + " item(s) waiting for your decision:\n";
    for (std::size_t i = 0; i < items.size(); ++i) t += std::to_string(i + 1) + ". " + items[i].text() + "\n";
    if (!recovered.empty()) {
        t += std::to_string(recovered.size()) + " recovered candidate(s), not approved:\n";
        for (std::size_t i = 0; i < recovered.size(); ++i) t += std::to_string(i + 1) + ". " + recovered[i].text() + "\n";
    }
    for (const auto& n : notes) t += "Note: " + n + "\n";
    return t;
}

Result<ApprovalInbox> buildApprovalInbox(ws::WorkspaceService& song, SessionService& sessions) {
    ApprovalInbox inbox;
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    auto branches = song.branches();
    if (!branches.ok()) return branches.error();
    auto branchName = [&](const ws::BranchId& id) {
        for (const auto& b : branches.value())
            if (b.id == id) return b;
        return ws::BranchRecord{};
    };
    for (const auto& rec : list.value()) {
        if (!open(rec.status)) continue;
        auto view = sessions.load(rec.id);
        if (!view.ok()) {
            inbox.notes.push_back("session " + rec.id.str() + " could not be read (" + view.error().code + ")");
            continue;
        }
        const SessionView& v = view.value();
        const ws::BranchRecord br = branchName(v.record.branch);
        std::string headToken;
        auto head = song.snapshot(v.record.branch.str());
        if (head.ok()) headToken = head.value().token.str();
        std::vector<ModeDecision> decisions;
        {
            auto rd = song.store().read();
            if (!rd.ok()) return rd.error();
            auto ds = sessionDecisions(*rd.value(), rec.id);
            if (!ds.ok()) {
                inbox.notes.push_back("decisions of session " + rec.id.str() + " could not be read (" + ds.error().code + ")");
                continue;
            }
            decisions = std::move(ds).take();
        }
        std::set<std::string> decided;
        for (const auto& d : decisions)
            if (d.subject == DecisionSubject::Patch && !d.candidate.empty()) decided.insert(d.candidate);
        InboxItem base;
        base.session = rec.id;
        base.mode = v.record.mode;
        base.branch = br.name;
        base.createdAt = v.record.createdAt;
        // Plan approval (guided and collaborative sessions).
        const bool onlyAnswers = !v.tasks.empty() && std::all_of(v.tasks.begin(), v.tasks.end(), [](const auto& t) { return isAnswerTask(t.key); });
        if (v.record.mode != ws::SessionMode::Autonomous && !onlyAnswers) {  // MG-4749: a session of answer places has no plan
            const std::string digest = planDigest(v.graph);
            const auto choice = planChoiceFor(decisions, digest);
            if (choice != DecisionChoice::Approve) {
                InboxItem p = base;
                p.kind = InboxItemKind::Plan;
                p.stage = DurableSessionStage::Plan;
                p.planDigest = digest;
                p.lastPlanChoice = choice;
                p.role = "lead_composer";
                inbox.items.push_back(std::move(p));
            }
        }
        // Collaborative milestones in review.
        if (v.record.mode == ws::SessionMode::Collaborative) {
            CollaborativeMode collab(song, sessions);
            auto st = collab.status(rec.id);
            if (st.ok())
                for (const auto& m : st.value().milestones)
                    if (m.state == MilestoneState::Review) {
                        InboxItem mi = base;
                        mi.kind = InboxItemKind::Milestone;
                        mi.stage = DurableSessionStage::Approval;
                        mi.milestone = m.milestone.name;
                        inbox.items.push_back(std::move(mi));
                    }
        }
        // Candidates of tasks waiting approval, not decided yet; MG-1456: those of interrupted or uncertain tasks are
        // listed apart as recovered.
        for (const auto& t : v.tasks) {
            const bool recovered = t.state == TaskState::Interrupted || t.state == TaskState::Uncertain;
            if (t.state != TaskState::WaitingApproval && !recovered) continue;
            auto cs = listCandidates(song, t.record.id);
            if (!cs.ok()) {
                inbox.notes.push_back("candidates of task " + t.key + " could not be read (" + cs.error().code + ")");
                continue;
            }
            // MG-1454: replacement previews of this task (original -> replacement).
            std::vector<std::pair<std::string, std::string>> pairs;
            if (auto rp = rebasedPairs(song.store(), t.record.id); rp.ok()) pairs = std::move(rp).take();
            else inbox.notes.push_back("replacements of task " + t.key + " could not be read (" + rp.error().code + ")");
            // MG-2468: the newest edit of each original that is not discarded supersedes the earlier ones.
            std::map<std::string, std::string> newestEdit;  // original record -> newest edit record
            std::set<std::string> discarded;
            for (const auto& c : cs.value()) {
                if (!c.record.editedFrom || decided.count(c.recordHash)) continue;
                auto disp = candidateDisposition(song, c.record.candidateRevision);
                if (disp.ok() && disp.value().rejected) {
                    discarded.insert(c.recordHash);
                    continue;
                }
                newestEdit[*c.record.editedFrom] = c.recordHash;  // storage order: the last one is the newest
            }
            for (const auto& c : cs.value()) {
                if (decided.count(c.recordHash) || discarded.count(c.recordHash)) continue;
                InboxItem it = base;
                it.kind = InboxItemKind::Patch;
                it.stage = stageForTaskKind(t.kind);
                it.wholeSong = t.region.song;
                it.fromBar = t.region.song ? 0 : t.region.fromBar;
                it.toBar = t.region.song ? 0 : t.region.toBar;
                it.role = c.record.provenance.role;
                it.taskKey = t.key;
                it.task = t.record.id;
                it.queue = t.queue;
                it.candidate = c.recordHash;
                it.providerProfile = c.record.provenance.providerProfile;
                it.model = c.record.provenance.model;
                it.mock = c.record.provenance.mock;
                it.added = c.record.evaluation.added;
                it.removed = c.record.evaluation.removed;
                it.modified = c.record.evaluation.modified;
                it.createdAt = c.record.createdAt;
                it.stale = !headToken.empty() && c.record.baseToken != headToken;
                if (c.record.editedFrom) {
                    it.editedFrom = *c.record.editedFrom;
                    it.superseded = newestEdit[*c.record.editedFrom] != c.recordHash;
                }
                for (const auto& [original, replacement] : pairs) {
                    if (original == c.recordHash) it.replacedBy = replacement;
                    if (replacement == c.recordHash) it.replaces = original;
                }
                auto loaded = loadCandidate(song, c.recordHash);
                std::string failure = loaded.ok() ? std::string() : "the stored candidate could not be read (" + loaded.error().code + ")";
                bool analysed = false;
                if (loaded.ok()) {
                    auto baseSnap = song.snapshotAt(c.record.baseRevision.str());
                    if (baseSnap.ok()) {
                        auto tr = tracksOf(baseSnap.value().envelope.score, loaded.value().patch);
                        it.tracks.assign(tr.begin(), tr.end());
                        it.equivalentHead = it.stale && baseSnap.value().revision.envelopeHash == head.value().revision.envelopeHash;  // MG-2010
                        if (it.stale)
                            it.harmony = ws::harmonyWarning(baseSnap.value().envelope.score, head.value().envelope.score, loaded.value().envelope.score);
                        if (it.mode == ws::SessionMode::Guided)
                            analyse(it, c.record, &baseSnap.value().envelope.score, &loaded.value().envelope.score, failure);
                        analysed = true;
                    } else {
                        failure = "the candidate's base version could not be read (" + baseSnap.error().code + ")";
                    }
                }
                if (!analysed && it.mode == ws::SessionMode::Guided) analyse(it, c.record, nullptr, nullptr, failure);
                it.recovered = recovered;
                if (recovered) inbox.recovered.push_back(std::move(it));
                else inbox.items.push_back(std::move(it));
            }
        }
    }
    std::stable_sort(inbox.items.begin(), inbox.items.end(), [](const InboxItem& a, const InboxItem& b) {
        if (stageOrder(a.stage) != stageOrder(b.stage)) return stageOrder(a.stage) < stageOrder(b.stage);
        if (a.wholeSong != b.wholeSong) return a.wholeSong;
        if (a.fromBar != b.fromBar) return a.fromBar < b.fromBar;
        if (a.queue != b.queue) return a.queue < b.queue;
        return a.createdAt < b.createdAt;
    });
    return inbox;
}

ApprovalInboxActions::ApprovalInboxActions(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime ApprovalInboxActions::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

Result<ModeDecision> ApprovalInboxActions::decide(const InboxItem& item, DecisionChoice choice, const TaskActor& actor, std::string rationale) {
    const std::string_view area = areaOf(item.mode);
    if (auto s = checkPersonDecision(actor, rationale, area); !s.ok()) return s.error();
    // Re-read: the item must still be waiting.
    auto fresh = buildApprovalInbox(*song_, *sessions_);
    if (!fresh.ok()) return fresh.error();
    const auto& items = fresh.value().items;
    const auto waiting = std::find_if(items.begin(), items.end(), [&](const InboxItem& f) {
        return f.kind == item.kind && f.session == item.session && f.candidate == item.candidate && f.milestone == item.milestone;
    });
    if (waiting == items.end()) return fail("orch.inbox.gone", "this item is no longer waiting for a decision; the inbox was refreshed");
    auto view = sessions_->load(item.session);
    if (!view.ok()) return view.error();
    switch (item.kind) {
        case InboxItemKind::Plan:
            return decidePlanFor(*song_, *ids_, now(), view.value(), choice, actor, std::move(rationale));
        case InboxItemKind::Milestone: {
            if (choice == DecisionChoice::Revise) return fail("orch.inbox.choice", "a milestone is approved or rejected");
            CollaborativeMode collab(*song_, *sessions_, *ids_, clock_);
            return collab.decideMilestone(item.session, item.milestone, choice, actor, std::move(rationale));
        }
        case InboxItemKind::Patch: {
            auto person = ws::DocumentBridge::attach(*song_, view.value().record.branch.str());
            if (!person.ok()) return person.error();
            auto decision = decideCandidate(*song_, *sessions_, *ids_, now(), view.value(), person.value(), item.candidate, choice, actor,
                                            std::move(rationale), area);
            if (!decision.ok() && decision.error().code == "ws.service.stale" && !waiting->harmony.empty())  // MG-1623: say why
                return fail(decision.error().code, decision.error().message + ". " + waiting->harmony.substr(0, waiting->harmony.size() - 1));
            return decision;
        }
    }
    return fail("orch.inbox.choice", "unknown item");
}

Result<InboxStaging> ApprovalInboxActions::stageResult(const ws::SessionId& session, std::string_view candidateRecordHash) {
    RunPolicyService policy(*song_, *sessions_, *ids_, clock_);
    auto loaded = loadCandidate(*song_, candidateRecordHash);
    if (!loaded.ok()) return loaded.error();
    // The version is read before staging: staging may finish the task, and the kept version is the one it worked under.
    auto eff = policy.effectiveFor(loaded.value().record.task);
    if (!eff.ok()) return eff.error();
    auto staged = policy.stage(session, candidateRecordHash);
    if (!staged.ok()) return staged.error();
    InboxStaging out;
    out.staging = staged.value();
    if (out.staging.cause != kRecordsUnreadCause) out.policyVersion = eff.value().version;  // MG-5313: else it may be too old
    if (out.staging.cause != kRecordsUnreadCause) switch (eff.value().policy.mode) {
        case ws::SessionMode::Guided: out.mode = "guided"; break;
        case ws::SessionMode::Collaborative: out.mode = "collaborative"; break;
        case ws::SessionMode::Autonomous: out.mode = "autonomous"; break;
    }
    auto inbox = buildApprovalInbox(*song_, *sessions_);
    if (!inbox.ok()) return inbox.error();
    for (const auto& i : inbox.value().items)
        if (i.kind == InboxItemKind::Patch && i.session == session && i.candidate == candidateRecordHash) out.waiting = true;
    return out;
}

std::string RecoveredPromotion::text() const {
    return "recovered candidate " + candidate.substr(0, 12) + " is on branch " + branch + " for review; nothing was approved";
}

Result<RecoveredPromotion> ApprovalInboxActions::promoteRecovered(const InboxItem& item, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.inbox.not_permitted", "only the person promotes a recovered candidate");
    if (!item.recovered || item.kind != InboxItemKind::Patch || item.candidate.empty())
        return fail("orch.inbox.not_recovered", "only a candidate recovered after an interruption can be promoted here");
    auto fresh = buildApprovalInbox(*song_, *sessions_);
    if (!fresh.ok()) return fresh.error();
    const auto& rec = fresh.value().recovered;
    const auto found = std::find_if(rec.begin(), rec.end(), [&](const InboxItem& f) { return f.session == item.session && f.candidate == item.candidate; });
    if (found == rec.end()) return fail("orch.inbox.gone", "this candidate is no longer a recovered candidate; the inbox was refreshed");
    auto loaded = loadCandidate(*song_, item.candidate);
    if (!loaded.ok()) return loaded.error();
    auto branches = song_->branches();
    if (!branches.ok()) return branches.error();
    const std::string name = freeDraftBranchName(branches.value(), std::string(kRecoveredBranchStem) + found->taskKey);
    auto made = song_->createBranch(name, ws::BranchKind::Draft, loaded.value().record.candidateRevision.str(), ws::Actor::user());
    if (!made.ok()) return made.error();
    RecoveredPromotion p;
    p.branch = made.value().name;
    p.branchId = made.value().id;
    p.revision = loaded.value().record.candidateRevision;
    p.candidate = item.candidate;
    return p;
}

std::string ReplacementPreview::reasonText() const {
    std::string t;
    for (const auto& r : reasons) t += (t.empty() ? "" : "; ") + r.kind + " " + r.detail;
    return t;
}

std::string ReplacementPreview::text() const {
    if (kind == ReplacementKind::Offered)
        return "replacement " + replacement.substr(0, 12) + " of " + original.substr(0, 12) + " waits on version #" + std::to_string(checkedSequence);
    return "no replacement for " + original.substr(0, 12) + " on version #" + std::to_string(checkedSequence) + ": " + reasonText();
}

Result<ReplacementPreview> ApprovalInboxActions::previewReplacement(const InboxItem& item, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User)
        return fail("orch.inbox.not_permitted", "only the person asks for a replacement preview");
    if (item.kind != InboxItemKind::Patch || !item.task)
        return fail("orch.inbox.not_stale", "only a waiting candidate can be carried onto a newer version");
    auto fresh = buildApprovalInbox(*song_, *sessions_);
    if (!fresh.ok()) return fresh.error();
    const auto& items = fresh.value().items;
    const auto waiting = std::find_if(items.begin(), items.end(), [&](const InboxItem& f) {
        return f.kind == InboxItemKind::Patch && f.session == item.session && f.candidate == item.candidate;
    });
    if (waiting == items.end()) return fail("orch.inbox.gone", "this item is no longer waiting for a decision; the inbox was refreshed");
    if (!waiting->stale) return fail("orch.inbox.not_stale", "this candidate was prepared on the newest version; nothing needs replacing");
    return replay(*waiting);
}

Result<std::vector<ReplacementPreview>> ApprovalInboxActions::repreviewEquivalent() {
    auto inbox = buildApprovalInbox(*song_, *sessions_);
    if (!inbox.ok()) return inbox.error();
    std::vector<ReplacementPreview> out;
    for (const auto& it : inbox.value().items) {
        if (it.kind != InboxItemKind::Patch || !it.task || !it.equivalentHead || !it.replacedBy.empty()) continue;
        auto p = replay(it);
        if (!p.ok()) return p.error();
        out.push_back(std::move(p).take());
    }
    return out;
}

Result<ReplacementPreview> ApprovalInboxActions::replay(const InboxItem& item) {
    const InboxItem* waiting = &item;
    auto view = sessions_->load(item.session);
    if (!view.ok()) return view.error();
    auto head = song_->snapshot(view.value().record.branch.str());
    if (!head.ok()) return head.error();
    auto list = listCandidates(*song_, *waiting->task);
    if (!list.ok()) return list.error();
    const auto stored = std::find_if(list.value().begin(), list.value().end(), [&](const StoredCandidate& c) { return c.recordHash == item.candidate; });
    if (stored == list.value().end()) return fail("orch.inbox.gone", "the candidate is no longer stored for its task");
    IngestScope scope{waiting->role, waiting->wholeSong, waiting->fromBar, waiting->toBar, waiting->tracks, waiting->wholeSong ? 0 : kMaxEarlyTicks};
    auto out = rebaseCandidate(*song_, *ids_, *waiting->task, ReadSet{}, scope, *stored, head.value(), now());
    if (!out.ok()) return out.error();
    ReplacementPreview p;
    p.original = item.candidate;
    p.checkedRevision = head.value().revision.id;
    p.checkedSequence = head.value().revision.sequence;
    p.recorded = out.value().recorded;
    if (out.value().kind == RebaseKind::Rebased && out.value().rebased) {
        p.kind = ReplacementKind::Offered;
        p.replacement = out.value().rebased->recordHash;
    } else {
        p.kind = ReplacementKind::Refused;
        p.reasons = out.value().reasons;
        // A lock gesture also changes the locked track, so the overlap check may name it first: say the lock itself.
        for (const auto& t : head.value().envelope.score.tracks)
            if (t.locked && std::find(waiting->tracks.begin(), waiting->tracks.end(), t.name) != waiting->tracks.end())
                p.reasons.insert(p.reasons.begin(), {"lock", "track " + t.name + " is locked on the newest version"});
        if (p.reasons.empty()) p.reasons.push_back({"recheck", "the candidate could not be replayed"});
    }
    return p;
}

std::string InboxStaging::text() const {
    std::string t = staging.outcome == StagingOutcome::Held ? "held for review" : "staged on the session draft";
    if (staging.cause == kRecordsUnreadCause)  // MG-5313 (owner wording, draft)
        return t + ", because part of the song's records can't be read and your permission for this run isn't known: " +
               (waiting ? "waits in the inbox" : "not waiting in the inbox");
    t += " under run policy version " + std::to_string(policyVersion);
    if (!mode.empty()) t += " (" + mode + ")";
    if (staging.outcome == StagingOutcome::Held && !staging.cause.empty()) t += ", cause " + staging.cause;
    t += waiting ? ": waits in the inbox" : ": not waiting in the inbox";
    return t;
}

// ---------------- compare ----------------

namespace {

std::string opKey(const Json& j) { return j.dump(); }

std::vector<std::pair<std::string, std::string>> opsOf(const NotePatch& p) {
    std::vector<std::pair<std::string, std::string>> out;  // (key, readable)
    for (const auto& a : p.add) {
        Json j = Json::object();
        j["op"] = Json("add");
        j["track"] = Json(a.track);
        j["pitch"] = Json(a.pitch);
        j["start"] = Json(static_cast<std::int64_t>(a.start));
        j["duration"] = Json(static_cast<std::int64_t>(a.duration));
        j["velocity"] = Json(a.velocity);
        out.emplace_back(opKey(j), "add " + a.track + " pitch " + std::to_string(a.pitch) + " at tick " + std::to_string(a.start));
    }
    for (auto id : p.remove) {
        Json j = Json::object();
        j["op"] = Json("remove");
        j["id"] = Json(static_cast<std::int64_t>(id));
        out.emplace_back(opKey(j), "remove note " + std::to_string(id));
    }
    for (const auto& m : p.modify) {
        Json j = Json::object();
        j["op"] = Json("modify");
        j["id"] = Json(static_cast<std::int64_t>(m.id));
        if (m.pitch) j["pitch"] = Json(*m.pitch);
        if (m.start) j["start"] = Json(static_cast<std::int64_t>(*m.start));
        if (m.duration) j["duration"] = Json(static_cast<std::int64_t>(*m.duration));
        if (m.velocity) j["velocity"] = Json(*m.velocity);
        out.emplace_back(opKey(j), "modify note " + std::to_string(m.id) + (m.pitch ? " pitch " + std::to_string(*m.pitch) : std::string()) +
                                       (m.start ? " start " + std::to_string(*m.start) : std::string()));
    }
    return out;
}

ComparedSide sideOf(const LoadedCandidate& c) {
    ComparedSide s;
    s.candidate = c.recordHash;
    s.role = c.record.provenance.role;
    s.providerProfile = c.record.provenance.providerProfile;
    s.model = c.record.provenance.model;
    s.mock = c.record.provenance.mock;
    s.added = c.record.evaluation.added;
    s.removed = c.record.evaluation.removed;
    s.modified = c.record.evaluation.modified;
    s.footprint = c.record.evaluation.footprint;
    return s;
}

std::string num(const std::optional<double>& v) {
    if (!v) return "unknown";
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.4g", *v);
    return buf;
}

}  // namespace

std::string CandidateComparison::text() const {
    auto side = [](const char* label, const ComparedSide& s) {
        if (s.candidate.empty()) return std::string(label) + ": the base version (no changes)\n";
        return std::string(label) + ": " + s.role + ", profile " + s.providerProfile + (s.model.empty() ? "" : ", model " + s.model) +
               (s.mock ? " (scripted test result, mock)" : "") + "; " + std::to_string(s.added) + " added, " + std::to_string(s.removed) +
               " removed, " + std::to_string(s.modified) + " modified\n";
    };
    std::string t = side("A", a) + side("B", b);
    t += "Changes only in A: " + std::to_string(onlyA) + "; only in B: " + std::to_string(onlyB) + "; in both: " + std::to_string(common) + "\n";
    for (const auto& d : differences) t += "- " + d + "\n";
    if (!metrics.empty()) {
        t += "Symbolic measures (estimates, not a judgement of quality; unknown stays unknown):\n";
        for (const auto& m : metrics) t += "- " + m.id + ": base " + num(m.base) + ", A " + num(m.a) + ", B " + num(m.b) + "\n";
    }
    return t;
}

Result<CandidateComparison> compareCandidates(ws::WorkspaceService& song, std::string_view a, std::string_view b) {
    auto la = loadCandidate(song, a);
    if (!la.ok()) return la.error();
    CandidateComparison c;
    c.a = sideOf(la.value());
    NotePatch pb;
    std::optional<LoadedCandidate> lb;
    if (!b.empty()) {
        auto l = loadCandidate(song, b);
        if (!l.ok()) return l.error();
        if (l.value().record.baseRevision != la.value().record.baseRevision)
            return fail("orch.inbox.compare", "the two candidates were prepared against different song versions");
        c.b = sideOf(l.value());
        pb = l.value().patch;
        lb = std::move(l).take();
    }
    const auto oa = opsOf(la.value().patch);
    const auto ob = opsOf(pb);
    std::set<std::string> ka, kb;
    for (const auto& o : oa) ka.insert(o.first);
    for (const auto& o : ob) kb.insert(o.first);
    for (const auto& o : oa) {
        if (kb.count(o.first)) ++c.common;
        else {
            ++c.onlyA;
            c.differences.push_back("only A: " + o.second);
        }
    }
    for (const auto& o : ob)
        if (!ka.count(o.first)) {
            ++c.onlyB;
            c.differences.push_back("only B: " + o.second);
        }
    const auto& ea = la.value().record.evaluation;
    if (ea.metricsAvailable) {
        std::map<std::string, std::optional<double>> mb;
        if (lb)
            for (const auto& [id, v] : lb->record.evaluation.candidateMetrics) mb[id] = v;
        std::map<std::string, std::optional<double>> base;
        for (const auto& [id, v] : ea.baseMetrics) base[id] = v;
        for (const auto& [id, v] : ea.candidateMetrics) {
            MetricDelta d;
            d.id = id;
            d.base = base.count(id) ? base[id] : std::nullopt;
            d.a = v;
            d.b = lb ? (mb.count(id) ? mb[id] : std::nullopt) : d.base;
            c.metrics.push_back(d);
        }
    }
    return c;
}

}  // namespace mg::orch
