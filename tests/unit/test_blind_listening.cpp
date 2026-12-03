// MG-284 blind listening protocol tooling (written before the implementation). No study is run and no
// participant exists: rater slots are placeholders, and the only ratings in this test are synthetic test values
// labelled "synthetic-test", which the export marks as not human evidence. Oracles: the preregistered scales are
// read from docs/lab/engineering/protocol/preregistration-v1.json; loudness is checked against the RMS definition; schedules are
// checked for completeness and for no consecutive shared prompts.
#include "mg_test_main.h"
#include <QtTest>

#include <cmath>
#include <filesystem>
#include <set>

#include "midigenesis/analysis/blind_listening.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

using namespace mg;
using namespace mg::blind;

namespace {
std::string docsPath(const std::string& rel) { return pathToUtf8(std::filesystem::path(MG_FIXTURE_DIR) / ".." / ".." / "docs" / "lab" / "engineering" / rel); }

Composition piece(int velocity, int basePitch) {
    Composition c;
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead; t.channel = 0; t.program = 0;
    for (int i = 0; i < 16; ++i) { Note n; n.id = c.allocateId(); n.start = i * 240; n.duration = 220; n.pitch = basePitch + (i % 5); n.velocity = velocity; t.notes.push_back(n); }
    c.tracks.push_back(t);
    return c;
}

StudyDesign design(int raters = 4) {
    StudyDesign d;
    d.studyId = "unit-blind";
    d.prompts = {{"T01", "A calm test melody in C"}, {"T02", "A bright test figure in G"}, {"T03", "A low test line in F"}};
    d.arms = {"A0", "A1"};
    d.seeds = {7};
    d.raters = raters;
    d.trimSeconds = 2.0;
    d.fadeOutSeconds = 0.2;
    d.targetRmsDbfs = -30.0;
    return d;
}

std::vector<PreparedStimulus> stimuliFor(const StudyDesign& d) {
    std::vector<PreparedStimulus> v;
    int k = 0;
    for (const auto& a : d.arms)
        for (const auto& p : d.prompts)
            for (auto s : d.seeds) {
                auto r = prepareStimulus({a, p.id, s, piece(a == "A0" ? 40 : 110, 60 + 2 * k++)}, d);
                if (r.ok()) v.push_back(r.value());
            }
    return v;
}

// Synthetic test ratings (not human data): deterministic values derived from the position.
std::string fillSynthetic(std::string csv) {
    std::string out;
    std::size_t pos = 0;
    int row = 0;
    while (pos < csv.size()) {
        std::size_t e = csv.find('\n', pos);
        std::string line = csv.substr(pos, e - pos);
        pos = e + 1;
        if (line == "# provenance: owner-run") line = "# provenance: synthetic-test";
        else if (!line.empty() && line[0] != '#' && line.rfind("rater,", 0) != 0) {
            line.erase(line.size() - 2);
            line += "," + std::to_string(1 + row % 7) + "," + std::to_string(7 - row % 7);
            ++row;
        }
        out += line + "\n";
    }
    return out;
}
}  // namespace

