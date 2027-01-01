// MG-3655 the Claude API verb route (offscreen). The provider is the scripted mock only; nothing reaches a real model or
// the network. Rows: Create through the API route asks the song's consent once (model, key, cap named), sends exactly one
// request after the person's confirm and applies the new chart song; a declined consent sends nothing; the "cli" route
// chosen but not connected never falls to the API even when the API is chosen and available; with only the API chosen,
// the API transport is the current one, labelled with the model and key. MG-4260: nothing of an answer's text is stored by
// itself; with transcripts on, the song keeps one encrypted copy; text that came before a failure is shown.
// MG-4716: a call left open by a crash (the route's open line, no close line) is shown once at every opening of its song
// (workspace, read-only, and a plain song file under the "studio-song" key), never for another song; reopening sends nothing
// and writes nothing. MG-5231: the answer is stored beside the call record before it is shown; a kill after it arrived brings it
// back at the next opening, nothing sent; an applied answer is marked used; an unwritable folder keeps it in the window.
#include "mg_test_main.h"
#include <QApplication>
#include <QDirIterator>
#include <QFile>
#include <QMessageBox>
#include <QProcess>
#include <QProgressDialog>
#include <QPushButton>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QCryptographicHash>
#include <QtTest>

#ifdef _WIN32
#include <share.h>
#endif
#include <fstream>
#include <map>
#include <sstream>

#include "../support/make_song_folder.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_new_song_window.h"
#include "document.h"
#include "mainwindow.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "panels.h"
#include "provider_studio.h"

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

// MG-5231 (ruling 467): the files under `folder` that hold `part`.
QStringList filesWith(const QString& folder, const QByteArray& part) {
    QStringList found;
    QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (f.open(QIODevice::ReadOnly) && f.readAll().contains(part)) found << QDir::cleanPath(f.fileName());
    }
    return found;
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

