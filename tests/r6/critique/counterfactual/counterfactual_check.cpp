// MG-748 (R6-161) core.r6_critique_counterfactual:
//  - the hand-built answer key (answer-key.json) is scored exactly by the pure pair scorer;
//  - the embedded mapping table equals tests/r6/critique/counterfactual/mapping.json byte for byte (LF) and its sha256
//    equals the frozen constant; a changed table is refused before any arm runs;
//  - every class and size planted twice on plan item 004 songs gives byte-identical songs and labels; the label names class,
//    size, track and bars, holds >= 2 edits, all inside the window on the labelled track, and the hashes agree;
//  - skip reasons: too_short, no_bass, no_chords, no_eligible_window (locked target track);
//  - the harness on one song: pairs scored, every arm offline or mock with cost 0, mock labelled `mock`, output
//    byte-identical across two runs. Qt-free, offline.
// Usage: r6_critique_counterfactual_check <repo root>
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <optional>
#include <set>
#include <string>

#include "midigenesis/analysis/critique_faults.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/critique_counterfactual.h"

using namespace mg;

namespace {

int failures = 0;
#define CHECK(cond)                                                                                   \
    do {                                                                                              \
        if (!(cond)) {                                                                                \
            std::printf("r6_critique_counterfactual_check: FAIL %s (line %d)\n", #cond, __LINE__); \
            ++failures;                                                                               \
        }                                                                                             \
    } while (0)

std::string lf(std::string s) {
    std::string o;
    for (char c : s)
        if (c != '\r') o += c;
    return o;
}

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

std::vector<orch::CfFinding> findingsOf(const Json& a) {
    std::vector<orch::CfFinding> out;
    for (const auto& f : a.asArray())
        out.push_back({f["metric"].asString(), static_cast<int>(f["bar"].asInt()), static_cast<int>(f["bars"].asInt()),
                       static_cast<int>(f["track_index"].asInt())});
    return out;
}

// A small hand score: `bars` bars of 4/4 quarter notes on a lead track, optionally a bass track and chords.
Composition handScore(int bars, bool bass, bool chords) {
    Composition c;
    const Tick bar = c.timeMap.ticksPerBar(0), beat = bar / 4;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    const int line[] = {60, 62, 64, 65, 67, 65, 64, 62};
    for (int b = 0; b < bars; ++b)
        for (int k = 0; k < 4; ++k) lead.notes.push_back(Note{c.allocateId(), b * bar + k * beat, beat, line[(b * 4 + k) % 8] + 12, 90});
    c.tracks.push_back(lead);
    if (bass) {
        Track t;
        t.id = c.allocateId();
        t.name = "BASS";
        t.role = TrackRole::Bass;
        t.channel = 1;
        for (int b = 0; b < bars; ++b) t.notes.push_back(Note{c.allocateId(), b * bar, bar, 36, 90});
        c.tracks.push_back(t);
    }
    if (chords)
        for (int b = 0; b < bars; ++b) c.chords.push_back(ChordEvent{b * bar, bar, "C", "I", 0, {0, 4, 7}, -1, false});
    Section s;
    s.label = "A";
    s.type = "verse";
    s.startBar = 0;
    s.bars = bars;
    c.sections.push_back(s);
    return c;
}

std::string skipReason(const Composition& c, const std::string& cls, int size) {
    auto r = analysis::plantCritiqueFault(c, {"hand", cls, size, 1});
    return r.ok() ? std::string("planted") : r.error().code;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_critique_counterfactual_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2) {
        std::printf("r6_critique_counterfactual_check: usage: r6_critique_counterfactual_check <repo root>\n");
        return 2;
    }
    const std::string root = argv[1];
    const std::string dir = root + "/tests/r6/critique/counterfactual/";

    // ---- answer key ----
    {
        auto t = readText(dir + "answer-key.json");
        CHECK(t.ok());
        auto key = Json::parse(t.ok() ? t.value() : std::string("{}"));
        CHECK(key.ok());
        int n = 0;
        if (key.ok())
            for (const auto& c : key.value()["cases"].asArray()) {
                std::vector<std::string> fam;
                for (const auto& m : c["family"].asArray()) fam.push_back(m.asString());
                const orch::CfPlace place{static_cast<int>(c["label"]["track_index"].asInt()), static_cast<int>(c["label"]["bar"].asInt()),
                                          static_cast<int>(c["label"]["bar_last"].asInt())};
                const auto s = orch::scorePair(static_cast<int>(c["song_bars"].asInt()), place, fam, findingsOf(c["faulted"]), findingsOf(c["original"]));
                const Json& e = c["expected"];
                const bool same = s.mentioned == e["mentioned"].asBool() && s.persisted == e["persisted"].asBool() &&
                                  std::fabs(s.baseline - e["baseline"].asDouble()) < 1e-12 &&
                                  s.findingsCounted == static_cast<int>(e["findings_counted"].asInt()) && s.pointsAway == e["points_away"].asBool();
                if (!same)
                    std::printf("r6_critique_counterfactual_check: case %s scored mentioned %d persisted %d baseline %.6f counted %d away %d\n",
                                c["id"].asString().c_str(), s.mentioned, s.persisted, s.baseline, s.findingsCounted, s.pointsAway);
                CHECK(same);
                ++n;
            }
        CHECK(n == 6);
        std::printf("r6_critique_counterfactual_check: answer key %d cases scored\n", n);
    }

    // ---- frozen mapping ----
    {
        auto t = readText(dir + "mapping.json");
        CHECK(t.ok());
        const std::string file = lf(t.ok() ? t.value() : std::string());
        CHECK(file == orch::frozenCritiqueMappingText());
        CHECK(sha256Hex(file) == orch::frozenCritiqueMappingSha256());
        auto m = orch::loadCritiqueMapping(file);
        CHECK(m.ok());
        if (m.ok()) {
            CHECK(m->metrics.size() == analysis::critiqueFaultClasses().size());
            CHECK(m->guardFacts.at("density_spike").empty() && m->guardFacts.at("flattened_velocity").empty());
        }
        std::string changed = file;
        changed.replace(changed.find("0.30"), 4, "0.25");  // a band moved after data were seen
        auto bad = orch::loadCritiqueMapping(changed);
        CHECK(!bad.ok() && bad.error().code == "counterfactual.mapping_changed");
        auto hc = handScore(16, true, true);
        auto run = orch::runCounterfactual(hc, changed, {});
        CHECK(!run.ok() && run.error().code == "counterfactual.mapping_changed");
    }

    // ---- planting: every class and size, twice ----
    auto song = compileSong(root + "/tests/fixtures/r6/main/songs/main-01.mgl");
    CHECK(song.has_value());
    if (!song) return 1;
    int planted = 0;
    for (const auto& cls : analysis::critiqueFaultClasses())
        for (int size : analysis::critiqueFaultSizes()) {
            const analysis::CritiqueFaultRequest req{"main-01", cls, size, 20261203};
            auto a = analysis::plantCritiqueFault(*song, req);
            auto b = analysis::plantCritiqueFault(*song, req);
            CHECK(a.ok() && b.ok());
            if (!a.ok() || !b.ok()) {
                std::printf("r6_critique_counterfactual_check: %s/%d not planted: %s\n", cls.c_str(), size, a.ok() ? "" : a.error().message.c_str());
                continue;
            }
            ++planted;
            const Json& L = a->label;
            CHECK(L.dump() == b->label.dump());
            CHECK(analysis::compositionSha256(a->output) == analysis::compositionSha256(b->output));
            CHECK(L["schema"].asString() == analysis::kCritiqueFaultLabelsSchema);
            CHECK(L["class"].asString() == cls && L["size"].asInt() == size);
            CHECK(L["bar_last"].asInt() - L["bar"].asInt() + 1 == size);
            CHECK(L["track"].isString() && L["track_index"].asInt() >= 0);
            CHECK(L["input_sha256"].asString() == analysis::compositionSha256(*song));
            CHECK(L["output_sha256"].asString() == analysis::compositionSha256(a->output));
            CHECK(L["input_sha256"].asString() != L["output_sha256"].asString());
            CHECK(L["edits"].size() >= 2);
            // every edit sits on the labelled track inside the window
            const auto ti = static_cast<std::size_t>(L["track_index"].asInt());
            const Track& t = a->output.tracks[ti];
            const Tick w0 = song->timeMap.barToTick(static_cast<int>(L["bar"].asInt()) - 1);
            const Tick w1 = song->timeMap.barToTick(static_cast<int>(L["bar_last"].asInt()));
            for (const auto& e : L["edits"].asArray()) {
                bool found = false;
                for (const auto& n : t.notes)
                    if (static_cast<std::int64_t>(n.id) == e["id"].asInt()) {
                        found = true;
                        CHECK(n.start >= w0 && n.start < w1);
                    }
                CHECK(found);
            }
            // other tracks unchanged
            for (std::size_t k = 0; k < song->tracks.size(); ++k)
                if (k != ti) CHECK(song->tracks[k] == a->output.tracks[k]);
        }
    CHECK(planted == 12);
    std::printf("r6_critique_counterfactual_check: %d of 12 class/size faults planted twice byte-identically\n", planted);

    // ---- skip reasons ----
    CHECK(skipReason(handScore(4, true, true), "leap_insertion", 8) == "critique_fault.too_short");
    CHECK(skipReason(handScore(8, false, true), "register_collision", 2) == "critique_fault.no_bass");
    CHECK(skipReason(handScore(8, false, true), "bass_non_chord_tones", 2) == "critique_fault.no_bass");
    CHECK(skipReason(handScore(8, true, false), "bass_non_chord_tones", 2) == "critique_fault.no_chords");
    CHECK(skipReason(handScore(8, true, true), "leap_insertion", 2) == "planted");
    {
        auto locked = handScore(8, true, true);
        for (auto& n : locked.tracks[0].notes) n.locked = true;
        CHECK(skipReason(locked, "leap_insertion", 2) == "critique_fault.no_eligible_window");
        locked.tracks[0].locked = true;
        for (auto& n : locked.tracks[0].notes) n.locked = false;
        CHECK(skipReason(locked, "flattened_velocity", 2) == "critique_fault.no_eligible_window");
    }

    // ---- the harness on one song ----
    // A development song at an off-list seed, and no scoring output printed: a registered song at a run seed would
    // plant and score pairs of E47's registered design (research no-peek audit, 2026-12-08).
    auto dev = compileSong(root + "/tests/fixtures/mgl/genres/pop.mgl");
    CHECK(dev.has_value());
    if (!dev) return 1;
    {
        orch::CounterfactualOptions o;
        o.songId = "dev-pop";
        o.seed = 7;
        o.classes = {"leap_insertion", "register_collision"};
        o.sizes = {2};
        auto r1 = orch::runCounterfactual(*dev, orch::frozenCritiqueMappingText(), o);
        auto r2 = orch::runCounterfactual(*dev, orch::frozenCritiqueMappingText(), o);
        CHECK(r1.ok() && r2.ok());
        if (r1.ok() && r2.ok()) {
            const Json& j = r1.value();
            CHECK(j.dump() == r2.value().dump());
            CHECK(j["schema"].asString() == orch::kCounterfactualSchema);
            CHECK(j["outcome"].asString() == "scored");
            CHECK(j["mapping_sha256"].asString() == orch::frozenCritiqueMappingSha256());
            CHECK(j["pairs"].size() == 2);
            CHECK(j["cost_usd"].asDouble() == 0.0);
            for (const auto& p : j["pairs"].asArray()) {
                CHECK(p["status"].asString() == "scored");
                for (const auto& arm : orch::counterfactualArms()) {
                    const Json& a = p["arms"][arm];
                    CHECK(a.isObject());
                    CHECK(a["cost_usd"].asDouble() == 0.0);
                    CHECK(a["label"].asString() == (arm == "mock" ? "mock" : "offline"));
                }
            }
            CHECK(j["summaries"].size() == orch::counterfactualArms().size());
        }
        // the mock arm reads back the critic's located findings
        const auto mapping = orch::loadCritiqueMapping(orch::frozenCritiqueMappingText());
        CHECK(mapping.ok());
        if (!mapping.ok()) return 1;
        const auto critic = orch::armFindings("critic@0.15", *dev, mapping.value(), "leap_insertion");
        const auto mock = orch::armFindings("mock", *dev, mapping.value(), "leap_insertion");
        CHECK(critic.size() == mock.size());
        for (std::size_t i = 0; i < critic.size() && i < mock.size(); ++i)
            CHECK(critic[i].metric == mock[i].metric && critic[i].bar == mock[i].bar && critic[i].bars == mock[i].bars &&
                  critic[i].trackIndex == mock[i].trackIndex);
        auto bad = orch::runCounterfactual(*dev, orch::frozenCritiqueMappingText(), [] {
            orch::CounterfactualOptions o;
            o.arms = {"oracle"};
            return o;
        }());
        CHECK(!bad.ok() && bad.error().code == "counterfactual.unknown_arm");
    }

    if (failures) {
        std::printf("r6_critique_counterfactual_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_critique_counterfactual_check: OK\n");
    return 0;
}
