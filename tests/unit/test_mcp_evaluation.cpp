// MG-192 evaluation tools. Acceptance: no aesthetic certainty claim; reject invalid score. Every figure is compared with an
// independent call of the analysis library on the stored compiled score; unknown metrics carry no value; every measuring result
// carries assessment.aesthetic_judgement = false and no tool description or result uses quality wording; a structurally invalid
// score (pitch outside MIDI range injected into the session) is refused by every measuring tool while the gate reports it.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <regex>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/evaluation_view.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kTrio = R"(MGL 1
COMPOSITION "Trio study"
TEMPO 100
KEY A_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | iv | V | i }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER A1..A2 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

// MG-618: a bass theme reaching D1 (26) in every bar of two sections, below the synth_bass range 28..67.
const char* kLowBass = R"(MGL 1
COMPOSITION "Low bass"
TEMPO 100
KEY D_MINOR
METER 4/4
SECTION B1 2 BARS
SECTION B2 2 BARS
HARMONY { Dm | Bb }
THEME LOW { MOTIF D1 F1 A1 D2; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK DRUMS { ROLE drums; ENGINE drums_rock }
TRACK BASS { ROLE bass; THEME LOW; PROGRAM 38 }
)";

const char* kTools[] = {"evaluate.gate", "evaluate.metrics", "evaluate.diagnose", "evaluate.compare", "evaluate.uncertainty"};

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

// Whole-word, case-insensitive scan for quality wording.
std::string qualityWord(const std::string& text) {
    static const std::regex re(R"(\b(good|better|best|pleasing|beautiful|excellent|high quality)\b)", std::regex::icase);
    std::smatch m;
    return std::regex_search(text, m, re) ? m.str() : std::string();
}

const analysis::MetricValue* findValue(const std::vector<analysis::MetricValue>& v, const std::string& id) {
    for (const auto& m : v)
        if (m.id == id) return &m;
    return nullptr;
}

void expectAssessment(const mgtest::ToolCall& r) {
    QVERIFY2(!r.isError, r.text.c_str());
    QVERIFY(r.structured["assessment"]["aesthetic_judgement"].isBool());
    QVERIFY(!r.structured["assessment"]["aesthetic_judgement"].asBool(true));
    QVERIFY(r.structured["assessment"]["statement"].asString().find("not judgements of musical quality") != std::string::npos);
}

}  // namespace

class TestMcpEvaluation : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void gate();
    void gateListsEveryRangeError();
    void metricVectorMatchesLibrary();
    void diagnoseMatchesLibrary();
    void compareAndDominance();
    void uncertaintyMatchesSweep();
    void invalidScoreRejected();
    void noAestheticClaim();
    void laneReferenceByStableId();  // MG-3580
    void calibrationDistribution();  // MG-2417 backlog.r8_144.ac01
    void genreNeutralRanges();       // MG-2417 backlog.r8_144.ac03
};

void TestMcpEvaluation::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    for (const char* n : kTools) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QVERIFY(t->capabilities == std::vector<std::string>{"score.read"});
        QVERIFY2(qualityWord(t->description).empty(), (std::string(n) + ": " + qualityWord(t->description)).c_str());
        QVERIFY2(qualityWord(t->title).empty(), n);
    }
}

void TestMcpEvaluation::gate() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto ok = f.call("evaluate.gate", with(target(o), {{"enforce_ranges", Json(false)}}));
    QVERIFY2(!ok.isError, ok.text.c_str());
    QVERIFY2(ok.structured["passed"].asBool(), ok.text.c_str());
    QCOMPARE(ok.structured["errors"].asInt(), std::int64_t{0});
    auto fail = f.call("evaluate.gate", with(target(o), {{"required_roles", Json(JsonArray{Json("piano")})}, {"exact_bars", Json(3)}}));
    QVERIFY2(!fail.isError, fail.text.c_str());
    QVERIFY(!fail.structured["passed"].asBool());
    std::vector<std::string> codes;
    for (const auto& d : fail.structured["diagnostics"].asArray()) codes.push_back(d["code"].asString());
    QVERIFY(std::find(codes.begin(), codes.end(), "gate.missing_role") != codes.end());
    QVERIFY(std::find(codes.begin(), codes.end(), "gate.duration") != codes.end());
    // independent: same as the library with the same configuration
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    analysis::GateConfig cfg;
    cfg.requiredRoles = {TrackRole::Piano};
    cfg.exactBars = 3;
    const auto lib = analysis::hardGate(score, cfg);
    QCOMPARE(fail.structured["diagnostics"].size(), lib.diagnostics.size());
    QCOMPARE(fail.structured["lock_reference"].asString(), std::string("none"));
}

