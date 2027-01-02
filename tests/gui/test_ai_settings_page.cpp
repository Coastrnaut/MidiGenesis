// MG-591 AI settings page: replace, test and remove the Claude key (in-memory store here; the real Credential Manager
// removal is proven in test_ai_account), set, detect and remove the local connection, and the "what is sent and to
// whom" text generated from the payload policy. Detection uses a scripted runner (labelled mock): no LM Studio, no
// loopback request, never port 1234. Settings go to a temporary INI file. Offscreen; no window is shown on screen.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUuid>
#include <QtTest>
#include <atomic>
#include <map>

#include "ai_settings_page.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"

using namespace mg;
using namespace mg::qt;
using mg::gui::AiSettingsDeps;
using mg::gui::AiSettingsPage;

namespace {
QString fakeKey() { return "sk-ant-fake-" + QUuid::createUuid().toString(QUuid::Id128) + "-notreal"; }

class MemoryStore : public CredentialStore {
public:
    std::map<QString, QString> items;
    bool refuseRemove = false;
    bool locked = false;  // nothing can be read or deleted
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return locked || it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        const auto v = validateStoredSecret(t, s);  // MG-4613: the check of the real stores
        if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
        items[t] = v.value();
        return true;
    }
    Result<bool> remove(const QString& t) override {
        if (refuseRemove || locked) return Result<bool>::fail("cred.delete_failed", "the store refused the delete (test)");
        return items.erase(t) > 0;
    }
    QString backendName() const override { return "memory (test)"; }
};

// Scripted detection (mock): the owner-shaped result, never a request.
LocalDetectResult ownerFound(const LocalDetectOptions& o, const std::atomic<bool>&) {
    LocalModelFacts m;
    m.id = "qwen/qwen3.8-27b";
    m.displayName = "qwen/qwen3.8-27b";
    m.type = "llm";
    m.loaded = m.loadedKnown = true;
    m.loadedContextTokens = 66048;
    m.baseUrl = "http://127.0.0.1:1234/v1";
    m.source = ListSource::NativeV0;
    LocalDetectResult r;
    r.trigger = o.trigger;
    r.state = DetectState::Found;
    r.models = {m};
    r.offer = chooseOffer(r.models, o.deriver);
    return r;
}
}  // namespace

class TestAiSettingsPage : public QObject {
    Q_OBJECT
private slots:
    void init();
    void keyReplaceTestRemove();
    void detectOnOpenAndUseOffer();
    void offlineStopsTheLook();
    void localSaveAndRemove();
    void localTokenThatStaysIsNamed();
    void lockedStoreIsNotReportedAsEmpty();
    void pinnedModelIsSavedAndCleared();
    void privacyTextFollowsProvider();
    void grammarOptionsAreSavedAndFollowTheServer();
    void outcomesArePostedAndKeyNeverShown();
    void keyActionsAreReachedByKeyboard();

private:
    std::unique_ptr<QTemporaryDir> dir_;
    std::shared_ptr<MemoryStore> store_;
    std::vector<std::pair<QString, bool>> posts_;
    std::atomic<int> detects_{0};
    AiSettingsDeps deps(bool detectOnOpen = false) {
        AiSettingsDeps d;
        d.store = store_;
        d.settingsFile = dir_->filePath("settings.ini");
        d.post = [this](const QString& t, bool a) { posts_.push_back({t, a}); };
        d.detectRunner = [this](const LocalDetectOptions& o, const std::atomic<bool>& c) {
            ++detects_;
            return ownerFound(o, c);
        };
        d.detectOnOpen = detectOnOpen;
        return d;
    }
};

void TestAiSettingsPage::init() {
    dir_ = std::make_unique<QTemporaryDir>();
    store_ = std::make_shared<MemoryStore>();
    posts_.clear();
    detects_ = 0;
}

void TestAiSettingsPage::keyReplaceTestRemove() {
    auto d = deps();
    std::atomic<int> tested{0};
    d.keyTester = [&tested](const QString& k) {
        ++tested;
        return KeyTestResult{k.startsWith("sk-ant-fake-"), "key.valid", "Claude accepted the key."};
    };
    AiSettingsPage page(d);
    QVERIFY(page.findChild<QLineEdit*>("aiKeyInput")->echoMode() == QLineEdit::Password);
    QVERIFY(page.replaceKey("short").contains("not stored"));
    QVERIFY(store_->items.empty());
    const QString key = fakeKey();
    page.findChild<QLineEdit*>("aiKeyInput")->setText(key);
    QTest::mouseClick(page.findChild<QPushButton*>("aiKeyReplace"), Qt::LeftButton);
    QCOMPARE(store_->items[QString(kClaudeCredentialTarget)], key);
    QVERIFY(page.findChild<QLineEdit*>("aiKeyInput")->text().isEmpty());  // cleared after the action
    QSignalSpy spy(&page, &AiSettingsPage::keyTested);
    page.testKey();
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.at(0).at(0).toBool(), true);
    QCOMPARE(tested.load(), 1);
    QCOMPARE(page.keyStatus(), QString("Claude accepted the key."));
    QVERIFY(page.removeKey().contains("deleted"));
    QVERIFY(!store_->items.count(QString(kClaudeCredentialTarget)));
    QVERIFY(page.removeKey().contains("nothing to remove"));
}

