// MG-4103: a tools-off composer run stores each answer's proposals before the next request is sent. The person's way in
// the studio (offscreen, never shown): the composer session on a song workspace started from the plan text with the AI
// on and tools off, a scripted MOCK provider (isMock true; nothing is sent over any network).
//   keptAsTheyArrive  US1: at the third request the song folder already holds a candidate for every proposal answered so
//                     far; after the run they are listed once each and reused, not stored twice
//   reopenAfterCrash  US2: the session is torn down while the third request is in flight; reopening lists the stored
//                     proposals as approvable, names the interrupted run and says nothing was sent again
//   storingFails      US3: the song folder refuses a write after an answer; the run stops there and sends nothing more;
//                     the stored answer stays listed and approvable, also after a later save (reader C 2); the answer
//                     that could not be stored is listed too and stored by the next save (reader K 1)
// Reader C (round2-read-c.md), each failing on 4c0a0b809f:
//   decisionsKeepTheirStatus  a rejected and an approved proposal keep their status in the record (tools off, offline)
//   cancelKeepsStored         Cancel during a run: the stored proposals stay listed, approvable and in the record
//   editDuringRun             the person edits the song while a request is in flight: the answer is stored on the run's
//                             version, and approving it is refused as stale
//   branchChangeStops         the branch changes while a request is in flight: the run stops before the next request,
//                             and the answer in flight is listed (reader K 2)
//   briefPlanOnce             a session from a brief: during its second part the plan is listed once
// The requests whose answers bring proposals on this song are found by a probe run (the stored proposals counted at each
// request; a role may send more than one request), so
// "good, good, failure" really has two answers with proposals before the failing request.
#include "mg_test_main.h"
#include <QSqlDatabase>
#include <QThread>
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
#include "midigenesis/orchestration/candidate_rejection.h"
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
    std::vector<std::string> roles() const {
        std::lock_guard<std::mutex> l(m_);
        return roles_;
    }
    std::string name() const override { return "scripted-keeps-each-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        {
            std::lock_guard<std::mutex> l(m_);
            roles_.push_back(req.role);
        }
        const int n = ++sent;
        if (stepMode) {  // the probe: wait at each request until the window thread has read the record
            atEntry = n;
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
            while (go.load() < n && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        if (n == blockAt_) {
            blocked = true;
            // Bounded: a slot that fails before releasing does not hold the run (and the test binary) for ever.
            const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
            while (!release.load() && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(5));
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
    std::atomic<bool> stepMode{false};
    std::atomic<int> atEntry{0}, go{0};

private:
    int blockAt_;
    AtBlock atBlock_;
    mutable std::mutex m_;
    std::vector<std::string> roles_;
};

// Tools off, every coordinator role that can bring proposals (the default session, the opt-in specialists and the
// generation specialists form, melody and bass, whose answers bring proposals on this song), one
// request each.
ComposerSessionService::StartParams toolsOff() {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = false;
    p.providerCalls = 32;
    p.maxSteps = 32;
    p.roles = orch::defaultSessionRoles();
    for (const char* r : {"harmony_specialist", "percussion_specialist", "counterpoint_specialist", "expression_specialist", "genre_specialist",
                          "form_specialist", "melody_specialist", "bass_specialist"})
        p.roles.emplace_back(r);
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
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QCoreApplication::processEvents();
}

// The 1-based requests whose answers bring proposals on this song (a probe run without failure): a request's answer
// brings proposals when more proposals are stored at the next request (or at the end) than at its own. Empty when the
// probe could not run.
std::vector<int> answersWithProposals() {
    static std::vector<int> cached;
    if (!cached.empty()) return cached;
    QTemporaryDir dir;
    StudioDocument doc;
    if (!dir.isValid() || !doc.attachWorkspace(dir.path()).ok()) return {};
    ComposerSessionService svc(&doc);
    auto model = std::make_shared<Scripted>();
    model->stepMode = true;
    auto storedNow = [&]() -> std::size_t {
        const auto rec = record(doc);
        std::size_t n = 0;
        if (rec)
            for (const auto& p : rec->proposals)
                if (p.candidateRevision) ++n;
        return n;
    };
    // Each request waits until the window thread has counted the stored proposals: the count read at request n holds
    // every answer before it (each answer is stored before the next request is sent).
    std::vector<std::size_t> atRequest;  // [n-1]: stored when request n was about to be sent
    if (!svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model)) return {};
    for (int i = 0; i < 6000 && svc.isRunning(); ++i) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        const int e = model->atEntry.load();
        if (e > model->go.load()) {
            atRequest.push_back(storedNow());
            model->go = e;
        }
        QThread::msleep(2);
    }
    if (atRequest.empty()) return {};
    atRequest.push_back(storedNow());  // after the last answer
    for (std::size_t n = 1; n < atRequest.size(); ++n)
        if (atRequest[n] > atRequest[n - 1]) cached.push_back(static_cast<int>(n));
    const auto roles = model->roles();
    qInfo("mg4103 probe: %zu request(s), answers with proposals at %s", roles.size(),
          [&] { std::string t; for (int k : cached) t += std::to_string(k) + " "; return t; }().c_str());
    return cached;
}

