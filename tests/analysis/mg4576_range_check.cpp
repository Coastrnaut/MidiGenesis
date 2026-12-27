// MG-4576: notes outside an instrument's range, and notes on keys that a render kit does not sound, are named with note, lane
// and bar before anything is rendered (analysis/lane_ranges.h). Every chart and every key map here is made up; the numbers say
// nothing about a real kit. Cases: instrument_range, sounding_only, kit_keys, keymap_lanes, keymap_kit.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/analysis/factory_judge.h"
#include "midigenesis/analysis/lane_ranges.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
namespace rg = mg::analysis::ranges;
namespace fj = mg::analysis::factory;
namespace snd = mg::analysis::sound;

#define RC_CHECK(x) do { if (!(x)) { std::printf("mg4576_range_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

struct Checked {
    bool ok = false;
    rg::RangeReport report;
    double judged = -1;  // the number of factory.judge.range
};

Checked check(const std::string& chartText, const rg::KitInput& kit = {}, chart::Dialect d = chart::Dialect::Funk) {
    Checked c;
    const auto built = chart::compileChart(chartText, d);
    if (!built.ok()) {
        std::printf("the chart does not compile: %s\n", built.error().message.c_str());
        return c;
    }
    for (const auto& p : built.value().doc.problems)
        if (p.severity == chart::Severity::Error) {
            std::printf("%s\n", p.text().c_str());
            return c;
        }
    c.ok = true;
    c.report = rg::checkRanges(built.value().song, built.value().doc, kit);
    const auto judgement = fj::judgeSong(fj::songViewFromChart(built.value().song, built.value().doc), fj::profileFor(d));
    for (const auto& g : judgement.guards)
        if (g.code == "factory.judge.range") c.judged = g.value;
    return c;
}

std::string head(const std::string& extra = {}) { return "SONG \"made up\"\nTEMPO 100\nMETRE 4/4\nKEY C D E F G A B\n" + extra; }
std::string pat(const std::string& lane, const std::string& notes, const std::string& name = "a", const std::string& options = {}) {
    return "PAT " + name + " " + lane + options + "\nN " + notes + "\n";
}
std::string oneBar(const std::string& lane, const std::vector<int>& pitches) {
    std::string notes;
    for (std::size_t i = 0; i < pitches.size(); ++i)
        notes += (i ? " " : "") + std::to_string(i + 1) + ":1:" + theory::midiPitchName(pitches[i]) + ":90";
    return head() + pat(lane, notes) + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n";
}

const rg::RangeFinding* find(const rg::RangeReport& r, const std::string& code, const std::string& lane, const std::string& side = {}) {
    for (const auto& f : r.findings)
        if (f.code == code && f.lane == lane && f.side == side) return &f;
    return nullptr;
}
bool has(const std::vector<std::string>& lines, const std::string& text) {
    for (const auto& l : lines)
        if (l == text) return true;
    for (const auto& l : lines) std::printf("  line: %s\n", l.c_str());
    std::printf("  missing: %s\n", text.c_str());
    return false;
}
int judgedCount(const rg::RangeReport& r) {
    int n = 0;
    for (const auto& f : r.findings)
        if (f.code == "chart.range.instrument") n += f.count;
    return n;
}

const char* kInstrument = "chart.range.instrument";
const char* kSilent = "chart.range.kit_silent";
const char* kUntested = "chart.range.kit_untested";

// A made-up kit: `lanes` is the inside of the map's "lanes" object.
rg::KitInput kitOf(const std::string& lanes, const std::string& kitSha = {}) {
    rg::KitInput k;
    const std::string sources = kitSha.empty() ? "" : ",\"sources\":{\"kit_file\":{\"file\":\"made-up.kit\",\"sha256\":\"" + kitSha + "\"}}";
    auto map = snd::readKeymap("{\"schema\":\"mg.kit.keymap/1\",\"lanes\":{" + lanes + "}" + sources + "}");
    if (!map.ok()) {
        std::printf("the map is refused: %s\n", map.error().message.c_str());
        return k;
    }
    k.keymap = std::move(map).take();
    k.name = "made-up.json";
    return k;
}
const std::string kChordLane = "\"11 Made-up chord guitar\":{\"ranges\":[[40,80]],\"probed\":[[40,84]]}";

