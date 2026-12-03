// MG-505 revision request panel (offscreen): spoken names; a typed offline edit saved and applied by keyboard creates a
// new candidate while the original stays byte-identical; the payload preview includes the annotation note only when
// ticked; a provider request with a scripted sender (no provider contacted) and consent stores a mock-labelled child;
// declined consent sends nothing; without a sender the provider route is refused before anything is saved.
#include "mg_test_main.h"
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "revision_request_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestRevisionRequestPanel : public QObject {
    Q_OBJECT
private slots:
    void reviseByKeyboard() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "revise", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        const auto before = loadCandidate(song, parent.recordHash).take();
        QVERIFY(saveCandidateAnnotation(song, ids, parent.recordHash, {"PANEL-NOTE warmer", false, {}}, TaskActor::user(), ws::UtcTime{1}).ok());

        RevisionRequestPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        // Typed edit, offline.
        panel.setBars(1, 1);
        panel.setTracks({"Bass"});
        panel.setOfflineEdit(NativeCorrectionKind::Velocity, -10);
        auto* text = panel.findChild<QLineEdit*>("revisionRequestText");
        text->setFocus();
        QTest::keyClicks(text, "softer in bar 1");
        auto* submit = panel.findChild<QPushButton*>("revisionRequestSubmit");
        submit->setFocus();
        QTest::keyClick(submit, Qt::Key_Space);
        QVERIFY2(!panel.lastChild().isEmpty(), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("unchanged"));
        const auto after = loadCandidate(song, parent.recordHash).take();
        QVERIFY(after.record == before.record && after.patch == before.patch);
        QCOMPARE(listCandidates(song, parent.record.task).take().size(), std::size_t(2));

        // Preview: the note only when ticked.
        panel.setProvider("pp_00000000000000a1", "scripted-mock", true);
        panel.setText("make it lead into bar 2");
        QVERIFY(!panel.previewText().contains("PANEL-NOTE"));
        panel.setInclude(true, false);
        QVERIFY(panel.previewText().contains("PANEL-NOTE"));
        panel.setInclude(false, false);

        // No sender: refused before saving.
        const auto requestsBefore = revisionRequests(song, parent.record.task).take().size();
        QVERIFY(!panel.submit());
        QVERIFY(panel.statusText().contains("no provider"));
        QCOMPARE(revisionRequests(song, parent.record.task).take().size(), requestsBefore);

        // Scripted sender; consent declined -> nothing sent.
        int sent = 0;
        const StableId note = after.envelope.score.tracks[0].notes[0].id;
        panel.setSender([&](const RevisionDispatch& d) -> Result<RevisionReply> {
            ++sent;
            NotePatch p;
            p.modify = {NoteModify{note, std::nullopt, std::nullopt, std::nullopt, 70}};
            (void)d;
            return RevisionReply{roleResultDocument("quieter root", {}, p), 1, std::nullopt};
        });
        panel.setConsentCheck([](const QString&, const QString&) { return false; });
        QVERIFY(!panel.submit());
        QCOMPARE(sent, 0);
        QVERIFY(panel.statusText().contains("nothing was sent"));
        // Consent given -> one send on a worker thread, then a mock-labelled child stored back on this thread.
        panel.setConsentCheck([](const QString& profile, const QString& payload) { return profile == "pp_00000000000000a1" && !payload.isEmpty(); });
        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(panel.busy());
        QVERIFY(finished.wait(10000));
        QCOMPARE(finished.takeFirst().at(0).toBool(), true);
        QVERIFY(!panel.busy());
        QCOMPARE(sent, 1);
        auto child = loadCandidate(song, panel.lastChild().toStdString()).take();
        QVERIFY(child.record.provenance.mock && child.record.provenance.providerProfile == "pp_00000000000000a1");
        QVERIFY(panel.requestLines().size() >= 3);

        // Resend of an uncertain request (a send recorded without an outcome): declined acknowledgement sends nothing;
        // accepted sends exactly once more.
        RevisionRequestSpec spec;
        spec.parent = parent.recordHash;
        spec.text = "another try";
        spec.fromBar = 1;
        spec.toBar = 1;
        spec.tracks = {"Bass"};
        spec.route = RevisionRoute::Provider;
        spec.providerProfile = "pp_00000000000000a1";
        spec.model = "scripted-mock";
        spec.mock = true;
        auto saved = saveRevisionRequest(song, ids, spec, TaskActor::user(), ws::UtcTime{2}).take();
        QVERIFY(beginRevisionDispatch(song, ids, saved.id, true, false, TaskActor::user(), ws::UtcTime{3}).ok());
        QCOMPARE(loadRevisionRequest(song, saved.id).take().state, RevisionState::Uncertain);
        panel.setChargeAcknowledgement([](const QString& q) { return !q.contains("charged"); });
        QVERIFY(!panel.resend(QString::fromStdString(saved.id)));
        QCOMPARE(sent, 1);
        panel.setChargeAcknowledgement([](const QString& q) { return q.contains("charged"); });
        QVERIFY(panel.resend(QString::fromStdString(saved.id)));
        QVERIFY(finished.wait(10000));
        QCOMPARE(sent, 2);
        QCOMPARE(loadRevisionRequest(song, saved.id).take().dispatches, 2);
        QVERIFY(store.read().take()->attemptsForSession(sid).take().empty());
    }
};

MG_QTEST_MAIN(test_revision_request_panel, TestRevisionRequestPanel)
#include "test_revision_request_panel.moc"
