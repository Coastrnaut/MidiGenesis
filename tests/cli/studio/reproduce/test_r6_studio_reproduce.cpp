// MG-670 (R6-009) cli.r6_studio_reproduce_mgl: `midigenesis_ws studio reproduce` re-realises recorded MGL plans. The
// plan item 004 songs main-01..03 are recorded with the stand-alone `midigenesis mgl compile --seed 20261203 --out x.mid`; the
// studio command reproduces each against the recorded file and its sha256 (outcome reproduced, per-track hashes); an SMF
// recorded with seed 7 is a planted mismatch (not_reproduced, every listed track really differs); two fresh processes
// with --clock print byte-identical reports; a workspace imported from main-02 with the seed reproduces its stored plan
// (build_match same); a song without a plan and the error cases use the existing exit codes. A report (command, exit
// code, outcome or error code) is written to MG_R6_STUDIO_REPRODUCE_REPORT for the evidence. Offline: no provider.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include <cstdlib>
#include <fstream>
#include <sstream>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/json.h"
#include "ws_cli.h"

namespace {
constexpr const char* kSeed = "20261203";

std::string u8(const QString& s) { return s.toUtf8().toStdString(); }

std::ostringstream& report() {
    static std::ostringstream t;
    return t;
}

struct Out {
    int code = -1;
    std::string out, err;
    mg::Json json() const {
        auto j = mg::Json::parse(out);
        return j.ok() ? j.value() : mg::Json();
    }
};

void record(const std::string& label, const Out& r) {
    const mg::Json j = r.json();
    const std::string err = j["error"]["code"].asString();
    const std::string outcome = j["result"]["outcome"].asString();
    report() << label << " | exit " << r.code << (err.empty() ? "" : " | " + err) << (outcome.empty() ? "" : " | outcome " + outcome) << "\n";
}

Out ws(std::vector<std::string> args, const std::string& label) {
    std::ostringstream o, e;
    std::istringstream in;
    Out r;
    r.code = mg::wscli::run(args, o, e, in);
    r.out = o.str();
    r.err = e.str();
    record(label, r);
    return r;
}

Out exe(const char* program, const QStringList& args) {
    QProcess p;
    p.start(QString::fromUtf8(program), args);
    Out r;
    if (!p.waitForStarted(20000) || !p.waitForFinished(300000)) return r;
    r.code = p.exitCode();
    r.out = p.readAllStandardOutput().toStdString();
    r.err = p.readAllStandardError().toStdString();
    return r;
}

std::string fileSha(const std::string& path) {
    QFile f(QString::fromStdString(path));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex().toStdString();
}

std::string song(const char* name) { return std::string(MG_R6_SONGS_DIR) + "/" + name + ".mgl"; }
}  // namespace

class TestR6StudioReproduce : public QObject {
    Q_OBJECT
    QTemporaryDir tmp_;
    std::string path(const QString& name) { return u8(tmp_.path() + "/" + name); }

    std::string compiled(const char* name, const char* seed) {
        const std::string mid = path(QString::fromUtf8(name) + "-" + seed + ".mid");
        auto c = exe(MG_EXE, {"mgl", "compile", QString::fromStdString(song(name)), "--seed", seed, "--out", QString::fromStdString(mid)});
        record(std::string("midigenesis mgl compile ") + name + ".mgl --seed " + seed + " --out <x.mid>", c);
        return c.code == 0 ? mid : std::string();
    }

private slots:
    void reproducesRecordedFiles() {
        for (const char* name : {"main-01", "main-02", "main-03"}) {
            const std::string mid = compiled(name, kSeed);
            QVERIFY(!mid.empty());
            const std::string sha = fileSha(mid);
            auto r = ws({"studio", "reproduce", "--mgl", song(name), "--seed", kSeed, "--recorded", mid, "--expect-sha256", sha, "--json"},
                        std::string("studio reproduce --mgl ") + name + ".mgl --seed " + kSeed + " --recorded <x.mid> --expect-sha256 <sha>");
            QVERIFY2(r.code == 0, r.out.c_str());
            const mg::Json res = r.json()["result"];
            QCOMPARE(res["outcome"].asString(), std::string("reproduced"));
            QCOMPARE(res["smf_sha256"].asString(), sha);
            QCOMPARE(res["mismatches"].size(), std::size_t(0));
            QVERIFY(res["tracks"].size() >= 2);
            QCOMPARE(res["source"].asString(), std::string("file"));
            QCOMPARE(res["file"].asString(), std::string(name) + ".mgl");  // file name only, no path
            report() << name << " | recorded sha256 " << sha << " | replayed " << res["smf_sha256"].asString() << " | tracks "
                     << res["tracks"].size() << "\n";
            // Hash only.
            auto h = ws({"studio", "reproduce", "--mgl", song(name), "--seed", kSeed, "--expect-sha256", sha, "--json"},
                        std::string("studio reproduce --mgl ") + name + ".mgl --expect-sha256 <sha>");
            QCOMPARE(h.json()["result"]["outcome"].asString(), std::string("reproduced"));
        }
    }

