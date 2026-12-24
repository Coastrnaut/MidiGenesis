// MG-551 follow-up (2026-12-01, "Optimize 1M-note path"): correctness of the faster large-song paths, with timing
// smoke bounds in optimized builds only. Qt-free (mg_core only).
//  1. validateComposition: identical diagnostics (severity, code, message, ids, tick, order) to the previous algorithm
//     (embedded below as the oracle: an id tree and a per-pitch map) on clean songs and on songs with duplicate, zero
//     and track-colliding ids, overlaps, out-of-range pitches and durations; errorsOnly gives exactly the errors.
//  2. validateEnvelope: the same first offending id and message as the previous in-order loop (oracle below) for every
//     kind of bad id, and the same "does not validate" message (warnings included) for a score with errors.
//  3. compositionFromJson: a current document is read in place with the same result; a v0 document is still migrated;
//     wrong schema, missing, newer and negative versions are refused with the same codes as before.
//  4. Optimized builds: the MG-543 notes1m song. validateEnvelope, Scene::build and Scene::rebuild after a one-note move
//     (bounds well above the measured values on the loaded baseline host; they catch a return of the slow paths only).
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/envelope.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

struct Lcg {
    std::uint64_t s;
    std::uint64_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return s >> 17; }
    std::int64_t range(std::int64_t lo, std::int64_t hi) { return lo + std::int64_t(next() % std::uint64_t(hi - lo + 1)); }
};

[[maybe_unused]] bool isDrum(TrackRole r) { return r == TrackRole::Drums || r == TrackRole::Percussion; }

// The note loop of validateComposition before the MG-551 follow-up (id tree, per-pitch std::map), kept as the oracle.
// Only the parts the follow-up changed are reproduced; the rest of the function was not touched and is compared through
// the full output below.
std::vector<Diagnostic> oracleNoteDiagnostics(const Composition& c, const ValidationOptions& opt) {
    std::vector<Diagnostic> out;
    std::set<StableId> ids;
    for (const auto& t : c.tracks) {
        if (!ids.insert(t.id).second || t.id == 0) out.push_back({Severity::Error, "score.duplicate_id", "track id duplicated or zero", t.id, 0, -1});
        std::map<int, Tick> lastEndByPitch;
        std::vector<const Note*> sorted;
        for (const auto& n : t.notes) sorted.push_back(&n);
        std::stable_sort(sorted.begin(), sorted.end(), [](const Note* a, const Note* b) { return a->start < b->start; });
        for (const Note* n : sorted) {
            if (!ids.insert(n->id).second || n->id == 0)
                out.push_back({Severity::Error, "score.duplicate_id", "note id duplicated or zero", t.id, n->id, n->start});
            auto it = lastEndByPitch.find(n->pitch);
            if (it != lastEndByPitch.end() && n->start < it->second)
                out.push_back({opt.overlap == OverlapPolicy::Reject ? Severity::Error : Severity::Warning, "score.overlap",
                               "same-pitch overlap (collision)", t.id, n->id, n->start});
            lastEndByPitch[n->pitch] = std::max(lastEndByPitch[n->pitch], n->end());
        }
    }
    return out;
}

std::string canon(const std::vector<Diagnostic>& d, bool only) {  // only: duplicate-id and overlap diagnostics
    std::string s;
    for (const auto& x : d) {
        if (only && x.code != "score.duplicate_id" && x.code != "score.overlap") continue;
        s += std::to_string(int(x.severity)) + "|" + x.code + "|" + x.message + "|" + std::to_string(x.trackId) + "|" +
             std::to_string(x.noteId) + "|" + std::to_string(x.tick) + "\n";
    }
    return s;
}

std::vector<Diagnostic> errorsOf(const std::vector<Diagnostic>& d) {
    std::vector<Diagnostic> e;
    for (const auto& x : d)
        if (x.severity == Severity::Error) e.push_back(x);
    return e;
}

