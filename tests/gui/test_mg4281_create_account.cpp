// MG-4281: the Create page uses the Claude account the person chose, or refuses by name.
// The person's way: the studio window offscreen over a real song, a key file with two accounts, another key in the
// credential store (a double in memory), and "Ask AI for a plan" on the Create page. A MOCK adapter behind the window's
// real provider chain notes whose key each request carries. All keys are invented and built at run time; the tests print
// only the owner's name, never a key. Nothing is contacted. Protocol evidence only, never a real model run.
#include "mg_test_main.h"
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QLineEdit>
#include <QPointer>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <map>
#include <memory>
#include <mutex>

#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "connect_claude_dialog.h"
#include "context_ai_actions.h"
#include "mainwindow.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "panels.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kModel = "claude-test-model";
const QString kAna = QStringLiteral("ana@example.com");  // the key file's first account
const QString kBob = QStringLiteral("bob@example.com");  // its second account
const QString kStored = QStringLiteral("stored");        // the Credential Manager key: another account
const QString kPasted = QStringLiteral("pasted");        // a key typed into Connect AI
const QString kCredentialManager = QString::fromLatin1(ai::kCredentialManagerAccount);

// An invented key per owner, built at run time.
QString keyOf(const QString& owner) {
    return QStringLiteral("sk-ant-api03-") + QString(40, owner == kAna ? QLatin1Char('A') : owner == kBob ? QLatin1Char('B') : owner == kStored ? QLatin1Char('S') : QLatin1Char('P'));
}
QString ownerOf(const QString& key) {
    for (const QString& o : {kAna, kBob, kStored, kPasted})
        if (key == keyOf(o)) return o;
    return QStringLiteral("unknown");
}

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK of the model list, for Connect AI
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {ai::ProviderFailure{},
                R"({"data":[{"id":"claude-opus-mock-8","display_name":"Claude Opus Mock 8","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
                R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})"};
    }
    bool isMock() const override { return true; }
};

std::string planText() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

// Whose key each request carried ("nobody": no key). Read at the send, as the real adapter does.
struct Requests {
    std::mutex m;
    QStringList owners;
    QStringList list() {
        std::lock_guard<std::mutex> l(m);
        return owners;
    }
    struct Adapter : ai::ModelProvider {
        Adapter(Requests& r, qt::CredentialSource k) : requests(r), key(std::move(k)) {}
        std::string name() const override { return "scripted-claude-mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            const auto k = key ? key() : std::nullopt;
            {
                std::lock_guard<std::mutex> l(requests.m);
                requests.owners << (k ? ownerOf(*k) : QStringLiteral("nobody"));
            }
            ai::StructuredResponse r;
            r.ok = true;
            r.isMock = true;
            r.providerName = name();
            r.providerKind = ai::ProviderKind::Claude;
            r.model = req.model;
            r.text = planText();
            r.stopReason = ai::StopReason::EndTurn;
            r.usage.reported = true;
            r.usage.inputTokens = 700;
            r.usage.outputTokens = 120;
            return r;
        }
        Requests& requests;
        qt::CredentialSource key;
    };
};

enum class KeyFile { None, TwoAccounts, Missing, NoAccounts, TooLarge };

// The studio as the person finds it after a start with these settings.
struct Studio {
    QTemporaryDir d;
    Requests requests;  // before the window: the window's requests use it until they end
    std::shared_ptr<MemoryStore> keys = std::make_shared<MemoryStore>();
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;

