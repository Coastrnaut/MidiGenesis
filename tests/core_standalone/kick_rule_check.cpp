// Qt-free check of MG-1687 (specs/1687-mg-1687-studio-window-musician-measure-part-5/contracts/kick-rule.md): the kick
// rule (kick-named drum tracks, the declared analysis.kick_keys, else GM 35/36), groove.kick_bass_alignment_v2 and the
// version 2 kick/bass relationship check. The pitch-24 kit fixture plays its kick on key 24 (as `lanes set --map 36=24`)
// and is compared with its key-36 twin. Links only mg_core.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/rhythm_relationship.h"
#include "midigenesis/core/score.h"

namespace {
using namespace mg;
int failures = 0;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); ++failures; } } while (0)

Note nt(Tick s, Tick d, int p, int v = 100) { return Note{0, s, d, p, v}; }

// Four bars at 480 PPQ: kick on every beat (key `kickKey`), snare (38) on 2 and 4, bass on beats 1 and 3 and on the "and"
// of 4; with `displace` the bass note of beat 3 of bar 1 sits 1 tick late.
Composition kit(int kickKey, bool displace = false, const std::string& drumName = "Drums") {
    Composition c;
    Track d;
    d.name = drumName;
    d.role = TrackRole::Drums;
    d.channel = 9;
    Track b;
    b.name = "Bass";
    b.role = TrackRole::Bass;
    b.channel = 1;
    for (int bar = 0; bar < 4; ++bar) {
        const Tick at = Tick(bar) * 1920;
        for (int beat = 0; beat < 4; ++beat) d.notes.push_back(nt(at + beat * 480, 60, kickKey));
        d.notes.push_back(nt(at + 480, 60, 38));
        d.notes.push_back(nt(at + 1440, 60, 38));
        b.notes.push_back(nt(at, 400, 36, 90));
        b.notes.push_back(nt(at + 960 + ((displace && bar == 1) ? 1 : 0), 400, 43, 90));
        b.notes.push_back(nt(at + 1680, 200, 45, 90));
    }
    c.tracks = {d, b};
    StableId id = 1;
    for (auto& t : c.tracks) {
        t.id = id++;
        for (auto& n : t.notes) n.id = id++;
    }
    return c;
}

analysis::MetricValue metric(const Composition& c, const std::string& id) {
    for (auto& v : analysis::computeAllMetrics(c))
        if (v.id == id) return v;
    std::fprintf(stderr, "metric %s not computed\n", id.c_str());
    ++failures;
    return {};
}

bool same(const analysis::MetricValue& a, const analysis::MetricValue& b) {
    return a.unknown == b.unknown && a.raw == b.raw && a.value == b.value && a.confidence == b.confidence;
}

