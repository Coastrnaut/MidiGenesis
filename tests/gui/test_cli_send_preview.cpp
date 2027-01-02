// MG-3588 T013 (offscreen): the Claude Code send preview and the AI settings section. The preview shows the exact
// outbound bytes, the model and version, the calls left and the readings with source and age; consent is asked before
// the first send; each refusal shows its code and starts nothing; a send runs only on Send. The settings section is
// opt-in and announces "Claude Code (subscription) <version>". Fake claude only; never a real call.
// MG-4374: a consent that was given to another consent text, or whose fingerprint is missing or damaged, asks again.
// MG-4439: the usage is read when the window opens and shown before Send can send.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QPointer>
#include <QTimer>
#include <QCryptographicHash>
#include <functional>
#include <map>
#include <QPushButton>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
#include "ai_settings_page.h"
#include "claude_cli_test_util.h"
#include "cli_route_settings_panel.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "connection_status_indicator.h"
#include "midigenesis/ai/send_rights.h"
#include "window_thread.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;

namespace {
// An in-memory credential store, so the AI settings page never touches the system's credential store.
class MemoryStore : public CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};

CliProgram fakeProgramFor(const QString& record, bool fake = true) {
    CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = fake;
    p.environmentSource = cleanEnvironment;
    p.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()}, {"FAKE_CLAUDE_FIXTURE", fixture("success.jsonl").toStdString()}};
    p.timeoutMs = 20000;
    p.idleTimeoutMs = 10000;
    return p;
}

// MG-4374: a stored consent as another text would have left it: the fingerprint of the entry is replaced, or removed when
// `sha` is empty. False when the file holds no such entry.
bool setStoredFingerprint(const QString& settingsFile, const std::string& project, const std::string& sha) {
    Json j = readJson(settingsFile);
    if (!j["consents"][project].isObject() || j["consents"][project]["wording_sha256"].asString().size() != 64) return false;
    if (sha.empty()) j["consents"][project].mutObject().erase("wording_sha256");
    else j["consents"][project]["wording_sha256"] = sha;
    QFile f(settingsFile);
    const std::string text = j.dump();
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text.data(), qint64(text.size())) == qint64(text.size());
}

// MG-4374: the route as the studio opens it at a start, from its settings file.
std::unique_ptr<CliStudioRoute> openRoute(const QTemporaryDir& tmp, const std::string& version = {}) {
    auto route = std::make_unique<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
    if (!route->load().ok()) return nullptr;
    if (!route->state().chosen && !route->choose(true).ok()) return nullptr;
    auto s = route->state().settings;
    s.model = "claude-opus-5-5";
    if (!route->setSettings(s).ok()) return nullptr;
    CliProgram p = fakeProgramFor(tmp.filePath("rec.json"));
    p.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
    if (!version.empty()) p.cliVersion = version;
    route->setProgram(p);
    return route;
}

// MG-4439: a song that has the person's consent; every start of the stand-in is one line of `starts.txt`.
std::unique_ptr<CliStudioRoute> openCounted(const QTemporaryDir& tmp, bool consent, const std::map<std::string, std::string>& env = {}) {
    auto route = openRoute(tmp);
    if (!route) return nullptr;
    CliProgram p = *route->program();
    p.extraEnv["FAKE_CLAUDE_COUNT"] = tmp.filePath("starts.txt").toStdString();
    for (const auto& [name, value] : env) p.extraEnv[name] = value;
    route->setProgram(p);
    if (consent && !route->recordConsent("proj-1").ok()) return nullptr;
    return route;
}
QStringList linesOf(const QString& file) { return QString::fromUtf8(readAll(file)).split(QLatin1Char('\n'), Qt::SkipEmptyParts); }
QStringList startsIn(const QTemporaryDir& tmp) { return linesOf(tmp.filePath("starts.txt")); }
const QString kStillWorking = QStringLiteral("Claude Code is still working. Press Stop to stop it.");
// MG-4936: acts for the person in the send window that a transport opens: presses Send with entered figures, and calls `during`
// once when Claude Code has started. `before`: the starts of the stand-in before Send (a usage reading is one, too).
class AtTheSendWindow : public QObject {
public:
    AtTheSendWindow(const QTemporaryDir& tmp, std::function<void(CliSendPreviewDialog&)> during) {
        connect(&timer_, &QTimer::timeout, this, [this, &tmp, during = std::move(during)] {
            auto* dlg = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!dlg || acted) return;
            if (before < 0) {
                dlg->enterReading(12, 34);
                before = startsIn(tmp).size();
                dlg->sendButton()->click();
            } else if (startsIn(tmp).size() > before) {
                acted = true;
                during(*dlg);
            }
        });
        timer_.start(20);
    }
    qsizetype before = -1;
    bool acted = false;

private:
    QTimer timer_;
};
mg::ai::verbs::VerbRequest askRequest() {
    mg::ai::verbs::VerbRequest r;
    r.verb = mg::ai::verbs::Verb::Ask;
    r.text = "why is the chorus weak?";
    r.content = mg::ai::SongContent::noSong();
    return r;
}
const QString kUsageOk = QStringLiteral("Five-hour usage 40%, weekly usage 50% (source: claude /usage");
}  // namespace

