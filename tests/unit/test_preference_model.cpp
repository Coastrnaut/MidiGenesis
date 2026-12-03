// MG-283 preference modeling (written before the implementation). Synthetic, clearly labelled fixtures only: a
// two-item closed-form oracle, known-strength recovery, regularization shrinkage, sufficiency reporting with no or
// little data, genre filtering and ratings, local store reset/export/import (upload never) and the bridge from
// MG-093 local A/B sessions. No human preference data exist; the tests check that none is claimed.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <filesystem>

#include "midigenesis/analysis/preference.h"
#include "midigenesis/core/fs.h"

using namespace mg;
using namespace mg::pref;

namespace {
std::map<std::string, double> trueStrengths() {
    return {{"i0", -1.5}, {"i1", -1.0}, {"i2", -0.5}, {"i3", 0.0}, {"i4", 0.4}, {"i5", 0.9}, {"i6", 1.3}, {"i7", 1.8}};
}
double kendallTau(const std::vector<double>& x, const std::vector<double>& y) {
    int c = 0, d = 0;
    for (std::size_t i = 0; i < x.size(); ++i)
        for (std::size_t j = i + 1; j < x.size(); ++j) {
            const double s = (x[i] - x[j]) * (y[i] - y[j]);
            if (s > 0) ++c; else if (s < 0) ++d;
        }
    return double(c - d) / double(c + d);
}
double strengthOf(const PreferenceFit& f, const std::string& id) { for (auto& s : f.ranking) if (s.id == id) return s.strength; return NAN; }
}  // namespace

