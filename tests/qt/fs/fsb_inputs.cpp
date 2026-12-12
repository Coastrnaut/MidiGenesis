// MG-1133 FS-B: fullsong study inputs. Planted briefs (tests/fixtures/mg1133), scripted mock adapters, temporary folders
// and the transport spy only (no key file, no provider, no transport). One QTest program; each ctest runs one slot:
//   fullsong.fsb_brief            brief           US1 brief file and seed: pin, refusals, request, records
//   fullsong.fsb_tool_turns       toolTurns       US2 the per-attempt request bound of the T arm
//   fullsong.fsb_form             form            US3 the brief's form is the song's form (offline ladder)
//   fullsong.fsb_matched_prompts  matchedPrompts  US4 P and T differ only by the tools and the T-only sentence
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <string>
#include <vector>

#include "../../tools/real_validation.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/full_song_workflow.h"

using namespace mg;

namespace {

const char* kShared =
    "Before answering: draft the window, check the draft against the rules above, fix the problems you find, then give the final answer.";
const char* kToolsOnly =
    "Tools are offered: window_check_draft runs the same validation as the final answer and measures metrics; the evaluation and score "
    "tools show the song you are writing against.";

QByteArray readBytes(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}
Json readJson(const QString& path) {
    auto j = Json::parse(readBytes(path).toStdString());
    return j.ok() ? j.value() : Json();
}
bool noTransport() {
    const auto c = mgrv::transportSpy();
    return c.transportAttempts == 0 && c.hostLookups == 0 && c.networkObjects == 0;
}
bool spyZero() {
    const auto c = mgrv::transportSpy();
    return c.chainBuilds == 0 && c.adapterSends == 0 && c.wireSends == 0 && noTransport();
}
QString sha(const QByteArray& b) { return QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex(); }
QString fixture(const QString& name) { return QStringLiteral(MG_FIXTURE_DIR "/mg1133/") + name; }
std::string promptOf(const QString& file) { return readJson(file)["prompt"].asString(); }
std::int64_t stageSum(const Json& report, const char* field) {
    std::int64_t s = 0;
    for (const auto& st : report["stages"].asArray()) s += st[field].asInt();
    return s;
}

}  // namespace

class TestFsbInputs : public QObject {
    Q_OBJECT
    QTemporaryDir dir_;
    int n_ = 0;
    QString path(const QString& n) const { return dir_.filePath(n); }
    QString fresh(const QString& stem) { return path(QString("%1-%2").arg(stem).arg(++n_)); }
    static int run(const QStringList& args) { return mgrv::run(QStringList{"real_validation", "fullsong"} + args); }
    static QStringList brief(const QString& file, const QString& id = "b1", const QString& seed = "7") {
        return {"--brief-file", file, "--brief-sha256", sha(readBytes(file)), "--brief-id", id, "--seed", seed};
    }
    QString planted(const QByteArray& bytes) {
        const QString p = fresh("brief") + ".json";
        QFile f(p);
        if (f.open(QIODevice::WriteOnly)) f.write(bytes);
        return p;
    }
    QStringList localMock(const QString& out, const QString& variant, const QString& script, const QString& windows = "first-window-per-track") {
        return {"--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--mock-script", script, "--variant", variant, "--windows",
                windows, "--repairs", "0", "--critique", "0", "--out", out, "--work", out + "-work"};
    }
    // Requests of one mock run (flattened system + turns; the offered tool list is not part of the record).
    std::vector<std::string> recorded(const QStringList& args, int expect = 0) {
        mgrv::testing::recordRequests(true);
        const int rc = run(args);
        auto r = mgrv::testing::recordedRequests();
        mgrv::testing::recordRequests(false);
        [&] { QCOMPARE(rc, expect); }();
        return r;
    }

private slots:
    void initTestCase() { QVERIFY(dir_.isValid()); }
    void brief();
    void toolTurns();
    void form();
    void matchedPrompts();
};

