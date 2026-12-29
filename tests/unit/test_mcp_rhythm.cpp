// MG-190 rhythm tools. Acceptance: meter and duration preserved. The passage oracle is recomputed here from the request (bar
// length = numerator * 1920 / denominator ticks at PPQ 480, passage = [(start_bar - 1) * bar, + bars * bar)) and every returned
// note is checked against it, together with the reported meter and bar count, for every read-only tool over several seeds,
// meters and start bars. Accent keeps onsets, durations and pitches; template grooves keep each note in its bar; feels keep
// pitch and duration. rhythm.apply creates workspace candidates only through MGL transactions and keeps meters, sections and
// total bars.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cstdlib>
#include <string>
#include <tuple>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

struct Meter { int num, den, startBar, bars; };
const Meter kMeters[] = {{4, 4, 1, 2}, {3, 4, 3, 4}, {6, 8, 5, 2}, {5, 4, 2, 3}};

std::int64_t barTicks(const Meter& m) { return static_cast<std::int64_t>(m.num) * 1920 / m.den; }
std::int64_t beatTicks(const Meter& m) { return 1920 / m.den; }
std::int64_t t0Of(const Meter& m) { return (m.startBar - 1) * barTicks(m); }
std::int64_t t1Of(const Meter& m) { return t0Of(m) + m.bars * barTicks(m); }

Json passageArgs(const Meter& m) {
    return args({{"meter", args({{"numerator", Json(m.num)}, {"denominator", Json(m.den)}})}, {"start_bar", Json(m.startBar)},
                 {"bars", Json(m.bars)}});
}

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

// Independent passage oracle; returns the number of notes checked.
std::size_t checkPassage(const mgtest::ToolCall& r, const Meter& m, const std::string& what) {
    if (r.isError) {
        QTest::qFail((what + ": " + r.text).c_str(), __FILE__, __LINE__);
        return 0;
    }
    const std::int64_t t0 = t0Of(m), t1 = t1Of(m);
    const Json& p = r.structured["passage"];
    if (p["meter"]["numerator"].asInt() != m.num || p["meter"]["denominator"].asInt() != m.den || p["bars"].asInt() != m.bars ||
        p["start_tick"].asInt() != t0 || p["end_tick"].asInt() != t1 || p["ticks_per_bar"].asInt() != barTicks(m) ||
        !r.structured["preservation"]["meter_unchanged"].asBool() || r.structured["preservation"]["span_ticks"].asInt() != t1 - t0) {
        QTest::qFail((what + ": passage record differs " + p.dump() + " " + r.structured["preservation"].dump()).c_str(), __FILE__, __LINE__);
        return 0;
    }
    std::size_t n = 0;
    for (const auto& x : r.structured["notes"].asArray()) {
        const std::int64_t st = x["start"].asInt(), en = x["end"].asInt();
        if (st < t0 || en > t1 || en <= st || en != st + x["duration"].asInt()) {
            QTest::qFail((what + ": note outside passage " + x.dump() + " passage " + std::to_string(t0) + ".." + std::to_string(t1)).c_str(),
                         __FILE__, __LINE__);
            return 0;
        }
        ++n;
    }
    return n;
}

// A fixed line: one note per beat of every bar of the passage, pitches alternating in two octaves.
Json lineFor(const Meter& m, int lowPitch = 50, int highPitch = 74) {
    JsonArray a;
    int i = 0;
    for (std::int64_t t = t0Of(m); t < t1Of(m); t += beatTicks(m), ++i)
        a.push_back(args({{"start", Json(t)}, {"duration", Json(beatTicks(m) / 2)}, {"pitch", Json(i % 2 ? highPitch : lowPitch)},
                          {"velocity", Json(80)}}));
    return Json(std::move(a));
}

const char* kDrumPlan = R"(MGL 1
COMPOSITION "Waltz study"
TEMPO 100
KEY C_MAJOR
METER 3/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY { C | F | G | C }
TRACK DRUMS { ROLE drums; ENGINE drums_four_on_floor }
TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
)";

}  // namespace

