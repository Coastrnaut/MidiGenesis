// MG-505 revision request panel (offscreen): spoken names; a typed offline edit saved and applied by keyboard creates a
// new candidate while the original stays byte-identical; the payload preview includes the annotation note only when
// ticked; a provider request with a scripted sender (no provider contacted) and consent stores a mock-labelled child;
// declined consent sends nothing; without a sender the provider route is refused before anything is saved.
// MG-5320 (FR-008): the box shows the text after the masking step, as a provider would get it, with that text's size and fingerprint.
#include "mg_test_main.h"
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QtTest>

#include "../core_standalone/session_mode_fixture.h"
#include "accessible_naming.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "revision_request_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;

class TestRevisionRequestPanel : public QObject {
    Q_OBJECT
private slots:
    void boxShowsWhatIsSent() {
        // Made-up names in place of the computer's; put back at the end of the test.
        struct Names {
            QByteArray user = qgetenv("USERNAME"), computer = qgetenv("COMPUTERNAME");
            Names() {
                qputenv("USERNAME", "Greta");
                qputenv("COMPUTERNAME", "gretas-desk");
            }
            ~Names() {
                user.isNull() ? qunsetenv("USERNAME") : qputenv("USERNAME", user);
                computer.isNull() ? qunsetenv("COMPUTERNAME") : qputenv("COMPUTERNAME", computer);
            }
        } names;
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "box", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        auto score = mgtest::modeSong();
        auto pad = score.tracks[0];
        pad.name = "Velvet Pad";
        pad.role = TrackRole::Pad;
        pad.id = score.allocateId();
        for (auto& n : pad.notes) n.id = score.allocateId();
        score.tracks.push_back(pad);
        QVERIFY(person.edit(score, "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        QVERIFY(saveCandidateAnnotation(song, ids, parent.recordHash, {"warmer\nGreta likes it", false, {}}, TaskActor::user(), ws::UtcTime{1}).ok());
        RevisionRequestPanel panel(song);
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        panel.setBars(1, 1);
        panel.setTracks({"Velvet Pad"});
        panel.setProvider("pp_00000000000000a1", "scripted-mock", true);
        panel.setInclude(true, false);

        RevisionRequestSpec spec;
        spec.parent = parent.recordHash;
        spec.fromBar = spec.toBar = 1;
        spec.tracks = {"Velvet Pad"};
        spec.includeAnnotation = true;
        spec.route = RevisionRoute::Provider;
        spec.providerProfile = "pp_00000000000000a1";
        spec.model = "scripted-mock";
        spec.mock = true;
        for (const std::string words : {"for Greta, Velvet Pad softer", "softer"}) {
            spec.text = words;
            panel.setText(QString::fromStdString(words));
            const auto unmasked = previewRevisionPayload(song, spec).take();
            // What a provider gets: the same text through the privacy layer, to a stand-in that keeps it.
            struct Keeper : ai::ModelProvider {
                std::string got;
                std::string name() const override { return "keeper"; }
                bool isMock() const override { return true; }
                ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
                ai::StructuredResponse send(const ai::StructuredRequest& r) override {
                    got = r.turns.front().text;
                    return ai::StructuredResponse{true, "{}"};
                }
            } keeper;
            ai::PrivacyPolicy policy;
            policy.personalTerms = {"Greta", "gretas-desk"};
            ai::StructuredRequest request;
            request.songTracks = ai::songTrackAliases(loadCandidate(song, parent.recordHash).take().envelope.score);
            request.turns = {{"user", unmasked.bytes, {}, {}}};
            (void)ai::PrivacyFilteredProvider(keeper, policy).send(request);
            QVERIFY(keeper.got.find("[personal] likes it") != std::string::npos);

            const QString box = panel.previewText();
            const QString sent = box.section("\n\n", -1);  // the scope lines above it are for the person and name the tracks
            QVERIFY2(!sent.contains("Greta") && !sent.contains("Velvet Pad"), qPrintable(box));
            QCOMPARE(sent, QString::fromStdString(keeper.got));
            QVERIFY2(box.contains(QString("Size %1 bytes, fingerprint %2.").arg(keeper.got.size()).arg(QString::fromStdString(sha256Hex(keeper.got)))), qPrintable(box));
        }
        // The saved fingerprint stays that of the request before masking, so an older saved request can still be sent.
        const auto saved = saveRevisionRequest(song, ids, spec, TaskActor::user(), ws::UtcTime{2}).take();
        QCOMPARE(saved.payloadHash, previewRevisionPayload(song, spec).take().hash);
        // Without the note and the user name only the track's name differs from the request's bytes.
        panel.setInclude(false, false);
        spec.includeAnnotation = false;
        const auto plain = QString::fromStdString(previewRevisionPayload(song, spec).take().bytes);
        QVERIFY(plain.contains("Velvet Pad") && !plain.contains("Greta"));
        QCOMPARE(panel.previewText().section("\n\n", -1), QString(plain).replace("Velvet Pad", "pad 1"));
    }

    void boxShowsAHarmlessRequestUnchanged() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "harmless", ids).take();
        auto person = ws::DocumentBridge::attach(song).take();
        QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
        SessionService sessions(store, ids, mgtest::StepClock{});
        const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
        auto parent = mgtest::produceCandidate(song, sessions, sid, "bass@s01", "main", 43).take();
        RevisionRequestPanel panel(song);
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        panel.setBars(1, 1);
        panel.setTracks({"Bass"});
        panel.setProvider("pp_00000000000000a1", "scripted-mock", true);
        panel.setText("softer in bar 1");
        RevisionRequestSpec spec;
        spec.parent = parent.recordHash;
        spec.text = "softer in bar 1";
        spec.fromBar = spec.toBar = 1;
        spec.tracks = {"Bass"};
        spec.route = RevisionRoute::Provider;
        spec.providerProfile = "pp_00000000000000a1";
        spec.model = "scripted-mock";
        spec.mock = true;
        const auto payload = previewRevisionPayload(song, spec).take();
        const QString box = panel.previewText();
        QCOMPARE(box.section("\n\n", -1), QString::fromStdString(payload.bytes));
        QVERIFY2(box.contains(QString("Size %1 bytes, fingerprint %2.").arg(payload.size).arg(QString::fromStdString(payload.hash))), qPrintable(box));
    }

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
