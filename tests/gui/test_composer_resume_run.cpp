// MG-611 follow-up (2026-12-02) GUI check (offscreen, never shown): an AI composer run whose role tool loops are recorded
// durably is interrupted mid-loop (the person cancels while a turn is in flight), the studio closes, the song workspace
// is reopened (nothing is sent on reopen) and the person resumes the run: every loop continues at its next turn, no
// recorded turn is sent twice, the propose tool's proposal is staged once, the Resume button follows the run's state.
// Scripted mock provider only (isMock true): nothing is sent over any network.
#include "mg_test_main.h"
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <map>
#include <mutex>
#include <set>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/workspace/durable_tool_loop.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;

namespace {

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Resume fixture\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
constexpr const char* kReason = "resume-check bass colour";

// Answers by the conversation: first a read tool, then (once per provider, when offered) the propose tool, then the
// role's JSON answer. Optionally blocks the send after `blockAfter` tool-loop sends until released, then reports it as
// cancelled before the request (the person cancelled while it was in flight; nothing was sent).
class Responder final : public ai::ModelProvider {
public:
    // `charges`: as a model that costs money; nothing leaves this computer.
    Responder(bool allowPropose, int blockAfter, bool charges = false) : allowPropose_(allowPropose), blockAfter_(blockAfter), charges_(charges) {}
    std::string name() const override { return "scripted-resume-mock"; }
    bool isMock() const override { return !charges_; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(charges_); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::unique_lock<std::mutex> lock(mutex_);
        ++calls_;
        ai::StructuredResponse r;
        r.isMock = !charges_;
        r.providerName = name();
        ++byRole_[req.role];
        if (req.tools.empty()) return answer(r);
        ++toolSends_;
        if (blockAfter_ >= 0 && toolSends_ == blockAfter_ + 1) {
            --toolSends_;  // refused before the request: not a send
            --byRole_[req.role];
            blocked = true;
            lock.unlock();
            while (!release.load()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            r.ok = false;
            r.failure = ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled before request");
            return r;
        }
        int rounds = 0;
        for (const auto& t : req.turns) rounds += t.role == "assistant" ? 1 : 0;
        std::set<std::string> offered;
        for (const auto& t : req.tools) offered.insert(t.name);
        const std::string id = "t" + std::to_string(++serial_);
        if (rounds == 0 && offered.count("song_summary")) return tool(r, id, "song_summary", Json::parse("{}").value());
        if (rounds == 1 && allowPropose_ && !proposed_ && offered.count("song_propose_change")) {
            proposed_ = true;
            Json in = Json::object();
            in["kind"] = Json("transaction");
            in["change"] = Json(R"({"ops":[{"op":"adjust_track","track":"BASS","program":40}]})");
            in["reason"] = Json(kReason);
            return tool(r, id, "song_propose_change", in);
        }
        return answer(r);
    }
    int calls() const {
        std::lock_guard<std::mutex> l(mutex_);
        return calls_;
    }
    int toolSends() const {
        std::lock_guard<std::mutex> l(mutex_);
        return toolSends_;
    }
    std::map<std::string, int> byRole() const {  // requests of each role
        std::lock_guard<std::mutex> l(mutex_);
        return byRole_;
    }
    std::atomic<bool> blocked{false}, release{false};

private:
    static ai::StructuredResponse tool(ai::StructuredResponse r, const std::string& id, const std::string& name, const Json& input) {
        r.ok = true;
        r.toolCalls = {ai::ToolCall{id, name, input}};
        r.stopReason = ai::StopReason::ToolUse;
        r.stopReasonRaw = "tool_use";
        r.usage = {10, 5, 0, 0, true};
        return r;
    }
    static ai::StructuredResponse answer(ai::StructuredResponse r) {
        r.ok = true;
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    mutable std::mutex mutex_;
    bool allowPropose_;
    int blockAfter_;
    bool charges_;
    int calls_ = 0, toolSends_ = 0, serial_ = 0;
    bool proposed_ = false;
    std::map<std::string, int> byRole_;
};

// One durable session with one task; every role's loops are recorded on it (loop ids carry the role).
struct DurableTask {
    ws::SessionId session;
    ws::TaskId task;
};
std::optional<DurableTask> makeDurableTask(ws::WorkspaceService& svc) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return std::nullopt;
    ws::IdGenerator& g = ws::processIdGenerator();
    auto tx = svc.store().write();
    if (!tx.ok()) return std::nullopt;
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head->branch.id, ws::SessionMode::Guided, std::nullopt,
                                 R"({"schema":"mg.session/1","stage":"plan","checkpointSeconds":10,"maxRevisionRounds":2,"seed":1})",  // a readable policy
                                 ws::SessionStatus::Active, t, t};
    ws::TaskRecord tr;
    tr.id = g.next<ws::IdKind::Task>().value();
    tr.session = s.id;
    tr.role = "lead_composer";  // a built-in role, with a readable plan entry, as a session's own task has
    tr.scope = R"({"schema":"mg.task.plan/1","key":"form@song","kind":"form","region":{"song":true},"queue":0})";
    tr.baseRevision = head->revision.id;
    tr.providerProfile = "pp_00112233aabbccdd";
    tr.createdAt = tr.updatedAt = t;
    if (!tx.value()->insertSession(s).ok() || !tx.value()->insertTask(tr).ok() || !tx.value()->commit().ok()) return std::nullopt;
    return DurableTask{s.id, tr.id};
}
orch::LoopTaskResolver resolverFor(ws::TaskId task) {
    return [task](ws::WorkspaceStore&, std::string_view) -> std::optional<ws::TaskId> { return task; };
}

// Every loop of `run` recorded on `task`.
std::vector<ws::LoopInfo> runLoops(ws::WorkspaceService& svc, const ws::TaskId& task, const QString& run) {
    std::vector<ws::LoopInfo> out;
    std::set<std::string> ids;
    auto rd = std::move(svc.store().read()).take();
    auto evs = rd->eventsFor(task.str());
    if (!evs.ok()) return out;
    for (const auto& e : evs.value()) {
        if (e.kind != "toolloop.started") continue;
        auto p = Json::parse(e.payload);
        if (p.ok() && p.value()["loop"].asString().rfind(run.toStdString() + "-", 0) == 0) ids.insert(p.value()["loop"].asString());
    }
    rd.reset();
    for (const auto& id : ids) {
        auto i = ws::loopStatus(svc.store(), task, id);
        if (i.ok()) out.push_back(i.value());
    }
    return out;
}

bool laterGeneration(const std::string& loop) {  // "<run>-<role>-<n>-g<k>"
    const auto g = loop.rfind("-g");
    return g != std::string::npos && g + 2 < loop.size() &&
           loop.find_first_not_of("0123456789", g + 2) == std::string::npos;
}

int stagedWithReason(const ComposerSessionService& svc) {
    int n = 0;
    for (const auto& r : svc.proposalRows()) n += (r.summary.contains(QString::fromUtf8(kReason)) && r.approvable) ? 1 : 0;
    return n;
}

// The person saves this for every role of the run (or one): `requests` with the AI of the run, or offline (0).
bool saveForRoles(ws::WorkspaceService& song, const ai::ProviderProfile& ai, int requests, const std::string& only = {}) {
    ai::ProviderProfileRegistry registry;
    if (!registry.add(ai).ok()) return false;
    orch::RoleConfigService saved(song.store());
    for (const auto& role : orch::aiSongSessionRoles()) {
        const auto* profile = orch::findRoleProfile(role);
        if (!profile || !profile->mayUseProvider || (!only.empty() && role != only)) continue;
        const auto before = saved.current(role);
        if (!before.ok()) return false;
        orch::RoleConfiguration c = orch::defaultRoleConfiguration(role);
        if (requests > 0) {
            c.providerProfile = ai.id;
            c.model = ai.model;
            c.budget.maxRequests = requests;
            c.settings.toolsEnabled = true;
        }
        if (!saved.save(c, before.value() ? before.value()->version : 0, orch::TaskActor::user(), true, registry, {}).ok()) return false;
    }
    return true;
}

// MG-1375: a request names the role that asks, which may be a review in another role's turn (the mix/texture reviewer's review is
// asked as bass_specialist, the harmonic analyst's as music_theorist). What the person saves for a role holds for its turn, so the
// requests are counted by the turn (the outcome's step).
std::map<std::string, int> callsByTurn(const ComposerSessionService& svc, bool storedToo = true) {
    std::map<std::string, int> out;
    if (!svc.coordinator()) return out;
    for (const auto& o : svc.coordinator()->roleOutcomes())
        if (storedToo || o.source != "offline") out[o.step.empty() ? o.role : o.step] += o.calls;
    return out;
}

void waitIdle(ComposerSessionService& svc) {
    QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning() && !svc.endNotToldYet(), 120000);
    QCoreApplication::processEvents();
}

}  // namespace