class TestMcpRhythm : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void generatedPassageExact();
    void deterministic();
    void accentChangesOnlyVelocity();
    void grooveTemplateKeepsBars();
    void grooveFeelKeepsPitchAndDuration();
    void polyrhythmLayout();
    void fillWindow();
    void inputRefusals();
    void applyKeepsMeterAndLength();
    void applyRefusals();
    void fillBeforeSectionLastBarOnly();
    void additiveDrumsReachable();
};

void TestMcpRhythm::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : {"rhythm.drums", "rhythm.groove", "rhythm.accent", "rhythm.polyrhythm", "rhythm.fill"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QVERIFY(t->capabilities == std::vector<std::string>{"catalog.read"});
        QVERIFY(!t->inputSchema["additionalProperties"].asBool(true));
    }
    const auto* a = reg.find("rhythm.apply");
    QVERIFY(a);
    QCOMPARE(a->sideEffect, mcp::SideEffect::CandidateWrite);
    QVERIFY((a->capabilities == std::vector<std::string>{"candidate.write", "score.read"}));
    // the strategy enum follows the live catalog: every entry serves drums or percussion
    const auto& e = a->inputSchema["properties"]["strategy"]["enum"].asArray();
    QVERIFY(!e.empty());
    for (const auto& id : e) {
        auto info = gen::GeneratorRegistry::builtin().info(id.asString());
        QVERIFY(info.ok());
        const auto& roles = info.value().roles;
        QVERIFY2(std::find(roles.begin(), roles.end(), TrackRole::Drums) != roles.end() ||
                     std::find(roles.begin(), roles.end(), TrackRole::Percussion) != roles.end(),
                 id.asString().c_str());
    }
}

void TestMcpRhythm::generatedPassageExact() {
    mgtest::McpWorkspaceFixture f({});
    std::size_t checked = 0;
    for (const auto& m : kMeters) {
        for (int seed : {1, 7, 42}) {
            for (const char* style : {"four_on_floor", "breakbeat", "rock", "ambient_pulse"}) {
                auto r = f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(seed)}, {"style", Json(style)}}));
                checked += checkPassage(r, m, std::string("drums ") + style);
            }
            auto line = lineFor(m);
            checked += checkPassage(f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(seed)}, {"notes", line}, {"template", Json("swing_8th")}})), m, "groove template");
            checked += checkPassage(f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(seed)}, {"notes", line}, {"feel", Json("gv_correlated_timing")},
                                                                                {"low", Json(48)}, {"high", Json(84)}})), m, "groove feel");
            checked += checkPassage(f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("metric")}})), m, "accent");
        }
        checked += checkPassage(f.call("rhythm.polyrhythm", with(passageArgs(m), {{"ratios", Json(JsonArray{Json(3), Json(2)})}})), m, "polyrhythm");
        checked += checkPassage(f.call("rhythm.fill", with(passageArgs(m), {{"window_beats", Json(4)}})), m, "fill");
    }
    QVERIFY(checked > 500);
}

void TestMcpRhythm::deterministic() {
    mgtest::McpWorkspaceFixture f({});
    const Meter m = kMeters[1];
    auto a = with(passageArgs(m), {{"seed", Json(9)}, {"style", Json("breakbeat")}, {"ghost_notes", Json(0.8)}});
    QCOMPARE(f.call("rhythm.drums", a).structured.dump(), f.call("rhythm.drums", a).structured.dump());
    auto g = with(passageArgs(m), {{"seed", Json(9)}, {"notes", lineFor(m)}, {"feel", Json("gv_ghost_variation")}, {"low", Json(48)}, {"high", Json(84)}});
    QCOMPARE(f.call("rhythm.groove", g).structured.dump(), f.call("rhythm.groove", g).structured.dump());
    // seeds matter for the seeded tools
    bool differs = false;
    for (int s = 1; s <= 5 && !differs; ++s)
        differs = f.call("rhythm.drums", with(a, {{"seed", Json(s)}})).structured["notes"].dump() != f.call("rhythm.drums", a).structured["notes"].dump();
    QVERIFY(differs);
    QCOMPARE(f.call("rhythm.drums", a).structured["provenance"]["seed"].asInt(), std::int64_t{9});
    // MG-2072: the feel is off by default, named when it is used, and keeps every hit inside its bar.
    const auto plain = f.call("rhythm.drums", a);
    QCOMPARE(f.call("rhythm.drums", with(a, {{"feel_percent", Json(0)}})).structured.dump(), plain.structured.dump());
    const auto feel = f.call("rhythm.drums", with(a, {{"feel_percent", Json(100)}}));
    QVERIFY2(!feel.isError, feel.text.c_str());
    QVERIFY(feel.structured["notes"].dump() != plain.structured["notes"].dump());
    QCOMPARE(feel.structured["notes"].size(), plain.structured["notes"].size());
    QCOMPARE(feel.structured["preservation"]["bar_changes"].asInt(), std::int64_t{0});
    QCOMPARE(feel.structured["provenance"]["params"]["feel_values"].asString(), std::string("convention, not measured"));
    QVERIFY(f.call("rhythm.drums", with(a, {{"feel_percent", Json(101)}})).isError);
    const auto registry = mcp::builtinRegistry();
    const auto* drums = registry.find("rhythm.drums");
    QVERIFY(drums != nullptr);
    const std::string text = drums->inputSchema["properties"]["feel_percent"]["description"].asString();
    QVERIFY(text.find("convention, not measured") != std::string::npos);
}