int rowOf(ComposerSessionService& svc, const std::string& id) {
    const auto rows = svc.proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].id.toStdString() == id) return static_cast<int>(i);
    return -1;
}

std::string statusOf(const ws::SessionRecord& r, const std::string& id) {
    for (const auto& p : r.proposals)
        if (p.id == id) return p.status;
    return {};
}
}  // namespace

class TestMg4103ComposerKeepsEach : public QObject {
    Q_OBJECT
private slots:
    void keptAsTheyArrive();
    void reopenAfterCrash();
    void storingFails();
    void decisionsKeepTheirStatus();
    void cancelKeepsStored();
    void editDuringRun();
    void branchChangeStops();
    void briefPlanOnce();
};

void TestMg4103ComposerKeepsEach::keptAsTheyArrive() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    const auto k = answersWithProposals();
    QVERIFY2(k.size() >= 2, "the song brings fewer than two answers with proposals");
    auto model = std::make_shared<Scripted>(k[1] + 1, AtBlock::Fail);  // good, good, failure
    const QString songBefore = doc.revisionToken();
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    // The failing request is in flight: what the two answers before it proposed is already in the song folder.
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
    QVERIFY(model->sent.load() >= k[1] + 1);
    // FR-003: the session's record of requests counts every request the provider received, the failed one included.
    QVERIFY(svc.coordinator());
    QCOMPARE(svc.coordinator()->usage().providerCalls, model->sent.load());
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
        const auto k = answersWithProposals();
        QVERIFY(k.size() >= 2);
        auto model = std::make_shared<Scripted>(k[1] + 1, AtBlock::Cancel);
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
    QVERIFY2(svc2.statusText().contains(QStringLiteral("opening it sent nothing.")), qPrintable(svc2.statusText()));  // FR-005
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
    const auto k = answersWithProposals();
    QVERIFY(k.size() >= 2);
    auto model = std::make_shared<Scripted>(k[0] + 1);  // after the first answer with proposals
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    const auto during = record(doc);
    QVERIFY(during.has_value());
    const auto first = stored(*during);
    const std::size_t storedFirst = first.size();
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
    QCOMPARE(model->sent.load(), k[1]);  // nothing was sent after the answer that could not be stored
    // Reader C 2: the first answer's proposals stay listed and approvable on screen, and in the record after a later save
    // (the lock is released now, so this save is written).
    for (const auto& [id, rev] : first) {
        const int row = rowOf(svc, id);
        QVERIFY2(row >= 0, id.c_str());
        QVERIFY2(svc.proposalRows()[static_cast<std::size_t>(row)].approvable, id.c_str());
    }
    // Reader K 1: the second answer, the one that could not be stored, is not lost: it is listed for approval too, the
    // status says it is not saved yet, and the next save (the lock is released now) stores it with a candidate.
    std::vector<std::string> second;
    for (const auto& row : svc.proposalRows())
        if (row.approvable && !first.count(row.id.toStdString())) second.push_back(row.id.toStdString());
    QVERIFY2(!second.empty(), qPrintable(status));
    QVERIFY2(status.contains(QStringLiteral("not saved yet")), qPrintable(status));
    QVERIFY(svc.persist().ok());
    const auto after = record(doc);
    QVERIFY(after.has_value());
    for (const auto& [id, rev] : first) QCOMPARE(QString::fromStdString(stored(*after)[id]), QString::fromStdString(rev));
    for (const auto& id : second) QVERIFY2(stored(*after).count(id) == 1, id.c_str());
    qInfo("mg4103 ac03: the answer that could not be stored: %zu proposal(s) listed, stored by the next save", second.size());
}