class TestComposerResumeRun : public QObject {
    Q_OBJECT
private slots:
    void interruptedRunResumesAtTheNextTurn_data();
    void interruptedRunResumesAtTheNextTurn();
    void savedRoleSettingsHoldAfterAStop_data();
    void savedRoleSettingsHoldAfterAStop();
    void answersOfOfflineRolesAreUsed_data();
    void answersOfOfflineRolesAreUsed();
    void recordWithAnOfflineRoleHasItsOwnName_data();
    void recordWithAnOfflineRoleHasItsOwnName();
};

// MG-3947: a run over a song with a locked track is resumed over that lock too.
// MG-4278: the panel of the resumed session names the engine that played, when the asked one cannot write the bass (seven semitones).
void TestComposerResumeRun::interruptedRunResumesAtTheNextTurn_data() {
    QTest::addColumn<QString>("plan");
    QTest::addColumn<bool>("swap");
    QTest::addColumn<bool>("locked");
    QTest::addColumn<bool>("lockedAfterwards");
    const QString plain = QString::fromUtf8(kPlan);
    const QString other = QString(plain).replace(QStringLiteral("ENGINE bass_root_fifth; ROLE bass"),
                                                 QStringLiteral("ENGINE bass_walking; ROLE bass; REGISTER C2..G2"));
    QTest::newRow("empty song") << plain << false << false << false;
    QTest::newRow("locked track") << plain << false << true << false;
    QTest::newRow("lock set after the interruption") << plain << false << true << true;
    QTest::newRow("another engine") << other << true << false << false;
    QTest::newRow("another engine, locked track") << other << true << true << false;
}

