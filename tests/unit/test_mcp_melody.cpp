// MG-189 melody tools. Acceptance: exact spans, pitch range and deterministic seed. The span oracle is recomputed here from the
// request (bar length = numerator * 1920 / denominator ticks at PPQ 480) and every returned note is checked against it and
// against the register, for every read-only tool over several seeds, meters, start bars and registers. melody.apply_motif creates
// workspace candidates only through MGL replace_motif transactions (locks and base revision enforced).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

#include "../support/mcp_test_support.h"
#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

#include <algorithm>
#include <map>

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

struct Setting { int num, den, startBar, bars, low, high; };
const Setting kSettings[] = {{4, 4, 1, 2, 60, 84}, {3, 4, 3, 4, 55, 79}, {6, 8, 5, 2, 60, 71}};

std::int64_t barTicks(const Setting& s) { return static_cast<std::int64_t>(s.num) * 1920 / s.den; }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

Json base(const Setting& s, int seed, bool withBars = true) {
    Json a = args({{"meter", args({{"numerator", Json(s.num)}, {"denominator", Json(s.den)}})}, {"start_bar", Json(s.startBar)},
                   {"low", Json(s.low)}, {"high", Json(s.high)}, {"seed", Json(seed)}, {"key", args({{"tonic", Json("D")}, {"scale", Json("minor")}})},
                   {"chords", Json(JsonArray{Json("Dm"), Json("Bb"), Json("F"), Json("C")})}});
    if (withBars) a["bars"] = Json(s.bars);
    return a;
}

// Independent span/register oracle; returns the number of notes checked.
std::size_t checkSpan(const mgtest::ToolCall& r, const Setting& s, int bars, const char* what) {
    if (r.isError) {
        QTest::qFail((std::string(what) + ": " + r.text).c_str(), __FILE__, __LINE__);
        return 0;
    }
    const std::int64_t t0 = (s.startBar - 1) * barTicks(s), t1 = t0 + bars * barTicks(s);
    std::size_t n = 0;
    for (const auto& x : r.structured["notes"].asArray()) {
        const std::int64_t st = x["start"].asInt(), en = x["end"].asInt(), p = x["pitch"].asInt();
        if (st < t0 || en > t1 || en <= st || p < s.low || p > s.high || en != st + x["duration"].asInt()) {
            QTest::qFail((std::string(what) + ": note outside span/register " + x.dump() + " span " + std::to_string(t0) + ".." + std::to_string(t1)).c_str(),
                         __FILE__, __LINE__);
            return 0;
        }
        ++n;
    }
    if (r.structured["span"]["start_tick"].asInt() != t0 || r.structured["span"]["end_tick"].asInt() != t1)
        QTest::qFail((std::string(what) + ": reported span differs " + r.structured["span"].dump()).c_str(), __FILE__, __LINE__);
    return n;
}

Json lineIn(const Setting& s) {  // one note per beat across the span, inside the register
    JsonArray notes;
    const std::int64_t beat = 1920 / s.den, t0 = (s.startBar - 1) * barTicks(s);
    for (std::int64_t t = t0, i = 0; t < t0 + s.bars * barTicks(s); t += beat, ++i)
        notes.push_back(args({{"start", Json(t)}, {"duration", Json(beat)}, {"pitch", Json(s.low + 2 + (i % 5))}, {"velocity", Json(90)}}));
    return Json(std::move(notes));
}

const char* kThemePlan = R"(MGL 1
COMPOSITION "Theme study"
TEMPO 120
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
HARMONY { Dm | Bb | F | C }
THEME MAIN { MOTIF D5 F5 A5 G5; RHYTHM 1/4 1/8 1/8 1/2 }
TRACK MEL { ROLE lead; THEME MAIN }
)";

const char* kTools[] = {"melody.motif", "melody.phrase", "melody.constrained", "melody.vary", "melody.counterpoint"};

