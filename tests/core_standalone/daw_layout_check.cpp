// MG-3539 core.daw_layout: the two shipped DAW layouts are valid and name no product, a layout has one written form, a
// changed value changes nothing else, and every refusal names the lane and the field.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/daw_layout.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::exporter;

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

void addLane(LaneLayout& l) {
    Lane lane;
    lane.number = l.lanes.back().number + 1;
    lane.name = "Lane " + std::to_string(lane.number);
    l.lanes.push_back(lane);
}

int shippedLayouts() {
    CHECK(shippedLayoutNames().size() == 2);
    for (const auto& name : shippedLayoutNames()) {
        const auto l = shippedLayout(name);
        CHECK(l.ok());
        CHECK(checkLayout(l.value()).ok());
        CHECK(layoutWarnings(l.value()).empty());
        // Every drum group has a lane, and reading the written text gives the same layout and the same text.
        for (const auto& group : drumGroupNames()) {
            int lanes = 0;
            for (const auto& lane : l.value().lanes)
                for (const auto& d : lane.drums) lanes += d == group ? 1 : 0;
            CHECK(lanes == 1);
        }
        for (const auto& lane : l.value().lanes) CHECK(lane.noteMap.empty() && lane.keySwitches.empty());  // MG-3541
        const auto again = parseLayout(layoutText(l.value()));
        CHECK(again.ok());
        CHECK(again.value() == l.value());
        CHECK(layoutText(again.value()) == layoutText(l.value()));
        for (const char* product : {"Kontakt", "Battery", "Massive", "Komplete", "Guitar Rig", "Ableton", "Absynth", "Reaktor"})
            CHECK(!has(layoutText(l.value()), product));
    }
    const auto industrial = shippedLayout("industrial-26").value();
    CHECK(industrial.lanes.size() == 26);
    CHECK(industrial.find(9) && industrial.find(9)->name == "Picked bass");
    CHECK(industrial.find(26) && !industrial.find(27));
    CHECK(shippedLayout("general-14").value().lanes.size() == 14);
    const auto unknown = shippedLayout("industrial");
    CHECK(!unknown.ok() && unknown.error().code == "layout.unknown" && has(unknown.error().message, "industrial-26"));
    return 0;
}

int refusals() {
    struct Case {
        const char* code;
        const char* names;  // what the message must name
        std::function<void(LaneLayout&)> change;
    };
    const std::vector<Case> cases = {
        {"layout.name", "Bad Name", [](LaneLayout& l) { l.name = "Bad Name"; }},
        {"layout.title", "title", [](LaneLayout& l) { l.title.clear(); }},
        {"layout.lanes", "64", [](LaneLayout& l) { l.lanes.clear(); }},
        {"layout.lanes", "64", [](LaneLayout& l) { while (l.lanes.size() < 65) addLane(l); }},
        {"layout.number", "\"Kick\"", [](LaneLayout& l) { l.lanes[1].number = 1; }},
        {"layout.number", "99", [](LaneLayout& l) { l.lanes.back().number = 100; }},
        {"layout.name", "lane 1", [](LaneLayout& l) { l.lanes[1].name = l.lanes[0].name; }},
        {"layout.roles", "twice", [](LaneLayout& l) { l.lanes[4].roles = {TrackRole::Bass, TrackRole::Bass}; }},
        {"layout.drums", "bongo", [](LaneLayout& l) { l.lanes[0].drums = {"bongo"}; }},
        {"layout.drums", "lane 1", [](LaneLayout& l) { l.lanes[1].drums = {"kick"}; }},
        {"layout.words", "letter", [](LaneLayout& l) { l.lanes[0].words = {"--"}; }},
        {"layout.color", "#12345", [](LaneLayout& l) { l.lanes[0].color = "#12345"; }},
        {"layout.range", "lower", [](LaneLayout& l) { l.lanes[0].range = std::pair{60, 40}; }},
        {"layout.note_map", "36", [](LaneLayout& l) { l.lanes[0].noteMap = {{36, 24}, {36, 24, "mute"}, {36, 25}}; }},
        {"layout.key_switches", "Mute", [](LaneLayout& l) { l.lanes[0].keySwitches = {{24, "Mute", std::nullopt, ""}}; }},
        {"layout.key_switches", "mute", [](LaneLayout& l) { l.lanes[0].keySwitches = {{24, "A", std::nullopt, "mute"}, {25, "B", std::nullopt, "mute"}}; }},
    };
    for (const auto& c : cases) {
        auto l = shippedLayout("general-14").value();
        c.change(l);
        const auto st = checkLayout(l);
        if (st.ok() || st.error().code != c.code || !has(st.error().message, c.names)) {
            std::fprintf(stderr, "refusal %s (%s): %s\n", c.code, c.names, st.ok() ? "accepted" : st.error().message.c_str());
            return 1;
        }
    }
    auto full = shippedLayout("general-14").value();
    while (full.lanes.size() < 64) addLane(full);
    CHECK(checkLayout(full).ok());
    const std::string good = layoutText(shippedLayout("general-14").value());
    const auto changed = [&good](const std::string& from, const std::string& to) {
        std::string text = good;
        text.replace(text.find(from), from.size(), to);
        return parseLayout(text);
    };
    CHECK(changed("\"title\"", "\"tittle\"").error().code == "layout.field");
    CHECK(has(changed("\"color\"", "\"colour\"").error().message, "colour"));
    CHECK(changed("\"version\": 1", "\"version\": 2").error().code == "layout.field");
    CHECK(changed("\"drums\"", "\"drum\"").error().code == "layout.field");
    const std::string role = changed("\"bass\"", "\"horn\"").error().message;  // the first one is the bass lane's role
    CHECK(has(role, "roles: unknown role 'horn'") && has(role, "percussion, other)"));
    CHECK(parseLayout("{").error().code == "layout.json");
    CHECK(parseLayout("[]").error().code == "layout.field");
    return 0;
}

