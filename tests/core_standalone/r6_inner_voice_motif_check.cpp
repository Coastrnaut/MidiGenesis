// MG-687 (R6-019): all-voices motif search. (US1) A hand-built song whose pad carries the lead's motif transposed in its
// middle voice (constant three-voice texture) and augmented 2/1 in its bass under a changing voicing: the search finds
// both with the right voice and type, the MG-680 top-voice detector finds neither. Every inner_voice planting of the
// MG-675 golden planted set tests/r6/transforms/labels (regenerated, output_sha256 checked) is found in its labelled
// track starting inside its labelled window; negative control with the planted notes deleted. (US2) On every planting
// (all transforms) the top1 occurrences of the track MG-680 searches equal the MG-680 report field by field.
// Determinism, refusals and the report schema. Qt-free; every preset incl. core-only.
// Usage: r6_inner_voice_motif_check <tests/fixtures> <tests/r6/transforms/labels>; prints "r6_inner_voice_motif_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/motif_search.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

constexpr std::uint64_t kCompileSeed = 20261203;  // the MG-675 compile seed
constexpr Tick kBar = 1920;

std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::optional<Composition> compileSong(const fs::path& p) {
    auto r = mgl::parseAny(readFile(p));
    if (!r.ok()) return std::nullopt;
    mgl::CompileOptions o;
    o.seed = kCompileSeed;
    auto c = mgl::compile(*r.document, o);
    if (!c.ok()) return std::nullopt;
    return *c.composition;
}

Note mk(Tick s, Tick d, int p) {
    Note n;
    n.start = s;
    n.duration = d;
    n.pitch = p;
    n.velocity = 90;
    return n;
}

std::vector<Note> motif() { return {mk(0, 480, 72), mk(480, 240, 76), mk(720, 240, 79), mk(960, 480, 77)}; }

// LEAD: motif at bar 1, whole-note fillers (pitch 60) elsewhere. PAD: whole-note triads (52, 55, 60) in every bar,
// except bar 5 (motif -12 as the middle voice under a constant 84 and above a constant 40) and bars 9-10 (motif -24,
// augmented 2/1, as the bass under a changing voicing of 2..4 notes).
Composition song() {
    Composition c;
    c.timeMap.setMeter(0, 4, 4);
    c.timeMap.setTempo(0, 120);
    c.sections.push_back(Section{"A", "verse", 0, 16, 0.5, 0.5, false});
    Track lead;
    lead.id = c.allocateId();
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    lead.channel = 0;
    for (auto n : motif()) { n.id = c.allocateId(); lead.notes.push_back(n); }
    for (int b = 1; b < 16; ++b) { Note n = mk(b * kBar, kBar, 60); n.id = c.allocateId(); lead.notes.push_back(n); }
    c.tracks.push_back(lead);
    Track pad;
    pad.id = c.allocateId();
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    pad.channel = 1;
    auto add = [&](Tick s, Tick d, int p) { Note n = mk(s, d, p); n.id = c.allocateId(); pad.notes.push_back(n); };
    for (int b = 0; b < 16; ++b) {
        if (b == 4 || b == 8 || b == 9) continue;
        for (int p : {52, 55, 60}) add(b * kBar, kBar, p);
    }
    for (const auto& m : motif()) {  // bar 5: middle voice
        add(4 * kBar + m.start, m.duration, 84);
        add(4 * kBar + m.start, m.duration, m.pitch - 12);
        add(4 * kBar + m.start, m.duration, 40);
    }
    const std::vector<std::vector<int>> above = {{67, 72}, {72}, {64, 67, 76}, {69, 74}};  // 2..4 voices per onset
    const auto mm = motif();
    for (std::size_t k = 0; k < mm.size(); ++k) {  // bars 9-10: bass voice, augmented 2/1
        const Tick s = 8 * kBar + 2 * mm[k].start, d = 2 * mm[k].duration;
        add(s, d, mm[k].pitch - 24);
        for (int p : above[k]) add(s, d, p);
    }
    pad.sortEvents();
    c.tracks.push_back(pad);
    for (int b = 0; b < 16; ++b) c.chords.push_back(ChordEvent{b * kBar, kBar, "C", "I", 0, {0, 4, 7}, -1, false});
    return c;
}

const MotifSearchHit* hitAt(const MotifSearchReport& r, const std::string& track, Tick start) {
    for (const auto& h : r.hits)
        if (!h.occurrence.source && h.occurrence.track == track && h.occurrence.startTick == start) return &h;
    return nullptr;
}

std::string describe(const MotifSearchReport& r) {
    std::string s;
    for (const auto& h : r.hits)
        s += " [" + h.occurrence.track + "/" + h.voice + " " + h.occurrence.type + (h.occurrence.source ? "(source)" : "") + " @" +
             std::to_string(h.occurrence.startTick) + ".." + std::to_string(h.occurrence.endTick) + "]";
    return s;
}