// US1: the brief chooses the song, is pinned by hash, refused early when bad, and recorded.
void TestFsbInputs::brief() {
    const QString aMinor = fixture("a-minor-96.json");
    {  // the system text names the brief's key and tempo and quotes its prompt; records and the brief copy
        const QString out = fresh("a-minor");
        const auto reqs = recorded(localMock(out, "plan_only", "window_ok") + brief(aMinor, "a-minor", "11"));
        QVERIFY(!reqs.empty());
        for (const auto& r : reqs) {
            QVERIFY(r.find("A minor at 96 BPM") != std::string::npos);
            QVERIFY(r.find("Brief: " + promptOf(aMinor)) != std::string::npos);
            QVERIFY(r.find("D minor at 128 BPM") == std::string::npos);
        }
        const Json res = readJson(out + "/result.json");
        QCOMPARE(QString::fromStdString(res["brief"]["id"].asString()), QString("a-minor"));
        QCOMPARE(QString::fromStdString(res["brief"]["sha256"].asString()), sha(readBytes(aMinor)));
        QCOMPARE(res["brief"]["brief_hash"].asString().size(), std::size_t(64));
        QCOMPARE(res["seed"].asInt(), std::int64_t(11));
        QCOMPARE(readBytes(out + "/brief.json"), readBytes(aMinor));
        QVERIFY(noTransport());
    }
    {  // the same brief and seed twice: identical requests and song; another seed: another song
        const QString po = fixture("prompt-only.json");
        QString hash[3];
        std::vector<std::string> reqs[2];
        for (int k = 0; k < 3; ++k) {
            const QString out = fresh("seed");
            const auto r = recorded(localMock(out, "plan_only", "window_ok") + brief(po, "po", k < 2 ? "5" : "6"));
            if (k < 2) reqs[k] = r;
            hash[k] = QString::fromStdString(readJson(out + "/result.json")["report"]["final"]["hash"].asString());
            QVERIFY(!hash[k].isEmpty());
        }
        QCOMPARE(hash[1], hash[0]);
        QVERIFY(reqs[0] == reqs[1]);
        QVERIFY(hash[2] != hash[0]);
    }
    // refusals of the brief file: exit 4, the output folder never created, nothing built or sent
    const QList<QByteArray> badFiles = {
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","extra":1})",
        R"({"schema":"mg.fullsong.brief/2","prompt":"x"})",
        R"({"schema":"mg.fullsong.brief/1","prompt":""})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","tempo":"fast"})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","tempo":300})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","genre":"no_such_genre"})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","key":"H:minor"})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","roles":["drums","kazoo"]})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","roles":["drums","drums"]})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","duration_seconds":1})",
        R"({"schema":"mg.fullsong.brief/1","prompt":"x","form":"nonsense-form"})",
        R"(["not an object"])",
    };
    for (const auto& bytes : badFiles) {
        const QString out = fresh("bad");
        QCOMPARE(run(localMock(out, "plan_only", "window_ok") + brief(planted(bytes))), 4);
        QVERIFY2(!QFileInfo::exists(out), bytes.constData());
        QVERIFY(spyZero());
    }
    {  // missing file and a hash that does not match
        const QString out = fresh("missing");
        QCOMPARE(run(localMock(out, "plan_only", "window_ok") +
                     QStringList{"--brief-file", path("nope.json"), "--brief-sha256", QString(64, 'a'), "--brief-id", "x", "--seed", "1"}),
                 4);
        QVERIFY(!QFileInfo::exists(out));
        QStringList wrongHash = brief(aMinor);
        wrongHash[3] = QString(64, 'b');
        QCOMPARE(run(localMock(fresh("hash"), "plan_only", "window_ok") + wrongHash), 4);
        QVERIFY(spyZero());
    }
    // option refusals: exit 2
    const QList<QStringList> badOptions = {
        {"--brief-file", aMinor, "--brief-sha256", sha(readBytes(aMinor))},
        {"--seed", "1"},
        brief(aMinor, "b1", "x"),
        brief(aMinor, "b1", "9007199254740992"),
        brief(aMinor, "bad id", "1"),
        {"--brief-file", aMinor, "--brief-sha256", "zz", "--brief-id", "b1", "--seed", "1"},
    };
    for (const auto& extra : badOptions) {
        const QString out = fresh("opt");
        QCOMPARE(run(localMock(out, "plan_only", "window_ok") + extra), 2);
        QVERIFY(!QFileInfo::exists(out));
        QVERIFY(spyZero());
    }
}