int instrumentRange() {
    // The example of the spec: E3 is a half step below the lowest note, F3 and F6 are the ends of the range.
    const std::string vibes = head() + pat("VIBES", "1:2:E3:90 5:2:F3:90 9:2:F6:90") + "SECTION \"A\" bars=2\n1-2 a\nEND OF SONG\n";
    auto c = check(vibes);
    RC_CHECK(c.ok);
    RC_CHECK(c.report.findings.size() == 1);
    const auto* f = find(c.report, kInstrument, "VIBES", "low");
    RC_CHECK(f && f->count == 2 && f->pitches == std::vector<int>{52} && f->limit == 53);
    RC_CHECK(f->place.section == "A" && f->place.bar == 1 && f->place.songBar == 1 && f->songBars == (std::vector<int>{1, 2}));
    RC_CHECK(f->place.line == 6);  // the N line
    RC_CHECK(has(rg::rangeLines(c.report), "warning chart.range.instrument: VIBES, section \"A\" bar 1 (song bar 1): E3 is below F3, the lowest "
                                           "note of the instrument (2 notes, song bars 1, 2)"));
    RC_CHECK(has(rg::rangeLines(c.report), "note: No kit was checked. Give its key map to check for silent keys."));

    // Every lane with limits: both ends are fine, the next note beyond each is named. The numbers are written out here, so a
    // change of one limit is seen; FX has no note outside its range.
    const std::vector<std::tuple<std::string, int, int>> limits = {
        {"BASS", 23, 67}, {"SYNB", 21, 67}, {"GTL", 40, 86}, {"GTR", 40, 88}, {"GTS", 40, 90}, {"CLAV", 29, 88}, {"EP", 28, 100},
        {"ORGAN", 24, 96}, {"PIANO", 21, 108}, {"TPT", 52, 84}, {"SAX", 49, 81}, {"BONE", 40, 74}, {"SOLO", 44, 77},
        {"STRINGS", 28, 100}, {"LEAD", 36, 96}, {"SYNPAD", 28, 96}, {"VOX", 40, 81}, {"TALK", 40, 84}, {"VIBES", 53, 89}};
    RC_CHECK(limits.size() == 19 && rg::laneRanges(chart::Dialect::Funk).size() == 20);
    RC_CHECK(fj::profileFor(chart::Dialect::Funk).ranges == rg::laneRanges(chart::Dialect::Funk));
    for (const auto& [lane, low, high] : limits) {
        auto fine = check(oneBar(lane, {low, high}));
        RC_CHECK(fine.ok && fine.report.findings.empty() && fine.judged == 0);
        auto out = check(oneBar(lane, {low - 1, high + 1}));
        RC_CHECK(out.ok && out.report.findings.size() == 2 && out.judged == 2);
        const auto* below = find(out.report, kInstrument, lane, "low");
        const auto* above = find(out.report, kInstrument, lane, "high");
        RC_CHECK(below && below->pitches == std::vector<int>{low - 1} && below->limit == low);
        RC_CHECK(above && above->pitches == std::vector<int>{high + 1} && above->limit == high);
    }
    auto fx = check(oneBar("FX", {0, 127}));
    RC_CHECK(fx.ok && fx.report.findings.empty() && fx.report.noRange.empty());

    // The sounding note counts, not the written one: A5 on GTR is fine, twelve half steps higher it is not.
    auto up = check(head() + pat("GTR", "1:2:A5:90") + "SECTION \"A\" bars=2\n1 a\n2 a up=12\nEND OF SONG\n");
    RC_CHECK(up.ok);
    f = find(up.report, kInstrument, "GTR", "high");
    RC_CHECK(f && f->pitches == std::vector<int>{93} && f->count == 1 && f->songBars == std::vector<int>{2});

    // The second section: its own bar 2 is song bar 5.
    auto second = check(head() + pat("SAX", "1:2:C4:90", "low") + pat("SAX", "1:2:A#5:90", "high") +
                        "SECTION \"One\" bars=3\n1-3 low\nSECTION \"Two\" bars=2\n1 low\n2 high\nEND OF SONG\n");
    RC_CHECK(second.ok);
    f = find(second.report, kInstrument, "SAX", "high");
    RC_CHECK(f && f->place.section == "Two" && f->place.bar == 2 && f->place.songBar == 5);

    // A metre change moves the bar lines: section two in 3/4 begins after one bar of 4/4.
    auto metre = check(head() + pat("SAX", "1:2:A#5:90", "high", " metre=3/4") +
                       "SECTION \"One\" bars=1\nSECTION \"Two\" bars=3 metre=3/4\n3 high\nEND OF SONG\n");
    RC_CHECK(metre.ok);
    f = find(metre.report, kInstrument, "SAX", "high");
    RC_CHECK(f && f->place.section == "Two" && f->place.bar == 3 && f->place.songBar == 4);

    // More than six different notes and bars: six and how many more.
    auto many = check(head() + pat("VIBES", "1:1:C3:90 2:1:C#3:90 3:1:D3:90 4:1:D#3:90 5:1:E3:90 6:1:C2:90 7:1:D2:90 8:1:E2:90") +
                      "SECTION \"A\" bars=8\n1-8 a\nEND OF SONG\n");
    RC_CHECK(many.ok && many.report.findings.size() == 1);
    RC_CHECK(has(rg::rangeLines(many.report), "warning chart.range.instrument: VIBES, section \"A\" bar 1 (song bar 1): C2, D2, E2, C3, C#3, D3 and 2 "
                                              "more are below F3, the lowest note of the instrument (64 notes, song bars 1, 2, 3, 4, 5, 6 and 2 more)"));
    RC_CHECK(judgedCount(many.report) == 64 && many.judged == 64);
    const Json w = rg::rangeJson(many.report)["warnings"].asArray().at(0);
    RC_CHECK(w["notes"].size() == 6 && w["more_notes"].asInt() == 2 && w["song_bars"].size() == 6 && w["more_bars"].asInt() == 2);
    RC_CHECK(w["severity"].asString() == "warning" && w["side"].asString() == "low" && w["limit"].asString() == "F3" && w["count"].asInt() == 64);
    RC_CHECK(w["place"]["song_bar"].asInt() == 1 && w["place"]["section_bar"].asInt() == 1 && w["place"]["places"].asInt() == 8 && !w["place"].contains("bar") &&
             w["place"]["lane"].asString() == "VIBES");
    return 0;
}

