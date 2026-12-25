// MG-1378 (AC-2, backlog.cap_0092.ac02_dry_bounds_vs_mock_usage): the aisong dry run's whole-number bounds per request
// number and `dry-compare` of a later mock run of the same brief, driven in process with MOCKS ONLY: the provider adapter is
// the tool's scripted mock, the key file holds a fake key and the spend file is temporary. Nothing is sent to any provider.
// Every bound is recomputed here by the test's own integer formula (planted Opus rates in whole micro-USD per token: input
// 5 = the higher of the input and cache-write rates, output 20), never by the tool's estimate or price function.
#include "mg_test_main.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#include <cmath>
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>  // POSIX names behind the Windows names used below
#define _dup dup
#define _dup2 dup2
#define _fileno fileno
#define _close close
#endif
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../tools/real_validation.h"
#include "midigenesis/core/json.h"

using namespace mg;

namespace {
QString fakeKey() { return QStringLiteral("sk-ant-fake-mg1378-") + QString(32, QChar('0')); }
QString account() { return QStringLiteral("acct-mg1378") + QChar('@') + QStringLiteral("fixture.invalid"); }

constexpr std::int64_t kReturnTokens = 4096;      // the dry run's returned text per earlier request (its documented assumption)
constexpr std::int64_t kRoleFirstInput = 65936;   // 65536 role context and tools plus the wire guard's 400
constexpr std::int64_t kInMicrosPerToken = 5;     // planted: max(4.0 input, 5.0 cache write) USD per million tokens
constexpr std::int64_t kOutMicrosPerToken = 20;   // planted: 20.0 USD per million output tokens

Json readJson(const QString& path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return Json();
    auto j = Json::parse(f.readAll().toStdString());
    return j.ok() ? j.value() : Json();
}
QString readText(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}
void writeText(const QString& path, const QString& text) {
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(text.toUtf8());
}
std::vector<Json> results(const QString& wire) {
    std::vector<Json> out;
    for (const auto& line : readText(wire).split('\n', Qt::SkipEmptyParts)) {
        auto j = Json::parse(line.trimmed().toStdString());
        if (j.ok() && j.value()["event"].asString() == "result") out.push_back(j.value());
    }
    return out;
}
// The standard error of `body`, so a refusal is checked by its code (two refusals share exit code 7).
QString errorsOf(const QString& file, const std::function<void()>& body) {
    std::fflush(stderr);
    const int saved = _dup(2);
    std::FILE* f = std::fopen(file.toLocal8Bit().constData(), "wb");
    if (f) _dup2(_fileno(f), 2);
    body();
    std::fflush(stderr);
    _dup2(saved, 2);
    _close(saved);
    if (f) std::fclose(f);
    return readText(file);
}
Json stageOf(const Json& compare, bool plan) {
    for (const auto& s : compare["stages"].asArray())
        if ((s["cell"].asString().find("|plan") != std::string::npos) == plan) return s;
    return Json();
}
}  // namespace

class TestRealValidationDryCompare : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void dryRunBoundsAreWholeNumbers();
    void compareListsEveryRoleRequestOnce();
    void unreportedRequestIsMissing();
    void otherSeedRefused();
    void nonMockRunRefused();
    void readAndUsageRefusals();
    void overRequestIsOver();
    void requestBeyondTheCountIsOver();
    void unreadableWireLineRefused();
    void localDryRunNamesNoCharge();

private:
    QTemporaryDir dir_;
    QString keyFile_;
    int run(const QStringList& args) { return mgrv::run(QStringList{QStringLiteral("real_validation")} + args); }
    QString path(const QString& name) const { return dir_.filePath(name); }
    static QStringList shared() { return {"--provider", "claude", "--mock", "yes", "--plan-max-tokens", "16000", "--max-tokens", "4096", "--max-calls", "6", "--seed", "7"}; }
    // dry-compare must refuse with this exit and this code, and write nothing.
    void refused(const QString& runDir, int exit, const QString& code) {
        const QString out = path("refused.json");
        QFile::remove(out);
        int rc = -1;
        const QString err = errorsOf(path("refused.txt"), [&] { rc = run({"dry-compare", "--dry", path("dry"), "--run", runDir, "--out", out}); });
        QCOMPARE(rc, exit);
        QVERIFY2(err.contains(code + ":"), qPrintable(err));
        QVERIFY(!QFileInfo::exists(out));
    }
    // A folder holding the mock run's result.json (edited by `edit`) and its wire log (edited by `wire`).
    QString plantedRun(const QString& name, const std::function<void(Json&)>& edit, const std::function<QString(const QString&)>& wire = {}) {
        const QString d = path(name);
        QDir().mkpath(d);
        Json r = readJson(QDir(path("run")).filePath("result.json"));
        Json copy = Json::parse(r.dump()).value();  // a deep copy: Json copies share their object
        edit(copy);
        writeText(QDir(d).filePath("result.json"), QString::fromStdString(copy.dump()));
        const QString log = readText(QDir(path("run")).filePath("wire.jsonl"));
        writeText(QDir(d).filePath("wire.jsonl"), wire ? wire(log) : log);
        return d;
    }
};

