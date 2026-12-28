// MG-4048 x MG-4131 (lead, reader a30034dd834ba57b9): the Claude API verb route keeps a paid reply that cannot be used as
// a record and sends nothing again. The person's way in the window: a Claude connection whose key store is a double in
// memory (an invented key built at run time) and whose adapter is a scripted MOCK behind the real factory chain (no
// network). The verb panel prepares a Create and the person presses Send once:
//   cutOffReplyNotUsed   the reply stops at the output limit (stopReason MaxTokens): it is not applied, the panel says
//                        route.api.reply_cut_off, and the call record closes "failed" with that code, the usage and the
//                        model that served it;
//   chainRefusedReplyKept the reply holds a hidden control character: the chain refuses it (response.encoding), the panel
//                        names that code, and the call record keeps it with the usage and the served model.
// In both, exactly one request reaches the adapter, the song is unchanged and the budget journal books the cost as charged
// (MG-4131). One rule with MG-4260 (its spec, FR-023 to FR-025): the person sees the whole paid reply in the panel, and no
// call record and no budget journal holds its words (transcripts are off). Planted faults: the box stays empty (the checks
// drop the words); the words are written to a record. Not a real model.
// MG-4969 (otherModelIsNamed): the connection is pinned, and a whole answer comes from another model, without a name, or from
// the pinned model under its dated name. The verb panel and the brief editor name both models and keep the answer unused, and the
// next Send stops before the adapter. Its cost follows rulings 452, 454 and 455. Planted fault: the pin isn't looked at.
#include "mg_test_main.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <filesystem>
#include <map>
#include <memory>
#include <mutex>

#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "brief_editor.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace ar = mg::ai::apiroute;

namespace {

constexpr const char* kServed = "claude-test-model-20260901";  // the asked model with its date, so its price is known (MG-4969)
constexpr const char* kWords = "secret-words-of-the";
// MG-5231 (replaces "only in this window" for the Claude API): the file beside the call record that holds the whole answer.
QString savedIn(const QString& file) {
    return QStringLiteral("The full reply is saved in %1. You can show or copy it below.").arg(QDir::toNativeSeparators(file));
}
std::string bytesOf(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? f.readAll().toStdString() : std::string("(can't be read)");
}

qt::StudioProviderPrefs prefs() {
    qt::StudioProviderPrefs p;
    p.priceModel = "claude-test-model";
    p.inputPerMTok = 10.0;
    p.outputPerMTok = 50.0;
    p.cacheWritePerMTok = 12.5;
    p.cacheReadPerMTok = 1.0;
    p.budgetMaxCost = 5.0;
    return p;
}
qt::ProviderSettings settings() {
    qt::ProviderSettings s;
    s.provider = qt::ProviderChoice::Claude;
    s.claudeModel = "claude-test-model";
    s.limits.maxOutputTokens = 1000;
    return s;
}

class MemoryStore : public qt::CredentialStore {  // the key store double: memory only
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& v) override {
        items[t] = v;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

enum class Reply { CutOff, HiddenCharacter, BrokenStream, Whole };
std::string replyText(Reply kind) {
    if (kind == Reply::Whole) return "CHART (mock) secret-words-of-the-reply";
    if (kind != Reply::HiddenCharacter) return "CHART (mock) secret-words-of-the-re";
    std::string whole = "CHART (mock) secret-words-of-the-reply";
    return whole.insert(6, "\x07");
}
class ScriptedClaude : public ai::ModelProvider {  // scripted MOCK adapter behind the real chain
public:
    explicit ScriptedClaude(Reply kind) : kind_(kind) {}
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        std::lock_guard<std::mutex> l(m_);
        ++calls_;
        ai::StructuredResponse out;
        if (kind_ == Reply::BrokenStream) {  // as the adapter gives it: a failure, and the part that came apart from `text`
            out.isMock = true;
            out.failure = ai::makeFailure(ai::FailureKind::MalformedResponse, "stream.incomplete", "the stream ended early");
            out.refusedText = replyText(kind_);
            return out;
        }
        out.ok = true;
        out.isMock = true;
        out.model = served;
        out.stopReason = ai::StopReason::EndTurn;
        out.text = replyText(kind_);
        if (kind_ == Reply::CutOff) out.stopReason = ai::StopReason::MaxTokens;
        out.usage.reported = true;
        out.usage.inputTokens = 100;
        out.usage.outputTokens = outputTokens;
        return out;
    }
    std::string served = kServed;
    std::int64_t outputTokens = 1000;
    int calls() const {
        std::lock_guard<std::mutex> l(m_);
        return calls_;
    }

private:
    Reply kind_;
    mutable std::mutex m_;
    int calls_ = 0;
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
};

// The last closing line of the route's call records (claude-api/projects/*/calls.jsonl next to the settings file).
Json lastClose(const QString& root) {
    Json last;
    QDirIterator it(root + "/claude-api/projects", {QStringLiteral("calls.jsonl")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.open(QIODevice::ReadOnly)) continue;
        for (const QByteArray& line : f.readAll().split('\n')) {
            auto j = Json::parse(line.toStdString());
            if (j.ok() && j.value()["event"].asString() == "close") last = j.value();
        }
    }
    return last;
}
// The last settle line of the verb route's budget journal (src/ai/api_verb_route.cpp: budget-journal.jsonl).
Json lastSettle(const QString& root) {
    Json last;
    QDirIterator it(root + "/claude-api", {QStringLiteral("budget-journal.jsonl")}, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.open(QIODevice::ReadOnly)) continue;
        for (const QByteArray& line : f.readAll().split('\n')) {
            auto j = Json::parse(line.toStdString());
            if (j.ok() && j.value()["event"].asString() == "settle") last = j.value();
        }
    }
    return last;
}

