// MG-3942: the AI settings page marks its privacy notice when it no longer matches the current choices (MG-2356
// noticeStaleIds), names the changed lines, posts one alert per new state, and Refresh notice reads it again and clears
// the mark. Offscreen; in-memory credential store, temporary settings file, counting detection runner and key tester:
// no server, no LM Studio, no key, nothing sent.
#include "mg_test_main.h"
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <functional>
#include <map>
#include <vector>

#include "ai_settings_page.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/payload.h"

using namespace mg;
using namespace mg::qt;
using mg::gui::AiSettingsDeps;
using mg::gui::AiSettingsPage;

namespace {

class MemoryStore : public CredentialStore {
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

QString expectedMark(const AiSettingsPage& page, const ai::PrivacySummary& shown, const ProviderSettings& s, const ai::PrivacyPolicy& p) {
    const auto ids = ai::noticeStaleIds(shown, privacyInputFor(s, p));
    if (ids.empty()) return {};
    QStringList names;
    for (const auto& id : ids) names << AiSettingsPage::noticeLineName(id);
    (void)page;
    if (ids.size() == 1)
        return QString("Out of date: 1 line of this notice no longer matches the current settings (%1). Choose Refresh notice to read it again.")
            .arg(names.join(", "));
    return QString("Out of date: %1 lines of this notice no longer match the current settings (%2). Choose Refresh notice to read it again.")
        .arg(ids.size())
        .arg(names.join(", "));
}

}  // namespace

class TestAiSettingsNoticeRefresh : public QObject {
    Q_OBJECT
private slots:
    void init() {
        dir_ = std::make_unique<QTemporaryDir>();
        store_ = std::make_shared<MemoryStore>();
        policy_ = defaultPrivacyPolicy();
        // A local server is chosen, so the notice names what is sent; offlineHasNothingToMark removes this choice again.
        QVERIFY(chooseProvider(ProviderChoice::LocalCompatible));
        posts_.clear();
        detects_ = 0;
        keyTests_ = 0;
    }

    // US1: a current notice has no mark; each planted change is marked with the core's lines; undone clears it.
    void changesAreMarked() {
        AiSettingsPage page(deps());
        QVERIFY(page.checkNotice().isEmpty());
        QVERIFY(page.noticeMark().isEmpty());
        QVERIFY(!page.findChild<QLabel*>("aiPrivacyStale")->isVisibleTo(&page));
        const QString text = page.privacyText();
        const auto shown = ai::describeWhatIsSent(privacyInputFor(page.settings(), policy_));
        const auto base = policy_;
        std::vector<std::function<void(ai::PrivacyPolicy&)>> changes = {
            [](ai::PrivacyPolicy& p) { p.shareTitle = !p.shareTitle; },
            [](ai::PrivacyPolicy& p) { p.shareTrackNames = !p.shareTrackNames; },
            [](ai::PrivacyPolicy& p) { p.maxContextChars = p.maxContextChars == 4000 ? 6000 : 4000; },
        };
        for (const auto& change : changes) {
            policy_ = base;
            change(policy_);
            const QStringList ids = page.checkNotice();
            QVERIFY2(!ids.isEmpty(), "a planted change must mark the notice");
            QCOMPARE(page.noticeMark(), expectedMark(page, shown, page.settings(), policy_));
            QCOMPARE(page.privacyText(), text);  // the notice text is not rewritten while marked
            QVERIFY(page.findChild<QLabel*>("aiPrivacyStale")->isVisibleTo(&page));
        }
        // Two changes at once: the N-line wording.
        policy_ = base;
        policy_.shareTitle = !policy_.shareTitle;
        policy_.shareTrackNames = !policy_.shareTrackNames;
        QVERIFY(page.checkNotice().size() >= 2);
        QVERIFY(page.noticeMark().contains(" lines of this notice no longer match "));
        // Undone without a refresh: the next check clears the mark.
        policy_ = base;
        QVERIFY(page.checkNotice().isEmpty());
        QVERIFY(page.noticeMark().isEmpty());
        // The page's own change rebuilds at once: no mark.
        (void)page.saveLocalConnection();
        QVERIFY(page.checkNotice().isEmpty());
        // Names and keyboard reach.
        QCOMPARE(page.findChild<QLabel*>("aiPrivacyStale")->accessibleName(), QString("Notice status"));
        QVERIFY(page.findChild<QPushButton*>("aiPrivacyRefresh")->focusPolicy() & Qt::TabFocus);
        QCOMPARE(AiSettingsPage::noticeLineName("recipient_header"), QString("who receives it"));
        QCOMPARE(AiSettingsPage::noticeLineName("retention_facts"), QString("retention facts"));
        QCOMPARE(AiSettingsPage::noticeLineName("title"), QString("song title"));
        QCOMPARE(AiSettingsPage::noticeLineName("track_names"), QString("track names"));
        QCOMPARE(AiSettingsPage::noticeLineName("score_context"), QString("song summary"));
        QCOMPARE(AiSettingsPage::noticeLineName("local_server_log"), QString("local server log"));
    }

