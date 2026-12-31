// MG-188 harmony tools. Known examples are textbook facts hard-coded here (C major diatonic roots and chord qualities, cadence
// shapes, pivot vs direct modulation with their dominant-tonic endings, voicing tone content, locked substitution positions),
// never derived from the code under test. Lock refusal: harmony.apply refuses plan lock ranges (mcp.harmony.locked_bar) and
// score-locked chords (mgl.tx.locked_chord), is all-or-nothing, checks the base revision and never changes the project.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

Json key(const char* tonic, const char* scale) { return args({{"tonic", Json(tonic)}, {"scale", Json(scale)}}); }

Json strings(std::initializer_list<const char*> v) {
    JsonArray a;
    for (const char* s : v) a.emplace_back(s);
    return Json(std::move(a));
}

// Textbook: degree of a plain roman numeral (no accidental, no applied chord); 0 when not plain.
int plainDegree(const std::string& r) {
    if (r.empty() || r[0] == 'b' || r[0] == '#' || r.find('/') != std::string::npos) return 0;
    static const std::vector<std::string> numerals = {"vii", "iii", "vi", "iv", "ii", "v", "i"};
    std::string low;
    for (char c : r) low += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    for (const auto& n : numerals)
        if (low.rfind(n, 0) == 0) {
            static const std::vector<std::string> order = {"i", "ii", "iii", "iv", "v", "vi", "vii"};
            return static_cast<int>(std::find(order.begin(), order.end(), n) - order.begin()) + 1;
        }
    return 0;
}

bool upperNumeral(const std::string& r) { return !r.empty() && (r[0] == 'I' || r[0] == 'V'); }

const int kMajorScale[] = {0, 2, 4, 5, 7, 9, 11};

const char* kHarmonyPlan = R"(MGL 1
COMPOSITION "Harmony"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { C | F | G | C }
TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
)";

const char* kLockedPlan = R"(MGL 1
COMPOSITION "Locked harmony"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 4 BARS
HARMONY { C | F | G | C; LOCK BAR 2 }
TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3 }
)";

Json revision(int bar, std::initializer_list<const char*> chords) { return args({{"bar", Json(bar)}, {"chords", strings(chords)}}); }

}  // namespace

class TestMcpHarmony : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void progressionSpellsKnownDegrees();
    void cadenceShapes();
    void modulationKnownExamples();
    void substitutionsRespectLocks();
    void voicingKnownExample();
    void deterministicAndBounded();
    void schemaAndInputRefusals();
    void applyCreatesCandidate();
    void applyRefusesLocks();
};

void TestMcpHarmony::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : {"harmony.progression", "harmony.voicing", "harmony.modulation", "harmony.substitute", "harmony.cadence"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QCOMPARE(t->capabilities, std::vector<std::string>{"catalog.read"});
    }
    const auto* a = reg.find("harmony.apply");
    QVERIFY(a);
    QCOMPARE(a->sideEffect, mcp::SideEffect::CandidateWrite);
}

