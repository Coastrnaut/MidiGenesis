#pragma once
// MG-4286, MG-4287: the studio window as a person finds it after a start, with a Claude key file of two accounts and
// another account's key in the credential store (a double in memory). A MOCK adapter behind the window's real provider
// chain notes whose key each request carries; a stand-in server on 127.0.0.1 does so for the requests that do not go
// through that chain (the batch), and no request can leave the computer (NoWayOut). All keys are invented and built at run
// time; the tests print the owner's name only, never a key. Nothing reaches a provider. Protocol evidence only, never a real model run.
#include <QCheckBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QNetworkProxy>
#include <QPlainTextEdit>
#include <QSettings>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "ai_answer_box.h"
#include "composer_session.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "mock_http_server.h"
#include "make_song_folder.h"
#include "panels.h"
#include "provider_studio.h"

namespace mgtest {

inline constexpr const char* kStudioModel = "claude-test-model";
inline const QString kAna = QStringLiteral("ana@example.com");  // the key file's first account
inline const QString kBob = QStringLiteral("bob@example.com");  // its second account
inline const QString kStored = QStringLiteral("stored");        // the Credential Manager key: another account
inline const QString kPasted = QStringLiteral("pasted");        // a key typed into the window
inline const QString kCredentialManager = QString::fromLatin1(mg::ai::kCredentialManagerAccount);

// An invented key per owner, built at run time.
inline QString keyOf(const QString& owner) {
    const char fill = owner == kAna ? 'A' : owner == kBob ? 'B' : owner == kStored ? 'S' : 'P';
    return QStringLiteral("sk-ant-api03-") + QString(40, QLatin1Char(fill));
}
// Whose key the text holds ("nobody": none of them).
inline QString ownerIn(const QString& text) {
    for (const QString& o : {kAna, kBob, kStored, kPasted})
        if (text.contains(keyOf(o))) return o;
    return QStringLiteral("nobody");
}

class AccountStore : public mg::qt::CredentialStore {  // never the machine's credential store
public:
    std::map<QString, QString> items;
    bool refuseWrites = false;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    mg::Result<bool> write(const QString& t, const QString& s) override {
        if (refuseWrites) return mg::Result<bool>::fail("cred.write_failed", "the store refused the entry (test)");
        items[t] = s;
        return true;
    }
    mg::Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

// The requests that reached the MOCK. It reports 1000 input and 200 output tokens for each: 0.006 USD at the test prices.
struct MockRequests {
    std::mutex m;
    QStringList owners;             // whose key each request carried, read at the send as the real adapter does
    std::string answer = "OK";
    std::atomic<bool> rejectKeys{false};  // answers every request like a provider that does not accept the key (401)
    std::atomic<bool> rateLimited{false};  // answers every request with "too many requests" (429)
    std::function<void()> beforeKey;  // MG-5429: runs on the sending thread after every check, directly before the key is read
    std::function<void()> onSend;   // runs on the sending thread while the request is "on its way"
    std::function<void(const mg::ai::StructuredRequest&, mg::ai::StructuredResponse&)> shape;  // MG-4735: changes an accepted answer
    QStringList list() {
        std::lock_guard<std::mutex> l(m);
        return owners;
    }
    int count() { return int(list().size()); }
    struct Adapter : mg::ai::ModelProvider {
        Adapter(MockRequests& r, const mg::qt::AdapterSpec& s)
            : requests(r), kind(s.kind), key(s.claude ? s.claude->credential : mg::qt::CredentialSource{}),
              maxTokens(s.claude ? s.claude->maxTokens : s.local ? s.local->maxTokens : 0) {}
        std::string name() const override { return "scripted-mock"; }
        bool isMock() const override { return true; }
        mg::ai::ProviderCapabilities capabilities() const override {
            auto c = kind == mg::ai::ProviderKind::Claude ? mg::ai::claudeCapabilities() : mg::ai::localCompatibleCapabilities(false);
            c.maxOutputTokens = maxTokens;
            return c;
        }
        mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
            if (requests.beforeKey) requests.beforeKey();
            const auto k = key ? key() : std::nullopt;
            if (k)
                if (auto f = mg::ai::refusedKey(req, k->trimmed().toStdString())) return mg::ai::failedResponse(*this, *f);  // as the real adapter
            {
                std::lock_guard<std::mutex> l(requests.m);
                requests.owners << (k ? ownerIn(*k) : QStringLiteral("nobody"));
            }
            if (requests.onSend) requests.onSend();
            mg::ai::StructuredResponse r;
            if (requests.rejectKeys) {
                r.isMock = true;
                r.providerKind = kind;
                r.failure = mg::ai::makeFailure(mg::ai::FailureKind::Authentication, "anthropic.authentication_error", "invalid key (test)", 401);
                return r;
            }
            if (requests.rateLimited) {
                r.isMock = true;
                r.providerKind = kind;
                r.failure = mg::ai::makeFailure(mg::ai::FailureKind::RateLimited, "provider.rate_limited", "too many requests (test)", 429, 30000);
                return r;
            }
            r.ok = true;
            r.isMock = true;
            r.providerName = name();
            r.providerKind = kind;
            r.model = req.model.empty() ? std::string(kStudioModel) : req.model;
            r.text = requests.answer;
            r.stopReason = mg::ai::StopReason::EndTurn;
            r.usage.reported = true;
            r.usage.inputTokens = 1000;
            r.usage.outputTokens = 200;
            if (requests.shape) requests.shape(req, r);
            return r;
        }
        MockRequests& requests;
        mg::ai::ProviderKind kind;
        mg::qt::CredentialSource key;
        int maxTokens;
    };
};

// A second lock beside the mocks: whatever is not addressed to this computer goes to a proxy that does not exist (127.0.0.1,
// port 9), so a fault that goes past a mock ends there and no request can leave the computer.
struct NoWayOut {
    QNetworkProxy before = QNetworkProxy::applicationProxy();
    NoWayOut() { QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, QStringLiteral("127.0.0.1"), 9)); }
    ~NoWayOut() { QNetworkProxy::setApplicationProxy(before); }
};

