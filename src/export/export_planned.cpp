// MG-3591 planned MIDI export. See include/midigenesis/export/export_planned.h.
#include "midigenesis/export/export_planned.h"

#include <algorithm>
#include <utility>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/project.h"

namespace mg::exporter {

namespace {
constexpr int kPlanPortLimit = 32;  // channel_plan.cpp's search limit; asking for more changes nothing

bool endsWithNoCase(const std::string& s, const std::string& tail) {
    if (s.size() < tail.size()) return false;
    for (std::size_t i = 0; i < tail.size(); ++i) {
        char c = s[s.size() - tail.size() + i];
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c != tail[i]) return false;
    }
    return true;
}
}  // namespace

bool hasSourceRoutes(const Composition& song) {
    return std::any_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) {
        return t.sourcePort >= 0 && t.sourceChannel >= 0 && t.channel == t.sourceChannel;  // a changed channel is not replayed
    });
}

std::string portFileName(const std::string& name, int port) {
    std::string stem = name;
    std::string ext = ".mid";
    if (endsWithNoCase(name, ".midi")) {
        stem = name.substr(0, name.size() - 5);
        ext = name.substr(name.size() - 5);
    } else if (endsWithNoCase(name, ".mid")) {
        stem = name.substr(0, name.size() - 4);
        ext = name.substr(name.size() - 4);
    }
    return stem + "-port" + std::to_string(port + 1) + ext;
}

Result<PlannedExport> exportMidiPlanned(const Composition& given, const std::string& name, const PlannedExportOptions& options) {
    if (options.ports < 1) return Result<PlannedExport>::fail("export.channels.invalid", "an export needs at least one port");
    // Lead review M2: a lane whose channel the person changed after import no longer follows its source, so its old route
    // is not replayed and the plan places it like any other lane (on its new channel when that is free). planChannels
    // (MG-3582) replays whatever route a track holds; the stale routes are dropped here, on a copy, for every front end.
    const bool stale = std::any_of(given.tracks.begin(), given.tracks.end(),
                                   [](const Track& t) { return t.sourcePort >= 0 && t.sourceChannel >= 0 && t.channel != t.sourceChannel; });
    Composition fresh;
    if (stale) {
        fresh = given;
        for (Track& t : fresh.tracks)
            if (t.channel != t.sourceChannel) t.sourcePort = t.sourceChannel = -1;
    }
    const Composition& song = stale ? fresh : given;
    PlannedExport out;
    out.portsAllowed = options.ports;
    out.sourceRoutesKept = options.keepSourceRoutes.value_or(hasSourceRoutes(song));
    ChannelPlanOptions po;
    po.maxPorts = std::max(options.ports, kPlanPortLimit);  // plan in full first, so the refusal can name every lane left over
    po.replaySourceRoutes = out.sourceRoutesKept;
    auto plan = planChannels(song, po);
    if (!plan.ok()) return plan.error();
    out.plan = std::move(plan).take();
    // A replayed source route is placed exactly as the source file had it, also when the source put two lanes that
    // differ on one channel (the delivered industrial charts do): replay is for parity, so it reproduces the source.
    // Such shares are listed in plan.shares like any other; lanes without a route never join a lane they would change.
    if (out.plan.ports > options.ports) {
        std::string lanes;
        int count = 0;
        for (const auto& r : out.plan.routes) {
            if (r.port < options.ports) continue;
            lanes += (count++ ? ", " : "") + laneLabel(song, r.index);
        }
        return Result<PlannedExport>::fail(
            "export.channels.needs_ports",
            "the lanes need " + std::to_string(out.plan.ports) + " ports (or files) to keep their sound apart; " +
                std::to_string(options.ports) + (options.ports == 1 ? " is" : " are") + " allowed; lanes that did not fit: " + lanes +
                "; nothing was written");
    }
    auto songs = portSongs(song, out.plan);
    for (std::size_t p = 0; p < songs.size(); ++p) {
        PlannedFile f;
        f.port = static_cast<int>(p);
        f.name = out.plan.ports > 1 ? portFileName(name, f.port) : name;
        f.song = std::move(songs[p]);
        f.bytes = midi::writeSmf(midi::compositionToSmf(f.song, midi::SmfExportVersion::V3, &f.midiReport));
        f.sha256 = sha256Hex(f.bytes);
        out.files.push_back(std::move(f));
    }
    return out;
}

Json plannedExportReportJson(const PlannedExport& e) {
    Json j = Json::object();
    j["schema"] = Json("mg.planned_export");
    j["version"] = Json(1);
    j["ports_allowed"] = Json(e.portsAllowed);
    j["ports_used"] = Json(e.plan.ports);
    j["source_routes_kept"] = Json(e.sourceRoutesKept);
    Json files = Json::array();
    for (const auto& f : e.files) files.push(Json(f.name));
    j["files"] = std::move(files);
    Json routes = Json::array();
    for (const auto& r : e.plan.routes) {
        Json x = Json::object();
        x["lane"] = Json(static_cast<std::int64_t>(r.lane));
        x["index"] = Json(static_cast<std::int64_t>(r.index));
        x["port"] = Json(r.port + 1);
        x["channel"] = Json(r.channel + 1);
        x["shared"] = Json(r.shared);
        x["replayed"] = Json(r.replayed);
        routes.push(std::move(x));
    }
    j["routes"] = std::move(routes);
    Json shares = Json::array();
    for (const auto& s : e.plan.shares) shares.push(Json(s));
    j["shares"] = std::move(shares);
    return j;
}

std::vector<std::string> plannedExportReportLines(const PlannedExport& e) {
    std::vector<std::string> v;
    v.push_back("channel_plan: ports_used=" + std::to_string(e.plan.ports) + " ports_allowed=" + std::to_string(e.portsAllowed) +
                " source_routes=" + (e.sourceRoutesKept ? "on" : "off"));
    for (const auto& r : e.plan.routes)
        v.push_back("lane_route: id " + std::to_string(r.lane) + " track " + std::to_string(r.index + 1) + " port " +
                    std::to_string(r.port + 1) + " channel " + std::to_string(r.channel + 1) + (r.shared ? " shared" : "") +
                    (r.replayed ? " replayed" : ""));
    for (const auto& s : e.plan.shares) v.push_back("channel_share: " + s);
    for (const auto& f : e.files) v.push_back("port_file: " + std::to_string(f.port + 1) + " " + f.name);
    return v;
}

}  // namespace mg::exporter