mgtest::ToolCall run(mgtest::McpWorkspaceFixture& f, const char* tool, const Setting& s, int seed, int& bars) {
    const std::string t = tool;
    bars = s.bars;
    if (t == "melody.motif") return f.call(tool, with(base(s, seed), {{"length", Json(6)}}));
    if (t == "melody.phrase") return f.call(tool, with(base(s, seed, false), {{"bars_each", Json(s.bars / 2)}, {"type", Json("antecedent_consequent")}}));
    if (t == "melody.constrained") return f.call(tool, with(base(s, seed), {{"notes_per_beat", Json(2)}, {"max_leap", Json(5)}}));
    if (t == "melody.vary") return f.call(tool, with(base(s, seed), {{"notes", lineIn(s)}, {"ornament", Json(0.6)}, {"octave", Json(0.5)}}));
    // counterpoint: one cantus note per bar, counter voice in the setting's register, cantus below it
    bars = 4;
    Json a = base(s, seed, false);
    a.mutObject().erase("chords");
    a["cantus"] = Json(JsonArray{Json(s.low - 12), Json(s.low - 10), Json(s.low - 9), Json(s.low - 12)});
    return f.call(tool, a);
}

}  // namespace

class TestMcpMelody : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void exactSpansAndRange();
    void deterministicSeeds();
    void constrainedRules();
    void constrainedAnchors();
    void counterpointRules();
    void counterpointRejects();
    void counterpointShowRules();
    void narrowRegisterReportsDrops();
    void inputRefusals();
    void varyRelation();
    void motifFeedsApplyMotif();
    void applyMotifRefusals();
    void phraseCadenceOnChord();
};

void TestMcpMelody::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : kTools) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QCOMPARE(t->capabilities, std::vector<std::string>{"catalog.read"});
    }
    const auto* a = reg.find("melody.apply_motif");
    QVERIFY(a);
    QCOMPARE(a->sideEffect, mcp::SideEffect::CandidateWrite);
}

void TestMcpMelody::exactSpansAndRange() {
    mgtest::McpWorkspaceFixture f({});
    std::size_t total = 0, runs = 0;
    for (const char* tool : kTools)
        for (const auto& s : kSettings)
            for (int seed = 1; seed <= 5; ++seed) {
                int bars = 0;
                auto r = run(f, tool, s, seed, bars);
                total += checkSpan(r, s, bars, tool);
                QVERIFY(r.bytes <= mcp::kMaxToolResultBytes);
                QVERIFY(r.structured["adjustments"].isObject());
                ++runs;
            }
    QCOMPARE(runs, std::size_t{75});
    QVERIFY(total > 300);
    qInfo("%zu notes in 75 runs all inside their span and register", total);
}

void TestMcpMelody::deterministicSeeds() {
    mgtest::McpWorkspaceFixture f({});
    for (const char* tool : kTools) {
        int bars = 0;
        auto a = run(f, tool, kSettings[0], 7, bars), b = run(f, tool, kSettings[0], 7, bars);
        QCOMPARE(a.structured.dump(), b.structured.dump());
        QCOMPARE(a.structured["provenance"]["seed"].asInt(), std::int64_t{7});
        bool differs = false;
        for (int seed = 1; seed <= 5 && !differs; ++seed) {
            auto x = run(f, tool, kSettings[0], seed, bars), y = run(f, tool, kSettings[0], seed + 50, bars);
            differs = x.structured["notes"].dump() != y.structured["notes"].dump();
        }
        QVERIFY2(differs, tool);
    }
}

void TestMcpMelody::constrainedRules() {
    mgtest::McpWorkspaceFixture f({});
    for (const auto& s : kSettings)
        for (int seed = 1; seed <= 5; ++seed)
            for (const char* end : {"D", "A"}) {
                auto r = f.call("melody.constrained", with(base(s, seed), {{"max_leap", Json(4)}, {"end_pitch_class", Json(end)}}));
                QVERIFY2(!r.isError, r.text.c_str());
                const auto& n = r.structured["notes"].asArray();
                QVERIFY(n.size() >= 2);
                for (std::size_t i = 1; i < n.size(); ++i) QVERIFY(std::llabs(n[i]["pitch"].asInt() - n[i - 1]["pitch"].asInt()) <= 4);
                QCOMPARE(n.back()["pitch"].asInt() % 12, std::int64_t{std::string(end) == "D" ? 2 : 9});
                QCOMPARE(r.structured["adjustments"]["folded"].asInt() + r.structured["adjustments"]["dropped"].asInt(), std::int64_t{0});
            }
}