    // The default, offline: the notice says that nothing is sent, so a changed sharing choice makes no line of it wrong. As soon
    // as a server is chosen elsewhere, the notice is wrong and is marked.
    void offlineHasNothingToMark() {
        QVERIFY(QFile::remove(dir_->filePath("settings.ini")));  // nothing was ever chosen
        AiSettingsPage page(deps());
        QCOMPARE(int(page.settings().provider), int(ProviderChoice::Offline));
        const QString text = page.privacyText();
        QVERIFY2(text.contains("Nothing is sent to an AI provider: none is chosen."), qPrintable(text));
        const auto shown = ai::describeWhatIsSent(privacyInputFor(page.settings(), policy_));
        // How many of the three changed choices are marked; the notice text and the alerts are checked beside it.
        const auto base = policy_;
        const auto marked = [&](AiSettingsPage& p) {
            int n = 0;
            for (int k = 0; k < 3; ++k) {
                policy_ = base;
                if (k == 0) policy_.shareTitle = !policy_.shareTitle;
                if (k == 1) policy_.shareTrackNames = !policy_.shareTrackNames;
                if (k == 2) policy_.maxContextChars = policy_.maxContextChars == 4000 ? 6000 : 4000;
                const bool mark = !p.checkNotice().isEmpty();
                if (mark == p.noticeMark().isEmpty() || mark != p.findChild<QLabel*>("aiPrivacyStale")->isVisibleTo(&p)) return -1;
                n += mark ? 1 : 0;
            }
            policy_ = base;
            return n;
        };
        QCOMPARE(marked(page), 0);
        QCOMPARE(page.privacyText(), text);
        QVERIFY(posts_.empty());
        page.findChild<QPushButton*>("aiPrivacyRefresh")->click();
        QCOMPARE(page.privacyText(), text);

        // A server is chosen elsewhere: "nothing is sent" is no longer true, and the notice says so until it is read again.
        QVERIFY(chooseProvider(ProviderChoice::LocalCompatible));
        const QStringList ids = page.checkNotice();
        QVERIFY2(ids.contains("recipient") && ids.contains("recipient_header"), qPrintable(ids.join(", ")));
        ProviderSettings local;
        local.provider = ProviderChoice::LocalCompatible;
        QCOMPARE(page.noticeMark(), expectedMark(page, shown, local, policy_));
        QCOMPARE(posts_.size(), std::size_t{1});

        // Planted: this case run with a server instead of offline (as init leaves it) is caught, every change is marked.
        AiSettingsPage withServer(deps());
        QVERIFY(!withServer.privacyText().contains("Nothing is sent to an AI provider: none is chosen."));
        QCOMPARE(marked(withServer), 3);
        QCOMPARE(detects_.load(), 0);
        QCOMPARE(keyTests_.load(), 0);
    }

    // US2: Refresh notice shows the core text for the current choices and clears the mark.
    void refreshClearsTheMark() {
        AiSettingsPage page(deps());
        auto* refresh = page.findChild<QPushButton*>("aiPrivacyRefresh");
        QVERIFY(refresh && refresh->isEnabled());
        const auto base = policy_;
        for (int k = 0; k < 3; ++k) {
            policy_ = base;
            if (k == 0) policy_.shareTitle = !policy_.shareTitle;
            if (k == 1) policy_.shareTrackNames = !policy_.shareTrackNames;
            if (k == 2) policy_.maxContextChars = 4000;
            QVERIFY(!page.checkNotice().isEmpty());
            refresh->click();
            const auto now = ai::describeWhatIsSent(privacyInputFor(page.settings(), policy_));
            QCOMPARE(page.privacyText(), QString::fromStdString(ai::privacySummaryText(now)));
            QVERIFY(page.noticeMark().isEmpty());
            QVERIFY(page.checkNotice().isEmpty());
        }
        const QString current = page.privacyText();
        refresh->click();  // a current notice: nothing changes
        QCOMPARE(page.privacyText(), current);
        QVERIFY(page.noticeMark().isEmpty());
    }

    // US3: checking and refreshing contact nothing.
    void nothingIsContacted() {
        AiSettingsPage page(deps());
        auto* refresh = page.findChild<QPushButton*>("aiPrivacyRefresh");
        std::vector<double> ms[2];  // the checks alternate between two states; each is judged on its own
        for (int k = 0; k < 50; ++k) {
            policy_.shareTitle = (k % 2) == 0;
            QElapsedTimer t;
            t.start();
            (void)page.checkNotice();
            ms[k % 2].push_back(static_cast<double>(t.nsecsElapsed()) / 1e6);
            refresh->click();
        }
        QCOMPARE(detects_.load(), 0);
        QCOMPARE(keyTests_.load(), 0);
        // SC-006: one check takes under 10 ms. A check that waits is slow every time; a single slow one is a busy computer
        // (43 ms on macos-ci). So the middle value of each state (25 checks) is judged, and the slowest is printed.
        for (auto& state : ms) std::sort(state.begin(), state.end());
        const QString times = QString("title shared: middle %1 ms, slowest %2 ms; not shared: middle %3 ms, slowest %4 ms")
                                  .arg(ms[0][12]).arg(ms[0].back()).arg(ms[1][12]).arg(ms[1].back());
        qInfo("%s", qPrintable(times));
        QVERIFY2(ms[0][12] < 10 && ms[1][12] < 10, qPrintable(times));
    }