    QString ini() const { return d.filePath("settings.ini"); }
    QString keyFile() const { return d.filePath("my-accounts.txt"); }
    qt::ProviderSettings stored() const {
        QSettings s(ini(), QSettings::IniFormat);
        return qt::loadProviderSettings(s);
    }
    void writeSettings(KeyFile file, const QString& chosen, int maxRequests) {
        if (file == KeyFile::TwoAccounts || file == KeyFile::NoAccounts || file == KeyFile::TooLarge) {
            QFile f(keyFile());
            QVERIFY(f.open(QIODevice::WriteOnly));
            if (file == KeyFile::TwoAccounts) f.write((kAna + "\n" + keyOf(kAna) + "\n\n" + kBob + "\n" + keyOf(kBob) + "\n").toLatin1());
            else if (file == KeyFile::NoAccounts) f.write("# no account yet\n");
            else f.write(QByteArray(int(ai::kMaxKeyFileBytes) + 10, '#'));
        }
        qt::ProviderSettings p;
        p.provider = qt::ProviderChoice::Claude;
        p.claudeModel = kModel;
        p.limits.maxOutputTokens = 1000;
        if (file != KeyFile::None) p.keyFilePath = keyFile();
        p.selectedAccount = chosen;
        qt::NetworkSettings n;
        n.mode = qt::NetworkMode::ApprovedRemote;
        n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
        qt::StudioProviderPrefs limits;
        limits.budgetMaxRequests = maxRequests;
        limits.budgetMaxCost = 5.0;
        limits.priceModel = kModel;
        limits.inputPerMTok = 10.0;
        limits.outputPerMTok = 50.0;
        QSettings s(ini(), QSettings::IniFormat);
        qt::saveProviderSettings(s, p);
        qt::saveNetworkSettings(s, n);
        qt::saveStudioProviderPrefs(s, limits);
        s.sync();
    }
    void open(KeyFile file, const QString& chosen, bool storedKey = true, int maxRequests = 0) {
        writeSettings(file, chosen, maxRequests);
        if (QTest::currentTestFailed()) return;
        if (storedKey) keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] = keyOf(kStored);
        MainWindow::Options o;
        o.settingsFile = ini();
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song.mgworkspace");
        o.credentialStore = keys;
        w = std::make_unique<MainWindow>(o);
        w->providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& s) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Requests::Adapter>(requests, s.claude ? s.claude->credential : qt::CredentialSource{});
        });
        w->consentStore().grant(qt::consentRequestFor(stored()), qt::ConsentScope::Session);
        conn = findStudioAiConnection(w.get());
        QVERIFY(conn);
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        BriefPanel* brief = nullptr;
        for (int i = 0; i < tabs->count(); ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("brief")) brief = qobject_cast<BriefPanel*>(tabs->widget(i));
        QVERIFY(brief);
        composer::SongBrief b;
        b.prompt = "A bright pop song with a clear chorus.";
        b.tempo = 110;
        brief->setBrief(b);
    }
    AiSongFlow* flow() { return w->studioShell()->aiSongFlow(); }
    // "Ask AI for a plan" (or "Ask for a new plan"); true when a request was started.
    bool ask() {
        const bool started = flow()->askForPlan();
        flow()->waitForIdle();
        for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
        return started;
    }
    // Asks, and checks that nothing was sent and that the one message says who, which file and why, without a key or a path.
    void askIsRefused(const QString& who, const char* why) {
        const int before = int(requests.list().size());
        const bool started = ask();
        QVERIFY2(int(requests.list().size()) == before, qPrintable("a request carried the key of: " + requests.list().join(", ")));
        QVERIFY(!started);
        const QString said = flow()->fallbackReason();
        QVERIFY2(said.contains(who) && said.contains("my-accounts.txt") && said.contains(QLatin1String(why)), qPrintable(said));
        QVERIFY2(said.contains("nothing was sent") && said.contains("no other key was used"), qPrintable(said));
        QVERIFY2(flow()->statusText().contains(said), qPrintable(flow()->statusText()));
        QVERIFY(!said.contains("sk-ant") && !said.contains(d.path()) && !said.contains(QDir::toNativeSeparators(d.path())));
    }
};
orch::ContextProviderCall regionCall(StudioAiConnection& connection) {
    orch::ContextProviderCall call;
    const auto connected = connection.peek(qt::ProviderEntryPoint::StudioComposeClaude);  // MG-4844: the model it is made for
    call.providerProfile = connected.profileId.toStdString();
    call.model = connected.model.toStdString();
    call.content = mg::ai::SongContent::noSong();
    call.action = "revise";
    call.role = "melody";
    call.payload = R"({"schema":"test"})";
    return call;
}
}  // namespace

class TestMg4281CreateAccount : public QObject {
    Q_OBJECT
private slots:
    void chosenAccountUsed();
    void firstAccountUsed();
    void credentialManagerChoiceUsed();
    void switchHoldsForNextRequest();
    void regionActionUsesChosenAccount();
    void missingKeyFileRefused_data();
    void missingKeyFileRefused();
    void emptyKeyFileRefused();
    void unreadableKeyFileRefused();
    void accountNotInFileRefused();
    void rejectedAccountsRefused();
    void removedStoredKeyRefused();
    void connectSelectsPastedKey();
    void connectUndoneKeepsChoice();
};

// US1-1: the second account of the file is chosen, another account's key is stored: the request carries the chosen one's.
void TestMg4281CreateAccount::chosenAccountUsed() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kBob);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.ask(), qPrintable(s.flow()->statusText()));
    QCOMPARE(s.requests.list(), QStringList{kBob});
}