void TestMcpRhythm::accentChangesOnlyVelocity() {
    mgtest::McpWorkspaceFixture f({});
    for (const auto& m : kMeters) {
        const Json line = lineFor(m);
        for (const char* pattern : {"metric", "backbeat", "euclidean"}) {
            auto r = f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json(pattern)}, {"steps", Json(m.num * 2)}, {"pulses", Json(3)}}));
            QVERIFY2(!r.isError, r.text.c_str());
            const auto& in = line.asArray();
            const auto& out = r.structured["notes"].asArray();
            QCOMPARE(out.size(), in.size());
            for (std::size_t i = 0; i < in.size(); ++i) {
                QCOMPARE(out[i]["start"].asInt(), in[i]["start"].asInt());
                QCOMPARE(out[i]["duration"].asInt(), in[i]["duration"].asInt());
                QCOMPARE(out[i]["pitch"].asInt(), in[i]["pitch"].asInt());
            }
            QCOMPARE(r.structured["preservation"]["max_onset_shift"].asInt(), std::int64_t{0});
            QCOMPARE(r.structured["preservation"]["bar_changes"].asInt(), std::int64_t{0});
        }
        // metric: the downbeat gets the strong velocity, other beats medium
        auto r = f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("metric")}}));
        const auto& out = r.structured["notes"].asArray();
        for (const auto& n : out) QCOMPARE(n["velocity"].asInt(), n["tick_in_bar"].asInt() == 0 ? std::int64_t{112} : std::int64_t{92});
        // amount 0 is the identity
        auto id = f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("backbeat")}, {"amount", Json(0)}}));
        for (const auto& n : id.structured["notes"].asArray()) QCOMPARE(n["velocity"].asInt(), std::int64_t{80});
    }
}

void TestMcpRhythm::grooveTemplateKeepsBars() {
    mgtest::McpWorkspaceFixture f({});
    for (const auto& m : kMeters) {
        // eighth-note line (on the half-beat grid) so swing moves the off-beats
        JsonArray a;
        for (std::int64_t t = t0Of(m); t < t1Of(m); t += 240) a.push_back(args({{"start", Json(t)}, {"duration", Json(240)}, {"pitch", Json(60)}}));
        const Json line(std::move(a));
        for (const char* tpl : {"swing_8th", "shuffle", "pushed", "laid_back", "straight"}) {
            auto r = f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(1)}, {"notes", line}, {"template", Json(tpl)}}));
            QVERIFY2(!r.isError, r.text.c_str());
            const auto& in = line.asArray();
            const auto& out = r.structured["notes"].asArray();
            QCOMPARE(out.size(), in.size());
            for (std::size_t i = 0; i < in.size(); ++i) {
                QCOMPARE(out[i]["pitch"].asInt(), std::int64_t{60});
                QCOMPARE((out[i]["start"].asInt()) / barTicks(m), in[i]["start"].asInt() / barTicks(m));
                QVERIFY(out[i]["end"].asInt() <= (in[i]["start"].asInt() / barTicks(m) + 1) * barTicks(m));
            }
            QCOMPARE(r.structured["preservation"]["bar_changes"].asInt(), std::int64_t{0});
            QCOMPARE(r.structured["preservation"]["added"].asInt(), std::int64_t{0});
            if (std::string(tpl) == "straight") QCOMPARE(r.structured["preservation"]["max_onset_shift"].asInt(), std::int64_t{0});
        }
    }
}

