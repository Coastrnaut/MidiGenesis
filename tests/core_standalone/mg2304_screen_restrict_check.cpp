// MG-2304 backlog.r8_031.ac03_bundle: the screen call the bundle makes (originalityScreenJson with ScreenOptions, the
// bundle's baseline on). options.tracks = {"Lead"} gives restricted_to {tracks ["Lead"], features []}; without a
// restriction the report has no restricted_to and equals the options-free overload's; restricting to every track gives
// the unrestricted report plus restricted_to only (PF-4). The references are never filtered (PF-3): Bass, which copies
// the reference line, is a hit when named alone.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"

using namespace mg;

namespace {
int g_failures = 0;
void check(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}

Track line(const std::string& name, TrackRole role, int channel, const std::vector<int>& pitches) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    Tick at = 0;
    for (int p : pitches) {
        Note n;
        n.start = at;
        n.duration = 240;
        n.pitch = p;
        n.velocity = 90;
        t.notes.push_back(n);
        at += 240;
    }
    return t;
}

const std::vector<int> kRef = {72, 74, 76, 79, 81, 79, 76, 74, 72, 76, 74, 72};  // the reference line
}  // namespace

MG_TEST_MAIN(mg2304_screen_restrict_check) {
    Composition ref;
    ref.tracks.push_back(line("Line", TrackRole::Lead, 0, kRef));
    Composition song;
    song.tracks.push_back(line("Lead", TrackRole::Lead, 0, {72, 72, 81, 81, 77, 77, 83, 83, 74, 74, 79, 79}));
    std::vector<int> low;
    for (int p : kRef) low.push_back(p - 24);
    song.tracks.push_back(line("Bass", TrackRole::Bass, 1, low));
    song.tracks.push_back(line("Drums", TrackRole::Drums, 9, {36, 38, 36, 38}));

    analysis::ScreenSource s;
    s.label = "line";
    s.provenance = "original";
    s.lines = analysis::screenLinesOf(ref);
    s.score = ref;
    const std::vector<analysis::ScreenSource> sources = {s};

    analysis::ScreenOptions bundle;
    bundle.baseline = true;  // as the bundle's originality_screen.json
    const auto plain = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, bundle);
    check(plain.ok() && !plain->contains("restricted_to"), "unrestricted: no restricted_to");
    const auto base = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false);
    analysis::ScreenOptions noBaseline;
    const auto plain2 = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, noBaseline);
    check(base.ok() && plain2.ok() && base->dump() == plain2->dump(), "default options equal the options-free overload");

    auto lead = bundle;
    lead.tracks = {"Lead"};
    const auto r = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, lead);
    check(r.ok(), "the Lead restriction is accepted");
    if (r.ok()) {
        const Json& to = r.value()["restricted_to"];
        check(to.isObject() && to["tracks"].size() == 1 && to["tracks"].asArray()[0].asString() == "Lead" && to["features"].size() == 0,
              "restricted_to {tracks [Lead], features []}");
        check(r.value()["outcome"].asString() == "clear", "Lead alone is clear");
    }

    auto every = bundle;
    every.tracks = {"Lead", "Bass", "Drums"};
    const auto all = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, every);
    check(all.ok() && plain.ok(), "every track named is accepted");
    if (all.ok() && plain.ok()) {
        Json stripped = all.value();
        stripped.mutObject().erase("restricted_to");
        check(stripped.dump() == plain->dump(), "naming every track gives the unrestricted report plus restricted_to only");
    }

    auto bass = bundle;
    bass.tracks = {"Bass"};
    const auto rb = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, bass);
    check(rb.ok() && rb.value()["outcome"].asString() == "hit", "Bass alone is a hit: the references stay whole");

    auto refused = [&](analysis::ScreenOptions o, const std::string& code) {
        const auto x = analysis::originalityScreenJson(song, sources, analysis::kScreenDefaultThreshold, false, o);
        check(!x.ok() && x.error().code == code, "refused with " + code);
    };
    auto o = bundle;
    o.tracks = {"Nope"};
    refused(o, "screen.unknown_track");
    o.tracks = {"Drums"};
    refused(o, "screen.no_pitched_track");
    o.tracks = {""};
    refused(o, "screen.tracks");
    o.tracks = {"Bass", "Bass"};
    refused(o, "screen.tracks");
    o.tracks = {};
    o.features = {analysis::SimRepr::Contour};
    refused(o, "screen.features_mode");
    o.mode = analysis::ScreenMode::AllVoice;
    o.features = {analysis::SimRepr::Contour, analysis::SimRepr::Contour};
    refused(o, "screen.features");

    if (g_failures) {
        std::fprintf(stderr, "mg2304_screen_restrict_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2304_screen_restrict_check: OK\n");
    return 0;
}
