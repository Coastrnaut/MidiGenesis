// MG-3041: every registered metric on each role's parts alone. One case for each CTest entry; the song is made up for
// this test.
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/role_metrics.h"

using namespace mg;

#define RM_CHECK(x) do { if (!(x)) { std::printf("role_metrics_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

Note noteAt(Tick start, Tick length, int pitch, int velocity = 90) {
    Note n;
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    n.velocity = velocity;
    return n;
}

// 8 bars in C major, C-Am-F-G twice, sections A (1-4) and B (5-8): drums, bass, lead.
Composition planted() {
    Composition c;
    c.keyDeclared = true;
    c.key = KeySignature{0, "major"};
    c.sections.push_back({"A", "verse", 0, 4});
    c.sections.push_back({"B", "chorus", 4, 4});
    const int roots[] = {0, 9, 5, 7};
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.root = roots[b % 4];
        ch.symbol = b % 4 == 1 ? "Am" : b % 4 == 0 ? "C" : b % 4 == 2 ? "F" : "G";
        c.chords.push_back(ch);
    }
    Track drums;
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    Track bass;
    bass.name = "Bass";
    bass.role = TrackRole::Bass;
    Track lead;
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    const int scale[] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int b = 0; b < 8; ++b) {
        for (int e = 0; e < 8; ++e) drums.notes.push_back(noteAt(b * kBar + e * kBeat / 2, kBeat / 4, e % 4 == 2 ? 38 : 36));
        for (int q = 0; q < 4; ++q) bass.notes.push_back(noteAt(b * kBar + q * kBeat, kBeat, 36 + roots[b % 4] + (q % 2 ? 7 : 0)));
        for (int e = 0; e < 8; ++e) lead.notes.push_back(noteAt(b * kBar + e * kBeat / 2, kBeat / 2, scale[(b + e) % 8]));
    }
    c.tracks = {drums, bass, lead};
    return c;
}

bool sameEntry(const analysis::ListedMetric& a, const analysis::ListedMetric& b) {
    return a.id == b.id && a.value == b.value && a.unknown == b.unknown && a.confidence == b.confidence && a.explanation == b.explanation;
}

int split() {
    const auto c = planted();
    const auto roles = analysis::roleOnlySongs(c);
    RM_CHECK(roles.size() == 3 && roles[0].role == "drums" && roles[1].role == "bass" && roles[2].role == "lead");
    RM_CHECK(roles[2].parts.size() == 1 && roles[2].parts[0] == "Lead" && roles[2].notes == 64);
    RM_CHECK(roles[0].song.tracks.size() == 1 && roles[0].song.chords.size() == 8 && roles[0].song.sections.size() == 2 && roles[0].song.keyDeclared);
    const auto j = analysis::roleMetricsJson(c);
    const auto full = analysis::listedMetricValues(c);
    RM_CHECK(j.asArray().size() == 3);
    for (const auto& r : j.asArray()) RM_CHECK(r["metrics"].asObject().size() == full.size() && r["metricCount"].asInt() == static_cast<std::int64_t>(full.size()));
    return 0;
}

int equal() {
    const auto c = planted();
    const auto full = analysis::listedMetricValues(c);
    bool drumsUnknown = false;
    for (const auto& r : analysis::roleOnlySongs(c)) {
        const auto values = analysis::listedMetricValues(r.song);
        RM_CHECK(values.size() == full.size());
        for (std::size_t i = 0; i < values.size(); ++i) RM_CHECK(values[i].id == full[i].id);
        if (r.role == "drums")
            for (const auto& v : values) drumsUnknown = drumsUnknown || v.unknown;
    }
    RM_CHECK(drumsUnknown);
    // Every entry of every role equals that of a song built by hand with that role's part alone.
    const auto roles = analysis::roleOnlySongs(c);
    const auto j = analysis::roleMetricsJson(c);
    RM_CHECK(roles.size() == 3 && j.asArray().size() == 3);
    for (std::size_t role = 0; role < 3; ++role) {
        Composition only = c;
        only.tracks = {c.tracks[role]};
        const auto byHand = analysis::listedMetricValues(only);
        const auto split = analysis::listedMetricValues(roles[role].song);
        const auto& entry = j.asArray()[role];
        RM_CHECK(entry["role"].asString() == roleName(c.tracks[role].role) && split.size() == byHand.size() && entry["metrics"].asObject().size() == byHand.size());
        for (std::size_t i = 0; i < byHand.size(); ++i) {
            const auto& v = byHand[i];
            RM_CHECK(sameEntry(v, split[i]) && entry["metrics"].contains(v.id));
            RM_CHECK(entry["metrics"][v.id] == analysis::listedMetricEntry(v));  // value, unknown, confidence, explanation
        }
    }
    return 0;
}

// The byRole array held against the role-only songs, built here by hand from the song.
bool reportFollowsTheSong(const Composition& c, const Json& j) {
    const auto full = analysis::listedMetricValues(c);
    std::set<std::string> rolesSeen;
    for (const auto& r : j.asArray()) {
        Composition only = c;
        only.tracks.clear();
        for (const auto& t : c.tracks)
            if (roleName(t.role) == r["role"].asString()) only.tracks.push_back(t);
        const auto values = analysis::listedMetricValues(only);
        const auto& metrics = r["metrics"];
        for (const auto& v : values) {
            if (!metrics.contains(v.id)) return false;
            if (metrics[v.id]["value"].asDouble(-99) != v.value || metrics[v.id]["unknown"].asBool(!v.unknown) != v.unknown) return false;
        }
        if (metrics.asObject().size() != full.size()) return false;
        rolesSeen.insert(r["role"].asString());
    }
    return rolesSeen.size() == 3;
}

int plantedCase() {
    const auto c = planted();
    const Json real = analysis::roleMetricsJson(c);
    RM_CHECK(reportFollowsTheSong(c, real));
    int rejected = 0;
    Json pf1 = real;  // one metric removed from the lead entry
    auto& leadMetrics = pf1.mutArray()[2]["metrics"].mutObject();
    leadMetrics.erase(leadMetrics.begin());
    rejected += reportFollowsTheSong(c, pf1) ? 0 : 1;
    Json pf2 = real;  // one lead value changed
    auto& lm = pf2.mutArray()[2]["metrics"].mutObject();
    for (auto& [id, e] : lm)
        if (!e["unknown"].asBool()) {
            e["value"] = Json(e["value"].asDouble() + 0.25);
            break;
        }
    rejected += reportFollowsTheSong(c, pf2) ? 0 : 1;
    Json pf3 = real;  // the unknown flag cleared on one unknown drums entry
    for (auto& [id, e] : pf3.mutArray()[0]["metrics"].mutObject())
        if (e["unknown"].asBool()) {
            e["unknown"] = Json(false);
            break;
        }
    rejected += reportFollowsTheSong(c, pf3) ? 0 : 1;
    RM_CHECK(rejected == 3);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(role_metrics_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "split") failed = split();
    if (wanted == "equal") failed = equal();
    if (wanted == "planted") failed = plantedCase();
    if (failed == 0) std::printf("role_metrics_check %s: OK\n", wanted.c_str());
    return failed;
}