void TestComposerResumeRun::interruptedRunResumesAtTheNextTurn() {
    QFETCH(QString, plan);
    QFETCH(bool, swap);
    QFETCH(bool, locked);
    QFETCH(bool, lockedAfterwards);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    DurableTask dt;
    QString run;
    int firstSends = 0, answered = 0, toolResultsBefore = 0;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        if (locked) {
            Composition song = *mgl::compile(*mgl::parseText(kPlan).document).composition;
            song.tracks[0].locked = true;
            QVERIFY(doc.setComposition(song, "locked lead"));
            QVERIFY(!doc.revisionToken().isEmpty());  // stored before the run is made
        }
        auto made = makeDurableTask(*doc.workspaceService());
        QVERIFY(made.has_value());
        dt = *made;
        ComposerSessionService svc(&doc);
        svc.setDurableLoopTaskResolver(resolverFor(dt.task));
        svc.setDurableLoopSession(dt.session);
        auto first = std::make_shared<Responder>(true, 2);  // interrupted while the third tool-loop turn is in flight
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();  // MG-614: the AI song flow's roles, kept in the resume record
        // MG-5023: a plan with a (made-up) access key starts nothing, because the run's record would keep it.
        QVERIFY(!svc.startFromPlanText(plan + QStringLiteral("\n# sk-ant-fake0123456789\n"), p, first));
        QVERIFY2(svc.statusText().contains(QStringLiteral("access key")) && !svc.statusText().contains(QStringLiteral("sk-ant")), qPrintable(svc.statusText()));
        QVERIFY(first->calls() == 0 && !doc.draft(QStringLiteral("composer.resume")));
        QVERIFY2(svc.startFromPlanText(plan, p, first), qPrintable(svc.statusText()));
        run = svc.runId();
        QVERIFY(orch::validRoleLoopRunId(run.toStdString()));
        QTRY_VERIFY_WITH_TIMEOUT(first->blocked.load(), 120000);
        svc.cancel();  // the person stops the run while the turn is in flight
        first->release = true;
        waitIdle(svc);
        firstSends = first->toolSends();
        answered = first->calls() - 1;  // the last one was refused before sending
        QCOMPARE(firstSends, 2);
        const auto info = svc.resumeInfo();
        QVERIFY2(info.available, qPrintable(info.reason));
        QCOMPARE(info.state, QStringLiteral("interrupted"));
        QVERIFY(info.openLoops >= 1);
        QVERIFY(info.decisions.empty());  // the interrupted turn was refused before sending: no unknown outcome
        for (const auto& l : runLoops(*doc.workspaceService(), dt.task, run)) toolResultsBefore += l.toolResults;
        ComposerSessionPanel view(&svc);
        QVERIFY(view.resumeButton() && view.resumeButton()->isEnabled() && !view.resumeButton()->accessibleName().isEmpty());
    }  // the studio closes

    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    svc2.setDurableLoopTaskResolver(resolverFor(dt.task));
    auto second = std::make_shared<Responder>(false, -1);
    std::atomic<int> supplierAsked{0};
    svc2.setProviderSupplier([&]() -> ComposerSessionService::ProviderAccess {
        ++supplierAsked;
        return {};
    });
    svc2.restoreFromWorkspace();
    // MG-4783: a model that does not charge: every answered request is named, no charge is.
    QVERIFY(answered >= firstSends);
    QVERIFY2(svc2.statusText().contains(QStringLiteral("Requests answered: %1. Without a saved answer: 0; its model does not charge.").arg(answered)) &&
                 !svc2.statusText().contains(QStringLiteral("nothing was sent.")), qPrintable(svc2.statusText()));
    QCOMPARE(second->calls(), 0);  // nothing is sent or prepared on reopen
    QCOMPARE(supplierAsked.load(), 0);
    const auto info = svc2.resumeInfo();
    QVERIFY2(info.available, qPrintable(info.reason));
    QCOMPARE(info.runId, run);
    {
        ComposerSessionPanel view(&svc2);
        QVERIFY(view.resumeButton()->isEnabled());
    }

    if (lockedAfterwards) {  // MG-3947: another version of the song: not resumed, nothing sent, the run stays recorded
        QVERIFY(doc2.apply("lock", [](Composition& c) { c.tracks[1].locked = true; return okStatus(); }));
        const std::string song = toJson(doc2.comp()).dump();
        QVERIFY(!svc2.resumeRun(second));
        QVERIFY2(svc2.statusText().startsWith(QStringLiteral("The lock on %1 was added after this run started.").arg(QString::fromStdString(doc2.comp().tracks[1].name))), qPrintable(svc2.statusText()));
        QCOMPARE(second->calls(), 0);
        QVERIFY(!svc2.coordinator());
        QCOMPARE(svc2.resumeInfo().runId, run);
        QCOMPARE(svc2.resumeInfo().state, QStringLiteral("interrupted"));
        QCOMPARE(toJson(doc2.comp()).dump(), song);
        return;
    }

    // The person resumes the run.
    QVERIFY2(svc2.resumeRun(second), qPrintable(svc2.statusText()));
    QCOMPARE(svc2.runId(), run);
    QVERIFY(svc2.coordinator() && svc2.coordinator()->roleOrder().size() == orch::aiSongSessionRoles().size());  // MG-614: same roles
    waitIdle(svc2);
    if (locked) {
        const Composition& score = svc2.state()->current()->project.score;
        QVERIFY(score.tracks[0].locked);
        QVERIFY(score.tracks[0] == doc2.comp().tracks[0]);
    }
    const auto loops = runLoops(*doc2.workspaceService(), dt.task, run);
    QVERIFY(!loops.empty());
    int recorded = 0;
    for (const auto& l : loops) {
        QVERIFY2(!laterGeneration(l.loop), l.loop.c_str());  // the same requests: resumed, not restarted
        QVERIFY2(l.status == ws::LoopStatus::FinishedOk, l.loop.c_str());
        QCOMPARE(l.deliveredSends, l.turnsAnswered);  // no recorded turn was sent twice
        recorded += l.deliveredSends;
    }
    QCOMPARE(firstSends + second->toolSends(), recorded);  // total sends = N + remaining
    QVERIFY(second->toolSends() > 0);
    QVERIFY(toolResultsBefore > 0);
    // The propose call of the first run (if its role was offered the tool) is staged exactly once.
    QVERIFY2(stagedWithReason(svc2) <= 1, qPrintable(svc2.statusText()));
    QVERIFY(supplierAsked.load() == 0);  // the person's provider was used; no other provider was contacted
    const auto after = svc2.resumeInfo();
    QVERIFY(!after.available);
    QCOMPARE(after.state, QStringLiteral("done"));
    ComposerSessionPanel view(&svc2);
    QVERIFY(!view.resumeButton()->isEnabled());
    const auto* status = view.findChild<QLabel*>(QStringLiteral("sessionStatus"));  // MG-4278
    QVERIFY(status);
    if (!swap) QCOMPARE(status->text(), svc2.statusText());
    else QVERIFY2(status->text().contains(QStringLiteral("BASS in section A (bars 1-4): bass_walking could not write it")), qPrintable(status->text()));
    // Resuming a finished run is refused and sends nothing.
    const int before = second->calls();
    QVERIFY(!svc2.resumeRun(second));
    QCOMPARE(second->calls(), before);
    qInfo("composer resume: %d turn(s) before the interruption, %d after the resume, %zu loop(s) finished; mock provider only",
          firstSends, second->toolSends(), loops.size());
}

