// Agent filters (MG-477). Contract: specs/477-mg-477-agent-filters/contracts/agent-filters.md.
#include "midigenesis/orchestration/agent_filters.h"

#include <algorithm>
#include <map>
#include <utility>

#include "midigenesis/orchestration/role.h"

namespace mg::orch {

namespace {

std::size_t idx(AgentFacet f) { return static_cast<std::size_t>(f); }

int roleOrder(const std::string& role) {
    const auto& all = builtinRoleProfiles();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i].id == role) return static_cast<int>(i);
    return static_cast<int>(all.size());
}

int stateOrder(const std::string& name) {
    const auto s = taskStateFromName(name);
    if (!s) return static_cast<int>(kTaskStateCount);
    const auto& all = allTaskStates();
    for (std::size_t i = 0; i < all.size(); ++i)
        if (all[i] == *s) return static_cast<int>(i);
    return static_cast<int>(kTaskStateCount);
}

}  // namespace

const std::array<AgentFacet, kAgentFacetCount>& allAgentFacets() {
    static const std::array<AgentFacet, kAgentFacetCount> a{AgentFacet::Role, AgentFacet::Section, AgentFacet::Track, AgentFacet::Status,
                                                           AgentFacet::Provider};
    return a;
}

std::string_view agentFacetName(AgentFacet f) {
    switch (f) {
        case AgentFacet::Role: return "role";
        case AgentFacet::Section: return "section";
        case AgentFacet::Track: return "track";
        case AgentFacet::Status: return "status";
        case AgentFacet::Provider: return "provider";
    }
    return "role";
}

std::string_view agentFacetTitle(AgentFacet f) {
    switch (f) {
        case AgentFacet::Role: return "Role";
        case AgentFacet::Section: return "Section";
        case AgentFacet::Track: return "Track";
        case AgentFacet::Status: return "Status";
        case AgentFacet::Provider: return "Provider";
    }
    return "Role";
}

std::string taskStateWords(TaskState s) {
    switch (s) {
        case TaskState::Queued: return "queued";
        case TaskState::Ready: return "ready";
        case TaskState::Running: return "running";
        case TaskState::WaitingApproval: return "waiting for approval";
        case TaskState::Succeeded: return "succeeded";
        case TaskState::Failed: return "failed";
        case TaskState::Cancelled: return "cancelled";
        case TaskState::Interrupted: return "interrupted";
        case TaskState::Uncertain: return "uncertain (a request may have been sent)";
    }
    return "queued";
}

std::vector<std::string> AgentRecord::values(AgentFacet f) const {
    switch (f) {
        case AgentFacet::Role: return {role};
        case AgentFacet::Section: return {region.song ? std::string() : region.label};
        case AgentFacet::Track: return tracks.empty() ? std::vector<std::string>{std::string()} : tracks;
        case AgentFacet::Status: return {std::string(taskStateName(state))};
        case AgentFacet::Provider: return {providerProfile};
    }
    return {};
}

std::string AgentRecord::regionText() const {
    if (region.song) return "whole song";
    return region.label + " bars " + std::to_string(region.fromBar) + "-" + std::to_string(region.toBar);
}

std::string AgentRecord::text() const {
    std::string tr = "all tracks";
    if (!tracks.empty()) {
        tr.clear();
        for (const auto& t : tracks) tr += (tr.empty() ? "" : ", ") + t;
    }
    return (roleTitle.empty() ? role : roleTitle) + " - " + key + " - " + regionText() + " - " + tr + " - " + taskStateWords(state) +
           " - provider " + providerProfile;
}

Result<AgentRecordSet> loadAgentRecords(SessionService& sessions) {
    auto list = sessions.list();
    if (!list.ok()) return list.error();
    auto rows = list.value();
    std::stable_sort(rows.begin(), rows.end(), [](const ws::WorkspaceSessionRecord& a, const ws::WorkspaceSessionRecord& b) {
        if (a.createdAt.ms != b.createdAt.ms) return a.createdAt.ms < b.createdAt.ms;
        return a.id.str() < b.id.str();
    });
    AgentRecordSet out;
    for (const auto& row : rows) {
        auto v = sessions.load(row.id);
        if (!v.ok()) {
            out.notes.push_back("Session " + row.id.str() + " could not be read: " + v.error().message);
            continue;
        }
        const SessionView& sv = v.value();
        for (const auto& t : sv.tasks) {
            AgentRecord r;
            r.session = sv.record.id;
            r.sessionStatus = sv.record.status;
            r.branch = sv.record.branch.str();
            r.task = t.record.id;
            r.key = t.key;
            r.role = t.record.role;
            const auto* p = findRoleProfile(r.role);
            r.roleTitle = p ? p->title : r.role;
            r.kind = t.kind;
            r.region = t.region;
            r.tracks = t.assignment.scope.tracks;
            std::sort(r.tracks.begin(), r.tracks.end());
            r.tracks.erase(std::unique(r.tracks.begin(), r.tracks.end()), r.tracks.end());
            r.state = t.state;
            r.providerProfile = t.record.providerProfile;
            r.queue = t.queue;
            out.records.push_back(std::move(r));
        }
    }
    return out;
}

