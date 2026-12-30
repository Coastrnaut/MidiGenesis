// MG-187 generator tools: generator.describe/run over the whole registry (every strategy reachable; fingerprint equal to the
// direct registry run on the catalog fixture input and to tests/resources/generated/reference/catalog/strategies.md), parameter and context validation,
// provenance, typed convenience tools, and generator.apply creating workspace candidates only through MGL transactions (locks,
// base revision and section overrides respected; project unchanged).
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

#include "../support/mcp_test_support.h"
#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kRomans[] = {"i", "VI", "III", "VII"};

Json fixtureArgs(const gen::StrategyInfo& info) {
    const gen::StrategyInput in = gen::catalogFixtureInput(info);
    JsonArray chords;
    for (const char* r : kRomans) chords.emplace_back(r);
    Json key = Json::object();
    key["tonic"] = Json("D");
    key["scale"] = Json("minor");
    return args({{"strategy", Json(info.id)}, {"seed", Json(static_cast<std::int64_t>(gen::kCatalogFixtureSeed))}, {"key", key},
                 {"bpm", Json(128)}, {"bars", Json(8)}, {"chords", Json(chords)}, {"role", Json(roleName(in.role))},
                 {"low", Json(in.low)}, {"high", Json(in.high)}});
}

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

Json param(const std::string& name, double v) {
    Json p = Json::object();
    p["name"] = Json(name);
    p["value"] = Json(v);
    return p;
}

std::map<std::string, std::string> catalogDocPrefixes() {
    std::map<std::string, std::string> out;
    std::istringstream in(mgtest::readText(std::string(MG_DOCS_DIR) + "/../tests/resources/generated/reference/catalog/strategies.md"));
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("| ", 0) != 0) continue;
        std::vector<std::string> cells;
        std::string cell;
        std::istringstream ls(line);
        while (std::getline(ls, cell, '|')) cells.push_back(cell);
        // Drop the empty/whitespace-only cell after the closing '|' (present only with CRLF line endings).
        if (!cells.empty() && cells.back().find_first_not_of(" \r") == std::string::npos) cells.pop_back();
        if (cells.size() < 9) continue;
        auto strip = [](std::string s) {
            s.erase(std::remove_if(s.begin(), s.end(), [](char c) { return c == '`' || c == ' ' || c == '\r'; }), s.end());
            return s;
        };
        const std::string id = strip(cells[2]), fp = strip(cells.back());
        if (!id.empty() && fp.size() == 12) out[id] = fp;
    }
    return out;
}

const char* kOverridePlan = R"(MGL 1
COMPOSITION "Two parts"
TEMPO 120
KEY C_MAJOR
METER 4/4
SECTION A 2 BARS
SECTION B 2 BARS
HARMONY { C | F | G | C }
TRACK BASS { ENGINE bass_octave; FOLLOW HARMONY; REGISTER C2..C3; IN B { ENGINE bass_walking } }
)";

}  // namespace

class TestMcpGenerators : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void everyStrategyReachable();
    void describeMatchesRegistry();
    void deterministicWithProvenance();
    void parameterAndContextValidation();
    void convenienceTools();
    void applyGuardsPadBass();
    void applyContextSurvivesRenames();
    void applyCreatesCandidate();
    void applyRefusals();
    void boundedResults();
    void failuresAreTyped();
    void followChordsSwitch();
    void describeSeedNote();
    void shapeNotesWithControls();
    void padBassGuardOptIn();
    void describeControlAndChordResponse();
};

// MG-1539: generator.run follow_chords runs a lead engine in chord-following mode: same timing and note count as the
// plain run, provenance says so; a non-lead engine is refused; without the switch the result is unchanged.
// Written and compiled, not run (owner direction 2026-12-12).
void TestMcpGenerators::followChordsSwitch() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    auto call = [&](const char* strategy, bool follow) {
        Json a = args({{"strategy", Json(strategy)}, {"seed", Json(3)}, {"bars", Json(4)},
                       {"chords", Json(JsonArray{Json("Dm"), Json("Bb"), Json("F"), Json("C")})}});
        if (follow) a["follow_chords"] = Json(true);
        return f.call("generator.run", a);
    };
    auto plain = call("contour_arch", false);
    auto follow = call("contour_arch", true);
    QVERIFY2(!plain.isError && !follow.isError, follow.text.c_str());
    QVERIFY(!plain.structured["provenance"].contains("follow_chords"));
    QVERIFY(follow.structured["provenance"]["follow_chords"].asBool());
    const auto& a = plain.structured["notes"].asArray();
    const auto& b = follow.structured["notes"].asArray();
    QCOMPARE(a.size(), b.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        QCOMPARE(a[i]["start"].asInt(), b[i]["start"].asInt());
        QCOMPARE(a[i]["duration"].asInt(), b[i]["duration"].asInt());
    }
    auto bass = call("bass_octave", true);
    QVERIFY(bass.isError);
    QVERIFY2(bass.text.find("mcp.generator.not_lead_engine") != std::string::npos, bass.text.c_str());
}

