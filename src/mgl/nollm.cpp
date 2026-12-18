// MG-3674: the no-LLM conformance companion. See include/midigenesis/mgl/nollm.h and
// specs/3674-mg-3674-nollm-companion. No expected effect is stated anywhere in this file.
#include "midigenesis/mgl/nollm.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <set>
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_writer.h"

namespace mg::chart::nollm {
namespace {

// funk, industrial, min version, max version
DirectiveType row(const char* id, bool funk, bool ind, int lo, int hi, const char* form) {
    DirectiveType t;
    t.id = id;
    const std::string s(id);
    t.family = s.substr(0, s.find('.'));
    t.funk = funk;
    t.industrial = ind;
    t.minVersion = lo;
    t.maxVersion = hi;
    t.form = form;
    return t;
}

std::string pad4(int k) {
    char b[16];
    std::snprintf(b, sizeof b, "%04d", k);
    return b;
}

struct Rng {
    std::uint64_t state;
    std::uint64_t next() { return splitmix64(state); }
    int in(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint64_t>(hi - lo + 1)); }
};

}  // namespace

const std::vector<DirectiveType>& catalogue() {
    static const std::vector<DirectiveType> rows = {
        row("header.chart", true, true, 2, 3, "CHART <version>"),
        row("header.song", true, true, 1, 3, "SONG \"Fixture NNNN\""),
        row("header.tempo", true, true, 1, 3, "TEMPO {20|400|20..400}"),
        row("header.metre", true, true, 1, 3, "METRE {4/4|3/4|7/8}"),
        row("header.swing", true, false, 1, 3, "SWING {45|75|45..75}"),
        row("header.swing", false, true, 3, 3, "SWING {45|75|45..75}"),
        row("header.seed", true, true, 1, 3, "SEED <0..999999>"),
        row("header.key", true, true, 1, 3, "KEY <7 note names, rotated>"),
        row("header.part", false, true, 1, 3, "PART own1 notes program=33"),
        row("header.sound", true, true, 1, 3, "SOUND BASS {0|127|0..127} vol=.. pan=.."),
        row("header.layer", true, true, 1, 3, "LAYER <second> from BASS up=-12 in all"),
        row("pattern.pat", true, true, 1, 3, "PAT d KIT unit=1 / PAT b BASS unit=1 vel={-20..20} len=1"),
        row("pattern.pat_swing", true, false, 1, 3, "PAT sw BASS swing={45|75|45..75}"),
        row("pattern.pat_swing", false, true, 3, 3, "PAT sw BASS swing={45|75|45..75}"),
        row("pattern.pat_late", true, false, 1, 3, "PAT lt BASS late={-50|50|-50..50}"),
        row("pattern.pat_late", false, true, 3, 3, "PAT lt BASS late={-50|50|-50..50}"),
        row("pattern.drum_row", true, true, 1, 3, "kick X...x... / snare ....X... (one bar: 16, 12 or 14 steps)"),
        row("pattern.bar", true, true, 1, 3, "BAR 2"),
        row("pattern.clear", true, true, 1, 3, "CLEAR 2"),
        row("pattern.drop", true, true, 1, 3, "DROP snare"),
        row("pattern.bars", true, true, 1, 3, "BARS {1|64|1..64}"),
        row("pattern.pump", true, true, 1, 3, "PUMP {0|127|0..127}"),
        row("pattern.program", true, true, 1, 3, "PROGRAM 33"),
        row("pattern.grid", true, true, 1, 3, "G X-x-O-o-... : C2 (one bar)"),
        row("pattern.melody", true, true, 1, 3, "M @{1..127} C2 2 E2 2 G2 2 ... (one bar)"),
        row("pattern.stream", true, true, 1, 3, "S C2 D2 E2 F2 ... (one bar)"),
        row("pattern.exact", true, true, 1, 3, "N 1:2:C2:{1|127|1..127} 5:2:E2:90"),
        row("pattern.ring", true, true, 1, 3, "N 13:64:G1:80 (rings past the section end)"),
        row("pattern.bend", true, true, 1, 3, "BEND 1 0 2 4"),
        row("pattern.bend_place", true, true, 3, 3, "BEND 1:1 0 2 4"),
        row("pattern.dip", true, true, 1, 3, "DIP 1 20 4"),
        row("pattern.swell", true, true, 1, 3, "SWELL 1 40 100 8"),
        row("pattern.cc", true, true, 1, 3, "CC 74 1 0 127 8"),
        row("pattern.guitar_grid", true, true, 1, 3, "PAT g GTL / G X-x-O-.-... : E2 (one bar)"),
        row("pattern.anvil", false, true, 1, 3, "PAT a ANVIL / A A.a.f.... (one bar)"),
        row("pattern.copy", true, true, 1, 3, "PAT b2 = b"),
        row("section.section", true, true, 1, 3, "SECTION \"S1\" bars={1|200|1..200}"),
        row("section.use", true, true, 1, 3, "1 d"),
        row("section.use_flag", true, true, 1, 3, "1-<bars> b {loop|over|once}"),
        row("section.use_options", true, true, 1, 3, "1 b2 up={-12..12} vel={-20..20} fade=50>110 from=1 skip=<bars>"),
        row("section.mute", true, true, 1, 3, "1 mute HATS"),
        row("section.derive", true, true, 1, 3, "1 <second> from BASS up=-12"),
        row("section.tempo", true, true, 1, 3, "TEMPO 1 {20|400|20..400}"),
        row("section.tempo_ramp", true, true, 1, 3, "TEMPO 1 <a> > <b>"),
        row("section.metre", true, true, 1, 3, "METRE 1 {4/4|3/4|7/8}"),
        row("section.swing", true, false, 1, 3, "SWING {45|75|45..75}"),
        row("section.swing", false, true, 3, 3, "SWING {45|75|45..75}"),
        row("section.chords", true, true, 2, 3, "CHORDS 1 Cm7"),
        row("take.take", true, true, 1, 3, "TAKE KICK 0 {1|1440|..} 36 v {0|1320|..} 120 {0|127|..} v"),
        row("take.preserve", true, true, 1, 3, "TAKE GTL preserve 0 240 40 {1|127|1..127}"),
        row("take.order", true, true, 1, 3, "TAKE SNARE preserve order {1|128|1..128} <keys> 0 120 38 90"),
        row("take.empty", true, true, 3, 3, "TAKE <second> preserve empty"),
        row("take.overlap", false, false, 1, 3, "TAKE TOMS 0 480 45 90 240 480 45 90 (same pitch overlaps)"),
        row("other.unknown", false, false, 1, 3, "WOBBLE 1 (a word the grammar does not have)"),
    };
    return rows;
}

