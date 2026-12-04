// MG-285 human evaluation study (written before the implementation). No study is run and no participant exists:
// every rating in this test is a synthetic test value (provenance "synthetic-test"), and every report on such data
// must say it is not human evidence. The tests never read the sealed holdout prompt file; prompts are original test
// prompts written here.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <filesystem>
#include <set>

#include "midigenesis/analysis/human_study.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::study;

namespace {
std::string docsPath(const std::string& rel) { return pathToUtf8(std::filesystem::path(MG_FIXTURE_DIR) / ".." / ".." / "docs" / "lab" / "engineering" / rel); }

Composition piece(int velocity, int basePitch) {
    Composition c;
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead; t.channel = 0; t.program = 0;
    for (int i = 0; i < 16; ++i) { Note n; n.id = c.allocateId(); n.start = i * 240; n.duration = 220; n.pitch = basePitch + (i % 5); n.velocity = velocity; t.notes.push_back(n); }
    c.tracks.push_back(t);
    return c;
}

blind::StudyPackage package(int raters = 3) {
    blind::StudyDesign d;
    d.studyId = "unit-human-study";
    d.prompts = {{"T01", "A calm test melody in C"}, {"T02", "A bright test figure in G"}, {"T03", "A low test line in F"}};
    d.arms = {"A0", "A1"};
    d.seeds = {7};
    d.raters = raters;
    d.trimSeconds = 2.0;
    d.fadeOutSeconds = 0.2;
    d.targetRmsDbfs = -30.0;
    std::vector<blind::PreparedStimulus> v;
    int k = 0;
    for (const auto& a : d.arms)
        for (const auto& p : d.prompts) {
            auto r = blind::prepareStimulus({a, p.id, 7, piece(a == "A0" ? 50 : 100, 60 + 2 * k++)}, d);
            if (r.ok()) v.push_back(r.value());
        }
    return blind::buildStudy(d, v).value();
}

// Fills a blank extended form with synthetic test values (not human data).
std::string fill(const std::string& csv, const std::string& consent = "yes", const std::string& provenance = "synthetic-test",
                 int value = 4, bool usability = true) {
    std::string out;
    std::size_t pos = 0;
    bool inUsability = false;
    int row = 0;
    while (pos < csv.size()) {
        std::size_t e = csv.find('\n', pos);
        std::string line = csv.substr(pos, e - pos);
        pos = e + 1;
        if (line == "# provenance: owner-run") line = "# provenance: " + provenance;
        else if (line == "# consent:") line = consent.empty() ? line : "# consent: " + consent;
        else if (line.rfind("usability,", 0) == 0) inUsability = true;
        else if (!line.empty() && line[0] != '#' && line.rfind("rater,", 0) != 0) {
            if (inUsability) {
                line = line.substr(0, line.find(','));
                for (int i = 0; i < 5; ++i) line += usability ? "," + std::to_string(1 + (i + row) % 7) : std::string(",na");
            } else {
                line.erase(line.size() - 7);   // seven empty cells
                for (int i = 0; i < 7; ++i) line += "," + std::to_string(1 + (value + i + row) % 7);
                ++row;
            }
        }
        out += line + "\n";
    }
    return out;
}

std::string code(const Result<StudyResponses>& r) { return r.ok() ? std::string("ok") : r.error().code; }
}  // namespace