void TestAiSettingsPage::detectOnOpenAndUseOffer() {
    AiSettingsPage page(deps(true));
    page.setAttribute(Qt::WA_DontShowOnScreen);
    QSignalSpy done(page.detector(), &LocalDetectService::finished);
    page.show();  // opening the page is the request to look (AiSettingsOpened)
    QVERIFY(done.wait(5000));
    QCOMPARE(detects_.load(), 1);
    QCOMPARE(done.at(0).at(0).value<LocalDetectResult>().trigger, ProbeTrigger::AiSettingsOpened);
    QVERIFY(page.useDetectedButton()->isEnabled());
    QCOMPARE(page.useDetectedButton()->text(), QString("Use local model qwen/qwen3.8-27b"));
    QVERIFY(page.localStatus().contains("66048"));
    page.hide();
    page.show();
    QTest::qWait(50);
    QCOMPARE(detects_.load(), 1);  // once per page
    {
        // MG-589 FR-009: what was found is shown, but nothing of it is stored before the person takes the offer.
        QSettings before(dir_->filePath("settings.ini"), QSettings::IniFormat);
        QVERIFY(loadProviderSettings(before).localModel.isEmpty());
        for (const QString& k : before.allKeys()) {
            const QString v = before.value(k).toString();
            QVERIFY2(!v.contains("qwen") && !v.contains("66048"), qPrintable(k));
        }
    }
    QTest::mouseClick(page.useDetectedButton(), Qt::LeftButton);
    QCOMPARE(page.settings().provider, ProviderChoice::LocalCompatible);
    QCOMPARE(page.settings().localModel, QString("qwen/qwen3.8-27b"));
    QCOMPARE(page.settings().local.contextTokens, 66048);
    QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
    QCOMPARE(loadProviderSettings(st).localModel, QString("qwen/qwen3.8-27b"));
    QVERIFY(page.privacyText().contains("127.0.0.1:1234"));
}

// Fix 2026-12-03: the pinned Claude model id is a setting beside the newest-Opus default.
void TestAiSettingsPage::pinnedModelIsSavedAndCleared() {
    AiSettingsPage page(deps());
    auto* pin = page.findChild<QLineEdit*>("aiClaudePinnedModel");
    QVERIFY(pin && pin->text().isEmpty());
    QVERIFY(page.setPinnedModel(" claude-test-pin-1 ").contains("claude-test-pin-1"));
    QCOMPARE(page.settings().claudePinnedModel, QString("claude-test-pin-1"));
    {
        QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
        QCOMPARE(loadProviderSettings(st).claudePinnedModel, QString("claude-test-pin-1"));
    }
    QVERIFY(page.setPinnedModel("bad pin id").startsWith("The pinned model was not changed"));
    QCOMPARE(page.settings().claudePinnedModel, QString("claude-test-pin-1"));
    QVERIFY(page.setPinnedModel("").contains("newest Opus"));
    QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
    QVERIFY(loadProviderSettings(st).claudePinnedModel.isEmpty());
    QVERIFY(pin->text().isEmpty());
}

// MG-5361: in Offline neither opening the page nor Detect looks for a model, and the page says why; Local only and online do look.
void TestAiSettingsPage::offlineStopsTheLook() {
    const auto choose = [this](NetworkMode m) {
        QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
        NetworkSettings n;
        n.mode = m;
        saveNetworkSettings(st, n);
    };
    choose(NetworkMode::Offline);
    AiSettingsPage page(deps(true));
    page.setAttribute(Qt::WA_DontShowOnScreen);
    QSignalSpy done(page.detector(), &LocalDetectService::finished);
    page.show();
    QTRY_COMPARE(done.count(), 1);
    QCOMPARE(page.localStatus(), detectStateText(DetectState::Offline));
    auto* detect = page.findChild<QPushButton*>("aiLocalDetect");
    QVERIFY(detect);
    posts_.clear();
    QTest::mouseClick(detect, Qt::LeftButton);
    QTRY_COMPARE(done.count(), 2);
    QCOMPARE(page.localStatus(), detectStateText(DetectState::Offline));
    QVERIFY(!posts_.empty() && posts_.back().first == page.localStatus());
    QVERIFY(!page.useDetectedButton()->isEnabled());
    QCOMPARE(detects_.load(), 0);
    int looks = 0;
    for (const auto m : {NetworkMode::LocalOnly, NetworkMode::ApprovedRemote}) {  // the mode that is stored now counts
        choose(m);
        QTest::mouseClick(detect, Qt::LeftButton);
        ++looks;
        QTRY_COMPARE(done.count(), 2 + looks);
        QCOMPARE(detects_.load(), looks);
        QVERIFY(page.useDetectedButton()->isEnabled());
    }
}

