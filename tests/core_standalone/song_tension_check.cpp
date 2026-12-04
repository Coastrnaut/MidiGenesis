// MG-637 follow-up (research paper/code mismatch item 14, song-engine path): a declared section tension reaches the song
// engine. gen::FormSection carries an optional tension (absent = neutral 0.5, byte-identical output); MGL sections with
// TENSION and AI/planner plans with a section "tension" carry it into gen::ComposeRequest (no request_lossy note for it);
// composeSong realizes it with the same mapping as the MGL compiler (gen::applyTension). Measured: higher declared tension
// gives a higher MG-262 tonal tension proxy and louder dynamics over fixed seeds and presets, a declared tension curve is
// followed by tension.curve_correlation, and Bass notes on chord changes keep their pitch. Qt-free; every preset incl.
// core-only. Usage: song_tension_check ; prints "song_tension_check: OK" on success.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/generators/tension.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

std::string scoreSha(const Composition& c) { return sha256Hex(midi::writeSmf(midi::compositionToSmf(c))); }

double meanTension(const Composition& c) {
    const auto w = analysis::tonalTensionCurve(c);
    double s = 0;
    for (const auto& x : w) s += x.tension;
    return w.empty() ? 0.0 : s / double(w.size());
}

double meanPitchedVelocity(const Composition& c) {
    double s = 0;
    std::size_t n = 0;
    for (const auto& t : c.tracks)
        if (t.role != TrackRole::Drums && t.role != TrackRole::Percussion)
            for (const auto& x : t.notes) { s += x.velocity; ++n; }
    return n ? s / double(n) : 0.0;
}

std::optional<double> curveCorrelation(const Composition& c) {
    for (const auto& v : analysis::computeExtendedMetrics(c))
        if (v.id == "tension.curve_correlation" && !v.unknown) return v.raw;
    return std::nullopt;
}

// Four 8-bar sections at energy 0.7 (every preset role plays); tension per section (nullopt = not declared).
gen::ComposeRequest request(const std::string& preset, std::uint64_t seed, const std::vector<std::optional<double>>& tension, bool humanize = true) {
    gen::ComposeRequest r;
    r.preset = preset;
    r.seed = seed;
    r.humanize = humanize;
    const char* labels[] = {"A", "B", "C", "D"};
    for (std::size_t i = 0; i < tension.size() && i < 4; ++i) {
        gen::FormSection s{labels[i], "verse", 8, 0.7};
        s.tension = tension[i];
        r.sections.push_back(s);
    }
    return r;
}

std::vector<std::optional<double>> all(std::optional<double> t) { return {t, t, t, t}; }

struct Stat { double mean = 0, sd = 0, dz = 0; int positive = 0; };
Stat paired(const std::vector<double>& diffs) {
    Stat s;
    for (double d : diffs) { s.mean += d; if (d > 0) ++s.positive; }
    s.mean /= double(diffs.size());
    for (double d : diffs) s.sd += (d - s.mean) * (d - s.mean);
    s.sd = std::sqrt(s.sd / double(diffs.size() - 1));
    s.dz = s.sd > 0 ? s.mean / s.sd : 0.0;
    return s;
}

}  // namespace