enum class KeyFile { None, TwoAccounts, Missing };
enum class Way { Claude, Local };

struct Start {
    KeyFile file = KeyFile::None;
    QString chosen;                 // the stored choice of an account
    bool storedKey = true;
    Way way = Way::Claude;
    bool workspace = true;
    bool priced = true;
    int maxRequests = 0;            // the Provider studio's limits (0 = unlimited)
    qint64 maxTokens = 0;
    double maxCost = 0;
    bool paidAddress = false;       // Claude at its own address (MG-4379): never reached, the MOCK answers
    QString lostLine;               // MG-4379: a stored line that is gone when the window opens
    std::optional<QDateTime> startedAt;  // the window's start time; empty = now
    QString song = QStringLiteral("song");  // MG-4650: the song folder (<song>.mgworkspace) under the same install
    QString install;                // MG-5309: the folder of the settings and the library, shared with another process; empty = its own
    enum class Launch { No, Person, SmokeTest } launch = Launch::No;  // MG-5309: MainWindow::launch, as the program starts
    QString shell = QStringLiteral("studio2");  // MG-4286: "classic" = the classic window
};

struct StudioWindow {
    NoWayOut noWayOut;
    QTemporaryDir d;
    MockHttpServer server;          // the address in the settings; only a batch really goes there
    MockRequests requests;          // before the window: the window's requests use it until they end
    std::shared_ptr<AccountStore> keys = std::make_shared<AccountStore>();
    std::unique_ptr<mg::gui::MainWindow> w;