void TestMcpRhythm::grooveFeelKeepsPitchAndDuration() {
    mgtest::McpWorkspaceFixture f({});
    const Meter m = kMeters[0];
    const Json line = lineFor(m);
    for (const char* feel : {"gv_accent_redistribution", "gv_correlated_timing", "gv_laid_back_bass", "gv_push_pull", "gv_swing_curve", "gv_ghost_variation"}) {
        auto r = f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(3)}, {"notes", line}, {"feel", Json(feel)}, {"amount", Json(1)},
                                                               {"low", Json(48)}, {"high", Json(84)}}));
        QVERIFY2(!r.isError, (std::string(feel) + " " + r.text).c_str());
        const auto& in = line.asArray();
        const auto& out = r.structured["notes"].asArray();
        const auto added = r.structured["preservation"]["added"].asInt();
        QCOMPARE(static_cast<std::int64_t>(out.size()), static_cast<std::int64_t>(in.size()) + added);
        // every input note is present with its pitch and duration (output sorted by start; match by multiset)
        std::vector<std::pair<std::int64_t, std::int64_t>> want, got;
        for (const auto& n : in) want.emplace_back(n["pitch"].asInt(), n["duration"].asInt());
        for (const auto& n : out) got.emplace_back(n["pitch"].asInt(), n["duration"].asInt());
        std::sort(got.begin(), got.end());
        for (const auto& w : want) {
            auto it = std::find(got.begin(), got.end(), w);
            QVERIFY2(it != got.end(), feel);
            got.erase(it);
        }
        QVERIFY(r.structured["preservation"]["max_onset_shift"].asInt() <= 240 / 3);
    }
}