MG_TEST_MAIN(song_tension_check) {
    // ---- the field: absent by default, neutral 0.5 plays the same notes as no tension ----
    {
        const gen::FormSection plain{"A", "verse", 8, 0.5};
        CHECK(!plain.tension.has_value());
        static_assert(gen::kNeutralTension == 0.5, "neutral section tension");
        for (const char* preset : {"synthwave", "classical"})
            for (std::uint64_t seed : {1u, 7u}) {
                auto none = gen::composeSong(request(preset, seed, all(std::nullopt)));
                auto mid = gen::composeSong(request(preset, seed, all(0.5)));
                CHECK(none.ok() && mid.ok());
                CHECK_MSG(scoreSha(none.value()) == scoreSha(mid.value()), preset);
            }
        // a declared tension is the section's planned tension in the score; without one the derived default stays
        auto declared = gen::composeSong(request("synthwave", 3, {0.2, 0.9, std::nullopt, 0.4}));
        auto derived = gen::composeSong(request("synthwave", 3, all(std::nullopt)));
        CHECK(declared.ok() && derived.ok());
        CHECK(std::abs(declared.value().sections[0].tension - 0.2) < 1e-9);
        CHECK(std::abs(declared.value().sections[1].tension - 0.9) < 1e-9);
        CHECK(std::abs(declared.value().sections[2].tension - derived.value().sections[2].tension) < 1e-9);
        CHECK(std::abs(declared.value().sections[3].tension - 0.4) < 1e-9);
    }

    // ---- MGL sections with TENSION reach the compose request; no lossy note for tension ----
    {
        const std::string text = "MGL 1\nKEY C_MAJOR\nTEMPO 100\nSECTION A 8 BARS { TENSION 0.8 }\nSECTION B 8 BARS\n"
                                 "TRACK BASS { ENGINE bass_octave; ROLE BASS }\nTRACK LEAD { ENGINE contour_arch; ROLE LEAD }\n";
        auto doc = mgl::parseAny(text);
        CHECK(doc.ok());
        const auto p = mgl::toComposeRequest(*doc.document, 5);
        CHECK(p.request.sections.size() == 2);
        CHECK(p.request.sections[0].tension && std::abs(*p.request.sections[0].tension - 0.8) < 1e-9);
        CHECK(!p.request.sections[1].tension);
        for (const auto& d : p.diagnostics) CHECK_MSG(d.path != "/sections/0/tension", d.message);
        auto song = gen::composeSong(p.request);
        CHECK(song.ok());
    }

    // ---- AI / planner plans: an optional section "tension" round-trips and reaches the request ----
    {
        ai::SongPlan plan;
        plan.title = "Tension plan";
        plan.genre = "synthwave";
        plan.tempo = 100;
        plan.key = KeySignature{4, "minor"};
        plan.sections = {{"verse", "verse", 8, 0.6, ""}, {"chorus", "chorus", 8, 0.8, ""}};
        plan.tracks = {{TrackRole::Bass, "bass_octave", "", ""}, {TrackRole::Lead, "contour_wave", "", ""}};
        for (const auto& s : plan.sections) CHECK(!s.tension);
        Json j = ai::planToJson(plan);
        CHECK(!j["sections"].asArray()[0].contains("tension"));  // plans without tension serialize as before
        plan.sections[0].tension = 0.85;
        j = ai::planToJson(plan);
        auto back = ai::planFromJson(j);
        CHECK(back.ok());
        CHECK(back.value().sections[0].tension && std::abs(*back.value().sections[0].tension - 0.85) < 1e-9);
        CHECK(!back.value().sections[1].tension);
        const auto r = ai::requestFromPlan(back.value(), 11);
        CHECK(r.sections[0].tension && std::abs(*r.sections[0].tension - 0.85) < 1e-9);
        Json bad = j;
        JsonArray secs = bad["sections"].asArray();
        secs[0]["tension"] = 1.5;
        bad["sections"] = Json(secs);
        CHECK(!ai::planFromJson(bad).ok());  // out of range refused like energy
    }

    // ---- measured effect through composeSong on fixed seeds ----
    {
        const std::vector<std::string> presets = {"synthwave", "classical", "progressive_trance", "jazz"};
        const int seeds = 8;
        std::vector<double> dHiN, dNLo, dHiLo, vHiN, vNLo;
        for (const auto& preset : presets) {
            for (int s = 1; s <= seeds; ++s) {
                const auto seed = static_cast<std::uint64_t>(s);
                auto lo = gen::composeSong(request(preset, seed, all(0.1)));
                auto none = gen::composeSong(request(preset, seed, all(std::nullopt)));
                auto hi = gen::composeSong(request(preset, seed, all(0.9)));
                CHECK_MSG(lo.ok() && none.ok() && hi.ok(), preset);
                const double tl = meanTension(lo.value()), tn = meanTension(none.value()), th = meanTension(hi.value());
                const double vl = meanPitchedVelocity(lo.value()), vn = meanPitchedVelocity(none.value()), vh = meanPitchedVelocity(hi.value());
                std::printf("%s seed %d: tension proxy low %.4f none %.4f high %.4f; pitched velocity low %.1f none %.1f high %.1f\n", preset.c_str(), s, tl, tn,
                            th, vl, vn, vh);
                dHiN.push_back(th - tn);
                dNLo.push_back(tn - tl);
                dHiLo.push_back(th - tl);
                vHiN.push_back(vh - vn);
                vNLo.push_back(vn - vl);
            }
        }
        const Stat a = paired(dHiN), b = paired(dNLo), c = paired(dHiLo), va = paired(vHiN), vb = paired(vNLo);
        const auto n = dHiLo.size();
        std::printf("tension proxy high-none: mean %+.4f sd %.4f dz %.2f positive %d/%zu\n", a.mean, a.sd, a.dz, a.positive, n);
        std::printf("tension proxy none-low:  mean %+.4f sd %.4f dz %.2f positive %d/%zu\n", b.mean, b.sd, b.dz, b.positive, n);
        std::printf("tension proxy high-low:  mean %+.4f sd %.4f dz %.2f positive %d/%zu\n", c.mean, c.sd, c.dz, c.positive, n);
        std::printf("pitched velocity high-none: mean %+.2f dz %.2f positive %d/%zu; none-low: mean %+.2f dz %.2f positive %d/%zu\n", va.mean, va.dz,
                    va.positive, n, vb.mean, vb.dz, vb.positive, n);
        CHECK(a.mean > 0 && b.mean > 0 && c.mean > 0.02);
        CHECK(c.dz > 1.0);
        CHECK(c.positive == static_cast<int>(n));
        CHECK(va.positive == static_cast<int>(n) && vb.positive == static_cast<int>(n));

        // a declared tension curve (low, high, low, high) at flat energy is followed by tension.curve_correlation
        double sumR = 0;
        int positive = 0, known = 0;
        for (const auto& preset : presets)
            for (int s = 1; s <= seeds; ++s) {
                auto r = gen::composeSong(request(preset, static_cast<std::uint64_t>(s), {0.1, 0.9, 0.1, 0.9}));
                CHECK(r.ok());
                const auto corr = curveCorrelation(r.value());
                if (!corr) continue;
                ++known;
                sumR += *corr;
                if (*corr > 0) ++positive;
            }
        std::printf("declared curve 0.1/0.9/0.1/0.9: mean tension.curve_correlation %.4f, positive in %d of %d runs\n", known ? sumR / known : 0.0, positive, known);
        CHECK(known == static_cast<int>(presets.size()) * seeds);
        CHECK(sumR / known > 0.5 && positive >= known - 2);
    }

    // ---- Bass notes on chord changes keep their pitch (humanize off so notes line up) ----
    {
        for (std::uint64_t seed : {2u, 9u}) {
            auto base = gen::composeSong(request("synthwave", seed, all(std::nullopt), false));
            auto hi = gen::composeSong(request("synthwave", seed, all(1.0), false));
            CHECK(base.ok() && hi.ok());
            const Composition& cb = base.value();
            const Composition& ch = hi.value();
            const Track* bb = nullptr;
            const Track* bh = nullptr;
            for (const auto& t : cb.tracks) if (t.role == TrackRole::Bass) bb = &t;
            for (const auto& t : ch.tracks) if (t.role == TrackRole::Bass) bh = &t;
            CHECK(bb && bh && bb->notes.size() == bh->notes.size());
            std::size_t onsets = 0, moved = 0;
            for (std::size_t i = 0; i < bb->notes.size(); ++i) {
                const Note& x = bb->notes[i];
                CHECK(x.start == bh->notes[i].start);
                if (bh->notes[i].pitch != x.pitch) ++moved;
                if (std::any_of(cb.chords.begin(), cb.chords.end(), [&](const ChordEvent& e) { return e.start == x.start; })) {
                    ++onsets;
                    CHECK(bh->notes[i].pitch == x.pitch);
                }
            }
            std::printf("bass seed %llu: %zu notes on chord changes kept, %zu other notes moved\n", static_cast<unsigned long long>(seed), onsets, moved);
            CHECK(onsets > 0 && moved > 0);
        }
    }
    std::printf("song_tension_check: OK\n");
    return 0;
}
