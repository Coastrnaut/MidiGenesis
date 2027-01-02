// MG-668 (R6-007) core.r6_adherence_planted: Qt-free check of the adherence instrument (midigenesis/analysis/
// brief_adherence.h) on the frozen plan item 004 fixture main-01 (brief sidecar, MGL plan) and planted variants built in
// process: the unplanted baseline passes every field; a planted plan tempo, song tempo, transposed notes, merged
// sections (same length) and a chord-map-only change each fail on exactly their own field; the realised key comes from
// the notes only (a chord-map-only or declared-key-only change leaves it and its confidence identical); the shipped
// estimate is labelled; a song without chord map is not estimable on chords; output is byte-identical on repeat.
// Usage: r6_adherence_planted_check <source dir>. Prints "r6_adherence_planted_check: OK". Offline, no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    if (at != std::string::npos) text.replace(at, from.size(), to);
    return text;
}

std::string failedList(const Json& r) {
    std::string s;
    for (const auto& f : r["failed_fields"].asArray()) s += (s.empty() ? "" : ",") + f.asString();
    return s;
}

bool isDrum(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == 9; }

struct Ctx {
    std::string planText;
    AdherenceTargets brief;
    InstrumentPlan plan;
    Composition song;  // realised from the plan (seed 1)
};

Result<Json> report(const Ctx& c, const Composition& song, const AdherenceTargets* brief = nullptr) {
    return adherenceInstrumentJson(brief ? brief : &c.brief, c.plan, song);
}

int checkBriefReaders(const fs::path& src) {
    auto sidecar = adherenceTargetsFromText(readFile(src / "tests/fixtures/r6/main/sidecars/main-01.targets.json"));
    CHECK(sidecar.ok());
    CHECK(sidecar.value().source == "brief_targets" && *sidecar.value().tempo == 124 && sidecar.value().metre->first == 4);
    CHECK(sidecar.value().key->tonic == 0 && sidecar.value().key->scale == "major" && *sidecar.value().lengthBars == 40);
    CHECK(sidecar.value().sections->size() == 6 && (*sidecar.value().sections)[1].bars == 8);
    CHECK(sidecar.value().statedInText.size() == 5);
    auto b1 = adherenceTargetsFromText(R"({"schema":"midigenesis.brief/1","tempo":124,"meter":"4/4","key":"C major","duration_seconds":77})");
    CHECK(b1.ok() && b1.value().source == "brief" && *b1.value().tempo == 124 && *b1.value().lengthSeconds == 77);
    auto notJson = adherenceTargetsFromText("MGL 1\nTEMPO 120\n");
    CHECK(!notJson.ok() && notJson.error().code == "adherence.brief.type");
    auto unknown = adherenceTargetsFromText(R"({"schema":"midigenesis.r6.brief_targets.v1","brief_id":"x","colour":1})");
    CHECK(!unknown.ok() && unknown.error().code == "adherence.brief.field");
    auto badKey = adherenceTargetsFromText(R"({"schema":"midigenesis.r6.brief_targets.v1","key":{"value":"H major","stated_in_text":true}})");
    CHECK(!badKey.ok() && badKey.error().code == "adherence.brief.value");
    auto badPlan = instrumentPlanFromMgl("MGL 1\nTEMPO fast\n");
    CHECK(!badPlan.ok() && badPlan.error().code == "adherence.plan.load");
    return 0;
}