// MG-1543: generator.describe gives a seed note when the seed does not matter (catalan_contour is declared
// seed-independent) and none when it does (contour_arch). Written and compiled, not run.
void TestMcpGenerators::describeSeedNote() {
    mgtest::McpWorkspaceFixture f({});
    auto independent = f.call("generator.describe", args({{"strategy", Json("catalan_contour")}}));
    QVERIFY2(!independent.isError, independent.text.c_str());
    QVERIFY(independent.structured["seed_note"].asString().rfind("seed-independent", 0) == 0);
    auto open = f.call("generator.describe", args({{"strategy", Json("contour_arch")}}));
    QVERIFY2(!open.isError, open.text.c_str());
    QVERIFY(!open.structured.contains("seed_note"));
    // MG-1557 (FR-004): an engine whose seed moves only the rhythm says so here, in the words of the command line.
    auto rhythm = f.call("generator.describe", args({{"strategy", Json("rg_metric_displacement")}}));
    QVERIFY2(!rhythm.isError, rhythm.text.c_str());
    const auto info = gen::GeneratorRegistry::builtin().info("rg_metric_displacement");
    QVERIFY(info.ok());
    const std::string note = rhythm.structured["seed_note"].asString();
    QVERIFY2(note.rfind("seed leaves the pitches unchanged (measured: seeds 1 and 2 give the same pitch sequence", 0) == 0, note.c_str());
    QCOMPARE(note, gen::seedIndependenceNote(gen::GeneratorRegistry::builtin(), info.value()));
}