int soundingOnly() {
    const std::string low = pat("VIBES", "1:2:E3:90");
    // A mute, `over` and a TAKE take the note away; nothing is said about it.
    auto muted = check(head() + low + "SECTION \"A\" bars=2\n1-2 a\n1 mute VIBES\nEND OF SONG\n");
    RC_CHECK(muted.ok);
    const auto* f = find(muted.report, kInstrument, "VIBES", "low");
    RC_CHECK(f && f->count == 1 && f->songBars == std::vector<int>{2} && muted.judged == 1);
    auto over = check(head() + low + pat("VIBES", "1:2:C5:90", "b") + "SECTION \"A\" bars=1\n1 a\n1 b over\nEND OF SONG\n");
    RC_CHECK(over.ok && over.report.findings.empty());
    auto take = check(head() + low + "SECTION \"A\" bars=1\n1 a\nTAKE VIBES 0 240 72 90\nEND OF SONG\n");
    RC_CHECK(take.ok && take.report.findings.empty());
    // A TAKE note is checked like any other; its line and its start give the place.
    auto taken = check(head() + low + "SECTION \"A\" bars=3\n1 a\nTAKE VIBES 3840 240 50 90\nEND OF SONG\n");
    RC_CHECK(taken.ok);
    f = find(taken.report, kInstrument, "VIBES", "low");
    RC_CHECK(f && f->pitches == std::vector<int>{50} && f->place.songBar == 3 && f->place.line == 9);
    // A bend moves no note: the struck pitch counts.
    auto bent = check(head() + "PAT a SAX\nBEND 1 0 > 2 4\nN 1:8:A5:90\nSECTION \"A\" bars=1\n1 a\nEND OF SONG\n");
    RC_CHECK(bent.ok && bent.report.findings.empty());
    // A copied note is checked on the lane that plays it.
    auto layered = check(head("LAYER SAX from TPT\n") + pat("TPT", "1:2:C6:90") + "SECTION \"A\" bars=2\n2 a\nEND OF SONG\n");
    RC_CHECK(layered.ok && layered.report.findings.size() == 1);
    f = find(layered.report, kInstrument, "SAX", "high");
    RC_CHECK(f && f->place.songBar == 2);
    // A copy that a layer moves by a bar has its own bar, not that of the note it copies.
    layered = check(head("LAYER SAX from TPT later=16\n") + pat("TPT", "1:2:C6:90") + "SECTION \"A\" bars=2\n1 a\nEND OF SONG\n");
    RC_CHECK(layered.ok && layered.report.findings.size() == 1);
    f = find(layered.report, kInstrument, "SAX", "high");
    RC_CHECK(f && f->place.bar == 2 && f->place.songBar == 2 && f->songBars == std::vector<int>{2});
    // Two patterns put the same note at one place: the export writes one, so one counts, as for the judge.
    auto doubled = check(head() + low + pat("VIBES", "1:2:E3:90", "b") + "SECTION \"A\" bars=1\n1 a, b\nEND OF SONG\n");
    RC_CHECK(doubled.ok);
    f = find(doubled.report, kInstrument, "VIBES", "low");
    RC_CHECK(f && f->count == 1 && doubled.judged == 1);
    // Drum lanes have no instrument range, and nothing is said about that.
    auto drums = check(head() + "PAT k KICK\nkick x... x... x... x...\nSECTION \"A\" bars=1\n1 k\nEND OF SONG\n");
    RC_CHECK(drums.ok && drums.report.findings.empty() && drums.report.noRange.empty());
    // No range is known for an industrial lane: said so, never "fine".
    auto industrial = check(head() + pat("SEQ", "1:2:C1:90") + "PAT k KICK\nkick x... x... x... x...\nSECTION \"A\" bars=1\n1 a\n1 k\nEND OF SONG\n", {},
                            chart::Dialect::Industrial);
    RC_CHECK(industrial.ok && industrial.report.findings.empty() && industrial.report.noRange == std::vector<std::string>{"SEQ"});
    RC_CHECK(has(rg::rangeLines(industrial.report), "note: Not checked, no range known: SEQ"));

    // A note on beat 1 of bar 2 may sound a little earlier, in bar 1. Its own bar is named all the same.
    int early = 0;
    for (const char* late : {"", " late=-50"})
        for (int seed = 1; seed <= 5; ++seed) {
            const std::string text = head("SEED " + std::to_string(seed) + "\n") + pat("VIBES", "1:2:E3:90", "a", late) +
                                     "SECTION \"A\" bars=2\n2 a\nEND OF SONG\n";
            auto c = check(text);
            RC_CHECK(c.ok);
            f = find(c.report, kInstrument, "VIBES", "low");
            RC_CHECK(f && f->place.bar == 2 && f->place.songBar == 2 && f->songBars == std::vector<int>{2});
            const auto built = chart::compileChart(text, chart::Dialect::Funk);
            for (const auto& l : built.value().song.lanes)
                for (const auto& n : l.notes) early += n.start < 1920 ? 1 : 0;
        }
    RC_CHECK(early >= 5);  // the five with late=-50 at least, or the case shows nothing
    return 0;
}