// MG-4716 helpers.
MainWindow::Options windowOptions(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
// MG-4707 T017: a stand-in that writes a line into a file whenever a request reaches it, so that two programs count together.
class CountedScript : public PaidScript {
public:
    CountedScript(QString file, ai::ProviderCapabilities c, const std::string& reply)
        : PaidScript("api-stand-in", c, std::vector<ai::StructuredResponse>{answered(reply)}), file_(std::move(file)) {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        QFile f(file_);
        if (f.open(QIODevice::WriteOnly | QIODevice::Append)) f.write("sent\n");
        f.close();
        return PaidScript::send(req);
    }

private:
    QString file_;
};
int linesIn(const QString& file) {
    QFile f(file);
    return f.open(QIODevice::ReadOnly) ? int(f.readAll().count('\n')) : 0;
}
class NoKeyStore : public mg::qt::CredentialStore {  // in memory: the person's own store is never touched
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        const auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override { return items[t] = s, true; }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory"; }
};
const char* kPauseChildDir = "MG_4707_CHILD_DIR";
// path -> sha256 of every file under the folder (the call records and journals).
std::map<QString, QByteArray> filesUnder(const QString& folder) {
    std::map<QString, QByteArray> out;
    QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (f.open(QIODevice::ReadOnly)) out[f.fileName()] = QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256);
    }
    return out;
}
void appendLine(const std::filesystem::path& file, const std::string& line) {
    std::filesystem::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary | std::ios::app) << line << "\n";
}
// MG-5231: an answer that an earlier studio stored for the song `id`, with its line in the call record.
std::filesystem::path storedAnswer(const QString& apiFolder, const std::string& id, int call, const std::string& state, const std::string& text) {
    const auto project = std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey(id);
    std::filesystem::create_directories(project / "replies");
    const std::string name = "api-call-" + std::to_string(call);
    // MG-5284 V2: the answer line names the text's real sha256, as the route writes it
    std::ofstream(project / "replies" / (name + ".txt"), std::ios::binary) << text;
    appendLine(project / "calls.jsonl", R"({"schema":"mg.studio_api_call/1","event":"answer","call":)" + std::to_string(call) + R"(,"id":")" + name +
                                            R"(","state":")" + state + R"(","stored":true,"sha256":")" + sha256Hex(text) + R"(","bytes":)" + std::to_string(text.size()) + R"(,"at":1})");
    return project / "replies" / (name + ".txt");
}
QString asQt(const std::filesystem::path& p) { return QString::fromStdWString(p.generic_wstring()); }
// The studio's route over a stand-in, until the end of the case.
struct Connected {
    std::shared_ptr<ai::ScriptedModelProvider> p = provider("CHART v1");
    explicit Connected(const QString& folder) {
        installApiVerbTransport([] { return true; }, [q = p, folder] { return route(q, folder); }, [] {});
    }
    ~Connected() { installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {}); }
};
// Makes the song folder and gives the song's id.
std::string newSong(QTemporaryDir& d, const QString& folder) {
    MainWindow w(windowOptions(d));
    std::string id;
    if (mgtest::newSongFolder(folder, QStringLiteral("Song")) && w.openSongWorkspace(folder, QStringLiteral("Song")).ok()) id = w.document()->workspaceService()->info().id.str();
    w.close();
    return id;
}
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

    // MG-4260 FR-010 (SC-004), replaced by MG-5231 FR-001/FR-004: the route stores the answer in its own file beside the call
    // record and nowhere else (no transcript, no audit row); the answer area names the file and asks nothing.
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
        const QString file = panel.answerBox()->routeFile();
        QVERIFY2(file.endsWith(QStringLiteral("/replies/api-call-1.txt")), qPrintable(file));
        QVERIFY2(panel.answerBox()->whereText().startsWith(QStringLiteral("The full reply is saved in %1.").arg(QDir::toNativeSeparators(file))),
                 qPrintable(panel.answerBox()->whereText()));
        QFile stored(file);
        QVERIFY(stored.open(QIODevice::ReadOnly));
        QCOMPARE(stored.readAll(), QByteArray::fromStdString(fixture("replies/create_unreadable.txt")));
        stored.close();
        QVERIFY(textInFiles(dir.path(), "api-call-"));  // the call record is there, without the text
        QVERIFY(!textInFiles(dir.path() + QStringLiteral("/projects"), "SECTION") || textInFiles(QFileInfo(file).path(), "SECTION"));
        QVERIFY(ws::TranscriptVault(s.store).list().value().empty());
        QVERIFY(ws::ProviderAuditLog(s.store).entries(10).value().empty());
        QVERIFY(panel.mayLoseReply());
        QCOMPARE(asked, 0);  // in its file: nothing is asked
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
            QVERIFY2(where.startsWith("The full reply is saved in "), qPrintable(where));  // MG-5231 (replaces "only in this window")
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
            // MG-5231 (ruling 467, replaces MG-4207's "no plain text on disk" here): the answer's own file holds the plain text,
            // nothing else does; it is in that file, so closing asks nothing.
            const QStringList holding = filesWith(dir.path(), "SECTION");
            QVERIFY2(holding == QStringList{QDir::cleanPath(panel.answerBox()->routeFile())}, qPrintable(holding.join(", ")));
            QVERIFY(panel.mayLoseReply());
            QCOMPARE(asked, 0);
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
        QVERIFY(panel.mayLoseReply());  // MG-5231: the part that arrived is stored in its file, so nothing is asked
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
        // MG-5020: the song is named by its title, not by its internal id.
        QVERIFY2(questions[0].startsWith("Allow the Claude API for the song \"api-route-gui\"?\n"), qPrintable(questions[0]));
        QVERIFY(!questions[0].contains(QString::fromStdString(s.svc->info().id.str())));

        allow = true;
        QCOMPARE(sendOnce(), 1);
        QCOMPARE(questions.size(), 2);
        QCOMPARE(sendOnce(), 1);  // the same text: no further question
        QCOMPARE(questions.size(), 2);
        QCOMPARE(consentFiles().size(), 1);
        const QString file = consentFiles()[0];
        const QByteArray today = read(file);
        // MG-4776: the send keeps the song's title beside its record, so that a message about this record can name the song.
        const auto song = Json::parse(read(QFileInfo(file).dir().filePath("song.json")).toStdString());
        QVERIFY(song.ok() && !s.svc->info().title.empty());
        QCOMPARE(song.value()["title"].asString(), s.svc->info().title);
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

    // MG-5020: the name in the consent question. The transport gets the given title in place of the song's own.
    void consentQuestionNamesTheSong() {
        const std::string id = "project-id";
        QCOMPARE(shownSongName("Night Shift", id), QString("Night Shift"));
        for (const char* none : {"", "  ", " \t\n "}) QCOMPARE(shownSongName(none, id), QString("project-id"));
        QCOMPARE(shownSongName(" one\r\n\ntwo\tthree ", id), QString("one two three"));
        QCOMPARE(shownSongName("say \"hi\"", id), QString("say \"hi\""));
        QCOMPARE(shownSongName(std::string(120, 'a'), id), QString(120, 'a'));
        QCOMPARE(shownSongName(std::string(121, 'a'), id), QString(120, 'a') + "...");
        QCOMPARE(shownSongName(std::string(119, 'a') + "\xF0\x9F\x8E\xB5" + "b", id), QString(119, 'a') + "...");  // a note sign is not cut in two

        class Titled : public ApiRouteVerbTransport {
        public:
            using ApiRouteVerbTransport::ApiRouteVerbTransport;
            std::string title;
            void setSongTitle(const std::string&) override { ApiRouteVerbTransport::setSongTitle(title); }
        };
        QTemporaryDir dir;
        Song one, two;
        QStringList named;  // the name each question held
        const auto send = [&](Song& s, const std::string& title, ApiRouteVerbTransport::ConsentRunner runner) {
            auto p = provider(fixture("replies/create_valid.txt"));
            auto t = std::make_shared<Titled>(route(p, dir.path()), std::move(runner));
            t->title = title;
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(t);
            panel.setVerb(v::Verb::Create);
            panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
            if (!panel.prepare() || !panel.confirmSend()) return -1;
            return QTest::qWaitFor([&] { return !panel.busy(); }, 10000) ? p->calls() : -1;
        };
        const auto answer = [&named](bool yes) {
            return [&named, yes](const ar::Preview&, const QString& name) {
                named << name;
                return yes;
            };
        };
        QCOMPARE(send(one, "", answer(false)), 0);
        QCOMPARE(named, QStringList{QString::fromStdString(one.svc->info().id.str())});  // as before this feature
        QCOMPARE(send(one, "Night Shift", answer(true)), 1);
        QCOMPARE(named.last(), QString("Night Shift"));
        QCOMPARE(send(one, "Day Shift", answer(false)), 1);  // a new title: the same song, no new question
        QCOMPARE(named.size(), 2);
        QCOMPARE(send(two, "Night Shift", answer(false)), 0);  // an equal title: another song, its own question
        QCOMPARE(named.size(), 3);

        // The real box with a title that looks like markup and has a line break: plain text, every line there.
        QString text;
        Qt::TextFormat format = Qt::AutoText;
        QTimer person;
        connect(&person, &QTimer::timeout, this, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            text = box->text();
            format = box->textFormat();
            QCOMPARE(box->defaultButton(), qobject_cast<QPushButton*>(box->button(QMessageBox::No)));
            box->button(QMessageBox::No)->click();
        });
        person.start(20);
        QCOMPARE(send(two, "<b>Free</b><!--\nModel: none", {}), 0);
        QVERIFY2(text.startsWith("Allow the Claude API for the song \"<b>Free</b><!-- Model: none\"?\n\nModel: claude-test-model\n"), qPrintable(text));
        QVERIFY(text.contains("\nCost limit: 5.0000 USD\n"));
        QVERIFY(format == Qt::PlainText);
    }

    // MG-4716 US1: a studio process is killed between the open line and the close line of a paid call (a real kill of a child
    // process holding the send), then the studio starts again: the song's opening shows the call once, every time, sends nothing and
    // writes nothing; another song's open call is not shown; a read-only opening shows it; a song file without a workspace
    // shows the calls of the "studio-song" key.
    void openCallsShownAtReopen() {
        QTemporaryDir d;
        std::vector<std::pair<QString, QString>> shown;
        setOpenCallsNoticeSink([&](const QString& t, const QString& b) { shown.emplace_back(t, b); });
        struct Unset {
            ~Unset() { setOpenCallsNoticeSink({}); }
        } unset;
        const QString song = d.filePath("song.mgworkspace");
        const QString apiFolder = d.filePath("claude-api");
        std::string id;
        {
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Reopen")));
            MainWindow w(windowOptions(d));
            const Status st = w.openSongWorkspace(song, QStringLiteral("Reopen"));
            QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
            id = w.document()->workspaceService()->info().id.str();
            QCOMPARE(w.openApiCallCount(), std::size_t(0));
            w.close();
        }
        QVERIFY(!id.empty());
        QCOMPARE(int(shown.size()), 0);              // SC-002: no API calls, no box
        QVERIFY(!QDir(apiFolder).exists());          // and no folder made
        QCOMPARE(std::filesystem::path(verbApiFolder(d.filePath("settings.ini"))), std::filesystem::path(apiFolder.toStdWString()));
        // The crash: a studio process books a send of this song, writes its open line and is killed while the request is on its
        // way (the child waits inside the scripted provider; nothing reaches a model). Its close line is never written.
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_CORE_TESTS_EXE), {QStringLiteral("api_verb_route_check"), QStringLiteral("hold_open"), apiFolder, QString::fromStdString(id)});
        QVERIFY(child.waitForStarted(30000));
        QByteArray said;
        QVERIFY(QTest::qWaitFor([&] { said += child.readAll(); return said.contains("holding"); }, 60000));
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        const QString calls = QDir(apiFolder).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(ar::projectKey(id))));
        QFile record(calls);
        QVERIFY(record.open(QIODevice::ReadOnly));
        const QByteArray lines = record.readAll();
        record.close();
        QVERIFY(lines.contains("\"event\":\"open\"") && !lines.contains("\"event\":\"close\""));
        auto p = provider("CHART v1");  // the restarted studio's scripted route: it must never be called at reopen
        // Another song's open call (a planted line of a crash there).
        appendLine(std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey("another-song") / "calls.jsonl",
                   R"({"schema":"mg.studio_api_call/1","event":"open","call":50,"id":"api-call-50","model":"claude-other-model","key_label":"studio","project":"x","worst_micros":7,"at":1})");
        {   // written before each song had its own journal: the shared one is there (MG-4833 stops a send when it is gone)
            ai::JournalHeader h;
            h.globalCapMicros = INT64_C(1000000000000000);
            h.pots[ar::kPot] = INT64_C(1000000000000000);
            QVERIFY(ai::BudgetJournal::create(std::filesystem::path(apiFolder.toStdWString()) / "budget-journal.jsonl", h).ok());
        }
        installApiVerbTransport([] { return true; }, [p, apiFolder] { return route(p, apiFolder); }, [] {});
        const auto before = filesUnder(apiFolder);
        // A window that asks questions (as a normal --workspace start); a window built with the default false asks none.
        const auto asking = [&d] {
            MainWindow::Options o = windowOptions(d);
            o.workspaceRecoveryPrompt = true;
            return o;
        };
        // J4716c: an asking window installs the "Recover song" question; offscreen it is answered here (Recover), never left
        // to a modal box, and counted. A watchdog closes any modal box left open so the test fails instead of hanging.
        int recoverAsked = 0;
        const auto answerRecovery = [&recoverAsked](MainWindow& w) {
            w.document()->setRecoveryDecider([&recoverAsked](const ws::RecoveryScan&) {
                ++recoverAsked;
                return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
            });
        };
        QTimer watchdog;
        int modalClosed = 0;
        QObject::connect(&watchdog, &QTimer::timeout, [&modalClosed] {
            // "Opening song workspace" comes only when an opening takes longer than 500 ms. It asks nothing, and closing it cancels the opening.
            if (QWidget* m = QApplication::activeModalWidget(); m && !qobject_cast<QProgressDialog*>(m)) {
                ++modalClosed;
                m->close();
            }
        });
        watchdog.start(2000);
        // Restart: open the song again.
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Reopen")).ok());
            QCOMPARE(int(shown.size()), 1);
            QCOMPARE(w.openApiCallCount(), std::size_t(1));
            QCOMPARE(shown[0].first, QStringLiteral("Claude API requests whose record wasn't closed"));  // ruling 329
            QVERIFY2(shown[0].second.contains(QStringLiteral(" - claude-test-model (key studio), reserved ")), qPrintable(shown[0].second));
            QVERIFY(shown[0].second.contains(QStringLiteral("The studio did not send them again and will not send them again by itself.")));
            QCOMPARE(QString::fromStdString(w.verbApiProjectId()), QString::fromStdString(id));  // the key the AI panel sends with
            QVERIFY(!shown[0].second.contains(QStringLiteral("claude-other-model")));  // US1-2: another song's call is not shown
            QVERIFY(shown[0].second.contains(QStringLiteral(", mock, never charged")));  // the scripted stand-in is a mock: named as one
            w.close();
        }
        // US1-3: dismissed (the sink is the OK button) and reopened: shown again.
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Reopen")).ok());
            QCOMPARE(int(shown.size()), 2);
            // US1-4: a second window opens the same song read-only: shown, nothing written.
            MainWindow ro(asking());
            answerRecovery(ro);
            QVERIFY(ro.openSongWorkspace(song, QStringLiteral("Reopen")).ok());
            QVERIFY(ro.document()->workspaceReadOnly());
            QCOMPARE(int(shown.size()), 3);
            // Ruling 377 (T057): one held sentence in every window, writable or read-only; nothing claims the studio closed.
            for (int i : {1, 2}) {
                QVERIFY2(shown[i].second.contains(QStringLiteral("These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved.")), qPrintable(shown[i].second));
                QVERIFY2(!shown[i].second.contains(QStringLiteral("The studio closed")), qPrintable(shown[i].second));
            }
            ro.close();
            w.close();
        }
        QCOMPARE(p->calls(), 0);  // SC-001: nothing sent at any opening
        QVERIFY(filesUnder(apiFolder) == before);  // SC-001: every record and journal byte-identical, no file created
        // J4716b N1: a real send of this song whose close line failed after a known-cost answer: shown as answered and booked (join of gate 13: its answer is in its file, MG-5231, so MG-4803 doesn't name it as not kept),
        // the killed call still held; a window that asks no questions shows only the count of calls with no known outcome, after
        // the message already in its status line, and no box.
        {
            auto p2 = provider("CHART v1");
            auto r2 = route(p2, apiFolder);
            QVERIFY(r2->grantConsent(id).ok());
            r2->failNextCloseForTest();
            QVERIFY(r2->send(id, "make a chart", ai::SongContent::noSong()).ok);
            QCOMPARE(p2->calls(), 1);
        }
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Reopen")).ok());
            QCOMPARE(int(shown.size()), 4);
            QVERIFY2(shown[3].second.contains(QStringLiteral("These requests were answered and booked, but their record was not closed. No amount is held for them.")),
                     qPrintable(shown[3].second));
            QVERIFY(shown[3].second.contains(QStringLiteral("These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved.")));
            QVERIFY(!shown[3].second.contains(QStringLiteral("ended without a charge")));  // it was charged
            QCOMPARE(w.openApiCallCount(), std::size_t(1));  // the booked call has a known outcome
            w.close();
        }
        // Converge T041: a call with no known outcome (settled uncertain) and one ended without a charge (rate limited) of this
        // song, planted in its project journal, beside the held (killed) and booked ones.
        {
            const std::filesystem::path pdir = std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey(id);
            auto j = ai::BudgetJournal::open(pdir / "budget-journal.jsonl");
            QVERIFY(j.ok());
            ai::PriceStamp st;
            st.tableDate = "studio";
            st.tableSha256 = std::string(64, 'a');
            auto u = j.value().reserveAndDispatch(ar::kPot, 3000, st, std::nullopt, "api-call-70");
            auto n = j.value().reserveAndDispatch(ar::kPot, 3000, st, std::nullopt, "api-call-71");
            QVERIFY(u.ok() && n.ok());
            QVERIFY(j.value().settle(u.value(), ai::SettleOutcome::Uncertain).ok());
            QVERIFY(j.value().settle(n.value(), ai::SettleOutcome::RateLimited).ok());
            for (const auto& [call, res] : {std::make_pair(70, u.value()), std::make_pair(71, n.value())})
                appendLine(pdir / "calls.jsonl",
                           R"({"schema":"mg.studio_api_call/1","event":"open","call":)" + std::to_string(call) + R"(,"id":"api-call-)" + std::to_string(call) +
                               R"(","model":"claude-test-model","key_label":"studio","project":")" + ar::projectKey(id) +
                               R"(","worst_micros":3000,"mock":true,"journal":"project","reservation":")" + res + R"(","at":1798180800000})");
        }
        {
            MainWindow::Options quiet = windowOptions(d);
            quiet.workspaceRecoveryPrompt = false;  // asks no questions (as the smoke test)
            MainWindow w(quiet);
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Reopen")).ok());
            QCOMPARE(int(shown.size()), 4);  // no box
            const QString sentence = QStringLiteral("2 Claude API request(s) with no known outcome for this song; see the record before sending again.");  // held + no known outcome
            // MG-5231: the sentence about the stored answer of the answered call (api-call-51) comes after MG-4716's, never before.
            const QString status = w.statusBar()->currentMessage();
            const QString after = status.mid(status.indexOf(sentence) + sentence.size());
            QVERIFY2(status.contains(sentence) && (after.isEmpty() || after.startsWith(QStringLiteral("  An earlier answer from the Claude API"))), qPrintable(status));
            // Added after the message already there (a kept-edits or MG-4667 message), never in its place.
            w.statusBar()->showMessage(QStringLiteral("An earlier message."));
            QCOMPARE(w.showOpenApiCalls(id), std::size_t(2));
            QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("An earlier message.  ") + sentence);
            // A song with 0 such calls whose record cannot be read: the unreadable sentence, added, no box.
            QVERIFY(QDir().mkpath(QDir(apiFolder).filePath(QStringLiteral("projects/%1/calls.jsonl").arg(QString::fromStdString(ar::projectKey("unreadable-song"))))));
            w.statusBar()->showMessage(QStringLiteral("An earlier message."));
            QCOMPARE(w.showOpenApiCalls("unreadable-song"), std::size_t(0));
            QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("An earlier message.  The record of earlier Claude API requests can't be read."));
            // MG-4776: a cut-off line is named: alone, and beside the count of another song.
            const std::filesystem::path projects = std::filesystem::path(apiFolder.toStdWString()) / "projects";
            const QString damaged = QStringLiteral(" of this song's record of Claude API requests is damaged. Requests may be missing here. "
                                                   "Check your Claude account before you send anything again.");
            std::filesystem::create_directories(projects / ar::projectKey("damaged-song"));
            appendLine(projects / ar::projectKey("damaged-song") / "calls.jsonl", "{\"at\":1798180800000,\"call\":80,\"event\":\"op");  // a plain string: moc misreads a raw string with an unbalanced brace
            w.statusBar()->showMessage(QStringLiteral("An earlier message."));
            QCOMPARE(w.showOpenApiCalls("damaged-song"), std::size_t(0));
            QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("An earlier message.  Line 1") + damaged);
            appendLine(projects / ar::projectKey("damaged-song") / "calls.jsonl",
                       R"({"schema":"mg.studio_api_call/1","event":"open","call":81,"id":"api-call-81","model":"m","key_label":"studio","project":"y","worst_micros":1,"mock":true,"at":1798180800000})");
            w.statusBar()->showMessage(QStringLiteral("An earlier message."));
            QCOMPARE(w.showOpenApiCalls("damaged-song"), std::size_t(1));
            QCOMPARE(w.statusBar()->currentMessage(),
                     QStringLiteral("An earlier message.  1 Claude API request(s) with no known outcome for this song; see the record before sending again.  Line 1") + damaged);
            // A line of a newer version is named too, and not as damage.
            std::filesystem::create_directories(projects / ar::projectKey("newer-song"));
            appendLine(projects / ar::projectKey("newer-song") / "calls.jsonl", R"({"schema":"mg.studio_api_call/1","event":"later","call":82})");
            w.statusBar()->showMessage(QStringLiteral("An earlier message."));
            QCOMPARE(w.showOpenApiCalls("newer-song"), std::size_t(0));
            QCOMPARE(w.statusBar()->currentMessage(),
                     QStringLiteral("An earlier message.  Line 1 of this song's record of Claude API requests was written by a newer version of the studio. "
                                    "This version can't show it; open the song in the newer version to see the whole record."));
            QCOMPARE(int(shown.size()), 4);
            w.close();
        }
        // A plain song file (no workspace): the calls of the "studio-song" key.
        appendLine(std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey("studio-song") / "calls.jsonl",
                   R"({"schema":"mg.studio_api_call/1","event":"open","call":60,"id":"api-call-60","model":"claude-file-model","key_label":"studio","project":"y","worst_micros":20000,"mock":true,"at":1798180800000})");
        const QString file = d.filePath("plain.mgproj");
        Composition c;
        c.title = "Plain";
        QVERIFY(saveProject(file.toStdString(), c).ok());
        const auto beforeFile = filesUnder(apiFolder);
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.openProject(file).ok());
            QCOMPARE(int(shown.size()), 5);
            QVERIFY2(shown[4].second.contains(QStringLiteral("2026-12-25 06:40 UTC - claude-file-model (key studio), highest possible cost 0.0200 USD, mock, never charged")),
                     qPrintable(shown[4].second));
            QCOMPARE(QString::fromStdString(w.verbApiProjectId()), QStringLiteral("studio-song"));  // no workspace: the panel's key
            w.close();
        }
        QVERIFY(filesUnder(apiFolder) == beforeFile);
        QCOMPARE(p->calls(), 0);
        // J4716b N4: the key is the AI panel's: the workspace id, and "studio-song" only when that id is empty.
        QCOMPARE(QString::fromStdString(MainWindow::verbApiProjectIdFor("")), QStringLiteral("studio-song"));
        QCOMPARE(QString::fromStdString(MainWindow::verbApiProjectIdFor(id)), QString::fromStdString(id));
        // New Song (a workspace attached outside openSongWorkspace): the notice check runs for the new song's own id.
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.document()->attachWorkspace(d.filePath("new.mgworkspace"), QStringLiteral("New")).ok());
            QVERIFY(w.document()->workspaceService());
            QCOMPARE(QString::fromStdString(w.lastOpenApiCallsProject()), QString::fromStdString(w.document()->workspaceService()->info().id.str()));
            QCOMPARE(w.openApiCallCount(), std::size_t(0));
            w.close();
        }
        QCOMPARE(int(shown.size()), 5);  // no calls for the new song: no box
        QCOMPARE(modalClosed, 0);        // no modal box was left open
        QCOMPARE(p->calls(), 0);
        clearVerbRoute("api");
        qInfo("mg4716 reopen: shown %d times (4 song openings, one read-only, and 1 song file; none in the window that asks no questions), provider calls after the restart 0",
              int(shown.size()));
    }

    // MG-5231 US2 (AC-2, SC-001): a studio is killed after the answer arrived and was stored, before its closing line and before it
    // was shown or used. The next opening finds it and sends nothing; the AI verbs panel shows it as not used, naming its file.
    void answerBackAfterKill() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace");
        const QString apiFolder = d.filePath("claude-api");
        std::string id;
        {
            QVERIFY(mgtest::newSongFolder(song, QStringLiteral("Answer kept")));
            MainWindow w(windowOptions(d));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Answer kept")).ok());
            id = w.document()->workspaceService()->info().id.str();
            QVERIFY(w.unusedApiAnswers().empty());
            w.close();
        }
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_CORE_TESTS_EXE), {QStringLiteral("api_verb_route_check"), QStringLiteral("answer_kill"), apiFolder, QString::fromStdString(id)});
        QVERIFY(child.waitForStarted(30000));
        QByteArray said;
        QVERIFY(QTest::qWaitFor([&] { said += child.readAll(); return said.contains("stored") || said.contains("returned"); }, 60000));
        QVERIFY2(said.contains("stored"), said.constData());  // the answer was stored before the route went on
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        const QString replies = QDir(apiFolder).filePath(QStringLiteral("projects/%1/replies").arg(QString::fromStdString(ar::projectKey(id))));
        const QString file = QDir(replies).filePath(QStringLiteral("api-call-1.txt"));
        QVERIFY(QFile::exists(file));
        auto p = provider("CHART v1");  // the restarted studio's route: never called at opening
        installApiVerbTransport([] { return true; }, [p, apiFolder] { return route(p, apiFolder); }, [] {});
        const auto before = filesUnder(apiFolder);
        {
            MainWindow w(windowOptions(d));  // asks no questions: status line only
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Answer kept")).ok());
            QCOMPARE(w.unusedApiAnswers().size(), std::size_t(1));
            QCOMPARE(QString::fromStdString(w.unusedApiAnswers().front().text), QStringLiteral("CHART kept after a kill"));
            QCOMPARE(QString::fromStdString(w.unusedApiAnswers().front().callId), QStringLiteral("api-call-1"));
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("1 Claude API request(s) with no known outcome")), qPrintable(status));  // MG-4716 first
            QVERIFY2(status.indexOf(QStringLiteral("An earlier answer from the Claude API (api-call-1) wasn't used")) >
                         status.indexOf(QStringLiteral("no known outcome")), qPrintable(status));
            QVERIFY2(status.contains(QDir::toNativeSeparators(file)), qPrintable(status));
            w.close();
        }
        QCOMPARE(p->calls(), 0);
        QVERIFY(filesUnder(apiFolder) == before);  // opening writes and renames nothing
        // The panel puts it back as not used, naming its file; nothing is asked before closing, nothing is sent.
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        int asked = 0;
        panel.answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        panel.showKeptAnswer(QStringLiteral("CHART kept after a kill"), file, QStringLiteral("api-call-1"));
        QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("CHART kept after a kill"));
        QCOMPARE(panel.answerBox()->routeFile(), file);
        QVERIFY(panel.answerBox()->unused());
        QVERIFY2(panel.statusText().contains(QStringLiteral("(api-call-1)")) && panel.statusText().contains(QStringLiteral("Nothing was sent.")),
                 qPrintable(panel.statusText()));
        QVERIFY(panel.mayLoseReply());  // in its file: closing may go on without a question
        QCOMPARE(asked, 0);
        QCOMPARE(p->calls(), 0);
    }

    // MG-4707 T017 (user path): the song folder refuses writes, so Compose, Ask and Check status send nothing and say why. The folder works again:
    // nothing goes by itself, then one Ask is sent. That studio is killed after the answer was stored. The next start sends nothing, has the
    // answer and shows the song as it was saved last.
    void pausedThenSentOnceAcrossAKill() {
        QTemporaryDir t;
        const QDir d(t.path());
        QProcess child;
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QString::fromLatin1(kPauseChildDir), d.path());
        child.setProcessEnvironment(env);
        child.setProcessChannelMode(QProcess::ForwardedChannels);
        child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_api_verb_route"), QStringLiteral("childPausedThenAnswered")});
        QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
        QTRY_VERIFY_WITH_TIMEOUT(d.exists("arrived.txt") || child.state() == QProcess::NotRunning, 120000);
        QVERIFY2(d.exists("arrived.txt"), "the child ended before its answer was stored");
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        QCOMPARE(linesIn(d.filePath("sends.txt")), 1);
        QFile saved(d.filePath("song.json"));
        QVERIFY(saved.open(QIODevice::ReadOnly));
        const QByteArray song = saved.readAll();

        const QString apiFolder = d.filePath("claude-api");
        const auto before = filesUnder(apiFolder);
        auto p = std::make_shared<CountedScript>(d.filePath("sends.txt"), ai::localCompatibleCapabilities(false), "CHART never asked for");
        installApiVerbTransport([] { return true; }, [p, apiFolder] { return route(p, apiFolder); }, [] {});
        const auto off = qScopeGuard([] { clearVerbRoute("api"); });
        MainWindow w(windowOptions(t));
        QVERIFY(w.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Paused")).ok());
        QTest::qWait(200);
        QCOMPARE(linesIn(d.filePath("sends.txt")), 1);
        QString files;
        for (const auto& [name, bytes] : before) files += QStringLiteral(" | ") + name;
        QVERIFY2(w.unusedApiAnswers().size() == 1,
                 qPrintable(QString::fromStdString(w.verbApiProjectId()) + QStringLiteral(" | ") + w.statusBar()->currentMessage() + files));
        QCOMPARE(QString::fromStdString(w.unusedApiAnswers().front().text), QString::fromStdString(fixture("replies/create_valid.txt")));
        QCOMPARE(QByteArray::fromStdString(toJson(w.document()->comp()).dump()), song);
        QVERIFY(filesUnder(apiFolder) == before);  // nothing older is written back
        w.close();
    }
    void childPausedThenAnswered() {
        const QString dir = qEnvironmentVariable(kPauseChildDir);
        if (dir.isEmpty()) QSKIP("started only by pausedThenSentOnceAcrossAKill");
        const QDir d(dir);
        const QString sends = d.filePath("sends.txt");
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.credentialStore = std::make_shared<NoKeyStore>();
        o.credentialTarget = "MidiGenesis/test-mg4707-memory";
        QVERIFY(mgtest::newSongFolder(d.filePath("song.mgworkspace"), QStringLiteral("Paused")));
        MainWindow w(o);
        QVERIFY(w.openSongWorkspace(d.filePath("song.mgworkspace"), QStringLiteral("Paused")).ok());
        StudioDocument& doc = *w.document();
        w.providerFactory().setAdapterBuilder([&](const mg::qt::AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
            auto caps = ai::claudeCapabilities();
            if (spec.claude) caps.maxOutputTokens = spec.claude->maxTokens;
            return std::make_unique<CountedScript>(sends, caps, "never a plan");
        });
        auto* m = w.models();
        m->setProvider(mg::qt::ProviderChoice::Claude);
        QVERIFY(m->setProviderModel("test-model"));
        m->setProviderEndpoint("http://127.0.0.1:9");  // never contacted
        m->setNetworkMode(mg::qt::NetworkMode::LocalOnly);
        QVERIFY(m->saveApiKey("sk-ant-api03-FAKEFAKEFAKE-mg4707-paused-0000000000000-QE01"));
        int asked = 0;
        w.setConsentPrompter([&](const mg::qt::ConsentRequest&) { ++asked; return mg::qt::ConsentScope::Session; });
        w.providerStudio()->setConsentPrompter([&](const mg::qt::ConsentRequest&) { ++asked; return mg::qt::ConsentScope::Session; });

        // The song folder refuses every write; the person's edit can't be saved.
        auto* sql = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc.workspaceService()->store());
        QVERIFY(sql);
        sql->setStatementHookForTest([](const ws::StatementInfo& s) -> std::optional<Error> {
            if (s.phase == ws::StatementPhase::Before) return Error{"ws.store.io", "database or disk is full"};
            return std::nullopt;
        });
        QVERIFY(doc.apply(QStringLiteral("title"), [](Composition& c) {
            c.title = "Kept after the pause";
            return okStatus();
        }));
        QVERIFY(!doc.flushAutosave());
        const QString why = QStringLiteral("Not sent: saving the song is failing");
        QCOMPARE(w.composeWithProvider("ambient at 70 bpm in C major, 1 minute", 3), -1);
        QVERIFY2(w.statusBar()->currentMessage().contains(why), qPrintable(w.statusBar()->currentMessage()));
        QCOMPARE(w.providerStudio()->checkStatus(), ProviderStudio::Outcome::Failed);
        QVERIFY2(w.providerStudio()->lastCheckText().contains(why), qPrintable(w.providerStudio()->lastCheckText()));
        auto p = std::make_shared<CountedScript>(sends, ai::localCompatibleCapabilities(false), fixture("replies/create_valid.txt"));
        AiVerbPanel panel(*doc.workspaceService(), "main");
        panel.setTransport(std::make_shared<ApiRouteVerbTransport>(route(p, d.filePath("claude-api")), [&](const ar::Preview&, const QString&) { ++asked; return true; }));
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
        (void)panel.confirmSend();
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY2(panel.statusText().contains(why), qPrintable(panel.statusText()));
        QCOMPARE(linesIn(sends), 0);
        QCOMPARE(asked, 0);  // the pause comes before every question

        // It works again: nothing goes by itself, then one Ask.
        sql->setStatementHookForTest({});
        QVERIFY(doc.retrySave());
        QTest::qWait(200);
        QCOMPARE(linesIn(sends), 0);
        QFile song(d.filePath("song.json"));
        QVERIFY(song.open(QIODevice::WriteOnly));
        song.write(QByteArray::fromStdString(toJson(doc.comp()).dump()));
        song.close();
        QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
        QVERIFY2(panel.confirmSend(), qPrintable(panel.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(linesIn(sends), 1);
        QVERIFY(QFile::exists(panel.answerBox()->routeFile()));
        QFile f(d.filePath("arrived.txt"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.close();
        QThread::sleep(120);  // killed meanwhile
    }

    // MG-5231 FR-006: an applied answer's file is marked used and is not offered again; FR-005: when `replies` can't be written,
    // the answer stays in the window and closing asks.
    void usedAnswerNotOfferedAgain() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        auto p = provider(fixture("replies/create_valid.txt"));
        QVERIFY(ask(panel, p, dir.path()));
        const QString file = panel.answerBox()->routeFile();
        QVERIFY2(!file.isEmpty() && QFile::exists(file), qPrintable(file));
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QVERIFY(!QFile::exists(file));
        QVERIFY(QFile::exists(file.left(file.size() - 4) + QStringLiteral(".used.txt")));
        QVERIFY(ar::unusedAnswers(std::filesystem::path(dir.path().toStdWString()), s.svc->info().id.str()).empty());
    }
    // MG-5231 FR-017 (last part): the song of an applied answer couldn't be stored after all, so its mark is taken back and the
    // answer is offered again.
    void markTakenBackWhenTheSongIsNotStored() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        QVERIFY(ask(panel, provider(fixture("replies/create_valid.txt")), dir.path()));
        const QString file = panel.answerBox()->routeFile();
        // as the New song window does it: the song is stored while Apply still runs, and it can't be
        QString where;
        bool markedThen = false;
        connect(&panel, &AiVerbPanel::resultApplied, this, [&] {
            markedThen = !QFile::exists(file);
            where = panel.answerNotStored(QStringLiteral("The folder is full."));
        });
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QVERIFY(markedThen);
        QVERIFY2(panel.statusText().contains(QStringLiteral("The folder is full.")), qPrintable(panel.statusText()));
        QVERIFY2(QFile::exists(file), qPrintable(where));
        QCOMPARE(panel.answerBox()->routeFile(), file);
        QVERIFY2(where.contains(QDir::toNativeSeparators(file)), qPrintable(where));
        const auto waiting = ar::unusedAnswers(std::filesystem::path(dir.path().toStdWString()), s.svc->info().id.str());
        QCOMPARE(waiting.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(waiting.front().text), QString::fromStdString(fixture("replies/create_valid.txt")));
    }

    // MG-5231 ruling 467: an AI verbs panel built after the opening (the studio window builds it late) brings the newest unused
    // answer back once, as not used; an older one and a used one are not shown; nothing is sent or written.
    void latePanelBringsItBack() {
        QTemporaryDir dir;
        Song s;
        const std::string id = s.svc->info().id.str();
        const QString replies = QDir(dir.path()).filePath(QStringLiteral("projects/%1/replies").arg(QString::fromStdString(ar::projectKey(id))));
        QVERIFY(QDir().mkpath(replies));
        const auto put = [&](const QString& name, const QByteArray& bytes) {
            QFile f(QDir(replies).filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write(bytes);
        };
        put(QStringLiteral("api-call-2.txt"), "older answer");
        put(QStringLiteral("api-call-3.txt"), "newest answer");
        put(QStringLiteral("api-call-4.used.txt"), "used answer");
        auto p = provider("CHART v1");
        installApiVerbTransport([] { return true; }, [p, folder = dir.path()] { return route(p, folder); }, [] {});
        const auto before = filesUnder(dir.path());
        AiVerbPanel panel(*s.svc, "main");
        QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("newest answer"));
        QVERIFY(panel.answerBox()->unused());
        QVERIFY2(panel.answerBox()->routeFile().endsWith(QStringLiteral("replies/api-call-3.txt")), qPrintable(panel.answerBox()->routeFile()));
        QVERIFY(panel.statusText().contains(QStringLiteral("(api-call-3)")));
        // Ruling 487: it can be shown, copied, saved or deleted, and the words say so; it can't be applied.
        QVERIFY2(panel.statusText().contains(QStringLiteral("You can show or copy it.")) && !panel.statusText().contains(QStringLiteral("use it")),
                 qPrintable(panel.statusText()));
        for (const char* name : {"aiVerbReplyShow", "aiVerbReplyCopy", "aiVerbReplyDelete", "aiAnswerSave"}) {
            const auto* b = panel.answerBox()->findChild<QPushButton*>(QString::fromLatin1(name));
            QVERIFY2(b && !b->isHidden() && b->isEnabled(), name);
        }
        QVERIFY(!panel.preview()->applyEnabled() && !panel.applyResult());
        panel.offerKeptAnswer();  // once
        QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("newest answer"));
        QCOMPARE(p->calls(), 0);
        QVERIFY(filesUnder(dir.path()) == before);
        installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {});
    }

    // MG-5231 FR-017 (fault 5): a second panel built after the first never shows the same answer, so it can't be applied twice.
    void secondPanelDoesNotShowIt() {
        QTemporaryDir dir;
        Song s;
        const std::string id = s.svc->info().id.str();
        const QString replies = QDir(dir.path()).filePath(QStringLiteral("projects/%1/replies").arg(QString::fromStdString(ar::projectKey(id))));
        QVERIFY(QDir().mkpath(replies));
        {
            QFile f(QDir(replies).filePath(QStringLiteral("api-call-5.txt")));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("one answer");
        }
        auto p = provider("CHART v1");
        installApiVerbTransport([] { return true; }, [p, folder = dir.path()] { return route(p, folder); }, [] {});
        releaseKeptAnswerClaims();  // a new opening
        AiVerbPanel first(*s.svc, "main");
        AiVerbPanel second(*s.svc, "main");
        QCOMPARE(first.answerBox()->shownText(), QStringLiteral("one answer"));
        QVERIFY(!second.answerBox()->hasAnswer());
        installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {});
    }

    // MG-5231 FR-016 (fault 4): with no applicable answer waiting, a refused text is shown once and then marked seen.
    void refusedShownOnceThenSeen() {
        QTemporaryDir dir;
        Song s;
        const std::string id = s.svc->info().id.str();
        const std::filesystem::path project = std::filesystem::path(dir.path().toStdWString()) / "projects" / ar::projectKey(id);
        std::filesystem::create_directories(project / "replies");
        std::ofstream(project / "replies" / "api-call-2.txt", std::ios::binary) << "refused words";
        appendLine(project / "calls.jsonl",
                   R"({"schema":"mg.studio_api_call/1","event":"answer","call":2,"id":"api-call-2","state":"refused","stored":true,"sha256":")" +
                       sha256Hex("refused words") + R"(","bytes":13,"at":1})");  // MG-5284 V2: the text's real sha256
        auto p = provider("CHART v1");
        installApiVerbTransport([] { return true; }, [p, folder = dir.path()] { return route(p, folder); }, [] {});
        releaseKeptAnswerClaims();
        AiVerbPanel panel(*s.svc, "main");
        QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("refused words"));
        QVERIFY2(panel.statusText().contains(QStringLiteral("It is shown once; you can show or copy it now.")), qPrintable(panel.statusText()));
        QVERIFY(std::filesystem::exists(project / "replies" / "api-call-2.used.txt"));  // seen: it doesn't come back
        QVERIFY(ar::unusedAnswers(std::filesystem::path(dir.path().toStdWString()), id).empty());
        QCOMPARE(p->calls(), 0);
        installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {});
    }

    // MG-5231 FR-014 (fault 1): songs without a workspace share the key "studio-song"; an answer stored under it is never put into
    // another song. The opening names the folder only.
    void sharedKeyNotBroughtBack() {
        QTemporaryDir d;
        const QString apiFolder = d.filePath("claude-api");
        const std::filesystem::path replies = std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey("studio-song") / "replies";
        std::filesystem::create_directories(replies);
        std::ofstream(replies / "api-call-1.txt", std::ios::binary) << "answer of song A";
        auto p = provider("CHART v1");
        installApiVerbTransport([] { return true; }, [p, apiFolder] { return route(p, apiFolder); }, [] {});
        const QString file = d.filePath("song-b.mgproj");
        Composition c;
        c.title = "Song B";
        QVERIFY(saveProject(file.toStdString(), c).ok());
        {
            MainWindow w(windowOptions(d));
            QVERIFY(w.openProject(file).ok());
            QVERIFY(w.unusedApiAnswers().empty());
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("They aren't shown, because those songs share one record.")), qPrintable(status));
            QVERIFY2(status.contains(QDir::toNativeSeparators(QString::fromStdWString(replies.wstring()))), qPrintable(status));
            for (AiVerbPanel* panel : w.findChildren<AiVerbPanel*>()) QVERIFY(!panel->answerBox()->hasAnswer());
            w.close();
        }
        ApiRouteVerbTransport t(route(p, apiFolder), [](const ar::Preview&, const QString&) { return true; });
        QVERIFY(t.keptAnswers("studio-song").empty());
        QCOMPARE(p->calls(), 0);
        installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {});
    }

    // MG-5231 US3, FR-009, FR-013: Delete in the answer area removes the answer's file, also once it is marked used; deleting the
    // song's AI exchanges removes all its answers (used and unused) and nothing else; the record of the call stays.
    void deleteRemovesAnswerFiles() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        panel.answerBox()->setQuestionRunner([](const QString&) { return true; });
        QVERIFY(ask(panel, provider(fixture("replies/create_valid.txt")), dir.path()));
        panel.answerBox()->markSeen();  // marked used (as after Keep); the box still shows it
        const QString used = panel.answerBox()->routeFile();
        QVERIFY2(used.endsWith(QStringLiteral(".used.txt")) && QFile::exists(used), qPrintable(used));
        auto* del = panel.answerBox()->findChild<QPushButton*>(QStringLiteral("aiVerbReplyDelete"));
        QVERIFY(del);
        del->click();
        QVERIFY(!QFile::exists(used));
        QVERIFY(textInFiles(dir.path(), "api-call-1"));  // the record of the call stays
        // the records deletion of the window: used and unused answers of this song go, other files stay
        QTemporaryDir d;
        const std::string id = "song-with-answers";
        const std::filesystem::path replies = verbApiFolder(d.filePath("settings.ini")) / "projects" /
                                              ar::projectKey(id) / "replies";
        std::filesystem::create_directories(replies);
        for (const char* name : {"api-call-1.used.txt", "api-call-2.txt", "notes.txt"}) std::ofstream(replies / name, std::ios::binary) << name;
        {
            MainWindow w(windowOptions(d));
            w.songAiExchangesDeleted(id);
            w.close();
        }
        QVERIFY(!std::filesystem::exists(replies / "api-call-1.used.txt") && !std::filesystem::exists(replies / "api-call-2.txt"));
        QVERIFY(std::filesystem::exists(replies / "notes.txt"));
    }

    // MG-5231 FR-005 (second look): a `replies` that can't be made: the panel says why, and nothing is sent.
    void refusalSentenceShown() {
        QTemporaryDir dir;
        Song s;
        const std::filesystem::path project = std::filesystem::path(dir.path().toStdWString()) / "projects" / ar::projectKey(s.svc->info().id.str());
        std::filesystem::create_directories(project);
        std::ofstream(project / "replies", std::ios::binary) << "a file in the folder's place";
        AiVerbPanel panel(*s.svc, "main");
        auto p = provider(fixture("replies/create_valid.txt"));
        QVERIFY(ask(panel, p, dir.path()));
        QCOMPARE(p->calls(), 0);
        QVERIFY2(panel.statusText().contains(QStringLiteral("can't be made or written, so an answer couldn't be kept; nothing was sent")),
                 qPrintable(panel.statusText()));
    }

    // MG-5231 FR-016 (second look c): an answer without an answer line can't be told: shown with that said, nothing marked.
    void cantTellNotMarked() {
        QTemporaryDir dir;
        Song s;
        const std::string id = s.svc->info().id.str();
        const std::filesystem::path replies = std::filesystem::path(dir.path().toStdWString()) / "projects" / ar::projectKey(id) / "replies";
        std::filesystem::create_directories(replies);
        std::ofstream(replies / "api-call-7.txt", std::ios::binary) << "maybe whole";
        auto p = provider("CHART v1");
        installApiVerbTransport([] { return true; }, [p, folder = dir.path()] { return route(p, folder); }, [] {});
        releaseKeptAnswerClaims();
        AiVerbPanel panel(*s.svc, "main");
        QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("maybe whole"));
        QVERIFY2(panel.statusText().contains(QStringLiteral("whether it came whole can't be told")) &&
                     panel.statusText().contains(QStringLiteral("You can show or copy it.")), qPrintable(panel.statusText()));
        QVERIFY(std::filesystem::exists(replies / "api-call-7.txt") && !std::filesystem::exists(replies / "api-call-7.used.txt"));
        QCOMPARE(p->calls(), 0);
        installApiVerbTransport([] { return false; }, []() -> std::shared_ptr<ar::ApiVerbRoute> { return nullptr; }, [] {});
    }

    // MG-5231 FR-017 (second look d): two windows on one song; the other window used the stored answer first. Apply says so
    // and the song doesn't change.
    void usedInAnotherWindow() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        QVERIFY(ask(panel, provider(fixture("replies/create_valid.txt")), dir.path()));
        const QString file = panel.answerBox()->routeFile();
        QVERIFY2(file.endsWith(QStringLiteral("replies/api-call-1.txt")), qPrintable(file));
        QVERIFY(QFile::rename(file, file.left(file.size() - 4) + QStringLiteral(".used.txt")));  // the other window's mark
        const std::string before = s.svc->snapshot("main").value().token.str();
        QVERIFY(!panel.applyResult());
        QVERIFY2(panel.statusText().contains(QStringLiteral("This answer was used already in another studio window. Nothing was changed.")),
                 qPrintable(panel.statusText()));
        QCOMPARE(s.svc->snapshot("main").value().token.str(), before);
    }

    // MG-5231 FR-005: the write fails after the answer came: it stays in the window, and closing asks.
    void notWritableStaysInWindow() {
        QTemporaryDir dir;
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        int asked = 0;
        panel.answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        auto r = route(paid(answered(fixture("replies/create_unreadable.txt"))), dir.path());
        r->failNextAnswerWriteForTest();  // the disk fills after the answer came
        panel.setTransport(std::make_shared<ApiRouteVerbTransport>(r, [](const ar::Preview&, const QString&) { return true; }));
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 10000));
        QVERIFY(panel.answerBox()->routeFile().isEmpty());
        QCOMPARE(panel.answerBox()->whereText(), QString("This answer couldn't be saved and is only in this window. If the program stops or the power fails, it is lost. Save it as a file to keep it."));
        QVERIFY(!panel.mayLoseReply());  // closing asks (Go back chosen)
        QCOMPARE(asked, 1);
    }

    // MG-5231 US2 scenario 2: two answers wait. The status line says how many and where, after MG-4716's words; it says that the newest
    // is shown only when a panel shows it. A panel that is built later shows the newest too.
    void twoAnswersCounted() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace"), apiFolder = d.filePath("claude-api");
        const std::string id = newSong(d, song);
        QVERIFY(!id.empty());
        const QString folder = QDir::toNativeSeparators(QFileInfo(asQt(storedAnswer(apiFolder, id, 2, "whole", "older answer"))).path());
        const QString newest = asQt(storedAnswer(apiFolder, id, 3, "whole", "newest answer"));
        appendLine(std::filesystem::path(apiFolder.toStdWString()) / "projects" / ar::projectKey(id) / "calls.jsonl",
                   R"({"schema":"mg.studio_api_call/1","event":"open","call":50,"id":"api-call-50","model":"claude-test-model","key_label":"studio","project":"x","worst_micros":7,"at":1})");
        const auto before = filesUnder(apiFolder);
        const QString count = QStringLiteral("2 earlier answers from the Claude API weren't used");
        for (const bool panelThere : {false, true}) {
            MainWindow w(windowOptions(d));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Song")).ok());
            QCOMPARE(w.unusedApiAnswers().size(), std::size_t(2));
            const QString atOpening = w.statusBar()->currentMessage();
            QVERIFY2(atOpening.indexOf(QStringLiteral("1 Claude API request(s) with no known outcome")) >= 0 &&
                         atOpening.indexOf(count) > atOpening.indexOf(QStringLiteral("no known outcome")), qPrintable(atOpening));
            QVERIFY2(atOpening.contains(folder) && !atOpening.contains(QStringLiteral("is shown")), qPrintable(atOpening));
            std::optional<Connected> studio;
            if (!panelThere) studio.emplace(apiFolder);  // the panel is built after the opening
            AiVerbPanel panel(*w.document()->workspaceService(), "main", &w);
            if (panelThere) {  // the panel is there when the opening looks for one
                QVERIFY(!panel.answerBox()->hasAnswer());
                w.statusBar()->clearMessage();
                w.offerUnusedApiAnswers(id);
                const QString said = w.statusBar()->currentMessage();
                // MG-5284: the best one is shown, and other songs' answers may lie in other folders (words-5284.md, for the owner's yes)
                QVERIFY2(said.contains(count) && said.contains(QStringLiteral("One is shown. The first is in ")) && said.contains(folder), qPrintable(said));
            }
            QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("newest answer"));
            QCOMPARE(panel.answerBox()->routeFile(), newest);
            if (studio) QCOMPARE(studio->p->calls(), 0);
            QVERIFY(w.close());  // its file holds it: nothing is asked
        }
        QVERIFY(filesUnder(apiFolder) == before);
    }

    // MG-5231 US2 scenario 5: a song that is opened read-only brings its answer back too, a refused one as well, and renames nothing.
    void readOnlyBringsBack() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace"), apiFolder = d.filePath("claude-api");
        const std::string id = newSong(d, song);
        QVERIFY(!id.empty());
        const auto whole = storedAnswer(apiFolder, id, 2, "whole", "whole answer");
        const QString refused = asQt(storedAnswer(apiFolder, id, 3, "refused", "refused words"));
        MainWindow writer(windowOptions(d));
        QVERIFY(writer.openSongWorkspace(song, QStringLiteral("Song")).ok());
        MainWindow ro(windowOptions(d));
        QVERIFY(ro.openSongWorkspace(song, QStringLiteral("Song")).ok());
        QVERIFY(ro.document()->workspaceReadOnly());
        QCOMPARE(ro.unusedApiAnswers().size(), std::size_t(2));
        const Connected studio(apiFolder);
        auto before = filesUnder(apiFolder);
        {
            AiVerbPanel panel(*ro.document()->workspaceService(), "main", &ro);
            QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("whole answer"));
            QCOMPARE(panel.answerBox()->routeFile(), asQt(whole));
        }
        QVERIFY(filesUnder(apiFolder) == before);
        QVERIFY(std::filesystem::remove(whole));  // now only the refused one waits
        before = filesUnder(apiFolder);
        ro.offerUnusedApiAnswers(id);
        {
            AiVerbPanel panel(*ro.document()->workspaceService(), "main", &ro);
            QCOMPARE(panel.answerBox()->shownText(), QStringLiteral("refused words"));
            QCOMPARE(panel.answerBox()->routeFile(), refused);  // not marked: this window writes nothing
        }
        QVERIFY(filesUnder(apiFolder) == before);
        QCOMPARE(studio.p->calls(), 0);
        ro.close();
        writer.close();
    }

    // MG-5231 US3 scenario 3, SC-005: no portable archive holds an answer, not while it waits and not once it is applied (then the
    // song holds the chart that it brought, and nothing else of it), and no file of the song's folder does.
    void archiveHoldsNoAnswer() {
        QTemporaryDir d;
        const QByteArray marker = "MARKER OF AN ANSWER 5231";
        std::string reply = fixture("replies/create_valid.txt");
        const std::size_t at = reply.find("BEGIN CHART");
        QVERIFY(at != std::string::npos);
        reply.insert(at, marker.toStdString() + "\n");
        const std::string refused = "no chart here. " + marker.toStdString();
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(d.filePath("song")).ok());
        const QString apiFolder = d.filePath("claude-api");
        const auto holdsNone = [&](const QString& archive) -> QString {
            if (const auto made = doc.exportArchive(archive); !made.ok()) return QString::fromStdString(made.error().message);
            const auto entries = ws::readContainerDirectory(archive.toStdString());
            if (!entries.ok() || entries.value().empty()) return QStringLiteral("the archive can't be read");
            for (const auto& e : entries.value()) {
                const auto bytes = ws::readContainerEntry(archive.toStdString(), e, std::size_t{256} << 20);
                if (!bytes.ok()) return QStringLiteral("can't be read: ") + QString::fromStdString(e.name);
                if (e.name.find("replies") != std::string::npos || e.name.find("api-call") != std::string::npos ||
                    bytes.value().find(marker.toStdString()) != std::string::npos)
                    return QStringLiteral("holds an answer: ") + QString::fromStdString(e.name);
            }
            return {};
        };
        {
            AiVerbPanel panel(*doc.workspaceService(), "main");
            QVERIFY(ask(panel, paid(answered(refused)), apiFolder));
            QVERIFY(QFile::exists(panel.answerBox()->routeFile()));
            QVERIFY(ask(panel, paid(answered(reply)), apiFolder));
            QVERIFY(QFile::exists(panel.answerBox()->routeFile()));
            QCOMPARE(filesWith(d.path(), marker).size(), 2);  // each in its own file of the program's folder
            QCOMPARE(filesWith(apiFolder, marker).size(), 2);
            QCOMPARE(holdsNone(d.filePath("waiting.mgarchive")), QString());
            QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
            QCOMPARE(holdsNone(d.filePath("applied.mgarchive")), QString());
        }
        QVERIFY(doc.shutdown().ok());
        QCOMPARE(filesWith(d.filePath("song"), marker), QStringList());
    }

    // MG-5231 US3, edge case: a stored answer that can't be read at the opening is not shown; the status line names its file and why,
    // and the file stays as it is.
    void unreadableAnswerNamed() {
        QTemporaryDir d;
        const QString song = d.filePath("song.mgworkspace"), apiFolder = d.filePath("claude-api");
        const std::string id = newSong(d, song);
        QVERIFY(!id.empty());
        const auto file = storedAnswer(apiFolder, id, 2, "whole", "nobody reads this");
#ifdef _WIN32
        std::FILE* held = _wfsopen(file.c_str(), L"rb", _SH_DENYRW);  // another program holds it
        QVERIFY(held);
#else
        std::filesystem::permissions(file, std::filesystem::perms::none);
        if (std::ifstream(file).good()) QSKIP("this user reads every file");
#endif
        {
            MainWindow w(windowOptions(d));
            QVERIFY(w.openSongWorkspace(song, QStringLiteral("Song")).ok());
            const QString status = w.statusBar()->currentMessage();
            QVERIFY2(status.contains(QStringLiteral("An answer of an earlier Claude API request can't be read (%1: it can't be opened). Nothing was sent.")
                                         .arg(QDir::toNativeSeparators(asQt(file)))), qPrintable(status));
            const Connected studio(apiFolder);
            AiVerbPanel panel(*w.document()->workspaceService(), "main", &w);
            QVERIFY(!panel.answerBox()->hasAnswer());
            QCOMPARE(studio.p->calls(), 0);
            w.close();
        }
#ifdef _WIN32
        std::fclose(held);
#else
        std::filesystem::permissions(file, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write);
#endif
        QCOMPARE(filesWith(apiFolder, "nobody reads this"), QStringList{asQt(file)});
    }

    // MG-5231 (analyze A5): the window New song with AI stores its answers too, though its song has no folder yet: the answer area
    // names the file, and closing the window asks nothing.
    void newSongWindowStores() {
        QTemporaryDir d;
        const QString apiFolder = d.filePath("claude-api");
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        int asked = 0;
        win.panel()->answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        win.show();
        const std::string reply = fixture("replies/create_unreadable.txt");
        QVERIFY(ask(*win.panel(), paid(answered(reply)), apiFolder));
        const QString file = win.panel()->answerBox()->routeFile();
        QVERIFY2(file.endsWith(QStringLiteral("replies/api-call-1.txt")), qPrintable(file));
        QFile f(file);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll().toStdString(), reply);
        f.close();
        QVERIFY2(win.panel()->answerBox()->whereText().contains(QDir::toNativeSeparators(file)), qPrintable(win.panel()->answerBox()->whereText()));
        win.reject();
        QVERIFY(!win.isVisible());
        QCOMPARE(asked, 0);
        QVERIFY(QFile::exists(file));
        w.close();
    }

    // MG-5231 US1 scenario 2: a paid answer that wasn't used is in its file, so the next send and closing the studio ask nothing.
    void storedClosesWithoutQuestion() {
        QTemporaryDir d;
        Song s;
        MainWindow w(windowOptions(d));
        QVERIFY(w.document()->attachWorkspace(d.filePath("song"), QStringLiteral("Song")).ok());  // ruling 369: a paid request needs a song with a folder
        w.show();
        AiVerbPanel panel(*s.svc, "main", &w);
        int asked = 0;
        panel.answerBox()->setDropRunner([&] { ++asked; return AiAnswerBox::Choice::GoBack; });
        const std::string reply = fixture("replies/create_unreadable.txt");
        auto one = paid(answered(reply)), two = paid(answered(reply));
        QVERIFY(ask(panel, one, d.filePath("claude-api")));
        const QString first = panel.answerBox()->routeFile();
        QVERIFY(panel.answerBox()->unused() && QFile::exists(first));
        QVERIFY(ask(panel, two, d.filePath("claude-api")));  // the next send
        QCOMPARE(one->calls() + two->calls(), 2);
        QVERIFY(QFile::exists(first) && panel.answerBox()->routeFile() != first && QFile::exists(panel.answerBox()->routeFile()));
        QVERIFY(w.close());
        QCOMPARE(asked, 0);
    }

    // MG-5231: two songs in one studio window. The window New song with AI holds its own song while another song is opened: neither
    // panel gets or shows an answer of the other song. A second stored song can't be opened in the window of the first at all.
    void secondSongInTheSameWindow() {
        QTemporaryDir d;
        const QString apiFolder = d.filePath("claude-api"), song = d.filePath("b.mgworkspace"), other = d.filePath("c.mgworkspace");
        const std::string id = newSong(d, song), otherId = newSong(d, other);
        QVERIFY(!id.empty() && !otherId.empty() && id != otherId);
        const QString answerB = asQt(storedAnswer(apiFolder, id, 2, "whole", "answer of song B"));
        const auto answerC = storedAnswer(apiFolder, otherId, 3, "whole", "answer of song C");
        MainWindow w(windowOptions(d));
        AiNewSongWindow first(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        AiAnswerBox* box = first.panel()->answerBox();
        QVERIFY(w.openSongWorkspace(song, QStringLiteral("B")).ok());
        QVERIFY2(!box->hasAnswer(), qPrintable(box->shownText()));  // the first song's panel doesn't get the second song's answer
        const Connected studio(apiFolder);
        auto& svc = *w.document()->workspaceService();
        AiVerbPanel second(svc, "main", &w);  // and song B's own panel does
        QCOMPARE(second.answerBox()->shownText(), QStringLiteral("answer of song B"));
        // The other way round: the first song's answer waits, and no panel of song B shows it.
        QVERIFY(ask(*first.panel(), paid(answered(fixture("replies/create_unreadable.txt"))), apiFolder));
        const QString own = box->routeFile();
        QVERIFY(QFile::exists(own) && own != answerB);
        w.offerUnusedApiAnswers(id);
        AiVerbPanel third(svc, "main", &w);  // MG-5284 FR-010: song B's answer is held by `second`, also against a panel made later
        QVERIFY2(!third.answerBox()->hasAnswer() && third.answerBox()->routeFile().isEmpty(), qPrintable(third.answerBox()->routeFile()));
        QCOMPARE(second.answerBox()->routeFile(), answerB);
        QCOMPARE(box->routeFile(), own);
        // Another stored song: refused, and its answer stays where it is.
        const Status refused = w.openSongWorkspace(other, QStringLiteral("C"));
        QVERIFY(!refused.ok());
        QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("doc.ws.attached"));
        QCOMPARE(second.answerBox()->shownText(), QStringLiteral("answer of song B"));
        QCOMPARE(box->routeFile(), own);
        QVERIFY(std::filesystem::exists(answerC));
        QCOMPARE(studio.p->calls(), 0);
        QVERIFY(w.close());
    }

    // Ruling 450 (reader 1): a paid request of the new-song window (the song only in memory) is marked "no stored song". When
    // the studio is killed during it, the song is gone, yet every later opening of any song lists the request with its tag,
    // a New Song opening too (T032), until it is settled; nothing is sent again and nothing is written at any opening.
    void noStoredSongCallShownAtEveryOpening() {
        QTemporaryDir d;
        std::vector<std::pair<QString, QString>> shown;
        setOpenCallsNoticeSink([&](const QString& t, const QString& b) { shown.emplace_back(t, b); });
        struct Unset {
            ~Unset() { setOpenCallsNoticeSink({}); }
        } unset;
        const QString apiFolder = d.filePath("claude-api");
        const QString tag = QStringLiteral(", for a new song that wasn't stored");
        // The new-song window's panel marks its send (answered here: its record is closed, so it is never listed).
        {
            MainWindow w(windowOptions(d));
            AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; });
            auto p1 = provider(fixture("replies/create_valid.txt"));
            QVERIFY(ask(*win.panel(), p1, apiFolder));
            QCOMPARE(p1->calls(), 1);
            QVERIFY(textInFiles(apiFolder, "\"no_stored_song\":true"));
            win.close();
            w.close();
        }
        QCOMPARE(int(shown.size()), 0);
        // The crash: a send of a song with no stored folder, killed while the request is on its way.
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        child.start(QStringLiteral(MG_CORE_TESTS_EXE),
                    {QStringLiteral("api_verb_route_check"), QStringLiteral("hold_open_no_stored_song"), apiFolder, QStringLiteral("new-song-in-memory-1")});
        QVERIFY(child.waitForStarted(30000));
        QByteArray said;
        QVERIFY(QTest::qWaitFor([&] { said += child.readAll(); return said.contains("holding"); }, 60000));
        child.kill();
        QVERIFY(child.waitForFinished(30000));
        auto p = provider("CHART v1");  // the restarted studio's scripted route: never called at any opening
        installApiVerbTransport([] { return true; }, [p, apiFolder] { return route(p, apiFolder); }, [] {});
        const auto before = filesUnder(apiFolder);
        const auto asking = [&d] {
            MainWindow::Options o = windowOptions(d);
            o.workspaceRecoveryPrompt = true;
            return o;
        };
        const auto answerRecovery = [](MainWindow& w) {
            w.document()->setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
        };
        // Another song, opened twice: listed at every opening, as a request with no known outcome.
        QVERIFY(mgtest::newSongFolder(d.filePath("other.mgworkspace"), QStringLiteral("Other")));
        for (int i : {1, 2}) {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.openSongWorkspace(d.filePath("other.mgworkspace"), QStringLiteral("Other")).ok());
            QCOMPARE(int(shown.size()), i);
            QCOMPARE(w.openApiCallCount(), std::size_t(1));
            QVERIFY2(shown.back().second.contains(QStringLiteral(" - claude-test-model (key studio), reserved ")) && shown.back().second.contains(tag),
                     qPrintable(shown.back().second));
            w.close();
        }
        // T032: New Song (a workspace attached outside openSongWorkspace) lists it too.
        {
            MainWindow w(asking());
            answerRecovery(w);
            QVERIFY(w.document()->attachWorkspace(d.filePath("new.mgworkspace"), QStringLiteral("New")).ok());
            QCOMPARE(int(shown.size()), 3);
            QVERIFY2(shown.back().second.contains(tag), qPrintable(shown.back().second));
            QCOMPARE(w.openApiCallCount(), std::size_t(1));
            w.close();
        }
        // T075 (judge 6f): a window that asks no questions, started with a song folder (as --workspace): the count is still in
        // the status line after the shell restores its page.
        {
            MainWindow::Options o = windowOptions(d);
            o.shell = QStringLiteral("studio2");  // the shell whose restored page writes its text in the status line
            o.workspaceDir = d.filePath("fresh.mgworkspace");
            MainWindow w(o);
            const QString line = w.statusBar()->currentMessage();
            QVERIFY2(line.contains(QStringLiteral("1 Claude API request(s) with no known outcome")), qPrintable(line));
            QCOMPARE(int(shown.size()), 3);  // no box in that window
            w.close();
        }
        QCOMPARE(p->calls(), 0);
        QVERIFY(filesUnder(apiFolder) == before);
        clearVerbRoute("api");
        qInfo("ruling 450: the new-song window's killed request shown at %d openings, provider calls after the restart 0", int(shown.size()));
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
