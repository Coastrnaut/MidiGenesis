// MG-4053: a detached plan stays detached after a kept candidate is applied. The person's way, offscreen, no provider and no
// network: a song workspace in a temporary folder, the composer workbench loads a plan (attached), a kept candidate is
// applied from the studio's kept candidates list, and the workbench is read. Planted fault (the MG-4053 plant, scratch
// patch): the applied version keeps the plan text, so the workbench offers the old plan's proposals and these slots fail.
#include "mg_test_main.h"
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>

#include <algorithm>
#include <memory>
#include <string>

#include "candidate_flow_panel.h"
#include "composer_workbench.h"
#include "document.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Plan detach studio\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

bool hasMirror(const Composition& c) { return c.metadata.count(orch::wb::kPlanMetadataKey) != 0; }

// The studio's view of one song: the document on a workspace, the workbench and the kept candidates list.
struct Studio {
    QTemporaryDir dir;
    StudioDocument doc;
    std::unique_ptr<ComposerWorkbench> bench;
    std::unique_ptr<CandidateFlowPanel> kept;
    std::string lastRefusal;  // why keepCandidate kept nothing

    bool open() {
        if (!dir.isValid() || !doc.attachWorkspace(dir.filePath("song")).ok()) return false;
        bench = std::make_unique<ComposerWorkbench>(&doc, nullptr);
        if (!bench->loadPlanText(QString::fromUtf8(kPlan), 5)) return false;
        kept = std::make_unique<CandidateFlowPanel>(*doc.workspaceService(), "main");
        // The studio shell follows the stored song after the list applies or undoes (studio_shell.cpp followStoredSong).
        QObject::connect(kept.get(), &CandidateFlowPanel::songChanged, &doc, [this] { (void)doc.followCommittedHead(); });
        return true;
    }
    ws::Snapshot head() { return doc.workspaceService()->snapshot("main").value(); }

    // A candidate over the first track with notes: every note moved by `semitones` (0 = the same music).
    QString keepCandidate(int semitones) {
        const auto h = head();
        const Composition& base = h.envelope.score;
        auto t = std::find_if(base.tracks.begin(), base.tracks.end(), [](const Track& x) { return !x.notes.empty(); });
        if (t == base.tracks.end()) return {};
        Composition r = base;
        auto& notes = r.tracks[static_cast<std::size_t>(t - base.tracks.begin())].notes;
        Tick end = 0;
        for (auto& n : notes) {
            n.pitch += semitones;
            end = std::max<Tick>(end, n.start + 1);
        }
        edit::RegenScope s;
        s.tracks = {t->id};
        s.begin = 0;
        s.end = end;
        auto p = edit::makeScopedProposal(base, h.token.str(), r, s);
        if (!p.ok()) {
            lastRefusal = p.error().code;
            return {};
        }
        edit::CandidateDetails d;
        d.tool = "variant.use";
        auto id = kept->flow()->keep(p.value(), d, orch::CandidateSource::Variant);
        if (!id.ok()) {
            lastRefusal = id.error().code;
            return {};
        }
        if (!kept->refresh()) return {};
        return QString::fromStdString(id.value());
    }
    // Apply from the kept candidates list: the preview first, then the person's confirmation.
    bool apply(const QString& id) {
        for (int row = 0; row < kept->rowCount(); ++row)
            if (kept->idAt(row) == id) {
                kept->selectRow(row);
                return kept->requestApply() && kept->confirmApply();
            }
        return false;
    }
};
}  // namespace

class TestMg4053ApplyDetachesPlan : public QObject {
    Q_OBJECT
private slots:
    // AC-1 (US1 AC1-AC3): the apply detaches the plan in the workbench; another edit stays detached; only loading the
    // plan again attaches it.
    void applyDetachesPlan() {
        Studio s;
        QVERIFY(s.open());
        QCOMPARE(s.doc.planStatus().state, QString("attached"));
        QVERIFY(hasMirror(s.head().envelope.score));
        const QString id = s.keepCandidate(2);
        QVERIFY(!id.isEmpty());
        QVERIFY2(s.apply(id), qPrintable(s.kept->statusText()));

        const QString reason = "candidate " + id + " applied";
        QCOMPARE(s.doc.planStatus().state, QString("detached"));
        QCOMPARE(s.doc.planStatus().detachReason, reason);
        QVERIFY2(!hasMirror(s.head().envelope.score), "the applied version still carries the plan text");
        QVERIFY(!hasMirror(s.doc.comp()));
        QVERIFY2(s.bench->statusText().contains("The plan is detached") && s.bench->statusText().contains(reason),
                 qPrintable(s.bench->statusText()));
        QVERIFY(!s.bench->generateProposals());
        QVERIFY(s.bench->proposals().empty());
        QCOMPARE(s.bench->lastError(), QString("workbench.plan_detached"));

        // Another edit: a second applied candidate, then a hand edit in the studio; still detached with the first reason.
        const QString second = s.keepCandidate(1);
        QVERIFY(!second.isEmpty());
        QVERIFY2(s.apply(second), qPrintable(s.kept->statusText()));
        Composition hand = s.doc.comp();
        for (auto& t : hand.tracks)
            if (!t.notes.empty()) {
                t.notes.front().velocity = t.notes.front().velocity == 127 ? 100 : t.notes.front().velocity + 1;
                break;
            }
        s.doc.setComposition(hand, "hand edit");
        QVERIFY(!s.doc.revisionToken().isEmpty());  // stores the pending edit
        QCOMPARE(QString::fromStdString(s.head().envelope.detachReason), reason);
        QVERIFY(s.head().envelope.planState == ws::PlanState::Detached);
        QVERIFY(!hasMirror(s.head().envelope.score));
        QVERIFY(!s.bench->generateProposals());

        // Explicit attach: loading the plan again.
        QVERIFY(s.bench->loadPlanText(QString::fromUtf8(kPlan), 5));
        QCOMPARE(s.doc.planStatus().state, QString("attached"));
        QVERIFY(hasMirror(s.head().envelope.score));
        QVERIFY(s.bench->generateProposals());
    }