// US2: --tool-turns N bounds every T attempt at N requests; W follows N; the option is strict.
void TestFsbInputs::toolTurns() {
    auto ref = orch::offlineReference();
    QVERIFY(ref.ok());
    const QString oneKey = QString::fromStdString("keys:" + orch::studyWindows(ref.value()).front().key);
    {
        const QString out = fresh("loop");
        QCOMPARE(run(localMock(out, "tool_use", "window_loop", oneKey) + QStringList{"--tool-turns", "2"}), 0);
        const Json r = readJson(out + "/result.json");
        QCOMPARE(mgrv::transportSpy().adapterSends, std::int64_t(2));
        QVERIFY(stageSum(r["report"], "quarantined") + stageSum(r["report"], "failed") >= 1);
        QCOMPARE(r["tool_turns"].asInt(), std::int64_t(2));
        QVERIFY(noTransport());
    }
    auto worst = [&](const QString& turns) {
        const QString out = fresh("dry");
        const int rc = run({"--provider", "claude", "--mock", "yes", "--dry-run", "yes", "--variant", "tool_use", "--windows", oneKey, "--repairs", "0",
                            "--critique", "0", "--tool-turns", turns, "--out", out, "--spend-file", fresh("spend") + ".jsonl"});
        [&] { QCOMPARE(rc, 0); }();
        const Json d = readJson(out + "/dry-run.json");
        [&] { QCOMPARE(d["iteration_bound"].asInt(), turns.toLongLong()); }();
        [&] { QCOMPARE(d["cells"].asArray().front()["requests"].asInt(), turns.toLongLong()); }();
        return d["cells"].asArray().front()["worst_usd"].asDouble();
    };
    const double w2 = worst("2"), w4 = worst("4");
    QVERIFY(w2 > 0);
    QVERIFY(w2 < w4);
    QVERIFY(spyZero());
    for (const auto& bad : QList<QStringList>{{"--variant", "tool_use", "--tool-turns", "0"},
                                              {"--variant", "tool_use", "--tool-turns", "33"},
                                              {"--variant", "tool_use", "--tool-turns", "x"},
                                              {"--variant", "plan_only", "--tool-turns", "2"},
                                              {"--variant", "offline", "--tool-turns", "2"}}) {
        const QString out = fresh("tt-bad");
        QCOMPARE(run(QStringList{"--provider", "local", "--dry-run", "yes", "--out", out} + bad), 2);
        QVERIFY(!QFileInfo::exists(out + "/dry-run.json"));
    }
}

// US3: three ladder briefs give their planned tracks, bars and sections; no note outside its section.
void TestFsbInputs::form() {
    auto ref = orch::offlineReference();
    QVERIFY(ref.ok());
    int refBars = 0;
    for (const auto& s : ref.value().sections) refBars = std::max(refBars, s.startBar + s.bars);
    struct Rung {
        const char* file;
        std::int64_t tracks, bars, sections;
    };
    const Rung rungs[] = {{"ladder-160x7.json", 7, refBars, static_cast<std::int64_t>(ref.value().sections.size())},
                          {"ladder-3x64.json", 7, 192, 3},
                          {"ladder-4tracks.json", 4, refBars, static_cast<std::int64_t>(ref.value().sections.size())}};
    for (const auto& g : rungs) {
        const QString out = fresh("form");
        QCOMPARE(run(QStringList{"--provider", "local", "--variant", "offline", "--out", out, "--work", out + "-work"} + brief(fixture(g.file))), 0);
        const Json r = readJson(out + "/result.json");
        QCOMPARE(r["form"]["tracks"].asInt(), g.tracks);
        QCOMPARE(r["form"]["bars"].asInt(), g.bars);
        QCOMPARE(r["form"]["sections"].asInt(), g.sections);
        QVERIFY(r["form"]["windows"].asInt() > 0);
        QCOMPARE(r["report"]["notes_outside_section"].asInt(), std::int64_t(0));
        QVERIFY(r["final_turn_without_tools"].isBool() && !r["final_turn_without_tools"].asBool());
        QVERIFY(spyZero());
    }
}

