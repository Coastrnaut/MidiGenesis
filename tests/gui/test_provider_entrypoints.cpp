// MG-482: every studio entry point that can contact a model obtains its provider from the window's single
// ProviderFactory. A mock adapter builder replaces both real adapters, so nothing is contacted (not even loopback);
// the factory observer records the entry point and the layer list of every chain. Keys are fake (FAKE). Protocol
// evidence only, never a real model run.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QPlainTextEdit>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <map>
#include <mutex>
#include <tuple>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kFakeKey = "sk-ant-api03-FAKEFAKEFAKE-entrypoints-000000000000-QE01";

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        auto v = qt::validateApiKey(s);
        if (!v) return v.error();
        items[t] = v.value();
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
    o.credentialStore = std::make_shared<MemoryStore>();
    o.credentialTarget = "MidiGenesis/test-mg482-memory";
    return o;
}
void settle() { for (int i = 0; i < 5; ++i) QCoreApplication::processEvents(); }

// Mock adapters for both kinds; counts sends and keeps every observer record.
struct Recorder {
    std::mutex m;
    std::vector<qt::ChainRecord> records;
    std::atomic<int> adapterSends{0};
    std::vector<std::string> sent;  // the text of every request (system and turns)
    void install(qt::ProviderFactory& f) {
        f.setAdapterBuilder([this](const qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = "this is a mock reply, not a plan";
            r.stopReason = ai::StopReason::EndTurn;
            r.model = "test-model";
            auto caps = spec.kind == ai::ProviderKind::Claude ? ai::claudeCapabilities() : ai::localCompatibleCapabilities(false);
            caps.maxOutputTokens = spec.claude ? spec.claude->maxTokens : spec.local->maxTokens;  // as the real adapters report
            return std::make_unique<Counting>(std::make_unique<ai::ScriptedModelProvider>("mock-" + ai::providerKindName(spec.kind), caps,
                                                                                         std::vector<ai::StructuredResponse>{r}),
                                              adapterSends, m, sent);
        });
        f.setObserver([this](const qt::ChainRecord& rec) {
            std::lock_guard lock(m);
            records.push_back(rec);
        });
    }
    std::vector<std::string> entries() {
        std::lock_guard lock(m);
        std::vector<std::string> out;
        for (const auto& r : records) out.push_back(qt::entryPointName(r.entry));
        return out;
    }
    qt::ChainRecord last() {
        std::lock_guard lock(m);
        return records.back();
    }
    struct Counting : ai::ModelProvider {
        Counting(std::unique_ptr<ai::ModelProvider> in, std::atomic<int>& n, std::mutex& mx, std::vector<std::string>& texts)
            : inner(std::move(in)), sends(n), lock(mx), sent(texts) {}
        std::string name() const override { return inner->name(); }
        bool isMock() const override { return true; }
        ai::ProviderCapabilities capabilities() const override { return inner->capabilities(); }
        ai::StructuredResponse send(const ai::StructuredRequest& req) override {
            ++sends;
            std::string text = req.system;
            for (const auto& t : req.turns) text += "\n" + t.text;
            {
                std::lock_guard g(lock);
                sent.push_back(std::move(text));
            }
            return inner->send(req);
        }
        std::unique_ptr<ai::ModelProvider> inner;
        std::atomic<int>& sends;
        std::mutex& lock;
        std::vector<std::string>& sent;
    };
};