// MG-1536: generator.run with shape_notes shapes given notes with an ex_* strategy (pitches and count kept); with
// controls it also returns a tempo map and controller changes; other strategies and controls without notes are
// refused. Written and compiled, not run.
void TestMcpGenerators::shapeNotesWithControls() {
    mgtest::McpWorkspaceFixture f({});
    JsonArray given;
    const int pitches[8] = {60, 62, 64, 65, 67, 65, 64, 62};
    for (int i = 0; i < 8; ++i) {
        Json n = Json::object();
        n["start"] = Json(static_cast<std::int64_t>(i * 480));
        n["duration"] = Json(static_cast<std::int64_t>(480));
        n["pitch"] = Json(static_cast<std::int64_t>(pitches[i]));
        n["velocity"] = Json(static_cast<std::int64_t>(80));
        given.push_back(std::move(n));
    }
    Json controls = Json::object();
    controls["tempo_map"] = Json(true);
    controls["pedal"] = Json(true);
    controls["expression"] = Json(true);
    auto r = f.call("generator.run", args({{"strategy", Json("ex_cadence_ritardando")}, {"seed", Json(static_cast<std::int64_t>(4))},
                                           {"bars", Json(static_cast<std::int64_t>(2))}, {"shape_notes", Json(given)}, {"controls", controls}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const auto& notes = r.structured["notes"].asArray();
    QCOMPARE(notes.size(), std::size_t(8));
    for (std::size_t i = 0; i < 8; ++i) QCOMPARE(notes[i]["pitch"].asInt(), static_cast<std::int64_t>(pitches[i]));
    QVERIFY(!r.structured["tempo_map"].asArray().empty());
    QVERIFY(!r.structured["control_changes"].asArray().empty());
    QCOMPARE(r.structured["provenance"]["shaped_notes"].asInt(), static_cast<std::int64_t>(8));

    auto plain = f.call("generator.run", args({{"strategy", Json("ex_cadence_ritardando")}, {"seed", Json(static_cast<std::int64_t>(4))},
                                               {"bars", Json(static_cast<std::int64_t>(2))}, {"shape_notes", Json(given)}}));
    QVERIFY2(!plain.isError, plain.text.c_str());
    QVERIFY(!plain.structured.contains("tempo_map") && !plain.structured.contains("control_changes"));

    auto other = f.call("generator.run", args({{"strategy", Json("cnf_fugal_exposition")}, {"seed", Json(static_cast<std::int64_t>(4))},
                                               {"shape_notes", Json(given)}}));
    QVERIFY(other.isError && other.text.find("mcp.generator.not_expression_strategy") != std::string::npos);
    auto noNotes = f.call("generator.run", args({{"strategy", Json("ex_cadence_ritardando")}, {"seed", Json(static_cast<std::int64_t>(4))},
                                                 {"controls", controls}}));
    QVERIFY(noNotes.isError && noNotes.text.find("mcp.generator.controls_need_notes") != std::string::npos);
}

// MG-1545: generator.describe with control gives the control-response report (the default setting first, one entry
// per probed value, measured and undeclared effects); with chord_response it gives the chord-tone shares. Nothing is
// added without them; an unknown parameter is refused. Written and compiled, not run.
void TestMcpGenerators::describeControlAndChordResponse() {
    mgtest::McpWorkspaceFixture f({});
    auto plain = f.call("generator.describe", args({{"strategy", Json("contour_arch")}}));
    QVERIFY2(!plain.isError, plain.text.c_str());
    QVERIFY(!plain.structured.contains("control_response") && !plain.structured.contains("chord_response"));
    QVERIFY(!plain.structured["params"].asArray().empty());
    const std::string param = plain.structured["params"].asArray()[0]["name"].asString();
    auto ctl = f.call("generator.describe", args({{"strategy", Json("contour_arch")}, {"control", Json(param)}}));
    QVERIFY2(!ctl.isError, ctl.text.c_str());
    const Json& cr = ctl.structured["control_response"];
    QCOMPARE(cr["engine"].asString(), std::string("contour_arch"));
    QCOMPARE(cr["param"].asString(), param);
    QVERIFY(cr["settings"].size() >= 1);
    QCOMPARE(cr["settings"].asArray()[0]["value"].asDouble(), cr["default"].asDouble());
    QCOMPARE(cr["undeclared_effects"].dump(), cr["measured_effects"].dump());  // nothing declared: every effect is undeclared
    auto chord = f.call("generator.describe", args({{"strategy", Json("contour_arch")}, {"chord_response", Json(true)}}));
    QVERIFY2(!chord.isError, chord.text.c_str());
    const Json& ch = chord.structured["chord_response"];
    QCOMPARE(ch["shift"].asInt(), static_cast<std::int64_t>(2));
    QVERIFY(ch["share_a"].asDouble() >= 0.0 && ch["share_a"].asDouble() <= 1.0);
    auto bad = f.call("generator.describe", args({{"strategy", Json("contour_arch")}, {"control", Json("no_such_param")}}));
    QVERIFY(bad.isError && bad.text.find("params.unknown") != std::string::npos);
    // Music P9/P11, on the MCP surface: the shared validator refuses a fraction of rg_hemiola's whole-number variant,
    // and with no declaration the contract's declared control effects leave nothing undeclared at variant 1.
    auto frac = f.call("generator.describe", args({{"strategy", Json("rg_hemiola")}, {"control", Json("variant")},
                                                   {"values", Json(JsonArray{Json(0.5)})}}));
    QVERIFY2(frac.isError && frac.text.find("params.integer") != std::string::npos, frac.text.c_str());
    auto one = f.call("generator.describe", args({{"strategy", Json("rg_hemiola")}, {"control", Json("variant")},
                                                  {"values", Json(JsonArray{Json(1.0)})}}));
    QVERIFY2(!one.isError, one.text.c_str());
    QCOMPARE(one.structured["control_response"]["undeclared_effects"].dump(), std::string("[]"));
}

// MG-1544 AC-2 (lead 2026-12-12 21:23: off by default): without guard_pad_bass a run is the same as with false and
// lists no repair; with it, every non-sustained bass engine (role Bass) and pad engine (role Pad, judged by its whole
// chord) returns a line with no finding, and pad_bass_repairs is present exactly when the notes changed; a sustained
// engine (ambient_texture, drone_fifths) and one_note_riff give the unguarded notes. Written and compiled, not run.
void TestMcpGenerators::padBassGuardOptIn() {
    mgtest::McpWorkspaceFixture f({});
    int checked = 0;
    for (const auto& s : gen::GeneratorRegistry::builtin().list())
        for (TrackRole role : {TrackRole::Bass, TrackRole::Pad}) {
            if (std::find(s.roles.begin(), s.roles.end(), role) == s.roles.end()) continue;
            const std::string roleName = role == TrackRole::Bass ? "bass" : "pad";
            Json a = args({{"strategy", Json(s.id)}, {"seed", Json(3)}, {"role", Json(roleName)}, {"bars", Json(8)}});
            auto plain = f.call("generator.run", a);
            if (plain.isError) continue;  // engines that refuse this context are covered elsewhere
            Json offArgs = a;
            offArgs["guard_pad_bass"] = Json(false);
            auto off = f.call("generator.run", offArgs);
            QVERIFY2(!off.isError, off.text.c_str());
            QCOMPARE(plain.structured["notes"].dump(), off.structured["notes"].dump());  // off by default
            QVERIFY(!plain.structured.contains("pad_bass_repairs"));
            Json onArgs = a;
            onArgs["guard_pad_bass"] = Json(true);
            auto on = f.call("generator.run", onArgs);
            QVERIFY2(!on.isError, on.text.c_str());
            const bool changed = on.structured["notes"].dump() != off.structured["notes"].dump();
            QCOMPARE(on.structured.contains("pad_bass_repairs"), changed);
            if (s.sustained) {
                QVERIFY2(!changed, s.id.c_str());
            } else {
                std::vector<Note> notes;
                for (const auto& n : on.structured["notes"].asArray()) {
                    Note x;
                    x.start = n["start"].asInt();
                    x.duration = n["duration"].asInt();
                    x.pitch = static_cast<int>(n["pitch"].asInt());
                    notes.push_back(x);
                }
                const TimeMap tm(480);  // generator.run's default context: 4/4, PPQ 480, bar 1
                QVERIFY2(gen::padBassFindings(notes, tm, 0, 8, role == TrackRole::Pad).empty(), s.id.c_str());
            }
            Json riffArgs = onArgs;
            riffArgs["one_note_riff"] = Json(true);
            auto riff = f.call("generator.run", riffArgs);
            QVERIFY2(!riff.isError, riff.text.c_str());
            QCOMPARE(riff.structured["notes"].dump(), off.structured["notes"].dump());
            ++checked;
        }
    QVERIFY(checked > 0);
    QVERIFY(gen::GeneratorRegistry::builtin().info("ambient_texture").value().sustained);
}

void TestMcpGenerators::failuresAreTyped() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    // a strategy that cannot realize its rule in two bars fails with its own typed code and returns no notes
    auto r = f.call("generator.run", args({{"strategy", Json("expect_leap_compensation")}, {"seed", Json(1)}, {"bars", Json(2)}}));
    QVERIFY(r.isError);
    QVERIFY2(r.text.find("expect.infeasible") != std::string::npos, r.text.c_str());
    QVERIFY(!r.structured.contains("notes"));
    // a locked section overlapping the region refuses apply; no candidate is stored
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    s->open.at(o.project).project.score.sections[0].locked = true;
    const std::string rev = mgl::revisionOf(s->open.at(o.project).project);
    s->open.at(o.project).revision = rev;
    auto locked = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(rev)},
                                                 {"track", Json("BASS")}, {"strategy", Json("bass_walking")}, {"seed", Json(5)}, {"from_bar", Json(1)}, {"to_bar", Json(1)}}));
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mgl.tx.locked_section") != std::string::npos, locked.text.c_str());
    QVERIFY(s->candidates.empty());
}