// MG-1313 FR-002, FR-006: 2 saved requests for each role, stopped after 1. Whatever is saved until the resume, the run keeps the
// stricter of both, and what was sent before the stop counts.
void TestComposerResumeRun::savedRoleSettingsHoldAfterAStop_data() {
    QTest::addColumn<int>("savedMeanwhile");
    QTest::newRow("more requests saved meanwhile") << 5;
    QTest::newRow("offline saved meanwhile") << 0;
}

void TestComposerResumeRun::savedRoleSettingsHoldAfterAStop() {
    QFETCH(int, savedMeanwhile);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ai::ProfileCapabilities caps;
    caps.toolUse = true;
    const auto chosen = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "resume-fixture", caps);
    QVERIFY2(chosen.ok(), chosen.ok() ? "" : chosen.error().code.c_str());
    const QString profile = QString::fromStdString(chosen.value().id);
    DurableTask dt;
    std::map<std::string, int> sent;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 2));
        const auto made = makeDurableTask(*doc.workspaceService());
        QVERIFY(made.has_value());
        dt = *made;
        ComposerSessionService svc(&doc);
        svc.setDurableLoopTaskResolver(resolverFor(dt.task));
        svc.setDurableLoopSession(dt.session);
        auto first = std::make_shared<Responder>(false, 1);  // stopped while the second turn is in flight
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, first, {}, profile), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(first->blocked.load(), 120000);
        svc.cancel();
        first->release = true;
        waitIdle(svc);
        QCOMPARE(first->toolSends(), 1);
        sent = callsByTurn(svc);
        QVERIFY2(svc.resumeInfo().available, qPrintable(svc.resumeInfo().reason));
        QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), savedMeanwhile));
    }

    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    svc2.setDurableLoopTaskResolver(resolverFor(dt.task));
    svc2.restoreFromWorkspace();
    auto second = std::make_shared<Responder>(false, -1);
    QVERIFY2(svc2.resumeRun(second, {}, profile), qPrintable(svc2.statusText()));
    waitIdle(svc2);
    if (savedMeanwhile == 0) {
        QCOMPARE(second->calls(), 0);
        QCOMPARE(svc2.providerModeText(), QStringLiteral("offline"));
        QVERIFY2(svc2.roleNotice().contains(QStringLiteral("(set to offline)")), qPrintable(svc2.roleNotice()));
        return;
    }
    QVERIFY(second->calls() > 0);
    // The resumed turn's outcome counts the requests sent before the stop too (its stored turns are used again, not sent again), so
    // the turn's number is the larger of both parts, and the new requests are exactly what the stand-in AI got after the Resume.
    const auto again = callsByTurn(svc2);
    int before = 0, all = 0;
    for (const auto& [role, n] : sent) before += n;
    for (const auto& [role, n] : again) all += n;
    QCOMPARE(all - before, second->calls());
    for (const auto& [role, n] : again) sent[role] = std::max(sent[role], n);
    for (const auto& [role, n] : sent) QVERIFY2(n <= 2, qPrintable(QStringLiteral("%1: %2 requests").arg(QString::fromStdString(role)).arg(n)));
}

