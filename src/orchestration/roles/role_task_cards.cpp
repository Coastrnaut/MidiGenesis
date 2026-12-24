// MG-468 role task cards: one card per durable task, from stored records only (read-only).
#include "midigenesis/orchestration/role_task_cards.h"

#include <algorithm>
#include <cstdio>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/orchestration/agent_handoff.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/provenance_badges.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_dag.h"

namespace mg::orch {

namespace {

std::string money(std::int64_t micros, const std::string& currency) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%lld.%06lld", static_cast<long long>(micros / 1000000), static_cast<long long>(micros % 1000000));
    std::string s = buf;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s + " " + (currency.empty() ? std::string("(currency not recorded)") : currency);
}

std::string regionText(const TaskRegion& r) {
    if (r.song) return "whole song";
    return r.label + ", bars " + std::to_string(r.fromBar) + "-" + std::to_string(r.toBar);
}

std::string plural(std::size_t n, const char* one) { return std::to_string(n) + " " + one + (n == 1 ? "" : "s"); }

std::string kindAndModel(const ai::ProviderProfile& p) {
    return std::string(p.kind == ai::ProviderKind::Claude ? "Claude API" : "OpenAI-compatible server") + ", model " + p.model;
}

// The first `limit` characters (whole UTF-8 sequences), then "..." when something was cut.
std::string cutCharacters(const std::string& s, std::size_t limit) {
    std::size_t seen = 0;
    for (std::size_t i = 0; i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && ++seen > limit) return s.substr(0, i) + "...";
    return s;
}

void nameProvider(TaskCard& c, const ai::ProviderProfileRegistry& profiles) {
    if (c.providerProfile == kOfflineProfile) return;
    const ai::ProviderProfile* p = profiles.find(c.providerProfile);
    c.profileConfigured = p != nullptr;
    if (!p) {
        c.providerText = "profile " + c.providerProfile + " is not configured on this computer";
        return;
    }
    c.profileName = profileDisplayName(*p);
    const std::string about = kindAndModel(*p);
    c.providerText = (*c.profileName == about ? about : *c.profileName + " (" + about + ")") + ", profile " + c.providerProfile;
}

}  // namespace

std::string profileDisplayName(const ai::ProviderProfile& p) {
    if (p.label.empty() || ai::redactText(p.label, ai::PrivacyPolicy{}) != p.label) return kindAndModel(p);
    return cutCharacters(p.label, 60);
}

std::string TaskBudgetView::text() const {
    std::string s = "calls " + std::to_string(attempts) + " of " + std::to_string(callBudget) + " allowed";
    if (attempts > 0) s += "; reserved " + money(reservedMicros, currency);
    if (usageKnownAttempts > 0)
        s += "; reported usage " + std::to_string(inputTokens) + " in / " + std::to_string(outputTokens) + " out tokens (" +
             plural(usageKnownAttempts, "attempt") + ")";
    if (costMicros) s += "; reported cost " + money(*costMicros, currency);
    if (usageUnknownAttempts > 0) s += "; usage unknown for " + plural(usageUnknownAttempts, "attempt");
    return s;
}

std::string TaskLastResult::text() const {
    if (!present) return "no stored result yet";
    if (unreadable) return "unreadable (" + unreadable->code + ") " + unreadable->record;  // MG-2524
    return "candidate " + candidateRevision + " on " + candidateBranch + ": +" + std::to_string(added) + " -" + std::to_string(removed) +
           " ~" + std::to_string(modified) + " notes; " + provenance + (badge.empty() ? std::string() : "; authorship: " + badge) +
           (decision.empty() ? std::string() : "; decision: " + decision) +
           "; stored " + ws::formatUtc(at);
}

std::string TaskCard::modelText() const {
    if (mock) return "mock provider (protocol test, not a real model)";
    if (!model.empty()) return "model " + model;
    if (providerProfile == kOfflineProfile) return "no model (offline native algorithms)";
    return "model not recorded";
}