// MG-618: one call lists every out-of-range note; track and track_index match score.summary.
void TestMcpEvaluation::gateListsEveryRangeError() {
    mgtest::McpWorkspaceFixture f({{"low.mgl", kLowBass}});
    const auto o = f.open("low.mgl");
    auto summary = f.call("score.summary", target(o));
    QVERIFY2(!summary.isError, summary.text.c_str());
    std::vector<std::string> names;
    for (const auto& t : summary.structured["tracks"].asArray()) names.push_back(t["name"].asString());
    auto g = f.call("evaluate.gate", target(o));
    QVERIFY2(!g.isError, g.text.c_str());
    QVERIFY(!g.structured["passed"].asBool(true));
    std::vector<std::int64_t> ticks;
    for (const auto& d : g.structured["diagnostics"].asArray()) {
        QVERIFY2(d["track"].isString() && d["track_index"].isNumber(), g.text.c_str());
        const std::int64_t idx = d["track_index"].asInt();
        if (d["track_id"].asInt() == 0) {
            QCOMPARE(idx, std::int64_t{-1});
            QCOMPARE(d["track"].asString(), std::string());
            continue;
        }
        QVERIFY2(idx >= 0 && idx < static_cast<std::int64_t>(names.size()), g.text.c_str());
        QCOMPARE(d["track"].asString(), names[static_cast<std::size_t>(idx)]);
        if (d["code"].asString() == "gate.range") {
            QCOMPARE(d["track"].asString(), std::string("BASS"));
            QVERIFY2(d["message"].asString().find("synth_bass") != std::string::npos, g.text.c_str());
            QVERIFY2(d["message"].asString().find("28..67") != std::string::npos, g.text.c_str());
            ticks.push_back(d["tick"].asInt());
        }
    }
    std::sort(ticks.begin(), ticks.end());
    ticks.erase(std::unique(ticks.begin(), ticks.end()), ticks.end());
    QVERIFY2(ticks.size() >= 2, g.text.c_str());  // both sections reported in one call
}

