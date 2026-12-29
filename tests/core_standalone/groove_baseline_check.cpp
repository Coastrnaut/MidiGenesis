// MG-1233 groove baselines: a four-on-the-floor song with the bass on every kick measures 1 and lies far above its
// shuffled-pairing baseline; the baseline repeats for a seed and changes with another one. Planted failure: pairing whole
// bars at random returns the value, because all bars are alike. Also the style reference, the cases without a number and
// the shuffle's own rules. Qt-free (mg_core only), offline. Prints "groove_baseline_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/groove_baseline.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;
constexpr Tick BAR = 1920;
constexpr int kBars = 16;
const std::string kKickBass = "groove.kick_bass_alignment";

void note(Composition& c, Track& t, Tick start, int pitch, int velocity) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = Q / 2;
    n.pitch = pitch;
    n.velocity = velocity;
    t.notes.push_back(n);
}
Track newTrack(Composition& c, const std::string& name, TrackRole role, int channel) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    t.channel = channel;
    return t;
}
// Kick on every beat with the bass on it, accents on the first beat; sixteen equal bars.
Composition fourOnTheFloor() {
    Composition c;
    Track drums = newTrack(c, "Drums", TrackRole::Drums, 9);
    Track bass = newTrack(c, "Bass", TrackRole::Bass, 1);
    for (int beat = 0; beat < kBars * 4; ++beat) {
        const int velocity = beat % 4 == 0 ? 110 : 80;
        note(c, drums, beat * Q, 36, velocity);
        note(c, bass, beat * Q, 36, velocity);
    }
    c.tracks = {drums, bass};
    return c;
}
const GrooveBaselineEntry* entry(const GrooveBaselineReport& r, const std::string& id) {
    for (const auto& e : r.entries)
        if (e.metric.id == id) return &e;
    return nullptr;
}
double kickBass(const Composition& c) {
    for (const auto& v : computeGrooveDescriptors(c, rhythmSettingsFrom(c)))
        if (v.id == kKickBass && !v.unknown) return v.value;
    return -1.0;
}

int lockedGroove() {
    const Composition c = fourOnTheFloor();
    const std::string before = toJson(c).dump();
    const auto r = grooveBaseline(c);
    CHECK(toJson(c).dump() == before);
    CHECK(r.options.shuffles == 200 && r.entries.size() == 5);
    const auto* e = entry(r, kKickBass);
    CHECK(e && !e->metric.unknown && e->metric.value == 1.0);
    CHECK(e->baseline && e->baseline->drawsCounted == 200);
    CHECK(e->baseline->mean < 0.6 && e->baseline->shareAtOrAbove <= 0.05);
    CHECK(e->baseline->low <= e->baseline->mean && e->baseline->mean <= e->baseline->high && e->baseline->high < e->metric.value);
    std::printf("kick and bass: value %.4f, baseline %.4f (%.4f..%.4f)\n", e->metric.value, e->baseline->mean, e->baseline->low, e->baseline->high);

    // The values are those of the registry.
    const auto registry = computeSymbolicMetrics(c);
    for (const auto& x : r.entries) {
        const auto it = std::find_if(registry.begin(), registry.end(), [&](const MetricValue& v) { return v.id == x.metric.id; });
        CHECK(it != registry.end() && it->unknown == x.metric.unknown && it->value == x.metric.value);
        CHECK(!x.direction.empty());
        CHECK(x.baseline.has_value() == x.baselineReason.empty());
        CHECK(x.reference.has_value() == x.referenceReason.empty());
    }
    // Same seed, same report; another seed, other draws.
    CHECK(grooveBaselineJson(r).dump() == grooveBaselineJson(grooveBaseline(c)).dump());
    GrooveBaselineOptions other;
    other.seed = 7;
    const auto s = grooveBaseline(c, other);
    const Json first = grooveBaselineJson(r), second = grooveBaselineJson(s);
    CHECK(second["seed"].asInt() == 7 && first["descriptors"].dump() != second["descriptors"].dump());
    const auto* moved = entry(s, kKickBass);
    CHECK(moved && moved->baseline && moved->baseline->mean != e->baseline->mean);  // SC-002: another seed gives another mean

    // Planted failure: swapping whole bars of the bass leaves a loop as it is, so that baseline would equal the value.
    Composition swapped = c;
    for (auto& n : swapped.tracks[1].notes) n.start = (n.start + 5 * BAR) % (kBars * BAR);
    CHECK(kickBass(swapped) == e->metric.value);
    CHECK(kickBass(shuffledPairing(c, 20261212, 0)) < e->metric.value);
    return 0;
}

