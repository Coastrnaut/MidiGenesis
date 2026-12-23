// MG-4036: an imported song asks for the person's rights before it leaves, on every way to a provider. Stand-in
// providers only (ScriptedModelProvider and in-test counters, all isMock): nothing is sent over any network.
//   - the provider chain refuses imported material its song was not confirmed for, before the adapter (0 calls); a
//     confirmed song passes once; a request without material (the person's own song) reaches the adapter unchanged;
//   - the consent gate gives consent.rights_required for imported material even with a persistent grant that carries
//     the MG-2530 rights statement (a network grant is never a rights confirmation);
//   - W2, the contextual AI actions: No sends nothing (send.rights_declined); Yes records one line and the seam gets
//     the song's material; a confirmation line that cannot be written refuses (send.rights_record_failed), 0 calls;
//   - W3, the composer session: No runs offline with the notice and 0 provider calls; Yes tags every request.
//   - reader gap (AC-2), through the window: song A imported and confirmed; an edit of A does not ask again; importing B
//     (the same notes) into the same workspace asks, and No sends nothing; Undo back to A uses A's Yes; Open project of
//     an imported project asks again.
//   - the import mark is kept in the window's memory only (T021): no stored version or saved file carries it, and older
//     projects save unchanged;
//   - reader round 3: an import with a locked track asks again after a plan is applied over it (MGL tab, with and without a
//     song workspace), and an own song in the same place does not; the question's last sentence says what the Yes covers,
//     on W2 and on W3 (W1 is in test_send_rights.cpp);
//   - after a restart (T024) a version reached other than by an edit (Undo, restore, branch switch) asks again, while
//     an edit or an applied AI result of a confirmed import does not.
// Planted faults: a way that skips the chain check sends (the check is what stops it); the W2 material not copied
// (the seam would get no material); the W3 tag removed (the provider would get no material); a confirmation that
// ignores the import mark (song key and origin only) would let A's Yes cover B.
#include "mg_test_main.h"
#include <QComboBox>
#include <QFile>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <atomic>
#include <memory>
#include <mutex>

#include "../core_standalone/session_mode_fixture.h"
#include "composer_session.h"
#include "context_action_dialog.h"
#include "document.h"
#include "mgl_editor.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
namespace sr = mg::ai::sendrights;

namespace {

ai::StructuredRequest request(const std::string& text) {
    ai::StructuredRequest r;
    r.system = "You are a bass specialist.";
    r.turns = {{"user", text, {}, {}}};
    r.maxTokens = 16;
    r.content = ai::SongContent::noSong();  // MG-4338: these tests are about the rights of imported songs
    return r;
}
ai::StructuredResponse okReply() {
    ai::StructuredResponse ok;
    ok.ok = true;
    ok.text = "ok";
    ok.isMock = true;
    return ok;
}

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Rights\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

// Counts requests and keeps the material of the last one.
class Counter final : public ai::ModelProvider {
public:
    std::string name() const override { return "counting-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override {}
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        std::lock_guard<std::mutex> l(m_);
        ++calls;
        if (req.material && req.material->imported()) ++tagged;
        hashes.push_back(ai::requestHash(req));  // MG-4036 AC-4: what the request said (model, system, turns, limits)
        ai::StructuredResponse r;
        r.isMock = true;
        r.providerName = name();
        r.ok = true;
        r.text = R"({"commentary":"Checked the song."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::atomic<int> calls{0}, tagged{0};
    std::vector<std::string> hashes;  // under m_; read after the run

private:
    std::mutex m_;
};

Composition importedSong(int velocity = 0) {
    Composition c = mgtest::modeSong();
    c.metadata[kSourceKey] = "smf-import";
    if (velocity > 0) c.tracks[0].notes[0].velocity = velocity;  // another import (other notes)
    return c;
}

// A contextual AI action on the document's active branch: counts the questions and the sends (stand-in seam).
struct ActionRunner {
    QString recordDir;
    int asked = 0, sends = 0;
    bool answer = true;
    std::uint64_t seed = 100;
    void run(StudioDocument& doc) {
        ws::WorkspaceService& svc = *doc.workspaceService();
        const std::string branch = doc.activeBranch().toStdString();
        const Composition head = svc.snapshot(branch).value().envelope.score;
        EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {head.tracks[0].id};
        ContextActionRequest req = contextActionRequest(all, ContextActionKind::Regenerate, ContextTargetKind::Section, ++seed);
        req.route = ContextRoute::Provider;
        req.providerProfile = "pp_0011223344556677";
        ContextProviderInfo info;
        info.seam = [this](const ContextProviderCall&) -> Result<ContextProviderReply> {
            ++sends;
            return Error{"test.stand_in", "stand-in answers nothing (mock)"};
        };
        info.profile = QStringLiteral("pp_0011223344556677");
        info.model = QStringLiteral("mock-model");
        info.mock = true;
        ContextActionDialog dlg(svc, doc.activeBranch(), req, info);
        dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
        dlg.setRightsRecordDir(recordDir);
        dlg.setRightsRunner([this](const QString&) {
            ++asked;
            return answer;
        });
        (void)dlg.createCandidates();
    }
};

// What the Yes covers, as the question says it on the ways that ask once for a song (W2, W3).
const QString kCoversTheRun = QStringLiteral("until you close MidiGenesis");
const QString kEachSend = QStringLiteral("asked again for each send");

// A plan with the time map, the sections' length and the track of modeSong(), so it can be applied over its locked track.
const char* kOverModeSong =
    "MGL 1\nCOMPOSITION \"Over the import\"\nPPQ 480\nTEMPO 120\nKEY C_MAJOR\nMETER 4/4\nSECTION A 20 BARS\n"
    "HARMONY { C | Am | F | G | C | Am | F | G | C | Am | F | G | C | Am | F | G | C | Am | F | G }\n"
    "TRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\nTRACK Bass { ENGINE bass_root_fifth; ROLE bass }\n";

// Locks the first track and applies the plan with the MGL tab, as the person does (a song made by hand needs Apply twice).
bool lockAndApplyPlan(StudioDocument& doc, QString* why) {
    if (!doc.apply(QStringLiteral("lock"), [](Composition& c) {
            c.tracks[0].locked = true;
            return okStatus();
        }, why))
        return false;
    MglEditorPanel ed(&doc);
    ed.setPlanText(QString::fromUtf8(kOverModeSong));
    const bool applied = ed.previewPlan() && (ed.applyPlan() || (ed.confirmationPending() && ed.applyPlan()));
    *why = ed.statusText();
    return applied && doc.comp().tracks.size() == 2;
}

// The mark the window gave the version shown (empty when the version is not imported).
std::string markShown(StudioDocument& doc) {
    const Composition c = doc.comp();
    return sr::importMarks().markOf(mg::edit::canonicalEventHash(c));
}

// A new run of the program: the marks and confirmations of this process are gone.
void newRun() {
    sr::rightsBook().clear();
    sr::importMarks().clear();
}

}  // namespace

class TestSendRightsRoutes : public QObject {
    Q_OBJECT
private slots:
    void init() {
        sr::rightsBook().clear();
        sr::importMarks().clear();
    }
    void cleanup() {
        sr::rightsBook().clear();
        sr::importMarks().clear();
    }

