// MG-4103: a tools-off composer run stores each answer's proposals before the next request is sent. The person's way in
// the studio (offscreen, never shown): the composer session on a song workspace started from the plan text with the AI
// on and tools off, a scripted MOCK provider (isMock true; nothing is sent over any network).
//   keptAsTheyArrive  US1: at the third request the song folder already holds a candidate for every proposal answered so
//                     far; after the run they are listed once each and reused, not stored twice
//   reopenAfterCrash  US2: the session is torn down while the third request is in flight; reopening lists the stored
//                     proposals as approvable, names the interrupted run and sends nothing
//   storingFails      US3: the song folder refuses a write after an answer; the run stops there and sends nothing more
#include "mg_test_main.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/project_lock.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Keeps each answer\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";

// MOCK: answers every request with a role answer. With blockAt, that send (1-based) waits until release and then
// fails as an overloaded provider (failAtBlock), reports it cancelled before the request (cancelAtBlock: nothing was
// sent), or returns the answer.
enum class AtBlock { Answer, Fail, Cancel };
class Scripted final : public ai::ModelProvider {
public:
    explicit Scripted(int blockAt = 0, AtBlock atBlock = AtBlock::Answer) : blockAt_(blockAt), atBlock_(atBlock) {}
    std::string name() const override { return "scripted-keeps-each-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        const int n = ++sent;
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        if (n == blockAt_) {
            blocked = true;
            while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            if (atBlock_ == AtBlock::Cancel) {
                --sent;  // refused before the request: not a send
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
                return r;
            }
            if (atBlock_ == AtBlock::Fail) {
                r.ok = false;
                r.failure = ai::makeFailure(ai::FailureKind::Overloaded, "mock.overloaded", "the scripted provider is overloaded", 529);
                return r;
            }
        }
        r.ok = true;
        r.text = R"({"commentary":"Scripted answer."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::atomic<int> sent{0};
    std::atomic<bool> blocked{false}, release{false};

private:
    int blockAt_;
    AtBlock atBlock_;
};

ComposerSessionService::StartParams toolsOff() {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 16;
    return p;
}

std::optional<ws::SessionRecord> record(StudioDocument& doc) {
    const auto text = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    if (!text) return std::nullopt;
    auto r = ws::parseSessionRecord(text->toStdString());
    if (!r.ok()) return std::nullopt;
    return r.value();
}

// Proposal id -> stored candidate revision, for the proposals of the record that have one.
std::map<std::string, std::string> stored(const ws::SessionRecord& r) {
    std::map<std::string, std::string> out;
    for (const auto& p : r.proposals)
        if (p.candidateRevision) out[p.id] = p.candidateRevision->str();
    return out;
}

// Draft branches holding composer session candidates (named "session/<id>-<sequence>").
int sessionBranches(ws::WorkspaceService& svc) {
    auto bs = svc.branches();
    if (!bs.ok()) return -1;
    int n = 0;
    for (const auto& b : bs.value()) n += b.name.rfind("session/", 0) == 0 ? 1 : 0;
    return n;
}

void waitIdle(ComposerSessionService& svc) {
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
    QCoreApplication::processEvents();
}
}  // namespace

class TestMg4103ComposerKeepsEach : public QObject {
    Q_OBJECT
private slots:
    void keptAsTheyArrive();
    void reopenAfterCrash();
    void storingFails();
};

