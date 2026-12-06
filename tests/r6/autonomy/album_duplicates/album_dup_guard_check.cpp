// MG-746 (R6-102) core.r6_album_dup_guard: planted near-copies are flagged on the right pair and span, unplanted
// frozen songs are not. Album: frozen R6-004 songs main-01..main-04 (album ids one..four). Unplanted: verdict clear, 0
// flags; the largest whole and span values per representation are printed (the record behind the provisional
// thresholds). Planted: the LEAD of main-01 bars 13-20 (CHORUS_1) copied into main-03 at bar 21 (VERSE_2) as a
// transposed (+3), re-rhythmed or re-voiced copy, or every pitched track of those bars transplanted unchanged: the pair
// (one, three) is flagged with a span flag whose span in main-01 is a LEAD chorus span and whose span in main-03 is a
// copy track span overlapping bars 21-28; transpose by interval or contour, re-rhythm by contour; the re-voiced copy
// is flagged while the near-literal top-line reference screen reports no hit on the copy track. Every report names
// the versions and the three provisional thresholds; reruns are byte-identical; each album runs in under 60 s.
// Usage: album_dup_guard_check <tests/fixtures>
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "album_dup_fixture.h"
#include "midigenesis/analysis/album_duplicates.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

bool overlaps(const DupSpanRef& s, int from, int to) { return s.bar <= to && s.barLast >= from; }