std::string TaskCard::title() const {
    const auto word = taskStateName(state);
    return std::string(vizCue(word).symbol) + " " + roleTitle + " - " + key + " - " + std::string(word);
}

std::vector<std::string> TaskCard::lines() const {
    std::vector<std::string> v;
    v.push_back(title());
    v.push_back("Assignment: " + roleTitle + " (" + role + "), " + kind + " task " + task.str() + ", assignment version " +
                std::to_string(assignmentVersion));
    v.push_back("Scope: " + region + "; tracks: " + (tracks.empty() ? std::string("all tracks of the region") : [&] {
                    std::string t;
                    for (std::size_t i = 0; i < tracks.size(); ++i) t += (i ? ", " : "") + tracks[i];
                    return t;
                }()));
    v.push_back("Provider: " + providerText + "; " + modelText());
    std::string status = "Status: " + std::string(taskStateName(state)) + " after " + plural(transitions, "recorded move");
    if (dispatchIntent) status += "; a request may have been sent";
    if (!lastReason.empty()) status += "; last reason: " + lastReason;
    v.push_back(status);
    v.push_back("Budget: " + budget.text());
    v.push_back("Last result: " + lastResult.text());
    return v;
}

std::string TaskCard::text() const {
    std::string s;
    for (const auto& l : lines()) s += l + "\n";
    return s;
}

TaskCard buildTaskCard(const SessionTaskView& t, const std::vector<TaskAttemptView>& attempts, const std::vector<StoredCandidate>& candidates,
                       const ai::ProviderProfileRegistry* profiles) {
    TaskCard c;
    c.task = t.record.id;
    c.key = t.key;
    c.kind = std::string(taskKindName(t.kind));
    c.role = t.assignment.role.empty() ? t.record.role : t.assignment.role;
    const auto* profile = findRoleProfile(c.role);
    c.roleTitle = profile ? profile->title : c.role + " (unknown role)";
    c.assignmentVersion = t.assignmentVersion;
    c.regionScope = t.assignment.role.empty() ? t.region : t.assignment.scope.region;
    c.region = regionText(c.regionScope);
    c.tracks = t.assignment.scope.tracks;
    c.providerProfile = t.assignment.role.empty() ? t.record.providerProfile : t.assignment.providerProfile;
    c.providerText = c.providerProfile == kOfflineProfile ? "offline (native algorithms)" : "provider profile " + c.providerProfile;
    if (profiles) nameProvider(c, *profiles);  // MG-2523
    c.state = t.state;
    c.dispatchIntent = t.dispatchIntent;
    c.transitions = t.transitionCount();
    if (!t.history.empty()) c.lastReason = t.history.back().reason;
    // Budget from the task row and the stored attempts.
    c.budget.callBudget = t.record.callBudget;
    c.budget.attempts = attempts.size();
    for (const auto& a : attempts) {
        c.budget.reservedMicros += a.attempt.reservedBudgetMicros;
        bool known = a.attempt.usage.known;
        std::int64_t in = a.attempt.usage.inputTokens.value_or(0), out = a.attempt.usage.outputTokens.value_or(0);
        std::optional<std::int64_t> cost = a.attempt.usage.costMicros;
        if (a.provider) {
            if (a.provider->usageKnown) {
                known = true;
                in = a.provider->inputTokens.value_or(0);
                out = a.provider->outputTokens.value_or(0);
            }
            if (a.provider->costMicros) cost = a.provider->costMicros;
            if (!a.provider->model.empty()) c.model = a.provider->model;  // latest attempt wins (oldest first)
        }
        if (known) {
            ++c.budget.usageKnownAttempts;
            c.budget.inputTokens += in;
            c.budget.outputTokens += out;
        } else {
            ++c.budget.usageUnknownAttempts;
        }
        if (cost) c.budget.costMicros = c.budget.costMicros.value_or(0) + *cost;
    }
    // Every stored candidate (storage order, oldest first); the newest is the last result.
    for (const auto& sc : candidates) {
        const auto& r = sc.record;
        TaskLastResult res;
        res.present = true;
        res.recordHash = sc.recordHash;
        res.candidateRevision = r.candidateRevision.str();
        res.candidateBranch = r.candidateBranch;
        res.added = r.evaluation.added;
        res.removed = r.evaluation.removed;
        res.modified = r.evaluation.modified;
        res.at = r.createdAt;
        res.mock = r.provenance.mock;
        res.providerProfile = r.provenance.providerProfile;
        res.model = r.provenance.model;
        if (r.provenance.mock)
            res.provenance = "mock provider (protocol test, not a real model)";
        else if (r.provenance.providerProfile == kOfflineProfile)
            res.provenance = "offline algorithmic (no model)";
        else if (!r.provenance.model.empty())
            res.provenance = "model " + r.provenance.model + " via " + r.provenance.providerProfile;
        else
            res.provenance = "provider " + r.provenance.providerProfile + ", model not recorded";
        c.results.push_back(std::move(res));
    }
    if (!c.results.empty()) {
        c.lastResult = c.results.back();
        if (c.lastResult.mock) c.mock = true;
        if (c.model.empty() && !c.lastResult.mock) c.model = c.lastResult.model;
    }
    return c;
}