void TestMcpRhythm::polyrhythmLayout() {
    mgtest::McpWorkspaceFixture f({});
    const Meter m{3, 4, 2, 4};
    auto r = f.call("rhythm.polyrhythm", with(passageArgs(m), {{"ratios", Json(JsonArray{Json(3), Json(4)})}, {"cycle_bars", Json(2)},
                                                                {"pitches", Json(JsonArray{Json(37), Json(56)})}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const std::int64_t cycle = 2 * barTicks(m);
    std::vector<std::pair<std::int64_t, std::int64_t>> want, got;
    for (int c = 0; c < 2; ++c) {
        for (int i = 0; i < 3; ++i) want.emplace_back(t0Of(m) + c * cycle + i * cycle / 3, 37);
        for (int i = 0; i < 4; ++i) want.emplace_back(t0Of(m) + c * cycle + i * cycle / 4, 56);
    }
    for (const auto& n : r.structured["notes"].asArray()) got.emplace_back(n["start"].asInt(), n["pitch"].asInt());
    std::sort(want.begin(), want.end());
    std::sort(got.begin(), got.end());
    QVERIFY(want == got);
    QCOMPARE(r.structured["layers"].size(), std::size_t{2});
    QCOMPARE(r.structured["layers"].asArray()[0]["interval_ticks"].asInt(), cycle / 3);
    // inexact division and a passage that is not a whole number of cycles are refused
    auto inexact = f.call("rhythm.polyrhythm", with(passageArgs(m), {{"ratios", Json(JsonArray{Json(7), Json(2)})}}));
    QVERIFY(inexact.isError && inexact.text.find("gen.inexact_poly") != std::string::npos);
    auto partial = f.call("rhythm.polyrhythm", with(passageArgs(Meter{4, 4, 1, 3}), {{"ratios", Json(JsonArray{Json(3), Json(2)})}, {"cycle_bars", Json(2)}}));
    QVERIFY(partial.isError && partial.text.find("mcp.rhythm.cycle") != std::string::npos);
    auto pitches = f.call("rhythm.polyrhythm", with(passageArgs(m), {{"ratios", Json(JsonArray{Json(3), Json(2)})}, {"pitches", Json(JsonArray{Json(36), Json(38), Json(42)})}}));
    QVERIFY(pitches.isError && pitches.text.find("mcp.rhythm.pitches") != std::string::npos);
    // bounded: 4 layers x 16 pulses x 64 bars = 4096 notes exceeds the 3000-note limit
    auto big = f.call("rhythm.polyrhythm", with(passageArgs(Meter{4, 4, 1, 64}), {{"ratios", Json(JsonArray{Json(16), Json(16), Json(16), Json(16)})}}));
    QVERIFY2(big.isError && big.text.find("mcp.rhythm.too_many_notes") != std::string::npos, big.text.c_str());
}

void TestMcpRhythm::fillWindow() {
    mgtest::McpWorkspaceFixture f({});
    for (const auto& m : kMeters) {
        for (int w : {1, 2, 4}) {
            auto r = f.call("rhythm.fill", with(passageArgs(m), {{"window_beats", Json(w)}}));
            QVERIFY(checkPassage(r, m, "fill") > 0);
            const std::int64_t ws = t1Of(m) - w * beatTicks(m);
            QCOMPARE(r.structured["window"]["start_tick"].asInt(), ws);
            QCOMPARE(r.structured["window"]["end_tick"].asInt(), t1Of(m));
            for (const auto& n : r.structured["notes"].asArray()) {
                QVERIFY(n["start"].asInt() >= ws);
                QVERIFY(n["velocity"].asInt() >= 1 && n["velocity"].asInt() <= 127);
            }
        }
    }
    auto tooLong = f.call("rhythm.fill", with(passageArgs(Meter{4, 4, 1, 1}), {{"window_beats", Json(5)}}));
    QVERIFY(tooLong.isError && tooLong.text.find("mcp.rhythm.window") != std::string::npos);
}

void TestMcpRhythm::inputRefusals() {
    mgtest::McpWorkspaceFixture f({});
    const Meter m = kMeters[0];
    Json line = lineFor(m);
    // a note outside the passage
    Json outside = line;
    outside.mutArray()[1]["start"] = Json(t1Of(m));
    auto span = f.call("rhythm.accent", with(passageArgs(m), {{"notes", outside}, {"pattern", Json("metric")}}));
    QVERIFY(span.isError && span.text.find("mcp.rhythm.span") != std::string::npos);
    auto spanG = f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(1)}, {"notes", outside}, {"template", Json("shuffle")}}));
    QVERIFY(spanG.isError && spanG.text.find("mcp.rhythm.span") != std::string::npos);
    // exactly one of template / feel
    auto both = f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(1)}, {"notes", line}, {"template", Json("shuffle")}, {"feel", Json("gv_push_pull")}}));
    QVERIFY(both.isError && both.text.find("mcp.rhythm.groove_choice") != std::string::npos);
    auto neither = f.call("rhythm.groove", with(passageArgs(m), {{"seed", Json(1)}, {"notes", line}}));
    QVERIFY(neither.isError && neither.text.find("mcp.rhythm.groove_choice") != std::string::npos);
    // feel library preconditions (two bars) are typed
    const Meter one{4, 4, 1, 1};
    auto oneBar = f.call("rhythm.groove", with(passageArgs(one), {{"seed", Json(1)}, {"notes", lineFor(one)}, {"feel", Json("gv_push_pull")}}));
    QVERIFY(oneBar.isError && oneBar.text.find("groove.infeasible") != std::string::npos);
    // euclidean grid must divide the bar; pulses <= steps
    auto grid = f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("euclidean")}, {"steps", Json(7)}, {"pulses", Json(3)}}));
    QVERIFY(grid.isError && grid.text.find("mcp.rhythm.grid") != std::string::npos);
    auto pulses = f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("euclidean")}, {"steps", Json(4)}, {"pulses", Json(5)}}));
    QVERIFY(pulses.isError && pulses.text.find("mcp.rhythm.grid") != std::string::npos);
    // schema bounds
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"style", Json("polka")}})).isError);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"bars", Json(65)}})).isError);
    QVERIFY(f.call("rhythm.polyrhythm", with(passageArgs(m), {{"ratios", Json(JsonArray{Json(3)})}})).isError);
    QVERIFY(f.call("rhythm.fill", with(passageArgs(m), {{"window_beats", Json(17)}})).isError);
    QVERIFY(f.call("rhythm.accent", with(passageArgs(m), {{"notes", line}, {"pattern", Json("random")}})).isError);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"path", Json("x")}})).isError);
}