// MG-1313 (reading 25, finding 1): roles that gave a paid answer before the stop and are offline by their settings at Resume. The answer is
// used, nothing is sent for them, the window says so, and only then the run is done.
void TestComposerResumeRun::answersOfOfflineRolesAreUsed_data() {
    QTest::addColumn<QString>("change");
    QTest::addColumn<bool>("charges");
    QTest::newRow("all set to offline") << "all" << true;
    QTest::newRow("all set to offline, a model that does not charge") << "all" << false;
    QTest::newRow("one set to offline") << "one" << true;
    QTest::newRow("resumed with another model") << "model" << true;
}

void TestComposerResumeRun::answersOfOfflineRolesAreUsed() {
    QFETCH(QString, change);
    QFETCH(bool, charges);
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ai::ProfileCapabilities caps;
    caps.toolUse = true;
    const auto chosen = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "resume-fixture", caps);
    const auto other = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "another-fixture", caps);
    QVERIFY(chosen.ok() && other.ok() && chosen.value().id != other.value().id);
    DurableTask dt;
    QString run;
    int staged = 0;
    std::vector<std::string> answered;  // roles whose review came to its end
    const auto finished = [&](ws::WorkspaceService& song) {
        std::vector<std::string> out;
        const auto loops = ws::recordedLoops(song.store(), run.toStdString());
        if (!loops.ok()) return out;
        for (const auto& role : orch::aiSongSessionRoles())
            if (std::any_of(loops.value().begin(), loops.value().end(), [&](const ws::LoopInfo& l) {
                    return l.status == ws::LoopStatus::FinishedOk && orch::loopOfRole(run.toStdString(), role, l.loop);
                })) out.push_back(role);
        return out;
    };
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        if (change == "model") QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 8));
        const auto made = makeDurableTask(*doc.workspaceService());
        QVERIFY(made.has_value());
        dt = *made;
        ComposerSessionService svc(&doc);
        svc.setDurableLoopTaskResolver(resolverFor(dt.task));
        svc.setDurableLoopSession(dt.session);
        auto first = std::make_shared<Responder>(true, 8, charges);
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, first, QStringLiteral("resume-fixture"), QString::fromStdString(chosen.value().id)),
                 qPrintable(svc.statusText()));
        run = svc.runId();
        QTRY_VERIFY_WITH_TIMEOUT(first->blocked.load(), 120000);
        svc.cancel();
        first->release = true;
        waitIdle(svc);
        QVERIFY2(svc.resumeInfo().available, qPrintable(svc.resumeInfo().reason));
        answered = finished(*doc.workspaceService());
        QVERIFY(!answered.empty());
        for (const auto& r : svc.proposalRows()) staged += r.summary.contains(QString::fromUtf8(kReason)) ? 1 : 0;
        if (change == "all") QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 0));
        if (change == "one") QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 0, answered.front()));
    }
    if (change == "one") answered.resize(1);

    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    svc2.setDurableLoopTaskResolver(resolverFor(dt.task));
    svc2.setModelChangePrompter([](const QString&, const QString&) { return true; });
    svc2.restoreFromWorkspace();
    const auto sentBefore = orch::runSends(doc2.workspaceService()->store(), run.toStdString());
    QVERIFY(sentBefore.ok());
    auto second = std::make_shared<Responder>(false, -1, charges);
    const auto& now = change == "model" ? other.value() : chosen.value();
    // Amendment 001: the song can't be read for a moment. The stored answer isn't passed over: nothing starts, and the run stays open.
    svc2.setDurableLoopTaskResolver([](ws::WorkspaceStore&, std::string_view) { return Result<std::optional<ws::TaskId>>::fail("ws.test.unreadable", "scripted"); });
    QVERIFY(!svc2.resumeRun(second, QString::fromStdString(now.model), QString::fromStdString(now.id)));
    QVERIFY2(svc2.statusText().contains(QStringLiteral("records can't be read (ws.test.unreadable)")), qPrintable(svc2.statusText()));
    QCOMPARE(second->calls(), 0);
    QVERIFY2(svc2.resumeInfo().available, qPrintable(svc2.resumeInfo().reason));
    QCOMPARE(svc2.resumeInfo().state, QStringLiteral("interrupted"));
    if (change == "all") {  // the read fails only later, on the run's own thread: the run doesn't end as done, and Resume stays
        svc2.setDurableLoopTaskResolver([task = dt.task, window = std::this_thread::get_id()](ws::WorkspaceStore&, std::string_view) {
            using R = Result<std::optional<ws::TaskId>>;
            return std::this_thread::get_id() == window ? R(std::optional<ws::TaskId>(task)) : R::fail("ws.test.unreadable", "scripted");
        });
        QVERIFY2(svc2.resumeRun(second, QString::fromStdString(now.model), QString::fromStdString(now.id)), qPrintable(svc2.statusText()));
        waitIdle(svc2);
        QCOMPARE(second->calls(), 0);
        QCOMPARE(svc2.resumeInfo().state, QStringLiteral("interrupted"));
        QVERIFY2(svc2.resumeInfo().available, qPrintable(svc2.resumeInfo().reason));
        QVERIFY2(!svc2.statusText().contains(QStringLiteral("from before the stop was used")), qPrintable(svc2.statusText()));
    }
    svc2.setDurableLoopTaskResolver(resolverFor(dt.task));
    QVERIFY2(svc2.resumeRun(second, QString::fromStdString(now.model), QString::fromStdString(now.id)), qPrintable(svc2.statusText()));
    QVERIFY2(svc2.roleNotice().contains(QStringLiteral("gave before the stop")) && svc2.roleNotice().contains(QStringLiteral("nothing new is sent for")), qPrintable(svc2.roleNotice()));
    waitIdle(svc2);
    // Nothing is sent for them.
    const auto asked = second->byRole();
    for (const auto& role : answered) QVERIFY2(!asked.contains(role) || asked.at(role) == 0, role.c_str());
    if (change != "one") {
        QCOMPARE(second->calls(), 0);
        QCOMPARE(orch::runSends(doc2.workspaceService()->store(), run.toStdString()).value().counted, sentBefore.value().counted);
    } else {
        QVERIFY(second->calls() > 0);
    }
    // Each answer is the one that the role goes on with, by the model that gave it.
    for (const auto& role : answered) {
        const auto& all = svc2.coordinator()->roleOutcomes();
        QVERIFY2(std::any_of(all.begin(), all.end(), [&](const auto& o) { return (o.step.empty() ? o.role : o.step) == role && o.source != "offline" && o.calls > 0; }), role.c_str());
        const QString offline = svc2.statusText().section(QStringLiteral("done offline ("), 1).section(QLatin1Char(')'), 0, 0);
        QVERIFY2(!offline.contains(QString::fromStdString(role)), qPrintable(offline));  // it was not done offline
    }
    if (change != "one") {
        int again = 0;
        for (const auto& r : svc2.proposalRows()) again += r.summary.contains(QString::fromUtf8(kReason)) ? 1 : 0;
        QString rowsSeen;
        for (const auto& r : svc2.proposalRows()) rowsSeen += r.id + "/" + r.role + "/" + r.stage + "/" + r.status + "/" + r.summary.left(60) + "; ";
        QVERIFY2(again <= 1 && again >= staged, qPrintable(QStringLiteral("%1, before %2: %3").arg(again).arg(staged).arg(rowsSeen)));  // the change that the model proposed is there once
    }
    const QString said = svc2.statusText();
    QVERIFY2(said.contains(QStringLiteral("nothing new was sent for")), qPrintable(said));
    QCOMPARE(said.contains(QStringLiteral("The paid answer")), charges);
    QCOMPARE(svc2.resumeInfo().state, QStringLiteral("done"));
}

