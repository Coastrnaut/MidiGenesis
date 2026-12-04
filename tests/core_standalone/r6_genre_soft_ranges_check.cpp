// MG-661 (R6-049) Qt-free check core.r6_genre_soft_ranges: the genre specialist treats every range as soft. Style-metric
// targets outside their range carry the relative deviation and the soft penalty min(1, deviation / 0.25) and stay
// advisory info findings; human-referenced band targets (planted band sets built here around the song's measured value:
// inside, 5% outside, 100% outside) carry the band citation and the same soft treatment; every range target is flagged
// soft in the review JSON and the categorical targets are not; the built-in band set adds no band target; no review
// fails because of a range. Original inline MGL fixture (PPQ 96, 4/4), profile house.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/genre_specialist.h"
#include "midigenesis/orchestration/state.h"

namespace {
using namespace mg;
namespace orch = mg::orch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) { std::printf("FAIL %s\n", what.c_str()); ++failures; }
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-6; }

const char* kFixture =
    "MGL 1\nCOMPOSITION \"Soft range fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS { ENERGY 0.5 }\nSECTION B 4 BARS { ENERGY 0.7 }\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n"
    "TRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n";

bool projectFrom(const std::string& text, mgl::Project& p) {
    auto r = mgl::parseText(text);
    if (!r.ok()) return false;
    p.plan = *r.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) return false;
    p.score = *c.composition;
    return true;
}

const orch::GenreTarget* target(const orch::GenreReview& r, const std::string& id) {
    for (const auto& t : r.targets)
        if (t.id == id) return &t;
    return nullptr;
}
const orch::GenreFinding* finding(const orch::GenreReview& r, const std::string& targetId) {
    for (const auto& f : r.findings)
        if (f.code == "genre.target_missed" && f.target == targetId) return &f;
    return nullptr;
}

std::string bandFile(const std::string& metric, double low, double high) {
    Json doc = Json::object();
    doc["schema"] = Json(analysis::kStyleBandSchema);
    Json src = Json::object();
    src["source_key"] = Json("PLANTED-2:test:soft-range");
    src["quote"] = Json("planted test data, not a reference");
    src["locator"] = Json("planted");
    src["status"] = Json("band");
    doc["sources"] = Json(JsonArray{src});
    Json m = Json::object();
    m["source_key"] = Json("PLANTED-2:test:soft-range");
    m["measure"] = Json("planted measure");
    m["metric_id"] = Json(metric);
    m["definition_match"] = Json(true);
    m["reason"] = Json("planted exact match");
    doc["mapping"] = Json(JsonArray{m});
    Json b = Json::object();
    b["style"] = Json("house");
    b["metric_id"] = Json(metric);
    b["low"] = Json(low);
    b["high"] = Json(high);
    b["source_key"] = Json("PLANTED-2:test:soft-range");
    b["measure"] = Json("planted measure");
    b["quoted_low"] = Json("planted");
    b["quoted_high"] = Json("planted");
    b["scale"] = Json(1.0);
    b["locator"] = Json("planted");
    b["quote"] = Json("planted test data, not a reference");
    doc["bands"] = Json(JsonArray{b});
    return doc.dump();
}

bool isRange(const std::string& id) { return id == "tempo" || id == "harmonic_rhythm" || id.rfind("metric:", 0) == 0 || id.rfind("band:", 0) == 0; }