void TestAiSettingsPage::localSaveAndRemove() {
    AiSettingsPage page(deps());
    page.findChild<QLineEdit*>("aiLocalEndpoint")->setText("http://192.168.0.9:1234/v1");
    page.findChild<QLineEdit*>("aiLocalModel")->setText("test-model");
    QVERIFY(page.saveLocalConnection().startsWith("Not saved"));
    page.findChild<QLineEdit*>("aiLocalEndpoint")->setText("http://127.0.0.1:5678/v1");
    QVERIFY(page.saveLocalConnection().startsWith("Local connection saved"));
    // MG-4613: the token goes under each name of this server. Planted fault: 4613-typed-name-only.
    for (const char* name : {"http://127.0.0.1:5678/v1", "http://localhost:5678/v1", "http://[::1]:5678/v1"})
        store_->items[compatibleTokenTarget(name)] = "lmstudio-token-fake-000000";
    QVERIFY(page.removeLocalConnection().contains("token was deleted"));
    QVERIFY(store_->items.empty());
    QVERIFY(page.settings().localEndpoint.isEmpty());
}

// MG-4824: the token cannot be deleted. The page says that it is still stored, keeps the address, and a second press removes both.
// Planted fault: 4824-error-ignored.
void TestAiSettingsPage::localTokenThatStaysIsNamed() {
    const QString address = "http://127.0.0.1:5678/v1", token = compatibleTokenTarget(address);
    AiSettingsPage page(deps());
    page.findChild<QLineEdit*>("aiLocalEndpoint")->setText(address);
    page.findChild<QLineEdit*>("aiLocalModel")->setText("test-model");
    QVERIFY(page.saveLocalConnection().startsWith("Local connection saved"));
    store_->items[token] = "lmstudio-token-fake-000000";
    auto* remove = page.findChild<QPushButton*>("aiLocalRemove");
    for (bool* fault : {&store_->refuseRemove, &store_->locked}) {
        *fault = true;
        remove->click();
        *fault = false;
        QVERIFY2(page.localStatus().contains("could not be deleted: it is still stored in memory (test)"), qPrintable(page.localStatus()));
        QVERIFY(posts_.back().second);  // announced at once
        QCOMPARE(page.findChild<QLineEdit*>("aiLocalEndpoint")->text(), address);
        QCOMPARE(page.settings().localEndpoint, address);
        QVERIFY(page.settings().provider != ProviderChoice::LocalCompatible);  // not used any more
        QVERIFY(store_->items.count(token));
    }
    remove->click();
    QVERIFY2(page.localStatus().contains("token was deleted"), qPrintable(page.localStatus()));
    QVERIFY(store_->items.empty() && page.settings().localEndpoint.isEmpty());
    remove->click();  // control: no address, no token
    QCOMPARE(page.localStatus(), QString("Local connection removed."));
}

// MG-4823: a locked store cannot be read, so "No key was stored" would be a guess; the page says that the removal failed.
// Planted fault: 4823-locked-reads-as-empty.
void TestAiSettingsPage::lockedStoreIsNotReportedAsEmpty() {
    AiSettingsPage page(deps());
    store_->items[QString(kClaudeCredentialTarget)] = fakeKey();
    store_->locked = true;
    QVERIFY2(page.removeKey().startsWith("The key could not be removed"), qPrintable(page.keyStatus()));
}

void TestAiSettingsPage::privacyTextFollowsProvider() {
    {
        AiSettingsPage page(deps());
        QVERIFY(page.privacyText().contains("Nobody: offline"));
    }
    {
        QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
        ProviderSettings s;
        s.provider = ProviderChoice::Claude;
        s.claudeModel = "claude-test-model";
        saveProviderSettings(st, s);
    }
    auto d = deps();
    d.privacyPolicy = [] {
        mg::ai::PrivacyPolicy p;
        p.shareTitle = true;
        return p;
    };
    AiSettingsPage page(d);
    const QString t = page.privacyText();
    QVERIFY(t.contains("Anthropic"));
    QVERIFY(t.contains("api.anthropic.com"));
    QVERIFY(t.contains("leaves this computer"));
    QVERIFY(t.contains("Sent: the song title"));
    QVERIFY(t.contains("Not sent: track names"));
}