void readyForClaude(ModelManager* m) {
    m->setProvider(qt::ProviderChoice::Claude);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted: the adapter is a mock
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY(m->saveApiKey(kFakeKey));
}
void readyForLocal(ModelManager* m) {
    m->setNetworkMode(qt::NetworkMode::LocalOnly);
    m->setProvider(qt::ProviderChoice::LocalCompatible);
    QVERIFY(m->setProviderModel("test-model"));
    m->setProviderEndpoint("http://127.0.0.1:9/v1");
    m->setEndpoint("http://127.0.0.1:9/v1");  // the Models panel's local LLM endpoint (compose and connection test)
    m->setModelName("test-model");
}
bool hasLayers(const qt::ChainRecord& r, std::initializer_list<const char*> want) {
    for (const char* w : want)
        if (std::find(r.layers.begin(), r.layers.end(), std::string(w)) == r.layers.end()) return false;
    return r.layers.front() == "audit" && r.layers.back() == "adapter";  // MG-4612: the records outermost, validation just inside
}
// MG-1228: the call identity log beside the library holds one record per request that reached the (mock) adapter.
int identityRecords(QTemporaryDir& d) {
    auto c = ai::CallIdentityLog(std::filesystem::path(d.filePath("provider-calls.jsonl").toStdU16String())).readAll();
    return c.ok() && c.value().badLines.empty() ? static_cast<int>(c.value().records.size()) : -1;
}
}  // namespace