int valuesAndKeys() {
    // All fields survive writing and reading; a key switch inside the range is a warning, not a refusal.
    auto l = shippedLayout("industrial-26").value();
    Lane& guitar = l.lanes[11];
    guitar.range = std::pair{24, 76};
    guitar.noteMap = {{40, 28}, {40, 16, "mute"}};
    guitar.keySwitches = {{12, "Palm mute", std::nullopt, "mute"}, {30, "Short", Articulation::Staccato, ""}};
    CHECK(checkLayout(l).ok());
    CHECK(layoutWarnings(l).size() == 1 && has(layoutWarnings(l)[0], "Short"));
    CHECK(parseLayout(layoutText(l)).value() == l);

    CHECK(parseKey("C4") == 60 && parseKey("c1") == 24 && parseKey("F#2") == 42 && parseKey("Eb3") == 51 && parseKey("C-1") == 0);
    CHECK(parseKey("127") == 127 && !parseKey("128") && !parseKey("H2") && !parseKey("") && !parseKey("C") && !parseKey("G#9"));
    CHECK((parseKeyRange("C1-E5") == std::pair{24, 76}) && (parseKeyRange("C-1-G4") == std::pair{0, 67}) && (parseKeyRange("28-76") == std::pair{28, 76}));
    CHECK(!parseKeyRange("C1") && !parseKeyRange("C1-"));

    CHECK(drumGroup(36) == "kick" && drumGroup(38) == "snare" && drumGroup(42) == "hats" && drumGroup(49) == "cymbals" && drumGroup(45) == "toms" && drumGroup(56) == "percussion");
    CHECK(phraseFits("lead guitar", "LEAD 2 GUITAR") && !phraseFits("bass", "Bassoon") && phraseFits("bell", "BELLS") && phraseFits("toms", "Tom 2") && !phraseFits("bas", "bass") && phraseFits("gtr l", "gtr_l-mute"));
    CHECK(laneTrackName(9, "Picked bass") == "09 Picked bass" && laneTrackName(26, "Choir") == "26 Choir");
    return 0;
}
}  // namespace

MG_TEST_MAIN(daw_layout_check) {
    if (shippedLayouts() || refusals() || valuesAndKeys()) return 1;
    std::printf("daw_layout_check: OK\n");
    return 0;
}
