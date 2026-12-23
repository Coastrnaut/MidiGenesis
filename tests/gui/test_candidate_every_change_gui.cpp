// MG-4132 (offscreen): the studio's Kept candidates tab (CandidateFlowPanel) never drops a later change on Undo. A
// candidate is applied, then the tempo, a controller, an articulation, a section or a lock is changed (one case each),
// and Undo is refused with candidate.stale naming that change; the song keeps it. Without a later change Undo restores
// the version before Apply (AC-2). A second candidate kept before a tempo change is refused on Apply with the same words
// (AC-3). Synthetic song, memory workspace, no provider.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include <optional>
#include <string>

#include "candidate_flow_panel.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    c.title = "every change";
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
    Section s;
    s.label = "A";
    s.type = "verse";
    s.startBar = 0;
    s.bars = 4;
    c.sections = {s};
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

bool commitScore(ws::WorkspaceService& svc, const Composition& score, ws::ChangeKind kind = ws::ChangeKind::ManualEdit) {
    auto head = svc.snapshot("main").value();
    auto env = ws::applyManualEdit(head.envelope, score, "later edit");
    if (!env.ok()) return false;
    ws::ChangeRequest req{"main", head.token.str(), env.value(), kind, "later edit", "song", {}};
    return svc.commit(req, ws::Actor::user()).ok();
}

std::string headRevision(ws::WorkspaceService& svc) { return svc.snapshot("main").value().revision.id.str(); }

struct Later {
    const char* name;
    void (*change)(Composition&);
    const char* words;
};

const Later kLater[] = {
    {"tempo", [](Composition& c) { c.timeMap.setTempo(0, 96); }, "tempo or metre"},
    {"controller", [](Composition& c) { c.tracks[0].controls.push_back({0, ControlType::ControlChange, 64, 127}); }, "controllers"},
    {"articulation", [](Composition& c) { c.tracks[0].notes[0].articulation = Articulation::Staccato; }, "articulation"},
    {"section", [](Composition& c) { c.sections[0].bars = 8; }, "sections"},
    {"lock", [](Composition& c) { c.tracks[0].locked = true; }, "locks"},
};

struct Workspace {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Workspace() {
        svc.emplace(ws::WorkspaceService::create(store, "every-change").take());
        auto head = svc->snapshot("main").value();
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
        (void)svc->commit(req, ws::Actor::user());
    }
};
}  // namespace

class TestCandidateEveryChangeGui : public QObject {
    Q_OBJECT
private slots:
    void undoRefusedForEveryLaterChange() {  // AC-1, AC-5 (the Kept candidates tab)
        for (const auto& k : kLater) {
            Workspace w;
            auto& svc = *w.svc;
            CandidateFlowPanel panel(svc, "main");
            panel.show();
            QVERIFY(QTest::qWaitForWindowExposed(&panel));
            edit::CandidateDetails d;
            d.tool = "ai.verb.section_edit";
            QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
            QVERIFY(panel.refresh());
            panel.selectRow(0);
            QVERIFY(panel.requestApply());
            QVERIFY(panel.confirmApply());
            Composition later = svc.snapshot("main").value().envelope.score;
            k.change(later);
            // a lock is changed through the lock path (the service refuses lock changes in a manual edit)
            const auto kind = std::string(k.name) == "lock" ? ws::ChangeKind::LockChange : ws::ChangeKind::ManualEdit;
            QVERIFY2(commitScore(svc, later, kind), k.name);
            const std::string kept = headRevision(svc);
            QSignalSpy changed(&panel, &CandidateFlowPanel::songChanged);
            panel.selectRow(0);
            QVERIFY2(!panel.undoSelected(), k.name);
            const QString status = panel.statusText();
            QVERIFY2(status.contains("Refused (candidate.stale)") && status.contains(QString::fromUtf8(k.words)) &&
                         status.contains("nothing was changed"),
                     qPrintable(QString::fromUtf8(k.name) + ": " + status));
            QCOMPARE(headRevision(svc), kept);  // nothing lost: the later change is still the head
            QCOMPARE(changed.count(), 0);
            QVERIFY(panel.rowText(0).contains("approved"));
        }
    }
    void undoWithoutLaterChange() {  // AC-2
        Workspace w;
        auto& svc = *w.svc;
        const std::string base = edit::canonicalEventHash(svc.snapshot("main").value().envelope.score);
        const auto before = svc.snapshot("main").value().envelope.score;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(panel.confirmApply());
        panel.selectRow(0);
        QVERIFY2(panel.undoSelected(), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("Apply undone"));
        QVERIFY(edit::songChanges(before, svc.snapshot("main").value().envelope.score).empty());
        QCOMPARE(edit::canonicalEventHash(svc.snapshot("main").value().envelope.score), base);
    }
    void applyUsesTheSameRule() {  // AC-3
        Workspace w;
        auto& svc = *w.svc;
        CandidateFlowPanel panel(svc, "main");
        edit::CandidateDetails d;
        d.tool = "ai.verb.section_edit";
        QVERIFY(panel.flow()->keep(proposal(svc, 2), d, orch::CandidateSource::AiVerb).ok());
        Composition later = svc.snapshot("main").value().envelope.score;
        later.timeMap.setTempo(0, 96);
        QVERIFY(commitScore(svc, later));
        const std::string kept = headRevision(svc);
        QVERIFY(panel.refresh());
        panel.selectRow(0);
        QVERIFY(panel.requestApply());
        QVERIFY(!panel.confirmApply());
        QVERIFY2(panel.statusText().contains("Refused (candidate.stale)") && panel.statusText().contains("tempo or metre"),
                 qPrintable(panel.statusText()));
        QCOMPARE(headRevision(svc), kept);
    }
};

MG_QTEST_MAIN(test_candidate_every_change_gui, TestCandidateEveryChangeGui)
#include "test_candidate_every_change_gui.moc"