void TestRealValidationDryCompare::initTestCase() {
    QVERIFY(dir_.isValid());
    keyFile_ = path("keys.txt");
    QFile f(keyFile_);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write((account() + "\n" + fakeKey() + "\n").toUtf8());
    f.close();
    QCOMPARE(run(QStringList{"aisong", "--out", path("dry"), "--dry-run", "yes"} + shared()), 0);
    QCOMPARE(run(QStringList{"aisong", "--out", path("run"), "--work", path("run-work"), "--key-file", keyFile_, "--spend-file", path("spend.jsonl"),
                             "--mock-script", "ok"} + shared()),
             0);
}

void TestRealValidationDryCompare::dryRunBoundsAreWholeNumbers() {
    const Json d = readJson(QDir(path("dry")).filePath("dry-run.json"));
    QCOMPARE(d["sent"].asInt(), std::int64_t(0));
    for (const auto& [name, count] : d["transport_spy"].asObject()) QVERIFY2(count.asInt() == 0, name.c_str());  // nothing was sent
    const auto& cells = d["cells"].asArray();
    QCOMPARE(cells.size(), std::size_t(2));
    for (const Json& c : cells) {
        const bool plan = c["cell"].asString().find("|plan") != std::string::npos;
        const std::int64_t requests = c["requests"].asInt(), first = c["first_input_tokens"].asInt(), maxTokens = c["max_tokens"].asInt();
        QCOMPARE(maxTokens, std::int64_t(plan ? 16000 : 4096));
        if (!plan) {
            QCOMPARE(first, kRoleFirstInput);
            QCOMPARE(requests, std::int64_t(6));
        }
        const Json& b = c["bounds"];
        QVERIFY2(b.isObject(), c.dump().c_str());
        QCOMPARE(QString::fromStdString(b["money_label"].asString()), QString("reservation"));
        QCOMPARE(static_cast<std::int64_t>(b["requests"].size()), requests);
        std::int64_t inSum = 0, outSum = 0, resSum = 0;
        for (std::int64_t n = 0; n < requests; ++n) {
            const Json& r = b["requests"].asArray()[static_cast<std::size_t>(n)];
            const std::int64_t input = first + n * (maxTokens + kReturnTokens), output = maxTokens;
            const std::int64_t reservation = input * kInMicrosPerToken + output * kOutMicrosPerToken;
            QCOMPARE(r["n"].asInt(), n);
            QVERIFY(r["input_tokens"].isInt() && r["output_tokens"].isInt() && r["reservation_micros"].isInt());
            QCOMPARE(r["input_tokens"].asInt(), input);
            QCOMPARE(r["output_tokens"].asInt(), output);
            QCOMPARE(r["reservation_micros"].asInt(), reservation);
            inSum += input;
            outSum += output;
            resSum += reservation;
        }
        QCOMPARE(b["total"]["input_tokens"].asInt(), inSum);
        QCOMPARE(b["total"]["output_tokens"].asInt(), outSum);
        QCOMPARE(b["total"]["reservation_micros"].asInt(), resSum);
        // the decimal worst case keeps its value; it is the same amount in USD
        QVERIFY2(std::abs(c["worst_usd"].asDouble() * 1e6 - static_cast<double>(resSum)) < 1.0, c.dump().c_str());
    }
    const std::string text = d.dump();
    for (const char* word : {"\"charged", "\"spent", "\"billed", "\"cost_usd"}) QVERIFY2(text.find(word) == std::string::npos, word);
}