    void chainRefusesUnconfirmedImportedSong() {
        qt::ProviderFactory f;
        ai::ScriptedModelProvider* mock = nullptr;
        f.setAdapterBuilder([&mock](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
            auto p = std::make_unique<ai::ScriptedModelProvider>("mock", ai::localCompatibleCapabilities(false),
                                                                 std::vector<ai::StructuredResponse>{okReply(), okReply()});
            mock = p.get();
            return p;
        });
        qt::ProviderChainOptions o;
        o.local = qt::LlmEndpointConfig{};
        o.local->baseUrl = "http://127.0.0.1:9/v1";
        o.local->model = "m";
        auto chain = std::move(f.build(std::move(o))).take();
        const sr::Material song{"smf-import", "h1", "song:T1"};
        auto imported = request("notes of song T1");
        imported.material = song;
        const auto refused = chain->send(imported);
        QCOMPARE(QString::fromStdString(refused.failure.code), QString::fromLatin1(sr::kUnconfirmedCode));
        QCOMPARE(mock->calls(), 0);
        // Planted: a way that skips the chain check sends the same request (the check is what stops it).
        ai::ScriptedModelProvider bare("bare", ai::localCompatibleCapabilities(false), {okReply()});
        QVERIFY(bare.send(imported).ok && bare.calls() == 1);
        std::printf("planted fault (the chain check removed): caught\n");
        // Confirmed for this song: passes once; another song stays refused.
        sr::rightsBook().grant(song, "test", 1);
        QVERIFY(chain->send(imported).ok);
        QCOMPARE(mock->calls(), 1);
        auto other = imported;
        other.material = sr::Material{"smf-import", "h2", "song:T2"};
        QCOMPARE(QString::fromStdString(chain->send(other).failure.code), QString::fromLatin1(sr::kUnconfirmedCode));
        QCOMPARE(mock->calls(), 1);
        // The person's own song: no material, reaches the adapter with its text unchanged (US4).
        const auto own = request("my own notes");
        QVERIFY(chain->send(own).ok);
        QCOMPARE(mock->calls(), 2);
        QCOMPARE(QString::fromStdString(mock->lastRequest().turns.front().text), QString("my own notes"));
        QVERIFY(!mock->lastRequest().material);
    }

