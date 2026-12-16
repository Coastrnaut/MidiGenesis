// MG-251 arrangement template catalog: counts and fields, metre/duration coverage, compile of every template,
// duration windows with an independent time-map cross-check, unique names and aliases, structural distance
// (independent oracle), deterministic composition respecting per-section roles, typed errors, frozen history.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <set>
#include <sstream>

#include "midigenesis/core/validate.h"
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::gen;

namespace {

// Frozen copies of the 8 MG-060 templates (FR-009): any change to them fails this test.
const std::vector<std::pair<std::string, std::string>> kHistorical = {
    {"progressive_trance", "intro:16,build:32,theme:32,breakdown:16,climax:48,outro:16"},
    {"pop", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,bridge:8,chorus3:16,outro:8"},
    {"edm_short", "intro:8,build1:8,drop1:16,breakdown:8,build2:8,drop2:16,outro:8"},
    {"classical_aba", "a1:16,b:16,a2:16"},
    {"ambient_arc", "emerge:16,drift:32,bloom:24,dissolve:16"},
    {"jazz_aaba", "a1:8,a2:8,b:8,a3:8"},
    {"rock", "intro:8,verse1:16,chorus1:16,verse2:16,chorus2:16,solo:16,chorus3:16,outro:8"},
    {"cinematic", "opening:16,rise:24,climax:16,resolution:16"}};

bool snake(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

int totalBars(const ArrangementTemplate& t) {
    int n = 0;
    for (const auto& s : t.sections) n += s.bars;
    return n;
}

// Independent oracle for the structural distance (own edit distance and curve sampling).
double oracleDistance(const ArrangementTemplate& a, const ArrangementTemplate& b) {
    auto types = [](const ArrangementTemplate& t) {
        std::vector<std::string> v;
        for (const auto& s : t.sections) {
            std::string x = s.label;
            while (!x.empty() && x.back() >= '0' && x.back() <= '9') x.pop_back();
            v.push_back(x.empty() ? s.label : x);
        }
        return v;
    };
    auto ta = types(a), tb = types(b);
    std::vector<std::vector<int>> d(ta.size() + 1, std::vector<int>(tb.size() + 1));
    for (std::size_t i = 0; i <= ta.size(); ++i) d[i][0] = static_cast<int>(i);
    for (std::size_t j = 0; j <= tb.size(); ++j) d[0][j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= ta.size(); ++i)
        for (std::size_t j = 1; j <= tb.size(); ++j)
            d[i][j] = std::min({d[i - 1][j] + 1, d[i][j - 1] + 1, d[i - 1][j - 1] + (ta[i - 1] == tb[j - 1] ? 0 : 1)});
    double c1 = double(d[ta.size()][tb.size()]) / double(std::max(ta.size(), tb.size()));
    auto beats = [](const ArrangementTemplate& t) { return double(totalBars(t)) * t.meterNumerator * 4.0 / t.meterDenominator; };
    double c2 = std::min(1.0, std::fabs(std::log(beats(a) / beats(b)) / std::log(2.0)));
    double c3 = a.meterNumerator * 100 + a.meterDenominator == b.meterNumerator * 100 + b.meterDenominator ? 0.0 : 1.0;
    auto energyAt = [](const ArrangementTemplate& t, double frac) {
        double pos = frac * totalBars(t);
        int start = 0;
        for (const auto& s : t.sections) {
            if (pos < start + s.bars) return s.energy;
            start += s.bars;
        }
        return t.sections.back().energy;
    };
    double sum = 0;
    for (int k = 0; k < 64; ++k) sum += std::fabs(energyAt(a, (k + 0.5) / 64.0) - energyAt(b, (k + 0.5) / 64.0));
    double c4 = std::min(1.0, 2.0 * sum / 64.0);
    return (c1 + c2 + c3 + c4) / 4.0;
}

const std::map<char, TrackRole> kLetters = {{'D', TrackRole::Drums},  {'B', TrackRole::Bass},     {'K', TrackRole::Piano},
                                            {'C', TrackRole::Chords}, {'P', TrackRole::Pad},      {'S', TrackRole::Strings},
                                            {'A', TrackRole::Arpeggio}, {'G', TrackRole::Guitar}, {'L', TrackRole::Lead},
                                            {'W', TrackRole::Winds},  {'R', TrackRole::Brass},    {'X', TrackRole::Percussion}};

}  // namespace

class TestArrangementTemplates : public QObject {
    Q_OBJECT
private slots:
    void catalogCountsAndFields() {
        auto st = validateArrangementCatalog();
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        const auto& all = arrangementTemplates();
        std::size_t hist = 0, added = 0;
        for (const auto& t : all) (t.historical ? hist : added)++;
        qInfo("templates: %zu total, %zu historical, %zu new", all.size(), hist, added);
        QCOMPARE(hist, std::size_t(8));
        QVERIFY(added >= 100);
        const std::set<std::string> families = {"song", "dance", "jazz", "classical", "score", "ambient", "folk", "experimental"};
        std::map<std::string, int> perFamily;
        for (std::size_t i = 0; i < all.size(); ++i) {
            const auto& t = all[i];
            QCOMPARE(t.historical, i < 8);
            const char* id = t.id.c_str();
            QVERIFY2(!t.name.empty() && !t.description.empty() && !t.sources.empty(), id);
            QVERIFY2(t.tempo >= 40 && t.tempo <= 200, id);
            QVERIFY2(!t.sections.empty() && totalBars(t) <= 2048, id);
            if (t.historical) continue;
            perFamily[t.family]++;
            QVERIFY2(families.count(t.family) == 1, id);
            QVERIFY2(!t.aliases.empty(), id);
            QVERIFY2(t.meterNumerator >= 2 && t.meterNumerator <= 15 && (t.meterDenominator == 4 || t.meterDenominator == 8), id);
            QVERIFY2(1 <= t.minMinutes && t.minMinutes <= t.maxMinutes && t.maxMinutes <= 20, id);
            for (const auto& s : t.sections) {
                QVERIFY2(s.bars >= 1 && s.bars <= 2048 && s.energy >= 0 && s.energy <= 1 && !s.roles.empty(), (t.id + "/" + s.label).c_str());
                QVERIFY2(snake(s.label), (t.id + "/" + s.label).c_str());
            }
        }
        for (const auto& [f, n] : perFamily) qInfo("new templates in %s: %d", f.c_str(), n);
    }

    void durationAndMetreCoverage() {
        const double edges[] = {1, 3, 6, 10, 15, 20.000001};
        int bands[5] = {0, 0, 0, 0, 0};
        std::set<std::string> metres;
        int non44 = 0;
        for (const auto& t : arrangementTemplates()) {
            if (t.historical) continue;
            double m = templateMinutes(t, t.tempo);
            for (int b = 0; b < 5; ++b)
                if (m >= edges[b] && m < edges[b + 1]) bands[b]++;
            metres.insert(std::to_string(t.meterNumerator) + "/" + std::to_string(t.meterDenominator));
            if (!(t.meterNumerator == 4 && t.meterDenominator == 4)) ++non44;
        }
        std::string ms;
        for (const auto& m : metres) ms += m + " ";
        qInfo("duration bands [1,3) %d, [3,6) %d, [6,10) %d, [10,15) %d, [15,20] %d; metres (%zu): %s; non-4/4 %d", bands[0], bands[1],
              bands[2], bands[3], bands[4], metres.size(), ms.c_str(), non44);
        for (int b : bands) QVERIFY(b >= 5);
        QVERIFY(metres.size() >= 8);
        QVERIFY(non44 >= 20);
    }

    void everyTemplateCompiles() {
        for (const auto& t : arrangementTemplates()) {
            Composition c;
            TimeMap tm(480);
            tm.setTempo(0, t.tempo);
            tm.setMeter(0, t.meterNumerator, t.meterDenominator);
            c.timeMap = tm;
            auto form = templateFormSections(t);
            auto st = planSections(c, form);
            QVERIFY2(st.ok(), t.id.c_str());
            QCOMPARE(c.sections.size(), t.sections.size());
            int bar = 0;
            for (std::size_t i = 0; i < c.sections.size(); ++i) {
                QCOMPARE(c.sections[i].startBar, bar);
                QCOMPARE(c.sections[i].bars, t.sections[i].bars);
                QCOMPARE(c.sections[i].energy, t.sections[i].energy);
                QCOMPARE(c.sections[i].label, t.sections[i].label);
                bar += t.sections[i].bars;
            }
            QCOMPARE(c.totalBars(), totalBars(t));
        }
    }

    void durationsValidated() {
        double worst = 0;
        for (const auto& t : arrangementTemplates()) {
            double beats = double(totalBars(t)) * t.meterNumerator * 4.0 / t.meterDenominator;
            double minutes = beats / t.tempo;
            QVERIFY(std::fabs(minutes - templateMinutes(t, t.tempo)) < 1e-9);
            TimeMap tm(480);
            tm.setTempo(0, t.tempo);
            tm.setMeter(0, t.meterNumerator, t.meterDenominator);
            double seconds = tm.tickToSeconds(tm.barToTick(totalBars(t)));
            double diff = std::fabs(seconds - minutes * 60.0);
            worst = std::max(worst, diff);
            // tempo is stored as integer microseconds per quarter: allow 1 ms plus 2 ppm of the duration
            QVERIFY2(diff <= 0.001 + 2e-6 * seconds, (t.id + ": time map disagrees").c_str());
            if (!t.historical)
                QVERIFY2(minutes >= t.minMinutes && minutes <= t.maxMinutes, (t.id + ": " + std::to_string(minutes) + " min").c_str());
        }
        qInfo("largest formula vs time-map difference: %.6f s", worst);
    }

    void uniqueNamesAndAliases() {
        std::map<std::string, std::string> owner;
        for (const auto& t : arrangementTemplates()) {
            QVERIFY2(snake(t.id), t.id.c_str());
            QVERIFY2(owner.emplace(t.id, t.id).second, ("duplicate " + t.id).c_str());
            for (const auto& a : t.aliases) {
                QVERIFY2(snake(a), a.c_str());
                QVERIFY2(owner.emplace(a, t.id).second, ("duplicate alias " + a).c_str());
                auto byAlias = findArrangementTemplate(a);
                QVERIFY2(byAlias.ok() && byAlias.value().id == t.id, a.c_str());
            }
            auto byId = findArrangementTemplate(t.id);
            QVERIFY(byId.ok() && byId.value().id == t.id);
        }
        qInfo("names in the form namespace: %zu", owner.size());
    }

    void structuralDistance() {
        const auto& all = arrangementTemplates();
        double minNew = 9, minHist = 9;
        std::vector<std::pair<double, std::string>> pairs;
        for (std::size_t i = 0; i < all.size(); ++i)
            for (std::size_t j = i + 1; j < all.size(); ++j) {
                double d = oracleDistance(all[i], all[j]);
                QVERIFY2(std::fabs(d - templateDistance(all[i], all[j])) < 1e-9, (all[i].id + "~" + all[j].id).c_str());
                if (all[i].historical && all[j].historical) { minHist = std::min(minHist, d); continue; }
                minNew = std::min(minNew, d);
                pairs.push_back({d, all[i].id + "~" + all[j].id});
                QVERIFY2(d >= 0.10, (all[i].id + "~" + all[j].id + " distance " + std::to_string(d)).c_str());
            }
        std::sort(pairs.begin(), pairs.end());
        std::string closest;
        for (std::size_t k = 0; k < 5 && k < pairs.size(); ++k) closest += pairs[k].second + "(" + std::to_string(pairs[k].first).substr(0, 5) + ") ";
        qInfo("pairs involving a new template: %zu, minimum distance %.4f; closest: %s", pairs.size(), minNew, closest.c_str());
        qInfo("historical-only pairs: minimum distance %.4f (reported only; frozen)", minHist);
        QVERIFY(minNew >= 0.10);
    }

    void composeRespectsRolesAndIsDeterministic() {
        double slowest = 0;
        std::string slowestId;
        int n = 0;
        for (const auto& t : arrangementTemplates()) {
            if (t.historical) continue;
            ComposeRequest req;
            req.preset = "ambient";
            req.form = (n % 2 == 0) ? t.id : t.aliases.front();  // ids and aliases both resolve
            req.tempo = t.tempo;
            req.meterNumerator = t.meterNumerator;
            req.meterDenominator = t.meterDenominator;
            req.seed = 1;
            req.humanize = false;  // role-per-section property holds before humanization timing offsets
            ++n;
            QElapsedTimer timer;
            timer.start();
            auto a = composeSong(req);
            double ms = double(timer.elapsed());
            if (ms > slowest) { slowest = ms; slowestId = t.id; }
            QVERIFY2(a.ok(), (t.id + ": " + (a.ok() ? "" : a.error().message)).c_str());
            auto b = composeSong(req);
            QVERIFY(b.ok());
            const auto& song = a.value();
            QVERIFY2(!hasErrors(validateComposition(song)), t.id.c_str());
            QCOMPARE(song.totalBars(), totalBars(t));
            auto bytes = midi::writeSmf(midi::compositionToSmf(song));
            QVERIFY2(bytes == midi::writeSmf(midi::compositionToSmf(b.value())), (t.id + ": not deterministic").c_str());
            std::size_t notes = 0;
            for (const auto& tr : song.tracks)
                for (const auto& note : tr.notes) {
                    ++notes;
                    auto pos = song.timeMap.tickToBar(note.start);
                    const TemplateSection* sec = nullptr;
                    int start = 0;
                    for (const auto& s : t.sections) {
                        if (pos.bar < start + s.bars) { sec = &s; break; }
                        start += s.bars;
                    }
                    QVERIFY2(sec != nullptr, t.id.c_str());
                    QVERIFY2(templateSectionHasRole(*sec, tr.role), (t.id + "/" + sec->label + ": " + tr.name + " sounds outside its roles").c_str());
                }
            QVERIFY2(notes > 0, t.id.c_str());
        }
        qInfo("composed %d templates twice each; slowest single compose: %s %.0f ms", n, slowestId.c_str(), slowest);
        QVERIFY2(slowest < 20000, slowestId.c_str());
    }

    void roleMaskChangesOutput() {
        // Same template text with all roles versus a pad-only middle section: the middle section must lose the lead.
        auto all = parseTemplateSections("a:8:0.6:PSKLB,b:8:0.6:PSKLB,c:8:0.6:PSKLB");
        auto masked = parseTemplateSections("a:8:0.6:PSKLB,b:8:0.6:P,c:8:0.6:PSKLB");
        QVERIFY(all.ok() && masked.ok());
        QVERIFY(templateSectionHasRole(all.value()[1], TrackRole::Lead));
        QVERIFY(!templateSectionHasRole(masked.value()[1], TrackRole::Lead));
        QVERIFY(templateSectionHasRole(masked.value()[1], TrackRole::Pad));
        TemplateSection historical{"x", "x", 4, 0.5, {}};
        QVERIFY(templateSectionHasRole(historical, TrackRole::Drums));  // empty role list = all roles
    }

    void typedErrors() {
        const char* bad[] = {"", "a:0:0.5:P", "a:2049:0.5:P", "a:8:1.5:P", "a:8:-0.1:P", "a:8:0.5:Z", "a:8:0.5:", "a:8:0.5",
                             "a:8:0.5:P,a:8:0.5:P", "A:8:0.5:P", "a:x:0.5:P", "a:8:abc:P", "a:8:0.5:P,", "a:8:0.5:P:extra"};
        for (const char* s : bad) {
            auto r = parseTemplateSections(s);
            QVERIFY2(!r.ok(), s);
            QCOMPARE(r.error().code, std::string("gen.bad_template"));
        }
        // Template-level rules (FR-008): start from a valid catalog entry and break one rule at a time.
        auto base = findArrangementTemplate("song_radio_single").value();
        QVERIFY(validateArrangementTemplate(base).ok());
        std::vector<std::pair<const char*, ArrangementTemplate>> broken;
        auto mutate = [&](const char* why, auto f) { ArrangementTemplate t = base; f(t); broken.push_back({why, t}); };
        mutate("metre 1/4", [](ArrangementTemplate& t) { t.meterNumerator = 1; });
        mutate("metre 4/2", [](ArrangementTemplate& t) { t.meterDenominator = 2; });
        mutate("tempo 39", [](ArrangementTemplate& t) { t.tempo = 39; });
        mutate("tempo 201", [](ArrangementTemplate& t) { t.tempo = 201; });
        mutate("window above 20", [](ArrangementTemplate& t) { t.maxMinutes = 21; });
        mutate("window below 1", [](ArrangementTemplate& t) { t.minMinutes = 0.5; });
        mutate("duration outside window", [](ArrangementTemplate& t) { t.minMinutes = 10; t.maxMinutes = 12; });
        mutate("no alias", [](ArrangementTemplate& t) { t.aliases.clear(); });
        mutate("bad id", [](ArrangementTemplate& t) { t.id = "Bad-Id"; });
        mutate("section without roles", [](ArrangementTemplate& t) { t.sections[0].roles.clear(); });
        mutate("65 sections", [](ArrangementTemplate& t) {
            t.sections.clear();
            for (int i = 0; i < 65; ++i) t.sections.push_back({"s" + std::to_string(i), "s", 1, 0.5, {TrackRole::Pad}});
        });
        mutate("over 2048 bars", [](ArrangementTemplate& t) { t.sections[0].bars = 2000; t.sections[1].bars = 100; });
        mutate("missing description", [](ArrangementTemplate& t) { t.description.clear(); });
        for (const auto& [why, t] : broken) {
            auto st = validateArrangementTemplate(t);
            QVERIFY2(!st.ok(), why);
            QCOMPARE(st.error().code, std::string("gen.bad_template"));
        }
        auto r = findArrangementTemplate("no_such_form");
        QVERIFY(!r.ok());
        QCOMPARE(r.error().code, std::string("gen.unknown_form"));
        ComposeRequest req;
        req.preset = "ambient";
        req.form = "no_such_form";
        auto c = composeSong(req);
        QVERIFY(!c.ok());
        QCOMPARE(c.error().code, std::string("gen.unknown_form"));
    }

    void historyUnchanged() {
        auto names = formTemplates();
        QCOMPARE(names.size(), kHistorical.size());
        const auto& all = arrangementTemplates();
        for (std::size_t i = 0; i < kHistorical.size(); ++i) {
            QCOMPARE(names[i], kHistorical[i].first);
            auto frozen = parseForm(kHistorical[i].second).value();
            auto now = formTemplate(kHistorical[i].first).value();
            QCOMPARE(now.size(), frozen.size());
            for (std::size_t k = 0; k < now.size(); ++k) {
                QCOMPARE(now[k].label, frozen[k].label);
                QCOMPARE(now[k].bars, frozen[k].bars);
                QCOMPARE(now[k].energy, frozen[k].energy);
                QCOMPARE(all[i].sections[k].label, frozen[k].label);
                QCOMPARE(all[i].sections[k].energy, frozen[k].energy);
                QVERIFY(all[i].sections[k].roles.empty());
            }
        }
    }

    void documentedInGuide() {
        std::ifstream in(std::string(MG_FIXTURE_DIR) + "/../../docs/guides/engines.md");
        QVERIFY2(in.good(), "docs/guides/engines.md missing");
        std::stringstream ss;
        ss << in.rdbuf();
        std::string doc = ss.str();
        const auto from = doc.find("\n### Arrangement templates (MG-251)");  // the part about them (engines reference), up to the next part
        QVERIFY(from != std::string::npos);
        doc = doc.substr(from + 1, std::min(doc.find("\n### ", from + 1), doc.find("\n## ", from + 1)) - from - 1);
        for (const auto& t : arrangementTemplates()) {
            QVERIFY2(doc.find("`" + t.id + "`") != std::string::npos, t.id.c_str());
            for (const auto& a : t.aliases) QVERIFY2(doc.find("`" + a + "`") != std::string::npos, a.c_str());
        }
    }
};

MG_QTEST_GUILESS_MAIN(test_arrangement_templates, TestArrangementTemplates)
#include "test_arrangement_templates.moc"