// A span flag of pair (one, three) whose main-01 side is a LEAD chorus span and whose main-03 side is a copy track span
// overlapping bars 21-28, by one of `reprs`.
const DupFlag* plantedFlag(const AlbumDupReport& r, const std::vector<SimRepr>& reprs) {
    for (const auto& p : r.pairs) {
        if (p.a != "one" || p.b != "three") continue;
        for (const auto& f : p.flags) {
            if (f.kind != "span" || !f.spanA || !f.spanB) continue;
            if (std::find(reprs.begin(), reprs.end(), f.repr) == reprs.end()) continue;
            const bool aOk = f.spanA->track.rfind("LEAD", 0) == 0 && (f.spanA->label == "CHORUS_1" || f.spanA->label == "CHORUS_2");
            const bool aAny = f.spanA->label == "CHORUS_1" || f.spanA->label == "CHORUS_2";
            const bool bOk = f.spanB->track.rfind("copy", 0) == 0 && overlaps(*f.spanB, 21, 28);
            if ((aOk || aAny) && bOk) return &f;
        }
    }
    return nullptr;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_dup_guard_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_dup_guard_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songsDir = fs::path(argv[1]) / "r6/main/songs";
    std::vector<Composition> base;
    for (const char* n : {"main-01", "main-02", "main-03", "main-04"}) {
        auto c = dupfix::compileSong(songsDir / (std::string(n) + ".mgl"));
        CHECK_MSG(c.has_value(), n);
        base.push_back(std::move(*c));
    }
    const char* ids[] = {"one", "two", "three", "four"};
    const auto run = [&](const std::vector<Composition>& songs, double* secs) {
        std::vector<AlbumSongInput> in;
        for (std::size_t i = 0; i < songs.size(); ++i) in.push_back({ids[i], &songs[i]});
        const auto t0 = std::chrono::steady_clock::now();
        auto r = albumDuplicates(in, {});
        if (secs) *secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        return r;
    };

    // ---- thresholds are provisional and named in every report ----
    CHECK(albumDupThresholds().size() == 3);

    // ---- unplanted album ----
    double secs = 0.0;
    auto clean = run(base, &secs);
    CHECK_MSG(clean.ok(), clean.ok() ? "" : clean.error().message);
    std::printf("unplanted album: %.1f s, %zu pairs\n", secs, clean->pairs.size());
    CHECK(secs < 60.0);
    CHECK(clean->pairs.size() == 6);
    {
        std::map<SimRepr, double> wholeMax, spanMax;
        for (const auto& p : clean->pairs)
            for (const auto& w : p.whole)
                if (w.known) wholeMax[w.repr] = std::max(wholeMax[w.repr], w.resemblance);
        const Json j = albumDuplicatesJson(clean.value());
        for (const auto& p : j["pairs"].asArray())
            if (p.contains("span_max"))
                for (const auto& [k, v] : p["span_max"].asObject())
                    if (v.isNumber()) spanMax[*simReprFromName(k)] = std::max(spanMax[*simReprFromName(k)], v.asDouble());
        for (const auto& t : albumDupThresholds())
            std::printf("unplanted max %s: whole %.6f (threshold %.2f), span %.6f (threshold %.2f)\n", simReprName(t.repr),
                        wholeMax[t.repr], t.whole, spanMax[t.repr], t.span);
    }
    for (const auto& p : clean->pairs) {
        for (const auto& f : p.flags)
            std::fprintf(stderr, "unexpected flag %s-%s %s %s %.4f %s|%s\n", p.a.c_str(), p.b.c_str(), f.kind.c_str(),
                         simReprName(f.repr), f.value, f.spanA ? (f.spanA->track + " " + f.spanA->label).c_str() : "",
                         f.spanB ? (f.spanB->track + " " + f.spanB->label).c_str() : "");
        CHECK(p.flags.empty() && p.verdict == "clear");
    }
    CHECK(clean->verdict == "clear");
    {
        const Json j = albumDuplicatesJson(clean.value());
        CHECK(j["schema"].asString() == kAlbumDupSchema);
        CHECK(j["detector"]["guard_version"].asString() == kAlbumDupVersion);
        CHECK(j["detector"]["representations_version"].asString() == kSimilarityReprVersion);
        CHECK(j["thresholds"].asArray().size() == 3);
        for (const auto& t : j["thresholds"].asArray()) CHECK(t["status"].asString() == "provisional");
        CHECK(j["pairs"].asArray()[0]["reference"]["detector"].isString());
        CHECK(j.dump() == albumDuplicatesJson(run(base, nullptr).value()).dump());
    }

    // ---- planted copies ----
    struct Case { dupfix::CopyKind kind; std::vector<SimRepr> reprs; };
    const std::vector<Case> cases = {
        {dupfix::CopyKind::Transpose, {SimRepr::Interval, SimRepr::Contour}},
        {dupfix::CopyKind::ReRhythm, {SimRepr::Contour}},
        {dupfix::CopyKind::InnerVoice, {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset}},
        {dupfix::CopyKind::Transplant, {SimRepr::Interval, SimRepr::Contour, SimRepr::Onset}},
    };
    for (const auto& cs : cases) {
        std::vector<Composition> songs = base;
        dupfix::copySpan(base[0], "LEAD", 13, 8, songs[2], 21, cs.kind);
        auto r = run(songs, &secs);
        CHECK_MSG(r.ok(), r.ok() ? "" : r.error().message);
        const DupFlag* f = plantedFlag(r.value(), cs.reprs);
        std::size_t flags13 = 0;
        for (const auto& p : r->pairs)
            if (p.a == "one" && p.b == "three") flags13 = p.flags.size();
        std::printf("%s: %.1f s, verdict %s, pair one-three flags %zu, planted flag %s %.4f\n", dupfix::copyKindName(cs.kind),
                    secs, r->verdict.c_str(), flags13, f ? simReprName(f->repr) : "-", f ? f->value : 0.0);
        CHECK_MSG(f != nullptr, std::string("no planted flag for ") + dupfix::copyKindName(cs.kind));
        CHECK(r->verdict == "flagged");
        CHECK(f->value >= f->threshold);
        // No other pair is flagged.
        for (const auto& p : r->pairs)
            if (!(p.a == "one" && p.b == "three")) CHECK_MSG(p.flags.empty(), p.a + "-" + p.b);
        if (cs.kind == dupfix::CopyKind::InnerVoice) {
            for (const auto& p : r->pairs)
                if (p.a == "one" && p.b == "three")
                    for (const auto& t : p.screenBA.hitTracks) CHECK_MSG(t.rfind("copy", 0) != 0, "top-line screen hit on " + t);
        }
        CHECK(albumDuplicatesJson(r.value()).dump() == albumDuplicatesJson(run(songs, nullptr).value()).dump());
    }

    // ---- too few songs ----
    {
        std::vector<AlbumSongInput> one = {{"one", &base[0]}, {"planned", nullptr}};
        auto r = albumDuplicates(one, {});
        CHECK(r.ok() && r->verdict == "too_few_songs" && r->pairs.empty());
        CHECK(r->notMeasured.size() == 1 && r->notMeasured[0] == "planned");
    }
    std::printf("album_dup_guard_check: OK\n");
    return 0;
}