// US1-2: a key file and no pick: its first account, as the user guide says.
void TestMg4281CreateAccount::firstAccountUsed() {
    Studio s;
    s.open(KeyFile::TwoAccounts, QString());
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.ask(), qPrintable(s.flow()->statusText()));
    QCOMPARE(s.requests.list(), QStringList{kAna});
}

// US1-3, and the edge case without a key file: the Credential Manager key where it is the choice (control).
void TestMg4281CreateAccount::credentialManagerChoiceUsed() {
    for (const KeyFile file : {KeyFile::TwoAccounts, KeyFile::None}) {
        Studio s;
        s.open(file, file == KeyFile::None ? QString() : kCredentialManager);
        if (QTest::currentTestFailed()) return;
        QVERIFY2(s.ask(), qPrintable(s.flow()->statusText()));
        QCOMPARE(s.requests.list(), QStringList{kStored});
    }
}

// US1-4 and FR-005: each switch holds from the next request on, and does not start the request limit again.
void TestMg4281CreateAccount::switchHoldsForNextRequest() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kAna, true, 3);
    if (QTest::currentTestFailed()) return;
    s.w->models()->setAccountAsk([](const QString&) { return true; });  // MG-5429: the person agrees to each new account
    s.ask();
    QVERIFY(s.w->models()->switchAccount(kBob));
    s.ask();
    QVERIFY(s.w->models()->switchAccount(kCredentialManager));
    s.ask();
    QCOMPARE(s.requests.list(), (QStringList{kAna, kBob, kStored}));
    QVERIFY(s.w->models()->switchAccount(kAna));
    s.ask();  // the fourth request of a session limited to three
    QCOMPARE(s.requests.list().size(), 3);
}

// FR-001: Vary, Regenerate and Revise with AI go through the same connection.
void TestMg4281CreateAccount::regionActionUsesChosenAccount() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kBob);
    if (QTest::currentTestFailed()) return;
    (void)s.conn->contextReply(regionCall(*s.conn));  // the MOCK's answer is no role result; only whose key was used counts here
    QCOMPARE(s.requests.list(), QStringList{kBob});
}

// US2-1: the file is gone; another key is stored. Nothing is sent, and the message says who, which file and why.
void TestMg4281CreateAccount::missingKeyFileRefused_data() {
    QTest::addColumn<QString>("chosen");
    QTest::addColumn<QString>("who");
    QTest::newRow("an account was picked") << kBob << kBob;
    QTest::newRow("no account was picked") << QString() << QStringLiteral("first account");
}
void TestMg4281CreateAccount::missingKeyFileRefused() {
    QFETCH(QString, chosen);
    QFETCH(QString, who);
    Studio s;
    s.open(KeyFile::Missing, chosen);
    if (QTest::currentTestFailed()) return;
    s.askIsRefused(who, "does not exist");
}

// US2-2: the file holds no account.
void TestMg4281CreateAccount::emptyKeyFileRefused() {
    Studio s;
    s.open(KeyFile::NoAccounts, kBob);
    if (QTest::currentTestFailed()) return;
    s.askIsRefused(kBob, "account");
}

// US2-2: the file is there and the studio cannot read it (here: far larger than a key file may be).
void TestMg4281CreateAccount::unreadableKeyFileRefused() {
    Studio s;
    s.open(KeyFile::TooLarge, kBob);
    if (QTest::currentTestFailed()) return;
    s.askIsRefused(kBob, "larger than");
}

// US2-3: the file holds other accounts; none of them is used in place of the chosen one.
void TestMg4281CreateAccount::accountNotInFileRefused() {
    Studio s;
    s.open(KeyFile::TwoAccounts, QStringLiteral("carol@example.com"));
    if (QTest::currentTestFailed()) return;
    s.askIsRefused(QStringLiteral("carol@example.com"), "not in the key file");
    if (QTest::currentTestFailed()) return;
    // Vary, Regenerate and Revise with AI say it too, and work again once a usable account is chosen.
    auto* actions = s.w->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(actions && actions->providerAvailable());
    const auto refused = s.conn->contextReply(regionCall(*s.conn));
    QVERIFY(!refused.ok() && QString::fromStdString(refused.error().message).contains("carol@example.com"));
    QCOMPARE(s.requests.list(), QStringList());
    QVERIFY(s.w->models()->switchAccount(kAna));
    (void)s.conn->contextReply(regionCall(*s.conn));
    QCOMPARE(s.requests.list(), QStringList{kAna});
}