int kitKeys() {
    const auto gtr = [](const std::string& notes) { return head() + pat("GTR", notes) + "SECTION \"A\" bars=2\n1-2 a\nEND OF SONG\n"; };
    const auto kit = kitOf(kChordLane);
    RC_CHECK(kit.keymap.has_value());
    // G#5 (80) is the last key that sounds, A5 (81) the first that is silent.
    auto c = check(gtr("1:2:G#5:90 5:2:A5:90"), kit);
    RC_CHECK(c.ok && c.report.findings.size() == 1 && c.report.keymapUsed);
    const auto* f = find(c.report, kSilent, "GTR");
    RC_CHECK(f && f->pitches == std::vector<int>{81} && f->count == 2 && f->keymapLane == "11 Made-up chord guitar");
    RC_CHECK(has(rg::rangeLines(c.report), "warning chart.range.kit_silent: GTR, section \"A\" bar 1 (song bar 1): A5 makes no sound in this kit (2 "
                                           "notes, song bars 1, 2; key map made-up.json, lane 11 Made-up chord guitar)"));
    const Json j = rg::rangeJson(c.report);
    RC_CHECK(j["keymap"]["sha256"].asString() == kit.keymap->sha256 && j["keymap"]["file"].asString() == "made-up.json" && j["keymap"]["used"].asBool());
    RC_CHECK(j["warnings"].asArray().at(0)["keymap_lane"].asString() == "11 Made-up chord guitar" && !j["warnings"].asArray().at(0).contains("limit"));
    // C6 (84) is the last tested key; C#6 (85) is left out by the map: neither silent nor fine.
    c = check(gtr("1:2:C6:90 5:2:C#6:90"), kit);
    RC_CHECK(c.ok && c.report.findings.size() == 2);
    f = find(c.report, kSilent, "GTR");
    RC_CHECK(f && f->pitches == std::vector<int>{84});
    f = find(c.report, kUntested, "GTR");
    RC_CHECK(f && f->pitches == std::vector<int>{85});
    RC_CHECK(has(rg::rangeLines(c.report), "warning chart.range.kit_untested: GTR, section \"A\" bar 1 (song bar 1): C#6 was not tested in this kit (2 "
                                           "notes, song bars 1, 2; key map made-up.json, lane 11 Made-up chord guitar)"));
    // A note that the instrument cannot play is named once, not again for the kit.
    c = check(gtr("1:2:F6:90 5:2:D#2:90"), kit);
    RC_CHECK(c.ok && c.report.findings.size() == 2 && find(c.report, kInstrument, "GTR", "high") && find(c.report, kInstrument, "GTR", "low"));
    // A map without a word on tested keys: what did not sound is not tested, never silent.
    c = check(gtr("1:2:G#5:90 5:2:A5:90"), kitOf("\"11 Made-up chord guitar\":{\"ranges\":[[40,80]]}"));
    RC_CHECK(c.ok && c.report.findings.size() == 1);
    f = find(c.report, kUntested, "GTR");
    RC_CHECK(f && f->pitches == std::vector<int>{81});
    // Single keys, and a shift: the key after the shift is looked up, the written note is named.
    c = check(gtr("1:2:C4:90 5:2:D4:90"), kitOf("\"GTR\":{\"shift\":12,\"keys\":[72],\"probed\":[[60,80]]}"));
    RC_CHECK(c.ok && c.report.findings.size() == 1);
    f = find(c.report, kSilent, "GTR");
    RC_CHECK(f && f->pitches == std::vector<int>{62});
    // No map: nothing about the kit but the one line.
    c = check(gtr("1:2:A5:90"));
    RC_CHECK(c.ok && c.report.findings.empty() && c.report.kit.empty() && !rg::rangeJson(c.report).contains("keymap"));
    // A drum lane is checked against the kit when the map lists it.
    c = check(head() + "PAT k KICK\nkick x... x... x... x...\nSECTION \"A\" bars=1\n1 k\nEND OF SONG\n", kitOf("\"KICK\":{\"keys\":[35],\"probed\":[[35,36]]}"));
    RC_CHECK(c.ok);
    f = find(c.report, kSilent, "KICK");
    RC_CHECK(f && f->pitches == std::vector<int>{36} && f->count == 4);
    // The sound check of finished music keeps its own rule: without tested keys it calls the key silent.
    snd::LaneSpec plain;
    plain.ranges.push_back(snd::Span{40, 80});
    RC_CHECK(snd::keyState(plain, 81) == snd::KeyState::Silent && rg::kitKey(plain, 81) == rg::KitKey::Untested);
    return 0;
}

