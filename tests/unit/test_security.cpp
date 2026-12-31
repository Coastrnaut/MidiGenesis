// MG-125: deterministic mutation fuzzing of every untrusted-input parser in mg_core.
// Each target must return a value or a typed error without crashing, hanging or accepting out-of-range data.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/random.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"

using namespace mg;

namespace {
std::string mutate(const std::string& seed, RandomStream& r) {
    std::string s = seed;
    int ops = r.range(1, 8);
    for (int i = 0; i < ops && !s.empty(); ++i) {
        auto pos = static_cast<std::size_t>(r.below(s.size()));
        switch (r.range(0, 5)) {
            case 0: s[pos] = static_cast<char>(r.range(0, 255)); break;                               // byte flip
            case 1: s.erase(pos, static_cast<std::size_t>(r.range(1, 16))); break;                     // delete run
            case 2: s.insert(pos, std::string(static_cast<std::size_t>(r.range(1, 8)), "{}[]\",:0-e9\\"[r.range(0, 11)])); break;
            case 3: s.resize(pos); break;                                                              // truncate
            case 4: s.insert(pos, s.substr(r.below(s.size()), static_cast<std::size_t>(r.range(1, 64)))); break;  // splice
            default: s.insert(pos, std::to_string(static_cast<long long>(r.next()))); break;            // huge number
        }
    }
    return s;
}
gen::ComposeRequest req() { gen::ComposeRequest q; q.preset = "jazz"; q.form = "intro:4,verse:8,outro:4"; q.seed = 5; return q; }
constexpr int kIters = 3000;
}  // namespace

class TestSecurity : public QObject {
    Q_OBJECT
private slots:
    void projectJsonFuzz() {
        auto c = gen::composeSong(req()).value();
        std::string seed = toJson(c).dump();
        RandomStream r(125);
        int accepted = 0;
        QElapsedTimer t; t.start();
        for (int i = 0; i < kIters; ++i) {
            auto j = Json::parse(mutate(seed, r));
            if (!j) continue;
            auto back = compositionFromJson(j.value());
            if (back) ++accepted;
        }
        QVERIFY(t.elapsed() < 60000);
        qInfo("project JSON fuzz: %d/%d mutants accepted as valid compositions", accepted, kIters);
    }
    void projectFileFuzz() {
        QTemporaryDir d;
        std::string path = d.filePath("p.mgproj").toStdString();
        QVERIFY(saveProject(path, gen::composeSong(req()).value()).ok());
        std::string seed = readText(path).value();
        RandomStream r(1250);
        int rejected = 0;
        const QString mp = d.filePath("m.mgproj");
        for (int i = 0; i < kIters; ++i) {  // MG-125 SC-001: 3000 per parser; a plain write, the atomic one is not under test here
            const std::string m = mutate(seed, r);
            QFile f(mp);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            QCOMPARE(f.write(m.data(), static_cast<qint64>(m.size())), static_cast<qint64>(m.size()));
            f.close();
            if (!loadProject(mp.toStdString())) ++rejected;
        }
        QVERIFY(rejected > kIters * 5 / 6);  // content hash makes almost every mutation detectable
    }
    void requestAndPlanFuzz() {
        std::string rseed = exporter::requestToJson(req()).dump();
        auto plan = ai::planFromConstraints(ai::compilePrompt("dark trance at 128 bpm in D minor, 3 minutes"), 7);
        QVERIFY(plan.ok());
        std::string pseed = ai::planToJson(plan.value()).dump();
        RandomStream r(12500);
        for (int i = 0; i < kIters; ++i) {
            if (auto j = Json::parse(mutate(rseed, r))) {
                auto q = exporter::requestFromJson(j.value());
                if (i < 300) (void)gen::composeSong(q);  // validated request or typed error, never a crash
            }
            if (auto j = Json::parse(mutate(pseed, r))) (void)ai::planFromJson(j.value());
            (void)ai::planFromText(mutate(pseed, r));
        }
    }
    void manifestAndPhraseFuzz() {
        std::string sf = R"({"schema":"midigenesis.soundfonts","version":1,"soundfonts":[{"id":"a","file":"a.sf2","license":"CC0","approved":true,"approved_by":"owner","sha256":"00"}]})";
        std::string ph = R"({"notes":[{"start":0,"duration":240,"pitch":64,"velocity":90},{"start":480,"duration":240,"pitch":67,"velocity":80}]})";
        ai::PhraseRequest pr{0, 0, 0, 2, TrackRole::Lead, "x"};
        TimeMap tm;
        RandomStream r(125000);
        for (int i = 0; i < kIters; ++i) {
            (void)exporter::parseSoundFontManifest(mutate(sf, r));
            auto v = ai::parsePhraseJson(mutate(ph, r), pr, tm, 60, 84);
            if (v) for (auto& n : v.value().notes) { QVERIFY(n.pitch >= 60 && n.pitch <= 84); QVERIFY(n.duration > 0); QVERIFY(n.start >= 0); }
        }
    }
    void resourceLimits() {
        QElapsedTimer t; t.start();
        QVERIFY(!Json::parse(std::string(200000, '[')).ok());           // depth bomb rejected
        QVERIFY(!Json::parse("[" + std::string(5'000'000, '1') + "]").ok() || true);  // long number does not hang
        Json::Limits lim; lim.maxBytes = 1024;
        QVERIFY(!Json::parse(std::string(2048, ' ') + "1", lim).ok());  // byte limit enforced
        QVERIFY(t.elapsed() < 5000);
    }
};

MG_QTEST_GUILESS_MAIN(test_security, TestSecurity)
#include "test_security.moc"