void TestRealValidationDryCompare::compareListsEveryRoleRequestOnce() {
    const QString out = path("compare.json");
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", path("run"), "--out", out}), 0);
    const auto spy = mgrv::transportSpy();
    QCOMPARE(spy.wireSends + spy.adapterSends + spy.chainBuilds + spy.transportAttempts, std::int64_t(0));
    const Json c = readJson(out);
    QCOMPARE(QString::fromStdString(c["schema"].asString()), QString("mg.real.dry_compare/1"));
    QCOMPARE(QString::fromStdString(c["dry"]["path_name"].asString()), QString("dry"));
    QCOMPARE(QString::fromStdString(c["run"]["path_name"].asString()), QString("run"));
    QCOMPARE(c["money"]["mock_micros"].asInt(), std::int64_t(0));
    QCOMPARE(QString::fromStdString(c["money"]["money_source"].asString()), QString("mock"));
    const Json d = readJson(QDir(path("dry")).filePath("dry-run.json"));
    QCOMPARE(c["money"]["reservation_micros"].asInt(), d["cells"].asArray()[0]["bounds"]["total"]["reservation_micros"].asInt() +
                                                           d["cells"].asArray()[1]["bounds"]["total"]["reservation_micros"].asInt());
    // every result of the wire log once, in order per role, with the mark of the test's own formula
    const auto wire = results(QDir(path("run")).filePath("wire.jsonl"));
    QVERIFY(wire.size() >= 2);
    std::map<std::string, std::vector<Json>> expected;
    std::int64_t planN = 0, roleN = 0;
    for (const auto& w : wire) {
        const std::string role = w["role"].asString().empty() ? std::string("unlabelled") : w["role"].asString();
        const bool plan = role == "plan";
        const Json& cell = d["cells"].asArray()[plan ? 0 : 1];
        const std::int64_t n = plan ? planN++ : roleN++;
        const std::int64_t m = cell["max_tokens"].asInt();
        const std::int64_t boundIn = cell["first_input_tokens"].asInt() + n * (m + kReturnTokens);
        Json e = Json::object();
        e["stage"] = plan ? "plan" : "roles";
        e["n"] = n;
        e["input_tokens"] = w["input_tokens"].asInt();
        e["output_tokens"] = w["output_tokens"].asInt();
        e["mark"] = n < cell["requests"].asInt() && w["input_tokens"].asInt() <= boundIn && w["output_tokens"].asInt() <= m ? "within" : "over";
        Json bound = Json::object();
        bound["input_tokens"] = boundIn;
        bound["output_tokens"] = m;
        e["bound"] = bound;
        expected[role].push_back(e);
    }
    std::size_t listed = 0;
    for (const auto& r : c["roles"].asArray()) {
        const std::string role = r["role"].asString();
        QVERIFY2(expected.count(role), role.c_str());
        const auto& want = expected[role];
        QCOMPARE(r["requests"].size(), want.size());
        for (std::size_t i = 0; i < want.size(); ++i) QVERIFY2(r["requests"].asArray()[i] == want[i], r["requests"].asArray()[i].dump().c_str());
        listed += want.size();
    }
    QCOMPARE(listed, wire.size());
    QCOMPARE(c["roles"].size(), expected.size());
    const std::string text = c.dump();
    for (const char* key : {"\"charged\"", "\"charged_usd\"", "\"spent\"", "\"billed\"", "\"cost_usd\""}) QVERIFY2(text.find(key) == std::string::npos, key);
    QVERIFY(text.find(path("run").toStdString()) == std::string::npos);  // folder names only, never full paths
}

void TestRealValidationDryCompare::unreportedRequestIsMissing() {
    // planted: the last result of the wire log reports no usage
    const QString d = plantedRun("run-unreported", [](Json&) {}, [](const QString& log) {
        QStringList lines = log.split('\n');
        for (qsizetype i = lines.size() - 1; i >= 0; --i)
            if (lines[i].contains("\"event\":\"result\"")) {
                lines[i].replace("\"usage_reported\":true", "\"usage_reported\":false");
                break;
            }
        return lines.join('\n');
    });
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", d}), 0);
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", d, "--out", path("unreported.json")}), 0);
    const Json c = readJson(path("unreported.json"));
    int missing = 0;
    for (const auto& r : c["roles"].asArray())
        for (const auto& q : r["requests"].asArray())
            if (q["mark"].asString() == "missing") {
                ++missing;
                QCOMPARE(QString::fromStdString(q["input_tokens"].asString()), QString("missing"));
                QCOMPARE(QString::fromStdString(q["output_tokens"].asString()), QString("missing"));
            }
    QCOMPARE(missing, 1);
    std::int64_t reportedMissing = 0;
    for (const auto& s : c["stages"].asArray()) reportedMissing += s["reported_total"]["requests_missing"].asInt();
    QCOMPARE(reportedMissing, std::int64_t(1));
    for (const auto& s : c["stages"].asArray()) {  // the stage of the missing request is neither within nor over
        const bool some = s["reported_total"]["requests_missing"].asInt() > 0;
        QVERIFY2(some ? s["within"].asString() == "missing" : s["within"].isBool() && s["within"].asBool(false), s.dump().c_str());
    }
}

void TestRealValidationDryCompare::otherSeedRefused() {
    const QString d = plantedRun("run-seed", [](Json& r) { r.mutObject()["seed"] = Json(std::int64_t(8)); });
    refused(d, 7, "real.compare_mismatch");
}