void TestMcpHarmony::progressionSpellsKnownDegrees() {
    mgtest::McpWorkspaceFixture f({});
    int checked = 0;
    for (const char* style : {"pop", "classical"})
        for (int seed = 1; seed <= 5; ++seed) {
            auto r = f.call("harmony.progression", args({{"key", key("C", "major")}, {"style", Json(style)}, {"bars", Json(8)}, {"seed", Json(seed)}}));
            QVERIFY2(!r.isError, r.text.c_str());
            const auto& steps = r.structured["steps"].asArray();
            QVERIFY(!steps.empty());
            int bars = 0;
            for (const auto& s : steps) {
                bars += static_cast<int>(s["bars"].asInt());
                const std::string roman = s["roman"].asString();
                const int deg = plainDegree(roman);
                if (deg == 0) continue;
                const int root = kMajorScale[deg - 1];
                QCOMPARE(s["root"].asInt(), static_cast<std::int64_t>(root));  // e.g. ii = D, V = G
                std::set<std::int64_t> pcs;
                for (const auto& p : s["pitch_classes"].asArray()) pcs.insert(p.asInt());
                QVERIFY2(pcs.count((root + (upperNumeral(roman) ? 4 : 3)) % 12), (roman + " has the wrong third").c_str());
                ++checked;
            }
            QCOMPARE(bars, 8);
            // authentic ending: dominant (V or vii) to tonic
            const std::string pen = steps[steps.size() - 2]["roman"].asString(), fin = steps.back()["roman"].asString();
            QVERIFY2(plainDegree(pen) == 5 || plainDegree(pen) == 7, pen.c_str());
            QCOMPARE(plainDegree(fin), 1);
            QCOMPARE(r.structured["cadence"]["requested"].asString(), std::string("authentic"));
            QCOMPARE(r.structured["cadence"]["formed"].asString(), std::string("authentic"));
        }
    QVERIFY(checked >= 40);
    // intentional out-of-grammar chords are labelled
    int labelled = 0;
    for (int seed = 1; seed <= 5; ++seed) {
        auto ex = f.call("harmony.progression", args({{"key", key("C", "major")}, {"bars", Json(16)}, {"exception_rate", Json(1.0)}, {"seed", Json(seed)}}));
        QVERIFY2(!ex.isError, ex.text.c_str());
        for (const auto& s : ex.structured["steps"].asArray())
            if (s["exception"].asBool()) {
                QVERIFY(!s["note"].asString().empty());
                ++labelled;
            }
    }
    QVERIFY(labelled > 0);
    // Symbol spelling: in C major the tonic is "C" and the dominant "G" (with or without seventh)
    auto r = f.call("harmony.progression", args({{"key", key("C", "major")}, {"bars", Json(4)}, {"seed", Json(3)}}));
    QVERIFY(r.structured["steps"].asArray().back()["symbol"].asString().rfind("C", 0) == 0);
    QVERIFY(r.structured["steps"].asArray()[r.structured["steps"].size() - 2]["symbol"].asString().rfind("G", 0) == 0 ||
            r.structured["steps"].asArray()[r.structured["steps"].size() - 2]["symbol"].asString().rfind("B", 0) == 0);
}

void TestMcpHarmony::cadenceShapes() {
    mgtest::McpWorkspaceFixture f({});
    struct Shape { const char* type; int pen; int fin; };  // pen 0 = any
    for (const Shape& s : {Shape{"authentic", 5, 1}, Shape{"half", 0, 5}, Shape{"plagal", 4, 1}, Shape{"deceptive", 5, 6}}) {
        for (int seed = 1; seed <= 3; ++seed) {
            auto r = f.call("harmony.cadence", args({{"key", key("C", "major")}, {"type", Json(s.type)}, {"style", Json("classical")}, {"bars", Json(4)}, {"seed", Json(seed)}}));
            QVERIFY2(!r.isError, (std::string(s.type) + ": " + r.text).c_str());
            const auto& steps = r.structured["steps"].asArray();
            QVERIFY(steps.size() >= 2);
            const int pen = plainDegree(steps[steps.size() - 2]["roman"].asString());
            const int fin = plainDegree(steps.back()["roman"].asString());
            if (s.pen == 5) QVERIFY2(pen == 5 || pen == 7, (std::string(s.type) + " penultimate " + steps[steps.size() - 2]["roman"].asString()).c_str());
            else if (s.pen) QCOMPARE(pen, s.pen);
            QCOMPARE(fin, s.fin);
            QCOMPARE(r.structured["requested"].asString(), std::string(s.type));
            QCOMPARE(r.structured["formed"].asString(), std::string(s.type));
        }
    }
}