// US4: with a brief, the first requests of P and T are byte-equal once the tools and the T-only sentence are removed;
// the brief bytes reach every request unchanged and the aisong arm records the same brief hash.
void TestFsbInputs::matchedPrompts() {
    for (const char* file : {"prompt-only.json", "escape.json"}) {
        const QString b = fixture(file);
        for (const char* check : {"yes", "no"}) {
            const QString po = fresh("p"), to = fresh("t");
            const auto p = recorded(localMock(po, "plan_only", "window_ok") + brief(b) + QStringList{"--check-draft", check});
            const auto t = recorded(localMock(to, "tool_use", "window_ok") + brief(b) + QStringList{"--check-draft", check});
            QVERIFY(!p.empty());
            QCOMPARE(t.size(), p.size());
            const std::string drop = std::string(" ") + kToolsOnly;
            for (std::size_t i = 0; i < p.size(); ++i) {
                std::string ti = t[i];
                const auto at = ti.find(drop);
                if (std::string(check) == "yes") {
                    QVERIFY(at != std::string::npos);
                    ti.erase(at, drop.size());
                    QVERIFY(p[i].find(kShared) != std::string::npos);
                } else {
                    QVERIFY(at == std::string::npos);
                    QVERIFY(p[i].find(kShared) == std::string::npos);
                }
                QVERIFY(ti == p[i]);
                std::string planted = ti;  // a one-character change breaks the comparison
                planted[planted.size() / 2] = planted[planted.size() / 2] == 'x' ? 'y' : 'x';
                QVERIFY(planted != p[i]);
                QVERIFY(p[i].find("Brief: " + promptOf(b)) != std::string::npos);
            }
            const Json pr = readJson(po + "/result.json"), tr = readJson(to + "/result.json");
            QCOMPARE(QString::fromStdString(pr["instruction_shared"].asString()), QString(std::string(check) == "yes" ? kShared : ""));
            QCOMPARE(QString::fromStdString(pr["instruction_tools_only"].asString()), QString());
            QCOMPARE(QString::fromStdString(tr["instruction_tools_only"].asString()), QString(std::string(check) == "yes" ? kToolsOnly : ""));
            QCOMPARE(pr["brief"]["brief_hash"].asString(), tr["brief"]["brief_hash"].asString());
            QVERIFY(noTransport());
        }
    }
    {  // the aisong arm (dry run, nothing sent) of the same prompt and duration records the same brief hash
        const QString b = fixture("prompt-only.json");
        const QString fo = fresh("fs");
        recorded(localMock(fo, "plan_only", "window_ok") + brief(b));
        const QString ao = fresh("aisong");
        QCOMPARE(mgrv::run({"real_validation", "aisong", "--provider", "local", "--mock", "yes", "--dry-run", "yes", "--brief",
                            QString::fromStdString(promptOf(b)), "--duration", "300", "--out", ao}),
                 0);
        QVERIFY(spyZero());
        const std::string aisongHash = readJson(ao + "/dry-run.json")["brief_hash"].asString();
        QCOMPARE(aisongHash.size(), std::size_t(64));
        QCOMPARE(readJson(fo + "/result.json")["brief"]["brief_hash"].asString(), aisongHash);
    }
}

MG_QTEST_GUILESS_MAIN(fsb_inputs, TestFsbInputs)
#include "fsb_inputs.moc"
