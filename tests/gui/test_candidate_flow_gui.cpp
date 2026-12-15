// MG-3590 studio candidate list (offscreen): kept candidates appear with source, tool, scope and state in words; Apply
// shows the changes first and the song changes only on the person's confirmation; a second candidate on the same base is
// then stale; Undo restores the base hash; Discard of an approved candidate is refused; a kept candidate survives a new
// panel (reopen) without being applied. Synthetic song, no provider.
#include "mg_test_main.h"
#include <QtTest>

#include <optional>

#include "accessible_naming.h"
#include "candidate_flow_panel.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/service.h"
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
};

MG_QTEST_MAIN(test_candidate_flow_gui, TestCandidateFlowGui)
#include "test_candidate_flow_gui.moc"