    void gateGrantIsNeverARightsConfirmation() {
        QTemporaryDir d;
        qt::ConsentStore store(d.filePath("c.ini"));
        qt::ConsentRequest cr;
        cr.providerName = "mock@127.0.0.1:9";
        cr.destination = "http://127.0.0.1:9";
        cr.model = "m";
        cr.rightsConfirmed = true;  // MG-2530: the grant records the rights statement
        store.grant(cr, qt::ConsentScope::Persistent);
        ai::ScriptedModelProvider inner("mock", ai::localCompatibleCapabilities(false), {okReply(), okReply()});
        qt::ConsentGatedProvider gate(inner, store, cr, true);
        QVERIFY(gate.send(request("own")).ok);
        QCOMPARE(inner.calls(), 1);
        auto imported = request("imported");
        imported.material = sr::Material{"smf-import", "h", "song:G"};
        QCOMPARE(QString::fromStdString(gate.send(imported).failure.code), QString("consent.rights_required"));
        QCOMPARE(inner.calls(), 1);
    }

    void contextualActionsAskOncePerSong() {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto svc = ws::WorkspaceService::create(store, "rights", ids).take();
        auto person = ws::DocumentBridge::attach(svc).take();
        QVERIFY(person.edit(importedSong(), "seed").ok());
        const Composition seeded = svc.snapshot("main").value().envelope.score;
        EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {seeded.tracks[0].id};
        ContextActionRequest req = contextActionRequest(all, ContextActionKind::Regenerate, ContextTargetKind::Section, 1);
        req.route = ContextRoute::Provider;
        req.providerProfile = "pp_0011223344556677";
        int seamCalls = 0;
        bool seamSawMaterial = false;
        ContextProviderInfo info;
        info.seam = [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
            ++seamCalls;
            seamSawMaterial = call.material.imported() && call.material.origin == "smf-import";
            return Error{"test.stand_in", "stand-in answers nothing (mock)"};
        };
        info.profile = QStringLiteral("pp_0011223344556677");
        info.model = QStringLiteral("mock-model");
        info.mock = true;
        QTemporaryDir d;
        int asked = 0;

        {  // No: nothing is sent.
            ContextActionDialog dlg(svc, "main", req, info);
            dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            dlg.setRightsRecordDir(d.path());
            QString shownQuestion;
            dlg.setRightsRunner([&](const QString& question) {
                ++asked;
                shownQuestion = question;
                return false;
            });
            QVERIFY(!dlg.createCandidates());
            QCOMPARE(seamCalls, 0);
            QVERIFY(dlg.statusText().contains(QString::fromLatin1(sr::kDeclinedCode)));
            QCOMPARE(asked, 1);
            QVERIFY(shownQuestion.contains(QStringLiteral("MIDI file")));
            QVERIFY2(shownQuestion.contains(kCoversTheRun) && !shownQuestion.contains(kEachSend), qPrintable(shownQuestion));  // W2
        }
        {  // The confirmation line cannot be written: refused, nothing sent.
            QFile blocker(d.filePath("blocker"));
            QVERIFY(blocker.open(QIODevice::WriteOnly));
            blocker.write("x");
            blocker.close();
            ContextActionDialog dlg(svc, "main", req, info);
            dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            dlg.setRightsRecordDir(d.filePath("blocker/sub"));
            dlg.setRightsRunner([](const QString&) { return true; });
            QVERIFY(!dlg.createCandidates());
            QCOMPARE(seamCalls, 0);
            QVERIFY(dlg.statusText().contains(QString::fromLatin1(sr::kRecordFailedCode)));
            QCOMPARE(sr::rightsBook().size(), std::size_t(0));
        }
        {  // Yes: one line recorded, the seam gets the song's material; a second action does not ask again.
            ContextActionDialog dlg(svc, "main", req, info);
            dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            dlg.setRightsRecordDir(d.path());
            dlg.setRightsRunner([&](const QString&) {
                ++asked;
                return true;
            });
            (void)dlg.createCandidates();
            QCOMPARE(asked, 2);
            QVERIFY(seamCalls >= 1);
            QVERIFY(seamSawMaterial);  // planted: W2 material not copied would leave this false
            QFile rec(d.filePath(QStringLiteral("send-rights.jsonl")));
            QVERIFY(rec.open(QIODevice::ReadOnly));
            const QByteArray line = rec.readAll();
            QVERIFY(line.contains("\"song_key\":\"song:") && line.contains("\"origin\":\"smf-import\""));
            ContextActionDialog again(svc, "main", req, info);
            again.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            again.setRightsRunner([&](const QString&) {
                ++asked;
                return false;
            });
            (void)again.createCandidates();
            QCOMPARE(asked, 2);
        }
        std::printf("W2: No sends nothing, a failed record sends nothing, Yes tags the song and asks once\n");
    }

