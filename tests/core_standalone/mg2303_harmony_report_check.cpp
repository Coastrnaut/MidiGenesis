// MG-2303 (extends MG-078) acceptance checks, planted songs only, offline.
//   ac01: played changes come from the notes (declared changes from the chord track); a silent bar is skipped; the
//         frozen harmony.harmonic_rhythm_regularity value is unchanged by the report; 200 bars x 16 tracks timed.
//   ac02: studio adherence chord_fit.groups keeps melody (lead) and voicing (pad, ...) apart.
//   ac03: played transitions in first-appearance order, no self-transition.
//   ac04: declared against played agreement; bars without a declared chord are not comparable.
//   song <file.mgproj>: writes the planted song that cli.studio_harmony_report gives to `studio harmony`; checks nothing.
#include "mg_test_main.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/harmony_report.h"
#include "midigenesis/core/project.h"

using namespace mg;

namespace {

int g_failures = 0;
void expect(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}
bool near(double a, double b, double eps = 1e-9) { return std::fabs(a - b) < eps; }

constexpr Tick Q = 480;
constexpr Tick BAR = 4 * Q;

// Triad pitch classes by name.
struct Tri { int root; std::vector<int> pcs; const char* name; };
const Tri C{0, {0, 4, 7}, "C"}, F{5, {5, 9, 0}, "F"}, G{7, {7, 11, 2}, "G"}, Em{4, {4, 7, 11}, "Em"};

ChordEvent chord(int bar, const Tri& t) {
    ChordEvent e;
    e.start = bar * BAR;
    e.duration = BAR;
    e.root = t.root;
    e.pitchClasses = t.pcs;
    e.symbol = t.name;
    return e;
}
Track track(const char* name, TrackRole role, int channel = 0) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}
void note(Track& t, Tick start, Tick len, int pitch) {
    Note n;
    n.start = start;
    n.duration = len;
    n.pitch = pitch;
    t.notes.push_back(n);
}
// A bass root plus a close triad on the pad for one bar.
void play(Composition& c, int bar, const Tri& t) {
    for (auto& tr : c.tracks) {
        if (tr.name == "BASS") note(tr, bar * BAR, BAR, 36 + t.root);
        if (tr.name == "PAD")
            for (int pc : t.pcs) note(tr, bar * BAR, BAR, 60 + pc);
    }
}
Composition song(int bars) {
    Composition c;
    c.timeMap = TimeMap(480);
    Section s;
    s.label = "A"; s.type = "verse"; s.startBar = 0; s.bars = bars;
    c.sections = {s};
    c.tracks = {track("BASS", TrackRole::Bass, 1), track("PAD", TrackRole::Pad, 2)};
    return c;
}
std::vector<int> ints(const Json& a) {
    std::vector<int> v;
    for (const auto& x : a.asArray()) v.push_back(static_cast<int>(x.asInt()));
    return v;
}
double metric(const Composition& c, const std::string& id) {
    for (const auto& m : analysis::computeMetrics(c))
        if (m.id == id) return m.unknown ? -1.0 : m.value;
    return -2.0;
}

