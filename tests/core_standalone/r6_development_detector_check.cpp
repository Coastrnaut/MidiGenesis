// MG-680 (R6-016): development detector. (US1) Hand-built songs with one motif and one developed occurrence of each
// type at bar 5 (exact, transposed, re_rhythmed, augmented, diminished, varied, fragmented, reharmonised), an absent
// motif and the two refusals. (US2) The MG-675 golden planted set tests/r6/transforms/labels is the oracle: each
// planted song is regenerated with the planting library (output_sha256 checked), the detector runs with the label's
// source notes only, and every top-voice planting must be found in the labelled track, starting inside the labelled
// window, with the type mapped from the transform; inner_voice is out of scope (top voice only, R6-019); refusals are
// skipped. Negative control: with the planted notes deleted nothing starts in the window. Determinism: identical
// report bytes on rerun. Qt-free; every preset incl. core-only.
// Usage: r6_development_detector_check <tests/fixtures> <tests/r6/transforms/labels>
// prints "r6_development_detector_check: OK".
#include "mg_test_main.h"

#include <algorithm>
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

constexpr std::uint64_t kCompileSeed = 20261203;
constexpr Tick kBar = 1920;  // 4/4 at ppq 480
constexpr Tick kAt = 4 * kBar;  // bar 5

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

// Motif at bar 1: four notes with uneven rhythm.
std::vector<Note> motif() { return {mk(0, 480, 72), mk(480, 240, 76), mk(720, 240, 79), mk(960, 480, 77)}; }

// 16-bar 4/4 song: LEAD holds the motif at bar 1, the given notes, and one whole-note filler (pitch 60) in every bar
// that neither the motif nor `extra` touches; BASS below; one chord per bar (C, or `chordAt5` in bars 5-6).
Composition song(const std::vector<Note>& extra, const std::string& chordAt5 = "C") {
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
    for (auto n : extra) { n.id = c.allocateId(); lead.notes.push_back(n); }
    for (int b = 1; b < 16; ++b) {
        const Tick a = b * kBar, e = a + kBar;
        bool used = std::any_of(extra.begin(), extra.end(), [&](const Note& n) { return n.start < e && n.end() > a; });
        if (!used) lead.notes.push_back([&] { Note n = mk(a, kBar, 60); n.id = c.allocateId(); return n; }());
    }
    lead.sortEvents();
    c.tracks.push_back(lead);
    Track bass;
    bass.id = c.allocateId();
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    bass.channel = 2;
    for (int b = 0; b < 16; ++b) { Note n = mk(b * kBar, kBar, 36); n.id = c.allocateId(); bass.notes.push_back(n); }
    c.tracks.push_back(bass);
    for (int b = 0; b < 16; ++b) {
        const bool alt = (b == 4 || b == 5) && chordAt5 != "C";
        c.chords.push_back(alt ? ChordEvent{b * kBar, kBar, chordAt5, "vi", 9, {9, 0, 4}, -1, false}
                               : ChordEvent{b * kBar, kBar, "C", "I", 0, {0, 4, 7}, -1, false});
    }
    return c;
}

std::vector<Note> shifted(const std::vector<Note>& m, Tick at, int semis) {
    std::vector<Note> out;
    for (const auto& n : m) out.push_back(mk(n.start + at, n.duration, n.pitch + semis));
    return out;
}

const DevelopmentOccurrence* findAt(const DevelopmentReport& r, Tick start) {
    for (const auto& o : r.occurrences)
        if (!o.source && o.startTick == start) return &o;
    return nullptr;
}

std::string chordAt(const Composition& c, Tick t) {
    for (const auto& ch : c.chords)
        if (ch.start <= t && t < ch.start + ch.duration) return ch.symbol;
    return {};
}

std::string describe(const DevelopmentReport& r) {
    std::string s;
    for (const auto& o : r.occurrences)
        s += " [" + o.type + (o.source ? "(source)" : "") + " @" + std::to_string(o.startTick) + ".." + std::to_string(o.endTick) +
             " m" + std::to_string(o.matchedNotes) + "]";
    return s;
}

const std::map<std::string, std::string> kMapped = {{"transpose", "transposed"}, {"re_rhythm", "re_rhythmed"},
                                                    {"ornament", "varied"},       {"reharmonise", "reharmonised"},
                                                    {"fragment", "fragmented"},   {"augment", "augmented"}};

}  // namespace