bool listed(const DirectiveType& t, bool funk, int version) {
    return (funk ? t.funk : t.industrial) && version >= t.minVersion && version <= t.maxVersion;
}

std::string generatorDescription() {
    std::string s = std::string(kGeneratorId) + " " + std::to_string(kGeneratorVersion) + "\n";
    s += "pairs: chart k takes (k-1) mod 6 of funk 1, funk 2, funk 3, industrial 1, industrial 2, industrial 3\n";
    s += "seed: chart seed = splitmix64(set seed + k); values from one splitmix64 stream per chart\n";
    s += "boundary: value b = ((k-1) div 6) mod 3 gives min, max or a seeded middle value\n";
    s += "off-catalogue: charts with ((k-1) div 6) odd also write every type not listed for the pair (never\n"
         "header.chart), in_place false; the other charts write only listed types\n";
    s += "bars: header METRE sets one bar of 16, 12 or 14 steps; rows, grids, melodies and streams fill one bar\n";
    s += "takes: section 1 takes stay inside its first 1440 ticks\n";
    s += "edits: 0..5 per chart; class repitch|add|remove|replace|empty; section 1..2; lane BASS|GTL|<second>\n";
    s += "second lane: funk SYNB, industrial SUB\n";
    for (const auto& t : catalogue())
        s += t.id + " funk=" + (t.funk ? "1" : "0") + " industrial=" + (t.industrial ? "1" : "0") + " v" +
             std::to_string(t.minVersion) + ".." + std::to_string(t.maxVersion) + " | " + t.form + "\n";
    return s;
}