void TestMcpRhythm::applyKeepsMeterAndLength() {
    mgtest::McpWorkspaceFixture f({{"waltz.mgl", kDrumPlan}});
    const auto o = f.open("waltz.mgl");
    auto* s = f.ws()->session(o.session);
    const mgl::Project before = s->open.at(o.project).project;
    auto r = f.call("rhythm.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                          {"track", Json("DRUMS")}, {"strategy", Json("drums_breakbeat")}, {"seed", Json(4)}, {"section", Json("B")}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const Json& p = r.structured["preservation"];
    QVERIFY(p["meters_unchanged"].asBool());
    QVERIFY(p["sections_unchanged"].asBool());
    QCOMPARE(p["bars_before"].asInt(), std::int64_t{8});
    QCOMPARE(p["bars_after"].asInt(), std::int64_t{8});
    QVERIFY(r.structured["notes_added"].asInt() + r.structured["notes_removed"].asInt() + r.structured["notes_modified"].asInt() > 0);
    // independent check on the stored candidate: meters, sections and length equal the project; project unchanged
    const auto& cand = s->candidates.at(r.structured["candidate_id"].asString()).project;
    QCOMPARE(cand.score.totalBars(), before.score.totalBars());
    QCOMPARE(cand.score.timeMap.meters().size(), before.score.timeMap.meters().size());
    for (std::size_t i = 0; i < cand.score.timeMap.meters().size(); ++i) {
        QCOMPARE(cand.score.timeMap.meters()[i].numerator, 3);
        QCOMPARE(cand.score.timeMap.meters()[i].denominator, 4);
    }
    QCOMPARE(cand.score.sections.size(), before.score.sections.size());
    for (const auto& t : cand.score.tracks)
        for (const auto& n : t.notes) QVERIFY(n.end() <= 8 * 1440);
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
    // notes of DRUMS in section A (bars 1..4) are untouched
    auto inA = [](const mgl::Project& pr) {
        std::vector<std::tuple<Tick, Tick, int, int>> v;
        for (const auto& t : pr.score.tracks)
            if (t.name == "DRUMS")
                for (const auto& n : t.notes)
                    if (n.start < 4 * 1440) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(v.begin(), v.end());
        return v;
    };
    QVERIFY(inA(before) == inA(cand));
    QCOMPARE(r.structured["provenance"]["strategy"].asString(), std::string("drums_breakbeat"));
}

void TestMcpRhythm::applyRefusals() {
    mgtest::McpWorkspaceFixture f({{"waltz.mgl", kDrumPlan}});
    const auto o = f.open("waltz.mgl");
    auto* s = f.ws()->session(o.session);
    auto apply = [&](const std::string& rev, const char* strategy, std::initializer_list<std::pair<const char*, Json>> extra) {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(rev)}, {"track", Json("DRUMS")},
                       {"strategy", Json(strategy)}, {"seed", Json(5)}});
        for (const auto& [k, v] : extra) a[k] = v;
        return f.call("rhythm.apply", a);
    };
    auto stale = apply("r1-" + std::string(64, '0'), "drums_rock", {{"section", Json("A")}});
    QVERIFY(stale.isError && stale.text.find("stale") != std::string::npos);
    auto melodic = apply(o.revision, "contour_arch", {{"section", Json("A")}});
    QVERIFY(melodic.isError);  // not in the drums/percussion enum (argument validation)
    auto region = apply(o.revision, "drums_rock", {});
    QVERIFY(region.isError && region.text.find("mcp.generator.region") != std::string::npos);
    s->open.at(o.project).project.score.tracks[0].locked = true;
    const std::string lockedRev = mgl::revisionOf(s->open.at(o.project).project);
    s->open.at(o.project).revision = lockedRev;
    auto locked = apply(lockedRev, "drums_rock", {{"from_bar", Json(1)}, {"to_bar", Json(2)}});
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mgl.tx.locked_track") != std::string::npos, locked.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{0});
    // a section override selecting another engine in the region is refused (provenance must name the strategy used)
    const char* overridePlan = "MGL 1\nMETER 3/4\nSECTION A 2 BARS\nSECTION B 2 BARS\n"
                               "TRACK DRUMS { ROLE drums; ENGINE drums_rock; IN B { ENGINE drums_breakbeat } }\n";
    mgtest::McpWorkspaceFixture g({{"o.mgl", overridePlan}});
    const auto og = g.open("o.mgl");
    auto over = g.call("rhythm.apply", args({{"session_id", Json(og.session)}, {"project_id", Json(og.project)}, {"base_revision", Json(og.revision)},
                                             {"track", Json("DRUMS")}, {"strategy", Json("drums_half_time")}, {"seed", Json(1)}, {"section", Json("B")}}));
    QVERIFY(over.isError);
    QVERIFY2(over.text.find("mcp.generator.section_override") != std::string::npos, over.text.c_str());
    QCOMPARE(g.ws()->session(og.session)->candidates.size(), std::size_t{0});
}