    // FR-010: marking the notice changes nothing else: no control is locked or changed, no setting and no key is written.
    void theMarkChangesNothingElse() {
        store_->items["planted/target"] = "planted, not a key";
        AiSettingsPage page(deps());
        const auto state = [&] {
            QStringList all;
            const auto* mark = page.findChild<QLabel*>("aiPrivacyStale");
            for (const auto* w : page.findChildren<QWidget*>()) {
                if (w == mark) continue;
                QString value;
                for (const char* name : {"text", "plainText", "checked", "currentIndex", "value"})
                    if (const auto v = w->property(name); v.isValid()) value += v.toString() + "|";
                all << QString("%1 %2 enabled=%3 %4").arg(w->metaObject()->className(), w->objectName(), w->isEnabled() ? "yes" : "no", value);
            }
            return all;
        };
        const auto fileBytes = [&] {
            QFile f(dir_->filePath("settings.ini"));
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("unreadable");
        };
        QVERIFY(page.checkNotice().isEmpty());
        const QStringList before = state();
        const QByteArray settings = fileBytes();
        const auto keys = store_->items;
        QVERIFY(before.size() > 10);
        policy_.shareTitle = !policy_.shareTitle;
        QVERIFY(!page.checkNotice().isEmpty());
        QVERIFY2(!page.noticeMark().isEmpty(), "without the mark this case shows nothing");
        QCOMPARE(state(), before);
        QCOMPARE(fileBytes(), settings);
        QVERIFY(store_->items == keys);
        QCOMPARE(detects_.load(), 0);
        QCOMPARE(keyTests_.load(), 0);
    }

    // FR-007 and FR-001: one alert per new state; the timer runs only while shown.
    void alertOncePerState() {
        AiSettingsPage page(deps());
        const QString alert = "The privacy notice in AI settings is out of date; choose Refresh notice to read it again.";
        auto count = [&] {
            int n = 0;
            for (const auto& p : posts_) n += (p.first == alert && !p.second) ? 1 : 0;
            return n;
        };
        policy_.shareTitle = !policy_.shareTitle;
        for (int k = 0; k < 10; ++k) (void)page.checkNotice();
        QCOMPARE(count(), 1);
        policy_.shareTrackNames = !policy_.shareTrackNames;  // a new changed line
        (void)page.checkNotice();
        QCOMPARE(count(), 2);
        page.findChild<QPushButton*>("aiPrivacyRefresh")->click();
        policy_.shareTitle = !policy_.shareTitle;  // out of date again after a refresh
        (void)page.checkNotice();
        QCOMPARE(count(), 3);
        auto* timer = page.findChild<QTimer*>("aiPrivacyNoticeTimer");
        QVERIFY(timer);
        QVERIFY(!timer->isActive());
        page.show();
        QVERIFY(timer->isActive());
        page.hide();
        QVERIFY(!timer->isActive());
        QCOMPARE(detects_.load(), 0);
    }

private:
    bool chooseProvider(ProviderChoice choice) {
        ProviderSettings chosen;
        chosen.provider = choice;
        QSettings ini(dir_->filePath("settings.ini"), QSettings::IniFormat);
        saveProviderSettings(ini, chosen);
        ini.sync();
        return ini.status() == QSettings::NoError;
    }

    AiSettingsDeps deps() {
        AiSettingsDeps d;
        d.store = store_;
        d.settingsFile = dir_->filePath("settings.ini");
        d.post = [this](const QString& t, bool a) { posts_.push_back({t, a}); };
        d.detectRunner = [this](const LocalDetectOptions& o, const std::atomic<bool>&) {
            ++detects_;
            LocalDetectResult r;
            r.trigger = o.trigger;
            return r;
        };
        d.keyTester = [this](const QString&) {
            ++keyTests_;
            return KeyTestResult{false, "key.invalid", "not tested"};
        };
        d.privacyPolicy = [this] { return policy_; };
        d.detectOnOpen = false;
        return d;
    }

    std::unique_ptr<QTemporaryDir> dir_;
    std::shared_ptr<MemoryStore> store_;
    ai::PrivacyPolicy policy_;
    std::vector<std::pair<QString, bool>> posts_;
    std::atomic<int> detects_{0};
    std::atomic<int> keyTests_{0};
};

MG_QTEST_MAIN(test_ai_settings_notice_refresh, TestAiSettingsNoticeRefresh)
#include "test_ai_settings_notice_refresh.moc"