std::string generatorSha256() { return sha256Hex(generatorDescription()); }

namespace {

struct Writer {
    bool funk;
    int version, b;
    Rng& rng;
    std::set<std::string> write;  // ids to write in this chart
    std::set<std::string> listedHere;
    std::vector<std::string> lines;
    JsonArray directives;

    int val(int lo, int hi) { return b == 0 ? lo : b == 1 ? hi : rng.in(lo, hi); }
    bool want(const std::string& id) const { return write.count(id) != 0; }
    // Adds the lines of one directive (when it is written) and records it with its first line.
    void put(const std::string& id, const std::vector<std::string>& ls) {
        if (!want(id)) return;
        JsonObject d;
        d["n"] = static_cast<std::int64_t>(directives.size() + 1);
        d["id"] = id;
        d["family"] = id.substr(0, id.find('.'));
        d["line"] = static_cast<std::int64_t>(lines.size() + 1);
        d["lines"] = static_cast<std::int64_t>(ls.size());
        d["in_place"] = listedHere.count(id) != 0;
        directives.push_back(Json(std::move(d)));
        for (const auto& l : ls) lines.push_back(l);
    }
    void raw(const std::string& l) { lines.push_back(l); }
};

const char* kMetres[] = {"4/4", "3/4", "7/8"};
const char* kKeys[] = {"C", "D", "E", "F", "G", "A", "B"};

std::string chartText(Writer& w, int k, const std::string& second) {
    const std::string bars = std::to_string(w.val(1, 200));
    const auto v = [&](int lo, int hi) { return std::to_string(w.val(lo, hi)); };
    if (w.version >= 2) w.put("header.chart", {"CHART " + std::to_string(w.version)});
    w.put("header.song", {"SONG \"Fixture " + pad4(k) + "\""});
    w.put("header.tempo", {"TEMPO " + v(20, 400)});
    const int metre = w.rng.in(0, 2);
    const int steps = metre == 0 ? 16 : metre == 1 ? 12 : 14;
    const auto fill = [&](const std::string& unit) {
        std::string r;
        while (static_cast<int>(r.size()) < steps) r += unit;
        return r.substr(0, static_cast<std::size_t>(steps));
    };
    const auto names = [&](int count) {
        static const char* ns[] = {"C2", "D2", "E2", "F2", "G2", "A2", "B2"};
        std::string r;
        for (int i = 0; i < count; ++i) r += std::string(i ? " " : "") + ns[i % 7];
        return r;
    };
    w.put("header.metre", {std::string("METRE ") + kMetres[metre]});
    w.put("header.swing", {"SWING " + v(45, 75)});
    w.put("header.seed", {"SEED " + std::to_string(w.rng.in(0, 999999))});
    {
        const int r = w.rng.in(0, 6);
        std::string key = "KEY";
        for (int i = 0; i < 7; ++i) key += std::string(" ") + kKeys[(r + i) % 7];
        w.put("header.key", {key});
    }
    w.put("header.part", {"PART own1 notes program=33"});
    w.put("header.sound", {"SOUND BASS " + v(0, 127) + " vol=" + v(0, 127) + " pan=" + v(0, 127)});
    w.put("header.layer", {"LAYER " + second + " from BASS up=-12 in all"});
    w.put("other.unknown", {"WOBBLE 1"});
    // drums
    w.put("pattern.pat", {"PAT d KIT unit=1"});
    w.put("pattern.drum_row", {"kick " + fill("X...x..."), "snare " + fill("....X...")});
    w.put("pattern.bar", {"BAR 2"});
    if (w.want("pattern.bar")) w.raw("kick " + fill("X......."));
    w.put("pattern.clear", {"CLEAR 2"});
    w.put("pattern.drop", {"DROP snare"});
    w.put("pattern.pump", {"PUMP " + v(0, 127)});
    w.put("pattern.program", {"PROGRAM 33"});
    w.put("pattern.bars", {"BARS " + v(1, 64)});
    // notes
    w.put("pattern.pat", {"PAT b BASS unit=1 vel=" + std::to_string(w.rng.in(-20, 20)) + " len=1"});
    w.put("pattern.grid", {"G " + fill("X-x-O-o-") + " : C2"});
    {
        std::string m = "M @" + v(1, 127);
        for (int i = 0; i < steps / 2; ++i) m += std::string(" ") + (i % 2 ? "E2" : "C2") + " 2";
        w.put("pattern.melody", {m});
    }
    w.put("pattern.stream", {"S " + names(steps)});
    w.put("pattern.exact", {"N 1:2:C2:" + v(1, 127) + " 5:2:E2:90"});
    w.put("pattern.ring", {"N 13:64:G1:80"});
    w.put("pattern.bend", {"BEND 1 0 2 4"});
    w.put("pattern.bend_place", {"BEND 1:1 0 2 4"});
    w.put("pattern.dip", {"DIP 1 20 4"});
    w.put("pattern.swell", {"SWELL 1 40 100 8"});
    w.put("pattern.cc", {"CC 74 1 0 127 8"});
    w.put("pattern.pat_swing", {"PAT sw BASS swing=" + v(45, 75), "N 1:1:C2:90"});
    w.put("pattern.pat_late", {"PAT lt BASS late=" + v(-50, 50), "N 1:1:C2:90"});
    w.put("pattern.guitar_grid", {"PAT g GTL", "G " + fill("X-x-O-.-") + " : E2"});
    w.put("pattern.anvil", {"PAT a ANVIL", "A " + fill("A.a.f.")});
    w.put("pattern.copy", {"PAT b2 = b"});
    // section 1
    w.put("section.section", {"SECTION \"S1\" bars=" + bars});
    w.put("section.use", {"1 d"});
    {
        static const char* flags[] = {"loop", "over", "once"};
        w.put("section.use_flag", {"1-" + bars + " b " + flags[w.rng.in(0, 2)]});
    }
    {   // draw order fixed (MSVC's, right operand first) so every compiler gives the pinned bytes
        const int vel = w.rng.in(-20, 20);
        const int up = w.rng.in(-12, 12);
        w.put("section.use_options", {"1 b2 up=" + std::to_string(up) + " vel=" + std::to_string(vel) +
                                      " fade=50>110 from=1 skip=" + bars});
    }
    if (w.want("pattern.guitar_grid")) w.raw("1 g");
    if (w.want("pattern.anvil")) w.raw("1 a");
    w.put("section.mute", {"1 mute HATS"});
    w.put("section.derive", {"1 " + second + " from BASS up=-12"});
    w.put("section.tempo", {"TEMPO 1 " + v(20, 400)});
    {   // fixed draw order, as above
        const int to = w.rng.in(20, 400);
        const int from = w.rng.in(20, 400);
        w.put("section.tempo_ramp", {"TEMPO 1 " + std::to_string(from) + " > " + std::to_string(to)});
    }
    w.put("section.metre", {std::string("METRE 1 ") + kMetres[metre]});
    w.put("section.swing", {"SWING " + v(45, 75)});
    w.put("section.chords", {"CHORDS 1 Cm7"});
    w.put("take.take", {"TAKE KICK 0 " + v(1, 1440) + " 36 " + v(1, 127) + " " + v(0, 1320) +
                        " 120 " + v(0, 127) + " " + v(1, 127)});
    w.put("take.preserve", {"TAKE GTL preserve 0 240 40 " + v(1, 127)});
    {
        const int count = w.val(1, 128);
        std::vector<int> keys(128);
        for (int i = 0; i < 128; ++i) keys[static_cast<std::size_t>(i)] = i;
        for (int i = 127; i > 0; --i) std::swap(keys[static_cast<std::size_t>(i)], keys[static_cast<std::size_t>(w.rng.in(0, i))]);
        std::string l = "TAKE SNARE preserve order " + std::to_string(count);
        for (int i = 0; i < count; ++i) l += " " + std::to_string(keys[static_cast<std::size_t>(i)]);
        w.put("take.order", {l + " 0 120 38 90"});
    }
    w.put("take.empty", {"TAKE " + second + " preserve empty"});
    w.put("take.overlap", {"TAKE TOMS 0 480 45 90 240 480 45 90"});
    // section 2: plain, so section-2 edits have notes and the ringing note is locked at its edge
    w.raw("SECTION \"S2\" bars=2");
    w.raw("1-2 b");
    if (w.want("pattern.guitar_grid")) w.raw("1 g");
    w.raw("END OF SONG");
    std::string text;
    for (const auto& l : w.lines) text += l + "\n";
    return text;
}

Json editPlans(Rng& rng, const std::string& second) {
    static const char* classes[] = {"repitch", "add", "remove", "replace", "empty"};
    const std::string lanes[] = {"BASS", "GTL", second};
    JsonArray out;
    const int n = rng.in(0, 5);
    for (int i = 1; i <= n; ++i) {
        JsonObject e;
        const std::string cls = classes[rng.in(0, 4)];
        e["n"] = static_cast<std::int64_t>(i);
        e["class"] = cls;
        e["section"] = static_cast<std::int64_t>(rng.in(1, 2));
        e["lane"] = lanes[rng.in(0, 2)];
        JsonObject p;
        if (cls == "repitch") {
            p["note"] = static_cast<std::int64_t>(rng.in(1, 8));
            int d = rng.in(-12, 11);
            p["semitones"] = static_cast<std::int64_t>(d >= 0 ? d + 1 : d);
        } else if (cls == "remove") {
            p["note"] = static_cast<std::int64_t>(rng.in(1, 8));
        } else if (cls == "add" || cls == "replace") {
            JsonArray notes;
            const int m = cls == "add" ? 1 : rng.in(1, 4);
            for (int j = 0; j < m; ++j)
                notes.push_back(Json(JsonObject{{"start", static_cast<std::int64_t>(rng.in(0, 1919))},
                                                {"duration", static_cast<std::int64_t>(rng.in(1, 480))},
                                                {"pitch", static_cast<std::int64_t>(rng.in(24, 96))},
                                                {"velocity", static_cast<std::int64_t>(rng.in(1, 127))}}));
            p["notes"] = Json(std::move(notes));
        }
        e["params"] = Json(std::move(p));
        out.push_back(Json(std::move(e)));
    }
    return Json(std::move(out));
}

}  // namespace