// The records that could hold a reply's words: every call record (calls.jsonl) and the budget journal of the studio's folder.
QStringList filesHolding(const QString& root, const char* words) {
    QStringList found;
    QDirIterator it(root, {QStringLiteral("calls.jsonl"), QStringLiteral("budget-journal.jsonl")}, QDir::Files | QDir::Hidden,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        if (f.open(QIODevice::ReadOnly) && f.readAll().contains(words)) found << path.mid(root.size());
    }
    return found;
}

struct Studio {
    QTemporaryDir d;
    std::shared_ptr<ScriptedClaude> adapter;
    std::unique_ptr<MainWindow> w;
    StudioAiConnection* conn = nullptr;
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::unique_ptr<AiVerbPanel> panel;

    bool pinned = false;

    explicit Studio(Reply kind) : adapter(std::make_shared<ScriptedClaude>(kind)) {}
    QString ini() const { return d.filePath("settings.ini"); }
    bool open() {
        {
            QSettings s(ini(), QSettings::IniFormat);
            qt::ProviderSettings connection = settings();
            if (pinned) connection.claudePinnedModel = connection.claudeModel;
            qt::saveProviderSettings(s, connection);
            qt::NetworkSettings n;
            n.mode = qt::NetworkMode::ApprovedRemote;
            n.allowlist.push_back({QStringLiteral("api.anthropic.com"), 443, QStringLiteral("Anthropic API"), true});
            qt::saveNetworkSettings(s, n);
            qt::saveStudioProviderPrefs(s, prefs());
            s.sync();
        }
        auto keys = std::make_shared<MemoryStore>();
        keys->items[QString::fromLatin1(qt::kClaudeCredentialTarget)] =
            QStringLiteral("sk-ant-api03-") + QStringLiteral("invented").repeated(5);  // built at run time, never real
        MainWindow::Options o;
        o.settingsFile = ini();
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = keys;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("verb.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        conn = findStudioAiConnection(w.get());
        if (!conn) return false;
        auto a = adapter;
        w->providerFactory().setAdapterBuilder(
            [a](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(a); });
        w->consentStore().grant(qt::consentRequestFor(conn->providerSettings()), qt::ConsentScope::Session);
        conn->setVerbApiConsentRunner([](const ar::Preview&, const QString&) { return true; });
        svc.emplace(ws::WorkspaceService::create(store, "verb-refused").take());
        if (!conn->buildVerbApiRoute().isEmpty()) return false;
        auto t = currentVerbTransport();
        if (!t || !t->label().startsWith(QStringLiteral("Claude API"))) return false;
        panel = std::make_unique<AiVerbPanel>(*svc, "main");
        panel->setTransport(t);
        panel->setVerb(ai::verbs::Verb::Create);
        panel->setSentence("a funk song at 100 BPM");
        return panel->prepare();
    }
};

}  // namespace

class TestMg4048VerbReplyRefused : public QObject {
    Q_OBJECT
private slots:
    void cutOffReplyNotUsed() { sendOnce(Reply::CutOff, "route.api.reply_cut_off"); }
    void chainRefusedReplyKept() { sendOnce(Reply::HiddenCharacter, "response.encoding"); }
    void partOfABrokenStreamIsShown();
    void otherModelIsNamed_data();
    void otherModelIsNamed();

private:
    void sendOnce(Reply kind, const char* code);
};