class TestPreferenceModel : public QObject {
    Q_OBJECT
private slots:
    void twoItemClosedFormOracle() {
        // a beats b 3 times, b beats a once; with a negligible ridge the MLE difference is ln 3.
        std::vector<Comparison> cs;
        for (int i = 0; i < 3; ++i) cs.push_back({"a", "b", 1, "", Provenance::Synthetic});
        cs.push_back({"a", "b", -1, "", Provenance::Synthetic});
        FitOptions o; o.l2 = 1e-6;
        auto f = fitBradleyTerry(cs, o);
        QVERIFY(f.ok());
        QVERIFY(f->converged);
        QVERIFY(std::abs(strengthOf(f.value(), "a") - strengthOf(f.value(), "b") - std::log(3.0)) < 1e-3);
        QVERIFY(std::abs(preferenceProbability(f.value(), "a", "b") - 0.75) < 1e-3);
        QCOMPARE(preferenceProbability(f.value(), "a", "unknown"), 0.5);
        // ties count half each way: one tie alone gives equal strengths
        auto t = fitBradleyTerry({{"a", "b", 0, "", Provenance::Synthetic}}).value();
        QVERIFY(std::abs(strengthOf(t, "a") - strengthOf(t, "b")) < 1e-9);
    }
    void regularizationShrinksAndKeepsSeparationFinite() {
        std::vector<Comparison> cs;
        for (int i = 0; i < 5; ++i) cs.push_back({"a", "b", 1, "", Provenance::Synthetic});  // perfect separation
        FitOptions weak; weak.l2 = 0.01;
        FitOptions strong; strong.l2 = 1.0;
        auto fw = fitBradleyTerry(cs, weak).value(), fs = fitBradleyTerry(cs, strong).value();
        const double dw = strengthOf(fw, "a") - strengthOf(fw, "b"), ds = strengthOf(fs, "a") - strengthOf(fs, "b");
        QVERIFY(std::isfinite(dw) && dw > 0);
        QVERIFY(ds > 0 && ds < dw);
        QVERIFY(fw.converged && fs.converged);
        QVERIFY(std::abs(strengthOf(fs, "a") + strengthOf(fs, "b")) < 1e-9);  // centered
    }
    void recoversKnownSyntheticRanking() {
        const auto truth = trueStrengths();
        auto cs = syntheticComparisons(truth, 3000, 283);
        QCOMPARE(cs.size(), std::size_t(3000));
        for (auto& c : cs) QCOMPARE(c.provenance, Provenance::Synthetic);
        auto f = fitBradleyTerry(cs).value();
        QCOMPARE(f.sufficiency, std::string("sufficient"));
        QVERIFY(f.connected);
        QCOMPARE(f.userComparisons, 0);
        QVERIFY(f.dataLabel.find("not a human preference") != std::string::npos);
        std::vector<double> x, y;
        for (auto& [id, s] : truth) { x.push_back(s); y.push_back(strengthOf(f, id)); }
        const double tau = kendallTau(x, y);
        qInfo("Kendall tau (true vs fitted) = %.3f", tau);
        QVERIFY(tau >= 0.9);
        QCOMPARE(f.ranking.front().id, std::string("i7"));
        QCOMPARE(f.ranking.back().id, std::string("i0"));
        for (auto& s : f.ranking) QVERIFY(s.standardError > 0 && s.low < s.strength && s.strength < s.high);
        QCOMPARE(fitToJson(f).dump(), fitToJson(fitBradleyTerry(syntheticComparisons(truth, 3000, 283)).value()).dump());
    }
    void reportsInsufficiency() {
        auto none = fitBradleyTerry({}).value();
        QCOMPARE(none.sufficiency, std::string("none"));
        QCOMPARE(none.dataLabel, std::string("no data"));
        QVERIFY(none.ranking.empty());
        auto few = fitBradleyTerry({{"a", "b", 1, "", Provenance::User}, {"b", "c", 1, "", Provenance::User}}).value();
        QCOMPARE(few.sufficiency, std::string("insufficient"));
        QVERIFY(!few.reasons.empty());
        QCOMPARE(few.dataLabel, std::string("local user comparisons"));
        auto split = syntheticComparisons({{"a", 0}, {"b", 1}}, 30, 1);
        auto other = syntheticComparisons({{"c", 0}, {"d", 1}}, 30, 2);
        split.insert(split.end(), other.begin(), other.end());
        auto disc = fitBradleyTerry(split).value();
        QVERIFY(!disc.connected);
        QCOMPARE(disc.sufficiency, std::string("insufficient"));
        bool named = false;
        for (auto& r : disc.reasons) if (r.find("not connected") != std::string::npos) named = true;
        QVERIFY(named);
        auto mixed = fitBradleyTerry({{"a", "b", 1, "", Provenance::User}, {"a", "b", 1, "", Provenance::Synthetic}}).value();
        QVERIFY(mixed.dataLabel.find("mixed") != std::string::npos);
    }
    void errorsAndGenreFilter() {
        auto code = [](const auto& r) { return r.ok() ? std::string("ok") : r.error().code; };
        FitOptions bad; bad.l2 = 0;
        QCOMPARE(code(fitBradleyTerry({}, bad)), std::string("pref.bad_options"));
        QCOMPARE(code(fitBradleyTerry({{"a", "a", 1, "", Provenance::User}})), std::string("pref.bad_comparison"));
        QCOMPARE(code(fitBradleyTerry({{"a", "b", 2, "", Provenance::User}})), std::string("pref.bad_comparison"));
        auto techno = syntheticComparisons({{"x", 1.0}, {"y", -1.0}}, 40, 3, "techno");
        auto ambient = syntheticComparisons({{"x", -1.0}, {"y", 1.0}}, 40, 4, "ambient");
        techno.insert(techno.end(), ambient.begin(), ambient.end());
        FitOptions t; t.genre = "techno";
        FitOptions a; a.genre = "ambient";
        auto ft = fitBradleyTerry(techno, t).value(), fa = fitBradleyTerry(techno, a).value();
        QCOMPARE(ft.comparisons, 40);
        QCOMPARE(ft.ranking.front().id, std::string("x"));
        QCOMPARE(fa.ranking.front().id, std::string("y"));
    }
    void storeResetExportNoUpload() {
        PreferenceStore s;
        QVERIFY(s.addComparison({"a", "b", 1, "techno", Provenance::User}).ok());
        QVERIFY(s.addComparison({"b", "c", -1, "ambient", Provenance::User}).ok());
        QCOMPARE(s.addComparison({"a", "a", 1, "", Provenance::User}).error().code, std::string("pref.bad_comparison"));
        QVERIFY(s.setGenrePreference("techno", 2).ok());
        QVERIFY(s.setGenrePreference("ambient", -1).ok());
        QCOMPARE(s.setGenrePreference("jazz", 3).error().code, std::string("pref.bad_genre"));
        QCOMPARE(s.genrePreferences().front().genre, std::string("techno"));
        Json e = s.exportJson();
        QCOMPARE(e["upload"].asString(), std::string("never"));
        for (const auto& [k, v] : e.asObject()) {
            (void)v;
            QVERIFY(k == "schema" || k == "version" || k == "upload" || k == "note" || k == "comparisons" || k == "genres");
        }
        auto back = PreferenceStore::importJson(e);
        QVERIFY(back.ok());
        QCOMPARE(back->exportJson().dump(), e.dump());
        Json broken = e; broken["comparisons"].mutArray()[0]["provenance"] = "human-panel";
        QCOMPARE(PreferenceStore::importJson(broken).error().code, std::string("pref.bad_store"));
        const auto dir = std::filesystem::path(MG_ARTIFACT_DIR) / "preference_model";
        std::error_code ec; std::filesystem::create_directories(dir, ec);
        const std::string path = pathToUtf8(dir / "prefs.json");
        QVERIFY(s.saveLocal(path).ok());
        auto loaded = PreferenceStore::loadLocal(path);
        QVERIFY(loaded.ok());
        QCOMPARE(loaded->comparisons().size(), std::size_t(2));
        QCOMPARE(s.resetGenre("techno"), 1);
        QCOMPARE(s.genreRating("techno"), 0);
        QCOMPARE(s.comparisons().size(), std::size_t(1));
        s.reset();
        QVERIFY(s.comparisons().empty() && s.genrePreferences().empty());
    }
    void listeningSessionBridge() {
        std::vector<listening::Stimulus> st = {{"cand-a", "engine-1", "a.wav"}, {"cand-b", "engine-2", "b.wav"}};
        auto session = listening::ListeningSession::create(st, 2, 7).value();
        for (const auto& t : session.trials()) QVERIFY(session.record({t.index, t.leftToken, {}, ""}).ok());
        PreferenceStore s;
        QCOMPARE(s.importListeningSession(session, "techno"), 2);
        for (auto& c : s.comparisons()) { QCOMPARE(c.provenance, Provenance::User); QCOMPARE(c.genre, std::string("techno")); QCOMPARE(c.outcome, 1); }
    }
    void candidateRankingWithGenrePreference() {
        auto f = fitBradleyTerry(syntheticComparisons({{"p", 0.6}, {"q", 0.0}}, 400, 9)).value();
        PreferenceStore s;
        QVERIFY(s.setGenrePreference("ambient", 2).ok());
        auto r = rankCandidates(f, {{"p", "techno"}, {"q", "ambient"}, {"new", "techno"}}, s, 0.5);
        QCOMPARE(r.order.front().id, std::string("q"));  // genre bonus 1.0 outweighs the small fitted gap
        QCOMPARE(r.order.back().id, std::string("new"));
        QCOMPARE(r.dataLabel, f.dataLabel);
        auto none = rankCandidates(fitBradleyTerry({}).value(), {{"p", ""}}, s);
        QVERIFY(none.provisional);
        QCOMPARE(none.sufficiency, std::string("none"));
    }
};

MG_QTEST_GUILESS_MAIN(test_preference_model, TestPreferenceModel)
#include "test_preference_model.moc"
