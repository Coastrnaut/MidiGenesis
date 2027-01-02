// MG-3603 (proof E, the window): test_proof_e_gui. Offscreen, over captured replies through a scripted mock transport
// (never a real model; nothing leaves the process). The brief editor: Band, Feel, Form and Sound fields reachable from
// the keyboard with their mark as text and a cost line. Brief (local, 0 calls), the AI brief and Write each shown before
// the one send; a repair send confirmed by the person; Apply commits the kept chart to main byte for byte as the person;
// Discard leaves main unchanged; a brief edited after the result makes Apply stale; with no AI connected, Write uses the
// local engines, says so, sends nothing and labels the song offline.
#include "mg_test_main.h"
#include <utility>
#include <QComboBox>
#include <QDir>
#include <QDockWidget>
#include <QTabWidget>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScopeGuard>
#include <QPointer>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <fstream>
#include <thread>
#include <set>
#include <sstream>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/shell/fallback_notice.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace br = mg::ai::brief;

namespace {
const QString kFunk = QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break");
const QString kMetal = QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge");

std::string fixture(const std::string& name) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/" + name, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::shared_ptr<ModelProviderVerbTransport> scripted(const std::vector<std::string>& replies) {
    std::vector<ai::StructuredResponse> script;
    for (std::size_t i = 0; i < replies.size(); ++i) {
        ai::StructuredResponse r;
        r.ok = true;
        r.text = replies[i];
        r.stopReason = ai::StopReason::EndTurn;
        r.requestId = "call-mock-" + std::to_string(i + 1);
        script.push_back(r);
    }
    auto p = std::make_shared<ai::ScriptedModelProvider>("proof-e-mock", ai::localCompatibleCapabilities(false), script);
    return std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Captured replies"), 1024);
}

// A send that ends cancelled after it started: its outcome is unknown, so it stays open until the person closes it.
class CancelledTransport : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Cancelled mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        ++calls;
        VerbSendResult r;
        r.cancelled = r.requestLeft = true;
        return r;
    }
    void cancel() override {}
    int calls = 0;
};

// A slow send that ends only when cancelled (or after 5 s): the panel is closed while it runs.
class SlowTransport : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Slow mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        started = true;
        for (int i = 0; i < 500 && !stop; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        VerbSendResult r;
        r.cancelled = r.requestLeft = stop.load();
        r.failureCode = r.cancelled ? "" : "test.timeout";
        return r;
    }
    void cancel() override { stop = true; }
    std::atomic<bool> started{false}, stop{false};
};

// MG-4046: answers from a list and saves each text to <folder>/replies/call-<n>.txt, as the routes do.
class SavingTransport : public VerbTransport {
public:
    struct Answer {
        std::string text;
        bool ok = true, cancelled = false, save = true, complete = true;
    };
    SavingTransport(const QString& dir, std::vector<Answer> list) : folder_(dir + "/replies"), answers_(std::move(list)) {}
    QString label() const override { return QStringLiteral("Saving mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const ai::verbs::VerbRequest&) override {
        const Answer a = answers_.at(static_cast<std::size_t>(calls++));
        VerbSendResult r;
        r.cancelled = a.cancelled;
        r.requestLeft = a.cancelled && left;
        r.ok = a.ok && !a.cancelled;
        r.reply = a.text;
        if (!r.ok) r.failureCode = "test.failed";
        if (!a.text.empty() && a.save) {
            QDir().mkpath(folder_);
            QFile f(file(calls));
            if (f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromStdString(a.text)) > 0) r.replyFile = f.fileName().toStdString();
            r.replyFileComplete = a.complete;
        }
        return r;
    }
    void cancel() override {}
    QString folder() const { return folder_; }
    QString file(int n) const { return folder_ + QStringLiteral("/call-%1.txt").arg(n); }
    int calls = 0;
    bool left = false;  // MG-4784: a cancelled request had gone out

private:
    QString folder_;
    std::vector<Answer> answers_;
};
using Answers = std::vector<SavingTransport::Answer>;

// MG-5256: the sentences that the owner approved on 2026-12-27, word for word.
const QString kCancelledAfterSend = QStringLiteral("Cancelled. The request had already been sent, so it may still be charged. It is never sent again. "
                                                   "Press \"Close the open send\" when you have checked it.");
const QString kStoppedBefore = QStringLiteral("Stopped before anything was sent. The song is unchanged.");

// MG-4369: the scripted replies, with Claude Code's own repeats named on the calls in `on` (as CliRouteVerbTransport
// names them from the call record).
class RepeatingTransport : public VerbTransport {
public:
    RepeatingTransport(std::shared_ptr<VerbTransport> inner, std::set<int> on) : inner_(std::move(inner)), on_(std::move(on)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return inner_->isMock(); }
    VerbSendResult send(const ai::verbs::VerbRequest& req) override {
        VerbSendResult r = inner_->send(req);
        if (on_.count(++calls) != 0) r.repeatsNote = "Claude Code repeated the request 2 times by itself (call " + std::to_string(calls) + ")";
        return r;
    }
    void cancel() override { inner_->cancel(); }
    void setProject(const std::string& id, const QString& dir) override { inner_->setProject(id, dir); }
    int calls = 0;

private:
    std::shared_ptr<VerbTransport> inner_;
    std::set<int> on_;
};
QString savedIn(const QString& file) { return QStringLiteral("The reply is saved in %1.").arg(QDir::toNativeSeparators(file)); }
// MG-4260: no file holds the reply, but its song is on the draft line.
QString textUnsaved(const QString& draft) {
    return QStringLiteral("The song of this answer is the draft line %1 of the open song. The full text of the answer is only in this window. If the window closes, the program stops or the power fails, the text is lost. Save it as a file to keep it.").arg(draft);
}
const QString kUnsaved = QStringLiteral("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. Save it as a file to keep it.");  // MG-4260: the text came, no file holds it

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() { svc.emplace(ws::WorkspaceService::create(store, "Proof E window").take()); }
    std::string mainRevision() { return svc->snapshot("main").value().revision.id.str(); }
};
// MG-4132 FR-007: the studio window on a song workspace, edits stored after a 2-second pause, and its AI verbs tab.
struct Studio {
    QTemporaryDir d;
    std::unique_ptr<MainWindow> w;
    AiVerbPanel* verbs = nullptr;
    bool open() {
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = 2000;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = d.filePath("song");
        w = std::make_unique<MainWindow>(o);
        Composition c;
        c.title = "before";
        Track t;
        t.id = c.allocateId();
        t.name = "Lead";
        t.role = TrackRole::Lead;
        for (int i = 0; i < 8; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 400;
            n.pitch = 60 + i;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks = {t};
        w->document()->setComposition(c, QStringLiteral("song"));
        QString why;
        if (!w->document()->flushAutosave(&why)) return false;
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; i < tabs->count() && !verbs; ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("ai_verbs")) {
                QWidget* tab = tabs->widget(i);
                auto* host = qobject_cast<WorkspacePanelHost*>(tab);
                if (!host) host = tab->findChild<WorkspacePanelHost*>();
                if (host) (void)host->ensurePanel();
                verbs = tab->findChild<AiVerbPanel*>();
            }
        return verbs != nullptr;
    }
    ws::WorkspaceService& song() { return *w->document()->workspaceService(); }
    int storedVelocity() { return song().snapshot("main").value().envelope.score.tracks[0].notes[0].velocity; }
    bool softer() {  // the person's edit, not stored yet
        return w->document()->apply(QStringLiteral("softer"), [](Composition& c) {
            c.tracks[0].notes[0].velocity = 41;
            return okStatus();
        }) && w->document()->hasPendingEdits();
    }
};
}  // namespace

