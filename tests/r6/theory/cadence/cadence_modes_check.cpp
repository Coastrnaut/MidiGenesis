// MG-753 (R6-217) core.r6_theory_cadence_modes (spec US2; SC-003). Written from the MG-753 spec only (B5).
//   0. self-test: the independence comparison, applied to a test-local stand-in that returns the chord-map report under
//      the realised name, must flag it (so the check can see a mode that reads the chord map);
//   1. chord-map perturbations (romans replaced by another vocabulary roman, spans shifted by one beat, map removed) on
//      the 31 dev cadence passages and the 24 plan item 004 songs: the realised report is byte-identical (scenario 1) and the
//      chord-map report changes at every perturbed phrase end (scenario 2);
//   2. inner-voice perturbation of the final span (passages with at least three voices): the realised finding at that
//      phrase end changes, the chord-map report is byte-identical (scenario 3);
//   3. both reports present with their mode names and their own key fields (scenario 4);
//   4. declared-key perturbation: the realised notes_only report is byte-identical (scenario 5).
// Usage: r6_theory_cadence_modes_check <dev fixture dir> <songs dir> <cadence test dir>
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "cadence_support.h"

namespace {
using namespace mg;
using namespace mg::theory;
using namespace mg::cadtest;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

using ModeFn = std::function<CadenceModeReport(const Composition&, const CadenceOptions&)>;

const std::vector<std::string>& vocab(bool minor) {
    static const std::vector<std::string> major = {"I", "ii", "iii", "IV", "V", "vi", "viio", "V7", "ii7", "viio7", "viih7"};
    static const std::vector<std::string> minorV = {"i", "iio", "III", "iv", "V", "VI", "viio", "V7", "iih7", "viio7"};
    return minor ? minorV : major;
}

// The three chord-map perturbations of plan "Test approach".
std::vector<std::pair<std::string, Composition>> chordMapPerturbations(const Composition& c) {
    std::vector<std::pair<std::string, Composition>> out;
    const bool minor = c.key.scale != "major";
    {
        Composition x = c;
        const auto& v = vocab(minor);
        for (auto& ch : x.chords) {
            auto it = std::find(v.begin(), v.end(), ch.roman);
            ch.roman = it == v.end() ? v.front() : v[static_cast<std::size_t>((it - v.begin() + 1)) % v.size()];
        }
        out.emplace_back("romans", std::move(x));
    }
    {
        Composition x = c;
        const Tick beat = c.timeMap.ticksPerBeat(0);
        for (auto& ch : x.chords) ch.start += beat;
        out.emplace_back("shift_one_beat", std::move(x));
    }
    {
        Composition x = c;
        x.chords.clear();
        out.emplace_back("map_removed", std::move(x));
    }
    return out;
}

// True when `mode` gives byte-identical reports on the song and every chord-map perturbation.
bool chordMapIndependent(const ModeFn& mode, const Composition& c, const CadenceOptions& o, std::string& which) {
    const std::string base = toJson(mode(c, o)).dump();
    for (const auto& [name, x] : chordMapPerturbations(c))
        if (toJson(mode(x, o)).dump() != base) {
            which = name;
            return false;
        }
    return true;
}

std::string entryAt(const CadenceModeReport& r, Tick t) {
    for (const auto& f : r.findings)
        if (f.tick == t) return findingToJson(f).dump();
    for (const auto& n : r.notApplicable)
        if (n.tick && *n.tick == t) return "na:" + n.reason + ":" + n.detail;
    return "";
}

std::string verdictAt(const CadenceModeReport& r, Tick t) {
    for (const auto& f : r.findings)
        if (f.tick == t) return f.subtype + "|" + f.evidence["iac_reason"].dump() + "|" + f.evidence["none_reason"].dump();
    for (const auto& n : r.notApplicable)
        if (n.tick && *n.tick == t) return "na:" + n.reason;
    return "";
}

struct Totals {
    std::size_t songs = 0, realisedIdentical = 0, perturbedEnds = 0, changedEnds = 0;
};

void checkSong(const std::string& id, const Composition& c, const CadenceOptions& o, const KeySignature* supplied, Totals& t) {
    ++t.songs;
    ModeFn realised = [&](const Composition& x, const CadenceOptions& oo) {
        if (supplied) return checkCadencesRealisedWithKey(x, *supplied, oo);
        auto r = checkCadences(x, oo);
        return r.ok() ? r.value().realised : CadenceModeReport{};
    };
    std::string which;
    if (chordMapIndependent(realised, c, o, which)) ++t.realisedIdentical;
    else fail(id + ": realised report changed under chord-map perturbation " + which);
    // Sensitivity: the chord-map report changes at every phrase end that has a finding.
    const auto cm = checkCadencesChordMap(c, o);
    for (const auto& [name, x] : chordMapPerturbations(c)) {
        const auto cm2 = checkCadencesChordMap(x, o);
        if (name == "map_removed") {
            ++t.perturbedEnds;
            if (toJson(cm2).dump() != toJson(cm).dump()) ++t.changedEnds;
            else fail(id + ": chord-map report unchanged without its map");
            continue;
        }
        for (const auto& f : cm.findings) {
            ++t.perturbedEnds;
            if (entryAt(cm2, f.tick) != entryAt(cm, f.tick)) ++t.changedEnds;
            else fail(id + ": chord-map report unchanged at " + std::to_string(f.tick) + " under " + name);
        }
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_cadence_modes_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_theory_cadence_modes_check <dev dir> <songs dir> <cadence test dir>\n");
        return 2;
    }
    const fs::path dev = argv[1], songsDir = argv[2];
    std::vector<std::string> errors;
    const auto passages = cadencePassages(dev, errors);
    const auto songs = loadSongs(songsDir, errors);
    for (const auto& e : errors) fail(e);

    // 0. self-test of the comparison.
    if (!passages.empty()) {
        const auto& p = passages.front();
        ModeFn standIn = [](const Composition& x, const CadenceOptions& o) {
            auto r = checkCadencesChordMap(x, o);
            r.mode = "realised_notes";
            return r;
        };
        std::string which;
        EXPECT(!chordMapIndependent(standIn, p.comp, p.options(), which),
               "self-test: the comparison did not flag a stand-in that reads the chord map");
    }

    Totals dt, st;
    std::size_t innerChecked = 0, innerVerdictChanged = 0, keyChecked = 0;
    std::map<std::string, std::size_t> innerPerTexture;
    for (const auto& p : passages) {
        const auto o = p.options();
        // 1. with the construction key supplied and with the notes_only key.
        checkSong(p.id + " (supplied)", p.comp, o, &p.constructionKey, dt);
        checkSong(p.id + " (notes_only)", p.comp, o, nullptr, dt);
        // 2. inner voices of the final span moved up a semitone.
        if (p.comp.tracks.size() >= 3) {
            for (Tick tf : p.phraseEnds) {
                Composition x = p.comp;
                for (std::size_t i = 1; i + 1 < x.tracks.size(); ++i)
                    for (auto& n : x.tracks[i].notes)
                        if (n.start >= tf) n.pitch += 1;
                const auto r0 = checkCadencesRealisedWithKey(p.comp, p.constructionKey, o);
                const auto r1 = checkCadencesRealisedWithKey(x, p.constructionKey, o);
                ++innerChecked;
                ++innerPerTexture[p.texture];
                EXPECT(entryAt(r1, tf) != entryAt(r0, tf), p.id + ": realised finding unchanged under an inner-voice change");
                if (verdictAt(r1, tf) != verdictAt(r0, tf)) ++innerVerdictChanged;
                EXPECT(toJson(checkCadencesChordMap(x, o)).dump() == toJson(checkCadencesChordMap(p.comp, o)).dump(),
                       p.id + ": chord-map report changed under an inner-voice change");
            }
        }
        // 3. both reports.
        auto both = checkCadences(p.comp, o);
        EXPECT(both.ok(), p.id + ": checkCadences failed");
        if (both.ok()) {
            const Json j = toJson(both.value());
            EXPECT(j["realised_notes"]["mode"].asString() == "realised_notes" && j["chord_map"]["mode"].asString() == "chord_map",
                   p.id + ": mode names");
            EXPECT(j["realised_notes"]["key_source"].asString() == "notes_only" && j["chord_map"]["key_source"].asString() == "declared",
                   p.id + ": key sources");
            EXPECT(j["realised_notes"].contains("key_estimate") && !j["chord_map"].contains("key_estimate"), p.id + ": key fields");
        }
        // 4. declared key moved a fourth and a key change added: realised notes_only report unchanged.
        {
            Composition x = p.comp;
            x.key.tonic = (x.key.tonic + 5) % 12;
            x.keyChanges.push_back({1, KeySignature{(x.key.tonic + 2) % 12, "major"}});
            auto a = checkCadences(p.comp, o), b = checkCadences(x, o);
            ++keyChecked;
            EXPECT(a.ok() && b.ok() && toJson(a.value().realised).dump() == toJson(b.value().realised).dump(),
                   p.id + ": realised report changed with the declared key");
        }
    }
    for (const auto& s : songs) {
        CadenceOptions o;
        checkSong("song " + s.name, s.comp, o, nullptr, st);
        Composition x = s.comp;
        x.key.tonic = (x.key.tonic + 7) % 12;
        auto a = checkCadences(s.comp, o), b = checkCadences(x, o);
        ++keyChecked;
        EXPECT(a.ok() && b.ok() && toJson(a.value().realised).dump() == toJson(b.value().realised).dump(),
               "song " + s.name + ": realised report changed with the declared key");
    }
    EXPECT(dt.songs == 62 && st.songs == 24, "expected 31 passages x 2 key sources and 24 songs");

    if (failures) {
        std::printf("r6_theory_cadence_modes_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_cadence_modes_check: OK dev realised_identical=%zu/%zu chord_map_changed=%zu/%zu; songs "
                "realised_identical=%zu/%zu chord_map_changed=%zu/%zu; inner_voice=%zu (verdict changed %zu; chorale=%zu pop=%zu "
                "worked_example=%zu); declared_key=%zu\n",
                dt.realisedIdentical, dt.songs, dt.changedEnds, dt.perturbedEnds, st.realisedIdentical, st.songs, st.changedEnds,
                st.perturbedEnds, innerChecked, innerVerdictChanged, innerPerTexture["chorale"], innerPerTexture["pop"],
                innerPerTexture["worked_example"], keyChecked);
    return 0;
}
