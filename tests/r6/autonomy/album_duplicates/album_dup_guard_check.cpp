// MG-746 (R6-102) core.r6_album_dup_guard: planted near-copies are flagged on the right pair and span, unplanted
// frozen songs are not. Album: frozen plan item 004 songs main-01..main-04 (album ids one..four). Unplanted: only the one
// pre-existing near-copy (main-02 TUNE, main-03 VERSE_LINE: the same interval sequence) is flagged, on LEAD verse spans
// by interval and contour; without main-03 the album is clear with 0 flags; per-pair whole and span maxima are printed
// and stay below the thresholds (the record behind the provisional thresholds). Planted: the LEAD of main-01 bars 13-20 (CHORUS_1) copied into main-03 at bar 21 (VERSE_2) as a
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
#include <set>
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
    // The frozen songs hold one pre-existing near-copy: main-02's TUNE (F#4 A4 B4 A4 F#4 E4 D4) and main-03's VERSE_LINE
    // (B3 D4 E4 D4 B3 A3 G3) share the interval sequence +3 +2 -2 -3 -2 -2 in quarters. Pair (two, three) is flagged on
    // LEAD verse spans by interval and contour; every other pair is clear. Under FOLLOW HARMONY the motif map finds only
    // fragmented uses of TUNE. Since MG-4196 (FR-005) a fragmented use that is the whole motif with single notes moved to a
    // chord tone is masked as "bent", so declaring TUNE clears the pair (User Story 3 of MG-4196); see below.
    double secs = 0.0;
    auto clean = run(base, &secs);
    CHECK_MSG(clean.ok(), clean.ok() ? "" : clean.error().message);
    std::printf("unplanted album: %.1f s, %zu pairs, verdict %s\n", secs, clean->pairs.size(), clean->verdict.c_str());
    CHECK(secs < 60.0);
    CHECK(clean->pairs.size() == 6);
    const auto isPreExisting = [](const DupPair& p) { return p.a == "two" && p.b == "three"; };
    {
        // The record behind the provisional thresholds: per-representation maxima on the unplanted pairs other than the
        // pre-existing near-copy.
        std::map<SimRepr, double> wholeMax, spanMax;
        const Json j = albumDuplicatesJson(clean.value());
        for (std::size_t i = 0; i < clean->pairs.size(); ++i) {
            const auto& p = clean->pairs[i];
            const Json& pj = j["pairs"].asArray()[i];
            std::printf("  pair %s-%s whole", p.a.c_str(), p.b.c_str());
            for (const auto& w : p.whole) std::printf(" %s %.6f", simReprName(w.repr), w.resemblance);
            std::printf(" span_max %s\n", pj["span_max"].dump().c_str());
            if (isPreExisting(p)) continue;
            for (const auto& w : p.whole)
                if (w.known) wholeMax[w.repr] = std::max(wholeMax[w.repr], w.resemblance);
            for (const auto& [k, v] : pj["span_max"].asObject())
                if (v.isNumber()) spanMax[*simReprFromName(k)] = std::max(spanMax[*simReprFromName(k)], v.asDouble());
        }
        for (const auto& t : albumDupThresholds()) {
            std::printf("unplanted max %s: whole %.6f (threshold %.2f), span %.6f (threshold %s)\n", simReprName(t.repr),
                        wholeMax[t.repr], t.whole, spanMax[t.repr], t.span ? std::to_string(*t.span).c_str() : "none");
            CHECK(wholeMax[t.repr] < t.whole);
            if (t.span) CHECK(spanMax[t.repr] < *t.span);
            else CHECK(!t.spanNote.empty());
        }
    }
    for (const auto& p : clean->pairs) {
        if (isPreExisting(p)) {
            std::set<SimRepr> reprs;
            for (const auto& f : p.flags) {
                CHECK(f.kind == "span" && f.spanA && f.spanB);
                CHECK(f.spanA->track == "LEAD" && f.spanB->track == "LEAD");
                CHECK_MSG(f.spanB->label == "VERSE_1" || f.spanB->label == "VERSE_2", f.spanB->label);
                reprs.insert(f.repr);
            }
            std::printf("pre-existing near-copy two-three: %zu span flags (interval %d, contour %d)\n", p.flags.size(),
                        static_cast<int>(reprs.count(SimRepr::Interval)), static_cast<int>(reprs.count(SimRepr::Contour)));
            CHECK(p.verdict == "flagged" && reprs.count(SimRepr::Interval) == 1 && reprs.count(SimRepr::Contour) == 1);
            continue;
        }
        for (const auto& f : p.flags)
            std::fprintf(stderr, "unexpected flag %s-%s %s %s %.4f (%zu/%zu/%zu) %s|%s\n", p.a.c_str(), p.b.c_str(),
                         f.kind.c_str(), simReprName(f.repr), f.value, f.shared, f.sizeA, f.sizeB,
                         f.spanA ? (f.spanA->track + " " + f.spanA->label).c_str() : "",
                         f.spanB ? (f.spanB->track + " " + f.spanB->label).c_str() : "");
        CHECK_MSG(p.flags.empty() && p.verdict == "clear", p.a + "-" + p.b);
    }
    CHECK(clean->verdict == "flagged");
    {
        // Declaring TUNE masks its 12 statements in main-02 as bent (LEAD, two bars each, bars 5 to 28: VERSE_1, CHORUS_1
        // and VERSE_2 play THEME TUNE with FOLLOW HARMONY) and nothing else, and the pair that is flagged without the
        // declaration (above) is clear. Without the bent rule nothing is masked and the flag stays, so both checks fail.
        std::vector<AlbumSongInput> in;
        for (std::size_t i = 0; i < base.size(); ++i) in.push_back({ids[i], &base[i]});
        const AlbumMotifInput tune{"TUNE", motiffix::motifNotes(base[0].timeMap.ppq(), {66, 69, 71, 69, 66, 64, 62}, {2, 2, 2, 2, 2, 2, 4})};
        auto t = albumDuplicates(in, {tune});
        CHECK(t.ok());
        std::printf("TUNE declared: verdict %s, masked %zu\n", t->verdict.c_str(), t->masked.size());
        for (std::size_t i = 0; i < t->masked.size(); ++i) {
            const MaskedSpan& m = t->masked[i];
            CHECK_MSG(m.kind == "bent" && m.song == "two" && m.track == "LEAD" && m.motif == "TUNE" && m.notes == 7 &&
                          m.bar == 5 + 2 * static_cast<int>(i),
                      m.song + " " + m.track + " bar " + std::to_string(m.bar) + " " + m.kind + " " + std::to_string(m.notes) + " notes");
        }
        CHECK(t->masked.size() == 12 && t->verdict == "clear");
        // Without main-03 the unplanted album is clear with 0 flags (SC-002).
        std::vector<AlbumSongInput> three = {{"one", &base[0]}, {"two", &base[1]}, {"four", &base[3]}};
        auto c3 = albumDuplicates(three, {});
        CHECK(c3.ok());
        std::size_t n = 0;
        for (const auto& p : c3->pairs) n += p.flags.size();
        std::printf("unplanted album without main-03: verdict %s, flags %zu\n", c3->verdict.c_str(), n);
        CHECK(c3->verdict == "clear" && n == 0);
    }
    {
        const Json j = albumDuplicatesJson(clean.value());
        CHECK(j["schema"].asString() == kAlbumDupSchema);
        CHECK(j["detector"]["guard_version"].asString() == kAlbumDupVersion);
        CHECK(j["detector"]["representations_version"].asString() == kSimilarityReprVersion);
        CHECK(j["thresholds"].asArray().size() == 3);
        for (const auto& t : j["thresholds"].asArray()) CHECK(t["status"].asString() == "provisional");
        CHECK(j["thresholds"].asArray()[2]["span"].isNull() && j["thresholds"].asArray()[2].contains("span_note"));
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
        const Json reportJson = albumDuplicatesJson(r.value());  // named: the loop refers into it
        for (const auto& pj : reportJson["pairs"].asArray())
            for (const auto& fj : pj["flags"].asArray())
                CHECK(fj["unit"].isString() && fj["threshold_status"].asString() == "provisional");
        // No other pair is flagged, apart from the pre-existing near-copy (two, three).
        for (const auto& p : r->pairs)
            if (!(p.a == "one" && p.b == "three") && !isPreExisting(p)) CHECK_MSG(p.flags.empty(), p.a + "-" + p.b);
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