class TestProofEGui : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { verbTransportSourceSlot() = nullptr; }

    // MG-4740: in the studio window, with a lock that the person has just set and that is not stored yet.
    void lockedSongIsNotPaidFor() {
        const auto lock = [](Studio& st, bool on) {
            return st.w->document()->apply(QStringLiteral("lock"), [on](Composition& c) {
                c.tracks[0].locked = on;
                return okStatus();
            });
        };
        const auto named = [](const ProofEPanel* panel) {
            const QString text = panel->statusText();
            qInfo("%s", qPrintable(text));
            return text.contains("track 'Lead'") && text.contains("Nothing was sent") && text.contains("Unlock it and ask again");
        };
        const auto sentRecords = [](Studio& st) {
            auto read = st.song().store().read();
            int n = 0;
            for (const auto& e : read.value()->events(100000).value()) n += e.kind.find("sent") != std::string::npos;
            return n;
        };
        for (const bool afterPreview : {false, true}) {
            Studio st;
            QVERIFY(st.open());
            ProofEPanel* panel = st.verbs->proofE();
            auto provider = std::make_shared<ai::ScriptedModelProvider>("proof-e-mock", ai::localCompatibleCapabilities(false), [] {
                ai::StructuredResponse r;
                r.ok = true;
                r.text = fixture("write_funk_clean.txt");
                r.stopReason = ai::StopReason::EndTurn;
                return std::vector<ai::StructuredResponse>{r};
            }());
            st.verbs->setTransport(std::make_shared<ModelProviderVerbTransport>(provider, QStringLiteral("Captured replies"), 1024));
            panel->setSentence(kFunk);
            QVERIFY(panel->localBrief());
            if (afterPreview) QVERIFY2(panel->write(), qPrintable(panel->statusText()));
            QVERIFY(lock(st, true));
            QVERIFY(st.w->document()->hasPendingEdits());
            if (afterPreview) {
                QVERIFY(!panel->confirmSend());
                QVERIFY2(named(panel), qPrintable(panel->statusText()));
            } else {
                QVERIFY(!panel->write());
                QVERIFY2(named(panel), qPrintable(panel->statusText()));
                QVERIFY(!panel->prepareAiBrief());  // the brief is not paid for either
                QVERIFY2(named(panel), qPrintable(panel->statusText()));
            }
            QCOMPARE(provider->calls(), 0);
            QCOMPARE(sentRecords(st), 0);
            // Unlocked, the person asks again: one request.
            QVERIFY(lock(st, false));
            QVERIFY2(panel->write(), qPrintable(panel->statusText()));
            QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
            QCOMPARE(provider->calls(), 1);
            QVERIFY(sentRecords(st) > 0);
        }
    }

    // MG-4740: the lock is set while the backend asks its own question, after the preview and Send. The record says not sent, the window's
    // whole text doesn't say that nothing was sent when the Write was, and an earlier paid answer stays when Send is refused.
    void lockAtTheLastQuestion() {
        class Asks : public VerbTransport {
        public:
            Asks(std::shared_ptr<VerbTransport> inner, std::function<void(int)> f) : inner_(std::move(inner)), f_(std::move(f)) {}
            QString label() const override { return inner_->label(); }
            bool isMock() const override { return true; }
            VerbSendResult send(const ai::verbs::VerbRequest& r) override {
                QMetaObject::invokeMethod(qApp, [this] { f_(++asked); }, Qt::BlockingQueuedConnection);
                return inner_->send(r);
            }
            void cancel() override { inner_->cancel(); }
            int asked = 0;

        private:
            std::shared_ptr<VerbTransport> inner_;
            std::function<void(int)> f_;
        };
        const auto lock = [](Studio& st, bool on) {
            QVERIFY(st.w->document()->apply(QStringLiteral("lock"), [on](Composition& c) {
                c.tracks[0].locked = on;
                return okStatus();
            }));
        };
        const auto scriptedProvider = [](const std::vector<std::string>& texts) {
            std::vector<ai::StructuredResponse> script;
            for (const auto& t : texts) {
                ai::StructuredResponse r;
                r.ok = true;
                r.text = t;
                r.stopReason = ai::StopReason::EndTurn;
                script.push_back(r);
            }
            return std::make_shared<ai::ScriptedModelProvider>("proof-e-mock", ai::localCompatibleCapabilities(false), script);
        };
        for (const int lockedAt : {1, 2}) {  // at the Write, at its repair
            Studio st;
            QVERIFY(st.open());
            ProofEPanel* panel = st.verbs->proofE();
            auto provider = scriptedProvider({fixture("write_industrial_error.txt"), fixture("repair_industrial.txt")});
            st.verbs->setTransport(std::make_shared<Asks>(
                std::make_shared<ModelProviderVerbTransport>(provider, QStringLiteral("Captured replies"), 1024), [&](int n) {
                    if (n == lockedAt) lock(st, true);
                }));
            panel->setRepairConfirm([](const QString&) { return true; });
            panel->setSentence(kMetal);
            QVERIFY2(panel->localBrief() && panel->write(), qPrintable(panel->statusText()));
            QVERIFY(!panel->confirmSend());
            QCOMPARE(provider->calls(), lockedAt - 1);
            const QString text = panel->statusText() + QLatin1Char('\n') + panel->resultText();
            qInfo("%s", qPrintable(text));
            QVERIFY2(text.contains("track 'Lead'") && text.contains("Unlock it and ask again"), qPrintable(text));
            QCOMPARE(text.contains("Nothing was sent"), lockedAt == 1);
            QCOMPARE(text.contains("The repair request was not sent"), lockedAt == 2);
            QCOMPARE(panel->run()->sends, lockedAt - 1);
            QVERIFY(orch::sentence::openSongSends(st.song()).value().empty());
        }
        Studio st;
        QVERIFY(st.open());
        ProofEPanel* panel = st.verbs->proofE();
        auto provider = scriptedProvider({"This is no chart.", fixture("write_funk_clean.txt")});
        st.verbs->setTransport(std::make_shared<ModelProviderVerbTransport>(provider, QStringLiteral("Captured replies"), 1024));
        int questions = 0;
        panel->setReplyQuestionRunner([&](const QString&) { return ++questions > 0; });
        panel->setSentence(kFunk);
        QVERIFY(panel->localBrief() && panel->write() && !panel->confirmSend());
        QVERIFY(panel->findChild<AiAnswerBox*>("proofEAnswerBox1"));
        QVERIFY2(panel->write(), qPrintable(panel->statusText()));
        lock(st, true);
        QVERIFY(!panel->confirmSend());
        QVERIFY2(panel->statusText().contains("track 'Lead'"), qPrintable(panel->statusText()));
        QVERIFY(panel->findChild<AiAnswerBox*>("proofEAnswerBox1"));  // the paid answer is still there
        QCOMPARE(questions, 0);
        QCOMPARE(provider->calls(), 1);
        lock(st, false);
        QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));  // the same preview goes out
        QCOMPARE(provider->calls(), 2);
    }

    // MG-4844: a request prepared for one AI isn't sent to it when the panel names another one by now.
    void sendsOnlyToTheNamedAi() {
        const auto made = [](std::shared_ptr<ai::ScriptedModelProvider>& provider, const QString& label) {
            ai::StructuredResponse r;
            r.ok = true;
            r.text = fixture("write_funk_clean.txt");
            r.stopReason = ai::StopReason::EndTurn;
            provider = std::make_shared<ai::ScriptedModelProvider>("proof-e-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
            return std::make_shared<ModelProviderVerbTransport>(provider, label, 1024);
        };
        std::shared_ptr<ai::ScriptedModelProvider> askedA, askedB;
        const std::shared_ptr<VerbTransport> a = made(askedA, QStringLiteral("Stand-in A")), b = made(askedB, QStringLiteral("Stand-in B"));
        std::shared_ptr<VerbTransport> chosen = a;
        Studio st;
        QVERIFY(st.open());
        setVerbTransportSource([&chosen] { return chosen; });
        const auto clear = qScopeGuard([] { setVerbTransportSource({}); });
        ProofEPanel* panel = st.verbs->proofE();
        panel->setSentence(kFunk);
        QVERIFY(panel->localBrief());
        QVERIFY2(panel->write(), qPrintable(panel->statusText()));
        chosen = b;
        QVERIFY(!panel->confirmSend());
        qInfo("%s", qPrintable(panel->statusText()));
        QVERIFY2(panel->statusText().contains("Nothing was sent") && panel->statusText().contains("prepared for Stand-in A") &&
                     panel->statusText().contains("now Stand-in B is chosen"), qPrintable(panel->statusText()));
        QVERIFY(panel->routeText().contains("Stand-in B"));
        QVERIFY(panel->outboundText().isEmpty());
        QCOMPARE(askedA->calls() + askedB->calls(), 0);
        const auto open = orch::sentence::openSongSends(st.song());
        QVERIFY(open.ok() && open.value().empty());
        // No AI can be used at this moment: B is not asked either.
        QVERIFY2(panel->write(), qPrintable(panel->statusText()));
        chosen = nullptr;
        QVERIFY(!panel->confirmSend());
        QVERIFY2(panel->statusText().contains("prepared for Stand-in B") && panel->statusText().contains("no AI can be used now"),
                 qPrintable(panel->statusText()));
        QCOMPARE(askedA->calls() + askedB->calls(), 0);
        chosen = b;
        QVERIFY2(panel->write(), qPrintable(panel->statusText()));
        QVERIFY2(panel->confirmSend(), qPrintable(panel->statusText()));
        QCOMPARE(askedA->calls(), 0);
        QCOMPARE(askedB->calls(), 1);
    }

    void editorKeyboardAndMarks() {
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setSentence(kFunk);
        QVERIFY(panel.localBrief());
        BriefEditor* e = panel.editor();
        for (QWidget* w : std::initializer_list<QWidget*>{e->profileBox(), e->tempoBox(), e->metreEdit(), e->keyEdit(), e->sectionsEdit(),
                                                          e->locksEdit(), e->lanesLabel(), e->kitLabel()}) {
            QVERIFY2(w->focusPolicy() != Qt::NoFocus, qPrintable(w->objectName()));
            QVERIFY2(!w->accessibleName().isEmpty(), qPrintable(w->objectName()));
        }
        QCOMPARE(e->markText("tempo"), QStringLiteral("said"));
        QCOMPARE(e->markText("sections"), QStringLiteral("inferred"));
        int saidLines = 0;  // the mark is shown as text beside the field
        for (auto* l : e->findChildren<QLabel*>()) saidLines += l->text() == QStringLiteral("Mark: said");
        QVERIFY(saidLines >= 2);  // profile and tempo
        QVERIFY(e->costLine().contains("0 calls"));  // no AI connected: Write is offline
        QVERIFY(panel.routeText().contains("No AI connected"));
        QCOMPARE(e->tempoBox()->value(), 104.0);
        // an edit: a new brief marked said, its parent the kept brief
        const br::Brief kept = e->brief();
        e->keyEdit()->setText("E dorian");
        emit e->keyEdit()->textEdited("E dorian");
        const br::Brief edited = e->brief();
        QCOMPARE(edited.keyTonic, std::string("E"));
        QCOMPARE(edited.parent, br::briefHash(kept));
        QCOMPARE(e->markText("key"), QStringLiteral("said"));
        e->sectionsEdit()->setText("Intro 8");
        QVERIFY(e->markText("sections").startsWith("unresolved"));
    }

    void briefWriteApply() {
        Song s;
        const std::string main0 = s.mainRevision();
        ProofEPanel panel(*s.svc);
        auto t = scripted({fixture("brief_funk.json"), fixture("write_funk_clean.txt")});
        panel.setTransport(t);
        panel.setSentence(kFunk);
        QVERIFY(panel.routeText().contains("mock, not a real model"));
        QVERIFY(panel.prepareAiBrief());
        QCOMPARE(panel.outboundText().toStdString(), br::interpreterText(kFunk.toStdString()));
        QVERIFY(panel.sendButton()->isEnabled());
        QVERIFY(panel.confirmSend());
        QVERIFY(panel.editor()->hasBrief());
        QVERIFY(panel.write());
        QVERIFY(panel.outboundText().startsWith("VERB create"));
        QVERIFY(!panel.applyButton()->isEnabled());  // nothing sent yet
        QVERIFY(panel.confirmSend());
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("kept"));
        QVERIFY(panel.resultText().contains("Brief comparison: 0 mismatches"));
        QVERIFY(panel.resultText().contains("0 errors"));
        QVERIFY(panel.applyButton()->isEnabled());
        QCOMPARE(s.mainRevision(), main0);
        const std::string chart = panel.run()->chart;
        QVERIFY(panel.apply());
        QVERIFY(s.mainRevision() != main0);
        auto head = s.svc->snapshot("main");
        QCOMPARE(ws::chartproj::chartSourceOf(head.value().envelope.score).value(), chart);
        QVERIFY(!panel.applyButton()->isEnabled());
    }

    // MG-1365 FR-003, the person's way in the studio window: Ask the AI for the brief, then Send once. The preview writes
    // nothing; the send writes one mg.local_share/1 line, before the record of the send, with counts and no words.
    // Planted faults: the local reading left out (the send is refused), the line left out.
    void localReadingIsLoggedBeforeTheBriefSend() {
        Studio st;
        QVERIFY(st.open());
        ProofEPanel* panel = st.verbs->proofE();
        QVERIFY(panel);
        st.verbs->setTransport(scripted({fixture("brief_funk.json")}));
        panel->setSentence(kFunk);
        // The stored events, newest first: how many local-share lines and sends, and where the first of each is.
        struct Seen {
            int lines = 0, sends = 0;
            std::size_t lineAt = 0, sendAt = 0;
            std::string line;
        };
        const auto seen = [&st] {
            Seen out;
            auto reader = st.song().store().read();
            const auto events = reader.value()->events(100000).value();
            for (std::size_t i = 0; i < events.size(); ++i) {
                if (events[i].kind == orch::sentence::kLocalShareEvent) ++out.lines, out.lineAt = i, out.line = events[i].payload;
                if (events[i].kind == orch::chartpatch::kRepairSentEvent) ++out.sends, out.sendAt = i;
            }
            return out;
        };
        auto* ask = panel->findChild<QPushButton*>("proofEAiBrief");
        QVERIFY(ask && ask->isEnabled());
        ask->click();
        QVERIFY2(panel->sendButton()->isEnabled(), qPrintable(panel->statusText()));
        QCOMPARE(seen().lines, 0);  // the preview alone sends and writes nothing
        QCOMPARE(seen().sends, 0);
        panel->sendButton()->click();
        QVERIFY2(panel->editor()->hasBrief(), qPrintable(panel->statusText()));
        const Seen after = seen();
        QCOMPARE(after.lines, 1);
        QCOMPARE(after.sends, 1);
        QVERIFY(after.lineAt > after.sendAt);  // newest first: the line is the older of the two
        const auto line = Json::parse(after.line);
        QVERIFY(line.ok());
        const auto local = br::localBrief(kFunk.toStdString());
        QVERIFY(local.ok() && !local.value().explicitFields.empty());
        QCOMPARE(line.value()["schema"].asString(), std::string(orch::sentence::kLocalShareSchema));
        QCOMPARE(line.value()["run"].asString(), panel->run()->id);
        QCOMPARE(line.value()["explicit_fields"].asInt(), static_cast<std::int64_t>(local.value().explicitFields.size()));
        QCOMPARE(line.value()["total_fields"].asInt(), static_cast<std::int64_t>(br::briefFields().size()));
        QCOMPARE(line.value()["sentence_chars"].asInt(), static_cast<std::int64_t>(kFunk.size()));
        QVERIFY(line.value()["share"].asDouble() > 0.0 && line.value()["share"].asDouble() < 1.0);
        for (const char* word : {"funk", "slap", "bass", "horn"}) QVERIFY2(after.line.find(word) == std::string::npos, word);
    }

    // MG-4253: the window names a drum row that was filled with rests before the person decides to keep the song.
    // Planted fault: the line left out of the result (only the number of warnings is shown).
    void filledDrumRowIsNamed() {
        Song s;
        std::string reply = fixture("write_funk_clean.txt");
        const std::string row = "snare .... X... .... X...";
        QVERIFY(reply.find(row) != std::string::npos);
        reply.insert(reply.find(row) + row.size(), " ....");
        ProofEPanel panel(*s.svc);
        panel.setTransport(scripted({fixture("brief_funk.json"), reply}));
        panel.setSentence(kFunk);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(panel.confirmSend());
        QVERIFY(panel.write());
        QVERIFY(panel.confirmSend());
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("kept"));
        QVERIFY2(panel.resultText().contains(QStringLiteral("Warning: chart.count.bar_steps: line ")) &&
                     panel.resultText().contains(QStringLiteral("the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars")),
                 qPrintable(panel.resultText()));
        QVERIFY(panel.applyButton()->isEnabled());
    }

    void repairConfirmAndDiscard() {
        Song s;
        const std::string main0 = s.mainRevision();
        ProofEPanel panel(*s.svc);
        panel.setTransport(scripted({fixture("brief_industrial.json"), fixture("write_industrial_error.txt"), fixture("repair_industrial.txt")}));
        QStringList shown;
        panel.setRepairConfirm([&](const QString& request) {
            shown << request;
            return true;
        });
        panel.setSentence(kMetal);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(panel.confirmSend());
        QVERIFY(panel.write());
        QVERIFY(panel.confirmSend());
        QCOMPARE(shown.size(), 1);  // the one repair send, previewed and confirmed
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("kept"));
        QVERIFY(panel.resultText().contains("Repair: repaired"));
        panel.cancelResult();
        QCOMPARE(s.mainRevision(), main0);
        QVERIFY(!panel.applyButton()->isEnabled());
        QVERIFY(!panel.apply());
        QCOMPARE(s.mainRevision(), main0);
    }

    // MG-4369 FR-007: on the person's way (Get AI brief, Write with its repair) a call that Claude Code repeated by itself
    // is said in the panel's status; a send without repeats says nothing of them.
    void repeatsAreSaidOnTheBriefPanel() {
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<RepeatingTransport>(
            scripted({fixture("brief_industrial.json"), fixture("write_industrial_error.txt"), fixture("repair_industrial.txt")}), std::set<int>{1, 3});
        panel.setTransport(t);
        panel.setRepairConfirm([](const QString&) { return true; });
        panel.setSentence(kMetal);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(panel.confirmSend());
        QVERIFY2(panel.statusText().contains(QStringLiteral("Claude Code repeated the request 2 times by itself (call 1)")), qPrintable(panel.statusText()));
        QVERIFY(panel.write());
        QVERIFY(panel.confirmSend());
        QCOMPARE(t->calls, 3);  // the Write and its one repair
        QVERIFY2(panel.statusText().contains(QStringLiteral("(call 3)")), qPrintable(panel.statusText()));
        QVERIFY(!panel.statusText().contains(QStringLiteral("(call 1)")));  // said for its own send only
        QVERIFY(!panel.statusText().contains(QStringLiteral("(call 2)")));
        // a send without repeats says nothing of them
        Song s2;
        ProofEPanel quiet(*s2.svc);
        quiet.setTransport(scripted({fixture("brief_industrial.json")}));
        quiet.setSentence(kMetal);
        QVERIFY(quiet.prepareAiBrief());
        QVERIFY(quiet.confirmSend());
        QVERIFY(!quiet.statusText().contains(QStringLiteral("repeated the request")));
    }

    void declinedRepairKeepsApplyOff() {
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setTransport(scripted({fixture("brief_industrial.json"), fixture("write_industrial_error.txt")}));
        panel.setRepairConfirm([](const QString&) { return false; });
        panel.setSentence(kMetal);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(panel.confirmSend());
        QVERIFY(panel.write());
        QVERIFY(!panel.confirmSend());
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("declined"));
        QVERIFY(!panel.applyButton()->isEnabled());
    }

    // MG-4132 FR-007 (the person's way): the brief editor in the AI verbs tab has a song ready (offline, then the AI's);
    // the person changes a note and presses Apply at once. The edit is stored first and stays; Apply is refused because
    // the song changed after the song was made.
    void applyStoresPendingEditsFirst() {
        // refused (reader round 2-d): another writer stored a newer version under the edit, so the save is refused.
        for (const auto [ai, refused] : {std::pair{false, false}, std::pair{true, false}, std::pair{false, true}, std::pair{true, true}}) {
            Studio st;
            QVERIFY(st.open());
            ProofEPanel* panel = st.verbs->proofE();
            QVERIFY(panel);
            if (ai) st.verbs->setTransport(scripted({fixture("write_funk_clean.txt")}));
            panel->setSentence(kFunk);
            QVERIFY(panel->localBrief());
            QVERIFY2(panel->write(), qPrintable(panel->statusText()));
            if (ai) {
                QVERIFY(panel->confirmSend());
                QCOMPARE(QString::fromStdString(panel->run()->outcome), QStringLiteral("kept"));
            }
            QVERIFY(panel->applyButton()->isEnabled());
            QVERIFY(st.softer());
            QCOMPARE(st.storedVelocity(), 90);  // not stored yet
            if (refused) {
                auto& svc = *st.w->document()->workspaceService();
                auto other = ws::DocumentBridge::attach(svc);
                QVERIFY(other.ok());
                Composition c = other.value().score();
                c.title += " (other writer)";
                QVERIFY(other.value().edit(c, "other writer").ok());
                const std::string theirs = svc.snapshot("main").value().revision.id.str();
                QVERIFY(!panel->apply());
                QVERIFY2(panel->statusText().contains("were not saved") && panel->statusText().contains("still in the window") &&
                             panel->statusText().contains("stays for Apply"),
                         qPrintable(panel->statusText()));
                QCOMPARE(svc.snapshot("main").value().revision.id.str(), theirs);  // nothing applied
                QCOMPARE(st.storedVelocity(), 90);
                QVERIFY(st.w->document()->hasPendingEdits());
                QCOMPARE(st.w->document()->comp().tracks[0].notes[0].velocity, 41);  // still in the window
                QVERIFY(panel->applyButton()->isEnabled());
                continue;
            }
            QVERIFY(!panel->apply());
            QVERIFY2(panel->statusText().contains("candidate.stale"), qPrintable(panel->statusText()));
            QCOMPARE(st.storedVelocity(), 41);  // stored before Apply was judged
            QString why;
            QVERIFY(st.w->document()->flushAutosave(&why));
            QCOMPARE(st.storedVelocity(), 41);  // and never thrown away
            QCOMPARE(st.w->document()->comp().tracks[0].notes[0].velocity, 41);
        }
    }

    // When the pending edits cannot be stored, Apply does not run, says why and keeps the song made.
    void applyNotRunWhenEditsCannotBeStored() {
        Song s;
        const std::string main0 = s.mainRevision();
        ProofEPanel panel(*s.svc);
        panel.setSentence(kFunk);
        QVERIFY(panel.localBrief());
        QVERIFY(panel.write());  // offline: no backend
        panel.setBeforeWrite([] { return QStringLiteral("Your latest edits could not be saved yet; save them first."); });
        QVERIFY(!panel.apply());
        QVERIFY2(panel.statusText().startsWith("Your latest edits could not be saved yet") && panel.statusText().contains("stays for Apply"),
                 qPrintable(panel.statusText()));
        QCOMPARE(s.mainRevision(), main0);
        QVERIFY(panel.applyButton()->isEnabled());
        panel.setBeforeWrite({});
        QVERIFY(panel.apply());
        QVERIFY(s.mainRevision() != main0);
    }

    void editAfterResultIsStale() {
        Song s;
        const std::string main0 = s.mainRevision();
        ProofEPanel panel(*s.svc);
        panel.setTransport(scripted({fixture("write_funk_clean.txt")}));
        panel.setSentence(kFunk);
        QVERIFY(panel.localBrief());  // local brief: 0 calls
        QVERIFY(panel.write());
        QVERIFY(panel.confirmSend());
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("kept"));
        panel.editor()->tempoBox()->setValue(110);
        QVERIFY(!panel.apply());
        QVERIFY(panel.statusText().contains("candidate.stale"));
        QCOMPARE(s.mainRevision(), main0);
    }

    void openSendBlocksUntilClosed() {  // M1: an unknown outcome blocks every new run until the person closes it
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<CancelledTransport>();
        panel.setTransport(t);
        panel.setSentence(kFunk);
        QVERIFY(panel.localBrief());
        QVERIFY(panel.write());
        QVERIFY(!panel.confirmSend());
        QCOMPARE(t->calls, 1);
        QVERIFY(panel.closeSendButton()->isEnabled());
        QVERIFY(!panel.write());  // a new run is refused
        QVERIFY(panel.statusText().contains("proof_e.open_send"));
        QCOMPARE(t->calls, 1);  // nothing resent
        QCOMPARE(panel.closeSendButton()->text(), QStringLiteral("Close the open send"));  // MG-5256: as the sentence after Stop names it
        QTest::mouseClick(panel.closeSendButton(), Qt::LeftButton);
        QVERIFY(panel.statusText().startsWith("Closed 1 send whose outcome is not known. "));
        QVERIFY(!panel.closeSendButton()->isEnabled());
        QVERIFY(panel.write());  // the person starts a new run
        QCOMPARE(t->calls, 1);
    }

    void closedMidSend() {  // M2: the panel goes away while its send runs; nothing touches it afterwards
        Song s;
        auto* panel = new ProofEPanel(*s.svc);
        auto t = std::make_shared<SlowTransport>();
        panel->setTransport(t);
        panel->setSentence(kFunk);
        QVERIFY(panel->localBrief());
        QVERIFY(panel->write());
        QPointer<ProofEPanel> guard(panel);
        QTimer::singleShot(100, [&] {
            QVERIFY(t->started.load());
            QVERIFY(!panel->write());  // refused while the send runs
            QVERIFY(!panel->localBrief());
            delete panel;
        });
        QVERIFY(!panel->confirmSend());
        QVERIFY(guard.isNull());
        QVERIFY(t->stop.load());  // the transport was cancelled
        auto open = orch::sentence::openSongSends(*s.svc);  // the cancelled send stays open for the person to close
        QVERIFY(open.ok() && open.value().size() == 1);
    }

    // MG-4046: a send with repairs brings several replies; the message names the last and the result text lists all.
    void everyReplyOfASendIsListed() {
        const std::string brief = fixture("brief_industrial.json"), bad = fixture("write_industrial_error.txt");
        for (const bool declined : {true, false}) {
            for (const bool firstSaved : {true, false}) {
                QTemporaryDir tmp;
                Song s;
                const std::string main0 = s.mainRevision();
                ProofEPanel panel(*s.svc);
                auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{brief}, {bad, true, false, firstSaved}, {"no repair here"}});
                panel.setTransport(t);
                int asked = 0;
                panel.setRepairConfirm([&](const QString&) { return !declined && asked++ == 0; });
                panel.setSentence(kMetal);
                QVERIFY(panel.prepareAiBrief());
                QVERIFY(panel.confirmSend());
                QVERIFY(panel.write());
                QVERIFY(!panel.confirmSend());
                QCOMPARE(t->calls, declined ? 2 : 3);
                const QString draft = QString::fromStdString(panel.run()->branch);
                const QString first = firstSaved ? savedIn(t->file(2)) : textUnsaved(draft), last = declined ? first : savedIn(t->file(3));
                // MG-4260: the song is stored on the draft line, and both texts say so. Planted fault: "Nothing was kept".
                QVERIFY2(panel.statusText().startsWith("The song cannot be applied (") && panel.statusText().endsWith(' ' + last), qPrintable(panel.statusText()));
                for (const QString& said : {panel.statusText(), panel.resultText()}) {
                    QVERIFY2(said.contains(QStringLiteral("The AI's song is stored on the draft line %1 of the open song. A portable archive of the song holds it too.").arg(draft)), qPrintable(said));
                    QVERIFY(!said.contains("Nothing was kept"));
                }
                QVERIFY(s.svc->snapshot(draft.toStdString()).ok());
                QCOMPARE(panel.resultText().contains("Reply 1: " + first), !declined);
                QCOMPARE(panel.resultText().contains("Reply 2: " + last), !declined);
                QVERIFY(!panel.resultText().contains("Reply 3"));
                QVERIFY2(!panel.resultText().contains("call-1.txt"), "the brief was an earlier send, and it was used");
                QCOMPARE(panel.replyFolderButton()->isHidden(), declined && !firstSaved);
                QCOMPARE(s.mainRevision(), main0);
            }
        }
    }

    void failedOrStoppedSendWithText() {
        for (const bool cancelled : {false, true})
            for (const bool write : {false, true}) {
                QTemporaryDir tmp;
                Song s;
                ProofEPanel panel(*s.svc);
                auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{"half a reply", false, cancelled}});
                panel.setTransport(t);
                panel.setSentence(kFunk);
                if (write) QVERIFY(panel.localBrief() && panel.write());
                else QVERIFY(panel.prepareAiBrief());
                QVERIFY(!panel.confirmSend());
                QVERIFY2(panel.statusText().contains(cancelled ? "proof_e.send_cancelled" : "proof_e.send_failed"), qPrintable(panel.statusText()));
                // A30: a cancelled brief says once that it is never sent again
                if (cancelled && !write) QVERIFY2(!panel.statusText().contains("It is not resent"), qPrintable(panel.statusText()));
                QVERIFY2(panel.statusText().endsWith(' ' + savedIn(t->file(1))), qPrintable(panel.statusText()));
                QVERIFY(!panel.replyFolderButton()->isHidden());
                QCOMPARE(t->calls, 1);
            }
    }

    // MG-5256: a reply had arrived before the Stop: the approved sentence, then where the reply is.
    void stoppedAfterTheReplyArrived() {
        for (const bool write : {false, true}) {
            QTemporaryDir tmp;
            Song s;
            ProofEPanel panel(*s.svc);
            auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{"half a reply", false, true}});
            t->left = true;
            panel.setTransport(t);
            panel.setSentence(kFunk);
            if (write) QVERIFY(panel.localBrief() && panel.write());
            else QVERIFY(panel.prepareAiBrief());
            QVERIFY(!panel.confirmSend());
            QCOMPARE(panel.statusText(), kCancelledAfterSend + ' ' + savedIn(t->file(1)));
        }
    }

    // MG-5256: one and several; "they had been sent" only when that is known of all of them.
    void closedSendsWords() {
        const auto text = [](int closed, int left) { return QString::fromStdString(orch::sentence::closedSendsText(closed, left)); };
        const QString end = QStringLiteral("Nothing was sent again; you can start a new run.");
        QCOMPARE(text(1, 1), "Closed 1 send whose outcome is not known. It had already been sent, so it may still be charged. " + end);
        QCOMPARE(text(1, 0), "Closed 1 send whose outcome is not known. " + end);
        QCOMPARE(text(3, 3), "Closed 3 sends whose outcome is not known. They had already been sent, so they may still be charged. " + end);
        QCOMPARE(text(3, 0), "Closed 3 sends whose outcome is not known. " + end);
        QCOMPARE(text(3, 1), "Closed 3 sends whose outcome is not known. A request had already been sent, so it may still be charged. " + end);
    }

    // MG-4784: the brief, the Write or the repair is stopped; the song is opened again and the send is closed. A possible charge is
    // named only when the request had left. Planted faults: the words of before; the record doesn't hold that the request had left.
    void stopNamesTheCharge() {
        const QString charged = QStringLiteral("A request had already been sent, so it may still be charged.");
        const QString unsent = QStringLiteral("you stopped it before it left");  // MG-4805: recorded as not sent, not counted, nothing to close
        const SavingTransport::Answer stopped{"", false, true};
        enum class Step { Brief, Write, Repair };
        for (const bool left : {false, true})
            for (const Step step : {Step::Brief, Step::Write, Step::Repair}) {
                QTemporaryDir tmp;
                Song s;
                {
                    ProofEPanel panel(*s.svc);
                    Answers answers{stopped};
                    if (step == Step::Repair) answers = {{fixture("brief_industrial.json")}, {fixture("write_industrial_error.txt")}, stopped};
                    auto t = std::make_shared<SavingTransport>(tmp.path(), answers);
                    t->left = left;
                    panel.setTransport(t);
                    panel.setRepairConfirm([](const QString&) { return true; });
                    panel.setSentence(step == Step::Repair ? kMetal : kFunk);
                    if (step == Step::Write) {
                        QVERIFY(panel.localBrief() && panel.write());
                    } else {
                        QVERIFY(panel.prepareAiBrief());
                        if (step == Step::Repair) QVERIFY(panel.confirmSend() && panel.write());
                    }
                    QVERIFY(!panel.confirmSend());
                    QCOMPARE(t->calls, static_cast<int>(answers.size()));
                    const QString text = panel.statusText();
                    QCOMPARE(panel.run()->sends, static_cast<int>(answers.size()) - (left ? 0 : 1));
                    if (step == Step::Repair) {
                        QCOMPARE(text.contains("Cancelled. " + charged), left);
                        QCOMPARE(text.contains(unsent) && text.contains("ai.verb.stopped"), !left);
                        QCOMPARE(text.contains("proof_e.repair_cancelled"), left);
                        QCOMPARE(panel.resultText().contains("Cancelled. " + charged), left);
                    } else {
                        QCOMPARE(text, left ? kCancelledAfterSend : kStoppedBefore);  // MG-5256
                        QCOMPARE(panel.run()->code, std::string(left ? "proof_e.send_cancelled" : "ai.verb.stopped"));
                    }
                }
                auto again = ws::WorkspaceService::open(s.store);
                QVERIFY(again.ok());
                ProofEPanel panel(again.value());
                QCOMPARE(panel.closeOpenSends(), left);
                if (left) QCOMPARE(panel.statusText(), QStringLiteral("Closed 1 send whose outcome is not known. It had already been sent, so it may still be charged. "
                                                                      "Nothing was sent again; you can start a new run."));  // MG-5256
            }
    }

    void usedReplyIsNotNamed() {
        QTemporaryDir tmp;
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{"no brief"}, {fixture("brief_funk.json")}, {fixture("write_funk_clean.txt")}});
        panel.setTransport(t);
        panel.setSentence(kFunk);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(!panel.confirmSend());
        QVERIFY(!panel.replyFolderButton()->isHidden());
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(!panel.replyFolderButton()->isHidden());  // it holds until the next send starts
        QVERIFY(panel.confirmSend());
        QVERIFY(panel.replyFolderButton()->isHidden());
        QVERIFY2(!panel.statusText().contains("saved in"), qPrintable(panel.statusText()));
        QVERIFY(panel.write());
        QVERIFY(panel.confirmSend());
        QCOMPARE(QString::fromStdString(panel.run()->outcome), QStringLiteral("kept"));
        QVERIFY(panel.replyFolderButton()->isHidden());
        QVERIFY(!panel.statusText().contains("saved in") && !panel.resultText().contains("saved in"));
    }

    void privatePartsRemoved() {
        QTemporaryDir tmp;
        Song s;
        ProofEPanel panel(*s.svc);
        auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{"no brief", true, false, true, false}});
        panel.setTransport(t);
        panel.setSentence(kFunk);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(!panel.confirmSend());
        const QString words = QStringLiteral(" The reply is saved in %1, with file paths, addresses and keys removed.").arg(QDir::toNativeSeparators(t->file(1)));
        QVERIFY2(panel.statusText().endsWith(words), qPrintable(panel.statusText()));
    }

    void savedReplyThatIsGone() {
        QTemporaryDir tmp;
        // The backend names a file, but it is gone when the message is made.
        class Gone : public SavingTransport {
        public:
            using SavingTransport::SavingTransport;
            VerbSendResult send(const ai::verbs::VerbRequest& request) override {
                VerbSendResult r = SavingTransport::send(request);
                QFile::remove(file(1));
                return r;
            }
        };
        {
            Song s;
            ProofEPanel panel(*s.svc);
            auto t = std::make_shared<Gone>(tmp.path(), Answers{{"no brief"}});
            panel.setTransport(t);
            panel.setSentence(kFunk);
            QVERIFY(panel.prepareAiBrief());
            QVERIFY(!panel.confirmSend());
            QVERIFY2(panel.statusText().endsWith(' ' + kUnsaved) && !panel.statusText().contains("call-1"), qPrintable(panel.statusText()));
            QVERIFY(panel.replyFolderButton()->isHidden());
        }
        // The folder is gone, or the system refuses, when the button is used.
        for (const bool gone : {true, false}) {
            Song s;
            ProofEPanel panel(*s.svc);
            auto t = std::make_shared<SavingTransport>(tmp.path(), Answers{{"no brief"}});
            panel.setTransport(t);
            int asked = 0;
            panel.setFolderOpener([&](const QString&) {
                ++asked;
                return false;
            });
            panel.setSentence(kFunk);
            QVERIFY(panel.prepareAiBrief());
            QVERIFY(!panel.confirmSend());
            if (gone) QVERIFY(QDir(t->folder()).removeRecursively());
            panel.replyFolderButton()->click();
            QCOMPARE(asked, gone ? 0 : 1);
            QCOMPARE(panel.statusText(), QStringLiteral("The folder %1 could not be opened.").arg(QDir::toNativeSeparators(t->folder())));
        }
    }

    void longPathWraps() {
        QTemporaryDir tmp;
        QString deep = tmp.path();
        for (int i = 0; i < 6; ++i) deep += QStringLiteral("/folder-number-%1").arg(i);
        int width[2];
        for (const bool saved : {false, true}) {
            Song s;
            ProofEPanel panel(*s.svc);
            panel.setTransport(std::make_shared<SavingTransport>(deep, Answers{{"no brief", true, false, saved}}));
            panel.setSentence(kFunk);
            QVERIFY(panel.prepareAiBrief());
            QVERIFY(!panel.confirmSend());
            QCOMPARE(panel.statusText().contains("folder-number-5"), saved);
            panel.replyFolderButton()->hide();  // the text is what is measured
            for (auto* box : panel.findChildren<AiAnswerBox*>()) box->hide();  // MG-4260: it is there only when no file is
            width[saved] = panel.minimumSizeHint().width();
        }
        QVERIFY2(width[1] <= width[0], qPrintable(QStringLiteral("%1 > %2").arg(width[1]).arg(width[0])));
    }

    void sendWithoutText() {
        for (const bool cancelled : {false, true}) {
            QTemporaryDir tmp;
            Song s;
            ProofEPanel panel(*s.svc);
            panel.setTransport(std::make_shared<SavingTransport>(tmp.path(), Answers{{"", false, cancelled}}));
            panel.setSentence(kFunk);
            QVERIFY(panel.prepareAiBrief());
            QVERIFY(!panel.confirmSend());
            if (cancelled) QCOMPARE(panel.statusText(), kStoppedBefore);  // MG-5256
            else QVERIFY2(panel.statusText().startsWith("The AI brief did not arrive (") && panel.statusText().endsWith("It is not resent."), qPrintable(panel.statusText()));
            QVERIFY(panel.replyFolderButton()->isHidden());
        }
    }

    // MG-4310: a metre that the text names but does not give stops the offline Write too, until the person sets it.
    void offlineWriteWaitsForTheMetre() {
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setSentence("funk in seven at 104 BPM");
        QVERIFY(panel.localBrief());
        QVERIFY(panel.editor()->markText("metre_map").contains("\"in seven\" in the text is not read as a metre"));
        QVERIFY(!panel.write());
        QVERIFY(!panel.offlineResult());
        QVERIFY2(panel.statusText().contains("brief.unresolved") && panel.statusText().contains("in seven"), qPrintable(panel.statusText()));
        auto* metre = panel.editor()->metreEdit();
        metre->selectAll();
        QTest::keyClicks(metre, "waltz");  // no metre: never composed in the old one
        QVERIFY(!panel.write());
        QVERIFY2(panel.statusText().contains("cannot read the metre"), qPrintable(panel.statusText()));
        metre->selectAll();
        QTest::keyClicks(metre, "4/4");  // the value that was shown: it answers the open row
        QVERIFY2(panel.write(), qPrintable(panel.statusText()));
        QVERIFY(panel.offlineResult());
        QVERIFY(panel.run() == nullptr);
    }

    void offlineWriteAnnounced() {
        Song s;
        const std::string main0 = s.mainRevision();
        ProofEPanel panel(*s.svc);
        panel.setSentence(kMetal);
        QVERIFY(panel.localBrief());
        QVERIFY(panel.write());
        QVERIFY(panel.offlineResult());
        QVERIFY(panel.run() == nullptr);  // no run, no send
        QVERIFY(panel.outboundText().isEmpty());
        QVERIFY(panel.resultText().startsWith("OFFLINE"));
        QVERIFY(panel.resultText().contains("stands in"));
        QVERIFY(panel.statusText().contains("offline"));
        QCOMPARE(s.mainRevision(), main0);
        QVERIFY(panel.apply());
        auto head = s.svc->snapshot("main");
        QCOMPARE(head.value().envelope.score.metadata.at("proof_e.route"), std::string("offline"));
        QVERIFY(!head.value().envelope.score.tracks.empty());
    }

    // MG-1696 FR-004, FR-005: an engine that can't write a section is named in the offline result, and the song holds no word of it.
    // The funk preset's guitar engine needs two bars, so a section of one bar goes to another engine.
    void offlineWriteNamesTheEnginesThatStoodIn() {
        Song s;
        ProofEPanel panel(*s.svc);
        panel.setSentence(kFunk);
        QVERIFY(panel.localBrief());
        br::Brief b = panel.editor()->brief();
        b.sections = {{"intro", 4}, {"turn", 1}, {"verse", 8}};
        panel.editor()->setBrief(b);
        const auto plan = br::offlineRequest(panel.editor()->brief());
        QVERIFY2(plan.ok(), plan.ok() ? "" : plan.error().message.c_str());
        gen::ComposeReport report;
        QVERIFY(gen::composeSong(plan.value().request, &report).ok());
        QVERIFY(!report.fallbacks.empty());
        QVERIFY2(panel.write(), qPrintable(panel.statusText()));
        const QStringList lines = panel.resultText().split(QLatin1Char('\n'));
        for (const auto& f : report.fallbacks) {
            QCOMPARE(QString::fromStdString(f.section), QStringLiteral("turn"));
            const QString line = QString::fromStdString(shell::fallbackNoticeLine(f));
            QVERIFY2(line.contains(" was asked for") && lines.count(line) == 1, qPrintable(line + "\n---\n" + panel.resultText()));
        }
        QVERIFY(panel.apply());
        const auto head = s.svc->snapshot("main");
        QVERIFY(head.ok());
        for (const auto& [key, value] : head.value().envelope.score.metadata) QVERIFY2(value.find("was asked for") == std::string::npos, key.c_str());
    }
};

MG_QTEST_MAIN(test_proof_e_gui, TestProofEGui)
#include "test_proof_e_gui.moc"