// MG-1537: melody.constrained keeps anchor notes exactly (start, duration, pitch, velocity) inside the span; an anchor
// outside the span is refused. Written and compiled, not run (owner direction 2026-12-12).
void TestMcpMelody::constrainedAnchors() {
    mgtest::McpWorkspaceFixture f({});
    const Setting& s = kSettings[0];  // 4/4, bars 1-2, register 60-84
    const std::int64_t t0 = (s.startBar - 1) * barTicks(s);
    auto anchor = [](std::int64_t start, std::int64_t dur, int pitch, int vel) {
        return args({{"start", Json(start)}, {"duration", Json(dur)}, {"pitch", Json(pitch)}, {"velocity", Json(vel)}});
    };
    const Json anchors(JsonArray{anchor(t0 + 480, 480, 65, 100), anchor(t0 + 1920, 960, 69, 110)});
    for (int seed = 1; seed <= 3; ++seed) {
        auto r = f.call("melody.constrained", with(base(s, seed), {{"max_leap", Json(7)}, {"anchors", anchors}}));
        QVERIFY2(!r.isError, r.text.c_str());
        QVERIFY(checkSpan(r, s, s.bars, "anchored") > 2);
        const auto& n = r.structured["notes"].asArray();
        for (const auto& want : anchors.asArray()) {
            bool kept = false;
            for (const auto& x : n)
                kept = kept || (x["start"].asInt() == want["start"].asInt() && x["duration"].asInt() == want["duration"].asInt() &&
                                x["pitch"].asInt() == want["pitch"].asInt() && x["velocity"].asInt() == want["velocity"].asInt());
            QVERIFY2(kept, want.dump().c_str());
        }
        for (std::size_t i = 1; i < n.size(); ++i) QVERIFY(std::llabs(n[i]["pitch"].asInt() - n[i - 1]["pitch"].asInt()) <= 7);
    }
    auto outside = f.call("melody.constrained", with(base(s, 1), {{"anchors", Json(JsonArray{anchor(t0 + 2 * barTicks(s), 480, 65, 100)})}}));
    QVERIFY(outside.isError && outside.text.find("mcp.melody.span") != std::string::npos);
    // An option the anchored search does not use is refused, never ignored (lead 2026-12-12).
    auto conflict = f.call("melody.constrained", with(base(s, 1), {{"anchors", Json(JsonArray{anchor(t0, 480, 65, 100)})},
                                                                   {"end_pitch_class", Json("D")}}));
    QVERIFY(conflict.isError && conflict.text.find("mcp.melody.anchors_conflict") != std::string::npos);
}