class TestHumanStudy : public QObject {
    Q_OBJECT
private slots:
    void scales() {
        QCOMPARE(studyScales().size(), std::size_t(12));
        QCOMPARE(stimulusScales().size(), std::size_t(7));
        QCOMPARE(usabilityScales().size(), std::size_t(5));
        // R1/R2 wording equals the frozen preregistration
        for (const auto& s : blind::preregisteredScales()) {
            const auto* x = findScale(s.id);
            QVERIFY(x);
            QCOMPARE(x->question, s.question);
        }
        QCOMPARE(findScale("R1")->role, ScaleRole::Primary);
        QCOMPARE(findScale("R1")->outcome, std::string("O6"));
        QCOMPARE(findScale("R2")->role, ScaleRole::Secondary);
        std::set<std::string> dims;
        for (const auto& s : studyScales()) dims.insert(s.dimension);
        for (const char* d : {"melody", "coherence", "groove", "emotion", "arrangement", "overall", "usability"}) QVERIFY(dims.count(d));
    }
    void preregistrationV2MatchesScales() {
        auto text = readText(docsPath("protocol/preregistration-v2.json"));
        QVERIFY(text.ok());
        Json pre = Json::parse(text.value()).value();
        QCOMPARE(pre["version"].asInt(), std::int64_t(2));
        QCOMPARE(pre["predecessor"].asInt(), std::int64_t(1));
        std::set<std::string> ids;
        for (const auto& s : pre["human_scales"].asArray()) ids.insert(s["id"].asString());
        for (const auto& s : stimulusScales()) QVERIFY2(ids.count(s.id), s.id.c_str());
        QVERIFY(pre["analysis"]["rater_combination"].asString().find("mean") != std::string::npos);
        // the human-evidence record stays pending
        auto he = Json::parse(readText(docsPath("protocol/human-evidence.json")).value()).value();
        QCOMPARE(he["status"].asString(), std::string("pending"));
        QVERIFY(he["studies"].asArray().empty());
        auto st = Json::parse(readText(docsPath("protocol/human-study/status.json")).value()).value();
        QCOMPARE(st["status"].asString(), std::string("owner-blocked"));
        QCOMPARE(st["participants"].asInt(), std::int64_t(0));
        QCOMPARE(st["ratings"].asInt(), std::int64_t(0));
    }
    void formsRoundTrip() {
        auto p = package();
        for (const auto& sch : p.schedules) {
            auto blank = extendedFormCsv(p, sch.rater);
            QVERIFY(blank.find("# consent:\n") != std::string::npos);
            QVERIFY(blank.find("rater,position,code,file,prompt,R1,R2,X1,X2,X3,X4,X5") != std::string::npos);
            QVERIFY(blank.find("usability,U1,U2,U3,U4,U5") != std::string::npos);
            QVERIFY(blank.find("A0") == std::string::npos && blank.find("A1") == std::string::npos);
            auto r = parseExtendedForm(p, sch.rater, fill(blank));
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QVERIFY(r.value().consent);
            QCOMPARE(r.value().ratings.size(), sch.trials.size());
            QCOMPARE(r.value().usability.size(), std::size_t(5));
            QCOMPARE(r.value().provenance, std::string("synthetic-test"));
            auto na = parseExtendedForm(p, sch.rater, fill(blank, "yes", "synthetic-test", 4, false));
            QVERIFY(na.ok());
            QVERIFY(na.value().usability.empty());
        }
    }
    void formRefusals() {
        auto p = package();
        const std::string rater = p.schedules.front().rater;
        auto blank = extendedFormCsv(p, rater);
        QCOMPARE(code(parseExtendedForm(p, rater, blank)), std::string("study.no_consent"));
        QCOMPARE(code(parseExtendedForm(p, rater, fill(blank, ""))), std::string("study.no_consent"));
        QCOMPARE(code(parseExtendedForm(p, rater, fill(blank, "no"))), std::string("study.no_consent"));
        QCOMPARE(code(parseExtendedForm(p, rater, fill(blank, "yes", "made-up"))), std::string("study.bad_form"));
        QCOMPARE(code(parseExtendedForm(p, "R999", fill(blank))), std::string("study.bad_form"));
        QCOMPARE(code(parseExtendedForm(p, p.schedules.back().rater, fill(blank))), std::string("study.bad_form"));
        std::string filled = fill(blank);
        // out of range value
        auto bad = filled;
        bad.replace(bad.find(",4,", bad.find("stimuli/")), 3, ",9,");
        QCOMPARE(code(parseExtendedForm(p, rater, bad)), std::string("study.bad_form"));
        // empty cell
        auto empty = filled;
        empty.replace(empty.find(",4,", empty.find("stimuli/")), 3, ",,");
        QCOMPARE(code(parseExtendedForm(p, rater, empty)), std::string("study.bad_form"));
        // a missing stimulus row
        auto partial = filled;
        auto s = partial.find("\n" + rater + ",2,");
        partial.erase(s, partial.find('\n', s + 1) - s);
        QCOMPARE(code(parseExtendedForm(p, rater, partial)), std::string("study.bad_form"));
        // missing usability row
        auto nou = filled.substr(0, filled.find("usability,"));
        QCOMPARE(code(parseExtendedForm(p, rater, nou)), std::string("study.bad_form"));
    }
    void lockingAndProvenance() {
        auto p = package();
        std::vector<StudyResponses> rs;
        for (const auto& sch : p.schedules) rs.push_back(parseExtendedForm(p, sch.rater, fill(extendedFormCsv(p, sch.rater))).value());
        auto all = ratingData(p, rs);
        QVERIFY(all.ok());
        QCOMPARE(all.value().provenance, std::string("synthetic-test"));
        QVERIFY(!isHumanEvidence(all.value()));
        QCOMPARE(all.value().records.size(), p.stimuli.size() * p.schedules.size());
        auto missing = rs;
        missing.pop_back();
        QCOMPARE(ratingData(p, missing).error().code, std::string("study.not_locked"));
        auto dup = rs;
        dup.push_back(rs.front());
        QCOMPARE(ratingData(p, dup).error().code, std::string("study.duplicate_rater"));
        auto noConsent = rs;
        noConsent.front().consent = false;
        QCOMPARE(ratingData(p, noConsent).error().code, std::string("study.no_consent"));
        auto mixed = rs;
        mixed.front().provenance = "owner-run";
        auto m = ratingData(p, mixed);
        QCOMPARE(m.value().provenance, std::string("mixed"));
        QVERIFY(!isHumanEvidence(m.value()));
        // JSON round trip
        auto j = ratingDataToJson(all.value());
        QCOMPARE(j["schema"].asString(), std::string(kRatingsSchema));
        auto back = ratingDataFromJson(j);
        QVERIFY(back.ok());
        QCOMPARE(ratingDataToJson(back.value()).dump(), j.dump());
        Json broken = j;
        broken["provenance"] = "survey";
        QCOMPARE(ratingDataFromJson(broken).error().code, std::string("study.bad_data"));
    }
    void analysisOnSyntheticShift() {
        SyntheticSpec s;
        s.arms = {"A0", "A1"};
        s.armShift["A1"] = 1.0;
        s.usability = true;
        s.seed = 11;
        auto data = synthesize(s);
        QCOMPARE(data.provenance, std::string("synthetic-test"));
        AnalysisPlan plan;
        plan.comparisons = {{"A1 vs A0", "A1", "A0"}};
        plan.preregisteredFamily = false;
        auto rep = analyze(data, plan);
        QVERIFY(rep.ok());
        const auto& r = rep.value();
        QVERIFY(!r.humanEvidence);
        QCOMPARE(r.label, std::string(kSyntheticLabel));
        QCOMPARE(r.results.size(), std::size_t(7));
        const auto& r1 = r.results.front();
        QCOMPARE(r1.scale, std::string("R1"));
        QVERIFY(r1.run);
        QCOMPARE(r1.pairs, 30);
        QVERIFY(r1.test.pTwoSided < 0.001);
        QVERIFY(r1.r > 0.5);
        QVERIFY(r1.ci.low <= r1.r && r1.r <= r1.ci.high);
        QCOMPARE(r1.ci.resamples, 10000);
        QVERIFY(r1.inFamily && r1.holmRejected);
        QCOMPARE(r.usability.size(), std::size_t(5));
        Json j = reportToJson(r);
        QCOMPARE(j["schema"].asString(), std::string(kReportSchema));
        QCOMPARE(j["label"].asString(), std::string(kSyntheticLabel));
        QCOMPARE(j["human_evidence"].asBool(), false);
        QVERIFY(!j["limitations"].asArray().empty());
        // deterministic
        QCOMPARE(reportToJson(analyze(data, plan).value()).dump(), j.dump());
    }
    void preregisteredFamilyHasTwelveCells() {
        SyntheticSpec s;
        s.arms = {"A0", "A1", "A2", "A3"};
        s.armShift["A1"] = 1.0;
        s.armShift["A2"] = 0.5;
        auto data = synthesize(s);
        AnalysisPlan plan;
        plan.resamples = 500;
        plan.metricCells = {{"O1:A1 vs A0", 0.001}};
        auto rep = analyze(data, plan).value();
        QCOMPARE(rep.family.size(), std::size_t(12));
        int notRun = 0;
        for (const auto& c : rep.family) notRun += c.run ? 0 : 1;
        QCOMPARE(notRun, 8);   // 7 metric cells not supplied + O6:A4 vs A1 (no A4 data)
        bool a4 = false;
        for (const auto& c : rep.results)
            if (c.comparison == "A4 vs A1") { a4 = true; QVERIFY(!c.run); QVERIFY(!c.note.empty()); }
        QVERIFY(a4);
        // a stimulus without ratings: its pair is excluded and counted, the rest is analysed
        auto holed = data;
        std::erase_if(holed.records, [](const RatingRecord& r) { return r.arm == "A0" && r.promptId == "S001" && r.seed == 1; });
        AnalysisPlan one = plan;
        one.comparisons = {{"A1 vs A0", "A1", "A0"}};
        one.scales = {"R1"};
        auto h = analyze(holed, one).value();
        QCOMPARE(h.results.front().pairs, 29);
        QCOMPARE(h.results.front().excluded, 1);
        AnalysisPlan bad = plan;
        bad.resamples = 0;
        QCOMPARE(analyze(data, bad).error().code, std::string("study.bad_plan"));
        QCOMPARE(analyze(RatingData{"synthetic-test", {}, {}}, plan).error().code, std::string("study.bad_data"));
    }
    void detectionRateAndNullRate() {
        // SC-002: shift of 1 scale point detected in >= 95% of 200 replications; null rate in 0.02..0.08 of 400.
        AnalysisPlan plan;
        plan.comparisons = {{"A1 vs A0", "A1", "A0"}};
        plan.scales = {"R1"};
        plan.preregisteredFamily = false;
        plan.resamples = 1;
        int hits = 0;
        for (int i = 0; i < 200; ++i) {
            SyntheticSpec s;
            s.armShift["A1"] = 1.0;
            s.seed = 1000 + static_cast<std::uint64_t>(i);
            hits += analyze(synthesize(s), plan).value().results.front().test.pTwoSided <= 0.05 ? 1 : 0;
        }
        QVERIFY2(hits >= 190, std::to_string(hits).c_str());
        int falsePos = 0;
        for (int i = 0; i < 400; ++i) {
            SyntheticSpec s;
            s.seed = 5000 + static_cast<std::uint64_t>(i);
            falsePos += analyze(synthesize(s), plan).value().results.front().test.pTwoSided <= 0.05 ? 1 : 0;
        }
        QVERIFY2(falsePos >= 8 && falsePos <= 32, std::to_string(falsePos).c_str());
    }
    void power() {
        PowerAssumptions a;
        a.replications = 300;
        auto p1 = simulatePower(a);
        auto p2 = simulatePower(a);
        QCOMPARE(p1.power, p2.power);
        QVERIFY(p1.mcse > 0 && p1.mcse < 0.05);
        QVERIFY(p1.label.find("not data") != std::string::npos);
        a.shift = 0.0;
        QVERIFY(simulatePower(a).power < 0.05);
        a.shift = 1.5;
        QVERIFY(simulatePower(a).power > 0.9);
    }
};

MG_QTEST_GUILESS_MAIN(test_human_study, TestHumanStudy)
#include "test_human_study.moc"
