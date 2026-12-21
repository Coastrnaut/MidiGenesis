// MG-2205 role-to-instrument routing dictionary (see include/midigenesis/export/routing.h).
#include "midigenesis/export/routing.h"

#include <algorithm>
#include <set>

#include "midigenesis/export/production_midi.h"

namespace mg::exporter {

namespace {

Status invalid(const std::string& why) { return Status::fail("export.routing.invalid", "routing file refused: " + why); }

bool drumRole(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

}  // namespace

RoutingDictionary routingFromSong(const Composition& song) {
    RoutingDictionary d;
    std::set<TrackRole> seen;
    for (const auto& t : song.tracks) {
        if (!seen.insert(t.role).second) continue;
        RoutingEntry e;
        e.role = t.role;
        e.channel = std::clamp(t.channel, 0, 15) + 1;
        e.program = std::clamp(t.program, 0, 127) + 1;
        e.instrument = drumRole(t.role) ? std::string("Drum kit") : gmProgramName(std::clamp(t.program, 0, 127));
        d.routes.push_back(std::move(e));
    }
    return d;
}

Json routingToJson(const RoutingDictionary& d) {
    Json routes = Json::array();
    for (const auto& e : d.routes) {
        Json r = Json::object();
        r["role"] = roleName(e.role);
        r["instrument"] = e.instrument;
        r["channel"] = e.channel;
        r["program"] = e.program;
        routes.push(std::move(r));
    }
    Json j = Json::object();
    j["schema"] = kRoutingSchema;
    j["version"] = 1;
    j["routes"] = std::move(routes);
    return j;
}

Result<RoutingDictionary> routingFromText(std::string_view text) {
    if (text.size() > kRoutingMaxBytes) return invalid("the file is larger than 256 KiB");
    auto parsed = Json::parseStrict(text);
    if (!parsed) return invalid("not JSON (" + parsed.error().message + ")");
    const Json& j = parsed.value();
    if (!j.isObject()) return invalid("not a JSON object");
    for (const auto& [k, v] : j.asObject())
        if (k != "schema" && k != "version" && k != "routes") return invalid("unknown key '" + k + "'");
    if (j["schema"].asString() != kRoutingSchema) return invalid("schema must be \"mg.routing\"");
    if (!j["version"].isInt() || j["version"].asInt() != 1) return invalid("version must be 1");
    if (!j["routes"].isArray()) return invalid("routes must be a list");
    RoutingDictionary d;
    std::set<TrackRole> seen;
    std::size_t n = 0;
    for (const auto& r : j["routes"].asArray()) {
        const std::string at = "route " + std::to_string(++n);
        if (!r.isObject()) return invalid(at + " is not an object");
        for (const auto& [k, v] : r.asObject())
            if (k != "role" && k != "instrument" && k != "channel" && k != "program") return invalid(at + ": unknown key '" + k + "'");
        auto role = roleFromName(r["role"].asString());
        if (!r["role"].isString() || !role) return invalid(at + ": unknown role '" + r["role"].asString() + "'");
        if (!seen.insert(role.value()).second) return invalid(at + ": role '" + r["role"].asString() + "' is listed twice");
        RoutingEntry e;
        e.role = role.value();
        e.instrument = r["instrument"].asString();
        if (!r["instrument"].isString() || e.instrument.empty() || e.instrument.size() > 80 ||
            std::any_of(e.instrument.begin(), e.instrument.end(), [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7f; }))
            return invalid(at + ": instrument must be 1..80 characters without control characters");
        if (!r["channel"].isInt() || r["channel"].asInt() < 1 || r["channel"].asInt() > 16) return invalid(at + ": channel must be an integer 1..16");
        if (!r["program"].isInt() || r["program"].asInt() < 1 || r["program"].asInt() > 128) return invalid(at + ": program must be an integer 1..128");
        e.channel = static_cast<int>(r["channel"].asInt());
        e.program = static_cast<int>(r["program"].asInt());
        d.routes.push_back(std::move(e));
    }
    return d;
}

Result<RoutedSong> applyRouting(const Composition& song, const RoutingDictionary& d) {
    RoutedSong out;
    out.song = song;
    for (std::size_t i = 0; i < out.song.tracks.size(); ++i) {
        Track& t = out.song.tracks[i];
        auto it = std::find_if(d.routes.begin(), d.routes.end(), [&](const RoutingEntry& e) { return e.role == t.role; });
        if (it == d.routes.end())
            return Result<RoutedSong>::fail("export.routing.missing_role", "the routing file has no entry for role '" + roleName(t.role) +
                                                                               "' (track " + std::to_string(i + 1) + " '" + t.name + "')");
        const int ch = it->channel - 1, pg = it->program - 1;
        if (t.channel != ch || t.program != pg) out.changes.push_back({i, t.role, t.channel + 1, it->channel, t.program + 1, it->program});
        t.channel = ch;
        t.program = pg;
    }
    return out;
}

std::vector<std::string> routingMoves(const Composition& routed, const ChannelPlan& plan) {
    std::vector<std::string> out;
    for (const auto& r : plan.routes) {
        if (r.index >= routed.tracks.size()) continue;
        const Track& t = routed.tracks[r.index];
        if (r.channel != t.channel)
            out.push_back("'" + t.name + "' (track " + std::to_string(r.index + 1) + ") planned on channel " + std::to_string(r.channel + 1) +
                          ", routing says " + std::to_string(t.channel + 1));
    }
    return out;
}

}  // namespace mg::exporter
