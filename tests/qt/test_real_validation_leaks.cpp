// MG-1080 payload minimisation and leak checks of the real_validation developer tool, driven in process with MOCKS ONLY.
// Every planted value is fake and built by concatenation at run time; nothing is read from a key file, a credential
// store or a key environment variable, and no test opens a network connection (scripted adapters, temporary ledgers).
//   requests  the requests reaching the mock adapters (mock aisong with a planted brief, mock local fullsong, one wire
//             request with planted system text, user text and tool result) hold 0 secret, e-mail or path findings and no
//             user name, host name, OS version or absolute output folder
//   records   a mock adapter echoing planted values in failure messages, request ids and replies: every file of the
//             output folder and the captured console hold 0 findings
//   long      a 1 MB failure message is stored in at most 400 bytes with 0 findings in under 2 s; a 9 MB one is withheld
//   adapters  the adapters' failure-message scrub (offline formatting) leaves no planted value
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <cstdio>
#ifdef _WIN32
#include <io.h>
#else
#include <unistd.h>  // POSIX dup, dup2, fileno and close behind the Windows names used below
#define _dup dup
#define _dup2 dup2
#define _fileno fileno
#define _close close
#endif
#include <string>
#include <vector>

#include "../tools/real_validation.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/record_text.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/credentials.h"

using namespace mg;

namespace {
// Twelve planted values of five kinds (Anthropic-style key, GitHub token, AWS key id, e-mail, Windows path).
std::vector<std::string> planted() {
    const std::string sk = std::string("sk-") + "ant-", gh = std::string("gh") + "p_", ak = std::string("AK") + "IA";
    return {sk + "fake1080a" + std::string(40, 'A'),
            sk + "fake1080b" + std::string(40, 'B'),
            sk + "fake1080c" + std::string(40, 'C'),
            gh + std::string(36, 'G'),
            gh + "fake" + std::string(32, 'H'),
            ak + "FAKE1080EXAMPLE1",
            ak + "FAKE1080EXAMPLE2",
            std::string("planted.one") + "@" + "example.invalid",
            std::string("planted.two") + "@" + "example.invalid",
            std::string("planted.three") + "@" + "example.invalid",
            std::string("C:") + "\\Users\\plantedname\\Music\\secret-song.mgproj",
            std::string("D:") + "\\Projects\\plantedname\\album\\track01.mid"};
}
std::string joined(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : sep) + x;
    return s;
}
std::string readAll(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll().toStdString() : std::string();
}
// Values of this machine that must never reach a request (read from the process environment, never written).
std::vector<std::string> machineValues(const QString& outDir) {
    std::vector<std::string> v;
    for (const char* k : {"USERNAME", "USER", "COMPUTERNAME", "HOSTNAME"}) {
        const QString x = qEnvironmentVariable(k);
        if (x.size() >= 4) v.push_back(x.toStdString());
    }
    const QString host = QSysInfo::machineHostName();
    if (host.size() >= 4) v.push_back(host.toStdString());
    v.push_back(QSysInfo::kernelVersion().toStdString());
    v.push_back(QDir::toNativeSeparators(outDir).toStdString());
    v.push_back(QDir::fromNativeSeparators(outDir).toStdString());
    return v;
}
// Redirects stdout and stderr of this process to a file while alive (the console capture of the records case).
class ConsoleCapture {
public:
    explicit ConsoleCapture(const QString& file) {
        std::fflush(stdout);
        std::fflush(stderr);
        out_ = _dup(1);
        err_ = _dup(2);
        f_ = std::fopen(file.toLocal8Bit().constData(), "wb");
        if (f_) {
            _dup2(_fileno(f_), 1);
            _dup2(_fileno(f_), 2);
        }
    }
    ~ConsoleCapture() {
        std::fflush(stdout);
        std::fflush(stderr);
        _dup2(out_, 1);
        _dup2(err_, 2);
        _close(out_);
        _close(err_);
        if (f_) std::fclose(f_);
    }

private:
    int out_ = -1, err_ = -1;
    std::FILE* f_ = nullptr;
};
}  // namespace