void TestMcpMelody::counterpointRules() {
    mgtest::McpWorkspaceFixture f({});
    const Json cantus(JsonArray{Json(50), Json(53), Json(52), Json(50), Json(55), Json(53), Json(52), Json(50)});  // D minor line
    for (int seed = 1; seed <= 5; ++seed) {
        auto r = f.call("melody.counterpoint", args({{"cantus", cantus}, {"key", args({{"tonic", Json("D")}, {"scale", Json("minor")}})},
                                                     {"low", Json(57)}, {"high", Json(76)}, {"seed", Json(seed)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        QCOMPARE(r.structured["counter"].size(), std::size_t{8});
        QCOMPARE(r.structured["violations"].size(), std::size_t{0});
        QCOMPARE(r.structured["notes"].size(), std::size_t{8});
        QCOMPARE(r.structured["cantus_notes"].size(), std::size_t{8});
        for (std::size_t i = 0; i < 8; ++i) {
            const auto c = r.structured["counter"].asArray()[i].asInt();
            QVERIFY(c >= 57 && c <= 76);
            QVERIFY(c > cantus.asArray()[i].asInt());  // above
            QCOMPARE(r.structured["notes"].asArray()[i]["bar"].asInt(), static_cast<std::int64_t>(i + 1));
        }
    }
    // only the upper voice is written (theory library); asking for a lower voice is refused by the schema
    auto below = f.call("melody.counterpoint", args({{"cantus", cantus}, {"above", Json(false)}, {"seed", Json(1)}}));
    QVERIFY(below.isError && below.text.find("invalid arguments") != std::string::npos);
    // no counterpoint fits a register of a few semitones: typed refusal, no notes
    auto none = f.call("melody.counterpoint", args({{"cantus", cantus}, {"low", Json(57)}, {"high", Json(59)}, {"seed", Json(1)}}));
    QVERIFY(none.isError);
    QVERIFY2(none.text.find("counterpoint.infeasible") != std::string::npos, none.text.c_str());
    QVERIFY(!none.structured.contains("notes"));
}

// MG-1541: melody.counterpoint with show_rejects lists the candidates the search rejected and gives the same
// counterpoint as without it; without it the result has no rejected list. Written and compiled, not run.
void TestMcpMelody::counterpointRejects() {
    mgtest::McpWorkspaceFixture f({});
    const Json cantus(JsonArray{Json(50), Json(53), Json(52), Json(50), Json(55), Json(53), Json(52), Json(50)});  // D minor line
    auto call = [&](int seed, bool show) {
        Json a = args({{"cantus", cantus}, {"key", args({{"tonic", Json("D")}, {"scale", Json("minor")}})}, {"low", Json(57)}, {"high", Json(76)},
                       {"seed", Json(seed)}});
        if (show) a["show_rejects"] = Json(true);
        return f.call("melody.counterpoint", a);
    };
    for (int seed = 1; seed <= 3; ++seed) {
        auto plain = call(seed, false);
        auto shown = call(seed, true);
        QVERIFY2(!plain.isError && !shown.isError, shown.text.c_str());
        QCOMPARE(shown.structured["counter"].dump(), plain.structured["counter"].dump());
        QVERIFY(!plain.structured.contains("rejected"));
        const auto& rej = shown.structured["rejected"].asArray();
        QVERIFY(!rej.empty() && rej.size() <= 256);
        QVERIFY(shown.structured["rejected_total"].asInt() >= static_cast<std::int64_t>(rej.size()));
        for (const auto& x : rej) {
            QVERIFY(x["index"].asInt() >= 0 && x["index"].asInt() < 8);
            QVERIFY2(!x["rule"].asString().empty(), x.dump().c_str());
        }
    }
}

// MG-1545 AC-4: show_rules lists every hard rule with its count and the soft-rule violations apart; the counterpoint is
// the same as without it, and nothing is added without it. Written and compiled, not run.
void TestMcpMelody::counterpointShowRules() {
    mgtest::McpWorkspaceFixture f({});
    const Json cantus(JsonArray{Json(50), Json(53), Json(52), Json(50), Json(55), Json(53), Json(52), Json(50)});
    auto call = [&](bool show) {
        Json a = args({{"cantus", cantus}, {"key", args({{"tonic", Json("D")}, {"scale", Json("minor")}})}, {"low", Json(57)}, {"high", Json(76)},
                       {"seed", Json(2)}});
        if (show) a["show_rules"] = Json(true);
        return f.call("melody.counterpoint", a);
    };
    auto plain = call(false);
    auto shown = call(true);
    QVERIFY2(!plain.isError && !shown.isError, shown.text.c_str());
    QCOMPARE(shown.structured["counter"].dump(), plain.structured["counter"].dump());
    QVERIFY(!plain.structured.contains("rules"));
    const Json& rules = shown.structured["rules"];
    QVERIFY(!rules["hard"].asArray().empty() && !rules["soft"].asArray().empty());
    std::int64_t hardFailures = 0, soft = 0;
    for (const auto& h : rules["hard"].asArray()) hardFailures += h["count"].asInt();
    for (const auto& x : rules["soft"].asArray()) soft += x["count"].asInt();
    QCOMPARE(rules["soft_violations"].asInt(), soft);
    QCOMPARE(rules["hard_ok"].asBool(false), hardFailures == 0);
}

void TestMcpMelody::narrowRegisterReportsDrops() {
    mgtest::McpWorkspaceFixture f({});
    const Setting narrow{4, 4, 1, 4, 62, 66};
    for (int seed = 1; seed <= 5; ++seed) {
        auto r = f.call("melody.motif", with(base(narrow, seed), {{"length", Json(8)}}));
        checkSpan(r, narrow, 4, "narrow motif");
        const auto placed = r.structured["notes"].size() + static_cast<std::size_t>(r.structured["adjustments"]["dropped"].asInt());
        QCOMPARE(placed, r.structured["motif"]["degrees"].size());  // every motif note is either returned or reported dropped
        QCOMPARE(r.structured["adjustments"]["folded"].asInt(), std::int64_t{0});  // never folded into a sub-octave register
    }
}

void TestMcpMelody::inputRefusals() {
    mgtest::McpWorkspaceFixture f({});
    const Setting s = kSettings[0];
    Json outside = lineIn(s);
    outside.mutArray()[1]["start"] = Json(std::int64_t{999999});
    Json lowPitch = lineIn(s);
    lowPitch.mutArray()[2]["pitch"] = Json(10);
    struct Case { const char* tool; Json a; const char* expect; };
    const std::vector<Case> cases = {
        {"melody.vary", with(base(s, 1), {{"notes", outside}}), "mcp.melody.span"},
        {"melody.vary", with(base(s, 1), {{"notes", lowPitch}}), "mcp.melody.register"},
        {"melody.motif", with(base(s, 1), {{"length", Json(1)}}), "invalid arguments"},
        {"melody.motif", with(base(s, 1), {{"bars", Json(65)}}), "invalid arguments"},
        {"melody.phrase", with(base(s, 1, false), {{"type", Json("fugue")}}), "invalid arguments"},
        {"melody.constrained", with(base(s, 1), {{"max_leap", Json(13)}}), "invalid arguments"},
        {"melody.constrained", with(base(s, 1), {{"end_pitch_class", Json("H")}}), "invalid arguments"},
        {"melody.counterpoint", args({{"cantus", Json(JsonArray{Json(200), Json(60)})}, {"seed", Json(1)}}), "invalid arguments"},
        {"melody.counterpoint", args({{"cantus", Json(JsonArray{Json(60)})}, {"seed", Json(1)}}), "invalid arguments"},
        {"melody.motif", with(base(s, 1), {{"low", Json(70)}, {"high", Json(60)}}), "mcp.context.register"},
    };
    for (const auto& c : cases) {
        auto r = f.call(c.tool, c.a);
        QVERIFY2(r.isError, (std::string(c.tool) + " " + c.a.dump()).c_str());
        QVERIFY2(r.text.find(c.expect) != std::string::npos, (std::string(c.expect) + " not in: " + r.text).c_str());
    }
    auto r = f.call("melody.vary", with(base(s, 1), {{"notes", outside}}));
    QCOMPARE(r.structured["errors"].asArray()[0]["path"].asString(), std::string("/notes/1"));
}

// MG-1071 FR-006: melody.vary reports the relation of its output to the input, from the notes.
void TestMcpMelody::varyRelation() {
    mgtest::McpWorkspaceFixture f({});
    const Setting& s = kSettings[0];
    auto rel = [](const mgtest::ToolCall& r) { return r.structured["relation"]; };
    auto text = [](const Json& j) {
        return std::to_string(j["kept"].asInt()) + " " + std::to_string(j["changed"].asInt()) + " " + std::to_string(j["added"].asInt()) + " " +
               std::to_string(j["removed"].asInt()) + " " + (j["contour_kept"].asBool() ? "contour" : "no-contour") + " " +
               (j["inside_span"].asBool() ? "inside" : "outside");
    };
    // Fixture 1 (hand value): every amount 0 keeps the line: 8 notes kept, nothing else.
    const Json zero = with(base(s, 3), {{"notes", lineIn(s)}, {"ornament", Json(0.0)}, {"passing", Json(0.0)}, {"neighbor", Json(0.0)},
                                        {"syncopation", Json(0.0)}, {"octave", Json(0.0)}});
    auto r0 = f.call("melody.vary", zero);
    QVERIFY2(!r0.isError, r0.text.c_str());
    QCOMPARE(text(rel(r0)), std::string("8 0 0 0 contour inside"));
    // An empty input line is refused by the input schema (notes needs at least one note): no relation is reported.
    auto r1 = f.call("melody.vary", with(base(s, 3), {{"notes", Json(JsonArray{})}}));
    QVERIFY2(r1.isError, "an empty input line must be refused; if the schema now accepts it, give its relation a hand value here");
    QVERIFY2(r1.text.find("invalid arguments") != std::string::npos, r1.text.c_str());
    QVERIFY(!r1.structured.contains("relation"));
    // The hand values below come from pencil and paper, not from a run. The line has 8 quarter notes (480 ticks) at 0, 480,
    // ... 3360 with pitches 62 63 64 65 66 62 63 64; the key is D natural minor (D E F G A Bb C), so 63 and 66 lie outside
    // the scale. An amount of 1 always happens and an amount of 0 never does, so the seed does not change the counts.
    auto only = [&](const char* amount) {
        Json a = zero;
        a[amount] = Json(1.0);
        return f.call("melody.vary", a);
    };
    // Fixture 2 (hand value): syncopation 1. The first note stays; the other 7 start 120 ticks later (600, 1080, ...), so
    // no output note starts at those 7 input onsets: 1 kept, 7 removed, 7 added. One shared onset has no direction to lose.
    auto rs = only("syncopation");
    QVERIFY2(!rs.isError, rs.text.c_str());
    QCOMPARE(text(rel(rs)), std::string("1 0 7 7 contour inside"));
    // Fixture 3 (hand value): ornament 1. At every input onset a 60-tick grace note replaces the 480-tick note (8 changed)
    // and the main note follows 60 ticks later (8 added). The grace is one scale step up, and a pitch outside the scale
    // stays: 64 63 65 67 66 64 63 65. The line goes up from 62 to 63 but the graces go down from 64 to 63: contour lost.
    auto ro = only("ornament");
    QVERIFY2(!ro.isError, ro.text.c_str());
    QCOMPARE(text(rel(ro)), std::string("0 8 8 0 no-contour inside"));
    // Extra check: a mixed ornamented variation, recounted here independently from the two note lists.
    auto r2 = f.call("melody.vary", with(base(s, 7), {{"notes", lineIn(s)}, {"ornament", Json(0.6)}, {"octave", Json(0.5)}}));
    QVERIFY2(!r2.isError, r2.text.c_str());
    std::map<std::int64_t, std::vector<std::pair<std::int64_t, std::int64_t>>> in, out;
    const Json line = lineIn(s);  // kept alive: the loop reads into it
    for (const auto& n : line.asArray()) in[n["start"].asInt()].push_back({n["pitch"].asInt(), n["duration"].asInt()});
    for (const auto& n : r2.structured["notes"].asArray()) out[n["start"].asInt()].push_back({n["pitch"].asInt(), n["duration"].asInt()});
    std::int64_t kept = 0, changed = 0, added = 0, removed = 0;
    for (auto& [t, v] : out) std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (auto& [t, v] : in) {
        std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.first < y.first; });
        const auto& w = out[t];
        const std::size_t m = std::min(v.size(), w.size());
        for (std::size_t i = 0; i < m; ++i) (v[i] == w[i] ? kept : changed)++;
        removed += static_cast<std::int64_t>(v.size() - m);
        added += static_cast<std::int64_t>(w.size() - m);
    }
    for (const auto& [t, w] : out)
        if (!in.count(t)) added += static_cast<std::int64_t>(w.size());
    QCOMPARE(rel(r2)["kept"].asInt(), kept);
    QCOMPARE(rel(r2)["changed"].asInt(), changed);
    QCOMPARE(rel(r2)["added"].asInt(), added);
    QCOMPARE(rel(r2)["removed"].asInt(), removed);
    QVERIFY(rel(r2)["inside_span"].asBool());
    QCOMPARE(kept + changed + removed, static_cast<std::int64_t>(8));
}

void TestMcpMelody::motifFeedsApplyMotif() {
    mgtest::McpWorkspaceFixture f({{"ref.mgl", kThemePlan}});
    const auto o = f.open("ref.mgl");
    auto m = f.call("melody.motif", args({{"seed", Json(5)}, {"length", Json(5)}, {"key", args({{"tonic", Json("D")}, {"scale", Json("minor")}})},
                                          {"low", Json(62)}, {"high", Json(86)}, {"bars", Json(4)}}));
    QVERIFY2(!m.isError, m.text.c_str());
    const Json names = m.structured["motif"]["pitch_names"], rhythm = m.structured["motif"]["rhythm"];
    QCOMPARE(names.size(), rhythm.size());
    auto* s = f.ws()->session(o.session);
    const auto beforeRev = s->open.at(o.project).revision;
    auto r = f.call("melody.apply_motif", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                                {"theme", Json("MAIN")}, {"motif", names}, {"rhythm", rhythm}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto& cand = s->candidates.at(r.structured["candidate_id"].asString()).project;
    const auto it = std::find_if(cand.plan.themes.begin(), cand.plan.themes.end(), [](const mgl::ThemeStmt& t) { return t.name == "MAIN"; });
    QVERIFY(it != cand.plan.themes.end());
    QCOMPARE(it->motif.size(), names.size());
    for (std::size_t i = 0; i < names.size(); ++i) QCOMPARE(it->motif[i], names.asArray()[i].asString());
    QVERIFY(r.structured["notes_added"].asInt() + r.structured["notes_removed"].asInt() > 0);  // MEL (plays the theme) re-tiled
    QCOMPARE(s->open.at(o.project).revision, beforeRev);
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), beforeRev);
}

void TestMcpMelody::applyMotifRefusals() {
    mgtest::McpWorkspaceFixture f({{"ref.mgl", kThemePlan}});
    const auto o = f.open("ref.mgl");
    auto* s = f.ws()->session(o.session);
    auto apply = [&](const std::string& rev, const char* theme, Json motif, Json rhythm) {
        return f.call("melody.apply_motif", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(rev)},
                                                  {"theme", Json(theme)}, {"motif", motif}, {"rhythm", rhythm}}));
    };
    const Json motif(JsonArray{Json("E5"), Json("G5"), Json("r"), Json("A5")});
    const Json rhythm(JsonArray{Json("1/4"), Json("1/8"), Json("1/8"), Json("1/2")});
    auto mismatch = apply(o.revision, "MAIN", motif, Json(JsonArray{Json("1/4")}));
    QVERIFY(mismatch.isError && mismatch.text.find("mcp.melody.length_mismatch") != std::string::npos);
    auto badPitch = apply(o.revision, "MAIN", Json(JsonArray{Json("H5"), Json("G5"), Json("r"), Json("A5")}), rhythm);
    QVERIFY(badPitch.isError && badPitch.text.find("mcp.melody.bad_pitch") != std::string::npos);
    auto badDur = apply(o.revision, "MAIN", motif, Json(JsonArray{Json("1/4"), Json("1/0"), Json("1/8"), Json("1/2")}));
    QVERIFY(badDur.isError && badDur.text.find("mcp.melody.bad_duration") != std::string::npos);
    auto unknown = apply(o.revision, "NOPE", motif, rhythm);
    QVERIFY(unknown.isError && unknown.text.find("mgl.tx.unknown_theme") != std::string::npos);
    auto stale = apply("r1-" + std::string(64, 'b'), "MAIN", motif, rhythm);
    QVERIFY(stale.isError && stale.text.find("stale") != std::string::npos);
    for (auto& t : s->open.at(o.project).project.score.tracks)
        if (t.name == "MEL") t.locked = true;
    const std::string rev = mgl::revisionOf(s->open.at(o.project).project);
    s->open.at(o.project).revision = rev;
    auto locked = apply(rev, "MAIN", motif, rhythm);
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mgl.tx.locked_track") != std::string::npos, locked.text.c_str());
    QVERIFY(s->candidates.empty());
}