bool AgentFilter::empty() const {
    for (const auto& s : selected)
        if (!s.empty()) return false;
    return true;
}

void AgentFilter::clear() {
    for (auto& s : selected) s.clear();
}

void AgentFilter::toggle(AgentFacet f, const std::string& value) {
    auto& s = of(f);
    if (!s.erase(value)) s.insert(value);
}

bool agentRecordMatches(const AgentRecord& r, const AgentFilter& filter, const AgentFacet* skip) {
    for (auto f : allAgentFacets()) {
        if (skip && *skip == f) continue;
        const auto& sel = filter.of(f);
        if (sel.empty()) continue;
        bool any = false;
        for (const auto& v : r.values(f))
            if (sel.count(v)) {
                any = true;
                break;
            }
        if (!any) return false;
    }
    return true;
}

std::string providerLabel(std::string_view profile, const ai::ProviderProfileRegistry* registry) {
    if (profile == kOfflineProfile) return "Offline (native algorithms)";
    if (registry) {
        if (const auto* p = registry->find(profile)) {
            if (p->kind == ai::ProviderKind::Offline) return "Offline (native algorithms)";
            const std::string name = p->label.empty() ? ai::providerKindName(p->kind) : p->label;
            return name + " (" + p->model + ")";
        }
    }
    return "profile " + std::string(profile) + " (not configured on this computer)";
}

std::string agentFacetValueLabel(AgentFacet f, const std::string& value, const ai::ProviderProfileRegistry* registry) {
    switch (f) {
        case AgentFacet::Role: {
            const auto* p = findRoleProfile(value);
            return p ? p->title : value;
        }
        case AgentFacet::Section: return value.empty() ? "Whole song" : value;
        case AgentFacet::Track: return value.empty() ? "All tracks" : value;
        case AgentFacet::Status: {
            const auto s = taskStateFromName(value);
            return s ? taskStateWords(*s) : value;
        }
        case AgentFacet::Provider: return providerLabel(value, registry);
    }
    return value;
}

std::string AgentFilterResult::summary() const {
    std::string s = "Showing " + std::to_string(visible.size()) + " of " + std::to_string(total) + " tasks";
    if (total == 0) s += "; no agent tasks yet";
    else if (visible.empty()) s += "; clear the filters to see all tasks";
    return s;
}

AgentFilterResult applyAgentFilter(const std::vector<AgentRecord>& records, const AgentFilter& filter, const ai::ProviderProfileRegistry* registry) {
    AgentFilterResult out;
    out.total = records.size();
    for (const auto& r : records)
        if (agentRecordMatches(r, filter, nullptr)) out.visible.push_back(r);

    // Section order key: first bar of the section (whole song first).
    std::map<std::string, int> sectionBar;
    for (const auto& r : records)
        if (!r.region.song) {
            auto it = sectionBar.find(r.region.label);
            if (it == sectionBar.end() || r.region.fromBar < it->second) sectionBar[r.region.label] = r.region.fromBar;
        }

    for (auto f : allAgentFacets()) {
        FacetCounts& fc = out.facets[idx(f)];
        fc.facet = f;
        std::map<std::string, std::size_t> counts;
        for (const auto& v : filter.of(f)) counts.emplace(v, 0);
        for (const auto& r : records) {
            const auto vals = r.values(f);
            for (const auto& v : vals) counts.emplace(v, 0);
            if (!agentRecordMatches(r, filter, &f)) continue;
            for (const auto& v : vals) ++counts[v];
        }
        for (const auto& [v, n] : counts) fc.values.push_back(FacetValue{v, agentFacetValueLabel(f, v, registry), n, filter.of(f).count(v) > 0});
        auto key = [&](const FacetValue& x) -> std::pair<int, std::string> {
            switch (f) {
                case AgentFacet::Role: return {roleOrder(x.value), x.value};
                case AgentFacet::Section: {
                    if (x.value.empty()) return {-1, x.value};
                    auto it = sectionBar.find(x.value);
                    return {it == sectionBar.end() ? kMaxPlanBar + 1 : it->second, x.value};
                }
                case AgentFacet::Track: return {x.value.empty() ? 0 : 1, x.value};
                case AgentFacet::Status: return {stateOrder(x.value), x.value};
                case AgentFacet::Provider: return {x.value == kOfflineProfile ? 0 : 1, x.value};
            }
            return {0, x.value};
        };
        std::stable_sort(fc.values.begin(), fc.values.end(), [&](const FacetValue& a, const FacetValue& b) { return key(a) < key(b); });
    }
    return out;
}

}  // namespace mg::orch
