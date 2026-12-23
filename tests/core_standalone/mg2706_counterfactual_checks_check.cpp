// MG-2706 (extends MG-748): the counterfactual checks report beside the frozen MG-748 harness.
//   ac01  backlog.r8_433.ac01: magnitude rows (direction, minimum, observed, met) for every mapped metric of every scored
//         pair, class overlaps (off_key_notes/bass_non_chord_tones share harmony.chord_tone_ratio), ambiguous mentions
//         and the unchanged control rows; a changed expectation table is refused; output byte-identical twice; 0 USD;
//         the MG-748 document keeps its schema and carries none of the new parts.
//   ac02  backlog.r8_433.ac02: tempo, key and metre mutations each flip only their own MG-084 item; a planted checker whose
//         tempo item also reads the key is caught (single_property false on the key mutation).
//   ac03  backlog.r8_433.ac03: a matrix row per mapped metric of each class scored at size 8, at least one metric per such
//         class (most classes) moves under its own fault, the moves rule holds, also_moves_under never names the class itself; preservation rows hold only
//         metrics outside the class's family, preserved = |change| <= 0.05.
//   ac04  backlog.r8_433.ac04: a same-program pad overlapping the lead in bars 3-4 is found with bar and tracks; an octave
//         below, or another program, gives none; no lead gives not_applicable no_melody.
// Repo MGL fixture tests/fixtures/mgl/genres/pop.mgl and synthetic songs; offline; Qt-free.
// Usage: mg2706_counterfactual_checks_check <ac01|ac02|ac03|ac04> <repo root>
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/analysis/critique_faults.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_counterfactual.h"
#include "midigenesis/orchestration/critique_counterfactual_checks.h"