Result<FixtureSet> generateFixtures(std::uint64_t seed, int count) {
    if (count < 1 || count > kMaxCount)
        return Result<FixtureSet>::fail("nollm.count", "count must be 1 to " + std::to_string(kMaxCount));
    FixtureSet set;
    JsonArray charts, cat;
    for (const auto& t : catalogue())
        cat.push_back(Json(JsonObject{{"id", t.id}, {"family", t.family}, {"funk", t.funk}, {"industrial", t.industrial},
                                      {"min_version", static_cast<std::int64_t>(t.minVersion)},
                                      {"max_version", static_cast<std::int64_t>(t.maxVersion)}, {"form", t.form}}));
    for (int k = 1; k <= count; ++k) {
        const int pair = (k - 1) % 6;
        const bool funk = pair < 3;
        const int version = pair % 3 + 1;
        std::uint64_t s = seed + static_cast<std::uint64_t>(k);
        const std::uint64_t chartSeed = splitmix64(s);
        Rng rng{chartSeed};
        Writer w{funk, version, ((k - 1) / 6) % 3, rng, {}, {}, {}, {}};
        std::vector<std::string> off;  // unlisted for this pair, in catalogue order, ids unique
        for (const auto& t : catalogue()) {
            if (listed(t, funk, version)) w.listedHere.insert(t.id);
        }
        for (const auto& t : catalogue())
            if (!w.listedHere.count(t.id) && t.id != "header.chart" &&
                std::find(off.begin(), off.end(), t.id) == off.end())
                off.push_back(t.id);
        w.write = w.listedHere;
        if (((k - 1) / 6) % 2 == 1)
            for (const auto& id : off) w.write.insert(id);
        const std::string second = funk ? "SYNB" : "SUB";
        FixtureChart c;
        c.fixture = "F" + pad4(k);
        c.file = c.fixture + ".chart";
        c.text = chartText(w, k, second);
        Json edits = editPlans(rng, second);
        charts.push_back(Json(JsonObject{{"fixture", c.fixture}, {"chart_seed", std::to_string(chartSeed)}, {"file", c.file},
                                         {"sha256", sha256Hex(c.text)},
                                         {"bytes", static_cast<std::int64_t>(c.text.size())},
                                         {"dialect", funk ? "funk" : "industrial"},
                                         {"version", static_cast<std::int64_t>(version)},
                                         {"directives", Json(std::move(w.directives))}, {"edits", std::move(edits)}}));
        set.charts.push_back(std::move(c));
    }
    set.manifest = Json(JsonObject{
        {"schema", kFixturesSchema},
        {"generator", Json(JsonObject{{"id", kGeneratorId}, {"version", static_cast<std::int64_t>(kGeneratorVersion)},
                                      {"sha256", generatorSha256()}})},
        {"seed", std::to_string(seed)},
        {"count", static_cast<std::int64_t>(count)},
        {"catalogue", Json(std::move(cat))},
        {"charts", Json(std::move(charts))}});
    return set;
}

