// MG-3000: role accents with coverage, local keys with coverage, the metre map. One case for each CTest entry; the
// songs are made up for this test.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/section_cadence.h"
#include "midigenesis/analysis/song_context.h"

using namespace mg;

#define SC_CHECK(x) do { if (!(x)) { std::printf("song_context_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

Note noteAt(Tick start, int pitch, int velocity = 80, Tick length = kBeat / 2) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

Track trackOf(const std::string& name, TrackRole role) {
    Track t;
    t.name = name;
    t.role = role;
    return t;
}

// 32 bars: a bass on every beat, every fourth note 30 louder; a lead in bars 25-32 only.
Composition accentSong() {
    Composition c;
    c.sections.push_back({"A", "verse", 0, 32});
    auto bass = trackOf("BASS", TrackRole::Bass);
    for (int i = 0; i < 128; ++i) bass.notes.push_back(noteAt(i * kBeat, 36 + (i % 3), i % 4 == 0 ? 110 : 80));
    auto lead = trackOf("LEAD", TrackRole::Lead);
    for (int b = 24; b < 32; ++b) lead.notes.push_back(noteAt(b * kBar, 72));
    auto pad = trackOf("PAD", TrackRole::Pad);
    for (int b = 0; b < 32; ++b) pad.notes.push_back(noteAt(b * kBar, 60, 90, kBar));
    c.tracks = {bass, lead, pad};
    return c;
}

const analysis::RoleAccents* roleOf(const analysis::SongContext& r, const std::string& role) {
    for (const auto& x : r.roles)
        if (x.role == role) return &x;
    return nullptr;
}

bool near(double a, double b) { return std::fabs(a - b) < 0.001; }

int accents() {
    const auto r = analysis::songContext(accentSong());
    SC_CHECK(r.bars == 32);
    const auto* bass = roleOf(r, "bass");
    SC_CHECK(bass && bass->notes == 128 && bass->accented == 32 && near(bass->accentedShare, 0.25) && bass->barsCovered == 32 && near(bass->coverage, 1));
    const auto* lead = roleOf(r, "lead");
    SC_CHECK(lead && lead->barsCovered == 8 && near(lead->coverage, 0.25));
    const auto* pad = roleOf(r, "pad");
    SC_CHECK(pad && pad->accented == 0 && near(pad->accentedShare, 0));
    SC_CHECK(r.roles.size() == 3 && r.roles[0].role == "bass" && r.roles[0].tracks.at(0) == "BASS");
    // A held note does not cover the next bar; an even count takes the mean of the two middle values.
    Composition held;
    auto t = trackOf("KEYS", TrackRole::Piano);
    t.notes = {noteAt(0, 60, 60, 2 * kBar), noteAt(kBeat, 62, 70), noteAt(2 * kBeat, 64, 75), noteAt(3 * kBeat, 65, 76)};
    held.tracks = {t};
    const auto h = analysis::songContext(held);
    SC_CHECK(h.bars == 2 && h.roles[0].barsCovered == 1 && h.roles[0].accented == 0);  // median 72.5: 76 < 82.5
    // Roles follow their first track, not the role list; two guitars read as one role with both names, each against its
    // own median (60 and 100: only the louder note of each counts); drums are counted for accents.
    Composition band;
    auto lead1 = trackOf("LEAD", TrackRole::Lead), gtr1 = trackOf("GTR L", TrackRole::Guitar), gtr2 = trackOf("GTR R", TrackRole::Guitar), kit = trackOf("KIT", TrackRole::Drums);
    for (int b = 0; b < 3; ++b) {
        lead1.notes.push_back(noteAt(b * kBar, 72));
        gtr1.notes.push_back(noteAt(b * kBar, 52, b == 0 ? 70 : 60));
        gtr2.notes.push_back(noteAt((b + 3) * kBar, 55, b == 0 ? 110 : 100));
        kit.notes.push_back(noteAt(b * kBar, 36, b == 0 ? 120 : 90));
    }
    band.tracks = {lead1, gtr1, kit, gtr2};
    const auto bd = analysis::songContext(band);
    SC_CHECK(bd.roles.size() == 3 && bd.roles[0].role == "lead" && bd.roles[1].role == "guitar" && bd.roles[2].role == "drums");
    SC_CHECK(bd.roles[1].tracks == std::vector<std::string>({"GTR L", "GTR R"}) && bd.roles[1].notes == 6 && bd.roles[1].accented == 2 && bd.roles[1].barsCovered == 6);
    SC_CHECK(bd.roles[2].accented == 1 && bd.roles[2].notes == 3);
    // The JSON rounds shares to 4 decimals (1 of 3); the report itself keeps them exact.
    const auto bj = analysis::songContextToJson(bd);
    SC_CHECK(bj["roles"].asArray()[2]["accentedShare"].asDouble() == 0.3333 && bd.roles[2].accentedShare > 0.33333);
    auto seven = band;  // the kit plays 3 of 7 bars
    seven.sections = {{"A", "verse", 0, 7}};
    SC_CHECK(analysis::songContextToJson(analysis::songContext(seven))["roles"].asArray()[2]["coverage"].asDouble() == 0.4286);
    // No notes and no sections: no roles, no keys, 0 bars, shares 0.
    const auto none = analysis::songContext(Composition{});
    SC_CHECK(none.bars == 0 && none.roles.empty() && none.keys.empty() && none.keyCoverage == 0 && none.metreCoverage == 0);
    return 0;
}

