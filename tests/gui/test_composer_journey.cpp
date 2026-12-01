// MG-466 composer journey gate (offscreen Studio 2.0 window over a real song workspace folder). One journey, every step
// checked by its durable effect: (1) the song brief is saved before dispatch and the MG-375 offline full-song workflow
// makes a full draft on a draft branch (main unchanged); (2) the person reviews the draft (version diff) and approves it
// (a stale approval is refused); (3) two role tasks assigned to a remote provider profile fail (scripted ledger rows); the
// person hands one over to another profile (MG-461, consent reported as succeeded) and continues the other offline
// (MG-462); (4) a region instruction (MG-453) and a candidate for that region are approved; nothing outside the region
// changes; (5) the window is closed and the folder reopened: the fingerprint is identical, the resume overview has
// nothing unresolved, nothing was sent; (6) the reopened song exports to MIDI (parsed back) and to a verified portable
// archive. The composer tabs show the remaining failed provider work and the scripted spend. A JSON report records the
// steps, the fingerprint, that providers were not constructed (scripted rows only) and that the real API check and
// listening are owner-pending. No provider object is created and nothing is sent.
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPlainTextEdit>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>
#include <tuple>

#include "../core_standalone/session_mode_fixture.h"
#include "brief_panel.h"
#include "cost_token_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/offline_fallback.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/region_instructions.h"
#include "midigenesis/orchestration/resume_routing.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/version_diff.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "offline_fallback_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
constexpr const char* kProfileA = "pp_00112233aabbccdd";
constexpr const char* kProfileB = "pp_1111222233334444";
constexpr const char* kBudget = "journey-budget";

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("journey.mgworkspace");
    return o;
}

QString qs(const std::string& s) { return QString::fromStdString(s); }

QWidget* composerTab(MainWindow& w, const char* id) {
    auto* dock = w.findChild<QDockWidget*>("dockComposer");
    dock->show();
    dock->raise();
    auto* tabs = dock->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) {
            tabs->setCurrentIndex(i);
            QCoreApplication::processEvents();
            return tabs->widget(i);
        }
    return nullptr;
}

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

using NoteKey = std::tuple<std::string, Tick, int, Tick>;
std::vector<NoteKey> notesOutside(const Composition& c, const std::string& track, Tick from, Tick to) {
    std::vector<NoteKey> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (t.name != track || n.start < from || n.start >= to) out.emplace_back(t.name, n.start, n.pitch, n.duration);
    std::sort(out.begin(), out.end());
    return out;
}

struct Journey {
    ws::TaskId harmony, rhythm, bass;
};

QJsonObject fingerprint(ws::WorkspaceService& svc, const Journey& j) {
    QJsonObject f;
    auto err = [](const Error& e) { return QStringLiteral("error:") + qs(e.code); };
    auto main = svc.snapshot("main");
    f["mainToken"] = main.ok() ? qs(main.value().token.str()) : err(main.error());
    QJsonArray branches;
    auto bs = svc.branches();
    if (bs.ok()) {
        std::vector<std::string> names;
        for (const auto& b : bs.value()) names.push_back(b.name + "=" + (b.head ? b.head->str() : std::string("-")));
        std::sort(names.begin(), names.end());
        for (const auto& n : names) branches.append(qs(n));
    } else {
        branches.append(err(bs.error()));
    }
    f["branches"] = branches;
    {
        auto rdr = svc.store().read();
        if (rdr.ok()) {
            auto dec = rdr.value()->decisions(100000);
            f["decisions"] = dec.ok() ? int(dec.value().size()) : -1;
            auto audit = rdr.value()->providerAuditEntries(100000);
            f["auditRows"] = audit.ok() ? int(audit.value().size()) : -1;
        }
    }
    QJsonArray cands;
    auto list = orch::listCandidates(svc, j.bass);
    if (list.ok())
        for (const auto& c : list.value()) cands.append(qs(c.recordHash));
    else
        cands.append(err(list.error()));
    f["candidates"] = cands;
    orch::AssignmentService a(svc.store());
    auto h = a.current(j.harmony);
    f["harmonyProfile"] = h.ok() ? qs(h.value().assignment.providerProfile) : err(h.error());
    auto r = a.current(j.rhythm);
    f["rhythmProfile"] = r.ok() ? qs(r.value().assignment.providerProfile) : err(r.error());
    auto brief = composer::loadBriefDraft(svc, "main");
    f["brief"] = brief.ok() && brief.value() ? qs(composer::canonicalBriefText(*brief.value())) : QStringLiteral("none");
    QJsonArray instr;
    auto is = orch::listRegionInstructions(svc);
    if (is.ok())
        for (const auto& i : is.value()) instr.append(qs(i.hash));
    else
        instr.append(err(is.error()));
    f["instructions"] = instr;
    auto costs = ws::costTokenView(svc.store(), kBudget);
    f["costs"] = costs.ok() ? qs(ws::totalsText(costs.value())) : err(costs.error());
    return f;
}
}  // namespace

