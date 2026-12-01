# Contract: agent filters (`midigenesis/orchestration/agent_filters.h`, namespace `mg::orch`)

- `enum class AgentFacet { Role, Section, Track, Status, Provider }`; `agentFacetName(f)` = role | section | track | status | provider.
- `Result<AgentRecordSet> loadAgentRecords(SessionService&)` — every session in creation order, tasks in queue order;
  unreadable sessions in `notes` (not counted); errors ws.store.* from listing.
- `AgentFilterResult applyAgentFilter(const std::vector<AgentRecord>&, const AgentFilter&, const ai::ProviderProfileRegistry* = nullptr)`
  — pure; visible records in input order; five facets in enum order with every present or selected value and its count.
- `std::string providerLabel(std::string_view profile, const ai::ProviderProfileRegistry*)` — "Offline (native
  algorithms)", "<label> (<model>)" for a configured profile, "profile <id> (not configured on this computer)".
- `std::string AgentFilterResult::summary()` — "Showing V of M tasks" (+ " (no agent tasks yet)" when M = 0, + " - clear
  the filters to see all tasks" when V = 0 < M).
- `AgentRecord::text()` — one readable line: role title, key, region in words, tracks, state in words, provider id.
- Nothing in this header writes, sends or starts anything.

Panel (`src/gui/agent_filters_panel.h`, `mg::gui::AgentFiltersPanel(SessionService&, const ai::ProviderProfileRegistry*)`):
object names `agentFiltersPanel`, `agentFiltersRole`, `agentFiltersSection`, `agentFiltersTrack`, `agentFiltersStatus`,
`agentFiltersProvider`, `agentFiltersResults`, `agentFiltersSummary`, `agentFiltersClear` (Alt+L), `agentFiltersRefresh` (Alt+U).
