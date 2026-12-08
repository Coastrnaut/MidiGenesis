// Qt-free layered piano roll drum-lane check (MG-426): links only mg_core; runs in every preset.
// Acceptance: correct channel mapping; no pitched keyboard confusion.
// - GM1 percussion names for all 128 notes against the committed oracle table (argv[1]) and, through --dump, against
//   the independent oracle tests/scripts/pianoroll_drums_oracle.cpp (MG-968, was Python);
// - classification and presentation over >= 1,000 random tracks (channels -3..20, random roles): drum lanes if and only
//   if the channel is 9; notices for drums-role tracks off the percussion channel and for invalid channels; audition
//   channel; mode and notice texts; pitch view only on percussion tracks; scene carries channel and role;
// - drum-lane layout rows equal the piano keyboard rows (pitch, y, h) at row heights 1..40 x 200 random scrolls; no
//   drum-lane label is a pitch name; labels only from kDrumLabelMinRow; every row has a description.
#include "mg_test_main.h"
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/drums.h"
#include "midigenesis/pianoroll/keyboard.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::roll;

static_assert(kGmPercussionCount == 47);
static_assert(kPercussionChannel == 9);
static_assert(kDrumLabelMinRow >= kKeyLabelMinRow);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

int dump() {
    for (int n = 0; n <= 127; ++n)
        std::printf("%d\t%s\t%s\t%d\n", n, std::string(gmPercussionName(n)).c_str(), laneLabel(n).c_str(),
                    isPercussionChannel(n % 20 - 2) ? 1 : 0);
    return 0;
}

int names(const char* oraclePath) {
    std::ifstream in(oraclePath);
    CHECK(in.good());
    std::string line;
    int rows = 0, named = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        const auto tab = line.find('\t');
        CHECK(tab != std::string::npos);
        const int note = std::stoi(line.substr(0, tab));
        const std::string want = line.substr(tab + 1);
        CHECK(note == rows);
        CHECK(std::string(gmPercussionName(note)) == want);
        CHECK(laneLabel(note) == (want.empty() ? "Note " + std::to_string(note) : want));
        CHECK(laneDescription(note) == "Drum lane " + laneLabel(note) + " (" + std::to_string(note) + ")");
        named += want.empty() ? 0 : 1;
        ++rows;
    }
    CHECK(rows == 128);
    CHECK(named == kGmPercussionCount);
    // Anchors from the spec.
    CHECK(gmPercussionName(36) == "Bass Drum 1");
    CHECK(gmPercussionName(38) == "Acoustic Snare");
    CHECK(gmPercussionName(42) == "Closed Hi Hat");
    CHECK(laneLabel(20) == "Note 20");
    CHECK(laneDescription(36) == "Drum lane Bass Drum 1 (36)");
    // Out of range.
    for (int n : {-100, -1, 128, 1000}) {
        CHECK(gmPercussionName(n).empty());
        CHECK(laneLabel(n).empty());
        CHECK(laneDescription(n).empty());
    }
    // No drum label ever looks like a pitch name (letter A-G followed by optional # and an octave number).
    for (int n = 0; n <= 127; ++n) {
        for (MiddleC mc : {MiddleC::C3, MiddleC::C4, MiddleC::C5}) CHECK(laneLabel(n) != keyLabel(n, mc));
    }
    return 0;
}

