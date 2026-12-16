// MG-250 genre profile catalog: counts, documentation, distinctness, bounded deterministic generation, rights text,
// preserved historical presets. The descriptor oracle below recomputes the 12 fields from raw preset fields.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/validate.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

using namespace mg;
using namespace mg::gen;

namespace {

const std::vector<std::string> kHistorical = {"progressive_trance", "techno", "ambient", "synthwave", "classical",
                                              "cinematic", "jazz", "progressive_rock", "piano_solo", "experimental"};
const std::set<std::string> kRequiredFamilies = {"electronic", "acoustic", "jazz", "classical", "ambient", "experimental"};
const std::set<std::string> kGrammars = {"pop", "classical", "jazz", "trance", "ambient", "modal"};

std::vector<FormSection> formOf(const GenrePreset& p) {
    auto f = p.form.find(':') != std::string::npos ? parseForm(p.form) : formTemplate(p.form);
    return f ? f.value() : std::vector<FormSection>{};
}

// Independent oracle: the 12 descriptor fields derived from raw fields (data-model.md), not via the library.
std::vector<std::string> oracleDescriptor(const GenreProfile& g) {
    const auto& p = g.preset;
    auto form = formOf(p);
    int total = 0;
    for (const auto& s : form) total += s.bars;
    std::vector<std::string> roles;
    std::string drum = "none", bass = "none", melodic;
    for (const auto& r : p.roles) {
        roles.push_back(roleName(r.role));
        if (r.role == TrackRole::Drums && drum == "none") drum = r.strategy;
        if (r.role == TrackRole::Bass && bass == "none") bass = r.strategy;
    }
    for (const auto& r : p.roles)
        if (r.role == TrackRole::Lead) { melodic = r.strategy; break; }
    if (melodic.empty())
        for (const auto& r : p.roles)
            if (r.role != TrackRole::Drums && r.role != TrackRole::Bass) { melodic = r.strategy; break; }
    if (melodic.empty()) melodic = "none";
    std::sort(roles.begin(), roles.end());
    std::string roleSet;
    for (const auto& r : roles) roleSet += (roleSet.empty() ? "" : "+") + r;
    std::ostringstream groove;
    groove << p.groove << "@" << std::round(p.grooveAmount * 4.0) / 4.0;
    return {g.family,
            std::to_string(g.meterNumerator) + "/" + std::to_string(g.meterDenominator),
            std::to_string(static_cast<int>(std::floor(p.tempoDefault / 20.0))),
            groove.str(),
            p.grammar,
            p.defaultKey.scale,
            std::to_string(p.barsPerChord),
            std::to_string(form.size()) + "x" + std::to_string(total),
            roleSet,
            drum,
            bass,
            melodic};
}

int hamming(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    int d = 0;
    for (std::size_t i = 0; i < a.size(); ++i) d += a[i] != b[i];
    return d;
}

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string allText(const GenreProfile& g) {
    std::string t = g.preset.id + " " + g.preset.name + " " + g.preset.description + " " + g.rhythmicFeel + " " + g.harmonicTendency + " " + g.sources;
    for (const auto& s : g.preset.styleTargets) t += " " + s;
    return t;
}

}  // namespace

class TestGenreProfiles : public QObject {
    Q_OBJECT
private slots:
    void catalogCounts() {
        const auto& all = genreProfiles();
        std::size_t hist = 0, added = 0;
        for (const auto& g : all) (g.historical ? hist : added)++;
        qInfo("profiles: %zu total, %zu historical, %zu new", all.size(), hist, added);
        QCOMPARE(hist, std::size_t(10));
        QVERIFY(added >= 40);
        QVERIFY(all.size() >= 50);
        for (std::size_t i = 0; i < kHistorical.size(); ++i) {
            QCOMPARE(all[i].preset.id, kHistorical[i]);
            QVERIFY(all[i].historical);
        }
        for (std::size_t i = kHistorical.size(); i < all.size(); ++i) QVERIFY(!all[i].historical);
    }

    void familyMinimums() {
        std::map<std::string, int> perFamily;
        std::set<std::string> known(genreFamilies().begin(), genreFamilies().end());
        for (const auto& g : genreProfiles()) {
            QVERIFY2(known.count(g.family) == 1, (g.preset.id + ": family " + g.family).c_str());
            if (!g.historical) perFamily[g.family]++;
        }
        for (const auto& [f, n] : perFamily) qInfo("new profiles in %s: %d", f.c_str(), n);
        for (const auto& f : kRequiredFamilies) QVERIFY2(perFamily[f] >= 4, f.c_str());
    }