class TestProviderEntrypoints : public QObject {
    Q_OBJECT
private slots:
    void offlineBuildsNothing() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        QCOMPARE(w.composeWithProvider("ambient", 1), -1);
        QCOMPARE(w.composeWithLocalLlm("ambient", 1), -1);
        w.providerStudio()->setMode(ProviderStudio::Mode::Offline);
        QCOMPARE(w.providerStudio()->checkStatus(), ProviderStudio::Outcome::Gated);
        QVERIFY(rec.entries().empty());
        QCOMPARE(rec.adapterSends.load(), 0);
        QCOMPARE(identityRecords(d), 0);
    }

    void composeWithClaudeUsesFactory() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        const int id = w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        settle();
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QCOMPARE(rec.entries(), std::vector<std::string>{"studio_compose_claude"});
        QVERIFY(hasLayers(rec.last(), {"audit", "privacy", "budget", "account_failover", "call_identity"}));
        QVERIFY(rec.adapterSends.load() >= 1);
        QCOMPARE(identityRecords(d), rec.adapterSends.load());
    }

    void composeWithLocalUsesFactory() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        readyForLocal(w.models());
        QVERIFY(w.models()->approvedLlm().has_value());
        const int id = w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3);
        QVERIFY(id > 0);
        QVERIFY(w.jobs()->waitFor(id, 60000));
        settle();
        QCOMPARE(w.jobs()->state(id), QString("done"));
        QCOMPARE(rec.entries(), std::vector<std::string>{"studio_compose_local"});
        QVERIFY(hasLayers(rec.last(), {"audit", "privacy", "budget", "call_identity"}));
        QVERIFY(rec.adapterSends.load() >= 1);
        QCOMPARE(identityRecords(d), rec.adapterSends.load());
    }

    // MG-1318: the box in Generate > Compose names the AI that is asked, for the eye and for a screen reader, usable or not.
    void composeBoxNamesTheAi() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        QStringList asked;
        w.setConsentPrompter([&asked](const qt::ConsentRequest& r) {
            asked << r.providerName;
            return qt::ConsentScope::Session;
        });
        const QString local = QStringLiteral("Plan with local LLM"), claude = QStringLiteral("Plan with Claude");
        const auto opened = [&w](const QString& name, bool usable) {
            auto wz = std::make_unique<CompositionWizard>();
            w.configureWizard(*wz);
            [&] {
                QCOMPARE(wz->llmCheck()->text(), name);
                QCOMPARE(wz->llmCheck()->accessibleName(), name);
                QCOMPARE(wz->llmCheck()->isEnabled(), usable);
                QVERIFY(!wz->llmCheck()->toolTip().isEmpty());
            }();
            return wz;
        };
        const auto compose = [&w](CompositionWizard& wz) {
            wz.promptEdit()->setPlainText("ambient at 70 bpm in C major, 1 minute");
            wz.applyPrompt();
            wz.llmCheck()->setChecked(true);
            const int id = w.composeFromWizard(wz);
            QVERIFY(id > 0);
            QVERIFY(w.jobs()->waitFor(id, 60000));
            settle();
            QCOMPARE(w.jobs()->state(id), QString("done"));
        };
        (void)opened(local, false);  // no provider chosen
        if (QTest::currentTestFailed()) return;
        w.models()->setProvider(qt::ProviderChoice::Claude);  // chosen, no key yet
        (void)opened(claude, false);
        if (QTest::currentTestFailed()) return;
        readyForClaude(w.models());
        auto wz = opened(claude, true);
        if (QTest::currentTestFailed()) return;
        compose(*wz);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(asked.size(), 1);
        QVERIFY2(asked.front().contains(QStringLiteral("claude"), Qt::CaseInsensitive), qPrintable(asked.front()));
        QCOMPARE(rec.entries(), std::vector<std::string>{"studio_compose_claude"});
        readyForLocal(w.models());
        wz = opened(local, true);
        if (QTest::currentTestFailed()) return;
        compose(*wz);
        if (QTest::currentTestFailed()) return;
        QCOMPARE(rec.entries(), (std::vector<std::string>{"studio_compose_claude", "studio_compose_local"}));
    }

    // MG-3830: Generate > Compose... with "Drums follow the other parts" on each of its three ways to a song.
    void drumsFollowPartsReachesEverySong() {
        struct Song {
            Composition comp;
            std::vector<std::string> sent;
        };
        const auto sameNotes = [](const Composition& a, const Composition& b) {
            if (a.tracks.size() != b.tracks.size()) return false;
            for (std::size_t i = 0; i < a.tracks.size(); ++i) {
                using Row = std::tuple<Tick, int, Tick, int>;
                std::vector<Row> x, y;
                for (const auto& n : a.tracks[i].notes) x.emplace_back(n.start, n.pitch, n.duration, n.velocity);
                for (const auto& n : b.tracks[i].notes) y.emplace_back(n.start, n.pitch, n.duration, n.velocity);
                std::sort(x.begin(), x.end());
                std::sort(y.begin(), y.end());
                if (x != y) return false;
            }
            return true;
        };
        enum class Way { Offline, Local, Cloud };
        const auto make = [](Way way, bool on, Song& out) {
            QTemporaryDir d;
            MainWindow w(opts(d));
            Recorder rec;
            rec.install(w.providerFactory());
            if (way == Way::Local) readyForLocal(w.models());
            if (way == Way::Cloud) {
                readyForClaude(w.models());
                w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
            }
            CompositionWizard wz;
            w.configureWizard(wz);
            auto* box = wz.findChild<QCheckBox*>("wizardDrumsFollowParts");
            QVERIFY(box && box == wz.drumsFollowPartsCheck());
            QVERIFY(!box->isChecked() && !box->accessibleName().isEmpty());
            QVERIFY((box->focusPolicy() & Qt::TabFocus) == Qt::TabFocus);
            wz.promptEdit()->setPlainText("pop at 110 bpm in C major, 1 minute");
            wz.applyPrompt();
            if (way != Way::Offline) {
                QVERIFY(wz.llmCheck()->isEnabled());
                wz.llmCheck()->setChecked(true);
            }
            if (on) QTest::keyClick(box, Qt::Key_Space);
            QCOMPARE(box->isChecked(), on);
            const int id = w.composeFromWizard(wz);
            QVERIFY(id > 0);
            QVERIFY(w.jobs()->waitFor(id, 60000));
            settle();
            QCOMPARE(w.jobs()->state(id), QString("done"));
            QCOMPARE(rec.adapterSends.load() > 0, way != Way::Offline);
            out.comp = w.document()->comp();
            std::lock_guard g(rec.m);
            out.sent = rec.sent;
        };
        for (const Way way : {Way::Offline, Way::Local, Way::Cloud}) {
            Song on, off;
            make(way, true, on);
            if (QTest::currentTestFailed()) return;
            make(way, false, off);
            if (QTest::currentTestFailed()) return;
            const auto stored = [](const Composition& c) {
                const auto it = c.metadata.find("request");
                return it == c.metadata.end() ? Json() : Json::parse(it->second).value();
            };
            const Json onRequest = stored(on.comp), offRequest = stored(off.comp);
            QVERIFY(onRequest["drumsFollowParts"].asBool(false));
            QVERIFY(!offRequest.isNull() && !offRequest.contains("drumsFollowParts"));  // as before this feature
            // The song is the one the command composes from the same request, and the rule is what tells the two apart.
            // A stored request does not keep the lead's chord snap, which ai::requestFromPlan sets for every planned song.
            const auto compose = [](const Json& request) {
                auto r = exporter::requestFromJson(request);
                r.roleParams[TrackRole::Lead]["chord_snap"] = 1.0;
                return gen::composeSong(r);
            };
            const auto wantOn = compose(onRequest);
            const auto wantOff = compose(offRequest);
            QVERIFY(wantOn.ok() && wantOff.ok());
            QVERIFY2(sameNotes(on.comp, wantOn.value()), qPrintable(QStringLiteral("way %1").arg(static_cast<int>(way))));
            QVERIFY2(sameNotes(off.comp, wantOff.value()), qPrintable(QStringLiteral("way %1").arg(static_cast<int>(way))));
            QVERIFY(!sameNotes(off.comp, wantOn.value()));  // planted: a way that ignores the switch makes this song
            auto sameButRule = exporter::requestFromJson(onRequest);
            sameButRule.drumsFollowParts = false;
            QCOMPARE(exporter::requestToJson(sameButRule).dump(), offRequest.dump());
            QCOMPARE(on.sent, off.sent);  // same requests to the model, same text
        }
    }

    void modelsConnectionTestUsesFactory() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        readyForLocal(w.models());
        const QString res = w.models()->testConnection();
        QVERIFY2(res.contains("Connected"), qPrintable(res));
        QCOMPARE(rec.entries(), std::vector<std::string>{"models_connection_test"});
        QCOMPARE(rec.adapterSends.load(), 1);
        QCOMPARE(identityRecords(d), 1);
    }

    void providerStudioUsesFactory() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QVERIFY(w.document()->attachWorkspace(d.filePath("song"), "Song").ok());  // MG-4707 ruling 369: a Claude request needs a song with a folder
        Recorder rec;
        rec.install(w.providerFactory());
        auto* ps = w.providerStudio();
        ps->setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        readyForLocal(w.models());
        ps->setMode(ProviderStudio::Mode::Local);
        QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::Done);
        readyForClaude(w.models());
        ps->setMode(ProviderStudio::Mode::Claude);
        QCOMPARE(ps->checkStatus(), ProviderStudio::Outcome::Done);
        QCOMPARE(rec.entries(), (std::vector<std::string>{"provider_studio_check", "provider_studio_check"}));
        QVERIFY(hasLayers(rec.last(), {"audit", "privacy", "budget", "account_failover"}));
        QCOMPARE(rec.adapterSends.load(), 2);
        QCOMPARE(identityRecords(d), 2);
    }

    void composerSessionUsesFactory() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        readyForClaude(w.models());
        w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
        auto* p = w.composerSession();
        p->providerCheck()->setChecked(true);
        QVERIFY2(p->startFromBrief(), qPrintable(p->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!p->isRunning(), 60000);
        QCOMPARE(rec.entries(), std::vector<std::string>{"composer_session"});
        QVERIFY(hasLayers(rec.last(), {"audit", "privacy", "budget", "consent_gate", "call_identity"}));
        QCOMPARE(identityRecords(d), rec.adapterSends.load());
        QVERIFY2(p->providerModeText().contains("mock-claude"), qPrintable(p->providerModeText()));
    }
    // MG-486: under the explicit "require" loopback policy, the local paths ask first (compose) or refuse (connection
    // test, a status check); declining builds nothing and sends nothing. The policy is persisted with the settings.
    void loopbackRequirePolicyGatesLocalPaths() {
        QTemporaryDir d;
        const auto o = opts(d);
        {
            MainWindow w(o);
            Recorder rec;
            rec.install(w.providerFactory());
            readyForLocal(w.models());
            QVERIFY(!w.models()->loopbackConsentRequired());
            w.models()->setLoopbackConsentRequired(true);
            QVERIFY(w.models()->approvedLlm().has_value());
            QCOMPARE(int(w.models()->approvedLlm()->consentPolicy.loopback), int(ai::LoopbackConsent::Require));
            int prompts = 0;
            w.setConsentPrompter([&](const qt::ConsentRequest&) {
                ++prompts;
                return qt::ConsentScope::None;
            });
            QCOMPARE(w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3), -1);
            QCOMPARE(prompts, 1);
            const QString res = w.models()->testConnection();
            QVERIFY2(res.contains("Not contacted"), qPrintable(res));
            QVERIFY(rec.entries().empty());
            QCOMPARE(rec.adapterSends.load(), 0);
            w.setConsentPrompter([&](const qt::ConsentRequest&) {
                ++prompts;
                return qt::ConsentScope::Session;
            });
            const int id = w.composeWithLocalLlm("ambient at 70 bpm in C major, 1 minute", 3);
            QVERIFY(id > 0);
            QCOMPARE(prompts, 2);
            QVERIFY(w.jobs()->waitFor(id, 60000));
            settle();
            QCOMPARE(w.jobs()->state(id), QString("done"));
            QCOMPARE(rec.entries(), std::vector<std::string>{"studio_compose_local"});
            QVERIFY(rec.last().consentRequired);
            QCOMPARE(QString::fromStdString(rec.last().consentSource), QString("embedded"));
        }
        MainWindow again(o);  // persisted: a new window (restart) still requires consent and holds no session grant
        QVERIFY(again.models()->loopbackConsentRequired());
    }

    // MG-486 convergence T019: the composer session's local route under "require" carries the consent gate and asks.
    void composerSessionLocalRouteNeedsConsentUnderRequire() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        Recorder rec;
        rec.install(w.providerFactory());
        readyForLocal(w.models());
        w.models()->setLoopbackConsentRequired(true);
        int prompts = 0;
        w.setConsentPrompter([&](const qt::ConsentRequest&) {
            ++prompts;
            return qt::ConsentScope::None;
        });
        auto* p = w.composerSession();
        p->providerCheck()->setChecked(true);
        p->startFromBrief();
        QTRY_VERIFY_WITH_TIMEOUT(!p->isRunning(), 60000);
        QCOMPARE(prompts, 1);
        QCOMPARE(rec.adapterSends.load(), 0);
        QVERIFY(rec.last().consentRequired);
        QCOMPARE(QString::fromStdString(rec.last().consentSource), QString("gate"));
        QVERIFY(hasLayers(rec.last(), {"consent_gate"}));
    }

    void routingTableIsLoadedAndExposed() {  // MG-484: persisted per user, loaded by the window (no editing UI yet)
        QTemporaryDir d;
        const auto o = opts(d);
        const auto profile = mg::ai::makeProviderProfile(mg::ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "qwen/qwen3.8-27b", {});
        QVERIFY(profile.ok());
        {
            QSettings s(o.settingsFile, QSettings::IniFormat);
            mg::orch::RoutingTable t;
            QVERIFY(t.setRole("percussion_specialist", mg::orch::RouteTarget::profile(profile.value().id)).ok());
            qt::saveRoutingTable(s, t);
        }
        MainWindow w(o);
        const auto sel = w.routingTable().select("percussion_specialist", "verse.drums");
        QVERIFY(sel.ok());
        QCOMPARE(QString::fromStdString(sel.value().target.profileId), QString::fromStdString(profile.value().id));
        QVERIFY(w.routingTable().select("melody_specialist", "x").value().target.offline);  // default offline
        // The routed profile is not configured on this computer: resolution reports it missing, never substitutes.
        const auto res = mg::ai::resolveReferences({mg::ai::referenceTo(profile.value())}, w.providerProfiles());
        QCOMPARE(res.missing.size(), std::size_t(1));
        QVERIFY(w.providerProfiles().find(mg::ai::offlineProviderProfile().id) != nullptr);
    }
};

MG_QTEST_MAIN(test_provider_entrypoints, TestProviderEntrypoints)
#include "test_provider_entrypoints.moc"