void TestMcpHarmony::modulationKnownExamples() {
    mgtest::McpWorkspaceFixture f({});
    // C major -> G major: pivot through a chord common to both keys that is a pre-dominant in G (C = IV, Am = ii); D7 -> G
    auto g = f.call("harmony.modulation", args({{"from", key("C", "major")}, {"to", key("G", "major")}}));
    QVERIFY2(!g.isError, g.text.c_str());
    QCOMPARE(g.structured["method"].asString(), std::string("pivot"));
    const std::string pivot = g.structured["pivot"].asString();
    QVERIFY2(pivot == "C" || pivot == "Am", pivot.c_str());
    const auto& after = g.structured["after"].asArray();
    QCOMPARE(after[after.size() - 2]["symbol"].asString(), std::string("D7"));
    QCOMPARE(after.back()["symbol"].asString(), std::string("G"));
    QCOMPARE(g.structured["before"].asArray()[0]["symbol"].asString(), std::string("C"));
    // C major -> F# major: no common triad, so direct; C#7 -> F#
    auto fs = f.call("harmony.modulation", args({{"from", key("C", "major")}, {"to", key("F#", "major")}}));
    QVERIFY2(!fs.isError, fs.text.c_str());
    QCOMPARE(fs.structured["method"].asString(), std::string("direct"));
    QCOMPARE(fs.structured["pivot"].asString(), std::string());
    QCOMPARE(fs.structured["after"].asArray()[0]["symbol"].asString(), std::string("C#7"));
    QCOMPARE(fs.structured["after"].asArray()[1]["symbol"].asString(), std::string("F#"));
    // A minor -> C major (relative keys): pivot
    auto rel = f.call("harmony.modulation", args({{"from", key("A", "minor")}, {"to", key("C", "major")}}));
    QVERIFY(!rel.isError);
    QCOMPARE(rel.structured["method"].asString(), std::string("pivot"));
    QCOMPARE(rel.structured["after"].asArray().back()["symbol"].asString(), std::string("C"));
    auto same = f.call("harmony.modulation", args({{"from", key("C", "major")}, {"to", key("C", "major")}}));
    QVERIFY(same.isError && same.text.find("mcp.harmony.same_key") != std::string::npos);
}