void ac01() {
    Composition c = song(4);
    c.chords = {chord(0, C), chord(1, F), chord(2, G), chord(3, G)};
    play(c, 0, C);
    play(c, 1, C);
    play(c, 2, G);  // bar 4 silent
    const double before = metric(c, "harmony.harmonic_rhythm_regularity");
    const auto r = analysis::harmonyReport(c);
    const Json j = analysis::harmonyReportJson(r);
    expect(j["schema"].asString() == "midigenesis.harmony_report/1", "schema");
    expect(ints(j["played_changes"]) == std::vector<int>{3}, "played changes [3] (from the notes), got " + j["played_changes"].dump());
    expect(ints(j["declared_changes"]) == std::vector<int>{2, 3}, "declared changes [2, 3], got " + j["declared_changes"].dump());
    const auto& bars = j["bars"].asArray();
    expect(bars.size() == 4 && bars[3]["state"].asString() == "no_chord_data" && bars[3]["played"].isNull() && !bars[3]["played_change"].asBool(true),
           "the silent bar is no_chord_data and skipped");
    expect(bars.size() == 4 && bars[2]["played"].asString() == "G" && bars[2]["played_change"].asBool(false), "bar 3 plays G, a change");
    expect(near(metric(c, "harmony.harmonic_rhythm_regularity"), before), "harmonic_rhythm_regularity unchanged by the report");
    expect(j["note"].asString().find("not a quality judgement") != std::string::npos, "descriptive note");

    // 200 bars x 16 tracks.
    Composition big = song(200);
    for (int t = 2; t < 16; ++t) big.tracks.push_back(track(("T" + std::to_string(t)).c_str(), TrackRole::Strings, t == 9 ? 10 : t));
    const Tri cyc[] = {C, F, G, Em};
    for (int b = 0; b < 200; ++b) {
        big.chords.push_back(chord(b, cyc[b % 4]));
        play(big, b, cyc[b % 4]);
        for (std::size_t t = 2; t < big.tracks.size(); ++t)
            for (int k = 0; k < 4; ++k) note(big.tracks[t], b * BAR + k * Q, Q, 48 + int(t) + cyc[b % 4].pcs[k % 3]);
    }
    const auto t0 = std::chrono::steady_clock::now();
    const auto rb = analysis::harmonyReport(big);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("mg2303 ac01: 200 bars x 16 tracks in %.3f s\n", secs);
    expect(rb.bars.size() == 200 && secs < 5.0, "200-bar 16-track report within 5 s");
}

void ac02() {
    Composition c;
    c.timeMap = TimeMap(480);
    c.chords = {chord(0, C), chord(1, C)};
    c.chords[0].duration = 2 * BAR;
    c.chords.pop_back();
    Track lead = track("LEAD", TrackRole::Lead), pad = track("PAD", TrackRole::Pad, 2);
    const int line[] = {72, 76, 74, 77, 81};  // C E (chord tones) D F A (not): 0.4 of the time
    for (int i = 0; i < 5; ++i) note(lead, i * Q, Q, line[i]);
    for (int pc : C.pcs) note(pad, 0, BAR, 60 + pc);
    c.tracks = {lead, pad};
    auto report = [](const Composition& s) {
        analysis::InstrumentPlan p;
        p.realised = s;
        auto r = analysis::adherenceInstrumentJson(nullptr, p, s);
        expect(r.ok(), "adherence report");
        return r.ok() ? r.value() : Json::object();
    };
    const Json j = report(c);
    const Json& g = j["chord_fit"]["groups"];
    expect(near(g["melody"]["chord_tone_time"].asDouble(-1), 0.4), "melody group 0.4, got " + g.dump());
    expect(near(g["voicing"]["chord_tone_time"].asDouble(-1), 1.0), "voicing group 1.0");
    expect(g["melody"]["tracks"].asArray().size() == 1 && g["melody"]["tracks"].asArray()[0].asString() == "LEAD", "melody tracks [LEAD]");
    expect(g["melody"]["reason"].isNull() && g["voicing"]["reason"].isNull(), "no reasons");
    const auto& rows = j["chord_fit"]["tracks"].asArray();
    expect(rows.size() == 2 && near(rows[0]["chord_tone_time"].asDouble(), 0.4) && near(rows[1]["chord_tone_time"].asDouble(), 1.0),
           "per-track rows unchanged");
    Composition noLead = c;
    noLead.tracks.erase(noLead.tracks.begin());
    const Json n = report(noLead)["chord_fit"]["groups"];
    expect(n["melody"]["chord_tone_time"].isNull() && n["melody"]["reason"].asString() == "no melody track", "no lead: null, no melody track");
    Composition bare = c;
    bare.chords.clear();
    const Json b = report(bare)["chord_fit"]["groups"];
    expect(b["melody"]["chord_tone_time"].isNull() && b["melody"]["reason"].asString() == "no chord map" &&
               b["voicing"]["chord_tone_time"].isNull() && b["voicing"]["reason"].asString() == "no chord map",
           "no chord map: both null");
}