int checkPlanted(const Ctx& c) {
    // ---- baseline: every field passes ----
    auto base = report(c, c.song);
    CHECK(base.ok());
    const Json& b = base.value();
    std::printf("baseline: outcome=%s failed=[%s] realised=%s (%.3f) shipped=%s\n", b["outcome"].asString().c_str(), failedList(b).c_str(),
                b["realised_key"]["key"].asString().c_str(), b["realised_key"]["confidence"].asDouble(), b["shipped"]["key"].asString().c_str());
    CHECK(b["schema"].asString() == kInstrumentSchema && b["outcome"].asString() == "pass" && b["failed_fields"].asArray().empty());
    for (const char* f : {"tempo", "metre", "key", "length", "sections"}) {
        CHECK(b["plan_vs_brief"][f]["pass"].asBool());
        CHECK(b["plan_vs_brief"][f]["stated_in_text"].isBool());
    }
    for (const char* f : {"tempo", "metre", "key", "length", "sections", "chords"}) CHECK(b["score_vs_plan"][f]["pass"].asBool());
    CHECK(b["score_vs_plan"]["tempo"]["margin"].asDouble() == 0.0 && b["score_vs_plan"]["chords"]["margin"].asDouble() == 0.0);
    CHECK(b["realised_key"]["evidence"].asString() == "notes_only" && b["shipped"]["label"].asString() == "shipped");
    CHECK(b["shipped"]["evidence"].asString() == "notes_and_final_chord");
    CHECK(b["chord_fit"]["threshold_status"].asString() == "uncalibrated" && !b["chord_fit"]["tracks"].asArray().empty());
    for (const auto& t : b["chord_fit"]["tracks"].asArray()) CHECK(t["role"].asString() != "drums");
    // Byte-identical on repeat.
    CHECK(report(c, c.song).value().dump() == b.dump());

    // ---- planted plan tempo (+8 BPM): plan_vs_brief.tempo only ----
    auto tempoPlan = instrumentPlanFromMgl(replaced(c.planText, "TEMPO 124", "TEMPO 132"));
    CHECK(tempoPlan.ok());
    auto rp = adherenceInstrumentJson(&c.brief, tempoPlan.value(), tempoPlan.value().realised);
    CHECK(rp.ok());
    std::printf("planted plan tempo: failed=[%s]\n", failedList(rp.value()).c_str());
    CHECK(failedList(rp.value()) == "plan_vs_brief.tempo");
    CHECK(rp.value()["plan_vs_brief"]["tempo"]["margin"].asDouble() == 8.0);

    // ---- planted song tempo: score_vs_plan.tempo only ----
    auto rs = report(c, tempoPlan.value().realised);
    CHECK(rs.ok());
    std::printf("planted song tempo: failed=[%s] margin=%g\n", failedList(rs.value()).c_str(), rs.value()["score_vs_plan"]["tempo"]["margin"].asDouble());
    CHECK(failedList(rs.value()) == "score_vs_plan.tempo");
    CHECK(rs.value()["score_vs_plan"]["tempo"]["margin"].asDouble() == 8.0);

    // ---- planted key: pitched notes up two semitones, chord map and declared key kept ----
    Composition up = c.song;
    for (auto& t : up.tracks)
        if (!isDrum(t))
            for (auto& n : t.notes) n.pitch += 2;
    auto rk = report(c, up);
    CHECK(rk.ok());
    std::printf("planted key: failed=[%s] realised=%s\n", failedList(rk.value()).c_str(), rk.value()["realised_key"]["key"].asString().c_str());
    CHECK(failedList(rk.value()) == "score_vs_plan.key");
    CHECK(rk.value()["score_vs_plan"]["key"]["margin"].asDouble() == 2.0);
    CHECK(rk.value()["declared_key"].asString() == b["declared_key"].asString());  // the declared key still matches, yet the key fails

    // ---- planted section count: two 8-bar sections merged into one 16-bar section, same length ----
    Composition merged = c.song;
    CHECK(merged.sections.size() == 6);
    merged.sections[1].bars += merged.sections[2].bars;
    merged.sections.erase(merged.sections.begin() + 2);
    auto rm = report(c, merged);
    CHECK(rm.ok());
    std::printf("planted sections: failed=[%s]\n", failedList(rm.value()).c_str());
    CHECK(failedList(rm.value()) == "score_vs_plan.sections");
    CHECK(rm.value()["score_vs_plan"]["sections"]["margin"].asDouble() == -1.0);
    CHECK(rm.value()["score_vs_plan"]["length"]["pass"].asBool());

    // ---- planted chords: chord map only (every chord up a semitone) ----
    Composition chords = c.song;
    CHECK(!chords.chords.empty());
    for (auto& ch : chords.chords) {
        ch.root = (ch.root + 1) % 12;
        for (auto& pc : ch.pitchClasses) pc = (pc + 1) % 12;
        ch.symbol.clear();
    }
    auto rc = report(c, chords);
    CHECK(rc.ok());
    std::printf("planted chords: failed=[%s] shipped=%s\n", failedList(rc.value()).c_str(), rc.value()["shipped"]["key"].asString().c_str());
    CHECK(failedList(rc.value()) == "score_vs_plan.chords");
    CHECK(rc.value()["score_vs_plan"]["chords"]["margin"].asDouble() == static_cast<double>(c.plan.realised.chords.size()));
    // The realised key never reads the chord map.
    CHECK(rc.value()["realised_key"].dump() == b["realised_key"].dump());
    CHECK(rc.value()["score_vs_plan"]["key"].dump() == b["score_vs_plan"]["key"].dump());
    CHECK(estimateKey(chords, KeyEvidence::NotesOnly).correlation == estimateKey(c.song, KeyEvidence::NotesOnly).correlation);

    // ---- declared key only: the verdict and the realised key are unchanged ----
    Composition declared = c.song;
    declared.key = KeySignature{6, "minor"};
    auto rd = report(c, declared);
    CHECK(rd.ok() && rd.value()["outcome"].asString() == "pass");
    CHECK(rd.value()["realised_key"].dump() == b["realised_key"].dump() && rd.value()["declared_key"].asString() != b["declared_key"].asString());

    // ---- no chord map: chords and chord fit are not estimable, never pass ----
    Composition bare = c.song;
    bare.chords.clear();
    auto rn = report(c, bare);
    CHECK(rn.ok() && rn.value()["score_vs_plan"]["chords"]["pass"].isNull() && rn.value()["score_vs_plan"]["chords"]["reason"].asString() == "no chord map");
    for (const auto& t : rn.value()["chord_fit"]["tracks"].asArray()) CHECK(t["pass"].isNull());
    CHECK(rn.value()["outcome"].asString() == "pass");  // a null field is skipped, not failed

    // ---- no brief: no plan_vs_brief part ----
    auto nb = adherenceInstrumentJson(nullptr, c.plan, c.song);
    CHECK(nb.ok() && nb.value()["plan_vs_brief"].isNull() && nb.value()["outcome"].asString() == "pass");
    return 0;
}