void checks() {
    const std::string v1 = "groove.kick_bass_alignment", v2 = "groove.kick_bass_alignment_v2";
    const Composition twin = kit(36);
    const auto twin1 = metric(twin, v1), twin2 = metric(twin, v2);
    // Undeclared: v2 == v1 (FR-004) and names GM 35/36 (FR-005).
    CHECK(!twin1.unknown && same(twin1, twin2));
    CHECK(twin2.explanation.find("kicks: GM 35/36") != std::string::npos);
    // US1-1: the pitch-24 kit, declared, equals the key-36 twin; v1 stays unknown as before.
    Composition k24 = kit(24);
    k24.metadata["analysis.kick_keys"] = "24";
    const auto a1 = metric(k24, v1), a2 = metric(k24, v2);
    CHECK(a1.unknown && a1.explanation == "unknown: no kick (GM 35/36) onset on a drum track");
    CHECK(same(a2, twin2));
    CHECK(a2.explanation.find("kicks: declared keys 24") != std::string::npos);
    // Declared keys replace the fallback: declaring 24 on the key-36 twin finds no kick.
    Composition twinDeclared = twin;
    twinDeclared.metadata["analysis.kick_keys"] = "24";
    CHECK(metric(twinDeclared, v2).unknown);
    // US1-2: a kick-named drum track counts all its notes (here the whole kit is one lane, so every drum note is a kick).
    Composition lane = kit(24, false, "01 Kick");
    Track snare;
    snare.name = "02 Snare";
    snare.role = TrackRole::Drums;
    snare.channel = 9;
    for (auto& n : lane.tracks[0].notes)
        if (n.pitch == 38) snare.notes.push_back(n);
    std::erase_if(lane.tracks[0].notes, [](const Note& n) { return n.pitch == 38; });
    snare.id = 9000;
    lane.tracks.push_back(snare);
    const auto l2 = metric(lane, v2);
    CHECK(same(l2, twin2));
    CHECK(l2.explanation.find("kick-named tracks") != std::string::npos);
    CHECK(metric(lane, v1).unknown);
    // A non-drum track named kick is not a kick track.
    Composition kickBass = kit(24);
    kickBass.tracks[1].name = "Kick bass";
    kickBass.tracks[0].role = TrackRole::Drums;
    CHECK(metric(kickBass, v2).unknown);
    // Edge: an invalid declaration is ignored as a whole and said.
    for (const char* bad : {"24,x", "128", "", "24,,25", "-1"}) {
        Composition c = twin;
        c.metadata["analysis.kick_keys"] = bad;
        const auto v = metric(c, v2);
        CHECK(same(v, twin2));
        CHECK(v.explanation.find("analysis.kick_keys ignored") != std::string::npos);
    }
    {
        Composition c = k24;
        c.metadata["analysis.kick_keys"] = " 25 , 24 ";
        const auto rule = analysis::kickRuleOf(c);
        CHECK(rule.declared && rule.keys == std::vector<int>({24, 25}));
        CHECK(same(metric(c, v2), twin2));
    }
    CHECK(analysis::isKickNamedTrack(Track{.name = "Kick In"}) && analysis::isKickNamedTrack(Track{.name = "x", .group = "kicks"}));
    CHECK(!analysis::isKickNamedTrack(Track{.name = "Kickdrum"}));
    // US2: the version 2 check on the displaced pitch-24 kit equals the key-36 twin; version 1 sees no kicks.
    Composition d24 = kit(24, true);
    d24.metadata["analysis.kick_keys"] = "24";
    const Composition d36 = kit(36, true);
    const auto r36 = analysis::kickBassRelationship(d36, 0, 1, 0, 7680);
    const auto r24 = analysis::kickBassRelationshipV2(d24, 0, 1, 0, 7680);
    CHECK(r36.kickOnsets == 16 && r36.findings.size() == 1 && r36.findings[0].code == "rhythm.accent_displaced");
    CHECK(r24.version == 2 && r24.kickOnsets == r36.kickOnsets && r24.kickAccents == r36.kickAccents && r24.shared == r36.shared &&
          r24.complementary == r36.complementary && r24.findings.size() == r36.findings.size());
    CHECK(r24.findings.size() == 1 && r24.findings[0].code == r36.findings[0].code &&
          r24.findings[0].location.startTick == r36.findings[0].location.startTick);
    const auto r24v1 = analysis::kickBassRelationship(d24, 0, 1, 0, 7680);
    CHECK(r24v1.version == 1 && r24v1.kickOnsets == 0 && r24v1.findings.empty());
    // Undeclared: version 2 equals version 1.
    const auto r36v2 = analysis::kickBassRelationshipV2(d36, 0, 1, 0, 7680);
    CHECK(r36v2.kickOnsets == r36.kickOnsets && r36v2.shared == r36.shared && r36v2.findings.size() == r36.findings.size());
}
}  // namespace

MG_TEST_MAIN(kick_rule_check) {
    checks();
    if (failures != 0) {
        std::fprintf(stderr, "kick_rule_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("kick_rule_check: OK\n");
    return 0;
}
