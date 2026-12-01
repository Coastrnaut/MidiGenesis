#pragma once
// Agent filters (MG-477). Contract: specs/477-mg-477-agent-filters/contracts/agent-filters.md.
// A read-only projection of the durable agent tasks of every song session (MG-359 sessions and tasks, MG-358 regions,
// MG-360 assignments, MG-357 states) and a faceted filter over them: role, section, track, status and provider. A
// record is visible when, for every facet with a selection, one of its values is selected (OR within a facet, AND
// across facets). Each facet lists every value present in the records (and every selected value) with the number of
// records that would be visible if that facet's selection were exactly that value, so a count is what choosing it
// shows. Whole-song tasks have the section value "" ("Whole song") and tasks covering every track the track value ""
// ("All tracks"): exact values, never expanded. Provider profiles that are not configured are named as such and never
// substituted. Nothing here writes a record, sends a request or moves a task. Part of mg_core: no Qt, no network.
#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"

namespace mg::orch {

enum class AgentFacet { Role, Section, Track, Status, Provider };
inline constexpr std::size_t kAgentFacetCount = 5;
const std::array<AgentFacet, kAgentFacetCount>& allAgentFacets();
std::string_view agentFacetName(AgentFacet f);   // role | section | track | status | provider
std::string_view agentFacetTitle(AgentFacet f);  // Role | Section | Track | Status | Provider

struct AgentRecord {
    ws::SessionId session;
    ws::SessionStatus sessionStatus = ws::SessionStatus::Active;
    std::string branch;  // the session's branch id
    ws::TaskId task;
    std::string key;     // plan key, e.g. "bass@s01"
    std::string role;    // role profile id
    std::string roleTitle;
    TaskKind kind = TaskKind::Form;
    TaskRegion region;
    std::vector<std::string> tracks;  // sorted, unique; empty = every track of the region
    TaskState state = TaskState::Queued;
    std::string providerProfile;  // "offline" or an opaque "pp_" id (never a credential)
    int queue = 0;
    // One facet value per facet, except tracks (one per track, or "" for all tracks).
    std::vector<std::string> values(AgentFacet f) const;
    // Region in words: "whole song" or "<label> bars a-b".
    std::string regionText() const;
    // One readable line: role title, key, region, tracks, state in words, provider id. No colour or symbol needed.
    std::string text() const;
};

struct AgentRecordSet {
    std::vector<AgentRecord> records;  // sessions by creation time, tasks in queue order
    std::vector<std::string> notes;    // sessions that could not be read, with the reason (not counted)
};
// Reads every session of the workspace, whatever its status. Errors: ws.store.* from listing sessions.
Result<AgentRecordSet> loadAgentRecords(SessionService& sessions);

struct AgentFilter {
    std::array<std::set<std::string>, kAgentFacetCount> selected;  // indexed by AgentFacet
    std::set<std::string>& of(AgentFacet f) { return selected[static_cast<std::size_t>(f)]; }
    const std::set<std::string>& of(AgentFacet f) const { return selected[static_cast<std::size_t>(f)]; }
    bool empty() const;
    void clear();
    // Adds the value when absent, removes it when present.
    void toggle(AgentFacet f, const std::string& value);
};

// True when the record passes every facet with a selection; `skip` facet (if any) is ignored.
bool agentRecordMatches(const AgentRecord& r, const AgentFilter& filter, const AgentFacet* skip = nullptr);

struct FacetValue {
    std::string value;
    std::string label;
    std::size_t count = 0;
    bool selected = false;
};
struct FacetCounts {
    AgentFacet facet = AgentFacet::Role;
    std::vector<FacetValue> values;
};

struct AgentFilterResult {
    std::vector<AgentRecord> visible;  // input order
    std::size_t total = 0;
    std::array<FacetCounts, kAgentFacetCount> facets;
    // "Showing V of M tasks" (+ "; no agent tasks yet" when M = 0, + "; clear the filters to see all tasks" when V = 0 < M).
    std::string summary() const;
};
AgentFilterResult applyAgentFilter(const std::vector<AgentRecord>& records, const AgentFilter& filter,
                                   const ai::ProviderProfileRegistry* registry = nullptr);

// Label of one facet value in words (role title, "Whole song", "All tracks", state words, provider label).
std::string agentFacetValueLabel(AgentFacet f, const std::string& value, const ai::ProviderProfileRegistry* registry = nullptr);
// "Offline (native algorithms)", "<label> (<model>)" for a configured profile, or
// "profile <id> (not configured on this computer)". Never another profile.
std::string providerLabel(std::string_view profile, const ai::ProviderProfileRegistry* registry);
// "waiting_approval" -> "waiting for approval", etc.
std::string taskStateWords(TaskState s);

}  // namespace mg::orch