void TestMcpGenerators::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : {"generator.describe", "generator.run", "generator.melody", "generator.bass", "generator.drums", "generator.chords", "generator.arpeggio"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t != nullptr, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QCOMPARE(t->capabilities, std::vector<std::string>{"catalog.read"});
    }
    const auto* a = reg.find("generator.apply");
    QVERIFY(a != nullptr);
    QCOMPARE(a->sideEffect, mcp::SideEffect::CandidateWrite);
    QVERIFY(std::find(a->capabilities.begin(), a->capabilities.end(), "candidate.write") != a->capabilities.end());
    QVERIFY(std::find(a->capabilities.begin(), a->capabilities.end(), "project.mutate") == a->capabilities.end());
}

void TestMcpGenerators::everyStrategyReachable() {
    mgtest::McpWorkspaceFixture f({});
    const auto& registry = gen::GeneratorRegistry::builtin();
    const auto list = registry.list();
    const auto doc = catalogDocPrefixes();
    QVERIFY(list.size() >= 200);
    std::size_t reached = 0, docChecked = 0;
    for (const auto& info : list) {
        auto direct = registry.run(info.id, gen::catalogFixtureInput(info), RandomStream(gen::kCatalogFixtureSeed));
        auto r = f.call("generator.run", fixtureArgs(info));
        if (!direct.ok()) {
            QVERIFY2(r.isError && r.text.find(direct.error().code) != std::string::npos, (info.id + ": " + r.text).c_str());
            continue;
        }
        QVERIFY2(!r.isError, (info.id + ": " + r.text).c_str());
        const std::string fp = gen::catalogFingerprint(direct.value());
        QCOMPARE(r.structured["provenance"]["fingerprint"].asString(), fp);
        QCOMPARE(r.structured["provenance"]["strategy"].asString(), info.id);
        QCOMPARE(r.structured["note_count"].asInt(), static_cast<std::int64_t>(direct.value().size()));
        QVERIFY(r.bytes <= mcp::kMaxToolResultBytes);
        auto d = doc.find(info.id);
        if (d != doc.end()) {
            QVERIFY2(fp.rfind(d->second, 0) == 0, (info.id + " differs from tests/resources/generated/reference/catalog/strategies.md").c_str());
            ++docChecked;
        }
        ++reached;
    }
    QCOMPARE(reached, list.size());
    QVERIFY(docChecked >= 200);
    qInfo("reached %zu strategies; %zu fingerprints also matched tests/resources/generated/reference/catalog/strategies.md", reached, docChecked);
}