// MG-1313: a program of before reads only "mg.composer.resume/1" and would ask the AI for a role that is offline by its settings. So the
// record of such a run has another name; the record of any other run keeps the old one, and this program reads both.
void TestComposerResumeRun::recordWithAnOfflineRoleHasItsOwnName_data() {
    QTest::addColumn<bool>("offline");
    QTest::addColumn<bool>("inTheRun");
    QTest::addColumn<QString>("name");     // what the run writes
    QTest::addColumn<QString>("renamed");  // what the song holds at the next start ("" = the same)
    QTest::addColumn<bool>("resumes");
    const QString one = QStringLiteral("mg.composer.resume/1"), two = QStringLiteral("mg.composer.resume/2");
    QTest::newRow("a role is offline") << true << true << two << QString() << true;
    QTest::newRow("no role is offline") << false << true << one << QString() << true;
    QTest::newRow("the old name with an offline role") << true << true << two << one << true;
    QTest::newRow("a role is offline that isn't in the run") << true << false << one << QString() << true;
    QTest::newRow("a name that nobody knows") << true << true << two << QStringLiteral("mg.composer.resume/3") << false;
}

void TestComposerResumeRun::recordWithAnOfflineRoleHasItsOwnName() {
    QFETCH(bool, offline);
    QFETCH(bool, inTheRun);
    QFETCH(QString, name);
    QFETCH(QString, renamed);
    QFETCH(bool, resumes);
    const QString key = QStringLiteral("composer.resume");
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ai::ProfileCapabilities caps;
    caps.toolUse = true;
    const auto chosen = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://localhost:1234", "resume-fixture", caps);
    QVERIFY(chosen.ok());
    const QString profile = QString::fromStdString(chosen.value().id);
    DurableTask dt;
    {
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 8));
        if (offline) QVERIFY(saveForRoles(*doc.workspaceService(), chosen.value(), 0, "bass_specialist"));
        const auto made = makeDurableTask(*doc.workspaceService());
        QVERIFY(made.has_value());
        dt = *made;
        ComposerSessionService svc(&doc);
        svc.setDurableLoopTaskResolver(resolverFor(dt.task));
        svc.setDurableLoopSession(dt.session);
        auto first = std::make_shared<Responder>(false, 1);
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = true;
        p.providerCalls = 32;
        p.roles = orch::aiSongSessionRoles();
        if (!inTheRun) std::erase(p.roles, std::string("bass_specialist"));
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, first, {}, profile), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(first->blocked.load(), 120000);
        svc.cancel();
        first->release = true;
        waitIdle(svc);
        const auto text = doc.draft(key);
        QVERIFY(text.has_value());
        const auto record = Json::parse(text->toStdString());
        QVERIFY(record.ok());
        QCOMPARE(QString::fromStdString(record.value()["schema"].asString()), name);
        if (!renamed.isEmpty()) {
            QVERIFY(doc.saveDraft(key, QString(*text).replace(name, renamed)).ok());
            QVERIFY(doc.flushAutosave());
        }
    }
    StudioDocument doc2;
    QVERIFY(doc2.attachWorkspace(dir.path()).ok());
    ComposerSessionService svc2(&doc2);
    svc2.setDurableLoopTaskResolver(resolverFor(dt.task));
    svc2.restoreFromWorkspace();
    auto second = std::make_shared<Responder>(false, -1);
    QCOMPARE(svc2.resumeInfo().available, resumes);
    QCOMPARE(svc2.resumeRun(second, {}, profile), resumes);
    if (!resumes) {
        QCOMPARE(second->calls(), 0);
        return;
    }
    waitIdle(svc2);
    QVERIFY(second->calls() > 0);
    if (offline) QVERIFY2(callsByTurn(svc2)["bass_specialist"] == 0, qPrintable(svc2.statusText()));
    // A finished run can't be resumed, so an older program may read its record again and start a new run in this song.
    QCOMPARE(svc2.resumeInfo().state, QStringLiteral("done"));
    const auto ended = doc2.draft(key);
    QVERIFY(ended && ended->contains(QStringLiteral("mg.composer.resume/1")));
}

MG_QTEST_MAIN(test_composer_resume_run, TestComposerResumeRun)
#include "test_composer_resume_run.moc"