std::string takeBoundsDescription() {
    return "class take_bounds: funk, CHART 3, 4/4, SECTION S1 bars=1 (1920 ticks), PAT b BASS N 1:2:C2:90, then one\n"
           "TAKE KICK start duration pitch velocity; plain values 0 120 36 100; one field per case:\n"
           "start -1 0 1 1918 1919 1920 1921 99999999 100000000 100000001\n"
           "duration 0 1 2 1919 1920 1921 99999999 100000000 100000001\n"
           "pitch -1 0 127 128\n"
           "velocity 0 1 127 128\n"
           "section_end start 1919 with duration 1, then 2\n";
}

Result<FixtureSet> generateTakeBounds(std::uint64_t seed, int count) {
    struct Case {
        std::string field;
        std::int64_t value, start, duration, pitch, velocity;
    };
    std::vector<Case> cases;
    for (std::int64_t v : {-1LL, 0LL, 1LL, 1918LL, 1919LL, 1920LL, 1921LL, 99999999LL, 100000000LL, 100000001LL})
        cases.push_back({"start", v, v, 120, 36, 100});
    for (std::int64_t v : {0LL, 1LL, 2LL, 1919LL, 1920LL, 1921LL, 99999999LL, 100000000LL, 100000001LL})
        cases.push_back({"duration", v, 0, v, 36, 100});
    for (std::int64_t v : {-1LL, 0LL, 127LL, 128LL}) cases.push_back({"pitch", v, 0, 120, v, 100});
    for (std::int64_t v : {0LL, 1LL, 127LL, 128LL}) cases.push_back({"velocity", v, 0, 120, 36, v});
    for (std::int64_t v : {1LL, 2LL}) cases.push_back({"section_end_duration", v, 1919, v, 36, 100});
    if (count < 1 || count > static_cast<int>(cases.size()))
        return Result<FixtureSet>::fail("nollm.count", "count must be 1 to " + std::to_string(cases.size()) + " for take-bounds");
    FixtureSet set;
    JsonArray charts;
    for (int k = 1; k <= count; ++k) {
        const auto& c = cases[static_cast<std::size_t>(k - 1)];
        FixtureChart f;
        f.fixture = "T" + pad4(k);
        f.file = f.fixture + ".chart";
        f.text = "CHART 3\nSONG \"Fixture " + f.fixture + "\"\nTEMPO 120\nMETRE 4/4\nKEY C D E F G A B\n"
                 "PAT b BASS unit=1 len=1\nN 1:2:C2:90\nSECTION \"S1\" bars=1\n1 b\nTAKE KICK " +
                 std::to_string(c.start) + " " + std::to_string(c.duration) + " " + std::to_string(c.pitch) + " " +
                 std::to_string(c.velocity) + "\nEND OF SONG\n";
        JsonArray directives;
        directives.push_back(Json(JsonObject{{"n", static_cast<std::int64_t>(1)}, {"id", "take.take"}, {"family", "take"},
                                             {"line", static_cast<std::int64_t>(10)}, {"lines", static_cast<std::int64_t>(1)},
                                             {"in_place", true}}));
        charts.push_back(Json(JsonObject{{"fixture", f.fixture}, {"class", "take_bounds"}, {"file", f.file},
                                         {"case", Json(JsonObject{{"field", c.field}, {"value", c.value}})},
                                         {"sha256", sha256Hex(f.text)}, {"bytes", static_cast<std::int64_t>(f.text.size())},
                                         {"dialect", "funk"}, {"version", static_cast<std::int64_t>(3)},
                                         {"directives", Json(std::move(directives))}, {"edits", Json(JsonArray{})}}));
        set.charts.push_back(std::move(f));
    }
    set.manifest = Json(JsonObject{
        {"schema", kFixturesSchema},
        {"class", "take_bounds"},
        {"generator", Json(JsonObject{{"id", kGeneratorId}, {"version", static_cast<std::int64_t>(kGeneratorVersion)},
                                      {"sha256", sha256Hex(generatorDescription() + takeBoundsDescription())}})},
        {"seed", std::to_string(seed)},
        {"count", static_cast<std::int64_t>(count)},
        {"charts", Json(std::move(charts))}});
    return set;
}