int checkSeedAndModes(const fs::path& src, const Ctx& c) {
    // The plan's chord map does not depend on the compile seed.
    const auto load = mgl::loadPlanSource(c.planText);
    CHECK(load.document.has_value());
    mgl::CompileOptions o;
    o.seed = 2;
    auto seed2 = mgl::compile(*load.document, o);
    CHECK(seed2.ok() && seed2.composition->chords == c.plan.realised.chords);
    // A mode that the estimate can't name is not judged (MG-4920); MG-1054 had compared tonic and pitch-class set.
    auto modal = instrumentPlanFromMgl(readFile(src / "tests/fixtures/r6/main/songs/main-06.mgl"));
    CHECK(modal.ok() && modal.value().targets.key->scale == "mixolydian");
    auto rm = adherenceInstrumentJson(nullptr, modal.value(), modal.value().realised);
    CHECK(rm.ok() && rm.value()["score_vs_plan"]["key"]["rule"].asString() == "modes_not_judged_v2");
    CHECK(rm.value()["score_vs_plan"]["key"]["pass"].isNull() && rm.value()["outcome"].asString() == "pass");
    std::printf("modal main-06: realised=%s key pass=%s\n", rm.value()["realised_key"]["key"].asString().c_str(),
                rm.value()["score_vs_plan"]["key"]["pass"].dump().c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_adherence_planted_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_adherence_planted_check <source dir>\n");
        return 2;
    }
    const fs::path src = fs::path(argv[1]);
    if (int r = checkBriefReaders(src)) return r;
    Ctx c;
    c.planText = readFile(src / "tests/fixtures/r6/main/songs/main-01.mgl");
    auto brief = adherenceTargetsFromText(readFile(src / "tests/fixtures/r6/main/sidecars/main-01.targets.json"));
    CHECK(brief.ok());
    c.brief = brief.value();
    auto plan = instrumentPlanFromMgl(c.planText);
    CHECK(plan.ok());
    c.plan = plan.value();
    c.song = instrumentPlanFromMgl(c.planText).value().realised;
    if (int r = checkPlanted(c)) return r;
    if (int r = checkSeedAndModes(src, c)) return r;
    std::printf("r6_adherence_planted_check: OK\n");
    return 0;
}