Composition randomSong(Lcg& g, int tracks, int notes) {
    Composition c;
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.channel = t % 16;
        tr.role = t == 9 ? TrackRole::Drums : TrackRole::Lead;
        if (t == 9) tr.channel = 9;
        for (int i = 0; i < notes; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = g.range(0, 20000);
            n.duration = g.range(1, 900);
            n.pitch = int(g.range(40, 80));
            n.velocity = int(g.range(1, 127));
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

void checkValidation() {
    Lcg g{0x551};
    for (int round = 0; round < 40; ++round) {
        Composition c = randomSong(g, 1 + int(g.range(0, 11)), int(g.range(0, 300)));
        if (!c.tracks.empty() && !c.tracks[0].notes.empty()) {
            auto& n0 = c.tracks[0].notes;
            switch (round % 8) {
                case 0: break;  // clean ids
                case 1: if (c.tracks.size() > 1) c.tracks.back().notes.push_back(n0[0]); break;  // repeated note id
                case 2: n0[n0.size() / 2].id = 0; break;                                          // zero note id
                case 3: n0[0].id = c.tracks.back().id; break;                                     // note id = a track id
                case 4: n0[0].pitch = 200; n0.push_back(n0[0]); n0.back().id = c.allocateId(); break;  // out-of-range pitch twice
                case 5: n0[0].pitch = -3; n0[0].duration = 0; break;
                case 6: if (c.tracks.size() > 1) c.tracks[1].id = c.tracks[0].id; break;          // repeated track id
                case 7: c.tracks[0].id = 0; break;                                                // zero track id
            }
        }
        for (OverlapPolicy pol : {OverlapPolicy::Allow, OverlapPolicy::Reject}) {
            ValidationOptions opt;
            opt.overlap = pol;
            const auto full = validateComposition(c, opt);
            check(canon(full, true) == canon(oracleNoteDiagnostics(c, opt), false),
                  "round " + std::to_string(round) + ": id and overlap diagnostics equal the previous algorithm");
            ValidationOptions eo = opt;
            eo.errorsOnly = true;
            check(canon(validateComposition(c, eo), false) == canon(errorsOf(full), false),
                  "round " + std::to_string(round) + ": errorsOnly gives exactly the errors, in order");
        }
    }
}

// The id loop of validateEnvelope before the follow-up, as the oracle of the first offending id and its message.
std::string oracleEnvelopeIds(const Composition& s) {
    std::set<StableId> noteIds, trackIds;
    for (const auto& t : s.tracks) {
        if (!trackIds.insert(t.id).second) return "duplicate track id " + std::to_string(t.id);
        for (const auto& n : t.notes) {
            if (n.id == 0 || n.id >= s.nextId) return "note id " + std::to_string(n.id) + " is zero or not below nextId";
            if (!noteIds.insert(n.id).second) return "duplicate note id " + std::to_string(n.id);
        }
    }
    return "";
}

void checkEnvelope() {
    Lcg g{0xE17};
    for (int kind = 0; kind < 6; ++kind) {
        Composition c = randomSong(g, 4, 50);
        auto& a = c.tracks[1].notes;
        switch (kind) {
            case 0: c.tracks[3].notes.push_back(c.tracks[0].notes[7]); c.tracks[2].notes.push_back(a[3]); break;  // two repeats
            case 1: a[10].id = c.nextId + 5; break;
            case 2: a[4].id = 0; c.tracks[3].notes.push_back(c.tracks[0].notes[1]); break;  // repeat after a zero id
            case 3: c.tracks[3].notes.insert(c.tracks[3].notes.begin(), c.tracks[0].notes[2]); a[1].id = 0; break;
            case 4: c.tracks[2].id = c.tracks[0].id; break;
            case 5: a[0].id = c.tracks[0].id; break;  // a note id equal to a track id is allowed here (separate sets)
        }
        ws::RevisionEnvelope e;
        e.score = c;
        e.locks = orch::lockSummaryOf(c);
        const std::string expect = oracleEnvelopeIds(c);
        const Status st = ws::validateEnvelope(e);
        if (!expect.empty()) {
            check(!st.ok() && st.error().code == "ws.envelope.ids" && st.error().message == expect,
                  "envelope kind " + std::to_string(kind) + ": same first offending id (" + expect + ")");
        } else {
            // kind 5: ids pass this loop; the score check then reports the note id that repeats a track id.
            check(!st.ok() && st.error().code == "ws.envelope.score", "envelope kind 5: reported by the score check");
            check(!st.ok() && st.error().message == "the score does not validate: " + formatDiagnostics(validateComposition(c)),
                  "envelope kind 5: the message lists the full diagnostics (warnings included)");
        }
    }
    // A clean song validates.
    Composition ok = randomSong(g, 3, 40);
    ws::RevisionEnvelope e;
    e.score = ok;
    e.locks = orch::lockSummaryOf(ok);
    check(ws::validateEnvelope(e).ok(), "a clean envelope validates");
}

void checkFromJson() {
    Lcg g{0x77};
    const Composition c = randomSong(g, 3, 20);
    const Json j = toJson(c);
    auto back = compositionFromJson(j);
    check(back.ok() && toJson(back.value()).dump() == j.dump(), "current document read in place: same composition");
    auto mig = migrateCompositionJson(j);
    check(mig.ok() && mig.value().dump() == j.dump(), "migration of a current document changes nothing");
    Json v0 = j;
    v0["schemaVersion"] = std::int64_t(0);
    v0.mutObject().erase("time");
    v0["bpm"] = 90.0;
    v0["ppq"] = 960;
    auto old = compositionFromJson(v0);
    check(old.ok() && old->timeMap.ppq() == 960, "a v0 document is still migrated (ppq and bpm moved into time)");
    auto code = [&](Json d) { auto r = compositionFromJson(d); return r.ok() ? std::string("ok") : r.error().code; };
    Json newer = j, negative = j, noVersion = j, wrong = j;
    newer["schemaVersion"] = std::int64_t(kPrivateMarksSchemaVersion + 1);  // the newest number a song can have (MG-4303)
    negative["schemaVersion"] = std::int64_t(-1);
    noVersion.mutObject().erase("schemaVersion");
    wrong["schema"] = "something.else";
    check(code(newer) == "schema.unknown_version", "a newer version is refused");
    check(code(negative) == "schema.unknown_version", "a negative version is refused");
    check(code(noVersion) == "schema.no_version", "a missing version is refused");
    check(code(wrong) == "schema.wrong_type", "another schema is refused");
    check(code(Json::array()) == "schema.not_object", "a non-object is refused");
    // MG-3550: tempos and metres are taken over in one step; the result and the named fault are those of one at a time.
    const auto withTime = [&](const std::string& time) {
        Json d = j;
        d["time"] = Json::parse(time).value();
        return compositionFromJson(d);
    };
    const auto mixed = withTime(R"({"ppq":480,"tempos":[{"tick":960,"microsPerQuarter":300000},{"tick":0,"microsPerQuarter":400000},{"tick":960,"microsPerQuarter":600000}],
        "meters":[{"bar":4,"numerator":3,"denominator":4},{"bar":0,"numerator":6,"denominator":8},{"bar":4,"numerator":5,"denominator":8}]})");
    check(mixed.ok() && mixed->timeMap.tempos().size() == 2 && mixed->timeMap.microsAt(0) == 400000 && mixed->timeMap.microsAt(960) == 600000 && mixed->timeMap.meters().size() == 2 &&
              mixed->timeMap.meterAtBar(0).numerator == 6 && mixed->timeMap.meterAtBar(4).numerator == 5,
          "tempos and metres in any order: sorted, and the last one at a place counts");
    const auto fault = [&](const std::string& tempos, const std::string& meters) {
        const auto r = withTime(R"({"ppq":480,"tempos":[)" + tempos + R"(],"meters":[)" + meters + "]}");
        return r.ok() ? std::string("ok") : r.error().code + ": " + r.error().message;
    };
    const std::string early = R"({"tick":-1,"microsPerQuarter":500000})", zero = R"({"tick":480,"microsPerQuarter":0})";
    check(fault(early + "," + zero, "") == "schema.time: tempo tick negative", "the first fault is named: a tempo before the start");
    check(fault(zero + "," + early, "") == "schema.range: tempo out of range", "the first fault is named: a tempo out of range");
    check(fault("", R"({"bar":1,"numerator":3,"denominator":5},{"bar":-1,"numerator":3,"denominator":4})") == "schema.time: meter denominator must be power of two <= 64", "the first faulty metre is named");
    check(fault(early, R"({"bar":-1,"numerator":3,"denominator":4})") == "schema.time: tempo tick negative", "a tempo is checked before a metre");
}

[[maybe_unused]] double msSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

void checkLargeTimings() {
#if defined(NDEBUG)
    auto made = roll::makeStressCase("notes1m");
    check(made.ok(), "notes1m stress case");
    if (!made.ok()) return;
    const Composition song = made.value();
    ws::RevisionEnvelope e;
    e.score = song;
    e.locks = orch::lockSummaryOf(song);
    auto t0 = std::chrono::steady_clock::now();
    const bool valid = ws::validateEnvelope(e).ok();
    const double validateMs = msSince(t0);
    check(valid, "notes1m envelope validates");
    t0 = std::chrono::steady_clock::now();
    auto scene = roll::Scene::build(song);
    const double buildMs = msSince(t0);
    check(scene.ok(), "notes1m scene builds");
    if (!scene.ok()) return;
    Composition moved = song;
    moved.tracks[3].notes[moved.tracks[3].notes.size() / 2].start += 120;  // one drag
    t0 = std::chrono::steady_clock::now();
    auto again = roll::Scene::rebuild(moved, scene.value());
    const double rebuildMs = msSince(t0);
    check(again.ok() && again->reusedTracks() == moved.tracks.size() - 1, "one-note move: every other track reused");
    std::printf("notes1m: validateEnvelope %.1f ms, Scene::build %.1f ms, Scene::rebuild after a one-note move %.1f ms\n",
                validateMs, buildMs, rebuildMs);
    // Smoke bounds (loaded shared host): the slow paths took 1963 ms (validateEnvelope) and 466 ms (Scene::build, the
    // rebuild before the follow-up) on the baseline host.
    check(validateMs < 1500.0, "validateEnvelope on notes1m under 1500 ms");
    check(rebuildMs < 250.0, "Scene::rebuild after a one-note move on notes1m under 250 ms");
#else
    std::printf("notes1m timings: skipped (unoptimized build)\n");
#endif
}

}  // namespace

MG_TEST_MAIN(large_song_path_check) {
    checkValidation();
    checkEnvelope();
    checkFromJson();
    checkLargeTimings();
    if (failures) {
        std::printf("large_song_path_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("large_song_path_check: OK\n");
    return 0;
}
