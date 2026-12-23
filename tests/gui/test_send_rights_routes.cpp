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
#include <atomic>
#include <memory>
#include <mutex>

#include "../core_standalone/session_mode_fixture.h"
#include "composer_session.h"
#include "context_action_dialog.h"
#include "document.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/edit.h"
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
            svc.setRightsPrompter([&](const QString&) {
                ++asked;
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
};

MG_QTEST_MAIN(test_send_rights_routes, TestSendRightsRoutes)
#include "test_send_rights_routes.moc"