// MG-1492 AC-1 (backlog.cap_0161.ac01_drum_fill_last_bar_only): rhythm.apply with fill_before previews a candidate
// (the opened project is unchanged), changes DRUMS only in the one bar before the section (bar 4 of the waltz, ticks
// 3*1440..4*1440), keeps every other track and the track's engine, and edit.undo returns the opened project's exact
// revision. The first section, an unknown section and fill_before beside section are refused with nothing written.
// Committing the previewed transaction gives the candidate, and undoing it gives the exact project back.
void TestMcpRhythm::fillBeforeSectionLastBarOnly() {
    mgtest::McpWorkspaceFixture f({{"waltz.mgl", kDrumPlan}});
    const auto o = f.open("waltz.mgl");
    auto* s = f.ws()->session(o.session);
    const mgl::Project before = s->open.at(o.project).project;
    auto call = [&](std::initializer_list<std::pair<const char*, Json>> extra) {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                       {"track", Json("DRUMS")}, {"strategy", Json("tr_drum_fill")}, {"seed", Json(9)}});
        for (const auto& [k, v] : extra) a[k] = v;
        return f.call("rhythm.apply", a);
    };
    for (const auto& bad : {call({{"fill_before", Json("A")}}), call({{"fill_before", Json("Z")}}),
                            call({{"fill_before", Json("B")}, {"section", Json("B")}})})
        QVERIFY(bad.isError);
    QCOMPARE(s->candidates.size(), std::size_t{0});

    auto r = call({{"fill_before", Json("B")}});
    QVERIFY2(!r.isError, r.text.c_str());
    QCOMPARE(r.structured["provenance"]["from_bar"].asInt(), std::int64_t{4});
    QCOMPARE(r.structured["provenance"]["to_bar"].asInt(), std::int64_t{4});
    QVERIFY(r.structured["notes_added"].asInt() + r.structured["notes_removed"].asInt() + r.structured["notes_modified"].asInt() > 0);
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);  // preview only
    const auto& cand = s->candidates.at(r.structured["candidate_id"].asString()).project;
    auto notesOf = [](const mgl::Project& pr, const std::string& track, bool inFill) {
        std::vector<std::tuple<Tick, Tick, int, int>> v;
        for (const auto& t : pr.score.tracks)
            if (t.name == track)
                for (const auto& n : t.notes)
                    if ((n.start >= 3 * 1440 && n.start < 4 * 1440) == inFill) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(v.begin(), v.end());
        return v;
    };
    QVERIFY(notesOf(before, "DRUMS", false) == notesOf(cand, "DRUMS", false));  // every other bar exactly
    QVERIFY(notesOf(before, "DRUMS", true) != notesOf(cand, "DRUMS", true));    // the fill bar changed
    QVERIFY(notesOf(before, "BASS", false) == notesOf(cand, "BASS", false) && notesOf(before, "BASS", true) == notesOf(cand, "BASS", true));
    for (const auto& t : cand.plan.tracks)
        if (t.name == "DRUMS") QCOMPARE(t.engine.value_or(""), std::string("drums_four_on_floor"));

    // SC-001 planted: the same fill over bars 3 and 4 does reach an earlier bar, and the comparison above sees it.
    const auto wide = call({{"from_bar", Json(3)}, {"to_bar", Json(4)}});
    QVERIFY2(!wide.isError, wide.text.c_str());
    const std::string wideId = wide.structured["candidate_id"].asString();
    QVERIFY(notesOf(before, "DRUMS", false) != notesOf(s->candidates.at(wideId).project, "DRUMS", false));
    s->candidates.erase(wideId);

    // Keep the fill, then undo it: the transaction shown with the preview, on the opened project.
    const auto shown = mgl::loadTransactionJson(r.structured["provenance"]["transaction"].asString());
    QVERIFY(shown.ok());
    mgl::Project kept = before;
    const auto commit = mgl::applyTransaction(kept, *shown.transaction);
    QVERIFY(commit.ok);
    QCOMPARE(mgl::revisionOf(kept), r.structured["revision"].asString());
    QVERIFY(notesOf(kept, "DRUMS", true) == notesOf(cand, "DRUMS", true));
    QVERIFY(mgl::undoTransaction(kept, commit).ok);
    QCOMPARE(mgl::revisionOf(kept), o.revision);
    QVERIFY(notesOf(kept, "DRUMS", true) == notesOf(before, "DRUMS", true));

    auto undo = f.call("edit.undo", args({{"session_id", Json(o.session)}, {"candidate_id", r.structured["candidate_id"]},
                                          {"expected_revision", r.structured["revision"]}}));
    QVERIFY2(!undo.isError, undo.text.c_str());
    QCOMPARE(undo.structured["restored"]["revision"].asString(), o.revision);
    QVERIFY(!undo.structured["project_changed"].asBool());
    QCOMPARE(s->candidates.size(), std::size_t{0});
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
}

