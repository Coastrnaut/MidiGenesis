// MG-5240: a request that failed at the service counts against the window's cost limit; one that the service refused doesn't.
// The person's way: the studio window offscreen, Generate > Compose twice with "plan with a model" ticked, and a MOCK adapter
// behind the window's real provider chain (setAdapterBuilder) that answers with an error and no usage. No song folder is open, so
// only the window's own limit can stop the second request (a song's cost record keeps the worst case after every request that
// left). The key is invented; nothing is contacted.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/shell/notifications.h"
#include "notification_area.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kModel = "test-model";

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
    QString backendName() const override { return "memory"; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg5240-memory";
    return o;
}

// The cost limit and the prices, as the person enters them in the Provider studio.
void enterCostLimit(const QString& settingsFile, double cost) {
    QSettings s(settingsFile, QSettings::IniFormat);
    qt::StudioProviderPrefs p;
    p.priceModel = kModel;
    p.inputPerMTok = 3.0;
    p.outputPerMTok = 15.0;
    p.budgetMaxCost = cost;
    qt::saveStudioProviderPrefs(s, p);
    s.sync();
}

// Declared before the window in every test: the window's jobs use it until they end.
struct Mock {
    int status = 0;
    std::atomic<int> sends{0};
    void install(MainWindow& w) {
        w.providerFactory().setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;
            return std::make_unique<Adapter>(caps, *this);
        });
    }
    double worst() {  // what the window holds for the request that arrived last
        std::lock_guard lock(m);
        ai::PriceTable prices;
        (void)prices.set(ai::ModelPrice{kModel, 3.0, 15.0, std::nullopt, std::nullopt, "USD"});
        return ai::preflightEstimate(last, prices, kModel).cost.amount;
    }
    struct Adapter : ai::ModelProvider {
        Adapter(ai::ProviderCapabilities c, Mock& x) : caps(c), mock(x) {}
        std::string name() const override { return "mock"; }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return caps; }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            {
                std::lock_guard lock(mock.m);
                mock.last = req;
            }
            ++mock.sends;
            ai::StructuredResponse r;
            r.failure = ai::makeFailure(ai::failureKindForHttpStatus(mock.status), "http." + std::to_string(mock.status), "HTTP " + std::to_string(mock.status), mock.status);
            r.failure.retryable = false;  // one request for each press
            return r;
        }
        ai::ProviderCapabilities caps;
        Mock& mock;
    };

private:
    std::mutex m;
    ai::StructuredRequest last;
};

void ready(MainWindow& w) {
    ModelManager* m = w.models();
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel(kModel));
    m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a MOCK
    QVERIFY(m->saveApiKey("sk-ant-api03-" + QString(40, QLatin1Char('F'))));  // invented
    w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
}

bool compose(MainWindow& w) {  // Generate > Compose, OK, and the job's end
    CompositionWizard dialog;
    w.configureWizard(dialog);
    dialog.promptEdit()->setPlainText(QStringLiteral("synthwave at 100 bpm in E minor, 1 minute"));
    dialog.applyPrompt();
    if (!dialog.llmCheck()->isEnabled()) return false;
    dialog.llmCheck()->setChecked(true);
    const int id = w.composeFromWizard(dialog);
    if (id <= 0 || !w.jobs()->waitFor(id, 60000)) return false;
    QTest::qWait(200);  // the finished handler runs on the window's thread after the job (a queued signal)
    return w.jobs()->state(id) == QLatin1String("done");
}

std::vector<std::string> planNotices(MainWindow& w) {
    std::vector<std::string> out;
    auto* hub = w.findChild<NotificationHub*>();
    if (!hub) return out;
    for (const auto& n : hub->center().notices()) {
        const std::string t = n.title + " " + n.happened + " " + n.safe + " " + n.notSaved + " " + n.details;
        if (t.find("Compose: the AI plan failed") != std::string::npos) out.push_back(t);
    }
    return out;
}

// Two Composes with room for one worst case and not for two; returns how many requests reached the model.
int twoComposes(int status, std::vector<std::string>* notices) {
    QTemporaryDir d;
    const auto o = opts(d);
    enterCostLimit(o.settingsFile, 1000);
    Mock mock;
    mock.status = status;
    MainWindow w(o);
    mock.install(w);
    ready(w);
    if (QTest::currentTestFailed() || !compose(w) || mock.sends != 1) return -1;
    enterCostLimit(o.settingsFile, mock.worst() * 1.5);
    if (!compose(w)) return -1;
    *notices = planNotices(w);
    return mock.sends;
}
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
}  // namespace

class TestMg5240FailedRequestCounts : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }

    // US1 scenario 1: the service was overloaded. Nobody knows what that request cost, so it counts at its worst case.
    void overloadedCounts() {
        std::vector<std::string> notices;
        QCOMPARE(twoComposes(529, &notices), 1);
        // The window limit's own sentence, as before (SC-010).
        int limitNotices = 0;
        for (const auto& said : notices)
            if (has(said, "your cost limit")) {
                ++limitNotices;
                QVERIFY2(has(said, "0 request(s) were sent") && has(said, "nothing was sent") && has(said, "made offline"), said.c_str());
            }
        QCOMPARE(limitNotices, 1);
    }

    // US1 scenario 2: a request that the service refused for its rate took nothing from the limit.
    void rateLimitIsFree() {
        std::vector<std::string> notices;
        QCOMPARE(twoComposes(429, &notices), 2);
        for (const auto& n : notices) QVERIFY2(!has(n, "your cost limit"), n.c_str());
    }
};

MG_QTEST_MAIN(test_mg5240_failed_request_counts, TestMg5240FailedRequestCounts)
#include "test_mg5240_failed_request_counts.moc"