MG_TEST_MAIN_ARGS(r6_development_detector_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: r6_development_detector_check <tests/fixtures> <labels dir>\n");
        return 2;
    }
    const fs::path fixtures = argv[1];
    const fs::path labelsDir = argv[2];

    // ---- type vocabulary ----
    const std::vector<std::string> types = {"exact", "reharmonised", "transposed", "augmented", "diminished", "varied", "re_rhythmed", "fragmented"};
    CHECK(developmentTypes() == types);

    // ---- US1: hand-built scenarios ----
    {
        auto run = [&](const Composition& c) { return detectDevelopments(c, motif()); };
        {  // 1 exact
            auto r = run(song(shifted(motif(), kAt, 0)));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "exact" && o->bar == 5 && o->beat == 1 && o->semitones == 0 && o->matchedNotes == 4, describe(r.value()));
            CHECK(r->occurrences.front().source && r->occurrences.front().startTick == 0 && r->occurrences.front().type == "exact");
        }
        {  // 2 transposed
            auto r = run(song(shifted(motif(), kAt, 5)));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "transposed" && o->semitones == 5, describe(r.value()));
        }
        {  // 3 re_rhythmed: same pitches, IOIs 480, 480, 240, last 480 (not a constant stretch)
            auto r = run(song({mk(kAt, 480, 72), mk(kAt + 480, 480, 76), mk(kAt + 960, 240, 79), mk(kAt + 1200, 480, 77)}));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "re_rhythmed" && o->bar == 5, describe(r.value()));
        }
        {  // 4 augmented x2
            std::vector<Note> a;
            for (const auto& n : motif()) a.push_back(mk(kAt + 2 * n.start, 2 * n.duration, n.pitch));
            auto r = run(song(a));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "augmented" && o->ratio == "2/1", describe(r.value()));
        }
        {  // 4b diminished x1/2
            std::vector<Note> a;
            for (const auto& n : motif()) a.push_back(mk(kAt + n.start / 2, n.duration / 2, n.pitch));
            auto r = run(song(a));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "diminished" && o->ratio == "1/2", describe(r.value()));
        }
        {  // 5 varied: grace notes (+2 semitones, 120 ticks) before motif notes 1 and 4
            auto r = run(song({mk(kAt, 120, 74), mk(kAt + 120, 360, 72), mk(kAt + 480, 240, 76), mk(kAt + 720, 240, 79),
                               mk(kAt + 960, 120, 79), mk(kAt + 1080, 360, 77)}));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "varied" && o->addedNotes == 2 && o->matchedNotes == 4, describe(r.value()));
        }
        {  // 6 fragmented: motif notes 2..3 only
            auto r = run(song({mk(kAt, 240, 76), mk(kAt + 240, 240, 79)}));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "fragmented" && o->keptNotes == 2 && o->motifOffset == 1, describe(r.value()));
        }
        {  // 7 reharmonised: same notes, Am under bars 5-6
            auto r = run(song(shifted(motif(), kAt, 0), "Am"));
            CHECK(r.ok());
            const auto* o = findAt(r.value(), kAt);
            CHECK_MSG(o && o->type == "reharmonised", describe(r.value()));
        }
        {  // 8 absent: only the source
            auto r = run(song({}));
            CHECK(r.ok());
            CHECK_MSG(r->occurrences.size() == 1 && r->occurrences[0].source, describe(r.value()));
            CHECK(r->track == "LEAD");
        }
        {  // 9 refusals
            auto r = detectDevelopments(song({}), {mk(0, 480, 72), mk(480, 480, 74)});
            CHECK(!r.ok() && r.error().code == "development.bad_motif");
            std::vector<Note> big;
            for (int i = 0; i < 65; ++i) big.push_back(mk(i * 120, 120, 60 + i % 12));
            auto r2 = detectDevelopments(song({}), big);
            CHECK(!r2.ok() && r2.error().code == "development.bad_motif");
            Composition drums;
            Track d;
            d.id = drums.allocateId();
            d.name = "DRUMS";
            d.role = TrackRole::Drums;
            d.channel = 9;
            d.notes.push_back(mk(0, 120, 36));
            drums.tracks.push_back(d);
            auto r3 = detectDevelopments(drums, motif());
            CHECK(!r3.ok() && r3.error().code == "development.no_top_voice");
        }
        {  // report JSON
            auto r = run(song(shifted(motif(), kAt, 5)));
            const Json j = developmentReportJson(r.value());
            CHECK(j["schema"].asString() == kDevelopmentReportSchema);
            CHECK(j["occurrences"].asArray().size() == r->occurrences.size());
            CHECK(developmentReportJson(run(song(shifted(motif(), kAt, 5))).value()).dump() == j.dump());
        }
        std::printf("US1: 10 hand-built scenarios OK\n");
    }

    // ---- US2: golden planted set ----
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(labelsDir))
        if (e.path().extension() == ".json") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    CHECK(files.size() == 24);
    std::map<std::string, int> positives, found, outOfScope;
    std::map<std::string, int> coincident, viaAlternative;
    int refused = 0, missed = 0, negatives = 0;
    for (const auto& f : files) {
        const auto set = Json::parse(readFile(f));
        CHECK_MSG(set.ok(), f.string());
        const Json& S = set.value();
        const std::string songId = S["song"].asString();
        const auto input = compileSong(fixtures.parent_path().parent_path() / S["song_file"].asString());
        CHECK_MSG(input.has_value(), songId);
        CHECK_MSG(compositionSha256(*input) == S["input_sha256"].asString(), songId);
        for (const auto& L : S["plantings"].asArray()) {
            if (L.contains("status")) { CHECK(L["status"].asString() == "refused"); ++refused; continue; }
            const std::string tname = L["transform"].asString();
            const int level = static_cast<int>(L["level"].asInt());
            const std::string tag = songId + " " + tname + " L" + std::to_string(level);
            auto p = plantTransform(*input, PlantRequest{songId, tname, level, static_cast<std::uint64_t>(L["seed"].asInt())});
            CHECK_MSG(p.ok(), tag);
            CHECK_MSG(compositionSha256(p->output) == L["output_sha256"].asString(), tag);
            std::vector<Note> m;
            for (const auto& n : L["source"]["notes"].asArray())
                m.push_back(mk(n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt())));
            auto r = detectDevelopments(p->output, m);
            CHECK_MSG(r.ok(), tag);
            CHECK_MSG(developmentReportJson(r.value()).dump() == developmentReportJson(detectDevelopments(p->output, m).value()).dump(), tag);
            const Json& occ = L["occurrences"].asArray().at(0);
            const std::int64_t tid = occ["track_id"].asInt();
            const Tick st = occ["start_tick"].asInt(), et = occ["end_tick"].asInt();
            if (tname == "inner_voice") { ++outOfScope[tname]; continue; }
            ++positives[tname];
            // Expected type, from construction data only (label + notes; no detector logic):
            // - a reharmonise whose shifted chords equal the source's chords at every corresponding onset is, relative to
            //   the source, an exact statement (coincident harmony);
            // - a fragment that, with the unchanged notes around the window, rebuilds the complete source passage at one
            //   shift is a full statement (merged), expected as exact or reharmonised at the rebuilt start.
            std::vector<std::string> want = {kMapped.at(tname)};
            Tick lo = st, hi = et;
            const auto& planted = occ["notes"].asArray();
            if (tname == "reharmonise") {
                bool same = planted.size() == m.size();
                for (std::size_t k = 0; same && k < m.size(); ++k) same = chordAt(p->output, planted[k]["start"].asInt()) == chordAt(p->output, m[k].start);
                if (same) { want = {"exact"}; ++coincident[tname]; }
            }
            if (tname == "fragment") {
                const auto off = static_cast<std::size_t>(L["params"]["offset"].asInt());
                const Tick d = planted.front()["start"].asInt() - m[off].start;
                bool full = true;
                for (const auto& n : m) {
                    bool has = false;
                    for (const auto& t : p->output.tracks)
                        if (static_cast<std::int64_t>(t.id) == tid)
                            for (const auto& x : t.notes) has = has || (x.start == n.start + d && x.pitch == n.pitch && x.duration == n.duration);
                    full = full && has;
                }
                if (full) { want = {"exact", "reharmonised"}; lo = m.front().start + d; hi = lo + 1; ++coincident[tname]; }
            }
            auto typeOk = [&](const std::string& t) { return std::find(want.begin(), want.end(), t) != want.end(); };
            bool ok = false, viaAlt = false;
            for (const auto& o : r->occurrences) {
                if (o.source || o.trackId != tid) continue;
                if (o.startTick >= lo && o.startTick < hi && typeOk(o.type)) ok = true;
                for (const auto& a : o.alternatives)
                    if (a.startTick >= lo && a.startTick < hi && typeOk(a.type)) viaAlt = true;
            }
            if (!ok && viaAlt) { ok = true; ++viaAlternative[tname]; }
            if (ok) ++found[tname];
            else {
                ++missed;
                std::fprintf(stderr, "MISS %s want %s in [%lld,%lld):%s\n", tag.c_str(), want.front().c_str(), static_cast<long long>(lo),
                             static_cast<long long>(hi), describe(r.value()).c_str());
            }
            // Negative control: planted notes deleted.
            Composition cut = p->output;
            for (auto& t : cut.tracks)
                if (static_cast<std::int64_t>(t.id) == tid)
                    t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < et && n.end() > st; }), t.notes.end());
            auto rc = detectDevelopments(cut, m);
            CHECK_MSG(rc.ok(), tag);
            for (const auto& o : rc->occurrences)
                CHECK_MSG(!(o.trackId == tid && o.startTick >= st && o.startTick < et), tag + " negative control");
            ++negatives;
        }
    }
    int pos = 0, fnd = 0;
    for (const auto& [t, n] : positives) {
        std::printf("%-12s found %d/%d as %s (coincident with the source by construction: %d; found only as an alternative: %d)\n",
                    t.c_str(), found[t], n, kMapped.at(t).c_str(), coincident[t], viaAlternative[t]);
        pos += n;
        fnd += found[t];
    }
    std::printf("inner_voice out of scope (top voice only, R6-019): %d; refused plantings skipped: %d\n", outOfScope["inner_voice"], refused);
    std::printf("negative control: 0 occurrences in %d deleted windows\n", negatives);
    std::printf("planted developments found by type: %d/%d\n", fnd, pos);
    CHECK(pos > 0);
    CHECK_MSG(missed == 0, std::to_string(missed) + " planted developments missed");
    std::printf("r6_development_detector_check: OK\n");
    return 0;
}
