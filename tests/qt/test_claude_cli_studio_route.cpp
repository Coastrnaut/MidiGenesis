// MG-3588 T013/T017: the studio's Claude Code CLI route end to end on the fake claude (every response a mock, never
// evidence, never a real call): opt-in and announcement, consent per project (version + model), the guard at Send and
// before the start, the personal cap, the durable proof budget across restarts, the call record (names and hashes only),
// the raw reply kept in the project's provider folder, refusals that start nothing, cancel after start counts, and no
// resend or fallback. MG-4374: a send without the window is refused too when the consent was given to another text.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QScopeGuard>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSysInfo>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <thread>

#include "claude_cli_test_util.h"
#include "midigenesis/ai/call_identity.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/proof_budget.h"
#include "midigenesis/ai/record_text.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/paid_work_gate.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/workspace/consent_store.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::test::cli;

namespace {

constexpr std::int64_t kT0 = 1800000000;

std::string sha(const std::string& s) {
    return QCryptographicHash::hash(QByteArray::fromStdString(s), QCryptographicHash::Sha256).toHex().toStdString();
}

struct Rig {
    QTemporaryDir tmp;
    std::int64_t t = kT0;
    std::unique_ptr<CliStudioRoute> route;
    bool sharesUsage = false;  // the usage record lies in tmp, for the fake program too
    QString record() const { return tmp.filePath("fake-record.json"); }
    QString project() const { return tmp.filePath("project"); }

    CliProgram program(const char* fixtureName = "success.jsonl", const char* mode = "replay", bool fake = true) const {
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = fake;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", record().toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", fixture(fixtureName).toStdString()},
                      {"FAKE_CLAUDE_MODE", mode}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        return p;
    }
    void open(bool chosen = true, const char* fixtureName = "success.jsonl", const char* mode = "replay", bool fake = true) {
        route = std::make_unique<CliStudioRoute>(tmp.filePath("settings/cli-route.json"), tmp.filePath("data"));
        route->setClock([this] { return t; });
        if (sharesUsage) route->setUsageShareFolder(tmp.path());
        QVERIFY(route->load().ok());
        if (chosen && !route->state().chosen) QVERIFY(route->choose(true).ok());
        if (route->state().settings.model.empty()) {  // no model id is built into the product: the person enters it
            auto s = route->state().settings;
            s.model = "claude-opus-5-5";
            QVERIFY(route->setSettings(s).ok());
        }
        route->setProgram(program(fixtureName, mode, fake));
    }
    UsageReading reading(double five = 40, double week = 30) { return UsageReading{five, week, t, "entered"}; }
    CliSendPreview prepare(const std::string& user = "make the chorus brighter", const std::string& system = "You edit songs.") {
        auto p = route->prepare("proj-1", project(), "section_edit", system, user, mg::ai::SongContent::noSong());
        if (!p) qWarning("prepare: %s", p.error().code.c_str());
        return p.ok() ? p.value() : CliSendPreview{};
    }
};

// True when some string inside the JSON value equals `text`.
bool holdsString(const QJsonValue& v, const QString& text) {
    if (v.isString()) return v.toString() == text;
    if (v.isArray()) {
        for (const auto& e : v.toArray())
            if (holdsString(e, text)) return true;
    }
    if (v.isObject()) {
        for (const auto& e : v.toObject())
            if (holdsString(e, text)) return true;
    }
    return false;
}

}  // namespace

class TestClaudeCliStudioRoute : public QObject {
    Q_OBJECT
    const ConsentGiven consentGiven_;  // MG-4672: for the readings on the test's own thread
private slots:
    // MG-4116 US1: a help that does not list a required flag refuses at Prepare (before the preview and consent) and at
    // Send; the stand-in is never asked to send (no record is written; --help writes none).
    void missingRequiredFlagRefusesPrepareAndSend() {
        Rig r;
        r.open();
        const auto p = r.prepare();  // the full help: prepared
        QVERIFY(!p.projectId.empty());
        CliProgram lacking = r.program();
        lacking.extraEnv["FAKE_CLAUDE_HELP"] = "no_flag:--no-session-persistence";
        r.route->setProgram(lacking);
        auto q = r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "make the chorus brighter", mg::ai::SongContent::noSong());
        QVERIFY(!q.ok());
        QCOMPARE(QString::fromStdString(q.error().code), QString("cli.flags_missing"));
        QVERIFY2(QString::fromStdString(q.error().message).contains("--no-session-persistence"), q.error().message.c_str());
        const auto out = r.route->send(p, r.reading(10, 20));
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.flags_missing"));
        QVERIFY(!QFile::exists(r.record()));
    }
    // MG-4816: every start of Claude Code gets a private folder: --version, --help, the usage report and the send. Planted
    // faults: 4816-question-in-own-folder, 4816-usage-in-own-folder.
    void everyStartGetsAPrivateFolder() {
        Rig r;
        r.open();
        CliProgram p = r.program();
        const QString list = r.tmp.filePath("folders.txt");
        p.extraEnv["FAKE_CLAUDE_FOLDERS"] = list.toStdString();
        p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        p.helpProbed = true;
        p.support.programSha256 = "another file";  // as after an update of Claude Code: version and help are asked again
        QVERIFY(!CliStudioRoute::confirmProgram(p, false));
        r.route->setProgram(p);
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto usage = r.route->readUsage();
        QVERIFY2(usage.ok(), usage.ok() ? "" : usage.error().code.c_str());
        const auto out = r.route->send(r.prepare(), r.reading(10, 20));
        QVERIFY2(out.started, out.decision.code.c_str());
        QStringList asked;
        for (const QString& line : QString::fromUtf8(readAll(list)).split('\n', Qt::SkipEmptyParts)) {
            asked << line.section('\t', 0, 0);
            const QString problem = folderProblem(line.section('\t', 1));
            QVERIFY2(problem.isEmpty(), qPrintable(asked.last() + ": " + problem));
        }
        for (const char* kind : {"version", "help", "usage", "send"}) QVERIFY2(asked.contains(kind), kind);
    }
    // MG-4116 (lead ruling 2026-12-23): an unreadable help is read once more; a stored help of the same program file and
    // version confirms the flags; with neither, the send is refused naming the flags that could not be confirmed.
    void unreadableHelpIsReadAgainThenStoredHelpConfirms() {
        Rig r;
        r.open();
        const QString store = r.tmp.filePath("help-store");
        CliProgram failing = r.program();
        failing.helpStoreDir = store;
        failing.extraEnv["FAKE_CLAUDE_HELP"] = "fail";
        r.route->setProgram(failing);  // no stored help yet: refused, the flags named
        auto q = r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "hi", mg::ai::SongContent::noSong());
        QVERIFY(!q.ok());
        QVERIFY2(QString::fromStdString(q.error().message).contains("could not be confirmed") &&
                     QString::fromStdString(q.error().message).contains("--strict-mcp-config"),
                 q.error().message.c_str());
        CliProgram once = r.program();  // fails once, answers the second time
        once.extraEnv["FAKE_CLAUDE_HELP"] = "fail_once:" + r.tmp.filePath("failed-once").toStdString();
        r.route->setProgram(once);
        QVERIFY(r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "hi", mg::ai::SongContent::noSong()).ok());
        CliProgram good = r.program();  // a full read stores the help of this file and version
        good.helpStoreDir = store;
        r.route->setProgram(good);
        QVERIFY(r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "hi", mg::ai::SongContent::noSong()).ok());
        QVERIFY(!QDir(store).entryList(QDir::Files).isEmpty());
        r.route->setProgram(failing);  // unreadable twice now, but the stored help confirms it
        QVERIFY(r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "hi", mg::ai::SongContent::noSong()).ok());
        CliProgram otherVersion = failing;  // a stored help of another version is not used
        otherVersion.cliVersion = "0.0.1-fake (Claude Code fake)";
        r.route->setProgram(otherVersion);
        QVERIFY(!r.route->prepare("proj-1", r.project(), "section_edit", "You edit songs.", "hi", mg::ai::SongContent::noSong()).ok());
        QVERIFY(!QFile::exists(r.record()));
    }
    // MG-4116 T023: the stored help belongs to one program file. The same path with other bytes is another program, although
    // it names the same version: its unreadable help is not confirmed by the old file's.
    void storedHelpOfAnotherFileIsNotUsed() {
        Rig r;
        r.open();
        const QString copy = r.tmp.filePath("claude-copy.exe");
        QVERIFY(QFile::copy(fakeProgram(), copy));
        (void)QFile(copy).setPermissions(QFile(copy).permissions() | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        CliProgram p = r.program();
        p.program = copy;
        p.helpStoreDir = r.tmp.filePath("help-store");
        r.route->setProgram(p);
        QVERIFY(r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong()).ok());  // read in full and stored
        CliProgram failing = p;
        failing.extraEnv["FAKE_CLAUDE_HELP"] = "fail";
        r.route->setProgram(failing);
        QVERIFY(r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong()).ok());  // the same file: the stored help confirms it
        QFile f(copy);
        QVERIFY(f.open(QIODevice::Append) && f.write("updated") == 7);
        f.close();
        const auto q = r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong());
        QVERIFY(!q.ok());
        QCOMPARE(QString::fromStdString(q.error().code), QString("cli.flags_missing"));
        QVERIFY(!QFile::exists(r.record()));
    }
    // MG-4116: a help that prints nothing or never ends is no answer; the refusal names the reason and the flags.
    void silentOrEndlessHelpRefuses() {
        for (const auto& [mode, reason] : {std::pair<const char*, const char*>{"empty", "printed nothing"}, {"hang", "did not end within"}}) {
            Rig r;
            r.open();
            CliProgram p = r.program();
            p.extraEnv["FAKE_CLAUDE_HELP"] = mode;
            if (std::string(mode) == "hang") p.questionMs = 1500;
            r.route->setProgram(p);
            const auto q = r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong());
            QVERIFY(!q.ok());
            QCOMPARE(QString::fromStdString(q.error().code), QString("cli.flags_missing"));
            const QString said = QString::fromStdString(q.error().message);
            QVERIFY2(said.contains(reason) && said.contains("--no-session-persistence"), qPrintable(said));
            QVERIFY(!QFile::exists(r.record()));
        }
    }
    // MG-4116: a launcher script stays the same file when the program behind it is updated; its version tells the change.
    void launcherScriptIsAskedAgainWhenItsVersionChanges() {
        Rig r;
        r.open();
        // A planted stand-in written here: it only prints two text files, and carries the marker after its last line.
        const QByteArray marker = QByteArray::fromStdString(ai::plantedStandInMarker());
        const QString version = r.tmp.filePath("version.txt"), help = r.tmp.filePath("help.txt");
        const auto put = [](const QString& path, const QByteArray& text) {
            QFile f(path);
            return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text) == text.size();
        };
        const QByteArray full = runFake({"--help"}, QProcessEnvironment::systemEnvironment(), {}).out;
        QVERIFY(full.contains("--strict-mcp-config") && put(version, "1.0.0 (Claude Code)\n") && put(help, full));
