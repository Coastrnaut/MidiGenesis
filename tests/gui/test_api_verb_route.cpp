// MG-3655 the Claude API verb route (offscreen). The provider is the scripted mock only; nothing reaches a real model or
// the network. Rows: Create through the API route asks the song's consent once (model, key, cap named), sends exactly one
// request after the person's confirm and applies the new chart song; a declined consent sends nothing; the "cli" route
// chosen but not connected never falls to the API even when the API is chosen and available; with only the API chosen,
// the API transport is the current one, labelled with the model and key. MG-4260: nothing of an answer's text is stored by
// itself; with transcripts on, the song keeps one encrypted copy; text that came before a failure is shown.
#include "mg_test_main.h"
#include <QApplication>
#include <QDirIterator>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <fstream>
#include <sstream>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/transcripts.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::shared_ptr<ai::ScriptedModelProvider> provider(const std::string& reply) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-mock-1";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    return std::make_shared<ai::ScriptedModelProvider>("api-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
}

std::shared_ptr<ar::ApiVerbRoute> route(std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = std::filesystem::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}

// MG-4260: the scripted provider reported as a real one, so that its answers count as paid. Nothing real is called.
class PaidScript : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    std::string arrived;  // the script drops the text of a failed call; a real connection may bring a part of it
    bool isMock() const override { return false; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto r = ScriptedModelProvider::send(req);
        if (!r.ok) r.text = arrived;
        return r;
    }
};

std::shared_ptr<PaidScript> paid(ai::StructuredResponse r) {
    auto p = std::make_shared<PaidScript>("api-stand-in", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
    p->arrived = r.text;
    return p;
}

ai::StructuredResponse answered(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in-1";
    return r;
}

// Reverses the text: enough to see that only ciphertext is stored.
class TestCipher : public ws::TranscriptCipher {
public:
    explicit TestCipher(bool works) : works_(works) {}
    std::string scheme() const override { return "test-only-v1"; }
    Result<std::string> protect(std::string_view t) override {
        if (!works_) return Result<std::string>::fail("test.no_cipher", "no cipher here");
        return std::string(t.rbegin(), t.rend());
    }
    Result<std::string> unprotect(std::string_view t) override { return std::string(t.rbegin(), t.rend()); }

private:
    bool works_;
};

// The exchange is kept as the studio's chain keeps it: one row and, with transcripts on, one encrypted transcript.
class Recording : public ai::ModelProvider {
public:
    Recording(std::shared_ptr<ai::ModelProvider> inner, ws::WorkspaceStore& store, bool works)
        : inner_(std::move(inner)), port_(store), audit_(*inner_, port_, ws::AuditBinding{"test", "ai_verb", "claude"}) {
        audit_.setRecordedHook([&store, works](std::int64_t seq, const ai::StructuredRequest& req, const ai::StructuredResponse& r) {
            TestCipher cipher(works);
            const std::string asked = req.turns.empty() ? std::string() : req.turns.front().text;
            (void)ws::keepExchangeTranscript(store, seq, {asked, r.text}, cipher);
        });
    }
    std::string name() const override { return audit_.name(); }
    bool isMock() const override { return audit_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return audit_.capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return audit_.send(r); }
    void cancel() override { audit_.cancel(); }

private:
    std::shared_ptr<ai::ModelProvider> inner_;
    ws::DirectAuditPort port_;
    ws::PersistentAuditProvider audit_;
};

// MG-4822: a connection that is held back after a rate limit, as the studio's chain tells it.
class PausedScript : public PaidScript {
public:
    using PaidScript::PaidScript;
    std::atomic<std::int64_t> heldMs{0};
    std::atomic<int> left{0};
    std::atomic<bool> stop{false}, answer{false};
    std::int64_t waitBeforeSendMs() const override { return heldMs; }
    void cancel() override { stop = true; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        for (int i = 0; i < 3000 && heldMs > 0 && !stop; ++i) QThread::msleep(10);
        if (stop) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled", "cancelled; nothing was sent"));
        ++left;
        for (int i = 0; i < 3000 && !answer; ++i) QThread::msleep(10);
        return PaidScript::send(req);
    }
};

bool textInFiles(const QString& folder, const QByteArray& part) {
    QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (f.open(QIODevice::ReadOnly) && f.readAll().contains(part)) return true;
    }
    return false;
}

