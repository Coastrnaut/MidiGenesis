# Data model: MG-477 Agent filters

All entities are in-memory projections; nothing is stored.

| Entity | Fields | Source |
|---|---|---|
| AgentRecord | session (id), sessionStatus, branch (id string), task (id), key, role, roleTitle, kind, region (song or label + bars), tracks (sorted; empty = all tracks), state, providerProfile, queue | MG-359 session view, MG-360 assignment |
| AgentFilter | roles, sections, tracks, providers (sets of value strings), states (set of TaskState) | view state |
| FacetValue | value, label, count, selected | computed |
| FacetCounts | facet (role, section, track, status, provider), values | computed |
| AgentFilterResult | visible (records), total, facets (5), notes, summary() | computed |

Value strings: role = role id; section = region label, "" for the whole song (label "Whole song"); track = track name,
"" for all tracks (label "All tracks"); status = MG-357 state name; provider = "offline" or "pp_" id.

Facet value order: role by MG-218 profile order; section whole song first, then by first bar, then label; track
"All tracks" first then by name; status by lifecycle order; provider offline first then id.

Rules: a record matches a facet when the facet selection is empty or contains one of its values (tracks: any of its
tracks, or "" when it covers all tracks). Visible = matches every facet. Count(facet f, value v) = |records matching
every facet g != f and with value v for f|.