class TestCliSendPreview : public QObject {
    Q_OBJECT
private slots:
    void previewShowsExactBytesAndGuards() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        {
            auto m = route.state().settings;
            m.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
            QVERIFY(route.setSettings(m).ok());
        }
        route.setProgram(fakeProgramFor(tmp.filePath("rec.json")));
        const std::string system = "You edit songs.\nKeep the bar count.";
        const std::string user = "Section edit: chorus 2, bars 17-24.\r\nMake it brighter. \xC3\xA9";
        auto p = route.prepare("proj-1", tmp.filePath("project"), "section_edit", system, user, mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        int asked = 0;
        bool allow = false;
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [&](const QString& wording) {
            ++asked;
            return allow && wording.contains("Claude Code (subscription)");
        });
        dlg.setSynchronous(true);
        dlg.setAutoUsageRead(false);  // MG-3662: this row checks hand readings
        QCOMPARE(dlg.outboundText().toStdString(), system + "\n\n" + user.substr(0, user.find('\r')) + "\n" + user.substr(user.find('\n') + 1));
        QVERIFY(dlg.callsLeftText().contains("No personal call cap"));
        QVERIFY(dlg.readingText().contains("No usage reading"));
        // Consent refused: nothing started.
        QCOMPARE(dlg.pressSend(), QString("consent.required"));
        QCOMPARE(asked, 1);
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        // Consent accepted, but no reading: cli.usage.unknown, nothing started, the code is shown.
        allow = true;
        QCOMPARE(dlg.pressSend(), QString("cli.usage.unknown"));
        QCOMPARE(asked, 2);
        QVERIFY(dlg.statusText().startsWith("cli.usage.unknown"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        // Weekly 100: stop (MG-3907: the stop moved from 79% to 100%; the preview names it).
        dlg.enterReading(10, 100);
        QVERIFY(dlg.readingText().contains("entered") && dlg.readingText().contains("stop at 100% weekly"));
        QCOMPARE(dlg.pressSend(), QString("cli.usage.weekly_stop"));
        // Five-hour at the limit: pause.
        dlg.enterReading(95, 20);
        QCOMPARE(dlg.pressSend(), QString("cli.usage.five_hour_pause"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        QCOMPARE(route.programStarts(), 0);
        // Valid reading: the send runs once.
        dlg.enterReading(40, 30);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QVERIFY(dlg.outcome() && dlg.outcome()->started);
        QCOMPARE(route.programStarts(), 1);
        QVERIFY(dlg.readingText().contains("No usage reading"));  // invalid after the send
        QCOMPARE(dlg.pressSend(), QString("cli.busy"));          // one send per preview, never resent
        QCOMPARE(route.programStarts(), 1);
        // The program received exactly the user text shown (CR LF kept on stdin).
        const Json rec = readJson(tmp.filePath("rec.json"));
        QCOMPARE(QString::fromStdString(rec["stdin_sha256"].asString()),
                 QString(QCryptographicHash::hash(QByteArray::fromStdString(user), QCryptographicHash::Sha256).toHex()));
        QCOMPARE(dlg.outcome()->callRecord["outbound_sha256"].asString(), p.value().outboundSha256);
    }
    // MG-4740: the song is locked after the press, while the send is on its way to the program. The program isn't started and no call counts.
    void aLockRightBeforeTheStartStartsNothing() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true);
        QVERIFY(route);
        for (const bool beside : {false, true}) {  // in the window's thread, and in the send's own as in the studio
            auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
            QVERIFY(p.ok());
            bool pressed = false;
            const auto check = [&pressed]() -> Status {
                if (!pressed) {  // the question at the press
                    pressed = true;
                    return okStatus();
                }
                return Status::fail("x.locked", "LEAD is locked");
            };
            p.value().lastCheck = check;  // the route asks it right before the start; the window hands it over, as cli_verb_transport.cpp does
            CliSendPreviewDialog dlg(*route, p.value());
            dlg.setSynchronous(!beside);
            dlg.setAutoUsageRead(false);
            dlg.setLastCheck(check);
            dlg.enterReading(40, 30);
            (void)dlg.pressSend();
            QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
            QVERIFY(!dlg.outcome()->started);
            QVERIFY2(dlg.statusText().contains("LEAD is locked"), qPrintable(dlg.statusText()));
            QCOMPARE(route->programStarts(), 0);
            QCOMPARE(route->state().personalCallsStarted, std::int64_t(0));
        }
        QVERIFY(startsIn(tmp).isEmpty());
    }
    // MG-4374: the person's way through the send window. A yes that was given to another text does not count.
    void aConsentToAnotherTextAsksAgain_data() {
        QTest::addColumn<QString>("sha");
        QTest::newRow("another text") << QString(QCryptographicHash::hash("an earlier consent text", QCryptographicHash::Sha256).toHex());
        QTest::newRow("no fingerprint") << QString();
        QTest::newRow("damaged fingerprint") << QStringLiteral("abc");
    }
    void aConsentToAnotherTextAsksAgain() {
        QFETCH(QString, sha);
        QTemporaryDir tmp;
        const QString file = tmp.filePath("cli-route.json");
        {
            auto first = openRoute(tmp);
            QVERIFY(first && first->recordConsent("proj-1").ok());
        }
        QVERIFY(setStoredFingerprint(file, "proj-1", sha.toStdString()));
        auto route = openRoute(tmp);  // the next start of the studio
        QVERIFY(route);
        const std::string before = readJson(file)["consents"].dump();
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        int asked = 0;
        bool allow = false;
        QString shown;
        const auto ask = [&](const QString& wording) { ++asked; shown = wording; return allow; };
        CliSendPreviewDialog dlg(*route, p.value(), nullptr, ask);
        dlg.setSynchronous(true);
        // Refused twice: asked each time with today's whole text; no usage read, no start, the entry as it was.
        for (int n = 1; n <= 2; ++n) {
            QCOMPARE(dlg.pressSend(), QString("consent.required"));
            QCOMPARE(asked, n);
        }
        QCOMPARE(shown, CliStudioRoute::consentWording("0.0.0-fake (Claude Code fake)", "claude-opus-5-5"));
        QVERIFY(!QFileInfo::exists(tmp.filePath("rec.json")));
        QVERIFY(!QFileInfo::exists(route->usageLogFile()));
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(readJson(file)["consents"].dump(), before);
        // Allowed: the usage is shown first (MG-4439), then the send runs, and the same text does not ask again, also after another
        // start of the studio.
        allow = true;
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(asked, 3);
        QCOMPARE(route->programStarts(), 1);
        auto next = openRoute(tmp);
        QVERIFY(next);
        auto q = next->prepare("proj-1", tmp.filePath("project"), "create", "", "a second funk song", mg::ai::SongContent::noSong());
        QVERIFY(q.ok());
        CliSendPreviewDialog again(*next, q.value(), nullptr, ask);
        again.setSynchronous(true);
        QCOMPARE(again.pressSend(), QString("usage.shown"));
        QCOMPARE(again.pressSend(), QString("allow"));
        QCOMPARE(asked, 3);
    }
    // MG-4374 US2: the program writes the same version number in another way: the text did not change, so nobody is asked.
    void theSameTextDoesNotAskAgain() {
        QTemporaryDir tmp;
        {
            auto first = openRoute(tmp);
            QVERIFY(first && first->recordConsent("proj-1").ok());
        }
        for (const char* version : {"0.0.0-fake (Claude Code fake)", "0.0.0-fake"}) {
            auto route = openRoute(tmp, version);
            QVERIFY(route);
            auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
            QVERIFY(p.ok());
            int asked = 0;
            CliSendPreviewDialog dlg(*route, p.value(), nullptr, [&](const QString&) { ++asked; return false; });
            dlg.setSynchronous(true);
            QCOMPARE(dlg.pressSend(), QString("usage.shown"));
            QCOMPARE(dlg.pressSend(), QString("allow"));
            QCOMPARE(asked, 0);
        }
    }
    // MG-3662: no fresh reading at Send -> Claude Code's usage report is read first; a failed reading refuses with its
    // code and starts nothing; a valid one is shown (MG-4439), and the next press sends once.
    void sendReadsUsageAutomatically() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        auto m = route.state().settings;
        m.model = "claude-opus-5-5";
        QVERIFY(route.setSettings(m).ok());
        CliProgram bad = fakeProgramFor(tmp.filePath("rec.json"));
        bad.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_malformed.txt").toStdString();
        route.setProgram(bad);
        auto p = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [](const QString&) { return true; });
        dlg.setSynchronous(true);
        QCOMPARE(dlg.pressSend(), QString("cli.usage.reader_failed"));
        QVERIFY(dlg.statusText().startsWith("cli.usage.reader_failed"));
        QCOMPARE(route.programStarts(), 0);
        CliProgram good = fakeProgramFor(tmp.filePath("rec.json"));
        good.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        route.setProgram(good);
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QVERIFY2(dlg.readingText().startsWith(kUsageOk), qPrintable(dlg.readingText()));
        QCOMPARE(route.programStarts(), 0);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route.programStarts(), 1);
        QFile log(route.usageLogFile());
        QVERIFY(log.open(QIODevice::ReadOnly));
        QCOMPARE(QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts).size(), 2);
    }
    // MG-4439 US1: the window of a song with a consent. It reads the usage beside itself; Send is off until both figures are shown;
    // nothing is sent before the press.
    void openedWindowShowsUsageBeforeSend() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_DELAY_MS", "1500"}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        QElapsedTimer opening;
        opening.start();
        dlg.show();
        QVERIFY2(opening.elapsed() < 1400, "the window stood still while the usage was read");
        QVERIFY2(dlg.readingText().startsWith("Reading your five-hour and weekly usage"), qPrintable(dlg.readingText()));
        QVERIFY(!dlg.sendButton()->isEnabled());
        QVERIFY(dlg.findChild<QPushButton*>("cliPreviewCancel")->isEnabled());
        QCOMPARE(dlg.pressSend(), QString("cli.busy"));
        QTRY_VERIFY_WITH_TIMEOUT(dlg.sendButton()->isEnabled(), 20000);
        QVERIFY2(dlg.readingText().startsWith(kUsageOk), qPrintable(dlg.readingText()));
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(startsIn(tmp).size(), 1);
        QVERIFY2(startsIn(tmp)[0].contains("/usage"), qPrintable(startsIn(tmp)[0]));
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
        QVERIFY(dlg.outcome()->started);
        QCOMPARE(route->programStarts(), 1);
        QCOMPARE(startsIn(tmp).size(), 2);  // no second reading
    }
    // MG-4439 US1: Claude Code is not started before the person's yes, also not for its usage report.
    void nothingIsReadBeforeTheConsent() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, false);
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        bool allow = false;
        CliSendPreviewDialog dlg(*route, p.value(), nullptr, [&](const QString&) { return allow; });
        dlg.show();
        QVERIFY2(dlg.readingText().startsWith("Your five-hour and weekly usage is read after you allow Claude Code"), qPrintable(dlg.readingText()));
        QVERIFY(dlg.sendButton()->isEnabled());
        dlg.sendButton()->click();
        QCOMPARE(dlg.refusedCode(), QString("consent.required"));
        QTest::qWait(300);
        QCOMPARE(startsIn(tmp), QStringList{});
        QVERIFY(!QFileInfo::exists(route->usageLogFile()));
        allow = true;
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.readingText().startsWith(kUsageOk), 20000);
        QVERIFY2(dlg.statusText().contains("Nothing was sent yet"), qPrintable(dlg.statusText()));
        QCOMPARE(dlg.refusedCode(), QString());
        QTest::qWait(300);
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(startsIn(tmp).size(), 1);
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4672: another program takes the consent back after the window has looked, while the reading is being prepared. Claude Code isn't
    // started, neither for the reading nor for the song.
    void aConsentTakenBackBeforeTheReadingStartsNothing() {
        for (const bool beside : {false, true}) {  // in the window's thread, and in the reading's own as in the studio
            QTemporaryDir tmp;
            auto route = openCounted(tmp, true);
            QVERIFY(route);
            auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
            QVERIFY(p.ok());
            std::atomic<bool> armed{false}, takenBack{false};
            CliProgram program = *route->program();
            program.environmentSource = [&] {
                if (armed.exchange(false)) {
                    auto other = openRoute(tmp);
                    takenBack = other && other->withdrawAllConsent().ok();
                }
                return cleanEnvironment();
            };
            route->setProgram(program);
            CliSendPreviewDialog dlg(*route, p.value(), nullptr, [](const QString&) { return false; });
            dlg.setSynchronous(!beside);
            QVERIFY(route->hasConsent("proj-1"));
            armed = true;
            (void)dlg.pressSend();
            QTRY_COMPARE_WITH_TIMEOUT(dlg.refusedCode(), QString("consent.required"), 20000);
            QVERIFY(takenBack);
            QVERIFY(!route->hasConsent("proj-1"));
            QCOMPARE(startsIn(tmp), QStringList{});
            QCOMPARE(route->programStarts(), 0);
        }
    }
    // MG-4439 US1: a shown reading that got too old is not sent on, and the new one is shown before the send.
    void anOldReadingIsShownAnewBeforeTheSend() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true);
        QVERIFY(route);
        std::int64_t clock = QDateTime::currentSecsSinceEpoch();
        route->setClock([&clock] { return clock; });
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.setSynchronous(true);
        dlg.enterReading(12, 34);
        clock += 11 * 60;
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QVERIFY2(dlg.readingText().startsWith(kUsageOk), qPrintable(dlg.readingText()));
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4439 FR-008: a plan without a five-hour figure.
    void aMissingFigureIsNotReported() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_FIXTURE", fixture("usage_week_only.txt").toStdString()}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.show();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.sendButton()->isEnabled(), 20000);
        QVERIFY2(dlg.readingText().startsWith("Five-hour usage not reported, weekly usage 0% (source: claude /usage"), qPrintable(dlg.readingText()));
    }
    // MG-4439 US2: the window names the reason; nothing is sent; a press reads again and shows the figures; the next one sends.
    void anUnreadableUsageIsNamedAndNothingIsSent() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_FIXTURE", fixture("usage_malformed.txt").toStdString()}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.show();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.sendButton()->isEnabled(), 20000);
        const QString failed = QStringLiteral("Your usage could not be read (cli.usage.reader_failed: ");
        QVERIFY2(dlg.readingText().startsWith(failed), qPrintable(dlg.readingText()));
        QCOMPARE(dlg.refusedCode(), QString());  // nobody pressed Send: closing now is a cancel, not a refusal
        dlg.sendButton()->click();
        QTRY_COMPARE_WITH_TIMEOUT(dlg.refusedCode(), QString("cli.usage.reader_failed"), 20000);
        QVERIFY2(dlg.readingText().startsWith(failed) && dlg.statusText().endsWith("nothing was sent."), qPrintable(dlg.statusText()));
        QCOMPARE(startsIn(tmp).size(), 2);
        CliProgram good = *route->program();
        good.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        route->setProgram(good);
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.readingText().startsWith(kUsageOk), 20000);
        QCOMPARE(dlg.refusedCode(), QString());
        QTest::qWait(300);
        QCOMPARE(route->programStarts(), 0);
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4858: the record of the holds was lost after a send. Send with typed figures reads the usage and sends nothing; the next
    // press sends by the figures that were read.
    void aLostUsageRecordIsReadAtTheRefusedPress() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true);
        QVERIFY(route);
        const QString share = tmp.filePath("claude-usage");
        QVERIFY(QDir().mkpath(share));
        route->setUsageShareFolder(share);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        {
            CliSendPreviewDialog dlg(*route, p.value());
            dlg.setSynchronous(true);
            dlg.enterReading(10, 20);
            QCOMPARE(dlg.pressSend(), QString("allow"));
        }
        const QStringList records = QDir(share).entryList({"midigenesis-claude-usage-state-v4-*.json"}, QDir::Files);
        QCOMPARE(records.size(), 1);
        QVERIFY(QFile::remove(QDir(share).filePath(records[0])));
        QTest::qWait(1100);  // the next figures are newer than the send
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.setSynchronous(true);
        dlg.enterReading(10, 20);
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QVERIFY2(dlg.readingText().startsWith(kUsageOk), qPrintable(dlg.readingText()));
        QCOMPARE(route->programStarts(), 1);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route->programStarts(), 2);
    }
    // MG-4858 (ruling 332): Claude Code refused a send for the weekly limit. Send with typed figures reads the usage and sends nothing;
    // the report shows the limit below 100%, so the next press sends.
    void aRefusedLimitIsReadAtThePress() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true);
        QVERIFY(route);
        const QString share = tmp.filePath("claude-usage");
        QVERIFY(QDir().mkpath(share));
        route->setUsageShareFolder(share);
        mg::ai::SharedUsage s;
        mg::ai::noteRefusedLimit(s, true, route->clockNow() - 60, route->clockNow() + 86400);
        const std::string key = mg::ai::usageLoginKey(std::string());
        {
            QFile f(QDir(share).filePath(QString::fromStdString(mg::ai::usageStateFileName(key))));
            const std::string text = mg::ai::sharedUsageText(s, key);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(text.data(), static_cast<qint64>(text.size())) == static_cast<qint64>(text.size()));
        }
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.setSynchronous(true);
        dlg.enterReading(10, 20);
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4858: figures read a moment ago don't stand in for a reading after the refusal, and each refusal that is shown leads to a new
    // reading at the next press, as its text says.
    void afterARefusedLimitEachPressReads() {
        QTemporaryDir tmp;
        const QString report = tmp.filePath("report.txt");
        const auto weekly = [&report](int percent) {
            QFile f(report);
            return f.open(QIODevice::WriteOnly) && f.write(QStringLiteral("Current session: 10% used\nCurrent week (all models): %1% used\n").arg(percent).toUtf8()) > 0;
        };
        QVERIFY(weekly(20));
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_FIXTURE", report.toStdString()}});
        QVERIFY(route);
        const QString share = tmp.filePath("claude-usage");
        QVERIFY(QDir().mkpath(share));
        route->setUsageShareFolder(share);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.setSynchronous(true);
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QCOMPARE(startsIn(tmp).size(), 1);
        route->keepRefusedLimits("{\"type\":\"rate_limit_event\",\"rate_limit_info\":{\"status\":\"rejected\",\"rateLimitType\":\"seven_day\"}}\n");
        QVERIFY(weekly(100));
        QTest::qWait(1100);  // the next figures are newer than the refusal
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QCOMPARE(startsIn(tmp).size(), 2);
        QCOMPARE(dlg.pressSend(), QString("cli.usage.weekly_stop"));
        QCOMPARE(startsIn(tmp).size(), 2);
        QVERIFY(weekly(20));
        QTest::qWait(1100);
        QCOMPARE(dlg.pressSend(), QString("usage.shown"));
        QCOMPARE(startsIn(tmp).size(), 3);
        QCOMPARE(route->programStarts(), 0);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4439 US3: the person closes the window while a report that takes a minute is read.
    void closingTheWindowEndsTheReading() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_DELAY_MS", "60000"}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        QElapsedTimer t;
        {
            CliSendPreviewDialog dlg(*route, p.value());
            dlg.show();
            QTRY_COMPARE_WITH_TIMEOUT(startsIn(tmp).size(), 1, 20000);
            t.start();
            dlg.findChild<QPushButton*>("cliPreviewCancel")->click();
            QVERIFY(!dlg.isVisible() && !dlg.outcome());
            QVERIFY2(linesOf(route->usageLogFile()).size() == 1, "the reading goes on after the window was closed");
        }
        QVERIFY2(t.elapsed() < 5000, qPrintable(QString::number(t.elapsed())));
        QVERIFY2(linesOf(route->usageLogFile())[0].contains("cli.usage.read_stopped"), qPrintable(linesOf(route->usageLogFile())[0]));
        QCOMPARE(route->programStarts(), 0);
    }
    // A running send may be charged: Escape and the close button leave the window open until the send has ended or was
    // stopped. A window that is destroyed all the same stops the send and waits for its end.
    void aRunningSendKeepsTheWindow() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "silent_hang"}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        {
            CliSendPreviewDialog dlg(*route, p.value());
            dlg.enterReading(12, 34);
            dlg.show();
            dlg.sendButton()->click();
            QTRY_COMPARE_WITH_TIMEOUT(startsIn(tmp).size(), 1, 20000);
            QTest::keyClick(&dlg, Qt::Key_Escape);  // ruling 324: only Stop ends it
            QVERIFY(dlg.isVisible());
            QCOMPARE(dlg.statusText(), kStillWorking);
            QVERIFY(!dlg.close());
            QCOMPARE(dlg.statusText(), kStillWorking);
            QVERIFY(dlg.isVisible() && !dlg.outcome() && route->sending());
            dlg.findChild<QPushButton*>("cliPreviewStop")->click();
            QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
            QVERIFY(dlg.outcome()->started && !dlg.outcome()->response.ok);
            QCOMPARE(route->programStarts(), 1);  // the stopped send counts
            QTest::keyClick(&dlg, Qt::Key_Escape);
            QVERIFY(!dlg.isVisible());
        }
        QElapsedTimer t;
        {
            CliSendPreviewDialog dlg(*route, p.value());
            // Figures count only when they are newer than the last send, in whole seconds; a fast stop ends in the same one.
            QTRY_VERIFY_WITH_TIMEOUT(route->clockNow() > *route->lastSendStartedAt(), 5000);
            dlg.enterReading(12, 34);
            dlg.sendButton()->click();
            QVERIFY2(dlg.sendRuns(), qPrintable(dlg.statusText()));
            QTRY_COMPARE_WITH_TIMEOUT(startsIn(tmp).size(), 2, 20000);
            t.start();
        }
        QVERIFY2(t.elapsed() < 10000, qPrintable(QString::number(t.elapsed())));
        QVERIFY(!route->sending());
        QCOMPARE(route->programStarts(), 2);
    }
    // MG-4865, MG-4936: Stop ends the send; the window closes by itself and hands on the call with its number.
    void stopKeepsTheCall() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "silent_hang"}});
        QVERIFY(route);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        AtTheSendWindow person(tmp, [](CliSendPreviewDialog& dlg) { dlg.findChild<QPushButton*>("cliPreviewStop")->click(); });
        const VerbSendResult r = transport.send(askRequest());
        QVERIFY(person.acted);
        QVERIFY(r.cancelled && !r.ok);
        QCOMPARE(r.callRecordId, std::string("call-1"));
        transport.recordOutcome({"cancelled", {}, {}, r.callRecordId});  // as the AI panel does; the record keeps the number
        QFile outcomes(QDir(CliStudioRoute::providerFolder(tmp.filePath("project"))).filePath("outcomes.jsonl"));
        QVERIFY(outcomes.open(QIODevice::ReadOnly));
        const auto line = mg::Json::parse(outcomes.readAll().trimmed().toStdString());
        QVERIFY(line.ok());
        QCOMPARE(line.value()["call_number"].asInt(), std::int64_t{1});
        QVERIFY2(r.callNote.find("Call 1 was started with Claude Code and counts as a call.") == 0, r.callNote.c_str());
        QCOMPARE(route->programStarts(), 1);
        QCOMPARE(startsIn(tmp).size(), person.before + 1);  // nothing was sent again
        QVERIFY(!route->sending());
    }
    // MG-4936: Stop holds from the press of Send on. The stand-in is slow to start: the send waits in the look at the environment,
    // which comes before the call is counted, until Stop was pressed.
    void earlyStopStartsNothing() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true);
        QVERIFY(route);
        std::atomic<bool> armed{false}, waits{false}, go{false};
        CliProgram p = *route->program();
        p.environmentSource = [&armed, &waits, &go, inner = p.environmentSource] {
            if (armed && QThread::currentThread() != qApp->thread()) {
                waits = true;
                for (int i = 0; i < 1000 && !go; ++i) QThread::msleep(10);
            }
            return inner();
        };
        route->setProgram(p);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        qsizetype before = 0;
        bool sent = false, stopped = false;
        QTimer person;
        connect(&person, &QTimer::timeout, &person, [&] {
            auto* dlg = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!dlg) return;
            if (!sent) {
                dlg->enterReading(12, 34);
                before = startsIn(tmp).size();
                sent = armed = true;
                dlg->sendButton()->click();
            } else if (waits && !stopped) {
                stopped = true;
                dlg->findChild<QPushButton*>("cliPreviewStop")->click();
                go = true;
            }
        });
        person.start(20);
        const VerbSendResult r = transport.send(askRequest());
        person.stop();
        QVERIFY(sent && stopped);
        QVERIFY(r.cancelled && !r.ok);
        QVERIFY2(r.callRecordId.empty(), r.callRecordId.c_str());
        QCOMPARE(r.callNote, std::string("The send was stopped before Claude Code started, so this request was not sent."));
        QCOMPARE(startsIn(tmp).size(), before);
        QCOMPARE(route->programStarts(), 0);
        auto next = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(next.ok());
        CliSendPreviewDialog dlg(*route, next.value());  // an old Stop doesn't stop the next send
        dlg.setSynchronous(true);
        dlg.enterReading(12, 34);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4936: Escape, then the close button, during a slow send: the window stays, the send finishes once, its reply is kept.
    void slowSendKeepsItsReply() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "slow:1500"}});
        QVERIFY(route);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        bool stayed = false;
        AtTheSendWindow person(tmp, [&](CliSendPreviewDialog& dlg) {
            QTest::keyClick(&dlg, Qt::Key_Escape);
            stayed = dlg.isVisible() && !dlg.close() && dlg.isVisible() && dlg.statusText() == kStillWorking;
        });
        const VerbSendResult r = transport.send(askRequest());
        QVERIFY(person.acted && stayed);
        QVERIFY2(r.ok && !r.cancelled, r.failureText.c_str());
        QCOMPARE(r.reply, std::string("Fake plan text for tests."));
        QCOMPARE(r.callRecordId, std::string("call-1"));
        QCOMPARE(route->programStarts(), 1);
        QCOMPARE(startsIn(tmp).size(), person.before + 1);
    }
    // MG-4936: the window that owns the send window is destroyed during a send, and takes it along. The program lives, and the
    // call is known as started: never "closed before Send".
    void destroyedWindowKeepsTheCall() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "silent_hang"}});
        QVERIFY(route);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        QPointer<QWidget> studio = new QWidget;
        studio->show();
        studio->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(studio));
        AtTheSendWindow person(tmp, [&](CliSendPreviewDialog&) { delete studio.data(); });
        const VerbSendResult r = transport.send(askRequest());
        QVERIFY(person.acted && !studio);
        QVERIFY(r.cancelled);
        QCOMPARE(r.callRecordId, std::string("call-1"));
        QVERIFY2(r.callNote.find("Call 1 was started with Claude Code") == 0, r.callNote.c_str());
        QCOMPARE(linesOf(QDir(CliStudioRoute::providerFolder(tmp.filePath("project"))).filePath("calls.jsonl")).size(), 1);
        QCOMPARE(route->programStarts(), 1);
        QVERIFY(!route->sending());
    }
    // MG-4936 with MG-4805: the window goes while the send asks its last question of the window's thread. The send ends, nothing is
    // started. Red without the window's own `closing`: both threads wait for each other, and the test runs into its time limit.
    void destroyedWindowEndsTheLastQuestion() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true);
        QVERIFY(route);
        std::atomic<bool> armed{false}, waits{false}, go{false};
        CliProgram p = *route->program();
        p.environmentSource = [&armed, &waits, &go, inner = p.environmentSource] {
            if (armed && QThread::currentThread() != qApp->thread()) {
                waits = true;
                for (int i = 0; i < 1000 && !go; ++i) QThread::msleep(10);
            }
            return inner();
        };
        route->setProgram(p);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        QPointer<QWidget> studio = new QWidget;
        studio->show();
        studio->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(studio));
        auto request = askRequest();
        request.lastCheck = [closing = std::make_shared<std::atomic<bool>>(false)] {  // the panel that asks stays
            return inWindowThread<mg::Status>(closing, [] { return mg::okStatus(); }, mg::Status::fail("closed", "closed"));
        };
        qsizetype before = -1;
        QTimer person;
        connect(&person, &QTimer::timeout, &person, [&] {
            auto* dlg = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!dlg) return;
            if (before < 0) {
                dlg->enterReading(12, 34);
                before = startsIn(tmp).size();
                armed = true;
                dlg->sendButton()->click();
            } else if (waits && studio) {
                go = true;
                delete studio.data();
            }
        });
        person.start(20);
        const VerbSendResult r = transport.send(request);
        person.stop();
        QVERIFY(!studio);
        QVERIFY(r.cancelled && !r.ok);
        QVERIFY2(r.callRecordId.empty(), r.callRecordId.c_str());
        QCOMPARE(startsIn(tmp).size(), before);
        QCOMPARE(route->programStarts(), 0);
        QVERIFY(!route->sending());
    }
    // MG-4936: the asking window owns the send window, also while another window is the active one; so closing the studio finds
    // a running send. Planted fault: the active window becomes the parent.
    void askingWindowOwnsTheSendWindow() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "slow:50"}});
        QVERIFY(route);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        transport.setProject("proj-1", tmp.filePath("project"));
        QWidget asking, other;
        asking.show();
        other.show();
        other.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&other));
        transport.setAskingWindow(&asking);
        QWidget* owner = nullptr;
        AtTheSendWindow person(tmp, [&](CliSendPreviewDialog& dlg) { owner = dlg.parentWidget(); });
        const VerbSendResult r = transport.send(askRequest());
        QVERIFY(person.acted && r.ok);
        QCOMPARE(owner, &asking);
    }
    // The window is closed before Send: the result says that nothing was sent.
    void closedBeforeSendSaysSo() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, false);
        QVERIFY(route);
        CliRouteVerbTransport transport(route, tmp.filePath("data"));
        QTimer::singleShot(100, qApp, [] {
            if (auto* dlg = QApplication::activeModalWidget()) QTest::keyClick(dlg, Qt::Key_Escape);
        });
        const VerbSendResult r = transport.send(askRequest());
        QVERIFY(r.cancelled && r.callRecordId.empty());
        QCOMPARE(r.callNote, std::string("The window was closed before Send, so this request was not sent."));
        QCOMPARE(startsIn(tmp).size(), 0);
    }
    // MG-4439 US3: figures that the person enters end the reading; its result never takes their place.
    void enteredFiguresEndTheReading() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_USAGE_DELAY_MS", "2000"}});
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(*route, p.value());
        dlg.show();
        QTRY_COMPARE_WITH_TIMEOUT(startsIn(tmp).size(), 1, 20000);
        dlg.findChild<QDoubleSpinBox*>("cliPreviewFiveHour")->setValue(12);
        dlg.findChild<QDoubleSpinBox*>("cliPreviewWeekly")->setValue(34);
        dlg.findChild<QPushButton*>("cliPreviewUseReadings")->click();
        const QString entered = QStringLiteral("Five-hour usage 12%, weekly usage 34% (source: entered");
        QVERIFY2(dlg.readingText().startsWith(entered), qPrintable(dlg.readingText()));
        QTest::qWait(2500);
        QVERIFY2(dlg.readingText().startsWith(entered), qPrintable(dlg.readingText()));
        QVERIFY(dlg.sendButton()->isEnabled());
        dlg.sendButton()->click();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.outcome().has_value(), 20000);
        QCOMPARE(dlg.outcome()->callRecord["usage"]["source"].asString(), std::string("entered"));
        QCOMPARE(startsIn(tmp).size(), 2);
    }
    // MG-4439 US3: figures entered before the consent count for the send that follows it, and no usage is read for them.
    void figuresEnteredBeforeTheConsentCount() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, false);
        QVERIFY(route);
        auto p = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        int asked = 0;
        CliSendPreviewDialog dlg(*route, p.value(), nullptr, [&asked](const QString&) { return ++asked == 1; });
        dlg.show();
        dlg.findChild<QDoubleSpinBox*>("cliPreviewFiveHour")->setValue(12);
        dlg.findChild<QDoubleSpinBox*>("cliPreviewWeekly")->setValue(34);
        dlg.findChild<QPushButton*>("cliPreviewUseReadings")->click();
        QVERIFY2(dlg.readingText().startsWith("Five-hour usage 12%, weekly usage 34% (source: entered"), qPrintable(dlg.readingText()));
        QTest::qWait(300);
        QCOMPARE(asked, 0);  // entering figures asks nothing and starts nothing
        QCOMPARE(startsIn(tmp), QStringList{});
        dlg.sendButton()->click();
        QTRY_VERIFY2_WITH_TIMEOUT(dlg.outcome().has_value(), qPrintable(dlg.statusText()), 20000);
        QCOMPARE(asked, 1);
        QCOMPARE(dlg.outcome()->callRecord["usage"]["source"].asString(), std::string("entered"));
        QCOMPARE(route->programStarts(), 1);
        QCOMPARE(startsIn(tmp).size(), 1);  // the send alone
        QVERIFY2(!startsIn(tmp)[0].contains("/usage"), qPrintable(startsIn(tmp)[0]));
    }
    void proofRunCallsLeftAndPersonalCap() {
        QTemporaryDir tmp;
        CliStudioRoute route(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route.choose(true).ok());
        {
            auto m = route.state().settings;
            m.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
            QVERIFY(route.setSettings(m).ok());
        }
        route.setProgram(fakeProgramFor(tmp.filePath("rec.json")));
        auto s = route.state().settings;
        s.proofRun = ProofRun::D;
        s.personalCallCap = 2;
        QVERIFY(route.setSettings(s).ok());
        auto p = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog dlg(route, p.value(), nullptr, [](const QString&) { return true; });
        QVERIFY(dlg.callsLeftText().contains("Calls left under your cap: 2"));
        QVERIFY(dlg.callsLeftText().contains("Proof D sends left: 4"));
        // MG-4775: a damaged record: no number is promised, and the window says why.
        {
            QFile f(route.proofBudgetFile());
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("damaged\n") == 8);
        }
        p = route.prepare("proj-1", tmp.filePath("project"), "create", "", "a song", mg::ai::SongContent::noSong());
        QVERIFY(p.ok());
        CliSendPreviewDialog damaged(route, p.value(), nullptr, [](const QString&) { return true; });
        QVERIFY2(damaged.callsLeftText().contains("Proof D sends left: not known (line 1 of proof-budget.jsonl is damaged"), qPrintable(damaged.callsLeftText()));
    }
    // MG-1303 (CAP-0017 AC-3): the program, its version, the folder and the command are read before Claude Code is on. What was not shown is
    // refused; nothing is started meanwhile. Planted fault: the box turns it on at once.
    void turnedOnAfterItsSummary() {
        QTemporaryDir tmp;
        const QString record = tmp.filePath("rec.json"), work = tmp.filePath("work");
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        CliProgram program = fakeProgramFor(record);
        program.workRoot = work;
        CliRouteSettingsPanel panel(route, [&](const QString&) -> std::optional<CliProgram> { return program; });
        auto* setup = panel.findChild<QLabel*>("cliRouteSetup");
        auto* turnOn = panel.findChild<QPushButton*>("cliRouteTurnOn");
        QVERIFY(setup && setup->isHidden() && turnOn && turnOn->isHidden());
        panel.chosenBox()->setChecked(true);
        QVERIFY(!route->state().chosen && !panel.chosenBox()->isChecked());
        QVERIFY(!setup->isHidden() && !turnOn->isHidden());
        for (const QString& part : {QDir::toNativeSeparators(program.program), QString("0.0.0-fake"), QDir::toNativeSeparators(work), QString("claude -p "),
                                    QString("--model <model>"), QString("--system-prompt <rules>"), QString("Input: <text>")})
            QVERIFY2(setup->text().contains(part), qPrintable(part + "\n" + setup->text()));
        // Another model since: the old text no longer counts, the new one is shown.
        auto s = route->state().settings;
        s.model = "claude-opus-5-5";
        QVERIFY(route->setSettings(s).ok());
        turnOn->click();
        QVERIFY(!route->state().chosen && panel.statusText().startsWith("cli.route.setup_not_shown"));
        QVERIFY2(setup->text().contains("--model claude-opus-5-5"), qPrintable(setup->text()));
        QVERIFY(!route->turnOn("").ok() && !route->state().chosen);
        turnOn->click();
        QVERIFY2(route->state().chosen && panel.chosenBox()->isChecked(), qPrintable(panel.statusText()));
        QVERIFY(setup->isHidden() && turnOn->isHidden());
        const std::string sha = route->setupSummary().sha256;
        QCOMPARE(route->state().setupSha256, sha);
        QVERIFY(route->settingsLog().filter(QString::fromStdString("setup summary " + sha + " confirmed by the person")).size() == 1);
        QVERIFY(!QFile::exists(record));  // the stand-in was never started
        // It stays on after a restart; turning it on again asks to read again.
        CliStudioRoute later(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(later.load().ok() && later.state().chosen && later.state().setupSha256 == sha);
        panel.chosenBox()->setChecked(false);
        QVERIFY(!route->state().chosen);
        panel.chosenBox()->setChecked(true);
        QVERIFY(!route->state().chosen && !setup->isHidden());
        // No program: said, and it can't be turned on.
        auto none = std::make_shared<CliStudioRoute>(tmp.filePath("other-route.json"), tmp.filePath("data2"));
        CliRouteSettingsPanel missing(none, [](const QString&) -> std::optional<CliProgram> { return std::nullopt; });
        missing.chosenBox()->setChecked(true);
        QVERIFY(!none->state().chosen && missing.findChild<QPushButton*>("cliRouteTurnOn")->isHidden());
        QVERIFY2(missing.statusText().contains("No AI connected"), qPrintable(missing.statusText()));
    }
    void settingsSectionOptInAndAnnounced() {
        QTemporaryDir tmp;
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        int finds = 0;
        CliRouteSettingsPanel panel(route, [&](const QString&) -> std::optional<CliProgram> {
            ++finds;
            return fakeProgramFor(tmp.filePath("rec.json"));
        });
        QVERIFY(!panel.chosenBox()->isChecked());  // never on by default
        {  // MG-3907: the fixed weekly stop row reads 100%; no label names the old 79%
            bool hundred = false, old = false;
            for (const QLabel* l : panel.findChildren<QLabel*>()) {
                hundred = hundred || l->text() == QStringLiteral("100% (fixed)");
                old = old || l->text().contains(QStringLiteral("79%"));
            }
            QVERIFY(hundred && !old);
        }
        QCOMPARE(finds, 0);                        // nothing looked for until the person asks
        panel.chosenBox()->setChecked(true);
        QVERIFY(!route->state().chosen);  // MG-1303: read first
        QCOMPARE(finds, 1);
        panel.findChild<QPushButton*>("cliRouteTurnOn")->click();
        QVERIFY(route->state().chosen);
        QVERIFY(panel.announcementText().contains("Claude Code (subscription) 0.0.0-fake"));
        // Missing program: the not-connected text.
        CliRouteSettingsPanel missing(route, [](const QString&) -> std::optional<CliProgram> { return std::nullopt; });
        missing.findProgram();
        QVERIFY(missing.statusText().contains("No AI connected. Connect Claude Code or choose local generation"));
        // Status line.
        ConnectionStatusIndicator ind({});
        ind.announceCliRoute("0.0.0-fake (Claude Code fake)", "claude-opus-5-5");
        QVERIFY2(ind.text().contains("Claude Code (subscription) 0.0.0-fake"), qPrintable(ind.text()));
        // The AI settings page shows the section only when given the route.
        AiSettingsDeps deps;
        deps.settingsFile = tmp.filePath("providers.ini");
        deps.detectOnOpen = false;
        deps.store = std::make_shared<MemoryStore>();
        deps.cliRoute = route;
        AiSettingsPage page(deps);
        QVERIFY(page.cliPanel());
        AiSettingsDeps plain;
        plain.settingsFile = tmp.filePath("providers.ini");
        plain.detectOnOpen = false;
        plain.store = std::make_shared<MemoryStore>();
        AiSettingsPage without(plain);
        QVERIFY(!without.cliPanel());
    }
    // MG-3449 FR-006, SC-001: a request with imported notes and no Yes of its own is refused before the send window opens:
    // nothing is started and no Yes is recorded. The Yes for this very text opens the window.
    void importedNotesNeedTheirOwnYes() {
        QTemporaryDir tmp;
        std::shared_ptr<CliStudioRoute> route = openCounted(tmp, true);
        QVERIFY(route);
        int windows = 0;
        CliRouteVerbTransport transport(route, tmp.filePath("data"), [&windows](CliSendPreviewDialog&) {
            ++windows;
            return std::optional<CliSendOutcome>();  // closed before Send
        });
        transport.setProject("proj-1", tmp.filePath("project"));
        const QString records = QDir(tmp.filePath("project")).filePath(QString::fromLatin1(mg::ai::sendrights::kFileName));
        const qsizetype before = startsIn(tmp).size();
        mg::ai::verbs::VerbRequest request = askRequest();
        request.textSha256 = "made-up hash of this text";
        request.material = {"smf-import", "made-up hash of the song"};
        VerbSendResult r = transport.send(request);
        QVERIFY(!r.ok);
        QCOMPARE(r.failureCode, std::string("send.rights_unconfirmed"));
        request.rights.emplace();
        request.rights->requestTextSha256 = "made-up hash of another text";
        request.rights->at = 1;
        r = transport.send(request);
        QVERIFY(!r.ok);
        QCOMPARE(r.failureCode, std::string("send.rights_unconfirmed"));
        QCOMPARE(windows, 0);
        QCOMPARE(startsIn(tmp).size(), before);
        QVERIFY(!QFile::exists(records));
        request.rights->requestTextSha256 = request.textSha256;
        r = transport.send(request);
        QVERIFY2(r.cancelled, r.failureText.c_str());
        QCOMPARE(windows, 1);
        QCOMPARE(linesOf(records).size(), 1);
        QCOMPARE(route->programStarts(), 0);
    }
    // MG-4999 US2 (300 ms instead of 300 s): the stand-in is silent before each of its three lines, as Claude Code is after its first
    // one. Each silence is said, the send goes on, Stop stays on, the end's sentence is the last, and nothing is started again.
    void eachLongSilenceIsSaid() {
        const auto run = noticeRun(300, "slow:1500");
        QCOMPARE(run.shown, 3);
        QVERIFY(run.stopOnWhileShown);
        QVERIFY2(run.finalStatus.startsWith("Call 1 finished"), qPrintable(run.finalStatus));
        QCOMPARE(run.starts, 1);
    }
    // MG-4999 US2: a silence that the window hears of after the end changes nothing (the synchronous window handles it only then).
    void silenceAfterTheEndIsDropped() {
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", "slow:1500"}});
        QVERIFY(route);
        CliProgram p = *route->program();
        p.noOutputMs = 300;
        route->setProgram(p);
        auto prepared = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        QVERIFY(prepared.ok());
        CliSendPreviewDialog dlg(*route, prepared.value());
        dlg.setSynchronous(true);
        dlg.show();
        QTRY_VERIFY_WITH_TIMEOUT(dlg.sendButton()->isEnabled() && dlg.readingText().startsWith(kUsageOk), 20000);
        QCOMPARE(dlg.pressSend(), QString("allow"));
        QTest::qWait(300);
        QVERIFY2(dlg.statusText().startsWith("Call 1 finished"), qPrintable(dlg.statusText()));
        QCOMPARE(route->programStarts(), 1);
    }
    // MG-4999 US2: output that comes in time: nothing is said.
    void noSilenceNoSentence() {
        const auto run = noticeRun(5000, "replay");
        QCOMPARE(run.shown, 0);
        QVERIFY2(run.finalStatus.startsWith("Call 1 finished"), qPrintable(run.finalStatus));
        QCOMPARE(run.starts, 1);
    }

private:
    struct NoticeRun {
        int shown = 0;
        bool stopOnWhileShown = false;
        QString finalStatus;
        int starts = 0;
    };
    // One send through the window with the given notice time and stand-in mode; counts how often the sentence
    // about a silence appears in the status while the send runs.
    static NoticeRun noticeRun(int noOutputMs, const char* mode) {
        NoticeRun out;
        QTemporaryDir tmp;
        auto route = openCounted(tmp, true, {{"FAKE_CLAUDE_MODE", mode}});
        if (!route) return out;
        CliProgram p = *route->program();
        p.noOutputMs = noOutputMs;
        route->setProgram(p);
        auto prepared = route->prepare("proj-1", tmp.filePath("project"), "create", "", "a funk song", mg::ai::SongContent::noSong());
        if (!prepared.ok()) return out;
        CliSendPreviewDialog dlg(*route, prepared.value());
        dlg.show();
        if (!QTest::qWaitFor([&] { return dlg.sendButton()->isEnabled() && dlg.readingText().startsWith(kUsageOk); }, 20000)) return out;
        dlg.sendButton()->click();
        bool was = false;
        QElapsedTimer limit;
        limit.start();
        while (!dlg.outcome().has_value() && limit.elapsed() < 30000) {
            QTest::qWait(10);
            const bool is = dlg.statusText().contains("has written nothing for");
            if (is && !was) {
                ++out.shown;
                out.stopOnWhileShown = dlg.findChild<QPushButton*>("cliPreviewStop")->isEnabled();
            }
            was = is;
        }
        QTest::qWait(200);  // a late notice would arrive here and must not replace the end's sentence
        out.finalStatus = dlg.statusText();
        out.starts = route->programStarts();
        return out;
    }
};

MG_QTEST_MAIN(test_cli_send_preview, TestCliSendPreview)
#include "test_cli_send_preview.moc"