void TestMcpHarmony::substitutionsRespectLocks() {
    mgtest::McpWorkspaceFixture f({});
    const Json romans = strings({"I", "IV", "V", "I", "vi", "IV", "V", "I"});
    JsonArray locked{Json(0), Json(3), Json(7)};
    int total = 0;
    for (int seed = 1; seed <= 10; ++seed) {
        auto r = f.call("harmony.substitute", args({{"romans", romans}, {"key", key("C", "major")}, {"locked", Json(locked)}, {"probability", Json(1.0)},
                                                    {"borrowed", Json(true)}, {"tritone", Json(true)}, {"seed", Json(seed)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        const auto& out = r.structured["romans"].asArray();
        QCOMPARE(out.size(), std::size_t{8});
        for (int i : {0, 3, 7}) QCOMPARE(out[static_cast<std::size_t>(i)].asString(), romans.asArray()[static_cast<std::size_t>(i)].asString());
        for (const auto& rec : r.structured["records"].asArray()) {
            const auto idx = static_cast<std::size_t>(rec["index"].asInt());
            QVERIFY(idx != 0 && idx != 3 && idx != 7);
            QCOMPARE(rec["from"].asString(), romans.asArray()[idx].asString());
            QCOMPARE(out[idx].asString(), rec["to"].asString());
            QVERIFY(!rec["rule"].asString().empty());
            ++total;
        }
        QCOMPARE(r.structured["symbols"].size(), std::size_t{8});
    }
    QVERIFY(total > 0);
    JsonArray all;
    for (int i = 0; i < 8; ++i) all.emplace_back(i);
    auto none = f.call("harmony.substitute", args({{"romans", romans}, {"locked", Json(all)}, {"probability", Json(1.0)}, {"seed", Json(1)}}));
    QVERIFY(!none.isError);
    QCOMPARE(none.structured["records"].size(), std::size_t{0});
    QCOMPARE(none.structured["romans"].dump(), romans.dump());
}

void TestMcpHarmony::voicingKnownExample() {
    mgtest::McpWorkspaceFixture f({});
    auto r = f.call("harmony.voicing", args({{"chords", strings({"C", "Am", "F", "G7"})}, {"key", key("C", "major")}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const std::vector<std::set<int>> tones = {{0, 4, 7}, {9, 0, 4}, {5, 9, 0}, {7, 11, 2, 5}};
    const std::vector<int> roots = {0, 9, 5, 7};
    const int ranges[4][2] = {{48, 64}, {55, 69}, {60, 74}, {64, 79}};  // theory defaults, bass to soprano
    const auto& v = r.structured["voicings"].asArray();
    QCOMPARE(v.size(), std::size_t{4});
    std::int64_t sum = 0;
    for (std::size_t k = 0; k < 4; ++k) {
        const auto& p = v[k]["pitches"].asArray();
        QCOMPARE(p.size(), std::size_t{4});
        bool root = false;
        for (std::size_t i = 0; i < p.size(); ++i) {
            const int x = static_cast<int>(p[i].asInt());
            QVERIFY2(tones[k].count(x % 12), (std::to_string(k) + ": non-chord tone " + std::to_string(x)).c_str());
            QVERIFY(x >= ranges[i][0] && x <= ranges[i][1]);
            if (i) QVERIFY(x >= p[i - 1].asInt());
            root = root || x % 12 == roots[k];
        }
        QVERIFY(root);
        if (k) {
            std::int64_t m = 0;
            for (std::size_t i = 0; i < 4; ++i) m += std::llabs(p[i].asInt() - v[k - 1]["pitches"].asArray()[i].asInt());
            QCOMPARE(v[k]["movement"].asInt(), m);
            sum += m;
        }
    }
    QCOMPARE(r.structured["total_movement"].asInt(), sum);
    // C -> Am share C and E: minimal voice leading keeps both common tones in place
    std::set<std::int64_t> a, b;
    for (const auto& x : v[0]["pitches"].asArray()) a.insert(x.asInt());
    for (const auto& x : v[1]["pitches"].asArray()) b.insert(x.asInt());
    std::vector<std::int64_t> common;
    std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(common));
    QVERIFY(common.size() >= 2);
}

void TestMcpHarmony::deterministicAndBounded() {
    mgtest::McpWorkspaceFixture f({});
    const Json a = args({{"key", key("D", "minor")}, {"style", Json("jazz")}, {"bars", Json(64)}, {"seed", Json(9)}});
    auto x = f.call("harmony.progression", a), y = f.call("harmony.progression", a);
    QVERIFY2(!x.isError, x.text.c_str());
    QCOMPARE(x.structured.dump(), y.structured.dump());
    QVERIFY(x.bytes <= mcp::kMaxToolResultBytes);
    QCOMPARE(x.structured["provenance"]["seed"].asInt(), std::int64_t{9});
    QCOMPARE(x.structured["provenance"]["minor"].asBool(), true);
    JsonArray many;
    for (int i = 0; i < 64; ++i) many.emplace_back(i % 2 ? "G7" : "Cmaj7");
    auto v = f.call("harmony.voicing", args({{"chords", Json(many)}}));
    QVERIFY2(!v.isError, v.text.c_str());
    QVERIFY(v.bytes <= mcp::kMaxToolResultBytes);
}

void TestMcpHarmony::schemaAndInputRefusals() {
    mgtest::McpWorkspaceFixture f({});
    struct Case { const char* tool; Json a; const char* expect; };
    JsonArray seven;
    for (int i = 0; i < 7; ++i) seven.push_back(args({{"low", Json(40)}, {"high", Json(80)}}));
    const std::vector<Case> cases = {
        {"harmony.progression", args({{"style", Json("baroque")}, {"seed", Json(1)}}), "invalid arguments"},
        {"harmony.progression", args({{"bars", Json(8)}, {"bars_per_chord", Json(3)}, {"seed", Json(1)}}), "grammar.duration"},
        {"harmony.progression", args({{"bars_per_chord", Json(9)}, {"seed", Json(1)}}), "invalid arguments"},
        {"harmony.progression", args({{"key", key("C", "nonexistent_mode")}, {"seed", Json(1)}}), "mcp.context.unknown_scale"},
        {"harmony.cadence", args({{"type", Json("none")}, {"seed", Json(1)}}), "invalid arguments"},
        {"harmony.voicing", args({{"chords", strings({"C", "Qx"})}}), "mcp.context.bad_chord"},
        {"harmony.voicing", args({{"chords", strings({"C"})}, {"voices", Json(seven)}}), "invalid arguments"},
        {"harmony.voicing", args({{"chords", strings({"C"})}, {"max_spacing", Json(0)}}), "invalid arguments"},
        {"harmony.voicing", args({{"chords", strings({"Cmaj7"})}, {"voices", Json(JsonArray{args({{"low", Json(60)}, {"high", Json(61)}}), args({{"low", Json(60)}, {"high", Json(61)}})})}}), ""},
        {"harmony.substitute", args({{"romans", strings({"I", "XYZ"})}, {"seed", Json(1)}}), "mcp.harmony.bad_roman"},
        {"harmony.substitute", args({{"romans", strings({"I", "V"})}, {"locked", Json(JsonArray{Json(5)})}, {"seed", Json(1)}}), "mcp.harmony.locked_index"},
        {"harmony.modulation", args({{"from", key("C", "major")}}), "invalid arguments"},
    };
    for (const auto& c : cases) {
        auto r = f.call(c.tool, c.a);
        QVERIFY2(r.isError, (std::string(c.tool) + " " + c.a.dump()).c_str());
        QVERIFY2(r.text.find(c.expect) != std::string::npos, (std::string(c.expect) + " not in: " + r.text).c_str());
    }
    auto bad = f.call("harmony.substitute", args({{"romans", strings({"I", "XYZ"})}, {"seed", Json(1)}}));
    QCOMPARE(bad.structured["errors"].asArray()[0]["path"].asString(), std::string("/romans/1"));
}

void TestMcpHarmony::applyCreatesCandidate() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", kHarmonyPlan}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    const auto before = s->open.at(o.project).project.score.chords;
    auto r = f.call("harmony.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                          {"harmony", Json("main")}, {"revisions", Json(JsonArray{revision(2, {"Dm"}), revision(3, {"G7"})})}}));
    QVERIFY2(!r.isError, r.text.c_str());
    QVERIFY(s->candidates.count(r.structured["candidate_id"].asString()) == 1);
    const auto& cand = s->candidates.at(r.structured["candidate_id"].asString()).project;
    std::string seen;
    for (const auto& c : cand.score.chords) seen += c.symbol + " ";
    QVERIFY2(cand.score.chords.size() == 4 && before.size() == 4, seen.c_str());
    QCOMPARE(cand.score.chords[1].symbol, std::string("Dm"));
    QCOMPARE(cand.score.chords[2].symbol, std::string("G7"));
    QCOMPARE(cand.score.chords[0].symbol, before[0].symbol);
    QVERIFY(r.structured["chords_changed"].asInt() >= 2);
    QVERIFY(s->open.at(o.project).project.score.chords == before);  // project unchanged
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
    QVERIFY(r.structured["provenance"]["transaction"].asString().find("revise_chord") != std::string::npos);
}

void TestMcpHarmony::applyRefusesLocks() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}, {"locked.mgl", kLockedPlan}});
    const auto o = f.open("locked.mgl");
    auto* s = f.ws()->session(o.session);
    auto apply = [&](const std::string& pid, const std::string& rev, JsonArray revs, const char* harmony = "main") {
        return f.call("harmony.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(pid)}, {"base_revision", Json(rev)},
                                             {"harmony", Json(harmony)}, {"revisions", Json(std::move(revs))}}));
    };
    // plan lock range (LOCK BAR 2) refused before any change
    auto planLocked = apply(o.project, o.revision, {revision(2, {"Dm"})});
    QVERIFY(planLocked.isError);
    QVERIFY2(planLocked.text.find("mcp.harmony.locked_bar") != std::string::npos, planLocked.text.c_str());
    const char* who = "Only the person can unlock it: ask them, or change another part.";  // MG-5352
    QVERIFY2(planLocked.text.find(who) != std::string::npos, planLocked.text.c_str());
    // all or nothing: one unlocked and one locked bar
    auto mixed = apply(o.project, o.revision, {revision(3, {"Am"}), revision(2, {"Dm"})});
    QVERIFY(mixed.isError);
    QVERIFY(s->candidates.empty());
    // the unlocked bar alone is fine
    auto ok = apply(o.project, o.revision, {revision(3, {"Am"})});
    QVERIFY2(!ok.isError, ok.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{1});
    // unknown harmony, bar beyond the progression, stale revision
    auto unknown = apply(o.project, o.revision, {revision(1, {"C"})}, "nope");
    QVERIFY(unknown.isError && unknown.text.find("mcp.harmony.unknown_harmony") != std::string::npos);
    auto beyond = apply(o.project, o.revision, {revision(9, {"C"})});
    QVERIFY(beyond.isError && beyond.text.find("mgl.tx.bar_range") != std::string::npos);
    auto stale = apply(o.project, "r1-" + std::string(64, 'a'), {revision(3, {"Am"})});
    QVERIFY(stale.isError && stale.text.find("stale") != std::string::npos);
    // Observation (recorded, not asserted): does the transaction engine alone refuse a compiled plan lock?
    const std::string tx = R"({"mgl_patch":1,"base_revision":")" + o.revision + R"(","ops":[{"op":"revise_chord","harmony":"main","bar":2,"chords":["Dm"]}]})";
    auto raw = f.call("candidate.create", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"transaction", Json(tx)}}));
    const bool compiledLocked = s->open.at(o.project).project.score.chords.size() > 1 && s->open.at(o.project).project.score.chords[1].locked;
    qInfo("engine observation: compiled chord at bar 2 locked=%s; candidate.create revise_chord on plan-locked bar 2 -> %s",
          compiledLocked ? "true" : "false", raw.isError ? raw.text.c_str() : "ACCEPTED (plan lock not enforced by the engine)");
    // Second observation: a named harmony that no section realizes compiles to no chord events, so its plan lock has nothing
    // to protect in the score; harmony.apply still refuses the locked bar from the plan.
    mgtest::McpWorkspaceFixture n({{"n.mgl", R"({"mgl_version":1,"title":"Named","tempos":[{"bpm":120}],"key":{"tonic":"C","mode":"major"},
 "meters":[{"numerator":4,"denominator":4}],"sections":[{"name":"A","bars":4}],
 "harmonies":[{"name":"h","bars":[["C"],["F"],["G"],["C"]],"locks":[{"from":2,"to":2}]}],
 "tracks":[{"name":"BASS","engine":"bass_octave","follow":{"kind":"harmony","target":"h"},"register":{"low":"C2","high":"C3"}}]})"}});
    const auto on = n.open("n.mgl");
    const std::string ntx = R"({"mgl_patch":1,"base_revision":")" + on.revision + R"(","ops":[{"op":"revise_chord","harmony":"h","bar":2,"chords":["Dm"]}]})";
    auto nraw = n.call("candidate.create", args({{"session_id", Json(on.session)}, {"project_id", Json(on.project)}, {"transaction", Json(ntx)}}));
    qInfo("engine observation (named harmony not realized in the score, %zu chord events): revise_chord on plan-locked bar 2 -> %s",
          n.ws()->session(on.session)->open.at(on.project).project.score.chords.size(), nraw.isError ? nraw.text.c_str() : "ACCEPTED");
    auto napply = n.call("harmony.apply", args({{"session_id", Json(on.session)}, {"project_id", Json(on.project)}, {"base_revision", Json(on.revision)},
                                                {"harmony", Json("h")}, {"revisions", Json(JsonArray{revision(2, {"Dm"})})}}));
    QVERIFY(napply.isError && napply.text.find("mcp.harmony.locked_bar") != std::string::npos);
    // score chord lock (as the studio sets it) refused by the engine
    mgtest::McpWorkspaceFixture g({{"a.mgl", kHarmonyPlan}});
    const auto p = g.open("a.mgl");
    auto* sp = g.ws()->session(p.session);
    sp->open.at(p.project).project.score.chords[2].locked = true;  // bar 3
    const std::string rev = mgl::revisionOf(sp->open.at(p.project).project);
    sp->open.at(p.project).revision = rev;
    auto scoreLocked = g.call("harmony.apply", args({{"session_id", Json(p.session)}, {"project_id", Json(p.project)}, {"base_revision", Json(rev)},
                                                    {"harmony", Json("main")}, {"revisions", Json(JsonArray{revision(3, {"Em"})})}}));
    QVERIFY(scoreLocked.isError);
    QVERIFY2(scoreLocked.text.find("mgl.tx.locked_chord") != std::string::npos, scoreLocked.text.c_str());
    QVERIFY2(scoreLocked.text.find("keep the locked chord or unlock it") != std::string::npos && scoreLocked.text.find(who) != std::string::npos, scoreLocked.text.c_str());
    QVERIFY(sp->candidates.empty());
}

MG_QTEST_MAIN(test_mcp_harmony, TestMcpHarmony)
#include "test_mcp_harmony.moc"
