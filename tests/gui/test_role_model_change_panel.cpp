// MG-3945 role model change in the revision request panel (offscreen): the "Role model change" area holds the core's
// MG-2515 line when the request goes to another profile, model or mock flag than the one that made the candidate, and is
// empty for the same side and the offline route; a send whose line was not on screen when it was asked for is refused
// once (nothing saved, no consent question, no sender call), and the next send goes on; a resend is gated on the saved
// request's own side. Scripted senders only; no provider is contacted.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/revision_request.h"
#include "midigenesis/orchestration/role_model_change.h"
#include "revision_request_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

namespace {
const char* const kProfile = "pp_00000000000000a1";

// One stored candidate of role `bass@s01`'s task, made by the fixture's side ("offline", "scripted-fixture", mock).
std::string seedCandidate(ws::WorkspaceService& song, ws::MemoryWorkspaceStore& store, ws::IdGenerator& ids) {
    auto person = ws::DocumentBridge::attach(song).take();
    if (!person.edit(mgtest::modeSong(), "seed").ok()) return {};
    SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    auto c = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43);
    return c.ok() ? c.value().recordHash : std::string();
}

QString expectedLine(const std::string& role, const std::string& model) {
    auto c = roleModelChange(role, ModelSide{"offline", "scripted-fixture", true}, ModelSide{kProfile, model, true});
    return c ? QString::fromStdString(c->text) : QString();
}

QString gateStatus(const std::string& role) {
    return QStringLiteral("Not sent yet: the model for role %1 changed. Check the line above, then send again.").arg(QString::fromStdString(role));
}

RevisionRequestPanel::Sender countingSender(int& sent, const StableId& note) {
    return [&sent, note](const RevisionDispatch&) -> Result<RevisionReply> {
        ++sent;
        NotePatch p;
        p.modify = {NoteModify{note, std::nullopt, std::nullopt, std::nullopt, 70}};
        return RevisionReply{roleResultDocument("quieter root", {}, p), 1, std::nullopt};
    };
}
}  // namespace

class TestRoleModelChangePanel : public QObject {
    Q_OBJECT
private slots:
    void areaNamesTheChange() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "change", ids).take();
        const auto parent = seedCandidate(song, store, ids);
        QVERIFY(!parent.empty());
        const auto role = loadCandidate(song, parent).take().record.provenance.role;

        RevisionRequestPanel panel(song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setCandidate(QString::fromStdString(parent)));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.modelChangeText().isEmpty());

        // Another model: the core's line, naming the role, the old and the new model.
        panel.setProvider(kProfile, "other-model", true);
        panel.setText("lead into bar 2");
        panel.previewText();
        const QString line = expectedLine(role, "other-model");
        QVERIFY(!line.isEmpty());
        QCOMPARE(panel.modelChangeText(), line);
        QVERIFY(line.contains(QString::fromStdString(role)));
        QVERIFY(line.contains("scripted-fixture"));
        QVERIFY(line.contains("other-model"));

        // The same side that made the candidate: no line.
        panel.setProvider("offline", "scripted-fixture", true);
        panel.previewText();
        QVERIFY(panel.modelChangeText().isEmpty());

        // The offline route: no line.
        panel.setProvider(kProfile, "other-model", true);
        panel.previewText();
        QVERIFY(!panel.modelChangeText().isEmpty());
        panel.setOfflineEdit(NativeCorrectionKind::Velocity, -10);
        panel.previewText();
        QVERIFY(panel.modelChangeText().isEmpty());
    }

    void unseenChangeSendsNothing() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "unseen", ids).take();
        const auto parent = seedCandidate(song, store, ids);
        QVERIFY(!parent.empty());
        const auto cand = loadCandidate(song, parent).take();
        const auto role = cand.record.provenance.role;

        RevisionRequestPanel panel(song);
        QVERIFY(panel.setCandidate(QString::fromStdString(parent)));
        int sent = 0, asked = 0;
        panel.setSender(countingSender(sent, cand.envelope.score.tracks[0].notes[0].id));
        panel.setConsentCheck([&](const QString&, const QString&) {
            ++asked;
            return true;
        });
        panel.setBars(1, 1);
        panel.setTracks({"Bass"});
        panel.setText("lead into bar 2");
        panel.setProvider(kProfile, "other-model", true);  // no preview refresh: the line is not on screen

        const auto requestsBefore = revisionRequests(song, cand.record.task).take().size();
        QVERIFY(!panel.submit());
        QCOMPARE(sent, 0);
        QCOMPARE(asked, 0);
        QCOMPARE(revisionRequests(song, cand.record.task).take().size(), requestsBefore);
        QCOMPARE(panel.modelChangeText(), expectedLine(role, "other-model"));
        QCOMPARE(panel.statusText(), gateStatus(role));

        // A later change of model, again without a refresh: refused again with the new line.
        panel.setProvider(kProfile, "next-model", true);
        QVERIFY(!panel.submit());
        QCOMPARE(sent, 0);
        QCOMPARE(panel.modelChangeText(), expectedLine(role, "next-model"));

        // The line is on screen now: the next send goes on, exactly once.
        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(finished.wait(10000));
        QCOMPARE(sent, 1);
        QCOMPARE(asked, 1);
        QCOMPARE(revisionRequests(song, cand.record.task).take().size(), requestsBefore + 1);
    }

    void resendOfAnotherModelIsGated() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "resend", ids).take();
        const auto parent = seedCandidate(song, store, ids);
        QVERIFY(!parent.empty());
        const auto cand = loadCandidate(song, parent).take();
        const auto role = cand.record.provenance.role;

        RevisionRequestSpec spec;
        spec.parent = parent;
        spec.text = "another try";
        spec.fromBar = 1;
        spec.toBar = 1;
        spec.tracks = {"Bass"};
        spec.route = RevisionRoute::Provider;
        spec.providerProfile = kProfile;
        spec.model = "third-model";
        spec.mock = true;
        auto saved = saveRevisionRequest(song, ids, spec, TaskActor::user(), ws::UtcTime{2});
        QVERIFY(saved.ok());
        const QString id = QString::fromStdString(saved.value().id);

        RevisionRequestPanel panel(song);
        QVERIFY(panel.setCandidate(QString::fromStdString(parent)));
        int sent = 0;
        panel.setSender(countingSender(sent, cand.envelope.score.tracks[0].notes[0].id));
        panel.setConsentCheck([](const QString&, const QString&) { return true; });
        // The panel shows the line for its own (other) model; the saved request goes to a third one.
        panel.setProvider(kProfile, "other-model", true);
        panel.setText("lead into bar 2");
        panel.previewText();
        QCOMPARE(panel.modelChangeText(), expectedLine(role, "other-model"));

        QVERIFY(!panel.resend(id));
        QCOMPARE(sent, 0);
        QCOMPARE(panel.modelChangeText(), expectedLine(role, "third-model"));
        QCOMPARE(panel.statusText(), gateStatus(role));
        QCOMPARE(loadRevisionRequest(song, id.toStdString()).take().dispatches, 0);

        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        QVERIFY2(panel.resend(id), qPrintable(panel.statusText()));
        QVERIFY(finished.wait(10000));
        QCOMPARE(sent, 1);
        QCOMPARE(loadRevisionRequest(song, id.toStdString()).take().dispatches, 1);
    }
};

MG_QTEST_MAIN(test_role_model_change_panel, TestRoleModelChangePanel)
#include "test_role_model_change_panel.moc"