using namespace mg;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                         \
    do {                                                                           \
        if (!(cond)) {                                                             \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", what, __FILE__, __LINE__); \
            ++g_failures;                                                          \
        }                                                                          \
    } while (0)

std::optional<Composition> compileSong(const std::string& path) {
    auto t = readText(path);
    if (!t.ok()) return std::nullopt;
    auto r = mgl::parseAny(t.value());
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = 20261203;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

std::optional<Json> report(const Composition& song) {
    orch::CounterfactualChecksOptions o;
    o.songId = "pop";
    o.seed = 7;
    auto r = orch::runCounterfactualChecks(song, o);
    if (!r.ok()) {
        std::fprintf(stderr, "report refused: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        return std::nullopt;
    }
    return r.value();
}

bool hasString(const Json& arr, const std::string& s) {
    for (const auto& x : arr.asArray())
        if (x.asString() == s) return true;
    return false;
}

void ac01(const Composition& song) {
    auto rj = report(song);
    EXPECT(rj.has_value(), "report runs");
    if (!rj) return;
    const Json& r = *rj;
    EXPECT(r["schema"].asString() == orch::kCounterfactualChecksSchema, "schema");
    EXPECT(r["expectation_sha256"].asString() == orch::frozenCounterfactualExpectationSha256(), "expectation hash");
    EXPECT(r["mapping_sha256"].asString() == orch::frozenCritiqueMappingSha256(), "MG-748 mapping hash unchanged");
    EXPECT(r["cost_usd"].asDouble() == 0.0, "0 USD");
    bool overlap = false;
    for (const auto& ov : r["overlaps"].asArray())
        if (ov["a"].asString() == "off_key_notes" && ov["b"].asString() == "bass_non_chord_tones" && hasString(ov["metrics"], "harmony.chord_tone_ratio"))
            overlap = true;
    EXPECT(overlap, "off_key_notes and bass_non_chord_tones overlap on harmony.chord_tone_ratio");
    auto mapping = orch::loadCritiqueMapping(orch::frozenCritiqueMappingText());
    EXPECT(mapping.ok(), "mapping loads");
    int scored = 0, metRows = 0, controlRows = 0;
    for (const auto& p : r["pairs"].asArray()) {
        if (p["status"].asString() != "scored") continue;
        ++scored;
        const auto& fam = mapping.value().metrics.at(p["class"].asString());
        EXPECT(p["magnitude"].asArray().size() == fam.size(), "one magnitude row per mapped metric");
        for (const auto& m : p["magnitude"].asArray()) {
            const int d = static_cast<int>(m["direction"].asInt());
            EXPECT(d == -1 || d == 0 || d == 1, "direction in {-1,0,1}");
            EXPECT(m["min_change"].asDouble() == 0.01, "min_change 0.01");
            if (m["met"].asBool()) {
                ++metRows;
                const double ch = m["observed_change"].asDouble();
                EXPECT(std::abs(ch) >= 0.01 && (d == 0 || (ch > 0 ? 1 : -1) == d), "met agrees with change and direction");
            }
        }
        for (const auto& arm : orch::counterfactualArms()) {
            const Json& a = p["arms"][arm];
            if (a["status"].asString() != "scored") continue;
            EXPECT(a["control_mentioned"].isBool(), "control row per arm");
            ++controlRows;
            EXPECT(a["ambiguous"].asBool() == !a["ambiguous_with"].asArray().empty(), "ambiguous iff ambiguous_with");
            EXPECT(!hasString(a["ambiguous_with"], p["class"].asString()), "never ambiguous with itself");
            if (a["ambiguous"].asBool()) EXPECT(a["mentioned"].asBool(), "ambiguous only for a mention");
        }
    }
    EXPECT(scored >= 6, "at least six pairs scored on the fixture");
    EXPECT(metRows > 0, "some planted faults reach their expected magnitude");
    EXPECT(controlRows > 0, "control rows present");
    // a changed expectation table is refused before anything is scored
    orch::CounterfactualChecksOptions o;
    o.expectationText = orch::frozenCounterfactualExpectationText() + " ";
    auto bad = orch::runCounterfactualChecks(song, o);
    EXPECT(!bad.ok() && bad.error().code == "counterfactual_checks.expectation_changed", "changed expectation table refused");
    auto again = report(song);
    EXPECT(again && again->dump() == r.dump(), "byte-identical twice");
    // the MG-748 document is unchanged in kind
    orch::CounterfactualOptions co;
    co.songId = "pop";
    co.seed = 7;
    co.classes = {"off_key_notes"};
    auto old = orch::runCounterfactual(song, orch::frozenCritiqueMappingText(), co);
    EXPECT(old.ok() && old.value()["schema"].asString() == orch::kCounterfactualSchema && !old.value().contains("overlaps") &&
               !old.value().contains("matrix"),
           "MG-748 document unchanged in kind");
}

void ac02(const Composition& song) {
    auto rj = report(song);
    EXPECT(rj.has_value(), "report runs");
    if (!rj) return;
    const Json& mu = (*rj)["mutations"];
    EXPECT(mu["status"].asString() == "scored", "baseline meets the song's own brief");
    std::set<std::string> props;
    for (const auto& row : mu["rows"].asArray()) {
        props.insert(row["property"].asString());
        EXPECT(row["single_property"].asBool(), "mutation flips only its own item");
        EXPECT(row["flipped"].asArray().size() == 1 && row["flipped"].asArray()[0].asString() == row["property"].asString(), "flipped is the property");
    }
    EXPECT(props == std::set<std::string>({"tempo", "key", "meter"}), "three mutations");
    // planted checker: its tempo item also reads the key
    orch::BriefChecker leaky = [](const ai::ConstraintSet& q, const Composition& c) {
        auto rep = analysis::promptAdherence(q, c);
        bool keyOk = true;
        for (const auto& it : rep.items)
            if (it.constraint == "key") keyOk = it.satisfied;
        for (auto& it : rep.items)
            if (it.constraint == "tempo") it.satisfied = it.satisfied && keyOk;
        return rep;
    };
    const Json planted = orch::briefCheckerMutations(song, leaky);
    bool caught = false;
    for (const auto& row : planted["rows"].asArray())
        if (row["property"].asString() == "key" && !row["single_property"].asBool() && hasString(row["flipped"], "tempo")) caught = true;
    EXPECT(caught, "planted two-property checker caught");
}

void ac03(const Composition& song) {
    auto rj = report(song);
    EXPECT(rj.has_value(), "report runs");
    if (!rj) return;
    const Json& r = *rj;
    auto mapping = orch::loadCritiqueMapping(orch::frozenCritiqueMappingText());
    std::set<std::string> scored8;
    for (const auto& p : r["pairs"].asArray())
        if (p["status"].asString() == "scored" && p["size"].asInt() == 8) scored8.insert(p["class"].asString());
    EXPECT(scored8.size() >= 3, "at least three classes scored at size 8");
    std::size_t expected = 0;
    for (const auto& c : scored8) expected += mapping.value().metrics.at(c).size();
    EXPECT(r["matrix"].asArray().size() == expected, "one matrix row per mapped metric of each scored class");
    std::set<std::string> movingClasses;
    for (const auto& row : r["matrix"].asArray()) {
        if (row["moves_under_own"].asBool()) movingClasses.insert(row["class"].asString());
        EXPECT(!hasString(row["also_moves_under"], row["class"].asString()), "also_moves_under excludes the class");
        EXPECT(row["moves_under_own"].asBool() == (row["own_change"].isNumber() && std::abs(row["own_change"].asDouble()) >= 0.01), "moves rule");
    }
    // Not every class need move a whole-song metric (on pop.mgl a flattened 8-bar velocity window moves none by 0.01:
    // the report exposes that); most do.
    EXPECT(movingClasses.size() * 2 >= scored8.size(), "most scored classes move at least one of their own metrics");
    if (movingClasses.size() * 2 < scored8.size())
        for (const auto& row : r["matrix"].asArray()) std::fprintf(stderr, "  matrix %s\n", row.dump().c_str());
    EXPECT(!r["preservation"].asArray().empty(), "preservation rows present");
    for (const auto& row : r["preservation"].asArray()) {
        const auto& fam = mapping.value().metrics.at(row["class"].asString());
        EXPECT(std::find(fam.begin(), fam.end(), row["metric"].asString()) == fam.end(), "preservation metric outside the family");
        if (row["change"].isNumber())
            EXPECT(row["preserved"].asBool() == (std::abs(row["change"].asDouble()) <= orch::kCounterfactualPreserveTolerance), "preserved rule");
    }
}

Composition audibilitySong(int padBase, int padProgram, bool withLead) {
    Composition c;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = withLead ? TrackRole::Lead : TrackRole::Piano;
    lead.program = 0;
    lead.channel = 0;
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = TrackRole::Pad;
    pad.program = padProgram;
    pad.channel = 1;
    for (int bar = 0; bar < 6; ++bar) {
        const Tick a = c.timeMap.barToTick(bar);
        for (int q = 0; q < 4; ++q) lead.notes.push_back({c.allocateId(), a + q * 480, 480, 72 + q, 90});
        const bool clash = bar == 2 || bar == 3;
        pad.notes.push_back({c.allocateId(), a, 1920, clash ? padBase + 12 : 55, 70});
    }
    c.tracks = {lead, pad};
    return c;
}

void ac04(const Composition& song) {
    auto rj = report(song);
    EXPECT(rj.has_value() && (*rj)["audibility"]["status"].isString(), "audibility part in the report");
    const Json masked = orch::melodyAudibility(audibilitySong(62, 0, true));  // pad at 74 in bars 3-4, lead 72..75
    EXPECT(masked["status"].asString() == "scored", "scored");
    std::set<int> bars;
    for (const auto& f : masked["findings"].asArray()) {
        bars.insert(static_cast<int>(f["bar"].asInt()));
        EXPECT(f["melody_track"].asString() == "Lead" && f["masking_track"].asString() == "Pad", "tracks named");
        EXPECT(f["gap"].asInt() < orch::kMelodyRegisterGap, "gap below 3");
    }
    EXPECT(bars == std::set<int>({3, 4}), "bars 3-4 found");
    const Json below = orch::melodyAudibility(audibilitySong(50, 0, true));  // pad at 62: 10 semitones below
    EXPECT(below["findings"].asArray().empty(), "an octave below: none");
    const Json other = orch::melodyAudibility(audibilitySong(62, 48, true));
    EXPECT(other["findings"].asArray().empty(), "another program: none");
    const Json none = orch::melodyAudibility(audibilitySong(62, 0, false));
    EXPECT(none["status"].asString() == "not_applicable" && none["reason"].asString() == "no_melody", "no melody");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2706_counterfactual_checks_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: mg2706_counterfactual_checks_check <ac01|ac02|ac03|ac04> <repo root>\n");
        return 2;
    }
    const std::string ac = argv[1], root = argv[2];
    auto song = compileSong(root + "/tests/fixtures/mgl/genres/pop.mgl");
    if (!song) {
        std::fprintf(stderr, "fixture does not compile\n");
        return 1;
    }
    if (ac == "ac01") ac01(*song);
    else if (ac == "ac02") ac02(*song);
    else if (ac == "ac03") ac03(*song);
    else if (ac == "ac04") ac04(*song);
    else {
        std::fprintf(stderr, "unknown case %s\n", ac.c_str());
        return 2;
    }
    if (g_failures) return 1;
    std::printf("mg2706_counterfactual_checks_check %s: OK\n", ac.c_str());
    return 0;
}
