// MG-621 owner amendment 2026-12-03 (second): chord_snap on for AI- and template-written leads.
// See include/midigenesis/mgl/authored_leads.h.
#include "midigenesis/mgl/authored_leads.h"

#include <algorithm>
#include <cctype>
#include <optional>

#include "midigenesis/generators/math.h"

namespace mg::mgl {

namespace {

bool isLead(const TrackStmt& t) {
    if (!t.role) return false;
    std::string r = *t.role;
    for (char& c : r) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return r == "lead" || r == "melody";
}

}  // namespace

bool engineTakesChordSnap(std::string_view engine) {
    if (engine.empty()) return false;
    auto info = gen::GeneratorRegistry::builtin().info(std::string(engine));
    if (!info.ok()) return false;
    const auto& ps = info.value().params;
    return std::any_of(ps.begin(), ps.end(), [](const gen::ParamSpec& p) { return p.name == kChordSnapParam; });
}

std::vector<AuthoredLeadAddition> snapAuthoredLeads(Document& doc) {
    std::vector<AuthoredLeadAddition> out;
    for (auto& t : doc.tracks) {
        if (!isLead(t) || t.params.count(kChordSnapParam)) continue;  // not a lead, or an explicit track value
        const bool trackAware = t.engine && engineTakesChordSnap(*t.engine);
        bool allAware = trackAware;
        for (const auto& o : t.overrides)
            if (o.engine && !engineTakesChordSnap(*o.engine)) allAware = false;
        // Every engine takes it: write the track value; an explicit IN-block value wins over it and stays (FR-022).
        if (allAware) {
            t.params[kChordSnapParam] = 1.0;
            out.push_back({t.name, "", *t.engine});
            continue;
        }
        for (auto& o : t.overrides) {
            if (o.params.count(kChordSnapParam)) continue;
            // the block's effective engine: its own, or the track engine unless a block THEME replaces it (MG-617)
            std::optional<std::string> eff = o.engine ? o.engine : (o.theme || !o.anchors.empty() ? std::nullopt : t.engine);
            if (!eff || !engineTakesChordSnap(*eff)) continue;
            o.params[kChordSnapParam] = 1.0;
            out.push_back({t.name, o.section, *eff});
        }
    }
    return out;
}

}  // namespace mg::mgl