int keymapLanes() {
    // A map with all 27 funk lanes by number and other words, each sounding only the key 30 + its number: every lane is
    // compared with the entry of its own number.
    const auto& info = chart::dialectInfo(chart::Dialect::Funk);
    RC_CHECK(info.lanes.size() == 27);
    std::string lanes;
    for (std::size_t i = 0; i < info.lanes.size(); ++i) {
        const std::string number = (i + 1 < 10 ? "0" : "") + std::to_string(i + 1);
        lanes += (i ? "," : "") + std::string("\"") + number + " Made-up player\":{\"keys\":[" + std::to_string(31 + i) + "]}";
    }
    const auto all = kitOf(lanes);
    RC_CHECK(all.keymap && all.keymap->lanes.size() == 27);
    for (std::size_t i = 0; i < info.lanes.size(); ++i) {
        const auto* l = snd::keymapLaneFor(*all.keymap, info.lanes[i].code, info.lanes[i].trackName);
        RC_CHECK(l && l->keys == std::vector<int>{31 + static_cast<int>(i)});
    }
    // An exact lane code, and an exact track name, count before a number.
    const auto exact = kitOf("\"11 Made-up\":{\"keys\":[1]},\"11 Chord chops guitar\":{\"keys\":[2]},\"GTR\":{\"keys\":[3]},\"SYNB\":{\"keys\":[4]}");
    RC_CHECK(exact.keymap);
    const auto* l = snd::keymapLaneFor(*exact.keymap, "GTR", "11 Chord chops guitar");
    RC_CHECK(l && l->keys == std::vector<int>{3});
    const auto named = kitOf("\"11 Made-up\":{\"keys\":[1]},\"11 Chord chops guitar\":{\"keys\":[2]}");
    l = snd::keymapLaneFor(*named.keymap, "GTR", "11 Chord chops guitar");
    RC_CHECK(l && l->keys == std::vector<int>{2});
    // Words never count: BASS is not in a map that has only a synth bass, and it is not compared with that.
    const std::string bass = head() + pat("BASS", "1:2:E1:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n";
    auto c = check(bass, kitOf("\"09 Synth bass\":{\"ranges\":[[60,61]],\"probed\":[[0,127]]}"));
    RC_CHECK(c.ok && c.report.findings.empty() && c.report.notInMap == std::vector<std::string>{"BASS"});
    RC_CHECK(has(rg::rangeLines(c.report), "note: Not checked, not in the key map: BASS"));
    c = check(bass, kitOf("\"BASS SECTION\":{\"ranges\":[[60,61]],\"probed\":[[0,127]]}"));
    RC_CHECK(c.ok && c.report.findings.empty() && c.report.notInMap == std::vector<std::string>{"BASS"});
    // The same number twice: not checked.
    c = check(head() + pat("GTR", "1:2:A5:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n",
              kitOf(kChordLane + ",\"11 Another made-up guitar\":{\"ranges\":[[40,88]]}"));
    RC_CHECK(c.ok && c.report.findings.empty() && c.report.notInMap == std::vector<std::string>{"GTR"});
    // A lane that a LANE line renamed is still found by the number of its lane.
    c = check("CHART 3\n" + head("LANE GTR channel=3 name=\"My guitar\"\n") + pat("GTR", "1:2:A5:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n", kitOf(kChordLane));
    RC_CHECK(c.ok && find(c.report, kSilent, "GTR"));
    // A number in the new name is not the lane's number: GTR stays lane 11, and lane 9 is another instrument.
    c = check("CHART 3\n" + head("LANE GTR channel=3 name=\"09 Guitar\"\n") + pat("GTR", "1:2:A5:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n",
              kitOf(kChordLane + ",\"09 Made-up bass\":{\"ranges\":[[0,127]]}"));
    RC_CHECK(c.ok && find(c.report, kSilent, "GTR") && find(c.report, kSilent, "GTR")->keymapLane == "11 Made-up chord guitar");
    return 0;
}

int keymapKit() {
    const std::string text = head() + pat("GTR", "1:2:A5:90 5:2:F6:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n";
    const std::string mine(64, 'a'), other(64, 'b');
    const std::string notCompared = "note: The kit was not compared with the key map made-up.json. Give the kit file to compare them.";
    // The same kit: used, and nothing to say about it.
    auto kit = kitOf(kChordLane, mine);
    kit.kitSha256 = std::string(64, 'A');  // the same hash in capitals
    auto c = check(text, kit);
    RC_CHECK(c.ok && c.report.kit == "same" && c.report.keymapUsed && find(c.report, kSilent, "GTR") && rg::rangeLines(c.report).size() == 2);
    // Another kit: no key is judged by the map; the instrument's range is checked all the same.
    kit.kitSha256 = other;
    c = check(text, kit);
    RC_CHECK(c.ok && c.report.kit == "other" && !c.report.keymapUsed && !find(c.report, kSilent, "GTR") && find(c.report, kInstrument, "GTR", "high"));
    RC_CHECK(has(rg::rangeLines(c.report), "note: The key map made-up.json was measured on another kit. No key was checked against it."));
    RC_CHECK(rg::rangeJson(c.report)["keymap"]["kit"].asString() == "other" && !rg::rangeJson(c.report)["keymap"]["used"].asBool());
    // No kit file, and a map without a hash: used, and said so.
    kit.kitSha256.reset();
    c = check(text, kit);
    RC_CHECK(c.ok && c.report.kit == "not_compared" && find(c.report, kSilent, "GTR") && has(rg::rangeLines(c.report), notCompared));
    kit = kitOf(kChordLane);
    kit.kitSha256 = mine;
    c = check(text, kit);
    RC_CHECK(c.ok && c.report.kit == "not_compared" && find(c.report, kSilent, "GTR") && has(rg::rangeLines(c.report), notCompared));
    // A map with the lane names of the other dialect: number 11 is another instrument there.
    const std::string silentAll = ":{\"keys\":[0],\"probed\":[[0,127]]}";
    c = check(text, kitOf("\"09 Picked bass\"" + silentAll + ",\"11 Sequenced synth bass\"" + silentAll));
    RC_CHECK(c.ok && c.report.otherDialect && !c.report.keymapUsed && !find(c.report, kSilent, "GTR") && c.report.notInMap.empty());
    RC_CHECK(has(rg::rangeLines(c.report), "note: The key map made-up.json is for the industrial lanes, and this chart is funk. No key was checked against it."));
    const std::string industrial = head() + pat("SEQ", "1:2:C1:90") + "SECTION \"A\" bars=1\n1 a\nEND OF SONG\n";
    c = check(industrial, kitOf("\"09 Synth bass\"" + silentAll + ",\"11 Chord chops guitar\"" + silentAll), chart::Dialect::Industrial);
    RC_CHECK(c.ok && c.report.otherDialect && c.report.findings.empty());
    RC_CHECK(has(rg::rangeLines(c.report), "note: The key map made-up.json is for the funk lanes, and this chart is industrial. No key was checked against it."));
    // The right dialect by the same kind of names is used.
    c = check(industrial, kitOf("\"09 Picked bass\"" + silentAll + ",\"11 Sequenced synth bass\"" + silentAll), chart::Dialect::Industrial);
    RC_CHECK(c.ok && c.report.keymapUsed && find(c.report, kSilent, "SEQ"));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4576_range_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 1;
    if (wanted == "instrument_range") failed = instrumentRange();
    else if (wanted == "sounding_only") failed = soundingOnly();
    else if (wanted == "kit_keys") failed = kitKeys();
    else if (wanted == "keymap_lanes") failed = keymapLanes();
    else if (wanted == "keymap_kit") failed = keymapKit();
    else std::printf("mg4576_range_check: unknown case '%s'\n", wanted.c_str());
    if (failed == 0) std::printf("mg4576_range_check %s: OK\n", wanted.c_str());
    return failed;
}