std::vector<const TaskCard*> TaskCardSet::forRole(std::string_view role) const {
    std::vector<const TaskCard*> v;
    for (const auto& c : cards)
        if (c.role == role) v.push_back(&c);
    return v;
}

std::string TaskCardSet::text() const {
    std::string s = "Task cards of session " + session.str() + " (" + plural(cards.size(), "task") + ")\n";
    for (const auto& c : cards) s += c.text() + "\n";
    return s;
}

std::string TaskCardGroups::text() const {
    if (groups.empty()) return "No tasks in this session";
    std::string s;
    for (const auto& g : groups) {
        s += g.heading + " (" + plural(g.cards.size(), "task") + ", " + std::to_string(g.done) + " done)\n";
        for (const TaskCard* c : g.cards) s += "  " + c->title() + "\n";
    }
    return s;
}

TaskCardGroups groupTaskCards(const TaskCardSet& set, const std::vector<Section>& sections) {
    // Song order: sections by start bar (stable for equal starts).
    std::vector<std::size_t> order(sections.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return sections[a].startBar < sections[b].startBar; });
    TaskCardGroup whole{"Whole song", {}, 0}, other{"Other regions", {}, 0};
    std::vector<TaskCardGroup> bySection(order.size());
    for (std::size_t k = 0; k < order.size(); ++k) {
        const Section& sec = sections[order[k]];
        bySection[k].heading = sec.label + ", bars " + std::to_string(sec.startBar + 1) + "-" + std::to_string(sec.startBar + sec.bars);
    }
    for (const auto& c : set.cards) {
        TaskCardGroup* g = &other;
        if (c.regionScope.song) {
            g = &whole;
        } else {
            for (std::size_t k = 0; k < order.size(); ++k) {
                const Section& sec = sections[order[k]];
                if (c.regionScope.fromBar >= sec.startBar + 1 && c.regionScope.fromBar <= sec.startBar + sec.bars) {
                    g = &bySection[k];
                    break;
                }
            }
        }
        g->cards.push_back(&c);
        if (c.state == TaskState::Succeeded) ++g->done;
    }
    TaskCardGroups out;
    if (!whole.cards.empty()) out.groups.push_back(std::move(whole));
    for (auto& g : bySection)
        if (!g.cards.empty()) out.groups.push_back(std::move(g));
    if (!other.cards.empty()) out.groups.push_back(std::move(other));
    return out;
}