namespace {

bool hex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

Json failJson(const Error& e) { return Json(JsonObject{{"code", e.code}, {"message", e.message}}); }

// Applies one plan to the extracted notes. The plan's note index k maps to ((k-1) mod n)+1.
void applyPlan(const Json& plan, Json& req) {
    const std::string cls = plan["class"].asString();
    JsonArray notes = req["notes"].asArray();
    const auto& p = plan["params"];
    const auto pick = [&]() {
        const auto n = static_cast<std::int64_t>(notes.size());
        return static_cast<std::size_t>((p["note"].asInt() - 1) % n);
    };
    if (cls == "repitch") {
        auto& note = notes[pick()];
        const auto pitch = std::clamp<std::int64_t>(note["pitch"].asInt() + p["semitones"].asInt(), 0, 127);
        note["pitch"] = pitch;
    } else if (cls == "remove") {
        notes.erase(notes.begin() + static_cast<std::ptrdiff_t>(pick()));
    } else if (cls == "add") {
        for (const auto& n : p["notes"].asArray()) notes.push_back(n);
    } else if (cls == "replace") {
        notes = p["notes"].asArray();
    } else if (cls == "empty") {
        notes.clear();
        req["empty"] = true;
    }
    req["notes"] = Json(std::move(notes));
}

}  // namespace