void TestMcpGenerators::describeMatchesRegistry() {
    mgtest::McpWorkspaceFixture f({});
    for (const auto& info : gen::GeneratorRegistry::builtin().list()) {
        auto r = f.call("generator.describe", args({{"strategy", Json(info.id)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        const Json& s = r.structured;
        QCOMPARE(s["id"].asString(), info.id);
        QCOMPARE(s["version"].asInt(), static_cast<std::int64_t>(info.version));
        QCOMPARE(s["category"].asString(), info.category);
        QCOMPARE(s["roles"].size(), info.roles.size());
        QCOMPARE(s["params"].size(), info.params.size());
        for (std::size_t i = 0; i < info.params.size(); ++i) {
            const Json& p = s["params"].asArray()[i];
            QCOMPARE(p["name"].asString(), info.params[i].name);
            QCOMPARE(p["min"].asDouble(), info.params[i].min);
            QCOMPARE(p["max"].asDouble(), info.params[i].max);
            QCOMPARE(p["default"].asDouble(), info.params[i].def);
        }
        QVERIFY(s["method_origin"].asString().size() <= mcp::kMaxToolTextBytes);
    }
    auto unknown = f.call("generator.describe", args({{"strategy", Json("no_such_strategy")}}));
    QVERIFY(unknown.isError && unknown.text.find("registry.unknown") != std::string::npos);
}

void TestMcpGenerators::deterministicWithProvenance() {
    mgtest::McpWorkspaceFixture f({});
    const Json a = args({{"strategy", Json("arp_up")}, {"seed", Json(7)}, {"chords", Json(JsonArray{Json("C"), Json("Am7"), Json("F"), Json("G7")})},
                         {"bars", Json(4)}, {"params", Json(JsonArray{param("gate", 0.5)})}});
    auto r1 = f.call("generator.run", a);
    auto r2 = f.call("generator.run", a);
    QVERIFY2(!r1.isError, r1.text.c_str());
    QCOMPARE(r1.structured.dump(), r2.structured.dump());
    const Json& p = r1.structured["provenance"];
    QCOMPARE(p["tool"].asString(), std::string("generator.run"));
    QCOMPARE(p["seed"].asInt(), std::int64_t{7});
    QCOMPARE(p["substream"].asString(), std::string("arp_up"));
    QCOMPARE(p["params"]["gate"].asDouble(), 0.5);
    QCOMPARE(p["version"].asInt(), static_cast<std::int64_t>(gen::GeneratorRegistry::builtin().info("arp_up").value().version));
    QCOMPARE(p["context"]["chords"].size(), std::size_t{4});
    QCOMPARE(p["context"]["role"].asString(), std::string("arpeggio"));
    QCOMPARE(p["fingerprint"].asString().size(), std::size_t{64});
    QVERIFY(!p["method_origin"].asString().empty());
    // defaults are reported when not given
    auto d = f.call("generator.run", args({{"strategy", Json("arp_up")}, {"seed", Json(7)}}));
    QVERIFY(!d.isError);
    const auto info = gen::GeneratorRegistry::builtin().info("arp_up").value();
    QCOMPARE(d.structured["provenance"]["params"]["gate"].asDouble(), info.params[0].def);
    QCOMPARE(d.structured["provenance"]["context"]["chords"].asArray()[0].asString(), std::string("C"));  // tonic triad default
    // notes lie inside the requested bars and register; positions are consistent
    for (const auto& n : r1.structured["notes"].asArray()) {
        QVERIFY(n["bar"].asInt() >= 1 && n["bar"].asInt() <= 4);
        QCOMPARE(n["end"].asInt(), n["start"].asInt() + n["duration"].asInt());
    }
    // a different seed changes a stochastic strategy for at least one of several seeds
    bool differs = false;
    for (int s = 1; s <= 5 && !differs; ++s) {
        auto x = f.call("generator.run", args({{"strategy", Json("arp_random")}, {"seed", Json(s)}}));
        auto y = f.call("generator.run", args({{"strategy", Json("arp_random")}, {"seed", Json(s + 100)}}));
        differs = x.structured["provenance"]["fingerprint"].asString() != y.structured["provenance"]["fingerprint"].asString();
    }
    QVERIFY(differs);
}

void TestMcpGenerators::parameterAndContextValidation() {
    mgtest::McpWorkspaceFixture f({});
    const Json base = args({{"strategy", Json("arp_up")}, {"seed", Json(1)}});
    struct Case { const char* tool; Json a; const char* expect; };
    const std::vector<Case> cases = {
        {"generator.run", with(base, {{"params", Json(JsonArray{param("speed", 1)})}}), "registry.unknown_param"},
        {"generator.run", with(base, {{"params", Json(JsonArray{param("gate", 5)})}}), "registry.param_range"},
        // MG-621: a fractional value for a whole-number parameter is refused, never truncated
        {"generator.run", args({{"strategy", Json("motif_sequence_up")}, {"seed", Json(1)},
                                {"params", Json(JsonArray{param("length", 4.5)})}}), "registry.param_integer"},
        {"generator.run", with(base, {{"params", Json(JsonArray{param("gate", 0.5), param("gate", 0.6)})}}), "mcp.generator.duplicate_param"},
        {"generator.run", with(base, {{"strategy", Json("no_such_strategy")}}), "registry.unknown"},
        {"generator.run", with(base, {{"chords", Json(JsonArray{Json("C"), Json("Xq7")})}}), "mcp.context.bad_chord"},
        {"generator.run", with(base, {{"chords", Json(JsonArray{Json("IX")})}}), "mcp.context.bad_chord"},
        {"generator.run", with(base, {{"key", args({{"tonic", Json("C")}, {"scale", Json("nonexistent_mode")}})}}), "mcp.context.unknown_scale"},
        {"generator.run", with(base, {{"key", args({{"tonic", Json("H")}, {"scale", Json("major")}})}}), "invalid arguments"},
        {"generator.run", with(base, {{"low", Json(70)}, {"high", Json(60)}}), "mcp.context.register"},
        {"generator.run", with(base, {{"bars", Json(65)}}), "invalid arguments"},
        {"generator.run", with(base, {{"meter", args({{"numerator", Json(4)}, {"denominator", Json(3)}})}}), "invalid arguments"},
        {"generator.run", with(base, {{"tempo", Json(120)}}), "invalid arguments"},
        {"generator.run", args({{"strategy", Json("arp_up")}}), "invalid arguments"},  // seed is required
        {"generator.bass", args({{"strategy", Json("arp_up")}, {"seed", Json(1)}}), "invalid arguments"},  // not a bass strategy
        {"generator.describe", args({{"strategy", Json("Bad Id")}}), "invalid arguments"},
    };
    JsonArray many;
    for (int i = 0; i < 33; ++i) many.push_back(param("p" + std::to_string(i), 0));
    std::vector<Case> all = cases;
    all.push_back({"generator.run", with(base, {{"params", Json(many)}}), "invalid arguments"});
    QVERIFY(all.size() >= 10);
    for (const auto& c : all) {
        auto r = f.call(c.tool, c.a);
        QVERIFY2(r.isError, (std::string(c.tool) + " " + c.a.dump()).c_str());
        QVERIFY2(r.text.find(c.expect) != std::string::npos, (std::string(c.expect) + " not in: " + r.text).c_str());
        QVERIFY(!r.structured.contains("notes"));
    }
    // the bad chord index is reported
    auto bad = f.call("generator.run", with(base, {{"chords", Json(JsonArray{Json("C"), Json("Xq7")})}}));
    QCOMPARE(bad.structured["errors"].asArray()[0]["path"].asString(), std::string("/chords/1"));
}

void TestMcpGenerators::convenienceTools() {
    const auto reg = mcp::builtinRegistry();
    mgtest::McpWorkspaceFixture f({});
    const auto list = gen::GeneratorRegistry::builtin().list();
    struct Conv { const char* tool; std::vector<TrackRole> roles; const char* def; };
    const std::vector<Conv> convs = {
        {"generator.melody", {TrackRole::Lead}, "contour_arch"},
        {"generator.bass", {TrackRole::Bass}, "bass_octave"},
        {"generator.drums", {TrackRole::Drums, TrackRole::Percussion}, "drums_four_on_floor"},
        {"generator.chords", {TrackRole::Chords, TrackRole::Piano, TrackRole::Pad, TrackRole::Strings}, nullptr},
        {"generator.arpeggio", {TrackRole::Arpeggio}, "arp_up"},
    };
    for (const auto& c : convs) {
        const auto* t = reg.find(c.tool);
        QVERIFY(t);
        std::set<std::string> expect;
        for (const auto& s : list)
            for (auto r : s.roles)
                if (std::find(c.roles.begin(), c.roles.end(), r) != c.roles.end()) expect.insert(s.id);
        std::set<std::string> got;
        for (const auto& e : t->inputSchema["properties"]["strategy"]["enum"].asArray()) got.insert(e.asString());
        QCOMPARE(got, expect);
        QVERIFY(!got.empty());
        auto r = f.call(c.tool, args({{"seed", Json(3)}, {"bars", Json(2)}}));
        QVERIFY2(!r.isError, (std::string(c.tool) + ": " + r.text).c_str());
        const std::string used = r.structured["provenance"]["strategy"].asString();
        if (c.def) QCOMPARE(used, std::string(c.def));
        QVERIFY(got.count(used));
        QCOMPARE(r.structured["provenance"]["tool"].asString(), std::string(c.tool));
        // same as the generic run with the same strategy, role and inputs
        const std::string role = r.structured["provenance"]["context"]["role"].asString();
        auto g = f.call("generator.run", args({{"strategy", Json(used)}, {"seed", Json(3)}, {"bars", Json(2)}, {"role", Json(role)}}));
        QVERIFY(!g.isError);
        QCOMPARE(g.structured["provenance"]["fingerprint"].asString(), r.structured["provenance"]["fingerprint"].asString());
    }
}

void TestMcpGenerators::applyCreatesCandidate() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    const mgl::Project before = s->open.at(o.project).project;
    auto r = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                            {"track", Json("BASS")}, {"strategy", Json("bass_walking")}, {"seed", Json(11)},
                                            {"from_bar", Json(2)}, {"to_bar", Json(3)}}));
    QVERIFY2(!r.isError, r.text.c_str());
    const std::string cid = r.structured["candidate_id"].asString();
    QCOMPARE(r.structured["base_revision"].asString(), o.revision);
    QCOMPARE(r.structured["provenance"]["strategy"].asString(), std::string("bass_walking"));
    QCOMPARE(r.structured["provenance"]["seed"].asInt(), std::int64_t{11});
    QVERIFY(r.structured["provenance"]["transaction"].asString().find("regenerate_phrase") != std::string::npos);
    // project unchanged, candidate stored
    QCOMPARE(s->open.at(o.project).revision, o.revision);
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
    QCOMPARE(s->candidates.size(), std::size_t{1});
    const mgl::Project& cand = s->candidates.at(cid).project;
    QCOMPARE(cand.score.tracks[0].engine, std::string("bass_walking"));
    // notes outside bars 2..3 unchanged
    const TimeMap& tm = before.score.timeMap;
    const Tick t0 = tm.barToTick(1), t1 = tm.barToTick(3);
    auto outside = [&](const Track& t) {
        std::vector<std::tuple<Tick, Tick, int, int>> v;
        for (const auto& n : t.notes)
            if (n.start < t0 || n.start >= t1) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(v.begin(), v.end());
        return v;
    };
    QVERIFY(outside(before.score.tracks[0]) == outside(cand.score.tracks[0]));
    // the candidate is inspectable (MG-186) and the chain works from a candidate
    auto chained = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"candidate_id", Json(cid)},
                                                  {"base_revision", Json(r.structured["revision"].asString())}, {"track", Json("BASS")},
                                                  {"strategy", Json("bass_octave")}, {"seed", Json(12)}, {"section", Json("A")}}));
    QVERIFY2(!chained.isError, chained.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{2});
}

