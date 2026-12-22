// Qt-free check of the MG-2205 routing dictionary (export/routing.h; contract
// specs/2205-mg-2205-rs-002-residual-no-role-to-instrument-routing-dictionary-in/contracts/routing-cli.md). Links only mg_core.
//   FR-001  a composed song gives one entry per role, in first-track order, with that track's channel and program
//           (1-based) and its General MIDI name ("Drum kit" for drums); the file reads back to the same dictionary.
//   FR-002  an edited entry reaches every track of its role and no other track; the change list names exactly those.
//   FR-004  each invalid file is refused with export.routing.invalid; a missing role with export.routing.missing_role;
//           a dictionary putting two incompatible roles on one channel makes the plan move a lane (routingMoves).
//   FR-006  the song passed in is not changed.
// Helpers for the CLI test: --write-song <project>, --dump-midi <file> (prints "track <name> channel <c> program <p>").
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/channel_plan.h"
#include "midigenesis/export/routing.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::exporter;

namespace {

Composition song() {
    gen::ComposeRequest r;
    r.preset = "synthwave";
    r.form = "intro:4,verse:8";
    r.seed = 7;
    return gen::composeSong(r).value();
}

bool refused(const std::string& text, const std::string& code) {
    auto d = routingFromText(text);
    return !d && d.error().code == code;
}

int checks() {
    const Composition s = song();
    const std::string before = toJson(s).dump();
    // FR-001
    const RoutingDictionary d = routingFromSong(s);
    std::set<TrackRole> roles;
    for (const auto& t : s.tracks) roles.insert(t.role);
    CHECK(d.routes.size() == roles.size() && d.routes.size() >= 3);
    for (const auto& e : d.routes) {
        const Track* first = nullptr;
        for (const auto& t : s.tracks) if (t.role == e.role) { first = &t; break; }
        CHECK(first && e.channel == first->channel + 1 && e.program == first->program + 1);
        CHECK(!e.instrument.empty());
        if (e.role == TrackRole::Drums) CHECK(e.instrument == "Drum kit");
    }
    const std::string text = routingToJson(d).dump(1);
    auto back = routingFromText(text);
    CHECK(back && routingToJson(back.value()).dump() == routingToJson(d).dump());
    // unchanged dictionary: nothing changes
    auto same = applyRouting(s, d);
    CHECK(same && same.value().changes.empty() && toJson(same.value().song).dump() == before);
    // FR-002: edit one role (the first melodic one)
    RoutingDictionary edited = d;
    RoutingEntry* target = nullptr;
    for (auto& e : edited.routes) if (e.role != TrackRole::Drums && e.role != TrackRole::Percussion) { target = &e; break; }
    CHECK(target);
    target->channel = 16;
    target->program = 128;
    target->instrument = "My Synth";
    auto routed = applyRouting(s, edited);
    CHECK(routed);
    std::size_t ofRole = 0;
    for (std::size_t i = 0; i < s.tracks.size(); ++i) {
        const Track& a = s.tracks[i];
        const Track& b = routed.value().song.tracks[i];
        if (a.role == target->role) {
            ++ofRole;
            CHECK(b.channel == 15 && b.program == 127);
        } else {
            CHECK(b.channel == a.channel && b.program == a.program);
        }
        CHECK(b.notes == a.notes && b.name == a.name);
    }
    CHECK(routed.value().changes.size() == ofRole);
    for (const auto& c : routed.value().changes) CHECK(c.role == target->role && c.toChannel == 16 && c.toProgram == 128);
    // FR-006
    CHECK(toJson(s).dump() == before);
    // FR-004 invalid files
    CHECK(refused("[", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"other","version":1,"routes":[]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":2,"routes":[]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[],"x":1})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":17,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":0,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":1,"program":129}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":1.5,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"kazoo","instrument":"B","channel":1,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"","channel":1,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"a\tb","channel":1,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":1,"program":1,"x":0}]})", "export.routing.invalid"));
    CHECK(refused(R"({"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"B","channel":1,"program":1},{"role":"bass","instrument":"C","channel":2,"program":1}]})", "export.routing.invalid"));
    CHECK(refused(std::string(kRoutingMaxBytes + 1, ' '), "export.routing.invalid"));
    // extra role is kept and ignored; a missing role is refused
    RoutingDictionary extra = d;
    bool hasBrass = false;
    for (const auto& e : extra.routes) hasBrass = hasBrass || e.role == TrackRole::Brass;
    if (!hasBrass) extra.routes.push_back({TrackRole::Brass, "Horns", 12, 62});
    CHECK(applyRouting(s, extra));
    RoutingDictionary missing = d;
    missing.routes.erase(missing.routes.begin());
    auto m = applyRouting(s, missing);
    CHECK(!m && m.error().code == "export.routing.missing_role");
    // two incompatible roles on one channel: the plan moves one, routingMoves names it
    RoutingDictionary clash = d;
    int melodic = 0;
    for (auto& e : clash.routes)
        if (e.role != TrackRole::Drums && e.role != TrackRole::Percussion && melodic < 2) { e.channel = 3; e.program = 1 + 40 * melodic++; }
    CHECK(melodic == 2);
    auto cs = applyRouting(s, clash);
    CHECK(cs);
    auto plan = planChannels(cs.value().song, {});
    CHECK(plan);
    CHECK(!routingMoves(cs.value().song, plan.value()).empty());
    auto okPlan = planChannels(same.value().song, {});
    CHECK(okPlan && routingMoves(same.value().song, okPlan.value()).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(routing_dictionary_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--write-song") return saveProject(argv[2], song()).ok() ? 0 : 1;
    if (argc == 3 && std::string(argv[1]) == "--dump-midi") {
        auto bytes = midi::readFileBytes(argv[2]);
        if (!bytes) return 1;
        auto smf = midi::readSmf(bytes.value());
        if (!smf) return 1;
        midi::ImportReport rep;
        auto c = midi::smfToComposition(smf.value(), rep);
        if (!c) return 1;
        for (const auto& t : c.value().tracks)
            std::printf("track %s channel %d program %d\n", t.name.c_str(), t.channel + 1, t.program + 1);
        return 0;
    }
    if (checks() != 0) return 1;
    std::printf("routing_dictionary_check: OK\n");
    return 0;
}