// Eight bars of a major scale with its tonic triad, from the given tonic.
void scaleBars(Track& t, int firstBar, int tonic) {
    static const int kSteps[] = {0, 2, 4, 5, 7, 9, 11, 12};
    for (int b = firstBar; b < firstBar + 8; ++b) {
        for (int i = 0; i < 8; ++i) t.notes.push_back(noteAt(b * kBar + i * kBeat / 2, 60 + tonic + kSteps[i]));
        t.notes.push_back(noteAt(b * kBar, 48 + tonic, 80, kBar));
        t.notes.push_back(noteAt(b * kBar, 52 + tonic, 80, kBar));
        t.notes.push_back(noteAt(b * kBar, 55 + tonic, 80, kBar));
    }
}

Composition keySong(bool secondSilent) {
    Composition c;
    c.sections.push_back({"A", "verse", 0, 8});
    c.sections.push_back({"B", "chorus", 8, 8});
    auto keys = trackOf("KEYS", TrackRole::Piano);
    scaleBars(keys, 0, 0);
    if (!secondSilent) scaleBars(keys, 8, 4);
    c.tracks = {keys};
    return c;
}

int keys() {
    const auto two = analysis::songContext(keySong(false));
    SC_CHECK(two.keys.size() == 2 && two.keys[0].key == std::optional<std::string>("C major") && two.keys[1].key == std::optional<std::string>("E major"));
    SC_CHECK(near(two.keyCoverage, 1));
    const auto half = analysis::songContext(keySong(true));
    SC_CHECK(half.bars == 16 && half.keys.size() == 2 && !half.keys[1].key && half.keys[1].reason == "no notes" && near(half.keyCoverage, 0.5));
    // A gap between sections is listed as unknown, "no section".
    auto gap = keySong(false);
    gap.sections[1].startBar = 10;
    gap.sections[1].bars = 6;
    const auto g = analysis::songContext(gap);
    SC_CHECK(g.keys.size() == 3 && g.keys[2].firstBar == 8 && g.keys[2].bars == 2 && g.keys[2].reason == "no section");
    // The section key is the one the section cadence report reads for the same song.
    const auto cadence = analysis::sectionCadencesLocalKey(keySong(false));
    SC_CHECK(cadence.sections.size() == 2 && two.keys[0].key == analysis::sectionCadenceKeyName(cadence.sections[0].key) && two.keys[1].key == analysis::sectionCadenceKeyName(cadence.sections[1].key));
    // Drums alone in a stretch say nothing about its key.
    auto drumsOnly = keySong(true);
    auto kit = trackOf("KIT", TrackRole::Drums);
    kit.channel = kPercussionChannel;
    for (int b = 8; b < 16; ++b) kit.notes.push_back(noteAt(b * kBar, 36));
    drumsOnly.tracks.push_back(kit);
    const auto d = analysis::songContext(drumsOnly);
    SC_CHECK(d.keys.size() == 2 && !d.keys[1].key && d.keys[1].reason == "no notes" && near(d.keyCoverage, 0.5));
    // Overlapping sections: a bar counts once, in the first section that holds it. B (bars 9-16) is silent and comes
    // first, so its bars stay unknown although the whole-song section after it has a key.
    auto overlap = keySong(true);
    overlap.sections = {{"B", "chorus", 8, 8}, {"ALL", "verse", 0, 16}};
    const auto o = analysis::songContext(overlap);
    SC_CHECK(o.keys.size() == 2 && !o.keys[0].key && o.keys[1].key == std::optional<std::string>("C major") && near(o.keyCoverage, 0.5));
    // A third of the bars: 4 decimals in the JSON (8 of 24).
    auto third = keySong(true);
    third.sections[1].bars = 16;
    SC_CHECK(analysis::songContextToJson(analysis::songContext(third))["keyCoverage"].asDouble() == 0.3333);
    // Without sections: 8-bar stretches.
    auto plain = keySong(false);
    plain.sections.clear();
    const auto p = analysis::songContext(plain);
    SC_CHECK(p.keys.size() == 2 && p.keys[0].bars == 8 && p.keys[1].firstBar == 8);
    const auto j = analysis::songContextToJson(half);
    SC_CHECK(j["keys"].asArray()[1]["key"].isNull() && j["keys"].asArray()[1]["reason"].asString() == "no notes" && j["keys"].asArray()[0]["firstBar"].asInt() == 1);
    return 0;
}

