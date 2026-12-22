// MG-1875 core.r6_varied_repeat_levels: the varied-repeat plant at the fixture levels (varied fractions 0, 0.25, 0.5
// and 1, one seed) on a song built here. An independent recount on the output (counting code here, not in the planter)
// pairs each repeat note with its source note at the same section offset, track, length and velocity; a pair whose
// pitches differ is varied. The recount must equal the label (repeat_notes, varied_notes, achieved_fraction), V must be
// floor(f * N + 0.5), drum notes are never varied, a planted label defect is reported, the same request gives the same
// bytes, and bad fractions and a one-section song are refused by code. No band is claimed. Qt-free, offline.
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/transform_suite.h"

namespace an = mg::analysis;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL %s\n", what.c_str());
    }
}

bool pitchedTrack(const mg::Track& t) { return t.channel != 9 && t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion; }

mg::Composition fixtureSong(int sections) {
    mg::Composition c;
    c.title = "varied repeat fixture";
    const mg::Tick bar = c.timeMap.barToTick(1), eighth = bar / 8;
    for (int s = 0; s < sections; ++s) {
        mg::Section sec;
        sec.label = s == 0 ? "A" : "B";
        sec.type = "custom";
        sec.startBar = s * 4;
        sec.bars = 4;
        c.sections.push_back(sec);
    }
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "LEAD";
    lead.role = mg::TrackRole::Lead;
    lead.channel = 0;
    mg::Track drums;
    drums.id = c.allocateId();
    drums.name = "KIT";
    drums.role = mg::TrackRole::Drums;
    drums.channel = 9;
    for (int s = 0; s < sections; ++s)
        for (int i = 0; i < 32; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = (s * 4) * bar + i * eighth;
            n.duration = eighth / 2;
            n.pitch = 60 + (i * 5 + s * 3) % 19;
            n.velocity = 70 + (i % 5) * 5;
            lead.notes.push_back(n);
            if (i % 2 == 0) {
                mg::Note d = n;
                d.id = c.allocateId();
                d.pitch = 36 + (i % 4);
                drums.notes.push_back(d);
            }
        }
    c.tracks.push_back(lead);
    c.tracks.push_back(drums);
    return c;
}

struct Recount {
    std::int64_t repeat = 0, varied = 0;
    std::vector<std::string> problems;
};

// Independent recount from the label's source and occurrence windows only.
Recount recount(const mg::Composition& in, const mg::Composition& out, const mg::Json& L) {
    Recount r;
    const mg::Tick S = L["source"]["start_tick"].asInt(), SE = L["source"]["end_tick"].asInt();
    const mg::Tick T = L["occurrences"].asArray().front()["start_tick"].asInt();
    for (std::size_t ti = 0; ti < out.tracks.size(); ++ti) {
        const mg::Track& src = in.tracks[ti];
        const mg::Track& dst = out.tracks[ti];
        std::map<std::tuple<mg::Tick, mg::Tick, int>, int> source;  // (offset, length, velocity) -> pitch
        for (const auto& n : src.notes)
            if (n.start >= S && n.start < SE) source[{n.start - S, n.duration, n.velocity}] = n.pitch;
        for (const auto& n : dst.notes) {
            if (n.start < T || n.start >= T + (SE - S)) continue;
            const auto it = source.find({n.start - T, n.duration, n.velocity});
            if (it == source.end()) {
                r.problems.push_back(dst.name + ": a repeat note has no source note");
                continue;
            }
            const bool differs = it->second != n.pitch;
            if (!pitchedTrack(dst)) {
                if (differs) r.problems.push_back(dst.name + ": a drum note was varied");
                continue;
            }
            ++r.repeat;
            if (differs) ++r.varied;
            if (differs && std::abs(it->second - n.pitch) != 2) r.problems.push_back(dst.name + ": a varied note is not a whole step");
        }
    }
    const auto& p = L["params"];
    if (p["repeat_notes"].asInt() != r.repeat) r.problems.push_back("repeat_notes differs from the recount");
    if (p["varied_notes"].asInt() != r.varied) r.problems.push_back("varied_notes differs from the recount");
    if (r.repeat > 0 && p["achieved_fraction"].asDouble() != static_cast<double>(r.varied) / static_cast<double>(r.repeat))
        r.problems.push_back("achieved_fraction differs from the recount");
    if (static_cast<std::int64_t>(L["changes"]["varied_notes"].asArray().size()) != r.varied)
        r.problems.push_back("changes.varied_notes differs from the recount");
    return r;
}

}  // namespace

MG_TEST_MAIN(r6_varied_repeat_check) {
    const mg::Composition song = fixtureSong(2);
    const std::uint64_t seed = 20261222;
    const double levels[] = {0.0, 0.25, 0.5, 1.0};
    bool defectTried = false;
    for (double f : levels) {
        const std::string tag = "f=" + std::to_string(f);
        auto res = an::plantVariedRepeat(song, {"fixture", f, seed});
        check(res.ok(), tag + ": planted");
        if (!res.ok()) continue;
        const auto& L = res.value().label;
        const Recount rc = recount(song, res.value().output, L);
        for (const auto& m : rc.problems) check(false, tag + ": " + m);
        check(rc.repeat == 32, tag + ": 32 pitched repeat notes (got " + std::to_string(rc.repeat) + ")");
        check(rc.varied == static_cast<std::int64_t>(std::floor(f * 32 + 0.5)), tag + ": V = floor(f * N + 0.5)");
        check(L["transform"].asString() == "varied_repeat" && L["params"]["varied_fraction"].asDouble() == f, tag + ": label names the request");
        check(!L["params"].contains("band") && !L["params"].contains("tolerance"), tag + ": no band claimed");
        check(L["output_sha256"].asString() == an::compositionSha256(res.value().output), tag + ": output hash");
        auto again = an::plantVariedRepeat(song, {"fixture", f, seed});
        check(again.ok() && again.value().label.dump() == L.dump() &&
                  an::compositionSha256(again.value().output) == an::compositionSha256(res.value().output),
              tag + ": deterministic");
        if (!defectTried && rc.varied > 0) {
            defectTried = true;
            mg::Json bad = L;
            bad["params"]["varied_notes"] = rc.varied + 1;
            check(!recount(song, res.value().output, bad).problems.empty(), "a label with varied_notes + 1 is reported");
        }
    }
    check(defectTried, "defect planted");
    for (double f : {-0.1, 1.1, std::nan("")}) {
        auto r = an::plantVariedRepeat(song, {"fixture", f, seed});
        check(!r.ok() && r.error().code == "transform.bad_fraction", "bad fraction refused");
    }
    auto one = an::plantVariedRepeat(fixtureSong(1), {"fixture", 0.5, seed});
    check(!one.ok() && one.error().code == "transform.no_source", "one-section song refused");
    if (failures == 0) std::printf("r6_varied_repeat_check: OK (4 fixture levels, recount = label, defect caught)\n");
    return failures == 0 ? 0 : 1;
}