// Edge case: Compose found every account rejected. A connection and an API session kept from before are not handed out.
void TestMg4281CreateAccount::rejectedAccountsRefused() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kBob);
    if (QTest::currentTestFailed()) return;
    QVERIFY2(s.ask(), qPrintable(s.flow()->statusText()));
    const QString problem = s.conn->buildVerbApiRoute();
    QVERIFY2(problem.isEmpty() && s.conn->verbApiRoute(), qPrintable(problem));
    // Edge cases: Compose moved on to the next account after one 401 (it says so), and the file was deleted while the studio is
    // open: the account now active in the Models panel is used.
    s.w->models()->setAccountAsk([](const QString&) { return true; });  // MG-5429: the person agrees to the next account
    QVERIFY(s.w->models()->accountPool()->failoverFromActive());
    QVERIFY(QFile::remove(s.keyFile()));
    s.ask();
    QCOMPARE(s.requests.list(), (QStringList{kBob, kAna}));
    while (s.w->models()->accountPool()->failoverFromActive()) {}  // what Compose does after each 401
    s.askIsRefused(kBob, "rejected");
    QVERIFY(!s.conn->verbApiRoute());
    QVERIFY(s.conn->buildVerbApiRoute().contains("rejected"));
}

// Edge case: the Credential Manager key is the choice and is gone: the key file's accounts are not used instead.
void TestMg4281CreateAccount::removedStoredKeyRefused() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kCredentialManager, false);
    if (QTest::currentTestFailed()) return;
    QVERIFY(!s.ask());
    QCOMPARE(s.requests.list(), QStringList());
    QVERIFY2(s.flow()->fallbackReason().contains("no Claude key is stored"), qPrintable(s.flow()->fallbackReason()));
}

// US3-1: a key file is loaded; the person pastes another key into Connect AI: that key is the choice from then on.
void TestMg4281CreateAccount::connectSelectsPastedKey() {
    Studio s;
    s.open(KeyFile::TwoAccounts, kBob);
    if (QTest::currentTestFailed()) return;
    s.conn->setModelsPortFactory([] { return std::make_shared<MockModels>(); });
    s.conn->noteClaudeAccepted();
    QPointer<ConnectClaudeDialog> dialog = s.conn->createConnectDialog(s.w.get());
    bool connected = false;
    QObject::connect(dialog.data(), &ConnectClaudeDialog::connected, s.w.get(), [&connected] { connected = true; });
    dialog->findChild<QLineEdit*>("connectClaudeKey")->setText(keyOf(kPasted));
    dialog->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(connected, 10000);
    if (dialog) dialog->close();
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    QCOMPARE(s.stored().keyFilePath, s.keyFile());  // the file stays loaded
    // Connect also chose another model. The cost limit of 5 USD holds for it too and refuses a model without a price, so the
    // person enters its price first (Provider studio, Cost and budget).
    {
        QSettings f(s.ini(), QSettings::IniFormat);
        qt::StudioProviderPrefs limits = qt::loadStudioProviderPrefs(f);
        QCOMPARE(limits.budgetMaxCost, 5.0);
        limits.priceModel = s.stored().claudeModel;
        qt::saveStudioProviderPrefs(f, limits);
        f.sync();
    }
    QVERIFY2(s.ask(), qPrintable(s.flow()->statusText()));
    // The refusal, if any, is named once (lead, 23 December: budget.cost was only read from the code).
    QVERIFY2(s.requests.list().size() == 1, qPrintable("refused: " + s.flow()->fallbackReason() + " | " + s.flow()->statusText()));
    QCOMPARE(s.requests.list(), QStringList{kPasted});
}

// US3-2: the same step undone because a later one failed: the earlier choice and the earlier key are back.
void TestMg4281CreateAccount::connectUndoneKeepsChoice() {
    Studio s;
    s.writeSettings(KeyFile::TwoAccounts, kBob, 0);
    if (QTest::currentTestFailed()) return;
    const QString target = QString::fromLatin1(qt::kClaudeCredentialTarget);
    s.keys->items[target] = keyOf(kStored);
    qt::StudioConnectCommitPort port(s.keys, std::make_shared<qt::ConsentStore>(s.d.filePath("consent.ini")), s.ini());
    ai::ListedClaudeModel model;
    model.id = "claude-opus-mock-8";
    QVERIFY(port.storeKey(keyOf(kPasted).toStdString()).ok());
    QVERIFY(port.applyProfile(model).ok());
    QCOMPARE(s.stored().selectedAccount, kCredentialManager);
    port.rollback();
    QCOMPARE(s.stored().selectedAccount, kBob);
    QCOMPARE(ownerOf(s.keys->items[target]), kStored);
}

MG_QTEST_MAIN(test_mg4281_create_account, TestMg4281CreateAccount)
#include "test_mg4281_create_account.moc"