void TestMg4048VerbReplyRefused::sendOnce(Reply kind, const char* code) {
    Studio s(kind);
    QVERIFY(s.open());
    const std::string head = s.svc->snapshot("main").value().revision.id.str();
    QVERIFY(s.panel->confirmSend());
    QVERIFY(QTest::qWaitFor([&s] { return !s.panel->busy(); }, 10000));
    QTest::qWait(200);  // nothing more is sent later either
    QCOMPARE(s.adapter->calls(), 1);
    const QString status = s.panel->statusText();
    QVERIFY2(status.contains(QString::fromLatin1(code)) && status.contains(QStringLiteral("nothing is resent")) && status.endsWith(savedIn(s.panel->keptReplyFile())),
             qPrintable(status));
    // The person sees what was paid for, whole. Its own file holds it as it came (MG-5231); no record does.
    QVERIFY(s.panel->hasKeptReply());
    QCOMPARE(s.panel->keptReplyText().toStdString(), replyText(kind));
    QVERIFY2(s.panel->keptReplyFile().endsWith(QStringLiteral("/replies/api-call-1.txt")), qPrintable(s.panel->keptReplyFile()));
    QCOMPARE(bytesOf(s.panel->keptReplyFile()), replyText(kind));
    QCOMPARE(s.svc->snapshot("main").value().revision.id.str(), head);  // the reply was not applied
    const Json close = lastClose(s.d.path());
    QVERIFY2(close.isObject(), "the call record has a closing line");
    QCOMPARE(QString::fromStdString(close["outcome"].asString()), QStringLiteral("failed"));
    QCOMPARE(QString::fromStdString(close["code"].asString()), QString::fromLatin1(code));
    QCOMPARE(QString::fromStdString(close["model_served"].asString()), QString::fromLatin1(kServed));
    QCOMPARE(close["input_tokens"].asInt(), std::int64_t(100));
    QCOMPARE(close["output_tokens"].asInt(), std::int64_t(1000));
    QVERIFY(!filesHolding(s.d.path(), kServed).isEmpty());  // control: the search finds what a record holds
    const QStringList leaked = filesHolding(s.d.path(), kWords);
    QVERIFY2(leaked.isEmpty(), qPrintable(leaked.join(QStringLiteral(", "))));
    // MG-4131: the reply arrived and was paid for, so its cost is booked as charged, not held as uncertain.
    const Json settle = lastSettle(s.d.path());
    QVERIFY2(settle.isObject(), "the budget journal has a settle line");
    QVERIFY2(settle["outcome"].asString() == "charged", settle.dump().c_str());
    QVERIFY(settle["cost_micros"].asInt() > 0);
    qInfo("mg4048 verb route: %s kept as %s, 1 request, usage 100/1000, served %s; status: %s", kind == Reply::CutOff ? "cut-off reply" : "hidden character",
          code, kServed, qPrintable(status));
}

// MG-4260 FR-033: the stream broke off. What came is shown and kept in the window like a cut answer, it is no result, and nothing
// is sent again. Planted fault: the adapter's part never reaches the panel.
void TestMg4048VerbReplyRefused::partOfABrokenStreamIsShown() {
    Studio s(Reply::BrokenStream);
    QVERIFY(s.open());
    const std::string head = s.svc->snapshot("main").value().revision.id.str();
    QVERIFY(s.panel->confirmSend());
    QVERIFY(QTest::qWaitFor([&s] { return !s.panel->busy(); }, 10000));
    QTest::qWait(200);
    QCOMPARE(s.adapter->calls(), 1);
    QCOMPARE(s.panel->keptReplyText().toStdString(), replyText(Reply::BrokenStream));
    QCOMPARE(bytesOf(s.panel->keptReplyFile()), replyText(Reply::BrokenStream));
    const QString status = s.panel->statusText();
    QVERIFY2(status.contains(QStringLiteral("stream.incomplete")) && status.contains(QStringLiteral("nothing is resent")) && status.endsWith(savedIn(s.panel->keptReplyFile())), qPrintable(status));
    QCOMPARE(s.svc->snapshot("main").value().revision.id.str(), head);
    QCOMPARE(QString::fromStdString(lastClose(s.d.path())["code"].asString()), QStringLiteral("stream.incomplete"));
    const QStringList leaked = filesHolding(s.d.path(), kWords);
    QVERIFY2(leaked.isEmpty(), qPrintable(leaked.join(QStringLiteral(", "))));
}