class TestComposerJourney : public QObject {
    Q_OBJECT
private slots:
    void journey();
};

void TestComposerJourney::journey() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    QJsonArray steps;
    auto step = [&steps](const char* name, const QString& detail) { steps.append(QJsonObject{{"name", name}, {"ok", true}, {"detail", detail}}); };
    Journey j;
    QJsonObject before;
    std::string mainBeforeClose;
    {
        auto w = std::make_unique<MainWindow>(opts(d));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        StudioDocument* doc = w->document();
        ws::WorkspaceService* svc = doc->workspaceService();
        QVERIFY(svc);
        ws::IdGenerator ids;

        // ---- (1) brief saved before dispatch; offline full draft ----
        composer::SongBrief brief;
        brief.prompt = "A five-minute pop song for a summer evening, driving bass, bright strings.";
        brief.tempo = 112;
        // The person writes the brief in the composer's Brief tab and asks for a plan: the brief is stored before
        // anything is dispatched (MG-447).
        auto* briefTab = qobject_cast<BriefPanel*>(composerTab(*w, "brief"));
        QVERIFY(briefTab);
        briefTab->setBrief(brief);
        std::optional<composer::BriefTicket> ticket;
        connect(briefTab, &BriefPanel::planRequested, this, [&ticket](const composer::BriefTicket& t) { ticket = t; });
        QVERIFY(briefTab->planSong());
        QVERIFY(ticket.has_value());
        auto stored0 = composer::loadBriefDraft(*svc, "main");
        QVERIFY(stored0.ok() && stored0.value() && *stored0.value() == brief);
        const std::string mainBefore = svc->snapshot("main").value().token.str();
        orch::FullSongOptions fo;
        fo.variant = orch::WorkflowVariant::Offline;
        fo.critiqueRounds = 0;
        auto rep = orch::runFullSongWorkflow(*svc, fo);
        QVERIFY2(rep.ok(), rep.ok() ? "" : rep.error().message.c_str());
        QVERIFY(!rep->mock && rep->tracks == 7 && rep->bars == 160 && rep->calls == 0);
        QCOMPARE(svc->snapshot("main").value().token.str(), mainBefore);  // main untouched by the draft
        step("create_full_draft", QStringLiteral("%1 tracks, %2 bars, %3 notes on %4; main unchanged; brief %5")
                                      .arg(rep->tracks).arg(rep->bars).arg(qulonglong(rep->notes)).arg(qs(rep->finalBranch), qs(ticket->hash.substr(0, 12))));

        qInfo("journey at: %s", "// ---- (2) review and approve ----");
        // ---- (2) review and approve ----
        auto diff = ws::diffVersions(*svc, "main", rep->finalRevision);
        QVERIFY(diff.ok() && !diff->empty());
        const std::size_t decisions0 = std::move(svc->store().read()).take()->decisions(100000).value().size();
        QString why;
        QVERIFY(!doc->acceptStoredCandidate(qs(rep->finalRevision), qs(rep->finalHash), QStringLiteral("not-a-token"), QStringLiteral("approve draft"), &why));
        QVERIFY(doc->acceptStoredCandidate(qs(rep->finalRevision), qs(rep->finalHash), doc->revisionToken(), QStringLiteral("approve draft"), &why));
        QCOMPARE(qs(svc->snapshot("main").value().token.contentHash), qs(rep->finalHash));
        {
            // The approval is one new version on main by the person (its reason names the approval).
            const auto head = svc->snapshot("main").value().revision;
            QCOMPARE(QString::fromStdString(head.author), QStringLiteral("user"));
            QVERIFY2(QString::fromStdString(head.reason).contains("approve draft"), head.reason.c_str());
            QVERIFY(std::move(svc->store().read()).take()->decisions(100000).value().size() >= decisions0);
        }
        step("review_and_approve", qs(diff->summary()).left(200));

        qInfo("journey at: %s", "// ---- (3) provider failure");
        // ---- (3) provider failure: hand one task over, continue the other offline ----
        orch::SessionService sessions(svc->store(), ids, mgtest::StepClock{});
        auto created = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main");
        QVERIFY2(created.ok(), created.ok() ? "" : created.error().message.c_str());
        const auto sid = created.value();
        j.harmony = mgtest::taskId(sessions, sid, "harmony@song");
        j.rhythm = mgtest::taskId(sessions, sid, "rhythm@s01");
        j.bass = mgtest::taskId(sessions, sid, "bass@s02");
        qInfo("journey at: %s", "orch::AssignmentService assignments(svc-");
        orch::AssignmentService assignments(svc->store(), ids, mgtest::StepClock{});
        for (const auto& t : {j.harmony, j.rhythm}) {
            auto curR = assignments.current(t);
            QVERIFY2(curR.ok(), curR.ok() ? "" : curR.error().message.c_str());
            auto cur = curR.value();
            auto next = cur.assignment;
            next.providerProfile = kProfileA;
            QVERIFY(assignments.reassign(t, cur.version, next, orch::TaskActor::user(), "journey: remote provider").ok());
        }
        qInfo("journey at: %s", "const auto sys = orch::TaskActor::system");
        const auto sys = orch::TaskActor::systemActor();
        for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Succeeded})
            QVERIFY(mgtest::moveTask(sessions, sid, "form@song", to, sys).ok());
        for (const char* key : {"harmony@song", "rhythm@s01"})
            for (auto to : {orch::TaskState::Ready, orch::TaskState::Running, orch::TaskState::Failed})
                QVERIFY(mgtest::moveTask(sessions, sid, key, to, sys).ok());
        qInfo("journey at: %s", "// Scripted spend rows");
        // Scripted spend rows for the two failed requests (no provider object exists).
        ws::ProviderBudgetLedger ledger(svc->store(), ids);
        ws::BudgetLimitValues limits;
        limits.maxRequests = 20;
        QVERIFY(ledger.openSession(kBudget, limits).ok());
        for (auto [role, cost] : {std::pair<const char*, std::optional<std::int64_t>>{"harmony_specialist", 900}, {"rhythm_specialist", std::nullopt}}) {
            ws::ReservationRequest r;
            r.sessionLabel = kBudget;
            r.role = role;
            r.providerProfile = kProfileA;
            r.model = "scripted";
            r.inputTokens = 500;
            r.outputTokens = 500;
            r.costMicros = cost;
            auto pa = ledger.reserve(r);
            QVERIFY(pa.ok() && ledger.markDispatched(pa->id).ok());
            QVERIFY(ledger.settle(pa->id, ws::Settlement{ws::SettleOutcome::FailedSent, false, 0, 0, std::nullopt, "http.500"}).ok());
        }
        qInfo("journey at: %s", "orch::HandoffScope scope");
        orch::HandoffScope scope{sid, {}, {"harmony@song"}};
        orch::HandoffTarget target{kProfileB, "provider B (mock)", "scripted"};
        auto handoff = orch::applyHandoff(*svc, sessions, scope, target, kBudget, true, orch::TaskActor::user(), ids);
        QVERIFY2(handoff.ok(), handoff.ok() ? "" : handoff.error().message.c_str());
        QCOMPARE(int(handoff->switched.size()), 1);
        qInfo("journey at: %s", "orch::OfflineFallback fallback(");
        orch::OfflineFallback fallback(svc->store(), ids, mgtest::StepClock{});
        auto offline = fallback.chooseOffline(j.rhythm.str(), ws::Actor::user());
        QVERIFY2(offline.ok(), offline.ok() ? "" : offline.error().message.c_str());
        QCOMPARE(qs(assignments.current(j.harmony).value().assignment.providerProfile), QString(kProfileB));
        QCOMPARE(qs(assignments.current(j.rhythm).value().assignment.providerProfile), QStringLiteral("offline"));
        QCOMPARE(int(std::move(svc->store().read()).take()->providerAuditEntries(100000).value().size()), 0);  // nothing sent
        step("switch_provider", QStringLiteral("harmony -> %1 (consent confirmed, nothing sent); rhythm -> offline").arg(kProfileB));

        qInfo("journey at: %s", "// ---- (4) revise a region ----");
        // ---- (4) revise a region ----
        const auto base = svc->snapshot("main").value();
        const Composition& song = base.envelope.score;
        QVERIFY(!song.tracks.empty());
        std::string track;
        for (const auto& t : song.tracks)
            if (t.role == TrackRole::Bass) track = t.name;
        if (track.empty()) track = song.tracks.front().name;
        orch::RegionInstruction instruction;
        instruction.text = "Make the bass in the verse walk up into the chorus.";
        instruction.fromBar = 5;
        instruction.toBar = 12;
        instruction.tracks = {track};
        auto stored = orch::saveRegionInstruction(*svc, ids, "main", instruction, orch::TaskActor::user(), ws::utcNow());
        QVERIFY2(stored.ok(), stored.ok() ? "" : stored.error().message.c_str());
        const Tick from = song.timeMap.barToTick(4), to = song.timeMap.barToTick(12);
        const auto outsideBefore = notesOutside(song, track, from, to);
        orch::NotePatch patch;
        patch.add = {orch::NoteAdd{track, 43, from + song.timeMap.ticksPerBar(4) / 2, song.timeMap.ticksPerBar(4) / 4, 90}};
        qInfo("journey at: %s", "auto bassView =");
        auto bassView = sessions.load(sid).value();
        const auto* bassTask = bassView.task("bass@s02");
        QVERIFY(bassTask);
        auto checked = orch::checkNotePatch(song, orch::IngestScope::bars(bassTask->record.role, 5, 12, {track}), patch);
        QVERIFY(checked.outcome == orch::IngestOutcome::Accepted);
        auto cand = orch::storeIngestedCandidate(*svc, ids, j.bass, orch::CandidateProvenance{bassTask->record.role, "offline", "scripted-journey", true},
                                                 base, checked, ws::utcNow());
        QVERIFY2(cand.ok(), cand.ok() ? "" : cand.error().message.c_str());
        auto approved = orch::approveCandidate(*doc->bridge(), cand->record, "revise verse bass");
        QVERIFY2(approved.ok(), approved.ok() ? "" : approved.error().message.c_str());
        const Composition revised = svc->snapshot("main").value().envelope.score;
        QCOMPARE(noteCount(revised), noteCount(song) + 1);
        QVERIFY(notesOutside(revised, track, from, to) == outsideBefore);
        step("revise_region", QStringLiteral("instruction %1 on %2 bars 5-12; candidate approved; outside notes unchanged")
                                  .arg(qs(stored->hash.substr(0, 12)), qs(track)));

        qInfo("journey at: %s", "before = fingerprint(*svc, j);");
        before = fingerprint(*svc, j);
        QVERIFY2(!QJsonDocument(before).toJson().contains("error:"), QJsonDocument(before).toJson().constData());
        mainBeforeClose = svc->snapshot("main").value().token.str();
        w->close();
    }  // window, document and services destroyed: the song is closed

        qInfo("journey at: %s", "// ---- (5) reopen ----");
    // ---- (5) reopen ----
    auto w2 = std::make_unique<MainWindow>(opts(d));
    w2->show();
    QVERIFY(QTest::qWaitForWindowExposed(w2.get()));
    StudioDocument* doc = w2->document();
    ws::WorkspaceService* svc = doc->workspaceService();
    QVERIFY(svc);
    const QJsonObject after = fingerprint(*svc, j);
    QVERIFY2(after == before, qPrintable(QString::fromUtf8(QJsonDocument(after).toJson()) + " vs " + QString::fromUtf8(QJsonDocument(before).toJson())));
    QCOMPARE(svc->snapshot("main").value().token.str(), mainBeforeClose);
    auto overview = orch::resumeOverview(svc->store());
    QVERIFY(overview.ok() && overview->items.empty());
    QCOMPARE(after["auditRows"].toInt(), 0);
    step("close_reopen", QStringLiteral("fingerprint identical (%1 fields); resume overview empty; 0 requests").arg(after.size()));

        qInfo("journey at: %s", "// ---- composer tabs");
    // ---- composer tabs on the reopened song ----
    auto* fallbackTab = qobject_cast<OfflineFallbackPanel*>(composerTab(*w2, "offline_fallback"));
    QVERIFY(fallbackTab);
    QCOMPARE(fallbackTab->refresh(), 1);  // harmony still failed, now at provider B
    QCOMPARE(qs(fallbackTab->offers().front().providerProfile), QString(kProfileB));
    auto* costTab = qobject_cast<CostTokenPanel*>(composerTab(*w2, "cost_tokens"));
    QVERIFY(costTab);
    costTab->refresh();
    {
        auto periods = ws::budgetPeriods(svc->store());
        QString list;
        if (periods.ok())
            for (const auto& p : periods.value()) list += qs(p.label) + "/" + qs(p.source) + " ";
        else
            list = qs(periods.error().code + " " + periods.error().message);
        QVERIFY2(costTab->selectPeriod(QString(kBudget)), qPrintable(QStringLiteral("periods: ") + list + " | box " + QString::number(costTab->periodBox()->count())));
    }
    QVERIFY(costTab->tableText().contains("unknown"));
    QVERIFY(costTab->totalsText().contains("2 recorded attempts"));
    QWidget* approvals = composerTab(*w2, "approvals");
    QVERIFY(approvals && approvals->findChild<QWidget*>("approvalInboxList"));

        qInfo("journey at: %s", "// ---- (6) export ----");
    // ---- (6) export ----
    const Composition mainScore = svc->snapshot("main").value().envelope.score;
    const auto bytes = midi::writeSmf(midi::compositionToSmf(mainScore));
    const QString midiPath = d.filePath("journey.mid");
    QVERIFY(midi::writeFileAtomic(midiPath.toStdString(), bytes).ok());
    auto readBack = midi::readFileBytes(midiPath.toStdString());
    QVERIFY(readBack.ok());
    auto smf = midi::readSmf(readBack.value());
    QVERIFY(smf.ok());
    midi::ImportReport report;
    auto parsed = midi::smfToComposition(smf.value(), report);
    QVERIFY(parsed.ok());
    QCOMPARE(noteCount(parsed.value()), noteCount(mainScore));
    const QString archivePath = d.filePath("journey.mgarchive");
    auto archive = doc->exportArchive(archivePath);
    QVERIFY2(archive.ok(), archive.ok() ? "" : archive.error().message.c_str());
    auto inspected = ws::inspectArchive(archivePath.toStdString(), d.filePath("inspect").toStdString(), ws::sqliteStoreOpener());
    QVERIFY2(inspected.ok(), inspected.ok() ? "" : inspected.error().message.c_str());
    auto again = doc->exportArchive(archivePath);
    QVERIFY(!again.ok() && again.error().code == "ws.archive.exists");
    step("export", QStringLiteral("MIDI %1 notes parsed back; archive %2 bytes verified; existing name refused").arg(qulonglong(noteCount(mainScore))).arg(qulonglong(archive->bytes)));

    // ---- report ----
    QJsonObject out;
    out["feature"] = "MG-466";
    out["steps"] = steps;
    out["fingerprint"] = after;
    out["mock"] = "No provider object was constructed; provider spend rows are scripted ledger records; the full draft used the offline native engines.";
    out["network_requests"] = 0;
    out["real_api"] = "owner-pending";
    out["listening"] = "owner-pending";
    out["divergences"] = QJsonArray{
        "MG-447 brief to MG-452 plan draft mapping is not wired (the journey saves the brief through the Brief tab and drafts with the MG-375 full-song workflow)",
        "MG-451 plan card does not open the plan editor (both are composer tabs)",
        "MG-454 approval inbox does not use RunPolicyService::stage (the inbox constructs; the draft approval goes through the document)",
        "Composer panels are AI composer tabs, not separate View-menu commands",
        "Provider ingestion does not yet record the MG-455 rationale or link audit rows to candidates (lead note); not exercised"};
    QVERIFY(QDir().mkpath(QString(MG_ARTIFACT_DIR) + "/composer-journey"));
    QFile f(QString(MG_ARTIFACT_DIR) + "/composer-journey/report.json");
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write(QJsonDocument(out).toJson());
    f.close();
    QCOMPARE(steps.size(), 6);
    qInfo("composer journey: 6/6 steps; fingerprint identical across close/reopen; 0 requests; real API and listening owner-pending");
}

QTEST_MAIN(TestComposerJourney)
#include "test_composer_journey.moc"