// MG-3497 (lead 2026-12-12 23:48): the AI reaches the additive pattern through rhythm.drums: in 7/8 from bar 1 with
// additive_groups [3,2,2] and hats_per_unit 2 the kicks fall on eighths 1, 4 and 6 of each bar and there are 14
// hats per bar; hats_per_unit without groups, groups with a style, and groups that do not fill the bar are
// refused. Written and compiled, not run.
void TestMcpRhythm::additiveDrumsReachable() {
    mgtest::McpWorkspaceFixture f({});
    const Meter m{7, 8, 1, 2};
    JsonArray g{Json(3), Json(2), Json(2)};
    auto r = f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(g)}, {"hats_per_unit", Json(2)}}));
    QVERIFY2(!r.isError, r.text.c_str());
    int kicks = 0, hats = 0;
    for (const auto& n : r.structured["notes"].asArray()) {
        const std::int64_t in = n["start"].asInt() % barTicks(m);
        if (n["pitch"].asInt() == 36) {
            ++kicks;
            QVERIFY(in == 0 || in == 720 || in == 1200);
        }
        if (n["pitch"].asInt() == 42) ++hats;
    }
    QCOMPARE(kicks, 6);
    QCOMPARE(hats, 28);
    QVERIFY(r.structured["provenance"]["params"]["style"].asString().rfind("additive 3+2+2", 0) == 0);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"hats_per_unit", Json(2)}})).isError);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(g)}, {"style", Json("rock")}})).isError);
    // Lead 2026-12-13 00:53: energy, ghost_notes and fill_at_end are refused with additive_groups and not listed as used.
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(g)}, {"energy", Json(0.5)}})).isError);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(g)}, {"ghost_notes", Json(0.2)}})).isError);
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(g)}, {"fill_at_end", Json(true)}})).isError);
    const Json& used = r.structured["provenance"]["params"];
    QVERIFY(!used.contains("energy") && !used.contains("ghost_notes") && !used.contains("fill_at_end"));
    QCOMPARE(used["hats_per_unit"].asInt(), std::int64_t{2});
    JsonArray wrong{Json(2), Json(2)};
    QVERIFY(f.call("rhythm.drums", with(passageArgs(m), {{"seed", Json(1)}, {"additive_groups", Json(wrong)}})).isError);
}

MG_QTEST_MAIN(test_mcp_rhythm, TestMcpRhythm)
#include "test_mcp_rhythm.moc"