void TestMg4103ComposerKeepsEach::keptAsTheyArrive() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    auto model = std::make_shared<Scripted>(3, AtBlock::Fail);
    const QString songBefore = doc.revisionToken();
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    // The third request is in flight: what the first two answers proposed is already in the song folder.
    const auto during = record(doc);
    QVERIFY2(during.has_value(), "no session record was written during the run");
    QCOMPARE(QString::fromStdString(during->status), QStringLiteral("running"));
    const auto early = stored(*during);
    qInfo("mg4103 ac01: %zu proposal(s) stored at the third request; status: %s", early.size(), qPrintable(svc.statusText()));
    QVERIFY2(!early.empty(), "the first answers' proposals were not stored before the third request");
    QCOMPARE(sessionBranches(*doc.workspaceService()), static_cast<int>(early.size()));
    model->release = true;
    waitIdle(svc);

    // After the run: each stored proposal is listed once and keeps the candidate stored during the run.
    const auto after = record(doc);
    QVERIFY(after.has_value());
    const auto all = stored(*after);
    for (const auto& [id, rev] : early) {
        QVERIFY2(all.count(id), id.c_str());
        QCOMPARE(QString::fromStdString(all.at(id)), QString::fromStdString(rev));  // reused, not stored again
    }
    int listed = 0, approvable = 0;
    for (const auto& r : svc.proposalRows()) {
        listed += early.count(r.id.toStdString()) ? 1 : 0;
        approvable += r.approvable ? 1 : 0;
    }
    QCOMPARE(listed, static_cast<int>(early.size()));
    QVERIFY(approvable >= 1);
    int candidates = 0;
    for (const auto& p : after->proposals) candidates += p.candidateRevision ? 1 : 0;
    QCOMPARE(sessionBranches(*doc.workspaceService()), candidates);  // one candidate per proposal, none twice
    QVERIFY(model->sent.load() >= 3);
    QCOMPARE(doc.revisionToken(), songBefore);  // nothing is applied to the song without the person's approval
    bool failureNamed = false;  // the run's record names the third request's failure
    for (const auto& e : svc.coordinator()->log().entries()) failureNamed = failureNamed || e.message.find("mock.overloaded") != std::string::npos;
    QVERIFY(failureNamed);
}

void TestMg4103ComposerKeepsEach::reopenAfterCrash() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::map<std::string, std::string> early;
    int sentBefore = 0;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        auto svc = std::make_unique<ComposerSessionService>(&doc);
        auto model = std::make_shared<Scripted>(3, AtBlock::Cancel);
        QVERIFY2(svc->startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc->statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
        const auto during = record(doc);
        QVERIFY(during.has_value());
        early = stored(*during);
        QVERIFY(!early.empty());
        // The studio goes away while the third request is in flight; nothing after this point is saved.
        std::thread releaser([model] {
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            model->release = true;
        });
        svc.reset();
        releaser.join();
        sentBefore = model->sent.load();
    }

    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    std::atomic<int> supplierAsked{0};
    svc2.setProviderSupplier([&]() -> ComposerSessionService::ProviderAccess {
        ++supplierAsked;
        return {};
    });
    QVERIFY(svc2.restoreFromWorkspace());
    QCOMPARE(supplierAsked.load(), 0);  // nothing is prepared or sent on reopen
    QVERIFY2(svc2.statusText().contains(QStringLiteral("interrupted")), qPrintable(svc2.statusText()));
    int approvable = 0;
    for (const auto& r : svc2.proposalRows())
        if (early.count(r.id.toStdString())) {
            QVERIFY2(r.approvable, qPrintable(r.id));
            ++approvable;
        }
    QCOMPARE(approvable, static_cast<int>(early.size()));
    QVERIFY(sentBefore >= 2);
}

void TestMg4103ComposerKeepsEach::storingFails() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    auto model = std::make_shared<Scripted>(2);
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    const auto during = record(doc);
    QVERIFY(during.has_value());
    const std::size_t storedFirst = stored(*during).size();
    QVERIFY(storedFirst >= 1);
    // Another program holds the song file's write lock: the next stored answer is refused (ws.store.busy).
    {
        QSqlDatabase c = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4103_lock"));
        c.setDatabaseName(dir.filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        QVERIFY(c.open());
        QSqlQuery q(c);
        QVERIFY(q.exec(QStringLiteral("BEGIN IMMEDIATE")));
        model->release = true;
        waitIdle(svc);
        (void)q.exec(QStringLiteral("ROLLBACK"));
        q.finish();
        c.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("mg4103_lock"));
    const QString status = svc.statusText();
    qInfo("mg4103 ac03: %d request(s); status: %s", model->sent.load(), qPrintable(status));
    QVERIFY(svc.coordinator());
    QCOMPARE(svc.coordinator()->status(), orch::SessionStatus::Failed);
    QVERIFY2(QString::fromStdString(svc.coordinator()->error()).contains(QStringLiteral("orch.coord.keep")), svc.coordinator()->error().c_str());
    QCOMPARE(model->sent.load(), 2);  // nothing was sent after the answer that could not be stored
    const auto after = record(doc);
    QVERIFY(after.has_value());
    QVERIFY(stored(*after).size() >= storedFirst);  // the first answer's proposals stay stored
}

MG_QTEST_MAIN(test_mg4103_composer_keeps_each, TestMg4103ComposerKeepsEach)
#include "test_mg4103_composer_keeps_each.moc"