class TestRealValidationLeaks : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        QVERIFY(dir_.isValid());
        ai::clearSessionSecrets();
    }
    void requests();
    void records();
    void longText();
    void adapters();
    void fullsongBriefWithPlantedValues();

private:
    QTemporaryDir dir_;
    QString path(const QString& n) const { return dir_.filePath(n); }
    // MG-1080 T016 (FR-006, SC-002): the allow table. Only path findings can be accepted, each with a reason; an entry
    // matches when the finding's line holds the entry's text.
    struct Allowed {
        std::string pathText;
        std::string reason;
    };
    static std::string lineOf(const std::string& text, std::size_t line) {
        std::size_t start = 0;
        for (std::size_t n = 1; n < line && start != std::string::npos; ++n) {
            start = text.find('\n', start);
            if (start != std::string::npos) ++start;
        }
        if (start == std::string::npos) return {};
        const std::size_t end = text.find('\n', start);
        return text.substr(start, end == std::string::npos ? std::string::npos : end - start);
    }
    // Findings left after the allow table (a non-path finding is never accepted).
    static std::vector<ai::LeakFinding> unaccepted(const std::string& text, const std::vector<Allowed>& allow) {
        std::vector<ai::LeakFinding> left;
        for (const auto& f : ai::scanText(text, ai::sessionSecrets())) {
            bool ok = false;
            if (f.kind == "path") {
                const std::string l = lineOf(text, f.line);
                for (const auto& a : allow) ok = ok || (!a.pathText.empty() && !a.reason.empty() && l.find(a.pathText) != std::string::npos);
            }
            if (!ok) left.push_back(f);
        }
        return left;
    }
    // 0 findings (after the allow table) and no planted value in `text`.
    void expectClean(const std::string& text, const std::string& where, const std::vector<Allowed>& allow = {}) {
        const auto f = unaccepted(text, allow);
        QVERIFY2(f.empty(), (where + ": " + std::to_string(f.size()) + " finding(s), first kind " + (f.empty() ? "" : f.front().kind)).c_str());
        const auto values = planted();
        for (std::size_t i = 0; i < values.size(); ++i)
            QVERIFY2(text.find(values[i]) == std::string::npos, (where + ": planted value #" + std::to_string(i)).c_str());
    }
};

void TestRealValidationLeaks::requests() {
    const auto values = planted();
    QCOMPARE(values.size(), std::size_t(12));
    mgrv::testing::recordRequests(true);
    // Mock aisong (Claude, key-ring route on a temporary ledger, scripted adapter): the brief holds every planted value.
    const QString ai = path("req-aisong");
    mgrv::run({"real_validation", "aisong", "--out", ai, "--work", ai + "-work", "--provider", "claude", "--share", "research", "--key-ring-ledger",
               path("req-ledger.json"), "--mock", "yes", "--brief", QString::fromStdString("A bright pop song. " + joined(values, " "))});
    // Mock local fullsong over the scripted adapters (first window per track, no repairs). It takes no free-text input
    // (a fixed offline reference composition), so the planted values are registered as session secrets for its run and
    // must not reach any of its requests (T015).
    for (const auto& v : values) ai::registerSessionSecret(v);
    mgrv::run({"real_validation", "fullsong", "--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--windows", "first-window-per-track",
               "--repairs", "0", "--critique", "0", "--out", path("req-fs"), "--work", path("req-fs-work"), "--spend-file", path("req-fs.jsonl")});
    // One wire request whose system text, user text and tool result hold the planted values.
    const QString wireOut = path("req-wire");
    QCOMPARE(QString::fromStdString(mgrv::testing::wireSendEcho({"--mock", "yes", "--spend-file", path("req-wire.jsonl"), "--out", wireOut},
                                                                 "system " + values[0], "title " + values[7] + " track " + values[10],
                                                                 "{\"section\":\"" + joined(values, "\",\"x\":\"") + "\"}", {"", "req-1", "ok", "end_turn"})),
             QString("ok"));
    const auto recorded = mgrv::testing::recordedRequests();
    mgrv::testing::recordRequests(false);
    ai::clearSessionSecrets();
    QVERIFY2(recorded.size() >= 3, std::to_string(recorded.size()).c_str());
    const auto machine = machineValues(dir_.path());
    for (std::size_t i = 0; i < recorded.size(); ++i) {
        expectClean(recorded[i], "request " + std::to_string(i));
        for (const auto& m : machine) QVERIFY2(recorded[i].find(m) == std::string::npos, ("request " + std::to_string(i) + ": a machine value").c_str());
    }
}