#ifdef _WIN32
        const QString script = r.tmp.filePath("claude.cmd");
        QVERIFY(put(script, "@echo off\r\nif \"%1\"==\"--help\" type \"%~dp0help.txt\"\r\nif \"%1\"==\"--version\" type \"%~dp0version.txt\"\r\nexit /b 0\r\n" + marker + "\r\n"));
#else
        const QString script = r.tmp.filePath("claude");
        QVERIFY(put(script, "#!/bin/sh\nd=$(dirname \"$0\")\n[ \"$1\" = --help ] && cat \"$d/help.txt\"\n[ \"$1\" = --version ] && cat \"$d/version.txt\"\nexit 0\n" + marker + "\n"));
        QVERIFY(QFile(script).setPermissions(QFile(script).permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser));
#endif
        CliProgram p;
        p.program = script;
        p.cliVersion = "1.0.0";
        p.fake = true;  // no stored help
        QVERIFY(!CliStudioRoute::confirmProgram(p, false));
        QByteArray lacking = full;
        lacking.replace("--strict-mcp-config", "--other-flag");
        QVERIFY(put(version, "2.0.0 (Claude Code)\n") && put(help, lacking));
        const auto refusal = CliStudioRoute::confirmProgram(p, false);
        QVERIFY(refusal);
        QCOMPARE(QString::fromStdString(refusal->code), QString("cli.flags_missing"));
        QVERIFY(QString::fromStdString(refusal->message).contains("--strict-mcp-config"));
        QCOMPARE(QString::fromStdString(p.cliVersion), QString("2.0.0"));
    }
    // MG-3592 SC-003 (reader L1): a secret term registered between Prepare and Send changes the bytes the invoker would
    // write; the hash of those bytes differs from the preview's, so the send is refused before the start.
    void transmittedBytesDifferFromPreviewRefused() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare("make the zorblaxquux chorus brighter");
        const QByteArray saved = qgetenv("COMPUTERNAME");
        qputenv("COMPUTERNAME", "zorblaxquux");  // now a personal term the privacy filter replaces
        const auto out = r.route->send(p, r.reading(10, 20));
        if (saved.isNull()) qunsetenv("COMPUTERNAME");
        else qputenv("COMPUTERNAME", saved);
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.preview_mismatch"));
        QVERIFY(!out.started);
        QVERIFY(!QFileInfo::exists(r.record()));  // the program never ran
        QVERIFY(readAll(QDir(CliStudioRoute::providerFolder(r.project())).filePath("refusals.jsonl")).contains("cli.preview_mismatch"));
        // unchanged environment: the same preview sends, and the call record's sent hash equals the preview's
        const auto ok = r.route->send(p, r.reading(10, 20));
        QVERIFY2(ok.started, ok.decision.code.c_str());
        QCOMPARE(ok.callRecord["sent_sha256"].asString(), p.outboundSha256);
    }
    void optInAndAnnouncement() {
        Rig r;
        r.open(false);
        QVERIFY(!r.route->state().chosen);  // never chosen by itself, even with the program present
        QVERIFY(r.route->announcement().isEmpty());
        auto p = r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong());
        QVERIFY(!p.ok());
        QCOMPARE(QString::fromStdString(p.error().code), QString("route.not_chosen"));
        {  // without an entered model id nothing is prepared
            CliStudioRoute bare(r.tmp.filePath("bare/cli-route.json"), r.tmp.filePath("bare-data"));
            QVERIFY(bare.choose(true).ok());
            bare.setProgram(r.program());
            auto q = bare.prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong());
            QVERIFY(!q.ok());
            QCOMPARE(QString::fromStdString(q.error().code), QString("cli.model_missing"));
        }
        QVERIFY(r.route->choose(true).ok());
        QCOMPARE(r.route->announcement(), QString("Claude Code (subscription) 0.0.0-fake (Claude Code fake)"));
        r.route->setProgram(std::nullopt);
        QCOMPARE(r.route->announcement(), QString::fromUtf8(kCliNotConnectedText));
        auto q = r.route->prepare("proj-1", r.project(), "ask", "", "hi", mg::ai::SongContent::noSong());
        QCOMPARE(QString::fromStdString(q.error().code), QString("cli.not_connected"));
        QVERIFY(!QFileInfo::exists(r.record()));
    }
    void consentPerProjectVersionAndModel() {
        Rig r;
        r.open();
        const auto p = r.prepare();
        auto out = r.route->send(p, r.reading());
        QCOMPARE(QString::fromStdString(out.decision.code), QString("consent.required"));
        QVERIFY(!out.started);
        QVERIFY(!QFileInfo::exists(r.record()));
        QVERIFY(r.route->recordConsent("proj-1").ok());
        QVERIFY(r.route->hasConsent("proj-1"));
        QVERIFY(!r.route->hasConsent("proj-2"));
        // Another CLI version asks again.
        CliProgram other = r.program();
        other.cliVersion = "9.9.9 (other)";
        r.route->setProgram(other);
        QVERIFY(!r.route->hasConsent("proj-1"));
        r.route->setProgram(r.program());
        // Another model asks again.
        auto s = r.route->state().settings;
        s.model = "claude-sonnet-5";
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(!r.route->hasConsent("proj-1"));
        s.model = "claude-opus-5-5";
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(r.route->hasConsent("proj-1"));
        QVERIFY(r.route->withdrawAllConsent().ok());
        QVERIFY(!r.route->hasConsent("proj-1"));
        const QString wording = CliStudioRoute::consentWording("1.2.3", "claude-opus-5-5");
        QVERIFY(wording.contains("Claude Code (subscription)") && wording.contains("1.2.3") && wording.contains("stops at 100% of the week") &&
                !wording.contains("79%") &&
                wording.contains("95%") && wording.contains("leaves this computer"));
    }
    // MG-4440: the consent goes with the stored song, once, under the same conditions; a withdrawn one doesn't go. Planted fault: it is copied.
    void consentGoesWithTheStoredSong() {
        Rig r;
        r.open();
        const QString file = r.tmp.filePath("settings/cli-route.json");
        QVERIFY(r.route->recordConsent("window").ok());
        const Json yes = readJson(file)["consents"]["window"];
        QVERIFY(r.route->moveConsent("window", "stored").ok());
        QVERIFY(r.route->hasConsent("stored") && !r.route->hasConsent("window"));
        QCOMPARE(QString::fromStdString(readJson(file)["consents"]["stored"].dump()), QString::fromStdString(yes.dump()));
        QVERIFY(!readJson(file)["consents"].contains("window"));
        QVERIFY(r.route->moveConsent("window", "second").ok());
        QVERIFY(!r.route->hasConsent("second"));
        auto s = r.route->state().settings;
        const std::string model = std::exchange(s.model, "claude-sonnet-5");
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(!r.route->hasConsent("stored"));
        s.model = model;
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(r.route->hasConsent("stored"));
        QVERIFY(r.route->withdrawAllConsent().ok());
        QVERIFY(r.route->moveConsent("stored", "third").ok());
        QVERIFY(!r.route->hasConsent("third"));
    }
    // MG-4440 A5: the consent can't be moved or stored. Neither the window's next song nor the stored song counts as allowed, also when the
    // file is back with the old entry in it; a new yes counts.
    void consentThatCannotMoveIsForgotten() {
        for (const bool unreadable : {false, true}) {
            Rig r;
            r.open();
            const QString file = r.tmp.filePath("settings/cli-route.json");
            QVERIFY(r.route->recordConsent("window").ok());
            QFile f(file);
            QVERIFY(f.open(QIODevice::ReadOnly));
            const QByteArray before = f.readAll();
            f.close();
            const auto put = [&f](const QByteArray& bytes) { return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size() && (f.close(), true); };
            const auto writable = f.permissions();
            if (unreadable) QVERIFY(put("{"));
            else QVERIFY(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::ReadUser));
            QVERIFY(!r.route->moveConsent("window", "stored").ok());
            const auto asks = [&r] {
                const auto p = r.route->prepare("window", r.project(), "section_edit", "You edit songs.", "make the chorus brighter", mg::ai::SongContent::noSong());
                return p.ok() && r.route->check(p.value(), r.reading()).code == "consent.required";
            };
            QVERIFY(!r.route->hasConsent("window") && !r.route->hasConsent("stored"));
            if (!unreadable) QVERIFY(asks());
            QVERIFY(f.setPermissions(writable));
            if (unreadable) QVERIFY(put(before));
            QVERIFY(r.route->load().ok());
            QVERIFY(readJson(file)["consents"].contains("window"));  // the old entry is in the file, and doesn't count
            QVERIFY(!r.route->hasConsent("window") && !r.route->hasConsent("stored") && r.route->countConsents() == 0);
            QVERIFY(asks());
            QVERIFY(r.route->recordConsent("window").ok());
            QVERIFY(r.route->hasConsent("window") && !asks());
        }
    }
    // MG-4440: a consent that isn't moved leaves its withdrawal number. Song A's yes was taken back by the command, which doesn't touch the
    // settings file; the window's later yes knows that withdrawal. Then the record of withdrawals is lost, and the window's song is stored:
    // A still asks, also after a restart. Planted fault: the window's entry is erased.
    void unmovedConsentKeepsItsNumber() {
        Rig r;
        r.open();
        const QString file = r.tmp.filePath("settings/cli-route.json");
        QVERIFY(r.route->recordConsent("song-a").ok());
        QVERIFY(ws::ConsentStoreFile(r.route->consentPlace()).withdraw(ws::Withdrawal::all("cli")).stored.ok());
        QVERIFY(r.route->recordConsent("window").ok());
        QCOMPARE(readJson(file)["consents"]["window"]["after"].asInt(0), std::int64_t{1});
        QVERIFY(QDir(r.tmp.filePath("settings/consent-withdrawals")).removeRecursively());
        QVERIFY(r.route->moveConsent("window", "stored").ok());
        QCOMPARE(readJson(file)["consents"]["window"]["after"].asInt(0), std::int64_t{1});
        QVERIFY(readJson(file)["consents"]["window"]["withdrawn"].asBool(false) && !readJson(file)["consents"].contains("stored"));
        CliStudioRoute restarted(file, r.tmp.filePath("data"));
        restarted.setClock([&r] { return r.t; });
        QVERIFY(restarted.load().ok());
        restarted.setProgram(r.program());
        for (const char* song : {"song-a", "window", "stored"}) QVERIFY2(!r.route->hasConsent(song) && !restarted.hasConsent(song), song);
    }
    // MG-4365 US1: two windows with the same settings file. What the second one withdraws holds in the first one, which has the
    // old consent in its memory and writes it back; a new yes in one window counts in both. Nothing is started.
    void openWindowObeysAWithdrawalMadeElsewhere() {
        for (const bool byCommand : {false, true}) {
            Rig r;
            r.open();
            QVERIFY(r.route->recordConsent("proj-1").ok());
            const auto p = r.prepare();
            const QString file = r.tmp.filePath("settings/cli-route.json");
            const auto window = [&] {
                auto w = std::make_unique<CliStudioRoute>(file, r.tmp.filePath("data"));
                w->setClock([&r] { return r.t; });
                if (w->load().ok()) w->setProgram(r.program());
                return w;
            };
            auto there = window();
            QVERIFY(there->hasConsent("proj-1"));
            if (byCommand) QVERIFY(ws::ConsentStoreFile(r.route->consentPlace()).withdraw(ws::Withdrawal::all("cli")).stored.ok());
            else QVERIFY(there->withdrawAllConsent().ok());
            QVERIFY(!r.route->hasConsent("proj-1"));
            const auto out = r.route->send(p, r.reading());
            QCOMPARE(QString::fromStdString(out.decision.code), QString("consent.required"));
            QVERIFY(!out.started && !QFileInfo::exists(r.record()));
            // The first window stores a setting, and with it the consents as the file has them (MG-4793). The command does not
            // touch this file, so there the entry still says "not withdrawn".
            auto s = r.route->state().settings;
            QVERIFY(r.route->setSettings(s).ok());
            QCOMPARE(readJson(file)["consents"]["proj-1"]["withdrawn"].asBool(byCommand), !byCommand);
            QVERIFY(!r.route->hasConsent("proj-1") && !there->hasConsent("proj-1") && !window()->hasConsent("proj-1"));
            // A new yes in the other window.
            QVERIFY(there->recordConsent("proj-1").ok());
            QCOMPARE(readJson(file)["consents"]["proj-1"]["after"].asInt(0), std::int64_t{1});
            QVERIFY(there->hasConsent("proj-1") && r.route->hasConsent("proj-1") && window()->hasConsent("proj-1"));
        }
    }
    // MG-4365 US1: a request that was sent and waits for its last look when the consent goes in another program: nothing is started
    // and nothing is counted.
    void withdrawalBeforeTheProgramStarts() {
        for (const bool withdrawn : {false, true}) {
            Rig r;
            r.open();
            QVERIFY(r.route->recordConsent("proj-1").ok());
            auto p = r.prepare();
            const auto before = r.route->state().personalCallsStarted;
            int looks = 0;
            p.lastCheck = [&] {
                ++looks;
                return withdrawn ? ws::ConsentStoreFile(r.route->consentPlace()).withdraw(ws::Withdrawal::all("cli")).stored : okStatus();
            };
            const auto out = r.route->send(p, r.reading());
            QCOMPARE(looks, 1);
            QCOMPARE(out.started, !withdrawn);
            QCOMPARE(QFileInfo::exists(r.record()), !withdrawn);
            QCOMPARE(r.route->state().personalCallsStarted, before + (withdrawn ? 0 : 1));
            if (withdrawn) QCOMPARE(QString::fromStdString(out.decision.code), QString("consent.required"));
        }
    }
    // MG-4365 US1: without a withdrawal the settings file has no new field and no folder is made. A withdrawal leaves
    // everything else in the file as it is.
    void consentFileIsAsBeforeWithoutAWithdrawal() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const QString file = r.tmp.filePath("settings/cli-route.json");
        const Json before = readJson(file);
        std::vector<std::string> names;
        const Json entry = before["consents"]["proj-1"];
        for (const auto& [k, v] : entry.asObject()) names.push_back(k);
        QCOMPARE(names, (std::vector<std::string>{"accepted_at", "cli_version", "model", "withdrawn", "wording_sha256"}));
        QVERIFY(!QFileInfo::exists(r.tmp.filePath("settings/consent-withdrawals")));
        const auto done = r.route->withdrawConsents();
        QVERIFY(done.stored.ok() && done.cleared.ok() && done.hadConsent);
        QVERIFY(QFileInfo::exists(r.tmp.filePath("settings/consent-withdrawals/000001.json")));
        Json after = readJson(file);
        QVERIFY(after["consents"]["proj-1"]["withdrawn"].asBool(false));
        after["consents"]["proj-1"]["withdrawn"] = false;
        // The settings log gets one line more, as before MG-4365.
        QVERIFY(after["settings_log"].asArray().size() == before["settings_log"].asArray().size() + 1);
        after["settings_log"] = before["settings_log"];
        QCOMPARE(after.dump(), before.dump());
    }
    // MG-4398: the whole text, letter by letter; the end is what the owner approved on 2026-12-23, the rest is unchanged.
    void consentWordingIsTheApprovedText() {
        QCOMPARE(CliStudioRoute::consentWording("1.2.3", "claude-opus-5-5"),
                 QString("Use Claude Code (subscription), version 1.2.3, model claude-opus-5-5, for this project. Each send runs Claude Code "
                         "on your Claude subscription: the text shown in the send preview (the instructions and your song text) leaves this "
                         "computer. Before every send you see that text, your five-hour and weekly usage and the calls left. The usage guard "
                         "pauses at your five-hour limit (95% unless you set it lower) and stops at 100% of the week. Nothing is sent without "
                         "your Send, nothing is resent, and no other AI is used in its place. MidiGenesis never reads Claude Code's sign-in. "
                         "MidiGenesis stores each answer as readable text in its own data folder on this computer; it stays there when you "
                         "delete the song. The song itself can also contain parts of an answer, such as the chart, even before you accept them."));
    }
    // MG-4374 US3: no way around the question. The entry of a second song, given to today's text, stays valid.
    void sendRefusesAConsentToAnotherText() {
        for (const bool missing : {false, true}) {
            Rig r;
            r.open();
            QVERIFY(r.route->recordConsent("proj-1").ok());
            QVERIFY(r.route->recordConsent("proj-2").ok());
            const QString file = r.tmp.filePath("settings/cli-route.json");
            Json j = readJson(file);
            QCOMPARE(j["consents"]["proj-1"]["wording_sha256"].asString().size(), std::size_t{64});
            if (missing) j["consents"]["proj-1"].mutObject().erase("wording_sha256");
            else j["consents"]["proj-1"]["wording_sha256"] = sha("an earlier consent text");
            {
                QFile f(file);
                QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
                f.write(QByteArray::fromStdString(j.dump()));
            }
            r.open();  // the next start of the studio
            QVERIFY(!r.route->hasConsent("proj-1"));
            QVERIFY(r.route->hasConsent("proj-2"));
            // T008: the guard itself gets no entry, so its own check names the consent, before the provider asks.
            const auto guard = r.route->check(r.prepare(), r.reading());
            QVERIFY(!guard.allow);
            QCOMPARE(QString::fromStdString(guard.code), QString("consent.required"));
            const auto out = r.route->send(r.prepare(), r.reading());
            QCOMPARE(QString::fromStdString(out.decision.code), QString("consent.required"));
            QVERIFY(!out.started);
            QCOMPARE(r.route->programStarts(), 0);
            QVERIFY(!QFileInfo::exists(r.record()));
        }
    }
    // MG-4707 FR-004: a call record that could not be written holds the next send (persistence.paused, Claude Code not
    // started) until it is written; the studio's paid-work check holds it too. Nothing is resent by itself.
    void unsavedCallRecordHoldsTheNextSend() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const QString folder = CliStudioRoute::providerFolder(r.project());
        QVERIFY(QDir().mkpath(folder + "/calls.jsonl"));  // a folder in the way: the record line cannot be appended
        r.t += 5;
        const auto first = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        QVERIFY2(first.started && first.response.ok, first.decision.code.c_str());
        QVERIFY(r.route->callRecordFailed());
        r.t += 5;
        const auto held = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        QCOMPARE(QString::fromStdString(held.decision.code), QString("persistence.paused"));
        const QString why = QString::fromStdString(held.decision.message);
        QVERIFY2(why.contains("call record could not be saved") && why.contains(QDir::toNativeSeparators(folder)) && why.contains("no restart is needed"),
                 qPrintable(why));
        QVERIFY(!held.started);
        QCOMPARE(r.route->programStarts(), 1);
        // The folder is fixed: the kept record is written first, then the send goes on.
        QVERIFY(QDir(folder + "/calls.jsonl").removeRecursively());
        r.t += 5;
        const auto next = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        QVERIFY2(next.started, next.decision.code.c_str());
        QVERIFY(!r.route->callRecordFailed());
        QCOMPARE(r.route->programStarts(), 2);
        QCOMPARE(readAll(folder + "/calls.jsonl").count('\n'), 2);
        // The studio says the song cannot be saved: refused before Claude Code starts.
        int owner = 0;
        mg::qt::setPaidWorkCheck([] { return std::optional<std::string>("Not sent: saving the song is failing (planted)."); }, &owner);
        r.t += 5;
        const auto paused = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        mg::qt::clearPaidWorkCheck(&owner);
        QCOMPARE(QString::fromStdString(paused.decision.code), QString("persistence.paused"));
        QCOMPARE(QString::fromStdString(paused.decision.message), QString("Not sent: saving the song is failing (planted)."));
        QCOMPARE(r.route->programStarts(), 2);
    }
    // MG-4707 T028 and ruling 369: the route's last look before the start asks the folder check too (a song with no
    // folder): refused, Claude Code not started; with a folder again the send goes on.
    void noFolderHoldsTheStart() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        int owner = 0;
        mg::qt::setPaidWorkCheck([] { return std::optional<std::string>(); }, &owner,
                                 [] { return std::optional<std::string>(mg::qt::kNoFolderPauseText); });
        r.t += 5;
        const auto held = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        mg::qt::clearPaidWorkCheck(&owner);
        QCOMPARE(QString::fromStdString(held.decision.code), QString("persistence.paused"));
        QVERIFY(QString::fromStdString(held.decision.message).contains("has no folder"));
        QVERIFY(!held.started);
        QCOMPARE(r.route->programStarts(), 0);
        r.t += 5;
        const auto next = r.route->send(r.prepare(), UsageReading{40, 30, r.t - 2, "entered"});
        QVERIFY2(next.started, next.decision.code.c_str());
        QCOMPARE(r.route->programStarts(), 1);
    }
    // Ruling 488: a send of the new-song window goes without a song folder, because its answer is kept beside the songs. When that place
    // can't be written, at Send or directly before the start, nothing starts or counts, and the sentence names the place.
    void newSongNeedsAPlaceForItsAnswer() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        int owner = 0;
        mg::qt::setPaidWorkCheck([] { return std::optional<std::string>(); }, &owner,
                                 [] { return std::optional<std::string>(mg::qt::kNoFolderPauseText); });
        const auto clear = qScopeGuard([&owner] { mg::qt::clearPaidWorkCheck(&owner); });
        const auto newSong = [&r] {
            r.t += 5;
            auto p = r.prepare();
            p.answerKeptBesideSongs = true;
            return p;
        };
        const auto now = [&r] { return UsageReading{40, 30, r.t, "entered"}; };
        const auto block = [&r] {  // a file where the project's folder should be
            (void)QDir(r.project()).removeRecursively();
            QFile f(r.project());
            return f.open(QIODevice::WriteOnly);
        };
        const auto namesThePlace = [&r](const CliSendOutcome& o) {
            const QString said = QString::fromStdString(o.decision.message);
            return !o.started && o.decision.code == "cli.answer_folder_unwritable" && !said.contains("Save the song") &&
                   said.contains(QDir::toNativeSeparators(CliStudioRoute::providerFolder(r.project()) + "/replies"));
        };
        QVERIFY(block());
        const auto atSend = r.route->send(newSong(), now());
        QVERIFY2(namesThePlace(atSend), atSend.decision.message.c_str());
        QVERIFY(QFile::remove(r.project()));
        auto late = newSong();
        late.lastCheck = [&block] { return block() ? okStatus() : Status::fail("test.block", "the place could not be blocked"); };
        const auto atStart = r.route->send(late, now());
        QVERIFY2(namesThePlace(atStart), atStart.decision.message.c_str());
        QCOMPARE(r.route->programStarts(), 0);
        QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(0));
        QVERIFY(QFile::remove(r.project()));
        const auto sent = r.route->send(newSong(), now());
        QVERIFY2(sent.started, sent.decision.message.c_str());
        QCOMPARE(r.route->programStarts(), 1);
        QVERIFY(QFileInfo::exists(sent.replyPath));  // the answer lies in that place
    }
    void allowedSendIsExactAndRecorded() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare("make the chorus brighter", "You edit songs.");
        QCOMPARE(QString::fromStdString(p.transmittedText()), QString("You edit songs.\n\nmake the chorus brighter"));
        QCOMPARE(p.outboundSha256, sha(p.transmittedText()));
        QVERIFY(!p.callsLeft.personal && !p.callsLeft.proof);  // no cap by default, no proof run
        r.t += 5;
        const auto reading = UsageReading{40, 30, r.t - 2, "entered"};
        const auto out = r.route->send(p, reading);
        QVERIFY2(out.started, out.decision.code.c_str());
        QVERIFY2(out.response.ok, out.response.failure.code.c_str());
        QVERIFY(out.response.isMock);
        QCOMPARE(out.callNumber, std::int64_t(1));
        QCOMPARE(r.route->programStarts(), 1);
        // The fake received the user text byte for byte on standard input.
        const Json fake = readJson(r.record());
        QCOMPARE(fake["stdin_sha256"].asString(), sha("make the chorus brighter"));
        // MG-4369 T021: the studio's start asks Claude Code for no repeat of its own; the record names it, not confirmed
        QCOMPARE(QString::fromStdString(fake["env"]["CLAUDE_CODE_MAX_RETRIES"].asString()), QString("0"));
        // The call record: every FR-009 field, names and hashes only.
        const Json& rec = out.callRecord;
        QCOMPARE(QString::fromStdString(rec["schema"].asString()), QString("mg.studio_cli_call/1"));
        QCOMPARE(rec["call_number"].asInt(), std::int64_t(1));
        QCOMPARE(QString::fromStdString(rec["project_id"].asString()), QString("proj-1"));
        QCOMPARE(QString::fromStdString(rec["cli_version"].asString()), QString("0.0.0-fake (Claude Code fake)"));
        QCOMPARE(QString::fromStdString(rec["auth_mode"].asString()), QString("subscription (no API-key variables set)"));
        QCOMPARE(QString::fromStdString(rec["model"].asString()), QString("claude-opus-5-5"));
        QVERIFY(rec.contains("effort"));
        QCOMPARE(rec["usage"]["five_hour_percent"].asDouble(), 40.0);
        QCOMPARE(rec["usage"]["weekly_percent"].asDouble(), 30.0);
        QCOMPARE(QString::fromStdString(rec["usage"]["source"].asString()), QString("entered"));
        QCOMPARE(rec["usage"]["age_seconds"].asInt(), std::int64_t(2));
        QCOMPARE(rec["outbound_sha256"].asString(), p.outboundSha256);
        QCOMPARE(rec["reply_sha256"].asString(), sha("Fake plan text for tests."));
        QCOMPARE(QString::fromStdString(rec["run_end"].asString()), QString("exited"));
        QVERIFY(rec["failure_code"].asString().empty());
        QVERIFY(rec["mock"].asBool());
        QCOMPARE(rec["repeats"]["limit_requested"].asInt(-1), std::int64_t(0));
        QVERIFY(rec["repeats"]["limit_confirmed"].isBool() && !rec["repeats"]["limit_confirmed"].asBool(true));
        QCOMPARE(rec["repeats"]["count"].asInt(-1), std::int64_t(0));
        bool sawPrint = false, sawSystemHash = false, sawBare = false;
        for (const auto& f : rec["flags"].asArray()) {
            sawPrint |= f.asString() == "-p" || f.asString() == "--print";
            sawSystemHash |= f.asString() == "sha256:" + sha("You edit songs.");
            sawBare |= f.asString() == "--bare";
        }
        QVERIFY(sawPrint && sawSystemHash && !sawBare);
        const std::string dumped = rec.dump();
        QVERIFY(dumped.find("You edit songs") == std::string::npos);
        QVERIFY(dumped.find("chorus brighter") == std::string::npos);
        QVERIFY(dumped.find("Fake plan text") == std::string::npos);
        // Saved with the project: one line in calls.jsonl, the raw reply in replies/ (outside the workspace database).
        const QString folder = CliStudioRoute::providerFolder(r.project());
        QCOMPARE(readAll(folder + "/calls.jsonl").count('\n'), 1);
        QCOMPARE(out.replyPath, folder + "/replies/call-1.txt");
        QCOMPARE(readAll(out.replyPath), QByteArray("Fake plan text for tests."));
        // The reading is invalid after the send started: the same reading is refused, nothing started.
        const auto again = r.route->send(p, reading);
        QCOMPARE(QString::fromStdString(again.decision.code), QString("cli.usage.unknown"));
        QCOMPARE(r.route->programStarts(), 1);
        // The counter persisted (studio restart).
        Rig* same = &r;
        CliStudioRoute reopened(same->tmp.filePath("settings/cli-route.json"), same->tmp.filePath("data"));
        QVERIFY(reopened.load().ok());
        QCOMPARE(reopened.state().personalCallsStarted, std::int64_t(1));
    }
    // MG-1228 T016: the route builds its own provider factory, so it gives it the call identity log itself. A send leaves
    // one record in <dataDir>/provider-calls.jsonl (model, max tokens, provider defaults, runtime unavailable with a reason;
    // no prompt or reply text, no path), written before the program starts; a log that cannot be written starts nothing.
    void sendLeavesOneCallIdentityRecord() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare("make the chorus brighter", "You edit songs.");
        r.t += 5;
        const auto out = r.route->send(p, UsageReading{40, 30, r.t - 2, "entered"});
        QVERIFY2(out.started && out.response.ok, out.response.failure.code.c_str());
        const QString logFile = r.tmp.filePath("data/provider-calls.jsonl");
        auto log = CallIdentityLog(std::filesystem::path(logFile.toStdU16String())).readAll();
        QVERIFY2(log.ok(), log.ok() ? "" : log.error().message.c_str());
        QCOMPARE(int(log->records.size()), 1);
        QVERIFY(log->badLines.empty());
        const CallIdentityRecord& rec = log->records.front();
        QCOMPARE(rec.call, std::int64_t(1));
        QCOMPARE(QString::fromStdString(rec.model), QString("claude-opus-5-5"));
        QVERIFY(!rec.providerKind.empty());
        QVERIFY(!rec.temperature.requested && !rec.topP.requested && !rec.topK.requested && !rec.seed.requested);
        QVERIFY(rec.maxTokens.requested && rec.maxTokens.value > 0);
        QVERIFY(!rec.weightsSha256.known && !rec.weightsSha256.reason.empty());
        QVERIFY(!rec.runtimeName.known && !rec.runtimeName.reason.empty());
        const QByteArray raw = readAll(logFile);
        QVERIFY(!raw.contains("chorus brighter") && !raw.contains("You edit songs") && !raw.contains("Fake plan text"));
        QVERIFY(!raw.contains(r.tmp.path().toUtf8()));
        // A log that cannot be written (a folder in its place) refuses the send before the program starts.
        Rig w;
        w.open();
        QVERIFY(w.route->recordConsent("proj-1").ok());
        QVERIFY(QDir().mkpath(w.tmp.filePath("data/provider-calls.jsonl")));
        const auto q = w.prepare();
        w.t += 5;
        const auto refused = w.route->send(q, UsageReading{40, 30, w.t - 2, "entered"});
        QVERIFY(!refused.response.ok);
        QCOMPARE(QString::fromStdString(refused.response.failure.code), QString("identity.write_failed"));
        QVERIFY2(refused.response.failure.message.find("in its Claude Code data folder") != std::string::npos, refused.response.failure.message.c_str());
        QCOMPARE(w.route->programStarts(), 0);  // the guard before the start never ran: nothing started or counted
    }
    // MG-4369 SC-001: the studio's call record, as the song's folder holds it, names both of Claude Code's own repeats with their
    // errors and statuses; a stream without one gives 0 and no line.
    void recordNamesClaudeCodesOwnRepeats() {
        for (const bool repeated : {true, false}) {
            Rig r;
            r.open(true, repeated ? "api_retry_two.jsonl" : "success.jsonl");
            QVERIFY(r.route->recordConsent("proj-1").ok());
            const auto out = r.route->send(r.prepare(), r.reading());
            QVERIFY2(out.started && out.response.ok, out.response.failure.code.c_str());
            QCOMPARE(r.route->programStarts(), 1);
            const auto stored = Json::parse(readAll(CliStudioRoute::providerFolder(r.project()) + "/calls.jsonl").trimmed().toStdString());
            QVERIFY(stored.ok());
            const Json& repeats = stored.value()["repeats"];
            QCOMPARE(repeats["count"].asInt(-1), std::int64_t(repeated ? 2 : 0));
            QCOMPARE(repeats["lines"].size(), std::size_t(repeated ? 2 : 0));
            if (!repeated) continue;
            const auto& lines = repeats["lines"].asArray();
            QCOMPARE(QString::fromStdString(lines[0]["error"].asString()), QString("unknown"));
            QVERIFY(lines[0].contains("status") && lines[0]["status"].isNull());
            QCOMPARE(QString::fromStdString(lines[1]["error"].asString()), QString("rate_limit"));
            QCOMPARE(lines[1]["status"].asInt(), std::int64_t(429));
        }
    }
    // MG-4619 FR-006, FR-013: the call record says how the reply ended (the raw stop reason, or "" and inferred when Claude Code
    // reported none) and a reply cut at the limit is recorded as cut off; the record holds no reply text. Planted faults P6, P13.
    void recordSaysHowTheReplyEnded() {
        struct Case { const char* fixture; const char* stop; bool inferred; const char* failure; };
        const Case cases[] = {{"max_tokens.jsonl", "max_tokens", false, "route.cli.reply_cut_off"},
                              {"no_stop_success.jsonl", "", true, ""},
                              {"empty_result.jsonl", "end_turn", false, "cli.empty_reply"},
                              {"success.jsonl", "end_turn", false, ""}};
        for (const auto& c : cases) {
            Rig r;
            r.open(true, c.fixture);
            QVERIFY(r.route->recordConsent("proj-1").ok());
            const auto out = r.route->send(r.prepare(), r.reading());
            QVERIFY2(out.started, out.decision.code.c_str());
            const Json& rec = out.callRecord;
            QVERIFY2(rec.contains("stop_reason") && rec.contains("stop_reason_inferred"), c.fixture);
            QCOMPARE(QString::fromStdString(rec["stop_reason"].asString()), QString::fromLatin1(c.stop));
            QCOMPARE(rec["stop_reason_inferred"].asBool(!c.inferred), c.inferred);
            QCOMPARE(QString::fromStdString(rec["failure_code"].asString()), QString::fromLatin1(c.failure));
            const QByteArray line = readAll(CliStudioRoute::providerFolder(r.project()) + "/calls.jsonl");
            QCOMPARE(line.count('\n'), 1);
            QVERIFY2(!line.contains("Fake plan text"), c.fixture);  // the reply text is in no key of the record
            QCOMPARE(QString::fromStdString(rec["schema"].asString()), QString("mg.studio_cli_call/1"));
        }
    }
    // MG-4373: the counter is in the user's settings, the answers are in the song's folder. With the settings lost, the first
    // send is call 1 again: the answer that is there stays as it is, the new one gets the next free name, and its record names it.
    void lostCounterReplacesNoAnswer() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto first = r.route->send(r.prepare(), r.reading());
        QVERIFY2(first.started && first.response.ok, first.decision.code.c_str());
        const QString folder = CliStudioRoute::providerFolder(r.project());
        QCOMPARE(first.replyPath, folder + "/replies/call-1.txt");
        QCOMPARE(QString::fromStdString(first.callRecord["reply_path"].asString()), QString("replies/call-1.txt"));
        {  // the older answer has words of its own
            QFile f(first.replyPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write("the older paid answer") > 0);
        }
        r.route.reset();
        QVERIFY(QFile::remove(r.tmp.filePath("settings/cli-route.json")));
        r.t += 10;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto second = r.route->send(r.prepare(), r.reading());
        QVERIFY2(second.started && second.response.ok, second.decision.code.c_str());
        QCOMPARE(second.callNumber, first.callNumber);
        QCOMPARE(readAll(first.replyPath), QByteArray("the older paid answer"));
        QCOMPARE(second.replyPath, folder + "/replies/call-1-2.txt");
        QCOMPARE(readAll(second.replyPath), QByteArray("Fake plan text for tests."));
        QCOMPARE(QString::fromStdString(second.callRecord["reply_path"].asString()), QString("replies/call-1-2.txt"));
        QVERIFY(readAll(folder + "/calls.jsonl").contains("replies/call-1-2.txt"));
        // The raw output of a failed call follows the same rule.
        const QString one = keepNewCallFile(folder, 9, ".stream.jsonl", "one"), two = keepNewCallFile(folder, 9, ".stream.jsonl", "two");
        QCOMPARE(two, folder + "/replies/call-9-2.stream.jsonl");
        QCOMPARE(readAll(one) + readAll(two), QByteArray("onetwo"));
    }
    // MG-4373: two studio programs on one song save answers with the same numbers at the same time: every answer is there, whole.
    void twoWritersLoseNoAnswer() {
        QTemporaryDir tmp;
        constexpr int kEach = 60;
        std::atomic<int> ready{0};
        QStringList paths[2];
        const auto text = [](int writer, int i) { return std::string(2000, static_cast<char>('a' + writer)) + std::to_string(i); };
        const auto run = [&](int writer) {
            ++ready;
            while (ready < 2) std::this_thread::yield();
            for (int i = 0; i < kEach; ++i) paths[writer] << keepNewCallFile(tmp.path(), 1 + i / 10, ".txt", text(writer, i));
        };
        std::thread a(run, 0), b(run, 1);
        a.join();
        b.join();
        for (int writer = 0; writer < 2; ++writer)
            for (int i = 0; i < kEach; ++i)
                QVERIFY2(!paths[writer][i].isEmpty() && readAll(paths[writer][i]).toStdString() == text(writer, i), qPrintable(paths[writer][i]));
        QCOMPARE(QDir(tmp.filePath("replies")).entryList(QDir::Files).size(), 2 * kEach);
    }
    // MG-4373: a folder that cannot be made gives no path, so the window says that the answer is only there.
    void unwritableFolderGivesNoPath() {
        QTemporaryDir tmp;
        QFile block(tmp.filePath("replies"));
        QVERIFY(block.open(QIODevice::WriteOnly));
        block.close();
        QVERIFY(keepNewCallFile(tmp.path(), 1, ".txt", "text").isEmpty());
    }
    // MG-5006: a single send names an API key, an open session or an unreadable login too when a stray line stands beside it.
    void strayLineHidesNoApiKey() {
        const QByteArray good = readAll(fixture("success.jsonl"));
        const QByteArray stray = "a plugin prints {this\n";
        QByteArray cutInit = good;
        cutInit.remove(0, 5);
        struct Case { QByteArray stream; const char* code; };
        for (const Case& c : {Case{stray + readAll(fixture("api_key_source.jsonl")), "cli.api_key_source"}, Case{stray + readAll(fixture("void_hook.jsonl")), "cli.isolation_void"},
                              Case{cutInit, "cli.isolation_void"}, Case{stray + good, "cli.malformed"}}) {
            Rig r;
            r.open();
            QFile f(r.tmp.filePath("stream.jsonl"));
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(c.stream) == c.stream.size());
            f.close();
            CliProgram p = r.program();
            for (auto& [name, value] : p.extraEnv)
                if (name == "FAKE_CLAUDE_FIXTURE") value = r.tmp.filePath("stream.jsonl").toStdString();
            r.route->setProgram(p);
            QVERIFY(r.route->recordConsent("proj-1").ok());
            const auto out = r.route->send(r.prepare(), r.reading());
            QVERIFY2(out.started, out.decision.code.c_str());
            QVERIFY(!out.response.ok);
            QCOMPARE(QString::fromStdString(out.response.failure.code), QString(c.code));
            QCOMPARE(QString::fromStdString(out.callRecord["failure_code"].asString()), QString(c.code));
            QCOMPARE(r.route->programStarts(), 1);
        }
    }
    // MG-4369 T028: a broken connection is said in the studio's words: what had come back, that it may have been
    // processed, and that it is not sent again by itself; one start only, and the call record holds what came back.
    void networkFaultIsSaidAndNotResent() {
        Rig r;
        r.open(true, "net_fault_text.jsonl");
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare();
        r.t += 5;
        const auto out = r.route->send(p, UsageReading{40, 30, r.t - 2, "entered"});
        QVERIFY2(out.started, out.decision.code.c_str());
        QVERIFY(!out.response.ok);
        QCOMPARE(QString::fromStdString(out.response.failure.code), QString("cli.network"));
        const QString words = QString::fromStdString(out.response.failure.message);
        QVERIFY2(words.contains("the connection to Claude broke during the send"), qPrintable(words));
        QVERIFY(words.contains("part of the reply had come back"));
        QVERIFY(words.contains("whether the request was processed is not known"));
        QVERIFY(words.contains("it is not sent again by itself"));
        QVERIFY(!out.response.failure.retryable);
        QCOMPARE(r.route->programStarts(), 1);
        QCOMPARE(QString::fromStdString(out.callRecord["network"]["came_back"].asString()), QString("text"));
        QCOMPARE(QString::fromStdString(out.callRecord["failure_code"].asString()), QString("cli.network"));
    }
    void guardRefusalsStartNothing() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare();
        auto refusedWith = [&](const std::optional<UsageReading>& rd, const char* code) {
            const auto out = r.route->send(p, rd);
            QCOMPARE(QString::fromStdString(out.decision.code), QString(code));
            QVERIFY(!out.started);
        };
        refusedWith(std::nullopt, "cli.usage.unknown");
        refusedWith(UsageReading{40, 30, r.t - 601, "entered"}, "cli.usage.unknown");
        refusedWith(r.reading(95, 30), "cli.usage.five_hour_pause");
        refusedWith(r.reading(10, 100), "cli.usage.weekly_stop");  // MG-3907: the stop is 100%
        QVERIFY(r.route->sessionStopped());
        refusedWith(std::nullopt, "cli.usage.weekly_stop");  // the session stays stopped
        QCOMPARE(r.route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(r.record()));
        QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(0));
        // A new reading below 100% clears the stop (MG-3907: 99% now sends).
        const auto ok = r.route->send(p, r.reading(10, 99));
        QVERIFY2(ok.started, ok.decision.code.c_str());
        QVERIFY(!r.route->sessionStopped());
        // Too large: refused before the preview.
        auto big = r.route->prepare("proj-1", r.project(), "ask", "", std::string(400001, 'x'), mg::ai::SongContent::noSong());
        QCOMPARE(QString::fromStdString(big.error().code), QString("cli.request_too_large"));
        // Settings: a pause limit above 95 is refused at configuration.
        auto s = r.route->state().settings;
        s.pauseLimitPercent = 96;
        QCOMPARE(QString::fromStdString(r.route->setSettings(s).error().code), QString("cli.settings.pause_limit"));
    }
    void apiKeyVariableRefusedNamesOnly() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        CliProgram prog = r.program();
        prog.environmentSource = [] {
            auto m = cleanEnvironment();
            m["ANTHROPIC_API_KEY"] = "sk-planted-value-never-logged";
            return m;
        };
        r.route->setProgram(prog);
        const auto p = r.prepare();
        // MG-4774: the refusal after a cut-off line stands on a line of its own.
        const QString refusals = CliStudioRoute::providerFolder(r.project()) + "/refusals.jsonl";
        QVERIFY(QDir().mkpath(CliStudioRoute::providerFolder(r.project())));
        {
            QFile f(refusals);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("{\"at\":\"20") == 9);
        }
        const auto out = r.route->send(p, r.reading());
        QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.api_key_source"));
        QVERIFY(!out.started);
        QVERIFY(!QFileInfo::exists(r.record()));
        const QByteArray log = readAll(refusals);
        QVERIFY2(log.startsWith("{\"at\":\"20\n{") && Json::parse(log.split('\n')[1].toStdString()).ok(), log.constData());
        QVERIFY(log.contains("ANTHROPIC_API_KEY"));
        QVERIFY(log.contains("cli.api_key_source"));
        QVERIFY(log.contains("auth_mode"));
        QVERIFY(!log.contains("sk-planted"));
        QVERIFY(!QFileInfo::exists(CliStudioRoute::providerFolder(r.project()) + "/calls.jsonl"));
    }
    // MG-4936 US1.8: a Stop while the provider prepares the start, and the provider refuses by itself: the send is told as stopped,
    // not as refused. The second look at the environment is the provider's own; Stop is pressed there and a key is found there.
    // Planted fault: the look at Stop after the provider's refusal is gone.
    void stopDuringAProviderRefusalIsAStop() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        int looks = 0;
        bool sending = false, pressStop = true;
        CliProgram prog = r.program();
        prog.environmentSource = [&] {
            auto m = cleanEnvironment();
            if (!sending || ++looks < 2) return m;
            if (pressStop) r.route->cancel();
            m["ANTHROPIC_API_KEY"] = "sk-planted-value-never-logged";
            return m;
        };
        r.route->setProgram(prog);
        const auto p = r.prepare();  // asks the program about itself, so that the send doesn't
        sending = true;
        const auto out = r.route->send(p, r.reading());
        QCOMPARE(looks, 2);
        QCOMPARE(QString::fromStdString(out.decision.code), QString(kCliStoppedBeforeStart));
        QVERIFY(!out.started && !out.decision.allow);
        QCOMPARE(r.route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(r.record()));
        QVERIFY(!QFileInfo::exists(CliStudioRoute::providerFolder(r.project()) + "/refusals.jsonl"));
        QVERIFY(!QFileInfo::exists(CliStudioRoute::providerFolder(r.project()) + "/calls.jsonl"));
        // Without a Stop the same send is a refusal, and its code is the provider's own (the look before it says cli.api_key_source).
        looks = 0;
        pressStop = false;
        QCOMPARE(QString::fromStdString(r.route->send(p, r.reading()).decision.code), QString("cli.api_key_env"));
    }
    void personalCapCountsStartsOnly() {
        Rig r;
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        auto s = r.route->state().settings;
        s.personalCallCap = 1;
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(r.route->settingsLog().join('\n').contains("personal call cap none -> 1"));
        const auto p = r.prepare();
        QCOMPARE(p.callsLeft.personal.value_or(-1), std::int64_t(1));
        QCOMPARE(QString::fromStdString(r.route->send(p, std::nullopt).decision.code), QString("cli.usage.unknown"));  // no count
        QVERIFY(r.route->send(p, r.reading()).started);
        r.t += 1;
        QCOMPARE(QString::fromStdString(r.route->send(p, r.reading()).decision.code), QString("cli.calls.cap"));
        QCOMPARE(r.route->programStarts(), 1);
    }
    void proofBudgetDurableAndCapturedCasesFree() {
        Rig r;
        r.sharesUsage = true;  // MG-4858: a login that has sent before needs its usage record, also when the program changes below
        r.open();
        QVERIFY(r.route->recordConsent("proj-1").ok());
        auto s = r.route->state().settings;
        s.proofRun = ProofRun::D;
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(QFileInfo::exists(r.route->proofBudgetFile()));
        const auto file = std::filesystem::path(r.route->proofBudgetFile().toStdWString());
        // A captured case on the fake program never writes the budget.
        QVERIFY(r.route->send(r.prepare(), r.reading()).started);
        QCOMPARE(readProofBudget(file, false).value().size(), std::size_t(0));
        // A non-fake program (here the fake binary marked as not fake, so the budget path is exercised) writes one row
        // per started send, before the start; D's 5th send is refused.
        r.route->setProgram(r.program("success.jsonl", "replay", false));
        for (int i = 0; i < 4; ++i) {
            r.t += 10;
            const auto out = r.route->send(r.prepare(), r.reading());
            QVERIFY2(out.started, out.decision.code.c_str());
        }
        QCOMPARE(readProofBudget(file, false).value().size(), std::size_t(4));
        r.t += 10;
        auto spent = r.route->send(r.prepare(), r.reading());
        QCOMPARE(QString::fromStdString(spent.decision.code), QString("cli.proof.budget_spent"));
        // Restart and another project: still spent.
        r.open(true, "success.jsonl", "replay", false);
        QVERIFY(r.route->recordConsent("proj-2").ok());
        auto p2 = r.route->prepare("proj-2", r.tmp.filePath("project-2"), "ask", "", "hello", mg::ai::SongContent::noSong());
        QCOMPARE(p2.value().callsLeft.proof.value_or(-1), 0);
        r.t += 10;
        QCOMPARE(QString::fromStdString(r.route->send(p2.value(), r.reading()).decision.code), QString("cli.proof.budget_spent"));
        // Proof B has its own share.
        s = r.route->state().settings;
        s.proofRun = ProofRun::B;
        QVERIFY(r.route->setSettings(s).ok());
        r.t += 10;
        QVERIFY(r.route->send(r.route->prepare("proj-2", r.tmp.filePath("project-2"), "ask", "", "hello", mg::ai::SongContent::noSong()).value(), r.reading()).started);
        // MG-4775: a cut-off line counts as one used send of B and stops nothing; the preview says so.
        const auto prepared = [&] { return r.route->prepare("proj-2", r.tmp.filePath("project-2"), "ask", "", "hello", mg::ai::SongContent::noSong()).value(); };
        const QByteArray good = readAll(r.route->proofBudgetFile());
        const auto put = [&](const QByteArray& bytes) {
            QFile f(r.route->proofBudgetFile());
            return f.open(QIODevice::WriteOnly) && f.write(bytes) == bytes.size();
        };
        QVERIFY(put(good + "{\"call_number\":9,\"pro"));
        QCOMPARE(prepared().callsLeft.proof.value_or(-1), 4);  // 6, less one send and the cut-off line
        r.t += 10;
        QVERIFY(r.route->send(prepared(), r.reading()).started);
        QVERIFY(readAll(r.route->proofBudgetFile()).startsWith(good + "{\"call_number\":9,\"pro\n{"));
        QCOMPARE(prepared().callsLeft.proof.value_or(-1), 3);
        // Other damage: no number is promised, nothing starts, and the refusal names the line. Without a proof run sends go on.
        QVERIFY(put("damaged\n" + good));
        QVERIFY(!prepared().callsLeft.proof && QString::fromStdString(prepared().proofRecordProblem).startsWith("line 1 of proof-budget.jsonl is damaged"));
        r.t += 10;
        const int starts = r.route->programStarts();
        const auto refused = r.route->send(prepared(), r.reading());
        QCOMPARE(QString::fromStdString(refused.decision.code), QString("cli.proof.budget_unknown"));
        QVERIFY2(QString::fromStdString(refused.decision.message).contains("line 1 of proof-budget.jsonl"), refused.decision.message.c_str());
        QCOMPARE(r.route->programStarts(), starts);
        auto none = r.route->state().settings;
        none.proofRun = ProofRun::None;
        QVERIFY(r.route->setSettings(none).ok());
        r.t += 10;
        QVERIFY(r.route->send(prepared(), r.reading()).started);
        QVERIFY(r.route->setSettings(s).ok());
        // An older copy put back gives no send back.
        QVERIFY(put(good));
        QVERIFY2(QString::fromStdString(prepared().proofRecordProblem).startsWith("proof-budget.jsonl shows fewer proof sends (5) than were counted (7)"), prepared().proofRecordProblem.c_str());
        r.t += 10;
        QCOMPARE(QString::fromStdString(r.route->send(prepared(), r.reading()).decision.code), QString("cli.proof.budget_unknown"));
        // A missing record refuses budget_unknown, also when the proof run is set to none and chosen again, and after a restart.
        QVERIFY(QFile::remove(r.route->proofBudgetFile()));
        for (int i = 0; i < 2; ++i) {
            QVERIFY(r.route->setSettings(none).ok());
            const QStringList log = r.route->settingsLog();
            auto withCap = s;
            withCap.personalCallCap = 77;
            const auto again = r.route->setSettings(withCap);
            QCOMPARE(r.route->settingsLog(), log);  // a refused choice is no change of the cap, in the log either
            QVERIFY(r.route->state().settings.personalCallCap != withCap.personalCallCap);
            QCOMPARE(QString::fromStdString(again.ok() ? "" : again.error().code), QString("cli.proof.budget_unknown"));
            QVERIFY(QString::fromStdString(again.error().message).startsWith("proof-budget.jsonl is missing"));
            QVERIFY(r.route->state().settings.proofRun == ProofRun::None && !QFileInfo::exists(r.route->proofBudgetFile()));
            // The second time without the count: the settings log alone says that the record was made.
            if (i == 0) QVERIFY(QFile::remove(r.route->proofCountFile()));
            r.open(true, "success.jsonl", "replay", false);
        }
        QVERIFY(put(good));
        QVERIFY(r.route->setSettings(s).ok());
        QVERIFY(QFile::remove(r.route->proofBudgetFile()));
        r.t += 10;
        QCOMPARE(QString::fromStdString(r.route->send(r.route->prepare("proj-2", r.tmp.filePath("project-2"), "ask", "", "hello", mg::ai::SongContent::noSong()).value(),
                                                      r.reading()).decision.code),
                 QString("cli.proof.budget_unknown"));
    }
    // MG-4775: another window books the last send of the share at the n-th look at the clock during this window's send, for every n.
    // So it also comes between this window's check and its booking (the route reads the time there). The share is never passed.
    void lastProofSendTakenDuringThisSend() {
        int afterCheck = 0, last = 0;
        for (int n = 1; n <= 200 && last == 0; ++n) {
            Rig r;
            r.open(true, "success.jsonl", "replay", false);
            QVERIFY(r.route->recordConsent("proj-1").ok());
            auto s = r.route->state().settings;
            s.proofRun = ProofRun::D;
            QVERIFY(r.route->setSettings(s).ok());
            const auto file = std::filesystem::path(r.route->proofBudgetFile().toStdWString());
            const auto count = std::filesystem::path(r.route->proofCountFile().toStdWString());
            const auto otherWindow = [&](int call) { return appendProofBudgetRow(file, ProofBudgetRow{ProofRun::D, "proj-other", call, r.t}, count); };
            for (int i = 1; i <= 3; ++i) QVERIFY(otherWindow(i).ok());
            const auto p = r.prepare();
            QCOMPARE(p.callsLeft.proof.value_or(-1), 1);
            int looks = 0;
            bool taken = false;
            r.route->setClock([&] {
                if (++looks == n) taken = otherWindow(4).ok();
                return r.t;
            });
            const auto out = r.route->send(p, r.reading());
            r.route->setClock([&r] { return r.t; });
            const auto rows = readProofBudget(file, false, count);
            QVERIFY2(rows.ok() && rows.value().size() == 4, qPrintable(QStringLiteral("look %1").arg(n)));
            QCOMPARE(out.started, !taken);  // the last send went to exactly one of the two windows
            QCOMPARE(r.route->programStarts(), taken ? 0 : 1);
            if (taken) {
                QCOMPARE(QString::fromStdString(out.decision.code), QString("cli.proof.budget_spent"));
                QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(0));
                ++afterCheck;
            }
            if (looks < n) last = n;
        }
        QVERIFY(afterCheck > 0 && last > 0);
    }
    void cancelAfterStartCountsAndFailureNotResent() {
        Rig r;
        r.open(true, "success.jsonl", "hang");
        QVERIFY(r.route->recordConsent("proj-1").ok());
        const auto p = r.prepare();
        std::thread canceller([&] {
            for (int i = 0; i < 400 && r.route->programStarts() == 0; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            r.route->cancel();
        });
        const auto out = r.route->send(p, r.reading());
        canceller.join();
        QVERIFY(out.started);
        QVERIFY(!out.response.ok);
        QCOMPARE(r.route->state().personalCallsStarted, std::int64_t(1));
        QCOMPARE(QString::fromStdString(out.callRecord["run_end"].asString()), QString("cancelled"));
        QVERIFY(!out.callRecord["failure_code"].asString().empty());
        // A failing program: one start, a failed result, no resend, no other provider.
        Rig f;
        f.open(true, "success.jsonl", "exit:1");
        QVERIFY(f.route->recordConsent("proj-1").ok());
        const auto failed = f.route->send(f.prepare(), f.reading());
        QVERIFY(failed.started);
        QCOMPARE(f.route->programStarts(), 1);
    }
    // MG-3020: the failure that names the person's stop says whether Claude Code had started, for every reader.
    void aStopByOfflineKeepsWhetherItHadStarted() {
        for (const bool started : {false, true}) {
            const ProviderFailure f = offlineStopped(started, NetworkHold::Offline);
            QCOMPARE(f.requestLeft, started);
            QCOMPARE(failedBeforeSending(f), !started);
        }
    }
    // MG-4353 US1, FR-007: the consent is taken back while Claude Code runs. The program ends, the send says why and that it may be
    // charged, and it is not started again. After the same withdrawal the settings of the route are as they were.
    void withdrawalEndsTheRunningProgram() {
        for (const bool everything : {false, true}) {
            Rig r;
            r.open(true, "truncated.jsonl", "hang");
            QVERIFY(r.route->recordConsent("proj-1").ok());
            QVERIFY(!r.route->stopForWithdrawal());  // nothing runs
            const auto p = r.prepare();
            const std::string settings = r.route->state().settings.model;
            CliSendOutcome out;
            std::thread sender([&] { out = r.route->send(p, r.reading()); });
            for (int i = 0; i < 400 && !QFileInfo::exists(r.record()); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(25));
            CliStudioRoute::ConsentWithdrawal done;
            bool stored = true;
            if (everything) {  // "Revoke all" has put its entry into the record; the route obeys it
                stored = ws::ConsentStoreFile(r.route->consentPlace()).withdraw(ws::Withdrawal::all("studio")).stored.ok();
                done = r.route->obeyWithdrawal();
            } else {
                done = r.route->withdrawConsents();
            }
            sender.join();
            QVERIFY(stored && done.stopped && done.stored.ok() && done.cleared.ok());
            QVERIFY(out.started && !out.response.ok);
            QCOMPARE(QString::fromStdString(out.response.failure.code), QString("consent.revoked"));
            QVERIFY(!failedBeforeSending(out.response.failure));  // MG-3020: it had started
            QVERIFY2(out.response.failure.message.find("may be charged") != std::string::npos, out.response.failure.message.c_str());
            QCOMPARE(r.route->programStarts(), 1);
            r.t += 10;
            QCOMPARE(QString::fromStdString(r.route->send(p, r.reading()).decision.code), QString("consent.required"));
            QCOMPARE(r.route->programStarts(), 1);
            QVERIFY(r.route->state().chosen && r.route->state().settings.model == settings);
            // A new yes works at once.
            r.t += 10;
            QVERIFY(r.route->recordConsent("proj-1").ok());
            r.route->setProgram(r.program());
            QVERIFY(r.route->send(r.prepare(), r.reading()).response.ok);
        }
    }
    // MG-1031 FR-015 / SC-007 (review residual RR15-0005, CX012-0163): one text with planted fake values gets the same
    // free-text redaction on the CLI route preview, the desktop consent preview and the record text, and no planted value
    // survives there or on the key-masking surfaces. Previews only: no program starts and nothing is sent.
    void crossSurfaceRedactionParity() {
        const std::string key = std::string("sk-ant-") + "api03-" + "FAKEfake0123456789abcdefXYZ";
        const std::string email = std::string("fake.person") + "@example.invalid";
        const std::string path = std::string("C:\\Users\\") + "fakeperson\\Music\\draft.mid";
        const std::string host = QSysInfo::machineHostName().trimmed().toStdString();  // a personal term of the default policy
        QVERIFY2(host.size() >= 3, "the host name is a personal term of the default policy");
        const std::string text = "make the chorus brighter; key " + key + ", mail " + email + ", file " + path + ", on " + host;
        const std::vector<std::string> planted = {key, email, "fakeperson", host};
        const auto policy = defaultPrivacyPolicy();
        const std::string redacted = redactText(text, policy);
        auto survivors = [&](const std::string& out) {
            std::string found;
            for (const auto& v : planted)
                if (QString::fromStdString(out).contains(QString::fromStdString(v), Qt::CaseInsensitive)) found += " " + v;
            return found;
        };
        QVERIFY2(survivors(redacted).empty(), ("redactText kept:" + survivors(redacted)).c_str());

        Rig r;  // 1. CLI route preview (prepare only)
        r.open();
        const auto cli = r.prepare(text, "");
        QCOMPARE(QString::fromStdString(cli.user), QString::fromStdString(redacted));

        ClaudeConfig cfg;  // 2. desktop consent preview (loopback, never contacted)
        cfg.baseUrl = "http://127.0.0.1:9";
        cfg.model = "claude-test-model";
        cfg.network.mode = NetworkMode::LocalOnly;
        StructuredRequest req;
        req.turns = {ChatTurn{"user", text, {}, {}}};
        req.maxTokens = 64;
        const auto preview = previewClaudePayload(cfg, req, policy);
        QVERIFY(holdsString(QJsonDocument::fromJson(preview.body).object(), QString::fromStdString(redacted)));
        QVERIFY2(survivors(preview.body.toStdString()).empty(), "the consent preview body keeps a planted value");

        // 3. record text (audit and provider records)
        QCOMPARE(QString::fromStdString(boundedRedacted(text, kRecordTextBytes, policy)), QString::fromStdString(redacted));

        // 4. key-masking surfaces: connection status (redactKey) and credential error detail (redactSecrets)
        const std::string masked = redactKey(text, key);
        QVERIFY(!QString::fromStdString(masked).contains(QString::fromStdString(key)));
        const QString cred = redactSecrets(QString::fromStdString(text), {QString::fromStdString(key)});
        QVERIFY(!cred.contains(QString::fromStdString(key)));
    }
};

MG_QTEST_GUILESS_MAIN(test_claude_cli_studio_route, TestClaudeCliStudioRoute)
#include "test_claude_cli_studio_route.moc"