    QString install;
    QString at(const QString& name) const { return install.isEmpty() ? d.filePath(name) : QDir(install).filePath(name); }
    QString ini() const { return at("settings.ini"); }
    QString keyFile() const { return at("my-accounts.txt"); }
    QString songName = QStringLiteral("song");
    QString database() const { return at(songName + ".mgworkspace") + "/" + QString::fromLatin1(mg::ws::kDatabaseFileName); }
    mg::qt::ProviderSettings stored() const {
        QSettings s(ini(), QSettings::IniFormat);
        return mg::qt::loadProviderSettings(s);
    }
    void setLimits(const Start& how) {
        mg::qt::StudioProviderPrefs p;
        if (how.priced) {
            p.priceModel = kStudioModel;
            p.inputPerMTok = 3.0;
            p.outputPerMTok = 15.0;
        }
        p.budgetMaxRequests = how.maxRequests;
        p.budgetMaxTotalTokens = how.maxTokens;
        p.budgetMaxCost = how.maxCost;
        QSettings s(ini(), QSettings::IniFormat);
        mg::qt::saveStudioProviderPrefs(s, p);
        s.sync();
    }
    void open(const Start& how) {
        install = how.install;
        if (how.file == KeyFile::TwoAccounts) {
            QFile f(keyFile());
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write((kAna + "\n" + keyOf(kAna) + "\n\n" + kBob + "\n" + keyOf(kBob) + "\n").toLatin1());
        }
        const QString address = QStringLiteral("http://127.0.0.1:%1").arg(server.port());
        mg::qt::ProviderSettings p;
        p.provider = how.way == Way::Claude ? mg::qt::ProviderChoice::Claude : mg::qt::ProviderChoice::LocalCompatible;
        p.claudeModel = kStudioModel;
        if (!how.paidAddress) p.claudeEndpoint = address;
        p.localModel = kStudioModel;
        p.localEndpoint = address + "/v1";
        p.limits.maxOutputTokens = 1000;
        p.batchOptIn = true;
        if (how.file != KeyFile::None) p.keyFilePath = keyFile();
        p.selectedAccount = how.chosen;
        mg::qt::NetworkSettings n;
        n.mode = how.paidAddress ? mg::qt::NetworkMode::ApprovedRemote : mg::qt::NetworkMode::LocalOnly;
        if (how.paidAddress) n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        {
            QSettings s(ini(), QSettings::IniFormat);
            mg::qt::saveProviderSettings(s, p);
            mg::qt::saveNetworkSettings(s, n);
            s.sync();
        }
        setLimits(how);
        if (!how.lostLine.isEmpty()) {
            QSettings s(ini(), QSettings::IniFormat);
            QVERIFY2(s.contains(how.lostLine), qPrintable("precondition: " + how.lostLine + " is stored"));
            s.remove(how.lostLine);
            s.sync();
        }
        if (how.storedKey) keys->items[QString::fromLatin1(mg::qt::kClaudeCredentialTarget)] = keyOf(kStored);
        mg::gui::MainWindow::Options o;
        o.settingsFile = ini();
        o.journalPath = at("recovery.mgj");
        o.libraryPath = at("library.sqlite");
        o.extensionDir = at("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = how.shell;
        songName = how.song;
        if (how.workspace) o.workspaceDir = at(songName + ".mgworkspace");
        // launch() opens the folder and never makes a song (MG-4856).
        if (how.workspace && how.launch != Start::Launch::No && !QFileInfo::exists(o.workspaceDir)) QVERIFY(mgtest::newSongFolder(o.workspaceDir));
        o.credentialStore = keys;
        o.startedAt = how.startedAt;
        // What launch() shows comes from its timer, so after the adapter below is in place.
        w = how.launch == Start::Launch::No ? std::make_unique<mg::gui::MainWindow>(o)
                                            : mg::gui::MainWindow::launch(o, how.launch == Start::Launch::SmokeTest);
        w->providerFactory().setAdapterBuilder([this](const mg::qt::AdapterSpec& s) -> std::unique_ptr<mg::ai::ModelProvider> {
            return std::make_unique<MockRequests::Adapter>(requests, s);
        });
        const auto yes = [](const mg::qt::ConsentRequest&) { return mg::qt::ConsentScope::Session; };
        w->setConsentPrompter(yes);
        w->models()->setAccountAsk([](const QString&) { return false; });  // MG-5429: a test that changes the account answers it itself
        w->providerStudio()->setConsentPrompter(yes);
        w->consentStore().grant(mg::qt::consentRequestFor(stored()), mg::qt::ConsentScope::Session);
        if (how.way == Way::Local) {  // the Models panel's fields of the local server
            w->models()->setEndpoint(address + "/v1");
            w->models()->setModelName(kStudioModel);
        }
    }

    // Generate > Compose with "plan with a model" ticked, where the dialog offers it. Returns the dialog's note on it.
    QString compose() {
        mg::gui::CompositionWizard dialog;
        w->configureWizard(dialog);
        dialog.promptEdit()->setPlainText(QStringLiteral("synthwave at 100 bpm in E minor, 1 minute"));
        dialog.applyPrompt();
        const QString note = dialog.llmCheck()->toolTip();
        if (dialog.llmCheck()->isEnabled()) {
            dialog.llmCheck()->setChecked(true);
            const int job = w->composeFromWizard(dialog);
            if (job > 0) (void)w->jobs()->waitFor(job, 60000);
            QTest::qWait(200);  // the finished handler runs on the window's thread after the job (a queued signal)
        }
        return note;
    }
    // The Composer session dock: "use the provider" ticked, then "start from the plan". Waits for the end of the run. After another AI was
    // chosen the page still names the old one, and this fails: the test says so first with sessionNoticesTheNewAi().
    void runSession(int providerCalls = 1) {
        auto* session = w->composerSession();
        w->mglEditor()->setPlanText(QStringLiteral(
            "MGL 1\nCOMPOSITION \"Session fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
            "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
            "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK DRUMS { ENGINE drums_rock; ROLE drums; CHANNEL 10 }\n"));
        session->providerCheck()->setChecked(true);
        session->callsBox()->setValue(providerCalls);
        session->answerBox()->setQuestionRunner([](const QString&) { return true; });  // MG-5293: the unused answer of the run before may go
        QVERIFY2(session->startFromPlan(), qPrintable(session->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!session->isRunning(), 60000);
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    }

    // MG-4844: the first press after a change of the AI sends nothing and names the new one; the next runSession() goes on with it.
    // MG-5429: after a change of the account the question is asked at each press until it is answered with Yes.
    void sessionNoticesTheNewAi() {
        auto* session = w->composerSession();
        session->answerBox()->setQuestionRunner([](const QString&) { return true; });
        const int before = requests.count();
        QVERIFY(!session->startFromPlan());
        QVERIFY2(session->statusText().startsWith(QStringLiteral("Nothing was started or sent: ")), qPrintable(session->statusText()));
        QCOMPARE(requests.count(), before);
    }

    // The song's cost record of this window, read over a connection of its own (any thread).
    std::vector<mg::ws::ProviderAttemptRecord> songRecord() const { return songRecord(w->spendPeriod().toStdString()); }
    std::vector<mg::ws::ProviderAttemptRecord> songRecord(const std::string& period) const {
        auto store = mg::ws::SqliteWorkspaceStore::open(database().toStdString(), mg::ws::SqliteOptions{});
        if (!store.ok()) return {};
        mg::ws::ProviderBudgetLedger ledger(*store.value());
        auto rows = ledger.attempts(period);
        return rows.ok() ? rows.value() : std::vector<mg::ws::ProviderAttemptRecord>{};
    }

    // From now on the song's cost record refuses new entries (a trigger in the test database).
    void refuseEntries() const {
        {
            auto db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("refuse_entries"));
            db.setDatabaseName(database());
            QVERIFY(db.open());
            QSqlQuery q(db);
            QVERIFY2(q.exec(QStringLiteral("CREATE TRIGGER test_no_entry BEFORE INSERT ON provider_attempts "
                                           "BEGIN SELECT RAISE(ABORT, 'no entry possible (test)'); END")),
                     qPrintable(q.lastError().text()));
        }
        QSqlDatabase::removeDatabase(QStringLiteral("refuse_entries"));
    }

    // The message says who, which file and why, that nothing was sent and that no other key was used; no key, no path.
    void saysRefusal(const QString& said, const QString& who, const char* why) const {
        QVERIFY2(said.contains(who) && said.contains("my-accounts.txt") && said.contains(QLatin1String(why)), qPrintable(said));
        QVERIFY2(said.contains("nothing was sent") && said.contains("no other key was used"), qPrintable(said));
        QVERIFY2(!said.contains("sk-ant") && !said.contains(d.path()) && !said.contains(QDir::toNativeSeparators(d.path())), "a key or a path is shown");
    }
};

}  // namespace mgtest