// MG-1544 amendment 004: generator.apply with guard_pad_bass repairs the stuck line, names the repair and stores the
// setting with the candidate; switched off, the candidate holds the line as the engine wrote it. An opened plan file has
// the guard on (MG-4889): a call without the argument repairs too, and the test switches the guard off by name.
void TestMcpGenerators::applyGuardsPadBass() {
    static const char* kOneChord = "MGL 1\nTEMPO 120\nMETER 4/4\nKEY D_MINOR\nSECTION A 8 BARS\nHARMONY { Dm }\n"
                                   "TRACK BASS { ENGINE bass_root_fifth; ROLE bass; FOLLOW HARMONY }\n";
    mgtest::McpWorkspaceFixture f({{"a.mgl", kOneChord}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    const auto apply = [&](const char* key, const Json& value) {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                       {"track", Json("BASS")}, {"strategy", Json("clave_son")}, {"seed", Json(5)}, {"from_bar", Json(1)}, {"to_bar", Json(8)}});
        if (key) a[key] = value;
        return f.call("generator.apply", a);
    };
    const auto found = [&](const auto& r) {
        const Composition& c = s->candidates.at(r.structured["candidate_id"].asString()).project.score;
        return gen::padBassFindings(c.tracks[0].notes, c.timeMap, 0, 8).size();
    };
    const auto off = apply("guard_pad_bass", Json(false));
    QVERIFY2(!off.isError, off.text.c_str());
    QVERIFY(found(off) > 0);
    QVERIFY(!off.structured.contains("pad_bass_repairs"));
    const auto on = apply("guard_pad_bass", Json(true));
    QVERIFY2(!on.isError, on.text.c_str());
    QCOMPARE(found(on), std::size_t{0});
    QVERIFY(on.structured["pad_bass_repairs"].size() > 0);
    QVERIFY(gen::padBassGuardOf(s->candidates.at(on.structured["candidate_id"].asString()).project.score).on);
    const auto unsaid = apply(nullptr, Json());  // MG-4889: nothing said about the guard, so the opened plan's own setting holds
    QVERIFY2(!unsaid.isError, unsaid.text.c_str());
    QCOMPARE(found(unsaid), std::size_t{0});
    QVERIFY(unsaid.structured["pad_bass_repairs"].size() > 0);
    QVERIFY(gen::padBassGuardOf(s->candidates.at(unsaid.structured["candidate_id"].asString()).project.score).on);
    QVERIFY(apply("one_note_riff", Json(true)).isError);  // needs the guard
}

