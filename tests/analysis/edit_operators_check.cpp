// MG-3706 (US3, FR-019..FR-021, SC-005): the damaging-edit operators C0-C10 on planted MIDI built in memory (synthetic;
// no Lakh content). Each operator against hand-derived notes, C0 identity, not-eligible rows, a failed row for a truncated
// file, no lead lane for a drum-only file, byte-identical reruns, a lead-rule tie resolved by MG-3704's shared rule, and a
// format 0 file whose lead is one channel of the single chunk (the other channels unchanged after every operator).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/edit_operators.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/smf_doc.h"

namespace {

namespace an = mg::analysis;
namespace md = mg::midi::doc;

#define EO_CHECK(x) do { if (!(x)) { std::printf("edit_operators_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

constexpr int kBar = 1920;  // 4/4 at 480 PPQ

struct PlantNote { int chunk, channel; long long start, dur; int pitch, vel; };

mg::midi::RawEvent meta(long long tick, int type, std::vector<std::uint8_t> data) {
    mg::midi::RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = static_cast<std::uint8_t>(type);
    e.data = std::move(data);
    return e;
}
mg::midi::RawEvent chan(long long tick, int status, int a, int b) {
    mg::midi::RawEvent e;
    e.tick = tick;
    e.status = static_cast<std::uint8_t>(status);
    e.data = {static_cast<std::uint8_t>(a), static_cast<std::uint8_t>(b)};
    return e;
}

std::vector<std::uint8_t> smf(int format, const std::vector<std::string>& names, const std::vector<PlantNote>& notes) {
    mg::midi::SmfFile f;
    f.format = format;
    f.division = 480;
    f.tracks.resize(names.size());
    f.tracks[0].events.push_back(meta(0, 0x51, {0x07, 0xA1, 0x20}));
    f.tracks[0].events.push_back(meta(0, 0x58, {4, 2, 24, 8}));
    for (std::size_t i = 0; i < names.size(); ++i)
        if (!names[i].empty()) f.tracks[i].events.push_back(meta(0, 0x03, std::vector<std::uint8_t>(names[i].begin(), names[i].end())));
    for (const auto& n : notes) {
        f.tracks[n.chunk].events.push_back(chan(n.start, 0x90 | n.channel, n.pitch, n.vel));
        f.tracks[n.chunk].events.push_back(chan(n.start + n.dur, 0x80 | n.channel, n.pitch, 0));
    }
    return mg::midi::writeSmf(f);
}

// Lead (chunk 1, channel 0): one note per bar over 8 bars; pad (chunk 2, channel 1): C major triad whole notes; drums
// (chunk 3, channel 9). Lead median 76, pad median 64.
const std::vector<int> kLeadPitch = {72, 74, 76, 77, 79, 77, 76, 74};
const std::vector<int> kLeadVel = {60, 80, 100, 120, 60, 80, 100, 120};
std::vector<PlantNote> plantNotes(int leadChunk, int padChunk, int drumChunk) {
    std::vector<PlantNote> v;
    for (int b = 0; b < 8; ++b) {
        v.push_back({leadChunk, 0, static_cast<long long>(b) * kBar, 960, kLeadPitch[b], kLeadVel[b]});
        for (int p : {60, 64, 67}) v.push_back({padChunk, 1, static_cast<long long>(b) * kBar, kBar, p, 70});
        v.push_back({drumChunk, 9, static_cast<long long>(b) * kBar, 120, 36, 100});
    }
    return v;
}

std::vector<md::Note> notesOf(const std::vector<std::uint8_t>& bytes, int channel) {
    auto d = md::read(bytes);
    std::vector<md::Note> out;
    if (!d) return out;
    for (const auto& n : md::notes(d.value()))
        if (n[5] == channel) out.push_back(n);
    std::sort(out.begin(), out.end(), [](const md::Note& a, const md::Note& b) { return std::tie(a[1], a[2]) < std::tie(b[1], b[2]); });
    return out;
}

int operators() {
    const auto file = smf(1, {"", "Lead", "Pad", "Drums"}, plantNotes(1, 2, 3));
    const std::string sha = mg::sha256Hex(file);
    an::VariantOptions opt;
    opt.genreMedian = 88.0;
    auto run = [&](int op, int seed = 1) { return an::makeVariant(file, sha, op, seed, opt); };
    const auto c0 = run(0);
    EO_CHECK(c0.status == "ok" && c0.lane && c0.lane->chunk == 1 && c0.lane->channel == 0 && c0.lane->medianPitch == 76.0);
    EO_CHECK(c0.changedNotes == 0 && !c0.eligible);
    const auto base = notesOf(c0.bytes, 0);
    EO_CHECK(base.size() == 8);
    const auto pad = notesOf(c0.bytes, 1), drums = notesOf(c0.bytes, 9);
    for (int op = 0; op <= 10; ++op) {
        const auto v = run(op);
        EO_CHECK(v.status == "ok");
        EO_CHECK(notesOf(v.bytes, 1) == pad && notesOf(v.bytes, 9) == drums);  // only the lane changes
        EO_CHECK(run(op).bytes == v.bytes);                                     // byte-identical rerun
    }
    {  // C1: one octave, all notes
        const auto n = notesOf(run(1).bytes, 0);
        EO_CHECK(n.size() == 8 && run(1).changedNotes == 8);
        const long long d = n[0][2] - base[0][2];
        EO_CHECK(d == 12 || d == -12);
        for (std::size_t i = 0; i < 8; ++i) EO_CHECK(n[i][2] - base[i][2] == d);
    }
    {  // C2: pitch classes permuted, octave kept, one map
        const auto n = notesOf(run(2, 2).bytes, 0);
        std::map<int, int> map;
        for (std::size_t i = 0; i < 8; ++i) {
            EO_CHECK(n[i][2] / 12 == base[i][2] / 12);
            const int from = static_cast<int>(base[i][2] % 12), to = static_cast<int>(n[i][2] % 12);
            EO_CHECK(!map.count(from) || map[from] == to);
            map[from] = to;
        }
        std::set<int> image;
        for (auto& [k, v] : map) image.insert(v);
        EO_CHECK(image.size() == map.size() && map.size() == 5);  // a permutation of {0, 2, 4, 5, 7}
    }
    {  // C3, C4
        for (const auto& n : notesOf(run(3).bytes, 0)) EO_CHECK(n[4] == 127);
        EO_CHECK(run(3).changedNotes == 8);
        for (const auto& n : notesOf(run(4).bytes, 0)) EO_CHECK(n[4] == 60);
        EO_CHECK(run(4).changedNotes == 6);
    }
    {  // C5 silenced, C7 the 4 bars from bar 0
        EO_CHECK(notesOf(run(5).bytes, 0).empty() && run(5).changedNotes == 8 && run(5).eligible);
        const auto n = notesOf(run(7).bytes, 0);
        EO_CHECK(n.size() == 4 && n[0][1] == 4LL * kBar && run(7).changedNotes == 4);
    }
    {  // C6: one direction; a note at tick 0 moving earlier is kept
        for (int seed = 1; seed <= 6; ++seed) {
            const auto v = run(6, seed);
            const auto n = notesOf(v.bytes, 0);
            const long long d = n[1][1] - base[1][1];
            EO_CHECK(d == 1 || d == -1);
            EO_CHECK(n[0][1] == (d == 1 ? 1 : 0) && v.changedNotes == (d == 1 ? 8 : 7));
            for (std::size_t i = 1; i < 8; ++i) EO_CHECK(n[i][1] - base[i][1] == d && n[i][3] == base[i][3]);
        }
    }
    {  // C8: within +-7, not the same pitch, pitch class of the sounding triad {0, 4, 7}
        const auto n = notesOf(run(8).bytes, 0);
        EO_CHECK(n.size() == 8 && run(8).changedNotes == 8);
        for (std::size_t i = 0; i < 8; ++i) {
            const long long d = n[i][2] - base[i][2];
            EO_CHECK(d != 0 && d >= -7 && d <= 7);
            const int pc = static_cast<int>(n[i][2] % 12);
            EO_CHECK(pc == 0 || pc == 4 || pc == 7);
        }
    }
    {  // C9: P5 = 60 -> 50, P95 = 120 -> 127; the middle velocities kept
        const auto n = notesOf(run(9).bytes, 0);
        for (std::size_t i = 0; i < 8; ++i) {
            const long long want = base[i][4] == 60 ? 50 : base[i][4] == 120 ? 127 : base[i][4];
            EO_CHECK(n[i][4] == want);
        }
        EO_CHECK(run(9).changedNotes == 4);
    }
    {  // C10: G 88, m 76 -> +6; G 77 -> round-half-away(0.5) = 1; G 76 -> 0, not eligible; no G -> failed
        const auto n = notesOf(run(10).bytes, 0);
        for (std::size_t i = 0; i < 8; ++i) EO_CHECK(n[i][2] - base[i][2] == 6);
        an::VariantOptions o = opt;
        o.genreMedian = 77.0;
        EO_CHECK(notesOf(an::makeVariant(file, sha, 10, 1, o).bytes, 0)[0][2] == 73);
        o.genreMedian = 75.0;
        EO_CHECK(notesOf(an::makeVariant(file, sha, 10, 1, o).bytes, 0)[0][2] == 71);  // -0.5 -> -1
        o.genreMedian = 76.0;
        const auto still = an::makeVariant(file, sha, 10, 1, o);
        EO_CHECK(still.status == "ok" && !still.eligible && still.changedNotes == 0);
        o.genreMedian.reset();
        EO_CHECK(an::makeVariant(file, sha, 10, 1, o).status == "failed");
    }
    return 0;
}

int edges() {
    // A drum-only file has no lead lane.
    std::vector<PlantNote> drums;
    for (int b = 0; b < 8; ++b) drums.push_back({1, 9, static_cast<long long>(b) * kBar, 120, 36, 100});
    const auto d = smf(1, {"", "Drums"}, drums);
    EO_CHECK(an::makeVariant(d, mg::sha256Hex(d), 1, 1, {}).status == "no_lead");
    // A truncated file fails.
    auto t = smf(1, {"", "Lead", "Pad", "Drums"}, plantNotes(1, 2, 3));
    t.resize(t.size() / 2);
    EO_CHECK(an::makeVariant(t, mg::sha256Hex(t), 1, 1, {}).status == "failed");
    // A tie (two lanes, same median, same coverage) goes to the lower index.
    std::vector<PlantNote> tie;
    for (int b = 0; b < 8; ++b) {
        tie.push_back({1, 0, static_cast<long long>(b) * kBar, 960, 72, 90});
        tie.push_back({2, 2, static_cast<long long>(b) * kBar, 960, 72, 90});
    }
    const auto tf = smf(1, {"", "A", "B"}, tie);
    auto lane = an::leadLaneOfSmf(tf, {});
    EO_CHECK(lane && lane->chunk == 1 && lane->channel == 0);
    // A lane under 30% bar coverage is not a lead: one high note in bar 0 of 8 loses to the full-length pad.
    std::vector<PlantNote> sparse = {{1, 0, 0, 480, 100, 90}};
    for (int b = 0; b < 8; ++b) sparse.push_back({2, 1, static_cast<long long>(b) * kBar, kBar, 60, 90});
    lane = an::leadLaneOfSmf(smf(1, {"", "High", "Pad"}, sparse), {});
    EO_CHECK(lane && lane->chunk == 2 && lane->channel == 1);
    // A lead map names the lane.
    an::VariantOptions named;
    named.leadTrackName = "Pad";
    const auto f = smf(1, {"", "Lead", "Pad", "Drums"}, plantNotes(1, 2, 3));
    lane = an::leadLaneOfSmf(f, named);
    EO_CHECK(lane && lane->chunk == 2 && lane->channel == 1);
    named.leadTrackName = "Nope";
    EO_CHECK(an::makeVariant(f, mg::sha256Hex(f), 1, 1, named).status == "no_lead");
    // Draws: the same counter gives the same words; choice stays below k.
    an::CounterDraws a("x", 1, 1), b("x", 1, 1), c("x", 1, 2);
    EO_CHECK(a.word() == b.word() && a.word() != c.word());
    for (int i = 0; i < 1000; ++i) EO_CHECK(a.choice(7) < 7);
    EO_CHECK(an::parseEditOperator("C10") == 10 && !an::parseEditOperator("C11") && !an::parseEditOperator("c1"));
    return 0;
}

int format0() {
    // Format 0: lead, pad and drums are channels 0, 1 and 9 of the single chunk; the lead is one channel of it.
    const auto file = smf(0, {"Song"}, plantNotes(0, 0, 0));
    const std::string sha = mg::sha256Hex(file);
    an::VariantOptions opt;
    opt.genreMedian = 88.0;
    const auto c0 = an::makeVariant(file, sha, 0, 1, opt);
    EO_CHECK(c0.status == "ok" && c0.lane && c0.lane->chunk == 0 && c0.lane->channel == 0 && c0.lane->name == "Song ch1");
    const auto pad = notesOf(c0.bytes, 1), drums = notesOf(c0.bytes, 9);
    EO_CHECK(pad.size() == 24 && drums.size() == 8);
    for (int op = 1; op <= 10; ++op) {
        for (int seed = 1; seed <= 3; ++seed) {
            const auto v = an::makeVariant(file, sha, op, seed, opt);
            EO_CHECK(v.status == "ok" && (v.eligible || op == 2));  // C2 may draw the identity permutation
            EO_CHECK(notesOf(v.bytes, 1) == pad && notesOf(v.bytes, 9) == drums);
        }
    }
    return 0;
}

int table() {
    std::vector<an::VariantRow> rows(2);
    rows[0].sourceSha256 = "b";
    rows[1].sourceSha256 = "a";
    rows[1].op = 10;
    rows[1].result.status = "no_lead";
    rows[1].result.message = "tab\there";
    const std::string t = an::variantsTable(rows, std::nullopt);
    EO_CHECK(t.find("# mg.range_variants/1\n") == 0);
    EO_CHECK(t.find("# lead_rule: mg3706-highest-median-30pct-v1") != std::string::npos);
    EO_CHECK(t.find("b\tC0\t0\t\tok\t0\t0\t\t\n") != std::string::npos);
    EO_CHECK(t.find("a\tC10\t0\t\tno_lead\t0\t0\t\ttab here\n") != std::string::npos);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(edit_operators_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "operators") failed = operators();
    if (wanted == "edges") failed = edges();
    if (wanted == "format0") failed = format0();
    if (wanted == "table") failed = table();
    if (failed == 0) std::printf("edit_operators_check %s: OK\n", wanted.c_str());
    return failed;
}