int presentation() {
    // Fixed cases from the spec.
    LanePresentation d = lanePresentation(7, 9, TrackRole::Drums, false);
    CHECK(d.trackId == 7 && d.kind == LaneMode::DrumLanes && d.notice == ChannelNotice::None && d.auditionChannel == 9);
    CHECK(d.drumNames());
    CHECK(d.modeText == "Drum lanes (percussion channel 10)" && d.noticeText.empty());
    LanePresentation pv = lanePresentation(7, 9, TrackRole::Pad, true);
    CHECK(pv.kind == LaneMode::PercussionPitchView && !pv.drumNames() && pv.auditionChannel == 9);
    CHECK(pv.modeText == "Pitch view (percussion channel 10)");
    LanePresentation off = lanePresentation(3, 1, TrackRole::Drums, false);
    CHECK(off.kind == LaneMode::PianoKeys && off.notice == ChannelNotice::DrumRoleOffChannel && off.auditionChannel == 1);
    CHECK(off.modeText.empty());
    CHECK(off.noticeText == "Track uses channel 2, not the percussion channel 10: rows show pitches");
    LanePresentation inv = lanePresentation(3, 16, TrackRole::Lead, false);
    CHECK(inv.kind == LaneMode::PianoKeys && inv.notice == ChannelNotice::InvalidChannel && inv.auditionChannel == 0);
    CHECK(inv.noticeText == "Track has an invalid channel (16): rows show pitches");
    LanePresentation pitched = lanePresentation(4, 0, TrackRole::Piano, true);  // pitch view flag has no effect
    CHECK(pitched.kind == LaneMode::PianoKeys && pitched.notice == ChannelNotice::None && pitched.modeText.empty());

    // Randomized classification (SC-002).
    Lcg rng{0x426426u};
    int drums = 0, notices = 0;
    for (int i = 0; i < 2000; ++i) {
        const int ch = int(rng.range(-3, 20));
        const auto role = TrackRole(rng.range(0, int(TrackRole::Other)));
        const bool pitchView = rng.range(0, 1) == 1;
        const LanePresentation p = lanePresentation(StableId(i + 1), ch, role, pitchView);
        const bool perc = ch == 9;
        CHECK(isPercussionChannel(ch) == perc);
        CHECK(isValidChannel(ch) == (ch >= 0 && ch <= 15));
        CHECK((p.kind != LaneMode::PianoKeys) == perc);
        CHECK(p.drumNames() == (perc && !pitchView));
        if (perc) CHECK(p.auditionChannel == 9 && p.notice == ChannelNotice::None);
        else if (ch >= 0 && ch <= 15) CHECK(p.auditionChannel == ch);
        else CHECK(p.auditionChannel == 0 && p.notice == ChannelNotice::InvalidChannel);
        const bool drumRole = role == TrackRole::Drums || role == TrackRole::Percussion;
        if (ch >= 0 && ch <= 15 && !perc) CHECK((p.notice == ChannelNotice::DrumRoleOffChannel) == drumRole);
        CHECK(p.noticeText.empty() == (p.notice == ChannelNotice::None));
        drums += perc ? 1 : 0;
        notices += p.notice != ChannelNotice::None ? 1 : 0;
    }
    CHECK(drums > 50 && notices > 100);

    // Scene carries channel and role; scene overload.
    Composition song;
    Track a; a.id = 10; a.channel = 9; a.role = TrackRole::Other; a.name = "Pad";
    Track b; b.id = 11; b.channel = 1; b.role = TrackRole::Drums; b.name = "Drums";
    Track c; c.id = 12; c.channel = 0; c.role = TrackRole::Piano;
    song.tracks = {a, b, c};
    auto scene = Scene::build(song);
    CHECK(scene.ok());
    CHECK(scene.value().track(10)->channel == 9 && scene.value().track(11)->role == TrackRole::Drums);
    CHECK(lanePresentation(scene.value(), 10, false).kind == LaneMode::DrumLanes);
    CHECK(lanePresentation(scene.value(), 11, false).notice == ChannelNotice::DrumRoleOffChannel);
    CHECK(lanePresentation(scene.value(), 12, false).kind == LaneMode::PianoKeys);
    const LanePresentation none = lanePresentation(scene.value(), 99, false);
    CHECK(none.kind == LaneMode::PianoKeys && none.notice == ChannelNotice::None && none.trackId == 99);
    CHECK(lanePresentation(scene.value(), 0, true).kind == LaneMode::PianoKeys);
    return 0;
}

int layout() {
    Lcg rng{0x4260u};
    int compared = 0;
    for (int rh = 1; rh <= 40; ++rh) {
        for (int k = 0; k < 200; ++k) {
            Viewport vp;
            vp.rowHeight = rh;
            vp.height = int(rng.range(1, 900));
            vp.scrollY = rng.range(-300, std::int64_t(128) * rh + 300);
            const DrumLaneLayout dl = drumLaneLayout(vp);
            const KeyboardLayout kl = keyboardLayout(vp);
            CHECK(dl.rows.size() == kl.keys.size());
            CHECK(dl.labelsShown == (rh >= kDrumLabelMinRow));
            for (std::size_t i = 0; i < dl.rows.size(); ++i) {
                const LaneRow& r = dl.rows[i];
                CHECK(r.pitch == kl.keys[i].pitch && r.y == kl.keys[i].y && r.h == kl.keys[i].h);
                CHECK(r.named == !gmPercussionName(r.pitch).empty());
                CHECK(r.labelled == dl.labelsShown);
                CHECK(r.label == (r.labelled ? laneLabel(r.pitch) : std::string()));
                CHECK(r.description == laneDescription(r.pitch));
                ++compared;
            }
        }
    }
    CHECK(compared > 100000);
    // Degenerate viewport.
    Viewport z;
    z.height = 0;
    CHECK(drumLaneLayout(z).rows.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(pianoroll_drums_check, int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--dump") == 0) return dump();
    if (argc < 2) {
        std::fprintf(stderr, "usage: pianoroll_drums_check <gm_percussion_oracle.txt> | --dump\n");
        return 2;
    }
    if (names(argv[1]) != 0) return 1;
    if (presentation() != 0) return 1;
    if (layout() != 0) return 1;
    std::printf("pianoroll_drums_check: OK\n");
    return 0;
}