// MG-3051 T012: the person asks the assistant to write bars 5-8 again in context, renames the track and the section, and
// asks once more with the same seed: the candidate holds the same new notes. Seed 8 gives others, so the case is not empty.
void TestMcpGenerators::applyContextSurvivesRenames() {
    static const char* kTwoSections = "MGL 1\nTEMPO 120\nMETER 4/4\nKEY C_MAJOR\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
                                      "HARMONY { C F G C }\nTRACK BASS { ENGINE bass_octave; ROLE bass; FOLLOW HARMONY }\n";
    mgtest::McpWorkspaceFixture f({{"a.mgl", kTwoSections}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    auto& open = s->open.at(o.project);
    using Fresh = std::vector<std::tuple<Tick, Tick, int, int>>;
    const auto barsOfB = [](const Composition& c) {
        Fresh v;
        for (const auto& n : c.tracks[0].notes)
            if (n.start >= c.timeMap.barToTick(4) && n.start < c.timeMap.barToTick(8)) v.emplace_back(n.start, n.duration, n.pitch, n.velocity);
        std::sort(v.begin(), v.end());
        return v;
    };
    const auto again = [&](const char* track, const char* section, int seed) {
        auto r = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(open.revision)},
                                                {"track", Json(track)}, {"strategy", Json("bass_walking")}, {"seed", Json(seed)},
                                                {"section", Json(section)}, {"context", Json(true)}}));
        if (r.isError) {
            qWarning("%s", r.text.c_str());
            return Fresh{};
        }
        return barsOfB(s->candidates.at(r.structured["candidate_id"].asString()).project.score);
    };
    const Fresh old = barsOfB(open.project.score);
    const Fresh first = again("BASS", "B", 7);
    QVERIFY(!first.empty() && first != old);
    QVERIFY(again("BASS", "B", 8) != first);
    // both names changed in the plan and in the score, as a rename in the studio leaves them
    open.project.plan.tracks[0].name = "Low end";
    open.project.score.tracks[0].name = "Low end";
    open.project.plan.sections[1].name = "Chorus";
    QCOMPARE(open.project.score.sections.size(), std::size_t{2});
    open.project.score.sections[1].label = "Chorus";
    open.revision = mgl::revisionOf(open.project);
    QVERIFY(open.revision != o.revision);
    QVERIFY(again("Low end", "Chorus", 7) == first);
}