Result<RunOutput> runFixtures(const Json& manifest, const std::map<std::string, std::string>& charts,
                              const std::string& outcomesSha256, const std::string& manifestSha256,
                              const std::string& engine) {
    using R = Result<RunOutput>;
    if (!hex64(outcomesSha256))
        return R::fail("nollm.outcomes_hash", "Give research's posted sha256 of its frozen expected outcomes (64 lower-case hex)");
    if (!manifest.isObject() || manifest["schema"].asString() != kFixturesSchema || !manifest["charts"].isArray())
        return R::fail("nollm.manifest", std::string("Expected a ") + kFixturesSchema + " manifest");
    for (const auto& c : manifest["charts"].asArray()) {
        if (!c.isObject() || !c["file"].isString() || !c["sha256"].isString() || !dialectFromName(c["dialect"].asString()) ||
            !c["edits"].isArray())
            return R::fail("nollm.manifest", "A chart entry lacks file, sha256, dialect or edits");
        const auto it = charts.find(c["file"].asString());
        if (it == charts.end()) return R::fail("nollm.fixture_digest", c["file"].asString() + " is missing");
        if (sha256Hex(it->second) != c["sha256"].asString())
            return R::fail("nollm.fixture_digest", c["file"].asString() + " does not match its sha256");
    }
    RunOutput out;
    JsonArray rows;
    for (const auto& c : manifest["charts"].asArray()) {
        const std::string fixture = c["fixture"].asString();
        const std::string& text = charts.at(c["file"].asString());
        const Dialect dialect = *dialectFromName(c["dialect"].asString());
        JsonObject r;
        r["fixture"] = fixture;
        r["chart_sha256"] = c["sha256"];
        r["check"] = checkJson(checkChart(text, dialect));
        const auto built = compileChart(text, dialect);
        if (!built) {
            r["build"] = failJson(built.error());
        } else {
            const auto& smf = built.value().smf;
            const std::string bytes(smf.begin(), smf.end());
            JsonObject b{{"smf_sha256", sha256Hex(bytes)}, {"smf_bytes", static_cast<std::int64_t>(bytes.size())}};
            if (!bytes.empty()) {
                b["file"] = "midi/" + fixture + ".mid";
                out.files.emplace_back("midi/" + fixture + ".mid", bytes);
            }
            r["build"] = Json(std::move(b));
        }
        JsonArray edits;
        for (const auto& plan : c["edits"].asArray()) {
            JsonObject e{{"n", plan["n"]}, {"class", plan["class"]}};
            const auto ex = extractChart(Json(JsonObject{{"dialect", c["dialect"]}, {"lane", plan["lane"]}, {"source", text},
                                                         {"section", plan["section"]}, {"boundary_policy", "preserve"}}));
            if (!ex) {
                e["extract"] = failJson(ex.error());
                e["write"] = kNoReport;
            } else {
                Json req = ex.value()["request"];
                e["extract"] = Json(JsonObject{{"notes", static_cast<std::int64_t>(req["notes"].size())},
                                               {"locked_notes", static_cast<std::int64_t>(req["locked_notes"].size())}});
                applyPlan(plan, req);
                req["source"] = text;
                const auto wr = writeChart(req);
                if (!wr) {
                    e["write"] = failJson(wr.error());
                } else {
                    const std::string src = wr.value()["source"].asString();
                    const std::string file = "edits/" + fixture + "-e" + std::to_string(plan["n"].asInt()) + ".chart";
                    e["write"] = Json(JsonObject{{"chart_sha256", sha256Hex(src)}, {"file", file},
                                                 {"note_count", wr.value()["note_count"]}});
                    out.files.emplace_back(file, src);
                }
            }
            edits.push_back(Json(std::move(e)));
        }
        r["edits"] = Json(std::move(edits));
        rows.push_back(Json(std::move(r)));
    }
    out.run = Json(JsonObject{{"schema", kRunSchema},
                              {"outcomes_sha256", outcomesSha256},
                              {"manifest_sha256", manifestSha256},
                              {"generator_sha256", manifest["generator"]["sha256"]},
                              {"engine", engine},
                              {"note_index_rule", kNoteIndexRule},
                              {"rows", Json(std::move(rows))}});
    return out;
}

const std::vector<std::string>& forbiddenKeys() {
    static const std::vector<std::string> keys = {"expected", "expect", "expectation", "verdict", "pass", "fail",
                                                  "outcome", "should", "correct", "grade", "score"};
    return keys;
}

std::optional<std::string> findForbiddenKey(const Json& value) {
    if (value.isObject()) {
        for (const auto& [k, v] : value.asObject()) {
            if (std::find(forbiddenKeys().begin(), forbiddenKeys().end(), k) != forbiddenKeys().end()) return k;
            if (auto f = findForbiddenKey(v)) return f;
        }
    } else if (value.isArray()) {
        for (const auto& v : value.asArray())
            if (auto f = findForbiddenKey(v)) return f;
    }
    return std::nullopt;
}

}  // namespace mg::chart::nollm