bool ask(AiVerbPanel& panel, std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    panel.setTransport(std::make_shared<ApiRouteVerbTransport>(route(std::move(p), folder), [](const ar::Preview&, const QString&) { return true; }));
    panel.setVerb(v::Verb::Create);
    panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    return panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 10000);
}

class StubTransport : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const v::VerbRequest&) override { return {}; }
    void cancel() override {}
};

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() { svc.emplace(ws::WorkspaceService::create(store, "api-route-gui").take()); }
};
}  // namespace

class TestApiVerbRoute : public QObject {
    Q_OBJECT
private slots:
    void createThroughApiRoute() {
        QTemporaryDir dir;
        Song s;
        auto p = provider(fixture("replies/create_valid.txt"));
        int asked = 0;
        ar::Preview seen;
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [&](const ar::Preview& pv, const QString&) {
            ++asked;
            seen = pv;
            return true;
        });
        QVERIFY(t->label().contains("Claude API claude-test-model (key studio)") && t->label().contains("mock"));
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare());
        QCOMPARE(p->calls(), 0);  // nothing before the person's confirm
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QCOMPARE(asked, 1);
        QCOMPARE(seen.model, std::string("claude-test-model"));
        QCOMPARE(seen.capMicros, std::int64_t{5'000'000});
        QCOMPARE(p->calls(), 1);
        QCOMPARE(p->lastRequest().turns.size(), std::size_t{1});
        QVERIFY(p->lastRequest().tools.empty());
        QSignalSpy created(&panel, &AiVerbPanel::createApplied);
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QCOMPARE(created.count(), 1);
        QVERIFY(ar::openCalls(std::filesystem::path(dir.path().toStdWString())).empty());  // the record was closed
    }

    // MG-4822: a request held back after a rate limit does not look sent; when it leaves the page says so, and a cancel in the wait
    // sends nothing.
    void pauseShownInAiVerbs() {
        for (const bool cancel : {false, true}) {
            QTemporaryDir dir;
            Song s;
            auto p = std::make_shared<PausedScript>("api-stand-in", ai::localCompatibleCapabilities(false),
                                                    std::vector<ai::StructuredResponse>{answered(fixture("replies/create_valid.txt"))});
            p->heldMs = 12000;
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return true; }));
            panel.setVerb(v::Verb::Create);
            panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
            QVERIFY(panel.prepare() && panel.confirmSend());
            QTRY_VERIFY2_WITH_TIMEOUT(panel.statusText().startsWith("Waiting 12 s before sending to ") &&
                                          panel.statusText().endsWith("This request has not been sent yet; Cancel send now adds no cost."),
                                      qPrintable(panel.statusText()), 10000);
            QCOMPARE(p->left.load(), 0);
            if (cancel) {
                panel.cancel();
                QCOMPARE(panel.statusText(), QString("Cancelling the wait; the request had not been sent when you cancelled."));
                QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
                QCOMPARE(p->left.load(), 0);
                continue;
            }
            p->heldMs = 0;
            QTRY_VERIFY2_WITH_TIMEOUT(panel.statusText().startsWith("Sending once to "), qPrintable(panel.statusText()), 10000);
            p->answer = true;
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QCOMPARE(p->left.load(), 1);
        }
    }

    // MG-4260 FR-010 (SC-004). Planted fault: the answer is written to a file of the route.
    void apiAnswerIsNotStoredByItself() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        int asked = 0;
        panel.answerBox()->setDropRunner([&] {
            ++asked;
            return AiAnswerBox::Choice::GoBack;
        });
        auto p = paid(answered(fixture("replies/create_unreadable.txt")));
        QVERIFY(ask(panel, p, dir.path()));
        QVERIFY(panel.answerBox()->textOpen());
        QCOMPARE(panel.answerBox()->shownText(), QString::fromStdString(fixture("replies/create_unreadable.txt")));
        QCOMPARE(panel.answerBox()->whereText(), QString("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. Save it as a file to keep it."));
        QVERIFY(textInFiles(dir.path(), "api-call-"));  // the call record is there, without the text
        QVERIFY(!textInFiles(dir.path(), "SECTION"));
        QVERIFY(ws::TranscriptVault(s.store).list().value().empty());
        QVERIFY(ws::ProviderAuditLog(s.store).entries(10).value().empty());
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(asked, 1);
        QCOMPARE(p->calls(), 1);
    }

    // MG-4260 FR-011: the provider keeps the exchange as the studio's chain does (MG-4207); the panel says what became of the
    // encrypted copy. A failed encryption stores no text. Planted fault: the panel writes a copy of its own (two rows).
    void transcriptsOnKeepEncryptedCopy() {
        for (const bool works : {true, false}) {
            QTemporaryDir dir;
            Song s;
            ws::TranscriptVault vault(s.store);
            QVERIFY(vault.configure(true, 30).ok());
            AiVerbPanel panel(*s.svc, "main");
            int asked = 0;
            panel.answerBox()->setDropRunner([&] {
                ++asked;
                return AiAnswerBox::Choice::GoBack;
            });
            const std::string text = fixture("replies/create_unreadable.txt");
            QVERIFY(ask(panel, std::make_shared<Recording>(paid(answered(text)), s.store, works), dir.path()));
            QCOMPARE(ws::ProviderAuditLog(s.store).entries(10).value().size(), std::size_t{1});
            const QString where = panel.answerBox()->whereText();
            QVERIFY2(where.contains("only in this window"), qPrintable(where));
            const auto kept = vault.list().value();
            if (works) {
                QVERIFY2(where.contains("An encrypted copy is in this song's transcripts."), qPrintable(where));
                QCOMPARE(kept.size(), std::size_t{1});
                TestCipher cipher(true);
                const auto opened = vault.open(kept.front().seq, cipher);
                QVERIFY(opened.ok());
                QCOMPARE(opened.value().response, text);
                QVERIFY(opened.value().request.find("industrial metal") != std::string::npos);
            } else {
                QVERIFY2(where.contains("No encrypted copy was kept."), qPrintable(where));
                QVERIFY(kept.empty());
            }
            QVERIFY(!textInFiles(dir.path(), "SECTION"));
            QVERIFY(!panel.mayLoseReply());  // the studio cannot show a transcript's text, so the question still comes
            QCOMPARE(asked, 1);
        }
    }

    // MG-4260 FR-007: what came before the call failed is shown, never applied.
    void partOfAnAnswerIsShown() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::GoBack; });
        const std::string whole = fixture("replies/create_valid.txt");
        ai::StructuredResponse r;
        r.text = whole.substr(0, whole.find("SECTION"));
        r.failure = ai::makeFailure(ai::FailureKind::Network, "test.connection_lost", "the connection was lost");
        QVERIFY(ask(panel, paid(r), dir.path()));
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY2(panel.preview()->text().contains("test.connection_lost"), qPrintable(panel.preview()->text()));
        QCOMPARE(panel.answerBox()->shownText(), QString::fromStdString(r.text));
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].code, std::string("test.connection_lost"));
    }

    void declinedConsentSendsNothing() {
        QTemporaryDir dir;
        Song s;
        auto p = provider(fixture("replies/create_valid.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return false; });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        panel.setVerb(v::Verb::Create);
        panel.setSentence("a funk song");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(p->calls(), 0);
        QVERIFY(!panel.preview()->applyEnabled());
    }

    // MG-4437: the person presses Send and answers the program's own question. A yes counts for the text that was shown.
    void aYesToAnotherTextAsksAgain() {
        QTemporaryDir dir;
        Song s;
        QStringList questions;
        bool allow = false;
        QTimer person;
        connect(&person, &QTimer::timeout, this, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            questions << box->text();
            box->button(allow ? QMessageBox::Yes : QMessageBox::No)->click();
        });
        person.start(20);
        // One send by the person in a program that was just started; returns the number of requests that reached the provider.
        const auto sendOnce = [&] {
            auto p = provider(fixture("replies/create_valid.txt"));
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(std::make_shared<ApiRouteVerbTransport>(route(p, dir.path())));
            panel.setVerb(v::Verb::Create);
            panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
            if (!panel.prepare() || !panel.confirmSend()) return -1;
            return QTest::qWaitFor([&] { return !panel.busy(); }, 10000) ? p->calls() : -1;
        };
        const auto consentFiles = [&] {
            QStringList files;
            for (QDirIterator it(dir.path(), {"consent.json"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) files << it.next();
            return files;
        };
        const auto read = [](const QString& file) {
            QFile f(file);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        };
        const auto write = [](const QString& file, const std::string& bytes) {
            QFile f(file);
            return f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromStdString(bytes)) == qint64(bytes.size());
        };

        QCOMPARE(sendOnce(), 0);  // the person says no
        QCOMPARE(questions.size(), 1);
        QVERIFY(consentFiles().isEmpty());
        // The whole question. The test has its own copy: a change of these words is the owner's decision.
        const QRegularExpression whole(
            "^Allow the Claude API for the song \"[^\"]+\"\\?\n\nModel: claude-test-model\nKey: studio\nCost limit: 5\\.0000 USD\n"
            "Worst case of this request: 0\\.\\d{4} USD\n\nEach request is shown before it is sent\\. Nothing is sent again by itself\\. "
            "A song with a part marked private is never sent\\.$");
        QVERIFY2(whole.match(questions[0]).hasMatch(), qPrintable(questions[0]));

        allow = true;
        QCOMPARE(sendOnce(), 1);
        QCOMPARE(questions.size(), 2);
        QCOMPARE(sendOnce(), 1);  // the same text: no further question
        QCOMPARE(questions.size(), 2);
        QCOMPARE(consentFiles().size(), 1);
        const QString file = consentFiles()[0];
        const QByteArray today = read(file);
        auto stored = Json::parse(today.toStdString());
        QVERIFY(stored.ok());

        Json otherText = stored.value(), noTrace = stored.value();
        otherText["wording_sha256"] = sha256Hex("the text of another version");
        noTrace.mutObject().erase("wording_sha256");
        for (const Json& old : {otherText, noTrace}) {
            const std::string bytes = old.dump() + "\n";
            QVERIFY(write(file, bytes));
            const auto before = questions.size();
            allow = false;
            QCOMPARE(sendOnce(), 0);
            QCOMPARE(questions.size(), before + 1);
            QCOMPARE(questions.last(), questions[0]);
            QCOMPARE(read(file), QByteArray::fromStdString(bytes));  // a no stores nothing
            allow = true;
            QCOMPARE(sendOnce(), 1);
            QCOMPARE(questions.size(), before + 2);
            QCOMPARE(sendOnce(), 1);
            QCOMPARE(questions.size(), before + 2);
        }
    }

    void chosenCliNeverFallsToApi() {
        QTemporaryDir dir;
        auto p = provider("x");
        auto r = route(p, dir.path());
        installApiVerbTransport([] { return true; }, [r] { return r; }, [] {});
        // Only the API chosen: its transport is current.
        auto cur = currentVerbTransport();
        QVERIFY(cur && cur->label().startsWith("Claude API"));
        QCOMPARE(QString::fromStdString(chosenVerbRoute()), QString("api"));
        // Claude Code chosen but not connected: no transport, never the API in its place.
        VerbRoute cli;
        cli.chosen = [] { return true; };
        cli.transport = []() -> std::shared_ptr<VerbTransport> { return nullptr; };
        setVerbRoute("cli", cli);
        QVERIFY(!currentVerbTransport());
        QVERIFY(verbBackendChosen());
        QCOMPARE(QString::fromStdString(chosenVerbRoute()), QString("cli"));
        // Claude Code chosen and connected: the CLI transport.
        auto stub = std::make_shared<StubTransport>();
        cli.transport = [stub]() -> std::shared_ptr<VerbTransport> { return stub; };
        setVerbRoute("cli", cli);
        QCOMPARE(currentVerbTransport(), std::shared_ptr<VerbTransport>(stub));
        clearVerbRoute("cli");
        clearVerbRoute("api");
        QVERIFY(!currentVerbTransport() && !verbBackendChosen());
        QCOMPARE(p->calls(), 0);
    }
};

MG_QTEST_MAIN(test_api_verb_route, TestApiVerbRoute)
#include "test_api_verb_route.moc"