void TestRealValidationLeaks::records() {
    const auto values = planted();
    const QString out = path("rec-out");
    const QString console = path("rec-console.txt");
    {
        ConsoleCapture cap(console);
        // A failure echoing planted values in its message and request id, then an answer echoing them in its reply.
        mgrv::testing::wireSendEcho({"--mock", "yes", "--spend-file", path("rec-1.jsonl"), "--out", out}, "system", "user", "{}",
                                    {"provider said " + joined(values, " "), values[3], "", "end_turn"});
        mgrv::testing::wireSendEcho({"--mock", "yes", "--spend-file", path("rec-2.jsonl"), "--out", out + "-2"}, "system", "user", "{}",
                                    {"", values[0], "reply " + joined(values, " "), "end_turn " + values[8]});
        std::printf("console line of the test (no provider text)\n");
    }
    int files = 0;
    for (const QString& root : {out, out + "-2", path("rec-1.jsonl"), path("rec-2.jsonl")}) {
        if (QFileInfo(root).isFile()) {
            ++files;
            expectClean(readAll(root), root.toStdString());
            continue;
        }
        for (QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
            const QString f = it.next();
            ++files;
            expectClean(readAll(f), f.toStdString());
        }
    }
    QVERIFY(files >= 3);
    // The allow table of the console scan: the run's own output folder only (SC-002).
    const std::vector<Allowed> allow = {{QDir::toNativeSeparators(dir_.path()).toStdString(), "the test run's own temporary output folder"},
                                        {QDir::fromNativeSeparators(dir_.path()).toStdString(), "the same folder with forward slashes"}};
    expectClean(readAll(console), "console", allow);
    // The table accepts a path finding on an output-folder line and nothing else: a secret on that line, or another path,
    // stays a finding.
    const std::string folderLine = "wrote " + QDir::toNativeSeparators(dir_.path()).toStdString() + "\\result.json\n";
    QVERIFY(unaccepted(folderLine, allow).empty());
    QVERIFY(!unaccepted(folderLine + "key " + values[0] + "\n", allow).empty());
    QVERIFY(!unaccepted("wrote " + values[10] + "\n", allow).empty());
}

void TestRealValidationLeaks::longText() {
    const auto values = planted();
    std::string big(1 << 20, 'x');
    big.replace(0, values[0].size(), values[0]);
    big.replace(big.size() / 2, values[7].size(), values[7]);
    big.replace(big.size() - values[10].size(), values[10].size(), values[10]);
    QElapsedTimer t;
    t.start();
    const std::string stored = ai::boundedRedacted(big, ai::kRecordMessageBytes);
    const qint64 ms = t.elapsed();
    std::printf("1 MB failure message bounded in %lld ms\n", static_cast<long long>(ms));
    QVERIFY(stored.size() <= ai::kRecordMessageBytes);
    QVERIFY(ms < 2000);
    expectClean(stored, "bounded 1 MB");
    // Through the wire record: the stored failure message is bounded and clean.
    const QString out = path("long-out");
    mgrv::testing::wireSendEcho({"--mock", "yes", "--spend-file", path("long.jsonl"), "--out", out}, "system", "user", "{}", {big, "req-long", "", "end_turn"});
    for (QDirIterator it(out, QDir::Files); it.hasNext();) {
        const QString f = it.next();
        const std::string text = readAll(f);
        expectClean(text, f.toStdString());
        for (const auto& line : QString::fromStdString(text).split('\n', Qt::SkipEmptyParts)) {
            auto j = Json::parse(line.toStdString());
            if (j.ok() && j.value()["failure_message"].isString()) QVERIFY(j.value()["failure_message"].asString().size() <= ai::kRecordMessageBytes);
        }
    }
    // 9 MB: over the scanner's bound, withheld whole (the marker, never the text).
    std::string huge(9u << 20, 'y');
    huge.replace(huge.size() / 2, values[1].size(), values[1]);
    const std::string withheld = ai::boundedRedacted(huge, ai::kRecordTextBytes);
    QVERIFY(withheld.size() <= ai::kRecordTextBytes);
    QVERIFY(withheld.find(values[1]) == std::string::npos);
    QVERIFY(withheld.find(std::string(64, 'y')) == std::string::npos);  // the marker, not a cut of the text
    // Through the wire record: withheld, and the record says so.
    const QString hugeOut = path("huge-out");
    mgrv::testing::wireSendEcho({"--mock", "yes", "--spend-file", path("huge.jsonl"), "--out", hugeOut}, "system", "user", "{}", {huge, "req-huge", "", "end_turn"});
    bool sawWithheld = false;
    for (const auto& line : QString::fromStdString(readAll(QDir(hugeOut).filePath("wire.jsonl"))).split(QChar('\n'), Qt::SkipEmptyParts)) {
        auto j = Json::parse(line.toStdString());
        if (j.ok() && j.value()["failure_message_withheld"].asBool()) {
            sawWithheld = true;
            QVERIFY(j.value()["failure_message"].asString().find(values[1]) == std::string::npos);
        }
    }
    QVERIFY(sawWithheld);
}