// Reader C 1: after the person rejects one proposal and approves another, the record says so (no "withdrawn").
void TestMg4103ComposerKeepsEach::decisionsKeepTheirStatus() {
    for (bool provider : {true, false}) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        ComposerSessionService svc(&doc);
        auto params = toolsOff();
        params.useProvider = provider;  // false: an offline run (no model)
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), params, provider ? std::make_shared<Scripted>() : nullptr),
                 qPrintable(svc.statusText()));
        waitIdle(svc);
        std::vector<std::string> open;
        for (const auto& r : svc.proposalRows())
            if (r.approvable) open.push_back(r.id.toStdString());
        QVERIFY2(open.size() >= 2, provider ? "tools off" : "offline");
        QVERIFY(svc.rejectRow(rowOf(svc, open[0])));
        QVERIFY2(svc.approveRow(rowOf(svc, open[1])), qPrintable(svc.statusText()));
        QVERIFY(svc.persist().ok());
        const auto rec = record(doc);
        QVERIFY(rec.has_value());
        QCOMPARE(QString::fromStdString(statusOf(*rec, open[0])), QStringLiteral("rejected"));
        QCOMPARE(QString::fromStdString(statusOf(*rec, open[1])), QStringLiteral("applied"));
    }
}

// Reader C 2: Cancel while a request is in flight; the proposals stored before stay listed, approvable and recorded,
// and one of them can be approved.
void TestMg4103ComposerKeepsEach::cancelKeepsStored() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    const auto k = answersWithProposals();
    QVERIFY(k.size() >= 2);
    auto model = std::make_shared<Scripted>(k[1] + 1);
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    const auto during = record(doc);
    QVERIFY(during.has_value());
    const auto early = stored(*during);
    QVERIFY(!early.empty());
    svc.cancel();
    model->release = true;
    waitIdle(svc);
    QCOMPARE(model->sent.load(), k[1] + 1);  // nothing after the cancelled request
    for (const auto& [id, rev] : early) {
        const int row = rowOf(svc, id);
        QVERIFY2(row >= 0, id.c_str());
        QVERIFY2(svc.proposalRows()[static_cast<std::size_t>(row)].approvable, id.c_str());
    }
    QVERIFY(svc.persist().ok());
    const auto after = record(doc);
    QVERIFY(after.has_value());
    for (const auto& [id, rev] : early) QCOMPARE(QString::fromStdString(stored(*after)[id]), QString::fromStdString(rev));
    const QString before = doc.revisionToken();
    const std::string pick = early.begin()->first;
    // MG-2900: a change stored during the run and rejected afterwards is known to Candidate decisions, with its own record.
    QVERIFY(early.size() >= 2);
    const auto& [refusedId, refusedVersion] = *early.rbegin();
    QVERIFY2(svc.rejectRow(rowOf(svc, refusedId)), qPrintable(svc.statusText()));
    const auto known = orch::candidateDisposition(*doc.workspaceService(), ws::RevisionId::parse(refusedVersion).value());
    QVERIFY(known.ok() && known->rejected && known->history.size() == 1 && !known->history[0].event.isNull());
    QVERIFY2(svc.approveRow(rowOf(svc, pick)), qPrintable(svc.statusText()));
    QVERIFY(doc.revisionToken() != before);
    const auto decided = record(doc);
    QVERIFY(decided.has_value());
    QCOMPARE(QString::fromStdString(statusOf(*decided, pick)), QStringLiteral("applied"));
}

// Reader C 3: the person edits the song while the first answer with proposals is on its way: the answer is stored on the
// version the run was made from; approving it is refused as stale (the song moved on).
void TestMg4103ComposerKeepsEach::editDuringRun() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    const auto k = answersWithProposals();
    QVERIFY(k.size() >= 2);
    auto model = std::make_shared<Scripted>(k[0]);
    const auto roles = [&] { return model->roles(); };
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    const std::string role = roles().back();  // the role whose answer is in flight
    const QString runBase = doc.revisionToken();
    QString why;
    QVERIFY2(doc.apply(QStringLiteral("the person's edit"), [](Composition& c) {
        c.metadata["mg4103.edit"] = "during the run";
        return okStatus();
    }, &why), qPrintable(why));
    QVERIFY(doc.flushAutosave(&why));
    QVERIFY(doc.revisionToken() != runBase);
    const auto asked = roles().size();
    model->release = true;
    waitIdle(svc);
    // MG-4749: the answer was stored when it came, so the edit does not end the run: the other roles are asked too.
    QVERIFY2(svc.coordinator()->status() == orch::SessionStatus::Completed, qPrintable(svc.statusText()));
    QVERIFY2(roles().size() > asked, qPrintable(svc.statusText()));
    const auto rec = record(doc);
    QVERIFY(rec.has_value());
    std::string id, branch;
    for (const auto& p : rec->proposals)
        if (p.role == role && p.candidateRevision) {
            id = p.id;
            branch = p.candidateBranch;
        }
    QVERIFY2(!id.empty(), "the answer in flight during the edit was not stored");
    // The candidate was made on the version the run started from, not on the person's edit: its first parent is that
    // version.
    auto line = doc.workspaceService()->history(branch, 2);
    QVERIFY2(line.ok() && line.value().size() == 2, branch.c_str());
    QCOMPARE(QString::fromStdString(line.value()[1].token.str()), runBase);
    const int row = rowOf(svc, id);
    QVERIFY(row >= 0);
    QVERIFY(!svc.approveRow(row));
    QVERIFY2(svc.statusText().contains(QStringLiteral("ws.service.stale")), qPrintable(svc.statusText()));
}

