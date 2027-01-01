// MG-3590 studio candidate list (offscreen): kept candidates appear with source, tool, scope and state in words; Apply
// shows the changes first and the song changes only on the person's confirmation; a second candidate on the same base is
// then stale; Undo restores the base hash; Discard of an approved candidate is refused; a kept candidate survives a new
// panel (reopen) without being applied. MG-3590 T009: Use variant on an attached document keeps one candidate (tool
// variant.use, source variant) and takes only the notes of the parts it changed; a hand edit after the variations were
// made gives variant.stale, keeps nothing and applies nothing. T016 (FR-004): a portable archive of a SQLite workspace
// carries the mg.candidate/2 records; the imported workspace lists the same ids and records, none applied. Synthetic
// song, no provider.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <optional>
#include <utility>
#include <vector>
#include <QDir>
#include <QTemporaryDir>

#include "accessible_naming.h"
#include "candidate_flow_panel.h"
#include "document.h"
#include "panels.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    c.title = "flow gui";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (int beat = 0; beat < 16; ++beat) {
        Note n;
        n.id = c.allocateId();
        n.start = beat * 480;
        n.duration = 400;
        n.pitch = 64 + beat % 5;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks = {lead};
    return c;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    return edit::makeScopedProposal(base, head.token.str(), r, s).value();
}

std::string headHash(ws::WorkspaceService& svc) { return edit::canonicalEventHash(svc.snapshot("main").value().envelope.score); }
}  // namespace

class TestCandidateFlowGui : public QObject {
    Q_OBJECT
private slots:
    void listApplyUndo() {
        ws::MemoryWorkspaceStore store;
        auto svc = ws::WorkspaceService::create(store, "flow").take();
        auto head = svc.snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        QVERIFY(svc.commit(req, ws::Actor::user()).ok());
        const std::string base = headHash(svc);

        CandidateFlowPanel panel(svc, "main");
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QCOMPARE(panel.rowCount(), 0);
        QVERIFY(panel.statusText().contains("No candidates"));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        auto a = panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb);
        auto b = panel.flow()->keep(proposal(svc, 3), d, orch::CandidateSource::Variant);
        QVERIFY(a.ok() && b.ok());
        QVERIFY(panel.refresh());
        QCOMPARE(panel.rowCount(), 2);
        QVERIFY(panel.rowText(0).contains("ai_verb") && panel.rowText(0).contains("ai.verb.section_edit") && panel.rowText(0).contains("open"));

        // reopen: a new panel lists the same ids, none applied
        {
            CandidateFlowPanel again(svc, "main");
            QCOMPARE(again.rowCount(), 2);
            QCOMPARE(again.idAt(0), QString::fromStdString(a.value()));
            QCOMPARE(headHash(svc), base);
        }

        // Apply shows the changes first; nothing changes before the confirmation
        QSignalSpy changed(&panel, &CandidateFlowPanel::songChanged);
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(panel.previewText().contains("Lead: 4 notes added, 4 removed"));
        QVERIFY(panel.previewText().contains("Nothing changes until you confirm"));
        QCOMPARE(headHash(svc), base);
        QVERIFY(panel.confirmApply());
        QCOMPARE(changed.count(), 1);
        QVERIFY(headHash(svc) != base);
        QVERIFY(panel.rowText(0).contains("approved"));

        // the sibling made on the same base is stale now
        panel.selectRow(1);
        QVERIFY(panel.requestApply());
        QVERIFY(!panel.confirmApply());
        QVERIFY2(panel.statusText().contains("candidate."), qPrintable(panel.statusText()));