int shuffleRules() {
    const Composition c = fourOnTheFloor();
    Composition changed = c;  // four bars of 3/4 in the middle, every bar with its own pitch
    changed.timeMap.setMeter(4, 3, 4);
    changed.timeMap.setMeter(8, 4, 4);
    for (auto& n : changed.tracks[1].notes) n.pitch = 30 + changed.timeMap.tickToBar(n.start).bar;
    const Composition s = shuffledPairing(changed, 1, 0);
    CHECK(toJson(s).dump() == toJson(shuffledPairing(changed, 1, 0)).dump() && toJson(s).dump() != toJson(shuffledPairing(changed, 1, 1)).dump());
    CHECK(s.tracks[0] == changed.tracks[0]);  // the first part is kept
    CHECK(s.tracks[1].notes.size() == changed.tracks[1].notes.size());
    std::set<int> threeFour;
    for (const auto& n : s.tracks[1].notes) {
        const auto at = s.timeMap.tickToBar(n.start);
        CHECK(at.tickInBar % (Q / 4) == 0);
        const int from = n.pitch - 30;
        CHECK((from >= 4 && from < 8) == (at.bar >= 4 && at.bar < 8));  // bars trade places within one meter only
        if (from >= 4 && from < 8) threeFour.insert(from);
    }
    CHECK(threeFour.size() == 4);
    return 0;
}

int references() {
    Composition c = fourOnTheFloor();
    GrooveBaselineOptions few;
    few.shuffles = 5;
    auto r = grooveBaseline(c, few);
    CHECK(!entry(r, kKickBass)->reference && !entry(r, kKickBass)->referenceReason.empty());
    c.metadata["analysis.style"] = "house";
    r = grooveBaseline(c, few);
    const auto* e = entry(r, kKickBass);
    CHECK(e->reference && e->reference->target.style == "house" && e->reference->fit == TargetFit::Within);
    CHECK(e->reference->target.low == findStyleTarget("house", kKickBass)->low);
    c.metadata["analysis.style"] = "common_practice";  // a known style without a groove range
    r = grooveBaseline(c, few);
    CHECK(!entry(r, kKickBass)->reference && entry(r, kKickBass)->referenceReason.find("common_practice") != std::string::npos);
    return 0;
}

// An entry that shows the value only does not pass.
bool completeEntry(const Json& e) {
    for (const char* key : {"id", "value", "shuffled_baseline", "reference"})
        if (!e.asObject().count(key)) return false;
    return (!e["shuffled_baseline"].isNull() || e["baseline_reason"].isString()) && (!e["reference"].isNull() || e["reference_note"].isString());
}
int withoutNumbers() {
    const Composition c = fourOnTheFloor();
    GrooveBaselineOptions few;
    few.shuffles = 5;
    Composition noBass = c;
    noBass.tracks[1].role = TrackRole::Piano;
    const auto r = grooveBaseline(noBass, few);
    CHECK(entry(r, kKickBass)->metric.unknown && !entry(r, kKickBass)->baseline && !entry(r, kKickBass)->baselineReason.empty());
    CHECK(entry(r, "groove.onset_collision_density")->baseline);
    Composition one = c;
    one.tracks.pop_back();
    for (const auto& e : grooveBaseline(one, few).entries) CHECK(!e.baseline && !e.baselineReason.empty());
    for (const auto& e : grooveBaseline(Composition{}, few).entries) CHECK(e.metric.unknown && !e.baseline);
    for (const Composition& song : {c, noBass, one, Composition{}}) {
        const Json j = grooveBaselineJson(grooveBaseline(song, few));
        CHECK(j["schema"].asString() == "mg.groove_baseline/1" && j["descriptors"].asArray().size() == 5);
        for (const auto& e : j["descriptors"].asArray()) CHECK(completeEntry(e));
    }
    Json valueOnly = Json::object();
    valueOnly["id"] = kKickBass;
    valueOnly["value"] = Json(1.0);
    CHECK(!completeEntry(valueOnly));
    return 0;
}

}  // namespace

MG_TEST_MAIN(groove_baseline_check) {
    if (lockedGroove() || shuffleRules() || references() || withoutNumbers()) return 1;
    std::printf("groove_baseline_check: OK\n");
    return 0;
}