void ac03() {
    Composition c = song(7);
    const Tri seq[] = {C, F, G, C, F, G, G};  // the last bar holds G
    for (int b = 0; b < 7; ++b) play(c, b, seq[b]);
    const Json j = analysis::harmonyReportJson(analysis::harmonyReport(c));
    const auto& ts = j["transitions"].asArray();
    expect(ts.size() == 3, "three transitions, got " + j["transitions"].dump());
    if (ts.size() == 3) {
        expect(ts[0]["from"].asString() == "C" && ts[0]["to"].asString() == "F" && ts[0]["count"].asInt() == 2 && ts[0]["first_bar"].asInt() == 2, "C->F x2 from bar 2");
        expect(ts[1]["from"].asString() == "F" && ts[1]["to"].asString() == "G" && ts[1]["count"].asInt() == 2 && ts[1]["first_bar"].asInt() == 3, "F->G x2 from bar 3");
        expect(ts[2]["from"].asString() == "G" && ts[2]["to"].asString() == "C" && ts[2]["count"].asInt() == 1 && ts[2]["first_bar"].asInt() == 4, "G->C x1 at bar 4");
    }
    for (const auto& t : ts) expect(t["from"].asString() != t["to"].asString(), "no self-transition");
    expect(j["agreement"].isNull() && j["agreement_reason"].asString() == "no declared chords", "no chord track: agreement null");
}

void ac04() {
    Composition c = song(5);
    c.chords = {chord(0, C), chord(1, F), chord(2, G), chord(3, C)};  // bar 5 has no declared chord
    const Tri played[] = {C, F, Em, C, C};
    for (int b = 0; b < 5; ++b) play(c, b, played[b]);
    const Json j = analysis::harmonyReportJson(analysis::harmonyReport(c));
    const Json& a = j["agreement"];
    expect(a["comparable"].asInt() == 4 && a["agreeing"].asInt() == 3 && near(a["share"].asDouble(-1), 0.75), "agreement 3/4 = 0.75, got " + a.dump());
    const auto& d = a["disagreements"].asArray();
    expect(d.size() == 1 && d[0]["bar"].asInt() == 3 && d[0]["declared"].asString() == "G" && d[0]["played"].asString() == "Em", "bar 3: G against Em");
    expect(j["bars"].asArray()[4]["declared"].isNull(), "bar 5 has no declared chord");
}

// The chord track says C F G, the notes play C C G.
bool writeSong(const std::string& file) {
    Composition c = song(3);
    c.chords = {chord(0, C), chord(1, F), chord(2, G)};
    play(c, 0, C);
    play(c, 1, C);
    play(c, 2, G);
    for (auto& t : c.tracks) {
        t.id = c.allocateId();
        for (auto& n : t.notes) n.id = c.allocateId();
    }
    const auto saved = saveProject(file, c);
    if (!saved.ok()) std::fprintf(stderr, "%s\n", saved.error().message.c_str());
    return saved.ok();
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2303_harmony_report_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "song" && argc > 2) return writeSong(argv[2]) ? 0 : 1;
    if (mode == "ac01") ac01();
    else if (mode == "ac02") ac02();
    else if (mode == "ac03") ac03();
    else if (mode == "ac04") ac04();
    else {
        std::fprintf(stderr, "usage: mg2303_harmony_report_check ac01|ac02|ac03|ac04|song <file.mgproj>\n");
        return 2;
    }
    if (g_failures) {
        std::fprintf(stderr, "mg2303_harmony_report_check %s: %d failure(s)\n", mode.c_str(), g_failures);
        return 1;
    }
    std::printf("mg2303_harmony_report_check: OK\n");
    return 0;
}