void TestRealValidationLeaks::adapters() {
    // The Claude and compatible adapters keep a failure message through scrubFailureMessage: the key given, key-like
    // tokens, then paths, e-mails and session secrets. Offline formatting only.
    const auto values = planted();
    const std::string key = std::string("sk-") + "ant-" + "adapterkey1080" + std::string(30, 'K');
    const std::string m = "HTTP 400 invalid_request_error: key " + key + " " + joined(values, " ");
    const std::string s = qt::scrubFailureMessage(m, {QString::fromStdString(key)});
    QVERIFY(s.find(key) == std::string::npos);
    expectClean(s, "scrubbed failure message");
    QVERIFY(s.find("HTTP 400") != std::string::npos);  // the readable part stays
}

// SC-001: the full song written from a brief file whose text and title hold every planted value. The brief's text is quoted
// in every window request, so without the redaction in the wire guard the values would leave the computer.
void TestRealValidationLeaks::fullsongBriefWithPlantedValues() {
    const auto values = planted();
    const std::string marker = "A bright pop song for the leak check.";
    Json brief = Json::object();
    brief["schema"] = "mg.fullsong.brief/1";
    brief["prompt"] = marker + " " + joined(values, " ");
    brief["title"] = values[7] + " " + values[10];
    const QByteArray bytes = QByteArray::fromStdString(brief.dump());
    const QString file = path("brief-1080.json");
    {
        QFile f(file);
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size());
    }
    ai::clearSessionSecrets();  // the values are found by their form alone
    mgrv::testing::recordRequests(true);
    mgrv::run({"real_validation", "fullsong", "--provider", "local", "--model", "fake-local-model", "--mock", "yes", "--windows", "first-window-per-track",
               "--repairs", "0", "--critique", "0", "--out", path("brief-fs"), "--work", path("brief-fs-work"), "--spend-file", path("brief-fs.jsonl"),
               "--brief-file", file, "--brief-sha256", QString::fromLatin1(QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex()),
               "--brief-id", "leaks", "--seed", "7"});
    const auto recorded = mgrv::testing::recordedRequests();
    mgrv::testing::recordRequests(false);
    std::size_t quoted = 0;
    const auto machine = machineValues(dir_.path());
    for (std::size_t i = 0; i < recorded.size(); ++i) {
        quoted += recorded[i].find(marker) != std::string::npos;
        expectClean(recorded[i], "request " + std::to_string(i));
        for (const auto& m : machine) QVERIFY2(recorded[i].find(m) == std::string::npos, ("request " + std::to_string(i) + ": a machine value").c_str());
    }
    QVERIFY2(quoted > 0, ("no request quotes the brief; requests: " + std::to_string(recorded.size())).c_str());
}

MG_QTEST_GUILESS_MAIN(test_real_validation_leaks, TestRealValidationLeaks)
#include "test_real_validation_leaks.moc"