    void plantedMismatchIsListedPerTrack() {
        const std::string other = compiled("main-01", "7");
        QVERIFY(!other.empty());
        auto r = ws({"studio", "reproduce", "--mgl", song("main-01"), "--seed", kSeed, "--recorded", other, "--json"},
                    "studio reproduce --mgl main-01.mgl --seed 20261203 --recorded <seed-7.mid> (planted mismatch)");
        QCOMPARE(r.code, 0);
        const mg::Json res = r.json()["result"];
        QCOMPARE(res["outcome"].asString(), std::string("not_reproduced"));
        QVERIFY(res["mismatches"].size() >= 1);
        for (const auto& m : res["mismatches"].asArray()) {
            QVERIFY(m["recorded"].asString() != m["replayed"].asString());
            report() << "  mismatch track " << m["index"].asInt() << " '" << m["name"].asString() << "' " << m["kind"].asString() << "\n";
        }
        // Without any expectation: not_compared.
        auto n = ws({"studio", "reproduce", "--mgl", song("main-01"), "--seed", kSeed, "--json"}, "studio reproduce --mgl main-01.mgl (no expectation)");
        QCOMPARE(n.code, 0);
        QCOMPARE(n.json()["result"]["outcome"].asString(), std::string("not_compared"));
    }

    void freshProcessesAreByteIdentical() {
        const QStringList args = {"studio", "reproduce", "--mgl", QString::fromStdString(song("main-02")), "--seed", kSeed, "--clock",
                                  "2026-12-05T00:00:00Z", "--json"};
        auto a = exe(MG_WS_EXE, args), b = exe(MG_WS_EXE, args);
        record("midigenesis_ws studio reproduce --mgl main-02.mgl --clock <fixed> (process 1)", a);
        record("midigenesis_ws studio reproduce --mgl main-02.mgl --clock <fixed> (process 2)", b);
        QCOMPARE(a.code, 0);
        QVERIFY(!a.out.empty());
        QCOMPARE(a.out, b.out);
        report() << "two fresh processes | stdout " << (a.out == b.out ? "byte-identical" : "DIFFERENT") << "\n";
    }