    void documentationComplete() {
        const auto& reg = GeneratorRegistry::builtin();
        std::set<std::string> ids, names;
        for (const auto& g : genreProfiles()) {
            const auto& p = g.preset;
            const char* id = p.id.c_str();
            QVERIFY2(ids.insert(p.id).second, id);
            QVERIFY2(names.insert(lower(p.name)).second, id);
            QVERIFY2(!p.id.empty() && std::all_of(p.id.begin(), p.id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }), id);
            QVERIFY2(p.tempoMin >= 40 && p.tempoMin <= p.tempoDefault && p.tempoDefault <= p.tempoMax && p.tempoMax <= 200, id);
            QVERIFY2(g.meterNumerator >= 2 && g.meterNumerator <= 12 && (g.meterDenominator == 4 || g.meterDenominator == 8), id);
            QVERIFY2(theory::findScale(p.defaultKey.scale).ok() && p.defaultKey.tonic >= 0 && p.defaultKey.tonic <= 11, id);
            QVERIFY2(!formOf(p).empty(), id);
            QVERIFY2(kGrammars.count(p.grammar) == 1, id);
            QVERIFY2(p.barsPerChord >= 1, id);
            QVERIFY2(findGroove(p.groove).ok(), id);
            QVERIFY2(!p.roles.empty(), id);
            for (const auto& r : p.roles) {
                QVERIFY2(reg.contains(r.strategy), (p.id + ": " + r.strategy).c_str());
                QVERIFY2(r.instrument.empty() || theory::findInstrument(r.instrument).ok(), (p.id + ": " + r.instrument).c_str());
            }
            QVERIFY2(!p.description.empty() && p.styleTargets.size() >= 3, id);
            QVERIFY2(!g.rhythmicFeel.empty() && !g.harmonicTendency.empty() && !g.sources.empty(), id);
            auto f = findGenreProfile(p.id);
            QVERIFY2(f.ok() && f.value().preset.id == p.id, id);
            QVERIFY2(findPreset(p.id).ok(), id);
        }
    }

    void distinctness() {
        const auto& all = genreProfiles();
        std::vector<std::vector<std::string>> d;
        for (const auto& g : all) {
            auto o = oracleDescriptor(g);
            QCOMPARE(o.size(), std::size_t(12));
            QVERIFY2(o == genreDescriptor(g), g.preset.id.c_str());
            d.push_back(o);
        }
        // Pairs involving a new profile must differ in >= 4 of 12 fields. Pairs of two frozen historical presets
        // cannot be changed (FR-007); they are reported and the documented exception is pinned exactly.
        int minNew = 99, minHist = 99;
        std::vector<std::string> closestNew, histBelow;
        std::map<int, int> histogram;
        for (std::size_t i = 0; i < all.size(); ++i)
            for (std::size_t j = i + 1; j < all.size(); ++j) {
                int h = hamming(d[i], d[j]);
                QCOMPARE(descriptorHamming(all[i], all[j]), h);
                histogram[h]++;
                std::string pair = all[i].preset.id + "~" + all[j].preset.id;
                if (all[i].historical && all[j].historical) {
                    minHist = std::min(minHist, h);
                    if (h < 4) histBelow.push_back(pair + "(" + std::to_string(h) + ")");
                    continue;
                }
                if (h < minNew) { minNew = h; closestNew.clear(); }
                if (h == minNew) closestNew.push_back(pair);
                QVERIFY2(h >= 4, (pair + ": Hamming " + std::to_string(h)).c_str());
            }
        std::string pairs, below, hist;
        for (const auto& c : closestNew) pairs += c + " ";
        for (const auto& c : histBelow) below += c + " ";
        for (const auto& [h, n] : histogram) hist += std::to_string(h) + ":" + std::to_string(n) + " ";
        qInfo("pairs involving a new profile: minimum Hamming %d; closest: %s", minNew, pairs.c_str());
        qInfo("historical-only pairs: minimum Hamming %d; below 4: %s", minHist, below.c_str());
        qInfo("Hamming histogram over all %zu pairs: %s", all.size() * (all.size() - 1) / 2, hist.c_str());
        QVERIFY(minNew >= 4);
        QCOMPARE(below, std::string("classical~piano_solo(3) "));  // frozen MG-060 pair, documented exception
        // Without piano_solo, the remaining 51 profiles all differ pairwise in >= 4 fields (>= 50 required).
    }

    void boundedDeterministicGeneration() {
        double slowest = 0;
        std::string slowestId;
        for (const auto& g : genreProfiles()) {
            if (g.historical) continue;  // historical presets are covered by test_song
            const auto& p = g.preset;
            int formBars = 0;
            for (const auto& s : formOf(p)) formBars += s.bars;
            std::vector<std::uint8_t> first;
            for (std::uint64_t seed : {1ull, 2ull}) {
                auto req = profileRequest(g, seed);
                QCOMPARE(req.preset, p.id);
                QElapsedTimer t;
                t.start();
                auto c = composeSong(req);
                double ms = static_cast<double>(t.elapsed());
                if (ms > slowest) { slowest = ms; slowestId = p.id; }
                qInfo("compose %s seed %llu: %.0f ms, %d bars", p.id.c_str(), static_cast<unsigned long long>(seed), ms, formBars);
                QVERIFY2(c.ok(), (p.id + ": " + (c.ok() ? "" : c.error().message)).c_str());
                const auto& song = c.value();
                auto diags = validateComposition(song);
                QVERIFY2(!hasErrors(diags), (p.id + "\n" + formatDiagnostics(diags)).c_str());
                QCOMPARE(song.totalBars(), formBars);
                QVERIFY(formBars <= 2048);
                auto m = song.timeMap.meterAtBar(0);
                QVERIFY2(m.numerator == g.meterNumerator && m.denominator == g.meterDenominator, p.id.c_str());
                QVERIFY2(std::abs(song.timeMap.bpmAt(0) - p.tempoDefault) < 0.01, p.id.c_str());
                QCOMPARE(song.tracks.size(), p.roles.size());
                for (const auto& tr : song.tracks) {
                    QVERIFY2(!tr.notes.empty(), (p.id + "/" + tr.name).c_str());
                    for (const auto& n : tr.notes) QVERIFY(n.pitch >= 0 && n.pitch <= 127 && n.velocity >= 1 && n.velocity <= 127);
                }
                auto bytes = midi::writeSmf(midi::compositionToSmf(song));
                QVERIFY(midi::readSmf(bytes).ok());
                if (seed == 1) {
                    auto again = composeSong(req);
                    QVERIFY(again.ok());
                    QVERIFY2(midi::writeSmf(midi::compositionToSmf(again.value())) == bytes, (p.id + ": not deterministic").c_str());
                    first = bytes;
                } else {
                    QVERIFY2(bytes != first, (p.id + ": seed ignored").c_str());
                }
            }
        }
        qInfo("slowest single compose: %s %.0f ms", slowestId.c_str(), slowest);
        QVERIFY2(slowest < 20000, ("compose time bound exceeded by " + slowestId).c_str());
    }

    void rightsSafeText() {
        const std::vector<std::string> forbidden = {"in the style of", "sounds like", "authentic", "artist", "cover of", "inspired by", "a la ", "tribute"};
        for (const auto& g : genreProfiles()) {
            if (g.historical) continue;
            auto t = lower(allText(g));
            for (const auto& f : forbidden) QVERIFY2(t.find(f) == std::string::npos, (g.preset.id + ": '" + f + "'").c_str());
        }
    }

    void historyPreservedAndErrors() {
        const auto& presets = genrePresets();
        QCOMPARE(presets.size(), std::size_t(10));
        for (std::size_t i = 0; i < presets.size(); ++i) {
            QCOMPARE(presets[i].id, kHistorical[i]);
            const auto& h = genreProfiles()[i].preset;
            QCOMPARE(h.id, presets[i].id);
            QCOMPARE(h.name, presets[i].name);
            QCOMPARE(h.form, presets[i].form);
            QCOMPARE(h.grammar, presets[i].grammar);
            QCOMPARE(h.tempoDefault, presets[i].tempoDefault);
            QCOMPARE(h.roles.size(), presets[i].roles.size());
            for (std::size_t r = 0; r < h.roles.size(); ++r) QCOMPARE(h.roles[r].strategy, presets[i].roles[r].strategy);
            QCOMPARE(genreProfiles()[i].meterNumerator, 4);
        }
        auto missing = findGenreProfile("no_such_profile");
        QVERIFY(!missing.ok());
        QCOMPARE(missing.error().code, std::string("song.unknown_preset"));
        auto viaPreset = findPreset("no_such_profile");
        QVERIFY(!viaPreset.ok());
        QCOMPARE(viaPreset.error().code, std::string("song.unknown_preset"));
        ComposeRequest bad;
        bad.preset = "no_such_profile";
        QVERIFY(!composeSong(bad).ok());
    }

    void documentedInGuide() {
        std::ifstream in(std::string(MG_FIXTURE_DIR) + "/../../docs/guides/engines.md");
        QVERIFY2(in.good(), "docs/guides/engines.md missing");
        std::stringstream ss;
        ss << in.rdbuf();
        std::string doc = ss.str();
        const auto from = doc.find("\n### Genre profiles (MG-250)");  // the part about them (engines reference), up to the next part
        QVERIFY(from != std::string::npos);
        doc = doc.substr(from + 1, std::min(doc.find("\n### ", from + 1), doc.find("\n## ", from + 1)) - from - 1);
        for (const auto& g : genreProfiles()) QVERIFY2(doc.find("`" + g.preset.id + "`") != std::string::npos, g.preset.id.c_str());
    }
};

MG_QTEST_GUILESS_MAIN(test_genre_profiles, TestGenreProfiles)
#include "test_genre_profiles.moc"