Result<TaskCardSet> roleTaskCardsFor(ws::WorkspaceService& service, const ws::SessionId& session, const ai::ProviderProfileRegistry* profiles) {
    TaskCardSet set;
    set.session = session;
    SessionView view;
    std::map<std::string, std::vector<TaskAttemptView>> attemptsByTask;
    std::map<std::string, std::string> currencyOf;
    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto& r = *rd.value();
        auto v = loadSessionFrom(r, session);
        if (!v.ok()) return v.error();
        view = std::move(v).value();
        auto attempts = r.attemptsForSession(session);
        if (!attempts.ok()) return attempts.error();
        for (const auto& a : attempts.value()) {
            TaskAttemptView av;
            av.attempt = a;
            auto j = r.journalEntry(a.id);
            if (!j.ok()) return j.error();
            if (j.value() && j.value()->providerAttempt) {
                auto p = r.providerAttempt(*j.value()->providerAttempt);
                if (!p.ok()) return p.error();
                av.provider = p.value();
                if (av.provider) {
                    auto b = r.providerBudget(av.provider->sessionBudget);
                    if (b.ok() && b.value()) currencyOf[a.task.str()] = b.value()->limits.currency;
                }
            }
            attemptsByTask[a.task.str()].push_back(std::move(av));
        }
    }  // reader released before the candidate reads (an adapter allows one open transaction)
    for (const auto& t : view.tasks) {
        const auto it = attemptsByTask.find(t.record.id.str());
        static const std::vector<TaskAttemptView> none;
        auto cands = listCandidates(service, t.record.id);
        if (!cands.ok()) {
            // MG-2524: one task's unreadable candidate record stays on that task's card. Readable results as before, one
            // unreadable result per record that failed (stored order); the last result is the newest record's.
            auto each = listCandidatesEach(service, t.record.id);
            if (!each.ok()) return each.error();
            std::vector<StoredCandidate> readable;
            for (const auto& r : each.value())
                if (r.candidate) readable.push_back(*r.candidate);
            TaskCard card = buildTaskCard(t, it == attemptsByTask.end() ? none : it->second, readable, profiles);
            std::vector<TaskLastResult> results;
            std::size_t next = 0;
            for (const auto& r : each.value()) {
                if (r.candidate && next < card.results.size()) {
                    results.push_back(card.results[next++]);
                    continue;
                }
                TaskLastResult u;
                u.present = true;
                u.recordHash = r.recordHash;
                u.provenance = "result unreadable";
                u.unreadable = TaskResultUnreadable{r.error ? r.error->code : std::string("cand.record"), r.recordHash};
                results.push_back(std::move(u));
            }
            card.results = std::move(results);
            if (!card.results.empty()) card.lastResult = card.results.back();
            if (auto cur = currencyOf.find(t.record.id.str()); cur != currencyOf.end()) card.budget.currency = cur->second;
            set.cards.push_back(std::move(card));
            continue;
        }
        TaskCard card = buildTaskCard(t, it == attemptsByTask.end() ? none : it->second, cands.value(), profiles);
        if (auto cur = currencyOf.find(t.record.id.str()); cur != currencyOf.end()) card.budget.currency = cur->second;
        set.cards.push_back(std::move(card));
    }
    // The person's decisions come from the MG-473 handoff view (one reading of the session's decision records), not
    // a second lookup here.
    SessionService sessions(service.store());
    auto handoff = buildHandoffView(service, sessions, session);
    if (!handoff.ok()) return handoff.error();
    for (auto& c : set.cards) {
        const auto* h = handoff.value().find(c.key);
        if (!h) continue;
        auto decide = [&](TaskLastResult& r) {
            for (const auto& hc : h->candidates)
                if (hc.record == r.recordHash) r.decision = std::string(outputDecisionName(hc.decision));
        };
        for (auto& r : c.results) decide(r);
        if (c.lastResult.present) decide(c.lastResult);
    }
    // MG-471: the authorship badge of each last result, from the shared proposal-detail provenance.
    for (auto& c : set.cards) {
        if (!c.lastResult.present || c.lastResult.unreadable) continue;  // MG-2524: an unreadable record has no badge
        auto b = candidateBadge(service, c.lastResult.recordHash);
        if (!b.ok()) return b.error();
        c.lastResult.badge = b.value().text();
        if (!c.results.empty()) c.results.back().badge = c.lastResult.badge;
    }
    return set;
}

}  // namespace mg::orch