// MG-1254: both boxes are off by default and saved at once; a new server address drops what was said about the old one.
void TestAiSettingsPage::grammarOptionsAreSavedAndFollowTheServer() {
    AiSettingsPage page(deps());
    auto* server = page.findChild<QCheckBox*>("aiLocalGrammarServer");
    auto* plans = page.findChild<QCheckBox*>("aiLocalGrammarPlans");
    QVERIFY(server && plans && !server->isChecked() && !plans->isChecked());
    page.findChild<QLineEdit*>("aiLocalEndpoint")->setText("http://127.0.0.1:5678/v1");
    page.findChild<QLineEdit*>("aiLocalModel")->setText("test-model");
    QVERIFY(page.saveLocalConnection().startsWith("Local connection saved"));
    plans->click();
    QVERIFY(page.localStatus().contains("refused until"));
    server->click();
    const auto stored = [this] {
        QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
        return loadProviderSettings(st).local;
    };
    QVERIFY(stored().supportsGrammar && stored().constrainPlans);
    QVERIFY(page.localStatus().contains("are constrained"));
    page.findChild<QLineEdit*>("aiLocalEndpoint")->setText("http://127.0.0.1:5679/v1");
    QVERIFY(page.saveLocalConnection().startsWith("Local connection saved"));
    QVERIFY(!stored().supportsGrammar && stored().constrainPlans);
    QVERIFY(!server->isChecked() && plans->isChecked());
    // FR-007: a server on another computer gets no grammar, also when the box is ticked, and the page says so.
    // Such an address is set in the Provider settings; this page itself takes only addresses on this computer.
    {
        QSettings st(dir_->filePath("settings.ini"), QSettings::IniFormat);
        auto other = loadProviderSettings(st);
        other.localEndpoint = "https://models.example.test/v1";
        saveProviderSettings(st, other);
    }
    AiSettingsPage again(deps());
    again.findChild<QCheckBox*>("aiLocalGrammarServer")->click();
    QVERIFY(stored().supportsGrammar);
    QVERIFY2(again.localStatus().contains("only to a server on this computer"), qPrintable(again.localStatus()));
}

void TestAiSettingsPage::outcomesArePostedAndKeyNeverShown() {
    AiSettingsPage page(deps());
    const QString key = fakeKey();
    page.replaceKey(key);
    page.testKey();  // no tester: says so, nothing sent
    page.removeKey();
    QVERIFY(posts_.size() >= 3);
    for (const auto& [text, assertive] : posts_) QVERIFY(!text.contains(key));
    QVERIFY(!page.keyStatus().contains(key));
    for (auto* w : page.findChildren<QWidget*>()) {
        QVERIFY(!w->accessibleName().contains(key));
        QVERIFY(!w->accessibleDescription().contains(key));
        QVERIFY(!w->toolTip().contains(key));
    }
}

// SC-004: from the key field, Tab leads to Replace, Test and Remove in this order, and Space runs each; no mouse is used.
void TestAiSettingsPage::keyActionsAreReachedByKeyboard() {
    auto d = deps();
    d.keyTester = [](const QString&) { return KeyTestResult{true, "key.valid", "Claude accepted the key."}; };
    AiSettingsPage page(d);
    page.show();
    page.activateWindow();
    QVERIFY(QTest::qWaitForWindowActive(&page));
    auto* input = page.findChild<QLineEdit*>("aiKeyInput");
    input->setFocus(Qt::TabFocusReason);
    QTRY_VERIFY(input->hasFocus());
    const QString key = fakeKey();
    QTest::keyClicks(input, key);
    const auto next = [](const char* wanted) {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
        QWidget* f = QApplication::focusWidget();
        return f && f->objectName() == QLatin1String(wanted);
    };
    QVERIFY(next("aiKeyReplace"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
    QCOMPARE(store_->items[QString(kClaudeCredentialTarget)], key);
    QVERIFY(next("aiKeyTest"));
    QSignalSpy tested(&page, &AiSettingsPage::keyTested);
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
    QTRY_COMPARE(tested.count(), 1);
    QVERIFY(next("aiKeyRemove"));
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
    QVERIFY(!store_->items.count(QString(kClaudeCredentialTarget)));
}

MG_QTEST_MAIN(test_ai_settings_page, TestAiSettingsPage)
#include "test_ai_settings_page.moc"