void softFlagsAndMetricTargets(const orch::Snapshot& snap) {
    orch::GenreOptions o;
    o.profile = "house";
    const auto r = orch::analyseGenre(snap, o);
    check(r.error.empty(), "house review has no error");
    check(r.metricStyle == "house", "metric style house");
    const auto values = analysis::computeAllMetrics(snap.project.score);
    int metricMissed = 0, metricMet = 0;
    for (const auto& t : r.targets) {
        check(t.soft == isRange(t.id), "soft flag of " + t.id);
        check(t.id.rfind("band:", 0) != 0, "built-in band set adds no band target: " + t.id);
        if (t.id.rfind("metric:", 0) != 0) continue;
        check(t.advisory, "metric target advisory");
        const std::string id = t.id.substr(7);
        const auto st = analysis::findStyleTarget("house", id);
        auto it = std::find_if(values.begin(), values.end(), [&](const analysis::MetricValue& v) { return v.id == id; });
        if (!st || it == values.end() || it->unknown) continue;
        double dev = gen::rangeDeviation(it->value, st->low, st->high);
        if (dev <= 1e-9) dev = 0.0;
        if (t.status == "missed") {
            ++metricMissed;
            check(t.deviation > 0 && near(t.deviation, dev), "metric deviation " + id);
            check(near(t.penalty, gen::softRangePenalty(dev)), "metric soft penalty " + id);
            const auto* f = finding(r, t.id);
            check(f && f->severity == orch::FindingSeverity::Info && f->explanation.find("soft target") != std::string::npos,
                  "metric finding is an info soft-target note " + id);
        } else if (t.status == "met") {
            ++metricMet;
            check(near(t.deviation, 0) && near(t.penalty, 0), "met metric 0/0 " + id);
        }
    }
    check(metricMissed >= 1, "fixture misses at least one house metric range");
    check(metricMet >= 1, "fixture meets at least one house metric range");
    const Json j = orch::genreReviewToJson(r);
    for (const auto& t : j["targets"].asArray()) {
        check(t.contains("soft"), "json target has soft");
        check(t["soft"].asBool() == isRange(t["id"].asString()), "json soft flag of " + t["id"].asString());
    }
    for (const char* cat : {"meter", "key_mode", "role:drums", "engine:BASS"}) {
        const auto* t = target(r, cat);
        check(t && !t->soft, std::string("categorical not soft: ") + cat);
    }
}

void bandTargets(const orch::Snapshot& snap) {
    const auto values = analysis::computeAllMetrics(snap.project.score);
    const analysis::MetricValue* pick = nullptr;
    for (const auto& v : values)
        if (!v.unknown && v.value > 0.2 && v.value < 0.9) { pick = &v; break; }
    check(pick != nullptr, "a known metric value in (0.2, 0.9)");
    if (!pick) return;
    const double v = pick->value;
    struct Case { const char* name; double low, high; const char* status; double dev; };
    const Case cases[] = {
        {"inside", 0.0, 1.0, "met", 0.0},
        {"slightly above", 0.0, v / 1.05, "missed", 0.05},
        {"far above", 0.0, v / 2.0, "missed", 1.0},
    };
    for (const auto& c : cases) {
        auto set = analysis::parseStyleBandSources(bandFile(pick->id, c.low, c.high));
        check(set.ok() && set.value().bands.size() == 1, std::string("planted band accepted: ") + c.name);
        if (!set.ok() || set.value().bands.size() != 1) continue;
        orch::GenreOptions o;
        o.profile = "house";
        o.styleBands = &set.value();
        const auto r = orch::analyseGenre(snap, o);
        check(r.error.empty(), std::string("no error with a band: ") + c.name);
        const auto* t = target(r, "band:" + pick->id);
        check(t != nullptr, std::string("band target present: ") + c.name);
        if (!t) continue;
        check(t->soft && t->advisory, std::string("band target soft and advisory: ") + c.name);
        check(t->status == c.status, std::string("band status: ") + c.name + " got " + t->status);
        check(near(t->deviation, c.dev), std::string("band deviation: ") + c.name);
        check(near(t->penalty, std::min(1.0, c.dev / gen::kSoftRangeFullDeviation)), std::string("band penalty: ") + c.name);
        check(t->source.find("PLANTED-2:test:soft-range") != std::string::npos && t->source.find("planted measure") != std::string::npos,
              std::string("band citation in source: ") + c.name);
        const auto* f = finding(r, t->id);
        if (std::string(c.status) == "missed") check(f && f->severity == orch::FindingSeverity::Info, std::string("band finding info: ") + c.name);
        else check(f == nullptr, "inside band has no finding");
        // the core score is unaffected by advisory band targets
        orch::GenreOptions plain;
        plain.profile = "house";
        const auto base = orch::analyseGenre(snap, plain);
        check(base.summary == r.summary, std::string("core summary unchanged by a band: ") + c.name);
    }
}
}  // namespace

MG_TEST_MAIN(r6_genre_soft_ranges_check) {
    mgl::Project p;
    if (!projectFrom(kFixture, p)) {
        std::printf("r6_genre_soft_ranges_check: fixture failed to compile\n");
        return 1;
    }
    const orch::Snapshot snap = orch::buildSnapshot(p, {}, 1, 0);
    softFlagsAndMetricTargets(snap);
    bandTargets(snap);
    if (failures) {
        std::printf("r6_genre_soft_ranges_check: %d failures\n", failures);
        return 1;
    }
    std::printf("r6_genre_soft_ranges_check: OK\n");
    return 0;
}