Composition metreSong() {
    Composition c;
    c.timeMap.setMeter(8, 3, 4);
    auto t = trackOf("KEYS", TrackRole::Piano);
    t.notes.push_back(noteAt(0, 60));
    t.notes.push_back(noteAt(c.timeMap.barToTick(11), 62));
    c.tracks = {t};
    return c;
}

int metres() {
    const auto r = analysis::songContext(metreSong());
    SC_CHECK(r.bars == 12 && r.metres.size() == 2);
    SC_CHECK(r.metres[0].numerator == 4 && r.metres[0].firstBar == 0 && r.metres[0].bars == 8);
    SC_CHECK(r.metres[1].numerator == 3 && r.metres[1].denominator == 4 && r.metres[1].firstBar == 8 && r.metres[1].bars == 4 && near(r.metreCoverage, 1));
    const auto one = analysis::songContext(accentSong());
    SC_CHECK(one.metres.size() == 1 && one.metres[0].bars == 32 && near(one.metreCoverage, 1));
    // A metre change after the last note: listed with 0 bars.
    auto late = keySong(true);
    late.timeMap.setMeter(20, 3, 4);
    const auto l = analysis::songContext(late);
    SC_CHECK(l.metres.size() == 2 && l.metres[1].bars == 0 && near(l.metreCoverage, 1));
    return 0;
}

// The readings held against what the notes support, worked out here from the song.
bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const int bars = static_cast<int>(j["bars"].asInt());
    for (const auto& role : j["roles"].asArray()) {
        std::vector<bool> on(static_cast<std::size_t>(bars), false);
        for (const auto& t : c.tracks) {
            if (roleName(t.role) != role["role"].asString()) continue;
            bool same = true;
            for (const auto& n : t.notes) same = same && n.velocity == t.notes.front().velocity;
            for (const auto& n : t.notes) on[static_cast<std::size_t>(c.timeMap.tickToBar(n.start).bar)] = true;
            if (same && role["accented"].asInt() > 0) return false;  // an equal-loudness part has no accents
        }
        const double coverage = static_cast<double>(std::count(on.begin(), on.end(), true)) / bars;
        if (!near(role["coverage"].asDouble(-1), coverage)) return false;
    }
    int known = 0;
    for (const auto& k : j["keys"].asArray()) {
        if (k["key"].isNull()) continue;
        const Tick a = c.timeMap.barToTick(static_cast<int>(k["firstBar"].asInt()) - 1), b = c.timeMap.barToTick(static_cast<int>(k["firstBar"].asInt() + k["bars"].asInt()) - 1);
        bool any = false;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) any = any || (n.start >= a && n.start < b);
        if (!any) return false;  // a key claimed for a stretch without notes
        known += static_cast<int>(k["bars"].asInt());
    }
    if (!near(j["keyCoverage"].asDouble(-1), static_cast<double>(known) / bars)) return false;
    return j["metres"].asArray().size() == c.timeMap.meters().size();
}

int planted() {
    int rejected = 0;
    const auto a = accentSong();
    const Json ra = analysis::songContextToJson(analysis::songContext(a));
    SC_CHECK(reportFollowsTheSong(a, ra));
    Json pf1 = ra;  // PF-1: the lead's coverage written as 100%
    pf1["roles"].mutArray()[1]["coverage"] = Json(1.0);
    rejected += reportFollowsTheSong(a, pf1) ? 0 : 1;
    const auto k = keySong(true);
    const Json rk = analysis::songContextToJson(analysis::songContext(k));
    SC_CHECK(reportFollowsTheSong(k, rk));
    Json pf2 = rk;  // PF-2: key coverage 100% with a silent half
    pf2["keyCoverage"] = Json(1.0);
    pf2["keys"].mutArray()[1]["key"] = Json("C major");
    rejected += reportFollowsTheSong(k, pf2) ? 0 : 1;
    const auto m = metreSong();
    const Json rm = analysis::songContextToJson(analysis::songContext(m));
    SC_CHECK(reportFollowsTheSong(m, rm));
    Json pf3 = rm;  // PF-3: the 3/4 run dropped
    pf3["metres"].mutArray().pop_back();
    rejected += reportFollowsTheSong(m, pf3) ? 0 : 1;
    Json pf4 = ra;  // PF-4: accents in the equal-loudness pad
    pf4["roles"].mutArray()[2]["accented"] = Json(4);
    rejected += reportFollowsTheSong(a, pf4) ? 0 : 1;
    SC_CHECK(rejected == 4);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(song_context_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "accents") failed = accents();
    if (wanted == "keys") failed = keys();
    if (wanted == "metres") failed = metres();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("song_context_check %s: OK\n", wanted.c_str());
    return failed;
}