        // discard of the approved one is refused; undo restores the base
        panel.selectRow(0);
        QVERIFY(!panel.discardSelected());
        QVERIFY(panel.statusText().contains("Refused"));
        panel.selectRow(0);
        QVERIFY(panel.undoSelected());
        QCOMPARE(headHash(svc), base);
    }
    void useVariantKeepsOneCandidate() {  // T009
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        doc.setComposition(song(), "song");
        QVERIFY(!doc.revisionToken().isEmpty());  // stores the pending edit
        ws::WorkspaceService* svc = doc.workspaceService();
        QVERIFY(svc);
        const std::string branch = doc.activeBranch().toStdString();
        const std::string base = edit::canonicalEventHash(doc.comp());

        evo::Candidate v;
        v.id = "c1-0";
        v.seed = 11;
        v.comp = doc.comp();
        for (auto& n : v.comp.tracks[0].notes)
            if (n.start >= 1920 && n.start < 3840) n.pitch += 2;
        v.comp.metadata["lineage"] = "c0-0 | mutate";  // not a note: never taken
        VariationBrowser browser(&doc);
        browser.setCandidates({v});
        auto used = browser.useCandidate(0);
        QVERIFY2(used.ok(), used.ok() ? "" : used.error().message.c_str());
        QVERIFY(edit::canonicalEventHash(doc.comp()) != base);
        const auto pitches = [](const Composition& c) {
            std::vector<std::pair<long long, int>> out;
            for (const auto& n : c.tracks[0].notes) out.emplace_back(static_cast<long long>(n.start), n.pitch);
            std::sort(out.begin(), out.end());
            return out;
        };
        QVERIFY(pitches(doc.comp()) == pitches(v.comp));  // the variant's changed notes (bar 2) were taken
        QCOMPARE(doc.comp().metadata.count("lineage"), std::size_t(0));
        auto flow = orch::CandidateFlow::open(*svc, branch);
        QVERIFY(flow.ok());
        auto kept = flow.value().list();
        QCOMPARE(kept.size(), std::size_t(1));
        QCOMPARE(QString::fromStdString(kept[0].record.details.tool), QString("variant.use"));
        QVERIFY(kept[0].source == orch::CandidateSource::Variant);
        QVERIFY(kept[0].state == orch::CandidateState::Approved);
        QCOMPARE(kept[0].record.resultHash, edit::canonicalEventHash(doc.comp()));
        QVERIFY(svc->snapshot(branch).value().revision.reason.find("[candidate " + kept[0].record.id + "]") != std::string::npos);
        doc.undo();
        QCOMPARE(edit::canonicalEventHash(doc.comp()), base);  // the step stays undoable

        // a hand edit after the variations were made: variant.stale, nothing kept, nothing applied
        browser.setCandidates({v});
        // MG-4931 US1 scenario 4 ("Given ... a waiting edit"): the edit waits for the autosave pause, as in the studio window; with the
        // default pause 0 it would be stored at once and nothing would wait.
        QVERIFY(doc.setAutosaveOptions({2000, 10000}).ok());
        QVERIFY(doc.apply("hand edit", [](Composition& c) {
            auto& vel = c.tracks[0].notes.front().velocity;
            vel = vel == 33 ? 34 : 33;
            return okStatus();
        }));
        const std::string edited = edit::canonicalEventHash(doc.comp());
        auto stale = browser.useCandidate(0);
        QVERIFY(!stale.ok());
        QCOMPARE(QString::fromStdString(stale.error().code), QString("variant.stale"));
        // MG-4931: the edit became a version just now, so the text does not say that nothing was changed; the next time nothing was stored.
        QCOMPARE(browser.statusText(), QString("the song changed after these variations were made. Your latest edits stay saved as a version. "
                                               "Make variations again."));
        QVERIFY(!browser.useCandidate(0).ok());
        QCOMPARE(browser.statusText(), QString("the song changed after these variations were made; nothing was changed. Make variations again."));
        QCOMPARE(edit::canonicalEventHash(doc.comp()), edited);
        QCOMPARE(orch::CandidateFlow::open(*svc, branch).value().list().size(), std::size_t(1));
    }
    void archiveKeepsCandidates() {  // T016
        QTemporaryDir d;
        const auto at = [&](const char* rel) { return d.filePath(rel).toStdString(); };
        QVERIFY(QDir().mkpath(d.filePath("song")));
        auto opened = ws::SqliteWorkspaceStore::open(at("song/song.db"));
        QVERIFY(opened.ok());
        auto store = std::move(opened).take();
        std::string id, resultHash, base;
        {
            auto svc = ws::WorkspaceService::create(*store, "flow").take();
            auto head = svc.snapshot("main").value();
            ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
            QVERIFY(svc.commit(req, ws::Actor::user()).ok());
            base = headHash(svc);
            auto flow = orch::CandidateFlow::open(svc, "main").take();
            edit::CandidateDetails det;
            det.tool = "generator.apply";
            det.seed = 5;
            auto kept = flow.keep(proposal(svc, 2), det, orch::CandidateSource::Tool);
            QVERIFY(kept.ok());
            id = kept.value();
            resultHash = flow.find(id)->record.resultHash;
        }
        ws::ArchiveRequest a;
        a.target = at("out.mgarchive");
        a.renders = false;
        auto exported = ws::exportArchive(*store, a, ws::sqliteStoreOpener());
        QVERIFY2(exported.ok(), exported.ok() ? "" : exported.error().message.c_str());
        auto imported = ws::importArchiveAsNewWorkspace(a.target, at("imported"), "song.db", ws::sqliteStoreOpener());
        QVERIFY2(imported.ok(), imported.ok() ? "" : imported.error().message.c_str());
        auto again = ws::SqliteWorkspaceStore::open(at("imported/song.db"));
        QVERIFY(again.ok());
        auto store2 = std::move(again).take();
        auto svc2 = ws::WorkspaceService::open(*store2).take();
        auto flow2 = orch::CandidateFlow::open(svc2, "main");
        QVERIFY(flow2.ok());
        const auto listed = flow2.value().list();
        QCOMPARE(listed.size(), std::size_t(1));
        QCOMPARE(listed[0].record.id, id);
        QCOMPARE(listed[0].record.resultHash, resultHash);
        QVERIFY(listed[0].state == orch::CandidateState::Open);
        QCOMPARE(headHash(svc2), base);  // nothing applied on import or reopen
    }
};

MG_QTEST_MAIN(test_candidate_flow_gui, TestCandidateFlowGui)
#include "test_candidate_flow_gui.moc"