void TestMcpEvaluation::metricVectorMatchesLibrary() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    const auto lib = analysis::computeSymbolicMetrics(score);
    [[maybe_unused]] std::int64_t total = -1, seen = 0, unknown = 0;
    for (std::int64_t off = 0; total < 0 || off < total; off += 200) {
        auto r = f.call("evaluate.metrics", with(target(o), {{"offset", Json(off)}, {"limit", Json(200)}}));
        expectAssessment(r);
        total = r.structured["total"].asInt();
        for (const auto& m : r.structured["items"].asArray()) {
            const auto* v = findValue(lib, m["id"].asString());
            QVERIFY2(v, m["id"].asString().c_str());
            QCOMPARE(m["unknown"].asBool(), v->unknown);
            QVERIFY(std::abs(m["confidence"].asDouble() - v->confidence) < 1e-12);
            if (v->unknown) {
                QVERIFY2(!m.contains("value"), m.dump().c_str());  // unknown is never a number
                ++unknown;
            } else {
                QVERIFY(std::abs(m["value"].asDouble() - v->value) < 1e-12);
                QVERIFY(std::abs(m["raw"].asDouble() - v->raw) < 1e-9 || std::isnan(v->raw));
            }
            ++seen;
        }
        if (r.structured["next_offset"].asInt() < 0) break;
    }
    QCOMPARE(seen, static_cast<std::int64_t>(lib.size()));
    QVERIFY(seen >= 100);
    // MG-3056: how the parts are played, with the whole evaluation and in its scope, not with a choice of metrics
    const auto whole = f.call("evaluate.metrics", target(o));
    QCOMPARE(whole.structured["playing"].dump(), analysis::playingReportToJson(analysis::playingReport(score)).dump());
    const std::string part = whole.structured["playing"]["tracks"].asArray().at(0)["track"].asString();
    const auto scoped = f.call("evaluate.metrics", with(target(o), {{"track", Json(part)}, {"from_bar", Json(1)}, {"to_bar", Json(2)}}));
    QCOMPARE(scoped.structured["playing"]["tracks"].size(), std::size_t{1});
    QVERIFY(!f.call("evaluate.metrics", with(target(o), {{"family", Json("pitch")}})).structured.contains("playing"));
    // filters and style interpretation
    const std::string id = lib.front().id;
    auto one = f.call("evaluate.metrics", with(target(o), {{"ids", Json(JsonArray{Json(id)})}, {"style", Json(analysis::styleNames().front())}}));
    expectAssessment(one);
    QCOMPARE(one.structured["items"].size(), std::size_t{1});
    const std::string fs = one.structured["items"].asArray()[0]["fit_source"].asString();
    QVERIFY2(fs == "calibrated" || fs == "advisory", one.text.c_str());
    // calibrated interpretation (MG-1888: the richer synthetic reference set, built on the MG-273 set)
    auto prof = analysis::calibrateMetrics(analysis::richCalibrationSet());
    QVERIFY(prof.ok());
    auto cal = f.call("evaluate.metrics", with(target(o), {{"style", Json("pop_rock")}, {"limit", Json(200)}}));
    expectAssessment(cal);
    int calibrated = 0;
    for (const auto& m : cal.structured["items"].asArray()) {
        if (m["fit_source"].asString() != "calibrated") continue;
        ++calibrated;
        const auto* td = analysis::findTarget(prof.value(), "pop_rock", m["id"].asString());
        QVERIFY(td && td->sufficient);
        QVERIFY(std::abs(m["band_low"].asDouble() - td->low) < 1e-12 && std::abs(m["band_high"].asDouble() - td->high) < 1e-12);
        QCOMPARE(m["fit"].asString(), analysis::targetFitName(analysis::interpretCalibrated(*findValue(lib, m["id"].asString()), prof.value(), "pop_rock")));
    }
    QVERIFY2(calibrated > 0, cal.text.c_str());
    auto badStyle = f.call("evaluate.metrics", with(target(o), {{"style", Json("no_such_style")}}));
    QVERIFY(badStyle.isError && badStyle.text.find("mcp.evaluate.unknown_style") != std::string::npos);
    auto fam = f.call("evaluate.metrics", with(target(o), {{"family", Json("pitch")}}));
    expectAssessment(fam);
    for (const auto& m : fam.structured["items"].asArray()) QCOMPARE(m["family"].asString(), std::string("pitch"));
    auto unknownId = f.call("evaluate.metrics", with(target(o), {{"ids", Json(JsonArray{Json("no.such_metric")})}}));
    QVERIFY(unknownId.isError && unknownId.text.find("mcp.evaluate.unknown_metric") != std::string::npos);
    QVERIFY(f.call("evaluate.metrics", with(target(o), {{"limit", Json(201)}})).isError);
}

void TestMcpEvaluation::diagnoseMatchesLibrary() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    for (const char* metric : {"texture.polyphony_mean", "rhythm.syncopation", "pitch.range_semitones"}) {
        auto lib = analysis::localizeMetric(score, metric);
        auto r = f.call("evaluate.diagnose", with(target(o), {{"metric", Json(metric)}, {"max_flagged", Json(50)}}));
        if (!lib.ok()) {
            QVERIFY(r.isError);
            continue;
        }
        expectAssessment(r);
        QCOMPARE(r.structured["slices"].asInt(), static_cast<std::int64_t>(lib.value().slices.size()));
        const auto& fl = r.structured["flagged"].asArray();
        QCOMPARE(fl.size(), std::min<std::size_t>(50, lib.value().flagged.size()));
        for (std::size_t i = 0; i < fl.size(); ++i) {
            const auto& s = lib.value().slices[lib.value().flagged[i].slice];
            QCOMPARE(fl[i]["label"].asString(), s.label);
            QVERIFY(std::abs(fl[i]["deviation"].asDouble() - s.deviation) < 1e-12);
            QCOMPARE(fl[i]["note_count"].asInt(), static_cast<std::int64_t>(s.noteIds.size()));
            QVERIFY(fl[i]["note_ids"].size() <= 64);
        }
    }
    auto unknown = f.call("evaluate.diagnose", with(target(o), {{"metric", Json("no.such_metric")}}));
    QVERIFY(unknown.isError && unknown.text.find("localization.unknown_metric") != std::string::npos);
    std::string audioId;
    for (const auto& m : analysis::metricRegistry())
        if (m.family.rfind("audio", 0) == 0) audioId = m.id;
    if (!audioId.empty()) {
        auto audio = f.call("evaluate.diagnose", with(target(o), {{"metric", Json(audioId)}}));
        QVERIFY2(audio.isError && audio.text.find("unsupported_family") != std::string::npos, audio.text.c_str());
    }
}