void TestMcpGenerators::applyRefusals() {
    mgtest::McpWorkspaceFixture f({{"a.mgl", mgtest::kSmallPlan}, {"b.mgl", kOverridePlan}});
    const auto o = f.open("a.mgl");
    auto* s = f.ws()->session(o.session);
    auto apply = [&](const std::string& pid, const std::string& rev, std::initializer_list<std::pair<const char*, Json>> extra) {
        Json a = args({{"session_id", Json(o.session)}, {"project_id", Json(pid)}, {"base_revision", Json(rev)}, {"track", Json("BASS")},
                       {"strategy", Json("bass_walking")}, {"seed", Json(5)}});
        for (const auto& [k, v] : extra) a[k] = v;
        return f.call("generator.apply", a);
    };
    auto stale = apply(o.project, "r1-" + std::string(64, '0'), {{"section", Json("A")}});
    QVERIFY(stale.isError && stale.text.find("stale") != std::string::npos);
    auto both = apply(o.project, o.revision, {{"section", Json("A")}, {"from_bar", Json(1)}, {"to_bar", Json(2)}});
    QVERIFY(both.isError && both.text.find("mcp.generator.region") != std::string::npos);
    auto neither = apply(o.project, o.revision, {});
    QVERIFY(neither.isError && neither.text.find("mcp.generator.region") != std::string::npos);
    auto unknownTrack = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}, {"base_revision", Json(o.revision)},
                                                       {"track", Json("LEAD")}, {"strategy", Json("bass_walking")}, {"seed", Json(5)}, {"section", Json("A")}}));
    QVERIFY(unknownTrack.isError && unknownTrack.text.find("mgl.tx.unknown_track") != std::string::npos);
    // locked track (locked in the session's score as the studio does)
    s->open.at(o.project).project.score.tracks[0].locked = true;
    const std::string lockedRev = mgl::revisionOf(s->open.at(o.project).project);
    s->open.at(o.project).revision = lockedRev;
    auto locked = apply(o.project, lockedRev, {{"section", Json("A")}});
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mgl.tx.locked_track") != std::string::npos, locked.text.c_str());
    // section override: bars of section B use bass_walking regardless; applying another strategy there is refused
    std::string pidB;
    const auto listed = f.call("workspace.list_projects", args({{"session_id", Json(o.session)}}));
    for (const auto& p : listed.structured["projects"].asArray())
        if (p["name"].asString() == "b.mgl") pidB = p["project_id"].asString();
    QVERIFY2(!pidB.empty(), listed.text.c_str());
    auto opB = f.call("workspace.open_project", args({{"session_id", Json(o.session)}, {"project_id", Json(pidB)}}));
    QVERIFY2(!opB.isError, opB.text.c_str());
    const std::string revB = opB.structured["revision"].asString();
    auto over = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(pidB)}, {"base_revision", Json(revB)},
                                               {"track", Json("BASS")}, {"strategy", Json("bass_pedal")}, {"seed", Json(5)}, {"from_bar", Json(2)}, {"to_bar", Json(3)}}));
    QVERIFY(over.isError);
    QVERIFY2(over.text.find("mcp.generator.section_override") != std::string::npos, over.text.c_str());
    auto okA = f.call("generator.apply", args({{"session_id", Json(o.session)}, {"project_id", Json(pidB)}, {"base_revision", Json(revB)},
                                               {"track", Json("BASS")}, {"strategy", Json("bass_pedal")}, {"seed", Json(5)}, {"section", Json("A")}}));
    QVERIFY2(!okA.isError, okA.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{1});  // only the last request created a candidate
}

void TestMcpGenerators::boundedResults() {
    mgtest::McpWorkspaceFixture f({});
    for (const char* id : {"arp_up", "drums_breakbeat", "contour_wave"}) {
        auto r = f.call("generator.run", args({{"strategy", Json(id)}, {"seed", Json(1)}, {"bars", Json(64)}}));
        if (r.isError) {
            QVERIFY2(r.text.find("mcp.generator.too_many_notes") != std::string::npos, r.text.c_str());
            continue;
        }
        QVERIFY(r.structured["notes"].size() <= mcp::kMaxGeneratedNotes);
        QVERIFY2(r.bytes <= mcp::kMaxToolResultBytes, std::to_string(r.bytes).c_str());
    }
}

MG_QTEST_MAIN(test_mcp_generators, TestMcpGenerators)
#include "test_mcp_generators.moc"