// Reader C 3: the branch changes while a request is in flight: the run stops before the next request and says why.
// MG-4749: the answer is stored on the run's own branch, no longer only listed.
void TestMg4103ComposerKeepsEach::branchChangeStops() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    doc.setComposition(doc.comp(), QStringLiteral("seed"));
    QVERIFY(doc.workspaceService()->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    ComposerSessionService svc(&doc);
    const auto k = answersWithProposals();
    QVERIFY(k.size() >= 2);
    auto model = std::make_shared<Scripted>(k[0]);
    QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    QString why;
    QVERIFY2(doc.switchBranch(QStringLiteral("Other"), nullptr, &why), qPrintable(why));
    model->release = true;
    waitIdle(svc);
    QCOMPARE(model->sent.load(), k[0]);  // nothing after the answer in flight
    QVERIFY(svc.coordinator());
    QCOMPARE(svc.coordinator()->status(), orch::SessionStatus::Cancelled);
    QVERIFY2(svc.statusText().contains(QStringLiteral("Another song or branch is open now")), qPrintable(svc.statusText()));
    QVERIFY(!doc.draft(QString::fromUtf8(ws::kSessionDraftKey)));  // nothing on the branch shown
    // Reader K 2: the answer in flight when the branch changed is listed for approval, not lost.
    const auto rows = svc.proposalRows();
    QVERIFY2(!rows.empty(), qPrintable(svc.statusText()));
    const std::string role = model->roles().back();  // the role whose answer was in flight
    if (!role.empty()) {
        bool listed = false;
        for (const auto& row : rows) listed = listed || row.role.toStdString() == role;
        QVERIFY2(listed, role.c_str());
    }
    QVERIFY(doc.switchBranch(QStringLiteral("main"), nullptr, &why));
    const auto kept = doc.draft(QString::fromUtf8(ws::kSessionDraftKey));
    QVERIFY(kept);
    const auto record = ws::parseSessionRecord(kept->toStdString());
    QVERIFY(record.ok());
    QVERIFY(std::any_of(record.value().proposals.begin(), record.value().proposals.end(),
                        [&](const auto& p) { return p.role == role && p.candidateRevision; }));
}

// Reader C 4: a session from a brief runs in two parts (the plan, its approval, the rest); during the second part the
// record lists the plan once.
void TestMg4103ComposerKeepsEach::briefPlanOnce() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc(&doc);
    auto model = std::make_shared<Scripted>(2);  // the first request of the second part waits
    svc.setProviderSupplier([model]() -> ComposerSessionService::ProviderAccess { return {model, {}, {}}; });
    auto params = toolsOff();
    params.roles.clear();  // the default session from a brief (lead_composer first)
    params.durationSeconds = 30;
    QVERIFY2(svc.startFromBrief(params), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() || model->blocked.load(), 120000);
    QVERIFY(!model->blocked.load());
    waitIdle(svc);
    QCOMPARE(svc.coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    std::string plan;
    for (const auto& r : svc.proposalRows())
        if (r.approvable && r.role == QStringLiteral("lead_composer")) plan = r.id.toStdString();
    QVERIFY(!plan.empty());
    QVERIFY2(svc.approveRow(rowOf(svc, plan)), qPrintable(svc.statusText()));
    QTRY_VERIFY_WITH_TIMEOUT(model->blocked.load(), 120000);
    const auto during = record(doc);
    QVERIFY(during.has_value());
    int listed = 0;
    for (const auto& p : during->proposals) listed += p.id == plan ? 1 : 0;
    QCOMPARE(listed, 1);
    model->release = true;
    waitIdle(svc);
}

MG_QTEST_MAIN(test_mg4103_composer_keeps_each, TestMg4103ComposerKeepsEach)
#include "test_mg4103_composer_keeps_each.moc"