void TestMcpEvaluation::compareAndDominance() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto* s = f.ws()->session(o.session);
    // a candidate with the lead regenerated
    auto c = f.call("generator.apply", with(target(o), {{"base_revision", Json(o.revision)}, {"track", Json("LEAD")}, {"strategy", Json("contour_wave")},
                                                        {"seed", Json(9)}, {"section", Json("B")}}));
    QVERIFY2(!c.isError, c.text.c_str());
    const std::string cid = c.structured["candidate_id"].asString();
    const auto ma = analysis::computeSymbolicMetrics(s->open.at(o.project).project.score);
    const auto mb = analysis::computeSymbolicMetrics(s->candidates.at(cid).project.score);
    const auto diffs = analysis::candidateDifferences(ma, mb);
    auto r = f.call("evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}}));
    expectAssessment(r);
    const auto& rows = r.structured["rows"].asArray();
    QCOMPARE(rows.size(), std::min<std::size_t>(200, diffs.size()));
    for (std::size_t i = 0; i < rows.size(); ++i) {
        QCOMPARE(rows[i]["metric"].asString(), diffs[i].metricId);
        QCOMPARE(rows[i].contains("delta"), diffs[i].delta.has_value());
        if (diffs[i].delta) QVERIFY(std::abs(rows[i]["delta"].asDouble() - *diffs[i].delta) < 1e-12);
    }
    QCOMPARE(r.structured["relation"].asString(), std::string("none"));
    // objectives: relation equals the library's dominance rule
    JsonArray objs{args({{"metric", Json("pitch.range_semitones")}, {"sense", Json("more")}}),
                   args({{"metric", Json("texture.polyphony_mean")}, {"sense", Json("target")}, {"low", Json(0.2)}, {"high", Json(0.6)}})};
    auto ro = f.call("evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}, {"objectives", Json(objs)}}));
    expectAssessment(ro);
    std::vector<analysis::Objective> lo(2);
    lo[0].metricId = "pitch.range_semitones";
    lo[0].sense = analysis::ObjectiveSense::More;
    lo[1].metricId = "texture.polyphony_mean";
    lo[1].sense = analysis::ObjectiveSense::Target;
    lo[1].low = 0.2;
    lo[1].high = 0.6;
    std::vector<std::optional<double>> va, vb;
    for (const auto& ob : lo) {
        va.push_back(analysis::objectiveValue(ob, findValue(ma, ob.metricId)));
        vb.push_back(analysis::objectiveValue(ob, findValue(mb, ob.metricId)));
    }
    const auto pol = analysis::UnknownPolicy::Incomparable;
    const std::string expected = analysis::objectiveDominates(va, vb, pol) ? "a_dominates"
                                 : analysis::objectiveDominates(vb, va, pol) ? "b_dominates"
                                 : (va == vb && std::all_of(va.begin(), va.end(), [](const auto& x) { return x.has_value(); })) ? "equal"
                                                                                                                                 : "incomparable";
    QCOMPARE(ro.structured["relation"].asString(), expected);
    // invalid objectives are refused
    JsonArray inverted{args({{"metric", Json("pitch.range_semitones")}, {"sense", Json("target")}, {"low", Json(0.8)}, {"high", Json(0.2)}})};
    auto bad = f.call("evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}, {"objectives", Json(inverted)}}));
    QVERIFY(bad.isError && bad.text.find("mcp.evaluate.bad_objective") != std::string::npos);
    JsonArray unknown{args({{"metric", Json("no.such_metric")}, {"sense", Json("more")}})};
    auto bad2 = f.call("evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}, {"objectives", Json(unknown)}}));
    QVERIFY(bad2.isError && bad2.text.find("mcp.evaluate.unknown_metric") != std::string::npos);
    JsonArray negative{args({{"metric", Json("pitch.range_semitones")}, {"sense", Json("more")}, {"weight", Json(-1)}})};
    QVERIFY(f.call("evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}, {"objectives", Json(negative)}})).isError);
    // a candidate of another project in the same session is refused
    mgtest::McpWorkspaceFixture g({{"trio.mgl", kTrio}, {"small.mgl", mgtest::kSmallPlan}});
    const auto og = g.open("trio.mgl");
    std::string other;
    const auto listed = g.call("workspace.list_projects", args({{"session_id", Json(og.session)}}));
    for (const auto& p : listed.structured["projects"].asArray())
        if (p["name"].asString() == "small.mgl") other = p["project_id"].asString();
    QVERIFY2(!other.empty(), listed.text.c_str());
    auto op = g.call("workspace.open_project", args({{"session_id", Json(og.session)}, {"project_id", Json(other)}}));
    QVERIFY2(!op.isError, op.text.c_str());
    auto oc = g.call("arrangement.apply", args({{"session_id", Json(og.session)}, {"project_id", Json(other)}, {"base_revision", op.structured["revision"]},
                                                {"changes", Json(JsonArray{args({{"track", Json("BASS")}, {"mute", Json(true)}})})}}));
    QVERIFY2(!oc.isError, oc.text.c_str());
    auto mismatch = g.call("evaluate.compare", with(target(og), {{"candidate_b", oc.structured["candidate_id"]}}));
    QVERIFY(mismatch.isError && mismatch.text.find("mcp.inspect.candidate_mismatch") != std::string::npos);
}

void TestMcpEvaluation::uncertaintyMatchesSweep() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    const auto& score = f.ws()->session(o.session)->open.at(o.project).project.score;
    auto lib = analysis::sensitivitySweep(score, analysis::Perturbation::Transpose, 2);
    QVERIFY(lib.ok());
    auto r = f.call("evaluate.uncertainty", with(target(o), {{"perturbation", Json("transpose")}, {"steps", Json(2)}}));
    expectAssessment(r);
    const auto& rows = r.structured["rows"].asArray();
    QCOMPARE(rows.size(), lib.value().rows.size());
    for (std::size_t i = 0; i < rows.size(); ++i) {
        QCOMPARE(rows[i]["metric"].asString(), lib.value().rows[i].metricId);
        QCOMPARE(rows[i]["classification"].asString(), lib.value().rows[i].classification);
        QVERIFY(std::abs(rows[i]["max_abs_change"].asDouble() - lib.value().rows[i].maxAbsChange) < 1e-12);
        QCOMPARE(rows[i]["values"].size(), lib.value().rows[i].values.size());
    }
    QVERIFY(r.structured["confidence"]["known"].asInt() + r.structured["confidence"]["unknown"].asInt() == static_cast<std::int64_t>(rows.size()));
    auto filtered = f.call("evaluate.uncertainty", with(target(o), {{"perturbation", Json("thin")}, {"ids", Json(JsonArray{Json("pitch.range_semitones")})}}));
    expectAssessment(filtered);
    QCOMPARE(filtered.structured["rows"].size(), std::size_t{1});
    QVERIFY(f.call("evaluate.uncertainty", with(target(o), {{"perturbation", Json("tempo")}, {"steps", Json(7)}})).isError);
}

void TestMcpEvaluation::invalidScoreRejected() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto* s = f.ws()->session(o.session);
    // a candidate to compare against (made before the corruption)
    auto c = f.call("arrangement.apply", with(target(o), {{"base_revision", Json(o.revision)},
                                                          {"changes", Json(JsonArray{args({{"track", Json("LEAD")}, {"velocity_offset", Json(-5)}})})}}));
    QVERIFY2(!c.isError, c.text.c_str());
    const std::string cid = c.structured["candidate_id"].asString();
    // corrupt the opened project's score: a pitch outside the MIDI range
    auto& proj = s->open.at(o.project);
    for (auto& t : proj.project.score.tracks)
        if (t.name == "LEAD" && !t.notes.empty()) t.notes.front().pitch = 130;
    proj.revision = mgl::revisionOf(proj.project);
    QVERIFY(hasErrors(validateComposition(proj.project.score)));
    const std::vector<std::pair<const char*, Json>> calls = {
        {"evaluate.metrics", target(o)},
        {"evaluate.diagnose", with(target(o), {{"metric", Json("pitch.range_semitones")}})},
        {"evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}})},
        {"evaluate.uncertainty", with(target(o), {{"perturbation", Json("velocity")}})},
    };
    for (const auto& [tool, a] : calls) {
        auto r = f.call(tool, a);
        QVERIFY2(r.isError, tool);
        QVERIFY2(r.text.find("mcp.evaluate.invalid_score") != std::string::npos, (std::string(tool) + " " + r.text).c_str());
        QVERIFY2(r.text.find("score.invalid_pitch") != std::string::npos, r.text.c_str());
    }
    // the candidate (still valid) can be measured; comparing it as candidate_a against itself is fine
    auto okCand = f.call("evaluate.metrics", with(target(o), {{"candidate_id", Json(cid)}, {"limit", Json(3)}}));
    expectAssessment(okCand);
    // the gate reports the error and does not refuse
    auto g = f.call("evaluate.gate", target(o));
    QVERIFY2(!g.isError, g.text.c_str());
    QVERIFY(!g.structured["passed"].asBool());
    bool found = false;
    for (const auto& d : g.structured["diagnostics"].asArray()) found = found || d["code"].asString() == "score.invalid_pitch";
    QVERIFY(found);
}

void TestMcpEvaluation::noAestheticClaim() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto c = f.call("arrangement.apply", with(target(o), {{"base_revision", Json(o.revision)},
                                                          {"changes", Json(JsonArray{args({{"track", Json("BASS")}, {"velocity_offset", Json(8)}})})}}));
    QVERIFY2(!c.isError, c.text.c_str());
    const std::string cid = c.structured["candidate_id"].asString();
    const std::vector<std::pair<const char*, Json>> calls = {
        {"evaluate.gate", target(o)},
        {"evaluate.gate", with(target(o), {{"candidate_id", Json(cid)}})},
        {"evaluate.metrics", with(target(o), {{"limit", Json(200)}})},
        {"evaluate.metrics", with(target(o), {{"offset", Json(200)}, {"limit", Json(200)}})},
        {"evaluate.diagnose", with(target(o), {{"metric", Json("texture.polyphony_mean")}})},
        {"evaluate.compare", with(target(o), {{"candidate_b", Json(cid)}})},
        {"evaluate.uncertainty", with(target(o), {{"perturbation", Json("tempo")}, {"steps", Json(1)}})},
    };
    for (const auto& [tool, a] : calls) {
        auto r = f.call(tool, a);
        QVERIFY2(!r.isError, (std::string(tool) + " " + r.text).c_str());
        const std::string dump = r.structured.dump();
        QVERIFY2(qualityWord(dump).empty(), (std::string(tool) + ": '" + qualityWord(dump) + "'").c_str());
        if (std::string(tool) != "evaluate.gate") QVERIFY(!r.structured["assessment"]["aesthetic_judgement"].asBool(true));
    }
    // the gate on a candidate uses its project's locks as reference
    auto gc = f.call("evaluate.gate", with(target(o), {{"candidate_id", Json(cid)}}));
    QCOMPARE(gc.structured["lock_reference"].asString(), std::string("project"));
}

// MG-3580: evaluate.metrics and score.notes take a track by name only when one track has it; a shared name is refused with
// both IDs listed, and "id:<n>" picks one. Written, not run (BUILD-1000).
void TestMcpEvaluation::laneReferenceByStableId() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto& proj = f.ws()->session(o.session)->open.at(o.project);
    StableId bassId = 0, leadId = 0;
    for (auto& t : proj.project.score.tracks) {
        if (t.name == "BASS") bassId = t.id;
        if (t.name == "LEAD") { t.name = "BASS"; leadId = t.id; }
    }
    QVERIFY(bassId != 0 && leadId != 0);
    proj.revision = mgl::revisionOf(proj.project);
    const std::string listed = "'BASS' (id " + std::to_string(bassId) + "), 'BASS' (id " + std::to_string(leadId) + ")";

    auto m = f.call("evaluate.metrics", with(target(o), {{"track", Json("BASS")}}));
    QVERIFY(m.isError);
    QVERIFY2(m.text.find("mcp.evaluate.ambiguous_track") != std::string::npos, m.text.c_str());
    QVERIFY2(m.text.find(listed) != std::string::npos, m.text.c_str());
    auto mId = f.call("evaluate.metrics", with(target(o), {{"track", Json("id:" + std::to_string(leadId))}, {"limit", Json(3)}}));
    QVERIFY2(!mId.isError, mId.text.c_str());
    QCOMPARE(mId.structured["scope"]["track"].asString(), std::string("BASS"));
    QCOMPARE(mId.structured["scope"]["track_index"].asInt(), std::int64_t{2});

    auto n = f.call("score.notes", with(target(o), {{"track", Json("BASS")}}));
    QVERIFY(n.isError);
    QVERIFY2(n.text.find("mcp.inspect.ambiguous_track") != std::string::npos, n.text.c_str());
    auto nId = f.call("score.notes", with(target(o), {{"track", Json("id:" + std::to_string(bassId))}}));
    QVERIFY2(!nId.isError, nId.text.c_str());
    std::size_t bassNotes = 0;
    for (const auto& t : proj.project.score.tracks)
        if (t.id == bassId) bassNotes = t.notes.size();
    QCOMPARE(static_cast<std::size_t>(nId.structured["total"].asInt()), bassNotes);

    // unknown references keep the old codes
    QVERIFY(f.call("evaluate.metrics", with(target(o), {{"track", Json("id:99999")}})).text.find("mcp.evaluate.unknown_track") != std::string::npos);
    QVERIFY(f.call("score.notes", with(target(o), {{"track", Json("NOBODY")}})).text.find("mcp.inspect.unknown_track") != std::string::npos);
}

// MG-2417 (PF-1..PF-3): with a style, calibration_detail gives each item the style's calibration distribution of the
// rich set evaluate.metrics calibrates with, field by field; refused without a style; off is the default output.
void TestMcpEvaluation::calibrationDistribution() {
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto prof = analysis::calibrateMetrics(analysis::richCalibrationSet());
    QVERIFY(prof.ok());
    std::int64_t total = -1, seen = 0, sufficient = 0;
    for (std::int64_t off = 0; total < 0 || off < total; off += 200) {
        auto r = f.call("evaluate.metrics", with(target(o), {{"style", Json("pop_rock")}, {"calibration_detail", Json(true)},
                                                            {"offset", Json(off)}, {"limit", Json(200)}}));
        QVERIFY2(!r.isError, r.text.c_str());
        total = r.structured["total"].asInt();
        for (const auto& m : r.structured["items"].asArray()) {
            const std::string id = m["id"].asString();
            const Json& d = m["calibration_distribution"];
            QVERIFY2(d.isObject(), id.c_str());
            const auto* td = analysis::findTarget(prof.value(), "pop_rock", id);
            const bool suff = td && td->sufficient;
            QCOMPARE(d["sufficient"].asBool(), suff);
            QCOMPARE(d["known"].asInt(), static_cast<std::int64_t>(td ? td->known : 0));
            QCOMPARE(d["total"].asInt(), static_cast<std::int64_t>(td ? td->total : 0));
            if (!suff) {
                QVERIFY2(!d.contains("q50") && !d.contains("band_low"), d.dump().c_str());
            } else {
                ++sufficient;
                QCOMPARE(d["min"].asDouble(), td->min);
                QCOMPARE(d["q10"].asDouble(), td->q10);
                QCOMPARE(d["q25"].asDouble(), td->q25);
                QCOMPARE(d["q50"].asDouble(), td->q50);
                QCOMPARE(d["q75"].asDouble(), td->q75);
                QCOMPARE(d["q90"].asDouble(), td->q90);
                QCOMPARE(d["max"].asDouble(), td->max);
                QCOMPARE(d["band_low"].asDouble(), td->low);
                QCOMPARE(d["band_high"].asDouble(), td->high);
                QCOMPARE(d["band_degenerate"].asBool(), analysis::degenerateBand(*td));
                if (td->heldOutCoverage) QCOMPARE(d["held_out_coverage"].asDouble(), *td->heldOutCoverage);
                else QVERIFY2(d["held_out_coverage"].isNull(), d.dump().c_str());
            }
            ++seen;
        }
        if (r.structured["next_offset"].asInt() < 0) break;
    }
    QVERIFY(seen >= 100);
    QVERIFY(sufficient > 0);
    // Compact output carries it too.
    auto compact = f.call("evaluate.metrics", with(target(o), {{"style", Json("pop_rock")}, {"calibration_detail", Json(true)}, {"compact", Json(true)}}));
    QVERIFY2(!compact.isError && compact.structured["items"].asArray().at(0).contains("calibration_distribution"), compact.text.c_str());
    // The flag needs a style.
    auto bare = f.call("evaluate.metrics", with(target(o), {{"calibration_detail", Json(true)}}));
    QVERIFY(bare.isError && bare.text.find("mcp.evaluate.calibration_needs_style") != std::string::npos);
    // Off is the default output.
    auto plain = f.call("evaluate.metrics", with(target(o), {{"style", Json("pop_rock")}}));
    auto off = f.call("evaluate.metrics", with(target(o), {{"style", Json("pop_rock")}, {"calibration_detail", Json(false)}}));
    QVERIFY(!plain.isError && !off.isError);
    QCOMPARE(plain.structured.dump(), off.structured.dump());
    QVERIFY(plain.structured.dump().find("calibration_distribution") == std::string::npos);
}

// MG-2417 (PF-6): the registry's target ranges are genre-neutral. They equal the specs, building every profile leaves
// the registry export unchanged, evaluate.metrics gives the same advisory range with no style and with every style,
// and the catalogue states it. No product code is involved.
void TestMcpEvaluation::genreNeutralRanges() {
    const std::string before = analysis::registryJson();
    auto parsed = Json::parse(before);
    QVERIFY(parsed.ok());
    for (const auto& m : parsed.value()["metrics"].asArray()) {
        const auto* spec = analysis::findMetricSpec(m["id"].asString());
        QVERIFY2(spec, m["id"].asString().c_str());
        QCOMPARE(m["target_range"].asArray().at(0).asDouble(), spec->targetLow);
        QCOMPARE(m["target_range"].asArray().at(1).asDouble(), spec->targetHigh);
    }
    std::vector<std::string> names;
    for (const auto* list : {&analysis::genreWeightProfiles(), &analysis::presetWeightProfiles(), &analysis::extraWeightProfiles()})
        for (const auto& p : *list) names.push_back(p.name);
    for (const auto& n : names) (void)analysis::weightProfileFor(n);  // an error such as range.not_gated is not the point
    QCOMPARE(analysis::registryJson(), before);
    mgtest::McpWorkspaceFixture f({{"trio.mgl", kTrio}});
    const auto o = f.open("trio.mgl");
    auto none = f.call("evaluate.metrics", with(target(o), {{"limit", Json(200)}}));
    QVERIFY2(!none.isError, none.text.c_str());
    std::map<std::string, std::pair<double, double>> advisory;
    for (const auto& m : none.structured["items"].asArray())
        advisory[m["id"].asString()] = {m["advisory_low"].asDouble(), m["advisory_high"].asDouble()};
    QVERIFY(!advisory.empty());
    for (const auto& style : analysis::styleNames()) {
        auto r = f.call("evaluate.metrics", with(target(o), {{"style", Json(style)}, {"limit", Json(200)}}));
        QVERIFY2(!r.isError, (style + ": " + r.text).c_str());
        for (const auto& m : r.structured["items"].asArray()) {
            const auto it = advisory.find(m["id"].asString());
            QVERIFY2(it != advisory.end(), m["id"].asString().c_str());
            QVERIFY2(m["advisory_low"].asDouble() == it->second.first && m["advisory_high"].asDouble() == it->second.second,
                     (style + " " + it->first).c_str());
        }
    }
    QVERIFY(analysis::registryMarkdown().find("Target ranges are advisory, genre-neutral documentation defaults") != std::string::npos);
}

MG_QTEST_MAIN(test_mcp_evaluation, TestMcpEvaluation)
#include "test_mcp_evaluation.moc"