    // Clarified rule: the same music keeps the plan attached, as a studio edit does. A candidate that leaves every note
    // as it was is never kept (candidate.unchanged: there is nothing to apply), so the same music reaches the song only
    // through the person's own edit, here a lock: the plan stays attached with its text and proposals still work.
    void sameMusicStaysAttached() {
        Studio s;
        QVERIFY(s.open());
        QVERIFY(s.keepCandidate(0).isEmpty());
        QCOMPARE(QString::fromStdString(s.lastRefusal), QString("candidate.unchanged"));
        const std::string before = s.head().revision.envelopeHash;
        QString why;
        QVERIFY2(s.doc.apply(QStringLiteral("Lock the first note"),
                             [](Composition& c) {
                                 for (auto& t : c.tracks)
                                     if (!t.notes.empty()) {
                                         t.notes.front().locked = true;
                                         return okStatus();
                                     }
                                 return okStatus();
                             },
                             &why),
                 qPrintable(why));
        QVERIFY(s.doc.flushAutosave(&why));
        QVERIFY(s.head().revision.envelopeHash != before);  // a version was stored
        QCOMPARE(s.doc.planStatus().state, QString("attached"));
        QVERIFY(hasMirror(s.head().envelope.score));
        QVERIFY(s.bench->generateProposals());
    }

    // AC-2 (US2): Undo brings the attached plan back, from the kept candidates list and from the studio's Undo; Redo
    // brings the detached version back.
    void undoBringsPlanBack() {
        {
            Studio s;
            QVERIFY(s.open());
            const std::string before = s.head().revision.envelopeHash;
            const QString id = s.keepCandidate(2);
            QVERIFY(s.apply(id));
            QCOMPARE(s.doc.planStatus().state, QString("detached"));
            for (int row = 0; row < s.kept->rowCount(); ++row)
                if (s.kept->idAt(row) == id) s.kept->selectRow(row);
            QVERIFY2(s.kept->undoSelected(), qPrintable(s.kept->statusText()));
            QCOMPARE(QString::fromStdString(s.head().revision.envelopeHash), QString::fromStdString(before));
            QCOMPARE(s.doc.planStatus().state, QString("attached"));
            QVERIFY(hasMirror(s.doc.comp()));
            QVERIFY(!s.bench->statusText().contains("detached"));
            QVERIFY(!s.bench->planView()->toPlainText().isEmpty());
            QVERIFY(s.bench->generateProposals());
        }
        {
            Studio s;
            QVERIFY(s.open());
            const std::string before = s.head().revision.envelopeHash;
            QVERIFY(s.apply(s.keepCandidate(2)));
            const std::string applied = s.head().revision.envelopeHash;
            s.doc.undo();
            QVERIFY(!s.doc.revisionToken().isEmpty());
            QCOMPARE(QString::fromStdString(s.head().revision.envelopeHash), QString::fromStdString(before));
            QCOMPARE(s.doc.planStatus().state, QString("attached"));
            QVERIFY(s.bench->generateProposals());
            s.doc.redo();
            QVERIFY(!s.doc.revisionToken().isEmpty());
            QCOMPARE(QString::fromStdString(s.head().revision.envelopeHash), QString::fromStdString(applied));
            QCOMPARE(s.doc.planStatus().state, QString("detached"));
            QVERIFY(!hasMirror(s.doc.comp()));
            QVERIFY(!s.bench->generateProposals());
        }
    }
};

MG_QTEST_MAIN(test_mg4053_apply_detaches_plan, TestMg4053ApplyDetachesPlan)
#include "test_mg4053_apply_detaches_plan.moc"