    void storedWorkspacePlan() {
        const std::string dir = path("ws");
        auto im = ws({"import", song("main-02"), "--into", dir, "--seed", kSeed, "--json"}, "midigenesis_ws import main-02.mgl --into <dir> --seed 20261203");
        QVERIFY2(im.code == 0, (im.out + im.err).c_str());
        auto r = ws({"studio", "reproduce", "--project", dir, "--json"}, "studio reproduce --project <dir>");
        QVERIFY2(r.code == 0, r.out.c_str());
        const mg::Json res = r.json()["result"];
        report() << "workspace main-02 | outcome " << res["outcome"].asString() << " | seed " << res["seed"].asInt() << " | build_match "
                 << res["build_match"].asString() << "\n";
        QCOMPARE(res["source"].asString(), std::string("workspace"));
        QCOMPARE(res["seed"].asInt(), std::int64_t(20261203));
        QCOMPARE(res["outcome"].asString(), std::string("reproduced"));
        // MG-4748: a build with uncommitted changes, or without a commit, cannot say that it wrote the record.
        const std::string& commit = mg::thisBuild().sourceCommit;
        QCOMPARE(res["build_match"].asString(), mg::compareSourceCommit(commit, commit).state);
        // Against the stand-alone recording too.
        const std::string mid = compiled("main-02", kSeed);
        auto f = ws({"studio", "reproduce", "--project", dir, "--recorded", mid, "--json"}, "studio reproduce --project <dir> --recorded <x.mid>");
        QCOMPARE(f.json()["result"]["outcome"].asString(), std::string("reproduced"));
        // Malformed revision.
        auto bad = ws({"studio", "reproduce", "--project", dir, "--revision", "not-a-revision", "--json"}, "studio reproduce --revision <malformed>");
        QCOMPARE(bad.code, 2);
        QCOMPARE(bad.json()["error"]["code"].asString(), std::string("ws.service.revision"));
        // A song without a plan: imported from the recorded MIDI.
        const std::string noPlan = path("noplan");
        auto im2 = ws({"import", mid, "--into", noPlan, "--json"}, "midigenesis_ws import <x.mid> --into <dir>");
        QVERIFY2(im2.code == 0, (im2.out + im2.err).c_str());
        auto np = ws({"studio", "reproduce", "--project", noPlan, "--json"}, "studio reproduce --project <song without a plan>");
        QCOMPARE(np.code, 2);
        QCOMPARE(np.json()["error"]["code"].asString(), std::string("studio.usage.plan"));
    }

    void errors() {
        const std::string notSmf = path("not.mid");
        {
            std::ofstream f(notSmf, std::ios::binary);
            f << "this is not a MIDI file at all";
        }
        const std::string badPlan = path("bad.mgl");
        {
            std::ofstream f(badPlan, std::ios::binary);
            f << "SONG \"x\" {{{ not mgl";
        }
        auto h = ws({"studio", "reproduce", "--mgl", song("main-01"), "--expect-sha256", "abc", "--json"}, "studio reproduce --expect-sha256 abc");
        QCOMPARE(h.code, 2);
        QCOMPARE(h.json()["error"]["code"].asString(), std::string("studio.usage.expect_sha256"));
        auto m = ws({"studio", "reproduce", "--mgl", song("main-01"), "--recorded", path("missing.mid"), "--json"}, "studio reproduce --recorded <missing>");
        QCOMPARE(m.code, 3);
        QCOMPARE(m.json()["error"]["code"].asString(), std::string("studio.io.recorded"));
        auto n = ws({"studio", "reproduce", "--mgl", song("main-01"), "--recorded", notSmf, "--json"}, "studio reproduce --recorded <not an SMF>");
        QCOMPARE(n.code, 4);
        QCOMPARE(n.json()["error"]["code"].asString(), std::string("studio.parse.recorded"));
        auto p = ws({"studio", "reproduce", "--mgl", badPlan, "--json"}, "studio reproduce --mgl <invalid plan>");
        QVERIFY(p.code == 4 || p.code == 5);
        QVERIFY(p.json()["result"]["diagnostics"].size() > 0);
        auto mp = ws({"studio", "reproduce", "--mgl", path("missing.mgl"), "--json"}, "studio reproduce --mgl <missing>");
        QCOMPARE(mp.code, 3);
        auto none = ws({"studio", "reproduce", "--json"}, "studio reproduce (no plan, no song)");
        QCOMPARE(none.code, 2);
        QCOMPARE(none.json()["error"]["code"].asString(), std::string("studio.usage.plan"));
    }

    void cleanupTestCase() {
        const char* p = std::getenv("MG_R6_STUDIO_REPRODUCE_REPORT");
        if (p && *p) {
            std::ofstream f(p, std::ios::binary);
            f << "# cli.r6_studio_reproduce_mgl report (MG-670): command | exit code | error code or outcome\n" << report().str();
        }
    }
};

MG_QTEST_GUILESS_MAIN(r6_studio_reproduce, TestR6StudioReproduce)
#include "test_r6_studio_reproduce.moc"