// Field-by-field equality of two occurrences (FR-004).
bool sameOccurrence(const DevelopmentOccurrence& a, const DevelopmentOccurrence& b) {
    if (a.type != b.type || a.source != b.source || a.track != b.track || a.trackId != b.trackId || a.bar != b.bar || a.beat != b.beat ||
        a.barLast != b.barLast || a.startTick != b.startTick || a.endTick != b.endTick || a.semitones != b.semitones ||
        a.matchedNotes != b.matchedNotes || a.motifNotes != b.motifNotes || a.ratio != b.ratio || a.addedNotes != b.addedNotes ||
        a.keptNotes != b.keptNotes || a.motifOffset != b.motifOffset || a.alternatives.size() != b.alternatives.size())
        return false;
    for (std::size_t i = 0; i < a.alternatives.size(); ++i) {
        const auto &x = a.alternatives[i], &y = b.alternatives[i];
        if (x.type != y.type || x.startTick != y.startTick || x.endTick != y.endTick || x.semitones != y.semitones || x.matchedNotes != y.matchedNotes)
            return false;
    }
    return true;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_inner_voice_motif_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_inner_voice_motif_check <tests/fixtures> <labels dir>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path labelsDir = argv[2];

    // ---- US1: hand-built inner and bass voices ----
    {
        const Composition c = song();
        auto r = searchMotifAllVoices(c, motif());
        CHECK(r.ok());
        CHECK(r->topTrackIndex == 0);
        const auto* mid = hitAt(r.value(), "PAD", 4 * kBar);
        CHECK_MSG(mid && mid->voice == "top2" && mid->occurrence.type == "transposed" && mid->occurrence.semitones == -12 &&
                      mid->occurrence.bar == 5,
                  describe(r.value()));
        const auto* bass = hitAt(r.value(), "PAD", 8 * kBar);
        CHECK_MSG(bass && bass->voice == "bottom1" && bass->occurrence.type == "augmented" && bass->occurrence.ratio == "2/1" &&
                      bass->occurrence.semitones == -24 && bass->occurrence.bar == 9 && bass->occurrence.barLast == 10,
                  describe(r.value()));
        int sources = 0;
        for (const auto& h : r->hits) sources += h.occurrence.source ? 1 : 0;
        CHECK_MSG(sources == 1, describe(r.value()));
        // The MG-680 top-voice detector finds neither.
        auto top = detectDevelopments(c, motif());
        CHECK(top.ok());
        for (const auto& o : top->occurrences) CHECK(o.startTick != 4 * kBar && o.startTick != 8 * kBar);
        // Report schema, voices and determinism.
        const Json j = motifSearchReportJson(r.value());
        CHECK(j["schema"].asString() == kMotifSearchReportSchema);
        CHECK(j["options"]["max_voice_ranks"].asInt() == kMaxVoiceRanks);
        CHECK(j["occurrences"].asArray().size() == r->hits.size());
        CHECK(j["occurrences"].asArray().at(0).contains("voice"));
        CHECK(motifSearchReportJson(searchMotifAllVoices(song(), motif()).value()).dump() == j.dump());
        bool leadOnlyTop1 = true;
        for (const auto& v : r->voices) leadOnlyTop1 = leadOnlyTop1 && (v.track != "LEAD" || v.voice == "top1");
        CHECK(leadOnlyTop1);
        // Refusals (MG-680 codes).
        auto bad = searchMotifAllVoices(c, {mk(0, 480, 72), mk(480, 480, 74)});
        CHECK(!bad.ok() && bad.error().code == "development.bad_motif");
        Composition drums;
        Track d;
        d.id = drums.allocateId();
        d.name = "DRUMS";
        d.role = TrackRole::Drums;
        d.channel = 9;
        d.notes.push_back(mk(0, 120, 36));
        drums.tracks.push_back(d);
        auto none = searchMotifAllVoices(drums, motif());
        CHECK(!none.ok() && none.error().code == "development.no_top_voice");
        std::printf("US1 hand-built: middle voice (top2, transposed) and bass (bottom1, augmented 2/1) found; MG-680 top voice finds 0 of 2\n");
    }

    // ---- golden planted set ----
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(labelsDir))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    CHECK(files.size() == 24);
    int inner = 0, innerFound = 0, negatives = 0, equalReports = 0;
    double currentSeconds = 0.0, allVoicesSeconds = 0.0;  // FR-011 budget
    using Clock = std::chrono::steady_clock;
    auto seconds = [](Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double>(b - a).count(); };
    for (const auto& f : files) {
        const auto set = Json::parse(readFile(f));
        CHECK_MSG(set.ok(), f.string());
        const Json& S = set.value();
        const std::string songId = S["song"].asString();
        const auto input = compileSong(fixtures.parent_path().parent_path() / S["song_file"].asString());
        CHECK_MSG(input.has_value(), songId);
        CHECK_MSG(compositionSha256(*input) == S["input_sha256"].asString(), songId);
        {  // FR-011: all-voices analysis vs the current analysis (full metric registry run) of the input song
            std::vector<Note> m0;
            for (const auto& L : S["plantings"].asArray())
                if (!L.contains("status") && m0.empty())
                    for (const auto& n : L["source"]["notes"].asArray())
                        m0.push_back(mk(n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt())));
            CHECK_MSG(!m0.empty(), songId);
            const auto t0 = Clock::now();
            const auto metrics = computeAllMetrics(*input);
            const auto t1 = Clock::now();
            const auto fpAll = invariantFingerprint(*input, 4, FingerprintVoices::All);
            const auto searched = searchMotifAllVoices(*input, m0);
            const auto t2 = Clock::now();
            CHECK_MSG(!metrics.empty() && searched.ok(), songId);
            currentSeconds += seconds(t0, t1);
            allVoicesSeconds += seconds(t1, t2);
        }
        for (const auto& L : S["plantings"].asArray()) {
            if (L.contains("status")) continue;  // refused plantings
            const std::string tname = L["transform"].asString();
            const std::string tag = songId + " " + tname + " L" + std::to_string(L["level"].asInt());
            auto p = plantTransform(*input, PlantRequest{songId, tname, static_cast<int>(L["level"].asInt()), static_cast<std::uint64_t>(L["seed"].asInt())});
            CHECK_MSG(p.ok(), tag);
            CHECK_MSG(compositionSha256(p->output) == L["output_sha256"].asString(), tag);
            std::vector<Note> m;
            for (const auto& n : L["source"]["notes"].asArray())
                m.push_back(mk(n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt())));
            auto all = searchMotifAllVoices(p->output, m);
            CHECK_MSG(all.ok(), tag);
            // US2: top1 of the MG-680 track equals the MG-680 report.
            auto dev = detectDevelopments(p->output, m);
            CHECK_MSG(dev.ok(), tag);
            CHECK_MSG(all->topTrackIndex == dev->trackIndex, tag);
            std::vector<const DevelopmentOccurrence*> top1;
            for (const auto& h : all->hits)
                if (h.trackIndex == dev->trackIndex && h.voice == "top1") top1.push_back(&h.occurrence);
            CHECK_MSG(top1.size() == dev->occurrences.size(), tag);
            for (std::size_t i = 0; i < top1.size(); ++i) CHECK_MSG(sameOccurrence(*top1[i], dev->occurrences[i]), tag);
            ++equalReports;
            if (tname != "inner_voice") continue;
            // US1: inner-voice planting found in its labelled track and window.
            ++inner;
            const Json& occ = L["occurrences"].asArray().at(0);
            const std::int64_t tid = occ["track_id"].asInt();
            const Tick st = occ["start_tick"].asInt(), et = occ["end_tick"].asInt();
            const int shift = static_cast<int>(L["params"]["octave_shift"].asInt());
            const std::string want = shift == 0 ? "exact" : "transposed";
            bool ok = false;
            for (const auto& h : all->hits) {
                const auto& o = h.occurrence;
                if (o.source || o.trackId != tid || o.startTick < st || o.startTick >= et) continue;
                if (o.type == want || (shift == 0 && o.type == "reharmonised")) ok = true;
            }
            if (ok) ++innerFound;
            else std::fprintf(stderr, "MISS %s want %s in track %lld [%lld,%lld):%s\n", tag.c_str(), want.c_str(), static_cast<long long>(tid),
                              static_cast<long long>(st), static_cast<long long>(et), describe(all.value()).c_str());
            CHECK(motifSearchReportJson(all.value()).dump() == motifSearchReportJson(searchMotifAllVoices(p->output, m).value()).dump());
            // Negative control: planted notes deleted.
            Composition cut = p->output;
            for (auto& t : cut.tracks)
                if (static_cast<std::int64_t>(t.id) == tid)
                    t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < et && n.end() > st; }), t.notes.end());
            auto rc = searchMotifAllVoices(cut, m);
            CHECK_MSG(rc.ok(), tag);
            for (const auto& h : rc->hits)
                CHECK_MSG(!(h.occurrence.trackId == tid && h.occurrence.startTick >= st && h.occurrence.startTick < et), tag + " negative control");
            ++negatives;
        }
    }
    std::printf("inner_voice plantings found: %d/%d\n", innerFound, inner);
    std::printf("negative control: 0 occurrences in %d deleted windows\n", negatives);
    std::printf("top1 of the MG-680 track equal to the MG-680 report: %d/%d plantings\n", equalReports, equalReports);
    const double ratio = currentSeconds > 0 ? allVoicesSeconds / currentSeconds : 0.0;
    std::printf("time on 24 songs: current analysis %.3f s, all-voices analysis %.3f s, ratio %.3f (budget 2.0)\n", currentSeconds,
                allVoicesSeconds, ratio);
    CHECK_MSG(ratio <= 2.0, "all-voices analysis exceeds 2x the current analysis time");
    CHECK(inner > 0);
    CHECK_MSG(innerFound == inner, std::to_string(inner - innerFound) + " inner-voice plantings missed");
    std::printf("r6_inner_voice_motif_check: OK\n");
    return 0;
}