    void windowImportsAskAnew() {
        QTemporaryDir dir, rec;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.path()).ok());
        doc.loadSong(importedSong(), QStringLiteral("Import MIDI"));
        QVERIFY(doc.flushAutosave(nullptr));
        ws::WorkspaceService& svc = *doc.workspaceService();
        const Composition a = svc.snapshot("main").value().envelope.score;
        const sr::Material ma = sr::materialOf(&a, mg::edit::canonicalEventHash(a), svc.info().id.str());
        QVERIFY(ma.imported() && ma.importMark.size() == 32);
        // (a) The mark never leaves the computer: it is in no stored version, so in no request, export or file.
        QVERIFY(toJson(a).dump().find(ma.importMark) == std::string::npos);
        EditorContext all;
        all.fromBar = 1;
        all.toBar = 4;
        all.tracks = {a.tracks[0].id};
        std::uint64_t seed = 10;
        int seamCalls = 0, asked = 0;
        bool answer = true;
        ContextProviderInfo info;
        info.seam = [&](const ContextProviderCall&) -> Result<ContextProviderReply> {
            ++seamCalls;
            return Error{"test.stand_in", "stand-in answers nothing (mock)"};
        };
        info.profile = QStringLiteral("pp_0011223344556677");
        info.model = QStringLiteral("mock-model");
        info.mock = true;
        const auto run = [&] {
            ContextActionRequest req = contextActionRequest(all, ContextActionKind::Regenerate, ContextTargetKind::Section, ++seed);
            req.route = ContextRoute::Provider;
            req.providerProfile = "pp_0011223344556677";
            ContextActionDialog dlg(svc, "main", req, info);
            dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            dlg.setRightsRecordDir(rec.path());
            dlg.setRightsRunner([&](const QString&) {
                ++asked;
                return answer;
            });
            (void)dlg.createCandidates();
        };
        run();  // A: asked, Yes, sent
        QCOMPARE(asked, 1);
        QCOMPARE(seamCalls, 1);
        QVERIFY(doc.apply(QStringLiteral("louder"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = c.tracks[0].notes[0].velocity == 101 ? 100 : 101;
            return okStatus();
        }));
        QVERIFY(doc.flushAutosave(nullptr));
        run();  // an edit of A: not asked again
        QCOMPARE(asked, 1);
        QCOMPARE(seamCalls, 2);
        doc.loadSong(importedSong(), QStringLiteral("Import MIDI"));  // B: the same notes, another import
        QVERIFY(doc.flushAutosave(nullptr));
        const Composition b = svc.snapshot("main").value().envelope.score;
        const sr::Material mb = sr::materialOf(&b, mg::edit::canonicalEventHash(b), svc.info().id.str());
        QVERIFY(toJson(b).dump().find(mb.importMark) == std::string::npos);
        answer = false;
        run();  // B: asked, No, nothing sent
        QCOMPARE(asked, 2);
        QCOMPARE(seamCalls, 2);
        // Planted: a confirmation keyed by song and origin only (the rule before the reader's finding) covers B.
        const bool caught = ma.songKey == mb.songKey && ma.origin == mb.origin && ma.importMark != mb.importMark && !mb.importMark.empty();
        QVERIFY(caught);
        std::printf("planted fault (a confirmation that ignores the import mark): %s\n", caught ? "caught" : "MISSED");
        doc.undo();  // back to the edited A
        QVERIFY(doc.flushAutosave(nullptr));
        run();  // A's Yes covers it
        QCOMPARE(asked, 2);
        QCOMPARE(seamCalls, 3);
        const QString project = rec.filePath(QStringLiteral("imported.mgproj"));
        QVERIFY(saveProject(project.toStdString(), importedSong()).ok());
        QVERIFY(doc.load(project).ok());  // Open project: a new import
        run();
        QCOMPARE(asked, 3);
        QCOMPARE(seamCalls, 3);
        const QString saved = rec.filePath(QStringLiteral("saved.mgproj"));
        QVERIFY(doc.save(saved).ok());
        QFile savedFile(saved);
        QVERIFY(savedFile.open(QIODevice::ReadOnly));
        const QByteArray savedBytes = savedFile.readAll();
        QVERIFY(!savedBytes.contains(QByteArray::fromStdString(ma.importMark)) && !savedBytes.contains(QByteArray::fromStdString(mb.importMark)) &&
                !savedBytes.contains("import_mark"));
        std::printf("window: an edit keeps the Yes, a second import and Open project ask again, Undo to A keeps A's Yes\n");
    }

    // Reader round 3: import, lock a track, apply a plan: the locked notes are the import's, so the send must ask. Before the
    // repair the applied song had no origin and was sent as the person's own.
    void lockedImportStillAsksAfterAPlan() {
        for (const bool imported : {true, false}) {
            QTemporaryDir dir, rec;
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(dir.path()).ok());
            doc.loadSong(imported ? importedSong() : mgtest::modeSong(), QStringLiteral("song"));
            QVERIFY(doc.flushAutosave(nullptr));
            QString why;
            QVERIFY2(lockAndApplyPlan(doc, &why), qPrintable(why));
            QVERIFY(doc.flushAutosave(nullptr));
            QCOMPARE(doc.comp().tracks[1].notes.size(), mgtest::modeSong().tracks[0].notes.size());  // the locked notes are still there
            ActionRunner act;
            act.recordDir = rec.path();
            act.answer = false;
            act.run(doc);
            QCOMPARE(act.asked, imported ? 1 : 0);
            QCOMPARE(act.sends, imported ? 0 : 1);
            if (!imported) QVERIFY(!doc.comp().metadata.count(kSourceKey));
        }
        // The same without a song workspace, on the composer session.
        StudioDocument doc;
        doc.setComposition(importedSong(), QStringLiteral("seed"));
        QString why;
        QVERIFY2(lockAndApplyPlan(doc, &why), qPrintable(why));
        ComposerSessionService svc(&doc);
        QTemporaryDir d;
        int asked = 0;
        svc.setRightsPrompter([&](const QString&) {
            ++asked;
            return false;
        }, d.path());
        auto mock = std::make_shared<Counter>();
        ComposerSessionService::StartParams p;
        p.useProvider = true;
        p.useTools = false;
        p.providerCalls = 8;
        // A plan with another time map cannot keep the locked track (MG-3947): refused before a provider is chosen.
        QVERIFY(!svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock));
        QCOMPARE(asked, 0);
        QCOMPARE(mock->calls.load(), 0);
        // A plan that keeps it starts: the question comes, and after No the session runs offline.
        QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kOverModeSong), p, mock), qPrintable(svc.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
        QCOMPARE(asked, 1);
        QCOMPARE(mock->calls.load(), 0);
        std::printf("an import with a locked track asks after a plan is applied (W2, W3); an own song does not\n");
    }

    // (b) A project saved by an older version (no mark), own or imported, opens and saves byte for byte as before.
    void olderProjectsSaveUnchanged() {
        QTemporaryDir d;
        for (const Composition& c : {mgtest::modeSong(), importedSong()}) {
            const QString in = d.filePath(QStringLiteral("old.mgproj")), out = d.filePath(QStringLiteral("again.mgproj")),
                          plain = d.filePath(QStringLiteral("plain.mgproj"));
            QVERIFY(saveProject(in.toStdString(), c).ok());
            // What the program did before the change: load the project and save it, nothing in between.
            auto loaded = loadProject(in.toStdString());
            QVERIFY(loaded.ok() && saveProject(plain.toStdString(), loaded.value()).ok());
            StudioDocument doc;
            QVERIFY(doc.load(in).ok());
            QVERIFY(doc.save(out).ok());
            QFile b(out), p(plain);
            QVERIFY(b.open(QIODevice::ReadOnly) && p.open(QIODevice::ReadOnly));
            const QByteArray bytes = b.readAll();
            QCOMPARE(bytes, p.readAll());
            QVERIFY(!bytes.contains("import_mark"));
        }
        std::printf("older projects (own and imported) save byte for byte unchanged\n");
    }

    // Reader findings 2026-12-22, across a restart (the document closed and reopened, the process's marks cleared).
    // Planted "every unseen version is an edit": the version reached by Undo, restore or a branch switch would carry the
    // current import's mark, so B's Yes would cover A (or C); planted "every edit asks": the edited version and the
    // applied AI result would get a fresh mark, so the next action would ask again.
    void windowMarksAcrossARestart() {
        QTemporaryDir dir, rec;
        ActionRunner act;
        act.recordDir = rec.path();
        const QString song = dir.path();
        {  // first run: import A, then import B (two versions)
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            doc.loadSong(importedSong(), QStringLiteral("Import MIDI A"));
            QVERIFY(doc.flushAutosave(nullptr));
        }
        newRun();
        std::string markA, markB;
        {  // Undo: import B in the new run, Yes for B, Undo to A: A is asked about.
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            doc.loadSong(importedSong(77), QStringLiteral("Import MIDI B"));
            QVERIFY(doc.flushAutosave(nullptr));
            markB = markShown(doc);
            act.run(doc);  // B: asked, Yes
            QCOMPARE(act.asked, 1);
            doc.undo();
            QVERIFY(doc.flushAutosave(nullptr));
            markA = markShown(doc);
            const bool caught = !markA.empty() && markA != markB;
            QVERIFY(caught);
            std::printf("planted fault (every unseen version is an edit), Undo: %s\n", caught ? "caught" : "MISSED");
            act.answer = false;
            act.run(doc);  // A: asked, No, nothing sent
            QCOMPARE(act.asked, 2);
            QCOMPARE(act.sends, 1);
        }
        newRun();
        {  // Restore: Yes for the head (A after the Undo), restore B: B is asked about.
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            act.answer = true;
            act.run(doc);
            QCOMPARE(act.asked, 3);
            const std::string shownMark = markShown(doc);
            QString first;
            for (const auto& e : doc.historyEntries())
                if (e.text.contains(QStringLiteral("Import MIDI B"))) first = e.revision;
            QVERIFY(!first.isEmpty());
            QString why;
            QVERIFY2(doc.restoreVersion(first, &why), qPrintable(why));
            QVERIFY(doc.flushAutosave(nullptr));
            const bool caught = !markShown(doc).empty() && markShown(doc) != shownMark;
            QVERIFY(caught);
            std::printf("planted fault (every unseen version is an edit), restore: %s\n", caught ? "caught" : "MISSED");
            act.run(doc);
            QCOMPARE(act.asked, 4);
        }
        newRun();
        {  // Branch switch: another import C on a branch; a new run, Yes on main, switch to the branch: C is asked about.
            {
                StudioDocument doc;
                QVERIFY(doc.attachWorkspace(song).ok());
                QVERIFY(doc.workspaceService()->createBranch("alt", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
                QString why;
                QVERIFY2(doc.switchBranch(QStringLiteral("alt"), nullptr, &why), qPrintable(why));
                doc.loadSong(importedSong(55), QStringLiteral("Import MIDI C"));
                QVERIFY(doc.flushAutosave(nullptr));
                QVERIFY2(doc.switchBranch(QStringLiteral("main"), nullptr, &why), qPrintable(why));
            }
            newRun();
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            act.run(doc);  // main: asked, Yes
            QCOMPARE(act.asked, 5);
            const std::string mainMark = markShown(doc);
            QString why;
            QVERIFY2(doc.switchBranch(QStringLiteral("alt"), nullptr, &why), qPrintable(why));
            const bool caught = !markShown(doc).empty() && markShown(doc) != mainMark;
            QVERIFY(caught);
            std::printf("planted fault (every unseen version is an edit), branch switch: %s\n", caught ? "caught" : "MISSED");
            act.run(doc);
            QCOMPARE(act.asked, 6);
        }
        newRun();
        {  // A reopened import: one Yes, then an edit and an applied AI result: no second question.
            StudioDocument doc;
            QVERIFY(doc.attachWorkspace(song).ok());
            act.run(doc);
            QCOMPARE(act.asked, 7);
            const std::string reopened = markShown(doc);
            QVERIFY(doc.apply(QStringLiteral("louder"), [](Composition& c) {
                c.tracks[0].notes[0].velocity = c.tracks[0].notes[0].velocity == 101 ? 100 : 101;
                return okStatus();
            }));
            QVERIFY(doc.flushAutosave(nullptr));
            const bool editKept = markShown(doc) == reopened;
            act.run(doc);
            QCOMPARE(act.asked, 7);
            const auto base = doc.bridge()->head();
            Composition cand = base.envelope.score;
            cand.tracks[0].notes[1].pitch += 1;
            auto saved = ws::saveCandidate(*doc.workspaceService(), base, "candidate/rights", ws::envelopeFromScore(cand).value(), "melody",
                                           "lift", "bars 1-4", std::nullopt);
            QVERIFY2(saved.ok(), saved.ok() ? "" : saved.error().message.c_str());
            QString why;
            QVERIFY2(doc.acceptStoredCandidate(QString::fromStdString(saved->revision.str()), QString::fromStdString(saved->hash),
                                               doc.revisionToken(), QStringLiteral("apply the AI result"), &why),
                     qPrintable(why));
            const bool resultKept = markShown(doc) == reopened;
            act.run(doc);
            QCOMPARE(act.asked, 7);
            QVERIFY(editKept && resultKept);
            std::printf("planted fault (every edit asks): %s\n", editKept && resultKept ? "caught" : "MISSED");
        }
        std::printf("window across a restart: Undo, restore and a branch switch ask; an edit and an AI result do not\n");
    }

    void composerSessionAsksBeforeTheFirstSend() {
        {  // No: offline, announced, 0 provider calls.
            StudioDocument doc;
            doc.setComposition(importedSong(), QStringLiteral("seed"));
            ComposerSessionService svc(&doc);
            QTemporaryDir d;
            int asked = 0;
            QString shownQuestion;
            svc.setRightsPrompter([&](const QString& question) {
                ++asked;
                shownQuestion = question;
                return false;
            }, d.path());
            auto mock = std::make_shared<Counter>();
            ComposerSessionService::StartParams p;
            p.useProvider = true;
            p.useTools = false;
            p.providerCalls = 8;
            (void)svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock);
            QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
            QCOMPARE(asked, 1);
            QVERIFY2(shownQuestion.contains(kCoversTheRun) && !shownQuestion.contains(kEachSend), qPrintable(shownQuestion));  // W3
            QCOMPARE(mock->calls.load(), 0);
            QVERIFY(svc.statusText().contains(QString::fromLatin1(sr::kDeclinedCode)) || svc.providerNotice().contains(QString::fromLatin1(sr::kDeclinedCode)));
        }
        {  // Yes: every request carries the material.
            StudioDocument doc;
            doc.setComposition(importedSong(), QStringLiteral("seed"));
            ComposerSessionService svc(&doc);
            QTemporaryDir d;
            svc.setRightsPrompter([](const QString&) { return true; }, d.path());
            auto mock = std::make_shared<Counter>();
            ComposerSessionService::StartParams p;
            p.useProvider = true;
            p.useTools = false;
            p.providerCalls = 8;
            QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, mock), qPrintable(svc.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
            QVERIFY(mock->calls.load() >= 1);
            QCOMPARE(mock->tagged.load(), mock->calls.load());  // planted: W3 tag removed would give 0
            QVERIFY(QFile::exists(d.filePath(QStringLiteral("send-rights.jsonl"))));
        }
        std::printf("W3: No runs offline with 0 calls, Yes tags every request\n");
    }

    // MG-4036 AC-4 (Lead 2026-12-23): the person's own song (no import mark) on every way of the route table that can
    // carry an opened song. Each request is compared with the one the same song gives on that way without the new check;
    // the changed requests must be 0 and no question may appear. W1 and W7..W9 send only through the provider chain
    // (case a); W4 is cli.studio_critique.local_qwen (8), W6 cli.ws_mcp_send_rights_live (A, E); W5 and W10 send no
    // opened song. Planted (patches outside src, MidiGenesis-tmp/spec-handover/planted-4036-own-*.patch): a way that asks
    // or changes the text for an own song.
    void ownSongSendsExactlyAsBefore() {
        int changed = 0;
        // (a) The provider chain, the one way to every real connection: the request the way built (before the chain)
        // against the request the adapter gets, for several shapes of request.
        {
            qt::ProviderFactory f;
            ai::ScriptedModelProvider* mock = nullptr;
            f.setAdapterBuilder([&mock](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
                auto p = std::make_unique<ai::ScriptedModelProvider>("mock", ai::localCompatibleCapabilities(false),
                                                                     std::vector<ai::StructuredResponse>{okReply(), okReply(), okReply(), okReply()});
                mock = p.get();
                return p;
            });
            qt::ProviderChainOptions o;
            o.local = qt::LlmEndpointConfig{};
            o.local->baseUrl = "http://127.0.0.1:9/v1";
            o.local->model = "m";
            auto chain = std::move(f.build(std::move(o))).take();
            std::vector<ai::StructuredRequest> shapes;
            shapes.push_back(request("my own notes"));
            {
                auto r = request("bar 3 is too busy");
                r.turns.push_back({"assistant", "noted", {}, {}});
                r.turns.push_back({"user", "make it sparser", {}, {}});
                shapes.push_back(r);
            }
            {
                auto r = request("one longer answer, please");
                r.maxTokens = 300;
                shapes.push_back(r);
            }
            {
                auto r = request("no system text");
                r.system.clear();
                shapes.push_back(r);
            }
            int chainChanged = 0;
            for (const auto& s : shapes) {
                QVERIFY(chain->send(s).ok);
                const auto& got = mock->lastRequest();
                bool same = got.system == s.system && got.maxTokens == s.maxTokens && got.turns.size() == s.turns.size() && !got.material;
                for (std::size_t i = 0; same && i < s.turns.size(); ++i) same = got.turns[i].role == s.turns[i].role && got.turns[i].text == s.turns[i].text;
                if (!same) ++chainChanged;
            }
            QCOMPARE(mock->calls(), static_cast<int>(shapes.size()));
            QCOMPARE(chainChanged, 0);
            changed += chainChanged;
            // The network consent gate with a persistent grant: the own request reaches the provider as it was.
            QTemporaryDir d;
            qt::ConsentStore store(d.filePath("c.ini"));
            qt::ConsentRequest cr;
            cr.providerName = "mock@127.0.0.1:9";
            cr.destination = "http://127.0.0.1:9";
            cr.model = "m";
            store.grant(cr, qt::ConsentScope::Persistent);
            ai::ScriptedModelProvider inner("mock", ai::localCompatibleCapabilities(false), {okReply()});
            qt::ConsentGatedProvider gate(inner, store, cr, true);
            const auto own = request("own notes through the gate");
            QVERIFY(gate.send(own).ok);
            QCOMPARE(inner.calls(), 1);
            QCOMPARE(QString::fromStdString(inner.lastRequest().turns.front().text), QString("own notes through the gate"));
            QCOMPARE(QString::fromStdString(inner.lastRequest().system), QString::fromStdString(own.system));
        }
        // (b) W2, the region action dialog: the bytes sent against the service's own preview of the same request (the
        // way without the dialog's question); the question answers No, so a question would also send nothing.
        {
            ws::MemoryWorkspaceStore store;
            ws::IdGenerator ids;
            auto svc = ws::WorkspaceService::create(store, "own", ids).take();
            auto person = ws::DocumentBridge::attach(svc).take();
            QVERIFY(person.edit(mgtest::modeSong(), "seed").ok());
            const Composition seeded = svc.snapshot("main").value().envelope.score;
            EditorContext all;
            all.fromBar = 1;
            all.toBar = 4;
            all.tracks = {seeded.tracks[0].id};
            ContextActionRequest req = contextActionRequest(all, ContextActionKind::Regenerate, ContextTargetKind::Section, 1);
            req.route = ContextRoute::Provider;
            req.providerProfile = "pp_0011223344556677";
            std::vector<std::string> sent;
            bool sawImported = false;
            ContextProviderInfo info;
            info.seam = [&](const ContextProviderCall& call) -> Result<ContextProviderReply> {
                sent.push_back(call.payloadHash + "\n" + call.payload);
                sawImported = sawImported || call.material.imported();
                return Error{"test.stand_in", "stand-in answers nothing (mock)"};
            };
            info.profile = QStringLiteral("pp_0011223344556677");
            info.model = QStringLiteral("mock-model");
            info.mock = true;
            QTemporaryDir d;
            int asked = 0;
            ContextActionDialog dlg(svc, "main", req, info);
            dlg.wordsBox()->setPlainText(QStringLiteral("a pickup into the chorus"));
            dlg.setRightsRecordDir(d.path());
            dlg.setRightsRunner([&](const QString&) {
                ++asked;
                return false;
            });
            QVERIFY(dlg.preview().has_value());
            SessionService sessions(svc.store());
            ContextActionService plain(svc, sessions);
            auto before = plain.preview("main", dlg.request(), true);
            QVERIFY2(before.ok(), before.ok() ? "" : before.error().message.c_str());
            const std::string expected = before.value().payloadHash + "\n" + before.value().payload;
            QCOMPARE(QString::fromStdString(dlg.preview()->payloadHash), QString::fromStdString(before.value().payloadHash));
            (void)dlg.createCandidates();
            QCOMPARE(asked, 0);
            QVERIFY(!sent.empty());
            int w2Changed = 0;
            for (const auto& s : sent)
                if (s != expected) ++w2Changed;
            QCOMPARE(w2Changed, 0);
            QVERIFY(!sawImported);
            QVERIFY(!QFile::exists(d.filePath(QStringLiteral("send-rights.jsonl"))));
            changed += w2Changed;
        }
        // (c) W3, the composer session: the requests of a session on the own song against the same plan run by the
        // coordinator alone (the session's check lives only in ComposerSessionService; the coordinator never asks).
        {
            StudioDocument doc;
            doc.setComposition(mgtest::modeSong(), QStringLiteral("seed"));
            const auto guard = gen::padBassGuardFor(&doc.comp(), doc.stepGuard(), {});
            ComposerSessionService svc(&doc);
            QTemporaryDir d;
            int asked = 0;
            svc.setRightsPrompter([&](const QString&) {
                ++asked;
                return false;
            }, d.path());
            auto viaSession = std::make_shared<Counter>();
            ComposerSessionService::StartParams p;
            p.useProvider = true;
            p.useTools = false;
            p.providerCalls = 8;
            QVERIFY2(svc.startFromPlanText(QString::fromUtf8(kPlan), p, viaSession), qPrintable(svc.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(!svc.isRunning(), 120000);
            QCOMPARE(asked, 0);
            QCOMPARE(viaSession->tagged.load(), 0);
            QVERIFY(viaSession->calls.load() >= 1);
            QVERIFY(!QFile::exists(d.filePath(QStringLiteral("send-rights.jsonl"))));

            auto parsed = mgl::parseText(kPlan);
            QVERIFY(parsed.ok());
            mgl::Project project;
            project.plan = *parsed.document;
            mgl::CompileOptions options;
            options.guardPadBass = guard.on;
            options.oneNoteRiff = guard.oneNoteRiff;
            auto compiled = mgl::compile(project.plan, options);
            QVERIFY(compiled.ok());
            project.score = *compiled.composition;
            auto created = orch::CompositionState::create(std::move(project));
            QVERIFY(created.state != nullptr);
            auto direct = std::make_shared<Counter>();
            orch::SessionConfig cfg;
            cfg.brief = p.leadBrief;
            cfg.seed = static_cast<std::uint64_t>(p.seed);
            cfg.budget.maxSteps = p.maxSteps;
            cfg.budget.providerCallsPerSession = p.providerCalls;
            cfg.roles = p.roles;
            cfg.armNote = "arm: tools off (no tool definitions, one turn per role)";
            cfg.provider = direct.get();
            orch::Coordinator coordinator(*created.state, std::move(cfg));
            (void)coordinator.run();
            auto a = viaSession->hashes;
            auto b = direct->hashes;
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            QCOMPARE(a.size(), b.size());
            int w3Changed = 0;
            for (std::size_t i = 0; i < a.size(); ++i)
                if (a[i] != b[i]) ++w3Changed;
            QCOMPARE(w3Changed, 0);
            changed += w3Changed;
        }
        QCOMPARE(changed, 0);
        std::printf("own song: chain, gate, W2 and W3 send exactly as without the check (changed requests: 0, questions: 0)\n");
    }
};

MG_QTEST_MAIN(test_send_rights_routes, TestSendRightsRoutes)
#include "test_send_rights_routes.moc"
