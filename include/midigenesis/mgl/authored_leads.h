#pragma once
// MG-621 owner amendment 2026-12-03 (second): "Turn chord_snap on for AI- and template-written leads, keeping the engine
// default off?" - "Yes, do item 1". Contract: specs/621-mg-621-chord-aware-melody-engines/contracts/authored-leads.md.
// A plan authored by AI or a template (the AI song flow's generation plan, the lead-composer planner) gets
// `PARAM chord_snap = 1` on every lead track (ROLE lead or melody, case-insensitive) for each engine it uses that
// declares the parameter. An explicit chord_snap (0 or 1) is never changed; other tracks and engines are left alone.
// Hand-written plans never pass through this function. Part of mg_core: no Qt, no I/O.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/mgl/ast.h"

namespace mg::mgl {

inline constexpr const char* kChordSnapParam = "chord_snap";

struct AuthoredLeadAddition {
    std::string track;
    std::string section;  // "" = track level (all sections)
    std::string engine;
};

// True when the registered engine declares a `chord_snap` parameter (the MG-621 motif and phrase engines).
bool engineTakesChordSnap(std::string_view engine);

// Adds chord_snap = 1 per the rules above: at track level when the track engine and every IN-block engine declare it
// and the track sets no chord_snap (an explicit IN-block value wins over the track value and stays); otherwise in each IN block whose effective engine (its own or
// the inherited track engine) declares it, unless the track or the block already sets chord_snap. Returns one entry per
// addition; a second call returns none.
std::vector<AuthoredLeadAddition> snapAuthoredLeads(Document& doc);

}  // namespace mg::mgl