void TestRealValidationDryCompare::nonMockRunRefused() {
    const QString d = plantedRun("run-real", [](Json& r) {
        r.mutObject()["mock"] = Json(false);
        r.mutObject().erase("mock_adapter_calls");
    });
    refused(d, 7, "real.compare_not_mock");
}

void TestRealValidationDryCompare::readAndUsageRefusals() {
    QCOMPARE(run({"dry-compare", "--dry", path("no-such-folder"), "--run", path("run")}), 3);
    QCOMPARE(run({"dry-compare", "--run", path("run")}), 2);
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", path("run"), "--key-file", keyFile_}), 2);  // strict row
}

void TestRealValidationDryCompare::overRequestIsOver() {
    // planted: the last result reports one output token more than its limit
    std::string role;
    const QString d = plantedRun("run-over", [](Json&) {}, [&](const QString& log) {
        QStringList lines = log.split('\n');
        for (qsizetype i = lines.size() - 1; i >= 0; --i) {
            auto j = Json::parse(lines[i].trimmed().toStdString());
            if (!j.ok() || j.value()["event"].asString() != "result") continue;
            Json w = j.value();
            role = w["role"].asString();
            w["output_tokens"] = std::int64_t(role == "plan" ? 16001 : 4097);
            lines[i] = QString::fromStdString(w.dump());
            break;
        }
        return lines.join('\n');
    });
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", d, "--out", path("over.json")}), 0);
    const Json c = readJson(path("over.json"));
    int over = 0;
    for (const auto& r : c["roles"].asArray())
        for (const auto& q : r["requests"].asArray()) over += q["mark"].asString() == "over" ? 1 : 0;
    QCOMPARE(over, 1);
    const Json s = stageOf(c, role == "plan");
    QVERIFY2(s["within"].isBool() && !s["within"].asBool(true), s.dump().c_str());
}

void TestRealValidationDryCompare::requestBeyondTheCountIsOver() {
    // planted: seven more small role results; the stage holds six requests
    qsizetype before = 0;
    const QString d = plantedRun("run-beyond", [](Json&) {}, [&](const QString& log) {
        for (const auto& w : results(QDir(path("run")).filePath("wire.jsonl"))) before += w["role"].asString() != "plan" ? 1 : 0;
        QString more = log.endsWith('\n') ? log : log + '\n';
        for (int i = 0; i < 7; ++i)
            more += QStringLiteral("{\"event\":\"result\",\"role\":\"extra\",\"usage_reported\":true,\"input_tokens\":1,\"output_tokens\":1}\n");
        return more;
    });
    QCOMPARE(run({"dry-compare", "--dry", path("dry"), "--run", d, "--out", path("beyond.json")}), 0);
    const Json c = readJson(path("beyond.json"));
    int seen = 0;
    for (const auto& r : c["roles"].asArray())
        if (r["role"].asString() == "extra")
            for (const auto& q : r["requests"].asArray()) {
                QCOMPARE(QString::fromStdString(q["mark"].asString()), QString(q["n"].asInt() < 6 ? "within" : "over"));
                ++seen;
            }
    QCOMPARE(seen, 7);
    QVERIFY(before + 7 > 6);
    QVERIFY(!stageOf(c, false)["within"].asBool(true));
}

void TestRealValidationDryCompare::unreadableWireLineRefused() {
    const auto cut = [](const QString& log) { return QStringLiteral("{\"event\":\"result\",\"role\":\"pl\n") + log; };
    refused(plantedRun("run-cut", [](Json&) {}, cut), 3, "real.compare_read");
}

void TestRealValidationDryCompare::localDryRunNamesNoCharge() {
    QCOMPARE(run({"aisong", "--provider", "local", "--mock", "yes", "--out", path("dry-local"), "--dry-run", "yes", "--seed", "7"}), 0);
    const Json d = readJson(QDir(path("dry-local")).filePath("dry-run.json"));
    QCOMPARE(d["sent"].asInt(), std::int64_t(0));
    QCOMPARE(d["cells"].size(), std::size_t(2));
    for (const Json& c : d["cells"].asArray()) {  // no price is known: no reservation, and the reason is said
        QVERIFY2(c["bounds"]["total"]["reservation_micros"].isNull(), c.dump().c_str());
        QVERIFY2(!c["bounds"]["reservation_reason"].asString().empty(), c.dump().c_str());
        for (const auto& r : c["bounds"]["requests"].asArray()) QVERIFY(r["reservation_micros"].isNull() && r["input_tokens"].asInt() > 0);
    }
    const QString text = QString::fromStdString(d.dump()).toLower();
    for (const char* word : {"charged", "charges", "billed"}) QVERIFY2(!text.contains(QLatin1String(word)), word);
}

MG_QTEST_GUILESS_MAIN(test_real_validation_dry_compare, TestRealValidationDryCompare)
#include "test_real_validation_dry_compare.moc"
