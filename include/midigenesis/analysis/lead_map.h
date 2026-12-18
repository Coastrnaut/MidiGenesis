#pragma once
// MG-3684 (owner decision 221): the per-song lead-lane map of the industrial titles. One pinned file,
// resources/factory/industrial/lead-lanes.tsv (manifest id factory.leadmap.industrial, embedded in mg_core), holds one
// row per title: the lane code (or `unknown`, never guessed), the sha256 of the title's original chart text and the
// reason. The chart analysis takes a title instead of a lane (`lead_title`); accept.py reads the same file.
// Qt-free, network-free, deterministic. Spec: specs/3684-mg-3684-industrial-lead-lane-map/.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"

namespace mg::analysis {

inline constexpr const char* kLeadMapHeader = "title\tlane\tsource_sha256\treason";
inline constexpr const char* kIndustrialLeadMapId = "factory.leadmap.industrial";

struct LeadEntry {
    std::string title;         // three digits
    std::string lane;          // empty when the map records `unknown`
    std::string sourceSha256;  // sha256 of the title's original chart bytes
    std::string reason;
    bool known() const { return !lane.empty(); }
};

struct LeadMap {
    std::string id;
    std::string sha256;  // sha256 of the map text (LF line ends), as the manifest records it
    std::vector<LeadEntry> entries;
};

// Reads a lead-lane map (CR before LF ignored). Error code lead_map.format: header, field count, title form (three
// digits), duplicate title, empty lane, lane form (letters and digits, or `unknown`), hash form (64 lower-case hex),
// empty reason.
Result<LeadMap> readLeadMap(std::string_view text);
// The entry for a title, or null when the map has no row for it.
const LeadEntry* findLead(const LeadMap& map, std::string_view title);
// The embedded industrial map (read once). Error lead_map.missing when the build carries no such resource.
Result<LeadMap> industrialLeadMap();
// The bytes of an embedded manifest resource with CR removed (empty when absent); shared with the keymap profiles.
std::string embeddedResource(std::string_view manifestId);

}  // namespace mg::analysis