void TestMg4048VerbReplyRefused::otherModelIsNamed_data() {
    QTest::addColumn<bool>("brief");
    QTest::addColumn<QString>("served");
    QTest::addColumn<int>("outputTokens");
    QTest::addColumn<QString>("settled");
    for (const bool brief : {false, true}) {
        const std::string where = brief ? "brief editor, " : "verb panel, ";
        QTest::newRow((where + "another model").c_str()) << brief << "claude-other-9" << 1000 << "uncertain";       // no price: the reservation stays
        QTest::newRow((where + "no name").c_str()) << brief << "" << 1000 << "uncertain";                           // ruling 454
        QTest::newRow((where + "its dated name").c_str()) << brief << QString::fromLatin1(kServed) << 1000 << "charged";  // ruling 452
        QTest::newRow((where + "more than reserved").c_str()) << brief << "claude-other-9" << 5000 << "charged";    // ruling 455
    }
}

void TestMg4048VerbReplyRefused::otherModelIsNamed() {
    QFETCH(bool, brief);
    QFETCH(QString, served);
    QFETCH(int, outputTokens);
    QFETCH(QString, settled);
    Studio s(Reply::Whole);
    s.pinned = true;
    s.adapter->served = served.toStdString();
    s.adapter->outputTokens = outputTokens;
    QVERIFY(s.open());
    ProofEPanel* editor = s.panel->proofE();
    QVERIFY(editor);
    const std::string head = s.svc->snapshot("main").value().revision.id.str();
    const auto send = [&](bool again) -> QString {  // what the person reads after pressing Send
        if (brief) {
            editor->setSentence("a funk song at 100 BPM");
            if (editor->prepareAiBrief() && editor->confirmSend()) return "the brief was made";
            return editor->statusText();
        }
        if ((again && !s.panel->prepare()) || !s.panel->confirmSend()) return s.panel->statusText();
        return QTest::qWaitFor([&s] { return !s.panel->busy(); }, 10000) ? s.panel->statusText() : QStringLiteral("no end");
    };
    const QString said = send(false);
    QCOMPARE(s.adapter->calls(), 1);
    const QString code = served.isEmpty() ? QStringLiteral("connect.served_model_not_reported") : QStringLiteral("connect.served_model_mismatch");
    const QString answer = served.isEmpty() ? QStringLiteral("the answer did not name its model") : QStringLiteral("the answer came from %1").arg(served);
    QVERIFY2(said.contains(code) && said.contains("pinned to claude-test-model; " + answer + " and was not used") && said.contains(brief ? "is not resent" : "nothing is resent"), qPrintable(said));
    if (brief) {
        const auto* box = editor->findChild<AiAnswerBox*>("proofEAnswerBox1");
        QVERIFY2(box, qPrintable(said));
        QCOMPARE(box->shownText().toStdString(), replyText(Reply::Whole));
        QCOMPARE(bytesOf(box->routeFile()), replyText(Reply::Whole));  // MG-5231: another model's answer is stored too
    } else {
        QCOMPARE(s.panel->keptReplyText().toStdString(), replyText(Reply::Whole));
        QCOMPARE(bytesOf(s.panel->keptReplyFile()), replyText(Reply::Whole));
    }
    QCOMPARE(s.svc->snapshot("main").value().revision.id.str(), head);
    const Json close = lastClose(s.d.path()), settle = lastSettle(s.d.path());
    QCOMPARE(QString::fromStdString(close["model_served"].asString()), served);
    QCOMPARE(QString::fromStdString(close["code"].asString()), code);
    QVERIFY2(settle["outcome"].asString() == settled.toStdString(), settle.dump().c_str());
    if (settled == "uncertain") QVERIFY2(close["cost_micros"].isNull(), close.dump().c_str());
    else QVERIFY2(settle["cost_micros"].asInt() == close["cost_micros"].asInt() && settle["cost_micros"].asInt() >= outputTokens * 50, settle.dump().c_str());
    QCOMPARE(close["cost_unknown"].asBool(false), outputTokens == 5000);
    QVERIFY(filesHolding(s.d.path(), kWords).isEmpty());

    for (auto* parent : {static_cast<QWidget*>(s.panel.get()), static_cast<QWidget*>(editor)})  // the unsaved reply: "Discard the answer"
        for (auto* box : parent->findChildren<AiAnswerBox*>()) box->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
    const QString next = send(true);  // the same connection sends nothing more
    QCOMPARE(s.adapter->calls(), 1);
    QVERIFY2(next.contains("an earlier answer did not name that model; nothing was sent"), qPrintable(next));
    QCOMPARE(s.svc->snapshot("main").value().revision.id.str(), head);
}

MG_QTEST_MAIN(test_mg4048_verb_reply_refused, TestMg4048VerbReplyRefused)
#include "test_mg4048_verb_reply_refused.moc"