class TestBlindListening : public QObject {
    Q_OBJECT
private slots:
    void scalesMatchPreregistration() {
        auto text = readText(docsPath("protocol/preregistration-v1.json"));
        QVERIFY(text.ok());
        Json pre = Json::parse(text.value()).value();
        const auto& scales = pre["human_scales"].asArray();
        QCOMPARE(scales.size(), preregisteredScales().size());
        for (std::size_t i = 0; i < scales.size(); ++i) {
            QCOMPARE(scales[i]["id"].asString(), preregisteredScales()[i].id);
            QCOMPARE(scales[i]["question"].asString(), preregisteredScales()[i].question);
            QCOMPARE(static_cast<int>(scales[i]["levels"].asInt()), preregisteredScales()[i].levels);
        }
    }
    void stimuliTrimmedAndLoudnessMatched() {
        const auto d = design();
        auto quiet = prepareStimulus({"A0", "T01", 7, piece(30, 60)}, d);
        auto loud = prepareStimulus({"A1", "T01", 7, piece(120, 60)}, d);
        QVERIFY2(quiet.ok() && loud.ok(), "prepare failed");
        for (const auto* s : {&quiet.value(), &loud.value()}) {
            QCOMPARE(s->audio.frames(), static_cast<std::size_t>(std::llround(2.0 * s->audio.sampleRate)));
            QCOMPARE(s->instrumentSet, std::string(audio::kInstrumentSetId));
            QVERIFY(s->peakAfterDbfs <= d.peakCeilingDbfs + 1e-6);
            if (!s->peakLimited) QVERIFY(std::abs(s->rmsAfterDbfs - d.targetRmsDbfs) < 0.05);
            QVERIFY(std::abs(rmsDbfs(s->audio) - s->rmsAfterDbfs) < 1e-9);
            // the last frame is faded to silence
            QVERIFY(std::abs(s->audio.samples[s->audio.samples.size() - 1]) < 1e-6);
        }
        QVERIFY(quiet->gainDb > loud->gainDb);
        QCOMPARE(prepareStimulus({"A0", "T01", 7, Composition{}}, d).error().code, std::string("blind.silent_stimulus"));
        // independent RMS oracle on a constant buffer: amplitude 0.1 -> -20 dBFS
        audio::Buffer b; b.samples.assign(200, 0.1f);
        QVERIFY(std::abs(rmsDbfs(b) + 20.0) < 1e-4);
    }
    void studyBlindedAndCounterbalanced() {
        const auto d = design();
        auto pkg = buildStudy(d, stimuliFor(d));
        QVERIFY2(pkg.ok(), pkg.ok() ? "" : pkg.error().message.c_str());
        QCOMPARE(pkg->stimuli.size(), std::size_t(6));
        std::set<std::string> codes;
        for (auto& s : pkg->stimuli) {
            QCOMPARE(s.code.size(), std::size_t(6));
            for (char ch : s.code) QVERIFY(std::string("CDFGHJKLMNPQRTVWXY3479").find(ch) != std::string::npos);
            codes.insert(s.code);
        }
        QCOMPARE(codes.size(), std::size_t(6));
        QCOMPARE(pkg->schedules.size(), std::size_t(4));
        std::set<std::vector<std::string>> orders;
        for (auto& r : pkg->schedules) {
            QCOMPARE(r.trials.size(), std::size_t(6));
            std::vector<std::string> o;
            std::set<std::string> seen;
            for (std::size_t i = 0; i < r.trials.size(); ++i) {
                o.push_back(r.trials[i].code);
                seen.insert(r.trials[i].code);
                QCOMPARE(r.trials[i].position, static_cast<int>(i) + 1);
                if (i > 0) QVERIFY(r.trials[i].promptId != r.trials[i - 1].promptId);
                QVERIFY(!r.trials[i].promptText.empty());
            }
            QVERIFY(seen == codes);
            orders.insert(o);
        }
        QVERIFY(orders.size() >= 2);  // randomized independently per rater
        const std::string manifest = manifestJson(pkg.value()).dump();
        QVERIFY(manifest.find("\"arm\"") == std::string::npos);
        QVERIFY(manifest.find("A0") == std::string::npos && manifest.find("A1") == std::string::npos);
        QVERIFY(manifestJson(pkg.value())["participants"].size() == 0);
        QVERIFY(keyJson(pkg.value()).dump().find("A0") != std::string::npos);
        QCOMPARE(manifestJson(buildStudy(d, stimuliFor(d)).value()).dump(), manifest);  // deterministic

        auto rd = design(2);
        rd.order = OrderMode::ReversePairs;
        auto rp = buildStudy(rd, stimuliFor(rd)).value();
        for (std::size_t i = 0; i < 6; ++i) QCOMPARE(rp.schedules[1].trials[i].code, rp.schedules[0].trials[5 - i].code);
        QVERIFY(rp.maxArmPositionImbalance < 1e-9);
    }
    void designAndSetErrors() {
        auto code = [](const auto& r) { return r.ok() ? std::string("ok") : r.error().code; };
        auto d = design();
        { auto x = d; x.arms = {"A0"}; QCOMPARE(code(buildStudy(x, {})), std::string("blind.bad_design")); }
        { auto x = d; x.raters = 0; QCOMPARE(code(buildStudy(x, {})), std::string("blind.bad_design")); }
        { auto x = d; x.trimSeconds = 0.5; QCOMPARE(code(buildStudy(x, {})), std::string("blind.bad_design")); }
        { auto x = d; x.prompts.push_back(x.prompts[0]); QCOMPARE(code(buildStudy(x, {})), std::string("blind.bad_design")); }
        auto st = stimuliFor(d);
        { auto s = st; s.pop_back(); QCOMPARE(code(buildStudy(d, s)), std::string("blind.incomplete_set")); }
        { auto s = st; s.push_back(s[0]); QCOMPARE(code(buildStudy(d, s)), std::string("blind.incomplete_set")); }
        { auto s = st; s[1].instrumentSet = "other-synth"; QCOMPARE(code(buildStudy(d, s)), std::string("blind.mixed_instruments")); }
        { auto s = st; s[2].audio.samples.resize(s[2].audio.samples.size() - 2); QCOMPARE(code(buildStudy(d, s)), std::string("blind.unequal_length")); }
        auto one = d; one.prompts = {{"T01", "Only one prompt"}};
        QCOMPARE(code(buildStudy(one, stimuliFor(one))), std::string("blind.order_infeasible"));
    }
    void formsImportAndExportWithoutFakeParticipants() {
        const auto d = design();
        auto pkg = buildStudy(d, stimuliFor(d)).value();
        const std::string blank = ratingFormCsv(pkg, "R001");
        QVERIFY(blank.find(preregisteredScales()[0].question) != std::string::npos);
        QVERIFY(blank.find("rater,position,code,file,prompt,R1,R2") != std::string::npos);
        QVERIFY(blank.find("A0") == std::string::npos);
        // a blank form is not a response
        QCOMPARE(parseFilledForm(pkg, "R001", blank).error().code, std::string("blind.bad_form"));
        std::vector<ResponseSet> rs;
        for (auto& sch : pkg.schedules) {
            auto r = parseFilledForm(pkg, sch.rater, fillSynthetic(ratingFormCsv(pkg, sch.rater)));
            QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());
            QCOMPARE(r->provenance, std::string("synthetic-test"));
            rs.push_back(r.value());
        }
        QCOMPARE(parseFilledForm(pkg, "R002", fillSynthetic(ratingFormCsv(pkg, "R001"))).error().code, std::string("blind.bad_form"));
        {
            std::string bad = fillSynthetic(ratingFormCsv(pkg, "R001"));
            bad.replace(bad.rfind(",7\n") != std::string::npos ? bad.rfind(",7\n") : bad.rfind(",6\n"), 2, ",8");
            QCOMPARE(parseFilledForm(pkg, "R001", bad).error().code, std::string("blind.bad_form"));
        }
        {
            std::string noProv = fillSynthetic(ratingFormCsv(pkg, "R001"));
            noProv.replace(noProv.find("# provenance: synthetic-test"), 28, "# provenance: crowd-panel  ");
            QCOMPARE(parseFilledForm(pkg, "R001", noProv).error().code, std::string("blind.bad_form"));
        }
        QCOMPARE(exportData(pkg, {rs[0], rs[1]}).error().code, std::string("blind.not_locked"));
        QCOMPARE(exportData(pkg, {rs[0], rs[0], rs[1], rs[2], rs[3]}).error().code, std::string("blind.duplicate_rater"));
        auto ex = exportData(pkg, rs);
        QVERIFY(ex.ok());
        QCOMPARE(ex->ratings, 24);
        QCOMPARE(ex->raters, 4);
        QCOMPARE(ex->provenance, std::string("synthetic-test"));
        QVERIFY(!ex->humanEvidenceEligible);
        QVERIFY(ex->json["note"].asString().find("Not human evidence") != std::string::npos);
        QVERIFY(ex->csv.rfind("rater,position,code,arm,prompt,seed,R1,R2\n", 0) == 0);
        QVERIFY(ex->csv.find(",A0,") != std::string::npos);  // unblinded only in the export after locking
        // the protocol's human-evidence record stays pending
        Json he = Json::parse(readText(docsPath("protocol/human-evidence.json")).value()).value();
        QCOMPARE(he["status"].asString(), std::string("pending"));
    }
    void writesPackage() {
        const auto d = design(2);
        auto pkg = buildStudy(d, stimuliFor(d)).value();
        const auto dir = std::filesystem::path(MG_ARTIFACT_DIR) / "blind_listening";
        std::error_code ec; std::filesystem::remove_all(dir, ec);
        QVERIFY(writeStudyPackage(pkg, pathToUtf8(dir)).ok());
        QVERIFY(std::filesystem::exists(dir / "manifest.json"));
        QVERIFY(std::filesystem::exists(dir / "sealed" / "key.json"));
        QVERIFY(std::filesystem::exists(dir / "forms" / "R002.csv"));
        auto wav = readText(pathToUtf8(dir / "stimuli" / (pkg.stimuli[0].code + ".wav")));
        QVERIFY(wav.ok());
        std::vector<std::uint8_t> bytes(wav.value().begin(), wav.value().end());
        auto info = audio::parseWav(bytes);
        QVERIFY(info.ok());
        QVERIFY(std::abs(info->seconds - 2.0) < 1e-9);
        QCOMPARE(sha256Hex(bytes), pkg.stimuli[0].wavSha256);
    }
};

MG_QTEST_GUILESS_MAIN(test_blind_listening, TestBlindListening)
#include "test_blind_listening.moc"