// MG-2037 (lead 2026-12-13): cadence_on_chord is named in the provenance when on, and first_end_reason says why the
// first ending moved or not. Written, not run.
void TestMcpMelody::phraseCadenceOnChord() {
    mgtest::McpWorkspaceFixture f({});
    const Setting s = kSettings[0];
    auto on = f.call("melody.phrase", with(base(s, 3, false), {{"bars_each", Json(1)}, {"cadence_on_chord", Json(true)}}));
    QVERIFY2(!on.isError, on.text.c_str());
    QVERIFY(on.structured["provenance"]["params"]["cadence_on_chord"].asBool(false));
    const std::string why = on.structured["first_end_reason"].asString();
    QVERIFY(why == "moved" || why == "already a chord tone" || why == "no chord under it" || why == "no chord tone within a fifth");
    QCOMPARE(on.structured["first_end_moved"].asBool(false), why == "moved");
    auto off = f.call("melody.phrase", with(base(s, 3, false), {{"bars_each", Json(1)}}));
    QVERIFY2(!off.isError, off.text.c_str());
    QVERIFY(!off.structured["provenance"]["params"].contains("cadence_on_chord"));
    QCOMPARE(off.structured["first_end_reason"].asString(), std::string("off"));
}

MG_QTEST_MAIN(test_mcp_melody, TestMcpMelody)
#include "test_mcp_melody.moc"
