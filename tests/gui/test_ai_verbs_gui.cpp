// MG-3589 studio AI verbs panel (offscreen, T013). Every backend here is a mock: the scripted ModelProvider through
// ModelProviderVerbTransport, or a blocking test transport for Cancel; nothing reaches a real model or a network. Rows:
// section edit reaches the preview in 3 actions after the bars are selected (sentence, Prepare, Send) and changes the
// song only on Apply, with one "applied" outcome carrying the call record id; Ask shows bar links, never writes; an
// ambiguity question blocks the send and is never sent; a decline changes nothing; Cancel stops the call and writes
// nothing; Apply after the song moved is refused and nothing is overwritten; Ask after a manual edit sends the current
// notes as MGL with the out-of-date line while edit verbs are refused before sending; Create applies a new chart song.
// MG-4133: a controller-only and a bend-only edit are kept, applied and undone; a no-op is still refused; a reply the
// store cannot keep stays readable with its reason and is never sent again.
// MG-4260: a new song with only remarks is applied with its remarks named; every refused answer is shown whole and saved on
// request; a paid answer (a stand-in that reports isMock() false; nothing real is called) is dropped only after a question.
#include "mg_test_main.h"
#include <QApplication>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QFile>
#include <QPlainTextEdit>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTimer>
#include <QDockWidget>
#include <QScrollArea>
#include <QTabWidget>
#include <QFutureWatcher>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
#include <sstream>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include "accessible_naming.h"
#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "midigenesis/ai/claude_cli.h"
#include "candidate_flow_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace cp = mg::ws::chartproj;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

std::string filled(const std::string& name, const v::VerbRequest& r, const std::string& removed) {
    std::string ctx = "BEGIN CONTEXT BEFORE\n";
    for (const auto& l : r.contextBefore) ctx += l + "\n";
    ctx += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
    for (const auto& l : r.contextAfter) ctx += l + "\n";
    ctx += "END CONTEXT";
    std::string t = replaceAll(fixture("replies/" + name), "{{CONTEXT}}", ctx);
    t = replaceAll(t, "{{PLACEMENT}}", r.placements.front().substr(0, r.placements.front().find(' ')));
    return replaceAll(t, "{{REMOVED}}", removed);
}

// MG-4133: the same mock, with its provider handed out so a test can count the requests sent.
std::shared_ptr<ModelProviderVerbTransport> counted(const std::string& reply, std::shared_ptr<ai::ScriptedModelProvider>& provider) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "call-mock-1";
    provider = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
    return std::make_shared<ModelProviderVerbTransport>(provider, QStringLiteral("Mock Claude Code"), 1024);
}

std::shared_ptr<ModelProviderVerbTransport> mock(const std::string& reply) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "call-mock-1";
    auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
    return std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock Claude Code"), 1024);
}

// MG-4369: a transport whose result says that Claude Code repeated the request twice by itself (as the CLI route fills it
// from the call record's repeats block).
class RepeatedTransport : public VerbTransport {
public:
    explicit RepeatedTransport(std::shared_ptr<VerbTransport> inner) : inner_(std::move(inner)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return inner_->isMock(); }
    VerbSendResult send(const v::VerbRequest& r) override {
        VerbSendResult out = inner_->send(r);
        ai::CliRepeatLine a, b;
        a.attempt = 1;
        a.error = "unknown";
        b.attempt = 2;
        b.error = "rate_limit";
        b.status = 429;
        out.repeatsNote = ai::cliRepeatsSentence({a, b});
        return out;
    }
    void cancel() override { inner_->cancel(); }

private:
    std::shared_ptr<VerbTransport> inner_;
};

// MG-4929: runs `whenNamed` once when its name is read. Apply reads it for the new song's author, after its check of the open song and
// before the store: the last moment at which another version can arrive.
class NamedLateTransport : public VerbTransport {
public:
    explicit NamedLateTransport(std::shared_ptr<VerbTransport> inner) : inner_(std::move(inner)) {}
    QString label() const override {
        if (const auto run = std::exchange(whenNamed, nullptr)) run();
        return inner_->label();
    }
    bool isMock() const override { return inner_->isMock(); }
    VerbSendResult send(const v::VerbRequest& r) override { return inner_->send(r); }
    void cancel() override { inner_->cancel(); }
    mutable std::function<void()> whenNamed;

private:
    std::shared_ptr<VerbTransport> inner_;
};

// Blocks until cancelled (bounded), then reports a cancelled call.
class BlockingTransport : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("Blocking mock"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const v::VerbRequest&) override {
        started = true;
        for (int i = 0; i < 500 && !stop; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
        VerbSendResult r;
        r.callRecordId = "call-blocked";
        r.cancelled = stop.load();
        r.failureCode = r.cancelled ? "" : "test.timeout";
        return r;
    }
    void cancel() override { stop = true; }
    std::atomic<bool> started{false}, stop{false};
};

// MG-4260: a stand-in for a paid route. It reports isMock() false so that the panel treats its answers as paid.
class PaidStandIn : public VerbTransport {
public:
    explicit PaidStandIn(std::string reply, QString file = {}) {
        result.ok = true;
        result.reply = std::move(reply);
        result.callRecordId = "paid-1";
        result.replyFile = file.toStdString();
        result.replyFileComplete = !file.isEmpty();
    }
    QString label() const override { return QStringLiteral("Paid stand-in"); }
    bool isMock() const override { return false; }
    VerbSendResult send(const v::VerbRequest&) override {
        ++sends;
        return result;
    }
    void cancel() override {}
    VerbSendResult result;
    std::atomic<int> sends{0};
};

// MG-4740: a backend with a question of its own before the send: `whileAsked` runs in the window's thread, then the request goes on.
class AskingTransport : public VerbTransport {
public:
    AskingTransport(std::shared_ptr<VerbTransport> inner, std::function<void()> whileAsked) : inner_(std::move(inner)), asked_(std::move(whileAsked)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return inner_->isMock(); }
    VerbSendResult send(const v::VerbRequest& r) override {
        QMetaObject::invokeMethod(qApp, asked_, Qt::BlockingQueuedConnection);
        text = r.text;
        return inner_->send(r);
    }
    void cancel() override { inner_->cancel(); }
    std::string text;  // of the last request

private:
    std::shared_ptr<VerbTransport> inner_;
    std::function<void()> asked_;
};

// Runs `then` in the window's thread after the AI got the request and before its answer reaches the panel.
class AfterSendTransport : public VerbTransport {
public:
    AfterSendTransport(std::shared_ptr<VerbTransport> inner, std::function<void()> then) : inner_(std::move(inner)), then_(std::move(then)) {}
    QString label() const override { return inner_->label(); }
    bool isMock() const override { return inner_->isMock(); }
    VerbSendResult send(const v::VerbRequest& r) override {
        VerbSendResult out = inner_->send(r);
        QMetaObject::invokeMethod(qApp, then_, Qt::BlockingQueuedConnection);
        return out;
    }
    void cancel() override { inner_->cancel(); }

private:
    std::shared_ptr<VerbTransport> inner_;
    std::function<void()> then_;
};

std::string bytesOf(const QString& path) {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll().toStdString() : std::string("(no file)");
}

const std::string kBarRow = "snare .... X... .... X...\n", kShortRow = "snare .... X... .... X... ....\n";
std::string shortSong() { return replaceAll(fixture("replies/create_valid.txt"), kBarRow, kShortRow); }
std::string wrongSong() { return replaceAll(shortSong(), "SECTION \"Bridge\"", "WOBBLE\nSECTION \"Bridge\""); }

bool createWith(AiVerbPanel& panel, std::shared_ptr<VerbTransport> t) {
    panel.setTransport(std::move(t));
    panel.setVerb(v::Verb::Create);
    panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    return panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 10000);
}

std::vector<std::tuple<Tick, int, int, Tick>> soundingNotes(const Composition& c) {
    std::vector<std::tuple<Tick, int, int, Tick>> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out.emplace_back(n.start, n.pitch, n.velocity, n.duration);
    std::sort(out.begin(), out.end());
    return out;
}

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> own;
    ws::WorkspaceService* svc = nullptr;
    explicit Song(bool withChart = true) {
        own.emplace(ws::WorkspaceService::create(store, "verbs-gui").take());
        svc = &*own;
        if (withChart) importChart();
    }
    explicit Song(ws::WorkspaceService& song) : svc(&song) { importChart(); }  // the studio window's song
    void importChart() {
        ws::Actor person = ws::Actor::user();
        person.fileImport = true;
        (void)cp::importChart(*svc, "main", fixture("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person);
    }
    Composition score() { return svc->snapshot("main").value().envelope.score; }
    std::string hash() { return edit::canonicalEventHash(score()); }
    Tick bar(int b) { return score().timeMap.barToTick(b - 1); }
};

v::VerbScope drums(Song& s) {
    v::VerbScope sc;
    sc.occurrenceId = "s2";
    sc.lanes = {"KICK", "SNARE", "HATS"};
    sc.begin = s.bar(5);
    sc.end = s.bar(9);
    return sc;
}

// MG-4133: a controller or bend in a KIT pattern reaches every drum lane, so its scope holds all six.
v::VerbScope kit(Song& s) {
    v::VerbScope sc = drums(s);
    sc.lanes = {"KICK", "SNARE", "HATS", "CYM", "TOMS", "MACH"};
    return sc;
}

// The request the panel will build (the same inputs give the same bytes) and the reply with the echoed blocks filled.
std::string sectionReply(Song& s, const std::string& name, const std::optional<v::VerbScope>& scope = std::nullopt,
                         const std::string& sentence = "make the drums half-time here") {
    const Composition base = s.score();
    auto head = s.svc->snapshot("main").value();
    v::VerbInput in;
    in.privateMarks = [] { return mg::PrivateMarks{}; };
    in.verb = v::Verb::SectionEdit;
    in.sentence = sentence;
    in.baseRevision = head.revision.id.str();
    in.baseToken = head.token.str();
    in.song = &base;
    in.scope = scope ? *scope : drums(s);
    const auto req = *v::buildVerbRequest(in).value().request;
    auto probe = v::checkVerbReply(req, &base, filled(name, req, "none"));
    std::string removed = "none";
    if (probe.ok() && !probe.value().removedEvents.empty()) {
        removed.clear();
        for (const auto& e : probe.value().removedEvents) removed += (removed.empty() ? "" : " ") + e;
    }
    return filled(name, req, removed);
}
}  // namespace

class TestAiVerbsGui : public QObject {
    Q_OBJECT
private slots:
    // MG-4740: a paid request whose every answer the locks refuse is not sent; the status names the lock.
    void lockedMusicIsNotPaidFor() {
        const auto lock = [](Song& s, const std::function<void(Composition&)>& change) {
            auto b = ws::DocumentBridge::attach(*s.svc);
            Composition c = b.value().score();
            change(c);
            return b.value().edit(c, "lock").ok();
        };
        const auto lockSection = [](Composition& c) { c.sections[1].locked = true; };
        const auto lockBass = [](Composition& c) {
            for (Track& t : c.tracks) t.locked = t.locked || t.name == "09 Picked bass";
        };
        const auto ready = [](AiVerbPanel& panel, Song& s, std::shared_ptr<PaidStandIn> t, v::Verb verb) {
            panel.setTransport(t);
            panel.setVerb(verb);
            if (verb == v::Verb::SectionEdit) panel.setSelection(drums(s));
            panel.setSentence(verb == v::Verb::Create ? "an industrial metal song at 140 BPM with a half-time bridge" : "make the drums half-time here");
            return panel.prepare();
        };
        const auto named = [](const AiVerbPanel& panel, const char* what) {
            const QString text = panel.statusText();
            qInfo("%s", qPrintable(text));
            return text.startsWith("Nothing was sent (ai.verb.locked): ") && text.contains(QLatin1String(what)) && text.contains("Unlock it and ask again");
        };
        for (const v::Verb verb : {v::Verb::SectionEdit, v::Verb::Create}) {
            const char* what = "section '";
            {  // before the preview
                Song s;
                QVERIFY(lock(s, lockSection));
                AiVerbPanel panel(*s.svc, "main");
                auto t = std::make_shared<PaidStandIn>("");
                QVERIFY(!ready(panel, s, t, verb));
                QVERIFY2(named(panel, what), qPrintable(panel.statusText()));
                QVERIFY(!panel.confirmSend());
                QCOMPARE(t->sends.load(), 0);
            }
            {  // after the preview
                Song s;
                AiVerbPanel panel(*s.svc, "main");
                auto t = std::make_shared<PaidStandIn>("");
                QVERIFY2(ready(panel, s, t, verb), qPrintable(panel.statusText()));
                QVERIFY(lock(s, lockSection));
                const std::string before = s.svc->snapshot("main").value().token.str();
                QVERIFY(!panel.confirmSend());
                QVERIFY2(named(panel, what), qPrintable(panel.statusText()));
                QCOMPARE(t->sends.load(), 0);
                QVERIFY(panel.outcomes().empty() && !panel.busy());
                QCOMPARE(s.svc->snapshot("main").value().token.str(), before);
            }
        }
        {  // while the question about an imported song is open
            Song s;
            QVERIFY(lock(s, [](Composition& c) { c.metadata["source"] = "smf-import"; }));
            AiVerbPanel panel(*s.svc, "main");
            auto t = std::make_shared<PaidStandIn>("");
            int asked = 0;
            panel.setRightsRunner([&](const QString&) {
                ++asked;
                return lock(s, lockSection);
            });
            QVERIFY2(ready(panel, s, t, v::Verb::SectionEdit), qPrintable(panel.statusText()));
            QVERIFY(!panel.confirmSend());
            QCOMPARE(asked, 1);
            QVERIFY2(named(panel, "section '"), qPrintable(panel.statusText()));
            QCOMPARE(t->sends.load(), 0);
        }
        for (const v::Verb verb : {v::Verb::SectionEdit, v::Verb::Create}) {  // while a question of the backend is open
            Song s;
            AiVerbPanel panel(*s.svc, "main");
            std::shared_ptr<ai::ScriptedModelProvider> provider;
            panel.setTransport(std::make_shared<AskingTransport>(counted("", provider), [&] { QVERIFY(lock(s, lockSection)); }));
            panel.setVerb(verb);
            if (verb == v::Verb::SectionEdit) panel.setSelection(drums(s));
            panel.setSentence("make the drums half-time here");
            QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QCOMPARE(provider->calls(), 0);
            QVERIFY2(named(panel, "section '"), qPrintable(panel.statusText()));
        }
        {  // Ask goes out, also when everything is locked
            Song s;
            QVERIFY(lock(s, [](Composition& c) {
                for (Track& t : c.tracks) t.locked = true;
            }));
            AiVerbPanel panel(*s.svc, "main");
            std::shared_ptr<ai::ScriptedModelProvider> provider;
            panel.setTransport(counted("An answer.", provider));
            panel.setVerb(v::Verb::Ask);
            panel.setSentence("what is the tempo?");
            QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QCOMPARE(provider->calls(), 1);
        }
        // A lock on the bass does not matter to the drums: one request with the bytes of the preview, and its answer is kept.
        Song s;
        QVERIFY(lock(s, lockBass));
        AiVerbPanel panel(*s.svc, "main");
        auto t = std::make_shared<PaidStandIn>(sectionReply(s, "section_valid.txt"));
        auto sees = std::make_shared<AskingTransport>(t, [] {});
        QVERIFY2(ready(panel, s, t, v::Verb::SectionEdit), qPrintable(panel.statusText()));
        panel.setTransport(sees);
        QVERIFY2(panel.prepare(), qPrintable(panel.statusText()));
        const std::string shown = panel.outboundText().toStdString();
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(t->sends.load(), 1);
        QCOMPARE(sees->text, shown);
        QVERIFY2(panel.keptCandidate().has_value(), qPrintable(panel.statusText()));
    }

    // MG-4740: the lock question alone. The lock is set while the backend asks its own question, and the comparison of the song is
    // answered with "the same", so only the question about the lock can hold the send.
    void lockQuestionAloneHoldsTheSend() {
        for (const v::Verb verb : {v::Verb::SectionEdit, v::Verb::Create}) {
            Song s;
            AiVerbPanel panel(*s.svc, "main");
            panel.takeSongAsUnchangedForTest();
            std::shared_ptr<ai::ScriptedModelProvider> provider;
            panel.setTransport(std::make_shared<AskingTransport>(counted("", provider), [&] {
                auto b = ws::DocumentBridge::attach(*s.svc);
                Composition c = b.value().score();
                c.sections[1].locked = true;
                QVERIFY(b.value().edit(c, "lock").ok());
            }));
            panel.setVerb(verb);
            if (verb == v::Verb::SectionEdit) panel.setSelection(drums(s));
            panel.setSentence("make the drums half-time here");
            QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QCOMPARE(provider->calls(), 0);
            QVERIFY2(panel.statusText().startsWith("Nothing was sent (ai.verb.locked): "), qPrintable(panel.statusText()));
        }
        // Control: without a lock the same panel sends once.
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        panel.takeSongAsUnchangedForTest();
        std::shared_ptr<ai::ScriptedModelProvider> provider;
        panel.setTransport(std::make_shared<AskingTransport>(counted("", provider), [] {}));
        panel.setVerb(v::Verb::Create);
        panel.setSentence("make the drums half-time here");
        QVERIFY2(panel.prepare() && panel.confirmSend(), qPrintable(panel.statusText()));
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(provider->calls(), 1);
    }

    void sectionEditInThreeActions() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        auto t = mock(sectionReply(s, "section_valid.txt"));
        panel.setTransport(t);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.backendText().contains("Mock Claude Code") && panel.backendText().contains("mock"));
        // the host selected bars 5-8 of the first chorus on the drum lanes
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        QVERIFY(panel.scopeText().contains("s2") && panel.scopeText().contains("KICK"));
        // action 1: the sentence; action 2: Prepare; action 3: Send
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare());
        QVERIFY(panel.outboundText().startsWith("VERB section_edit\nSENTENCE\nmake the drums half-time here\n"));
        QCOMPARE(s.hash(), before);  // nothing sent, nothing written
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QVERIFY2(panel.keptCandidate().has_value(), qPrintable(panel.statusText()));
        QVERIFY(panel.preview()->text().contains("02 Snare"));
        // MG-4133: the kept line names what the candidate changes; a note edit names notes
        QVERIFY2(panel.preview()->text().contains("(changes: notes"), qPrintable(panel.preview()->text()));
        QCOMPARE(s.hash(), before);  // kept as a candidate, not applied
        QVERIFY(panel.outcomes().empty());
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QSignalSpy changed(&panel, &AiVerbPanel::songChanged);
        QVERIFY(panel.applyResult());
        QCOMPARE(changed.count(), 1);
        QVERIFY(s.hash() != before);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].kind, std::string("applied"));
        QVERIFY(!panel.outcomes()[0].callRecordId.empty());
        QCOMPARE(t->outcomes.size(), std::size_t{1});  // the outcome reached the backend's record port
        QVERIFY(t->outcomes[0].text().find("ai.verb.outcome applied") == 0);
    }

    void askShowsBarLinksAndNeverWrites() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(fixture("replies/ask_answer.txt")));
        panel.setVerb(v::Verb::Ask);
        v::VerbScope sc;
        sc.occurrenceId = "s2";
        panel.setSelection(sc);
        panel.setSentence("why is the chorus weak?");
        QVERIFY(panel.prepare());
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !panel.answerText().isEmpty(), 10000);
        QVERIFY(panel.barLinks().contains("bar:5") && panel.barLinks().contains("bar:8"));
        QVERIFY(!panel.barLinks().contains("bar:99"));
        QVERIFY(panel.answerText().contains("no such bar"));
        QSignalSpy bars(&panel, &AiVerbPanel::barRequested);
        panel.openBarLink("bar:5");
        QCOMPARE(bars.count(), 1);
        QCOMPARE(bars.at(0).at(0).toInt(), 5);
        panel.openBarLink("bar:99");
        QCOMPARE(bars.count(), 1);
        QVERIFY(!panel.keptCandidate() && !panel.preview()->applyEnabled());
        QCOMPARE(s.hash(), before);
        QCOMPARE(panel.outcomes().back().kind, std::string("answered"));
    }

    void questionBlocksSend() {
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{});
        panel.setTransport(std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock"), 1024));
        panel.setVerb(v::Verb::Ask);
        panel.setSentence("make the chorus louder");
        QVERIFY(panel.prepare());
        QVERIFY(panel.questionText().contains("Chorus") || panel.questionText().contains("chorus"));
        QCOMPARE(panel.questionChoices().size(), 2);
        QVERIFY(panel.outboundText().isEmpty());
        QVERIFY(!panel.confirmSend());  // nothing to send while a question is open
        QCOMPARE(p->calls(), 0);
        QVERIFY(panel.answerQuestion(1));
        QVERIFY(panel.questionText().isEmpty());
        QVERIFY(panel.outboundText().contains("s4"));
        QVERIFY(!panel.outboundText().contains("Which"));
        QCOMPARE(p->calls(), 0);
    }

    void declineChangesNothing() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(fixture("replies/decline.txt")));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && !panel.outcomes().empty(), 10000);
        QCOMPARE(panel.outcomes().back().kind, std::string("declined"));
        QVERIFY(panel.answerText().contains("declined"));
        QCOMPARE(s.hash(), before);
    }

    void cancelWritesNothing() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        auto t = std::make_shared<BlockingTransport>();
        panel.setTransport(t);
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(t->started.load(), 5000);
        QVERIFY(panel.busy());
        panel.cancel();
        // The call has ended but its result is not handled yet (no event loop here): still busy, and Send cannot resend.
        auto* worker = panel.findChild<QFutureWatcherBase*>(QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(worker);
        worker->waitForFinished();
        QVERIFY(panel.busy());
        QVERIFY(!panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].kind, std::string("cancelled"));
        QCOMPARE(panel.outcomes()[0].callRecordId, std::string("call-blocked"));
        QVERIFY(!panel.confirmSend());  // never resent
        QCOMPARE(s.hash(), before);
    }

    // MG-4119: a send that Claude's safety check stopped shows the code and the plain words; nothing is written and
    // the send control offers no unchanged resend.
    // MG-4369 FR-007: a repeat by Claude Code in spite of the 0 is said in plain words on the status line; nothing is resent.
    void repeatsAreSaidInPlainWords() {
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        ai::StructuredResponse r;
        r.failure = ai::makeFailure(ai::FailureKind::Refusal, "cli.safety_stop", ai::kCliSafetyStopWords);
        auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
        panel.setTransport(std::make_shared<RepeatedTransport>(std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock Claude Code"), 1024)));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY2(panel.statusText().contains("Claude Code repeated the request 2 times"), qPrintable(panel.statusText()));
        QVERIFY(panel.statusText().contains("unknown, rate_limit 429"));
    }

    void safetyStopIsNamedAndNotResent() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        ai::StructuredResponse r;
        r.failure = ai::makeFailure(ai::FailureKind::Refusal, "cli.safety_stop", ai::kCliSafetyStopWords);
        auto p = std::make_shared<ai::ScriptedModelProvider>("verbs-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
        panel.setTransport(std::make_shared<ModelProviderVerbTransport>(p, QStringLiteral("Mock Claude Code"), 1024));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY(panel.statusText().contains("cli.safety_stop"));
        QVERIFY(panel.statusText().contains("it was not sent again"));
        QVERIFY(panel.statusText().contains("Write the brief differently"));
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].kind, std::string("refused"));
        QVERIFY(!panel.confirmSend());  // no unchanged resend
        QCOMPARE(s.hash(), before);
    }

    void staleApplyRefused() {
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(sectionReply(s, "section_valid.txt")));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        // the person edits the song meanwhile (a pad note moves up)
        auto head = s.svc->snapshot("main").value();
        Composition moved = head.envelope.score;
        for (auto& t : moved.tracks)
            if (t.name == "21 Dark pad" && !t.notes.empty()) t.notes.front().pitch += 1;
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(moved).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
        QVERIFY(s.svc->commit(req, ws::Actor::user()).ok());
        const std::string edited = s.hash();
        QVERIFY(!panel.applyResult());
        QVERIFY2(panel.statusText().contains("refused"), qPrintable(panel.statusText()));
        QCOMPARE(s.hash(), edited);
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
    }

    void askAfterManualEditSendsCurrentNotes() {
        Song s;
        auto head = s.svc->snapshot("main").value();
        Composition edited = head.envelope.score;
        for (auto& t : edited.tracks)
            if (t.name == "02 Snare") t.notes.front().velocity = t.notes.front().velocity > 64 ? 30 : 120;
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(edited).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
        QVERIFY(s.svc->commit(req, ws::Actor::user()).ok());
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock("unused"));
        panel.setVerb(v::Verb::Ask);
        panel.setSentence("what changed?");
        QVERIFY(panel.prepare());
        QVERIFY(panel.outboundText().contains("SONG mgl\n") && panel.outboundText().contains("out of date"));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(!panel.prepare());
        QVERIFY(panel.statusText().contains("ai.verb.chart_stale") && panel.statusText().contains("02 Snare"));
        QVERIFY(panel.outboundText().isEmpty());
    }

    void createAppliesNewSong() {
        Song s(false);
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(fixture("replies/create_valid.txt")));
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QVERIFY(!panel.keptCandidate());
        QSignalSpy created(&panel, &AiVerbPanel::createApplied);
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QCOMPARE(created.count(), 1);
        QCOMPARE(s.score().sections.size(), std::size_t{2});
        QCOMPARE(s.score().metadata.at(cp::kWriterKey), std::string("claude-code"));
    }

    // MG-4929 FR-007: a version that arrives between Apply's check and its store stays; the new song is not stored over it.
    void createKeepsAChangeOfTheLastMoment() {
        Song s;
        AiVerbPanel panel(*s.svc, "main");
        auto late = std::make_shared<NamedLateTransport>(mock(fixture("replies/create_valid.txt")));
        panel.setTransport(late);
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        std::string theirs;
        panel.setBeforeWrite([&] {  // the first step of Apply
            late->whenNamed = [&] {
                const auto now = s.svc->snapshot("main").value();
                ws::RevisionEnvelope e = now.envelope;
                e.score.title = "Changed meanwhile";
                const auto done = s.svc->commit({"main", now.token.str(), e, ws::ChangeKind::ManualEdit, "another window", "song", {}}, ws::Actor::user());
                if (done.ok()) theirs = done->revision.str();
            };
            return QString();
        });
        QVERIFY(!panel.applyResult());
        QVERIFY2(!theirs.empty(), "the change arrived after the check");
        QCOMPARE(s.svc->snapshot("main").value().revision.id.str(), theirs);
        QCOMPARE(s.score().title, std::string("Changed meanwhile"));
        QVERIFY2(panel.statusText().contains("Apply refused (ws.service.stale)"), qPrintable(panel.statusText()));
    }

    // MG-3781 (CAP-0247 AC-3): an applied edit whose request the studio could not check keeps its difference on show: the
    // section, its bars, the counts per lane (equal to a comparison of the song before and after) and the open clause.
    void unverifiedEditDifference() {
        Song s;
        const Composition before = s.score();
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(sectionReply(s, "section_valid.txt")));
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        auto* label = panel.findChild<QLabel*>("aiVerbDifference");
        QVERIFY(label && label->isHidden());
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QVERIFY(panel.differenceText().isEmpty());  // not accepted yet
        QVERIFY(panel.applyResult());
        const std::string applied = s.hash();
        QVERIFY(label->isVisibleTo(&panel));
        const QStringList lines = panel.differenceText().split('\n');
        QCOMPARE(lines.front(), QStringLiteral("Applied, not verified: section s2 \"Chorus\", bars 5-8."));
        const Composition after = s.score();
        int lanes = 0;
        for (std::size_t i = 0; i < before.tracks.size(); ++i) {
            auto rows = [](const Track& t) {
                std::multiset<std::tuple<Tick, Tick, int, int>> r;
                for (const auto& n : t.notes) r.insert({n.start, n.duration, n.pitch, n.velocity});
                return r;
            };
            const auto x = rows(before.tracks[i]), y = rows(after.tracks[i]);
            std::vector<std::tuple<Tick, Tick, int, int>> removed, added;
            std::set_difference(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(removed));
            std::set_difference(y.begin(), y.end(), x.begin(), x.end(), std::back_inserter(added));
            const QString lane = QString::fromStdString(before.tracks[i].name);
            if (added.empty() && removed.empty()) {
                QVERIFY2(!panel.differenceText().contains(lane + ": 0"), qPrintable(panel.differenceText()));
                continue;
            }
            ++lanes;
            QVERIFY2(lines.contains(QStringLiteral("%1: %2 added, %3 removed, 0 changed").arg(lane).arg(added.size()).arg(removed.size())),
                     qPrintable(panel.differenceText()));
        }
        QVERIFY(lanes > 0);
        QVERIFY(panel.differenceText().contains("Not checked by the studio:") && panel.differenceText().contains("half-time here"));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        // another request keeps it; reading it wrote nothing
        panel.setSentence("make the drums busier here");
        (void)panel.prepare();
        panel.refreshSong();
        QCOMPARE(panel.differenceText().split('\n'), lines);
        QCOMPARE(s.hash(), applied);
        // undo: the song is no longer the version this edit made
        auto head = s.svc->snapshot("main").value();
        ws::ChangeRequest back{"main", head.token.str(), ws::envelopeFromScore(before).value(), ws::ChangeKind::ManualEdit, "undo", "undo", {}};
        QVERIFY(s.svc->commit(back, ws::Actor::user()).ok());
        panel.refreshSong();
        QCOMPARE(panel.differenceText(), lines.join('\n') + "\nThe song has changed since this edit.");
    }

    // MG-3795 (CAP-0247 AC-5): the summary shown before Apply names the part the sentence asked for and lists the changes
    // outside it; nothing is applied by showing it.
    void changesOutsidePartListed() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(fixture("replies/global_pitch.txt")));
        panel.setVerb(v::Verb::GlobalChange);
        v::VerbScope whole;
        whole.permittedFields = {v::Field::Pitch};
        panel.setSelection(whole);
        panel.setSentence("raise the chorus bass by a whole step");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        const QStringList lines = panel.preview()->text().split('\n');
        const auto at = lines.indexOf(QStringLiteral("Requested part: chorus; bass."));
        QVERIFY2(at > 0 && lines.at(at + 1) == QStringLiteral("Outside the requested part:"), qPrintable(lines.join('\n')));
        QStringList affected, outside;
        for (const auto& l : lines)
            if (l.startsWith("  affected: ")) affected << l.mid(12);
        for (auto i = at + 2; i < lines.size() && lines.at(i).startsWith("  "); ++i) outside << lines.at(i).mid(2);
        QStringList want;
        for (const auto& r : affected)
            if (!r.contains("Chorus") || !r.contains("Picked bass")) want << r;
        QVERIFY(!want.isEmpty() && want.size() < affected.size());
        QCOMPARE(outside, want);
        QCOMPARE(s.hash(), before);  // the person has not applied it
    }

    void verifiedEditShowsNoDifference() {
        Song s;
        v::VerbCheck c;
        c.kind = v::ReplyKind::Fragment;
        c.scope.begin = s.bar(5);
        c.scope.end = s.bar(9);
        c.changes = {{"02 Snare", 1, 2, 0}};
        QVERIFY(appliedDifferenceText(c, s.score()).isEmpty());  // every clause verified
        c.unmet = {"lane 01 Kick: no note changed in the selection"};
        QVERIFY(appliedDifferenceText(c, s.score()).contains("Not met: lane 01 Kick"));
        c.kind = v::ReplyKind::ChartSong;  // a new song is not an edit
        QVERIFY(appliedDifferenceText(c, s.score()).isEmpty());
    }

    // MG-4133 AC-1: a stand-in reply that changes only a controller curve (then only a bend) is kept, said to change
    // controllers, applied, and undone in the Kept candidates tab; the notes never change.
    void controllerOnlyEditIsKept() {
        for (const char* name : {"section_controller.txt", "section_bend.txt"}) {
            const std::string sentence = std::string(name) == "section_bend.txt" ? "add a bend to the drums here" : "add a controller swell to the drums here";
            Song s;
            const Composition before = s.score();
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(mock(sectionReply(s, name, kit(s), sentence)));
            panel.setVerb(v::Verb::SectionEdit);
            panel.setSelection(kit(s));
            panel.setSentence(QString::fromStdString(sentence));
            QVERIFY(panel.prepare());
            QVERIFY(panel.confirmSend());
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QVERIFY2(panel.keptCandidate().has_value(), qPrintable(QString::fromUtf8(name) + ": " + panel.statusText()));
            QVERIFY2(panel.preview()->text().contains("(changes: controllers)"), qPrintable(panel.preview()->text()));
            QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.preview()->text()));
            QCOMPARE(edit::songChanges(before, s.score()).size(), std::size_t{0});  // kept, not applied
            QVERIFY(panel.applyResult());
            QVERIFY(edit::songChanges(before, s.score()) == std::vector<std::string>{"controllers"});
            QCOMPARE(edit::canonicalEventHash(s.score()), edit::canonicalEventHash(before));  // no note changed
            CandidateFlowPanel tab(*s.svc, "main");
            int row = -1;
            for (int i = 0; i < tab.rowCount(); ++i)
                if (tab.idAt(i).toStdString() == *panel.keptCandidate()) row = i;
            QVERIFY(row >= 0);
            QVERIFY(tab.rowText(row).contains("approved"));
            tab.selectRow(row);
            QVERIFY2(tab.undoSelected(), qPrintable(tab.statusText()));
            QVERIFY(edit::songChanges(before, s.score()).empty());
        }
    }

    // MG-4133 AC-2: a reply that changes nothing is still refused (by the reply check, before keeping) and nothing is kept.
    void nothingChangedStillRefused() {
        Song s;
        const std::string before = s.hash();
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(mock(sectionReply(s, "section_noop.txt", std::nullopt, "add a controller swell to the drums here")));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("add a controller swell to the drums here");
        QVERIFY(panel.prepare());
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY(!panel.keptCandidate().has_value());
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY2(panel.statusText().contains("ai.verb.no_op"), qPrintable(panel.statusText()));
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
        QCOMPARE(s.hash(), before);
        CandidateFlowPanel tab(*s.svc, "main");
        QCOMPARE(tab.rowCount(), 0);
    }

    // MG-4133 AC-3: a reply the store cannot keep (here: the same candidate again) stays readable with the reason, Apply
    // stays off, and nothing is sent again by itself; Cancel closes it without a second outcome.
    void notKeptReplyStaysReadable() {
        Song s;
        const std::string reply = sectionReply(s, "section_controller.txt", kit(s), "add a controller swell to the drums here");
        {
            AiVerbPanel first(*s.svc, "main");
            first.setTransport(mock(reply));
            first.setVerb(v::Verb::SectionEdit);
            first.setSelection(kit(s));
            first.setSentence("add a controller swell to the drums here");
            QVERIFY(first.prepare());
            QVERIFY(first.confirmSend());
            QTRY_VERIFY_WITH_TIMEOUT(!first.busy(), 10000);
            QVERIFY2(first.keptCandidate().has_value(), qPrintable(first.statusText()));
        }
        std::shared_ptr<ai::ScriptedModelProvider> provider;
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(counted(reply, provider));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(kit(s));
        panel.setSentence("add a controller swell to the drums here");
        QVERIFY(panel.prepare());
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY(!panel.keptCandidate().has_value());
        const QString shown = panel.preview()->text();
        QVERIFY2(shown.contains("Not kept (candidate.duplicate)"), qPrintable(shown + " | " + panel.statusText()));
        QVERIFY(shown.contains("SNARE") || shown.contains("Snare") || shown.contains("KICK") || shown.contains("Kick"));
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY(panel.preview()->cancelButton()->isEnabled());
        QVERIFY2(panel.statusText().contains("nothing is sent again"), qPrintable(panel.statusText()));
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].kind, std::string("refused"));
        QCOMPARE(panel.outcomes()[0].code, std::string("candidate.duplicate"));
        QCOMPARE(provider->calls(), 1);
        QTest::qWait(300);
        QCOMPARE(provider->calls(), 1);  // nothing sent again by itself
        QVERIFY(!panel.applyResult());
        panel.cancelResult();
        QCOMPARE(panel.outcomes().size(), std::size_t{1});  // one outcome per call
        QCOMPARE(provider->calls(), 1);
    }

    // MG-4260 US1. Planted fault: every remark refuses the song.
    void shortRowSongIsAppliedWithItsRemark() {
        {
            Song plain(false);
            AiVerbPanel panel(*plain.svc, "main");
            QVERIFY(createWith(panel, mock(fixture("replies/create_valid.txt"))));
            QVERIFY(panel.preview()->applyEnabled() && !panel.preview()->text().contains("Remarks"));
            QVERIFY(!panel.answerBox()->textOpen());
        }
        Song s(false);
        AiVerbPanel panel(*s.svc, "main");
        QVERIFY(createWith(panel, mock(shortSong())));
        const QString shown = panel.preview()->text();
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(shown + " | " + panel.statusText()));
        QVERIFY2(shown.contains("Remarks (the result can be applied):"), qPrintable(shown));
        QVERIFY2(shown.contains("line 9: the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars"), qPrintable(shown));
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        const std::string text = shortSong();
        const std::size_t from = text.find("SONG "), to = text.find("END CHART");
        const auto built = chart::compileChart(text.substr(from, to - from), chart::Dialect::Industrial);
        QVERIFY(built.ok());
        const auto file = midi::readSmf(built.value().smf);
        QVERIFY(file.ok());
        midi::ImportReport report;
        const auto exported = midi::smfToComposition(file.value(), report);
        QVERIFY(exported.ok());
        QVERIFY(soundingNotes(s.score()) == soundingNotes(exported.value()));
        QVERIFY(!panel.answerBox()->hasAnswer());
    }

    // MG-4260 US2. Planted fault: only the reasons are shown.
    void refusedSongShowsWholeAnswer() {
        QTemporaryDir dir;
        Song s(false);
        AiVerbPanel panel(*s.svc, "main");
        const std::string reply = wrongSong();
        auto t = std::make_shared<PaidStandIn>(reply);
        QVERIFY(createWith(panel, t));
        AiAnswerBox* box = panel.answerBox();
        QVERIFY(!panel.preview()->applyEnabled() && panel.preview()->cancelButton()->isEnabled());
        const QString shown = panel.preview()->text();
        QVERIFY2(shown.contains("WOBBLE") && shown.contains("Other remarks:") && shown.contains("stops inside a bar"), qPrintable(shown));
        QVERIFY(box->textOpen());
        QCOMPARE(box->shownText(), QString::fromStdString(reply));
        QVERIFY2(box->whereText().contains("only in this window"), qPrintable(box->whereText()));
        QPlainTextEdit* text = box->findChild<QPlainTextEdit*>("aiVerbReplyText");
        QPushButton* save = box->findChild<QPushButton*>("aiAnswerSave");
        QVERIFY(text && save && text->isReadOnly());
        for (QWidget* w : std::initializer_list<QWidget*>{text, save}) QVERIFY(!w->accessibleName().isEmpty() && (w->focusPolicy() & Qt::TabFocus));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        // no place chosen, then a place that cannot be written: still here, still unsaved
        box->setSavePathRunner([](const QString&) { return QString(); });
        save->click();
        QVERIFY(box->whereText().contains("only in this window"));
        box->setSavePathRunner([&](const QString&) { return dir.filePath("missing/answer.txt"); });
        save->click();
        QVERIFY2(box->whereText().contains("was not saved") && box->whereText().contains("only in this window"), qPrintable(box->whereText()));
        QVERIFY(box->textOpen());
        QString suggested;
        const QString path = dir.filePath("answer.txt");
        box->setSavePathRunner([&](const QString& name) {
            suggested = name;
            return path;
        });
        save->click();
        QVERIFY2(suggested.endsWith("ai-answer-paid-1.txt"), qPrintable(suggested));
        QCOMPARE(bytesOf(path), reply);
        QVERIFY2(box->whereText().contains("You saved the answer in") && box->whereText().contains("answer.txt"), qPrintable(box->whereText()));
        QVERIFY(!box->whereText().contains("was not saved"));
        QTest::qWait(300);
        QCOMPARE(t->sends.load(), 1);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].code, std::string("ai.verb.unreadable"));
    }

    // MG-4260 US2: an edit that breaks a rule, and a valid one whose Apply is refused.
    void refusedByRuleOrStaleKeepsAnswer() {
        Song s;
        {
            const std::string reply = sectionReply(s, "section_noop.txt");
            AiVerbPanel panel(*s.svc, "main");
            panel.setTransport(std::make_shared<PaidStandIn>(reply));
            panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });
            panel.setVerb(v::Verb::SectionEdit);
            panel.setSelection(drums(s));
            panel.setSentence("make the drums half-time here");
            QVERIFY(panel.prepare() && panel.confirmSend());
            QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
            QCOMPARE(panel.outcomes().size(), std::size_t{1});
            QVERIFY2(panel.preview()->text().contains(QString::fromStdString(panel.outcomes()[0].code)), qPrintable(panel.preview()->text()));
            QVERIFY(panel.answerBox()->textOpen());
            QCOMPARE(panel.answerBox()->shownText(), QString::fromStdString(reply));
            panel.cancelResult();
            QVERIFY(!panel.answerBox()->hasAnswer());
            QCOMPARE(panel.outcomes().size(), std::size_t{1});
        }
        const std::string reply = sectionReply(s, "section_valid.txt");
        AiVerbPanel panel(*s.svc, "main");
        auto t = std::make_shared<PaidStandIn>(reply);
        panel.setTransport(t);
        int asked = 0;
        panel.answerBox()->setDropRunner([&] {
            ++asked;
            return AiAnswerBox::Choice::GoBack;
        });
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QVERIFY(panel.mayLoseReply());  // its edit is a kept candidate of the song: closing loses nothing
        QCOMPARE(asked, 0);
        auto head = s.svc->snapshot("main").value();
        Composition moved = head.envelope.score;
        for (auto& track : moved.tracks)
            if (track.name == "21 Dark pad" && !track.notes.empty()) track.notes.front().pitch += 1;
        ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(moved).value(), ws::ChangeKind::ManualEdit, "edit", "edit", {}};
        QVERIFY(s.svc->commit(req, ws::Actor::user()).ok());
        QVERIFY(!panel.applyResult());
        QVERIFY2(panel.preview()->text().contains("Apply refused"), qPrintable(panel.preview()->text()));
        QVERIFY(panel.answerBox()->textOpen());
        QCOMPARE(panel.answerBox()->shownText(), QString::fromStdString(reply));
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(asked, 1);
        QCOMPARE(t->sends.load(), 1);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
    }

    // MG-4260 US3. Planted fault: the answer is dropped without the question.
    void droppingAsksBeforePaidAnswerIsLost() {
        using Choice = AiAnswerBox::Choice;
        QTemporaryDir dir;
        Song s(false);
        AiVerbPanel panel(*s.svc, "main");
        AiAnswerBox* box = panel.answerBox();
        int asked = 0;
        Choice choice = Choice::GoBack;
        box->setDropRunner([&] {
            ++asked;
            return choice;
        });
        const std::string reply = wrongSong();
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(reply)));
        // the real question: "Go back" is the default and the meaning of Escape
        box->setDropRunner({});
        QString question, byDefault;
        QTimer look;
        connect(&look, &QTimer::timeout, &panel, [&] {
            auto* m = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!m || !question.isEmpty()) return;  // one press: on macOS a new Escape starts the 100 ms of the last one again
            question = m->objectName() + "|" + m->text();
            if (m->defaultButton()) byDefault = m->defaultButton()->text();
            QTest::keyClick(m, Qt::Key_Escape);
        });
        look.start(50);
        QVERIFY(!panel.mayLoseReply());
        look.stop();
        QVERIFY2(question.startsWith("aiAnswerDropBox|This answer was paid for"), qPrintable(question));
        QCOMPARE(byDefault.remove('&'), QString("Go back"));
        QVERIFY(box->textOpen());
        box->setDropRunner([&] {
            ++asked;
            return choice;
        });
        // Prepare loses nothing; go back: Cancel, Send and closing all leave the answer
        panel.preview()->cancelButton()->click();
        QCOMPARE(asked, 1);
        QVERIFY(box->textOpen());
        QVERIFY(panel.prepare());
        QCOMPARE(asked, 1);
        QVERIFY(box->textOpen());
        QVERIFY(!panel.confirmSend());
        QCOMPARE(asked, 2);
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(asked, 3);
        QCOMPARE(box->shownText(), QString::fromStdString(reply));
        // another kind of request does not take it away either
        panel.setVerb(v::Verb::Ask);
        QVERIFY(box->textOpen());
        panel.setVerb(v::Verb::Create);
        QVERIFY(panel.prepare());
        // save: no place, a failed write, then a file
        choice = Choice::Save;
        box->setSavePathRunner([](const QString&) { return QString(); });
        QVERIFY(!panel.confirmSend() && box->hasAnswer());
        box->setSavePathRunner([&](const QString&) { return dir.filePath("missing/a.txt"); });
        QVERIFY(!panel.confirmSend() && box->hasAnswer());
        box->setSavePathRunner([&](const QString&) { return dir.filePath("a.txt"); });
        asked = 0;
        QVERIFY(panel.mayLoseReply());
        QCOMPARE(asked, 1);
        QCOMPARE(bytesOf(dir.filePath("a.txt")), reply);
        QVERIFY(panel.mayLoseReply());  // saved: no second question
        QCOMPARE(asked, 1);
        panel.cancelResult();
        QCOMPARE(asked, 1);
        QVERIFY(!box->hasAnswer());
        // discard, for a song that could have been applied
        choice = Choice::Discard;
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(shortSong())));
        QVERIFY(panel.preview()->applyEnabled());
        panel.cancelResult();
        QCOMPARE(asked, 2);
        QVERIFY(!box->hasAnswer());
        // a new Prepare drops a song that could be applied, so it asks
        choice = Choice::GoBack;
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(shortSong())));
        QVERIFY(!box->unused());
        QVERIFY(!panel.prepare());
        QCOMPARE(asked, 3);
        QVERIFY(panel.preview()->applyEnabled() && box->hasAnswer());
        choice = Choice::Discard;
        QVERIFY(createWith(panel, mock(shortSong())));
        QCOMPARE(asked, 4);
        // no question for a stand-in's usable answer and an answer that is stored in a file; a paid decline is asked about
        choice = Choice::GoBack;
        QVERIFY(panel.mayLoseReply());
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(fixture("replies/decline.txt"))));
        QVERIFY(!panel.mayLoseReply());
        QCOMPARE(asked, 5);
        choice = Choice::Discard;
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(reply, dir.filePath("a.txt"))));
        QCOMPARE(asked, 6);
        choice = Choice::GoBack;
        QVERIFY(panel.mayLoseReply());
        // nor after Apply
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(shortSong())));
        QVERIFY(panel.applyResult());
        QVERIFY(panel.mayLoseReply());
        QCOMPARE(asked, 6);
    }

    // MG-4260 US3 7. Planted fault: the file is not named.
    void routeFileIsNamed() {
        QTemporaryDir dir;
        const std::string half = "BEGIN CHART\nSONG \"Half\"\n";
        for (const auto& [name, text] : std::initializer_list<std::pair<const char*, std::string>>{{"call-7.txt", wrongSong()}, {"call-8.txt", "x"}, {"call-9.txt", half}}) {
            QFile f(dir.filePath(name));  // a file counts only while it holds the whole answer (MG-3939, MG-4260 FR-018)
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromStdString(text)) > 0);
        }
        Song s(false);
        AiVerbPanel panel(*s.svc, "main");
        QVERIFY(createWith(panel, std::make_shared<PaidStandIn>(wrongSong(), dir.filePath("call-7.txt"))));
        QVERIFY2(panel.answerBox()->whereText().contains("The full reply is saved in") && panel.answerBox()->whereText().contains("call-7.txt"),
                 qPrintable(panel.answerBox()->whereText()));
        QVERIFY(!panel.answerBox()->whereText().contains("only in this window"));
        // a failed call whose text the route kept
        auto failed = std::make_shared<PaidStandIn>(std::string(), dir.filePath("call-8.txt"));
        failed->result.ok = false;
        failed->result.failureCode = "test.failed";
        QVERIFY(createWith(panel, failed));
        QVERIFY2(panel.statusText().contains("test.failed") && panel.statusText().contains("call-8.txt"), qPrintable(panel.statusText()));
        // a cancelled call of which a part had arrived (FR-007): shown, never applied
        auto stopped = std::make_shared<PaidStandIn>(half, dir.filePath("call-9.txt"));
        stopped->result.ok = false;
        stopped->result.cancelled = true;
        QVERIFY(createWith(panel, stopped));
        QVERIFY(!panel.preview()->applyEnabled() && panel.preview()->text().contains("cancelled"));
        QCOMPARE(panel.answerBox()->shownText(), QString("BEGIN CHART\nSONG \"Half\"\n"));
    }

    // MG-4133 AC-3: when the kept candidates cannot be read (the song folder's list of events), the reply cannot be kept: it
    // stays readable with the reason, Apply is off and says nothing silently, and nothing is sent again. One damaged record
    // is no such case: it is set aside (MG-4186).
    void storeThatCannotBeOpened() {
        Song s;
        const std::string before = s.hash();
        std::shared_ptr<ai::ScriptedModelProvider> provider;
        AiVerbPanel panel(*s.svc, "main");
        // The records fail after the AI got the request (ruling 636); before it, see storeThatFailsBeforeTheSend.
        panel.setTransport(std::make_shared<AfterSendTransport>(counted(sectionReply(s, "section_valid.txt"), provider), [&] { s.store.failSubjectReadsForTest(); }));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare());
        QVERIFY(orch::CandidateFlow::open(*s.svc, "main").ok());
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY(!panel.keptCandidate().has_value());
        QVERIFY2(panel.preview()->text().contains("Not kept ("), qPrintable(panel.preview()->text()));
        QVERIFY(panel.preview()->text().contains("02 Snare"));  // the reply is still readable
        QVERIFY(!panel.preview()->applyEnabled());
        QVERIFY2(panel.statusText().contains("could not be kept") && panel.statusText().contains("nothing is sent again"),
                 qPrintable(panel.statusText()));
        QVERIFY(!panel.applyResult());
        QCOMPARE(s.hash(), before);
        QCOMPARE(panel.outcomes().size(), std::size_t{1});
        QCOMPARE(panel.outcomes()[0].kind, std::string("refused"));
        QCOMPARE(provider->calls(), 1);
    }

    // MG-4303 (ruling 636): the song's records can't be read before the send, so nobody can tell what is private: nothing is sent.
    void storeThatFailsBeforeTheSend() {
        Song s;
        const std::string before = s.hash();
        std::shared_ptr<ai::ScriptedModelProvider> provider;
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(counted(sectionReply(s, "section_valid.txt"), provider));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare());
        s.store.failSubjectReadsForTest();
        (void)panel.confirmSend();
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QVERIFY2(panel.statusText().contains("private.unreadable"), qPrintable(panel.statusText()));
        QCOMPARE(provider->calls(), 0);
        QVERIFY(!panel.keptCandidate().has_value());
        QVERIFY(!panel.applyResult());
        QCOMPARE(s.hash(), before);
    }

    // MG-4132 FR-007 (the person's way): in the studio window, the AI's reply is ready, the person changes a note and
    // presses Apply at once. The edit is stored first and stays; Apply is then refused because the song changed.
    void applyStoresPendingEditsFirst_data() {
        QTest::addColumn<bool>("refused");
        QTest::newRow("stored") << false;
        QTest::newRow("refused") << true;  // reader round 2-d: another writer stored a newer version under the edit
    }
    void applyStoresPendingEditsFirst() {
        QFETCH(bool, refused);
        QTemporaryDir d, dir;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.extensionDir = d.filePath("extensions");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = 2000;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("song");
        MainWindow w(o);
        auto* doc = w.document();
        QVERIFY(doc->workspaceService());
        Song s(*doc->workspaceService());
        QVERIFY(doc->followCommittedHead());
        QVERIFY(!s.score().tracks.empty());
        auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        AiVerbPanel* panel = nullptr;
        for (int i = 0; i < tabs->count() && !panel; ++i)
            if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("ai_verbs")) {
                QWidget* t = tabs->widget(i);
                auto* host = qobject_cast<WorkspacePanelHost*>(t);
                if (!host) host = t->findChild<WorkspacePanelHost*>();
                if (host) (void)host->ensurePanel();
                panel = t->findChild<AiVerbPanel*>();
            }
        QVERIFY(panel);
        panel->setTransport(mock(sectionReply(s, "section_valid.txt")));
        panel->setVerb(v::Verb::SectionEdit);
        panel->setSelection(drums(s));
        panel->setSentence("make the drums half-time here");
        QVERIFY2(panel->prepare(), qPrintable(panel->statusText()));
        QVERIFY(panel->confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel->busy() && panel->preview()->applyEnabled(), 10000);
        std::size_t t0 = 0;
        while (t0 < doc->comp().tracks.size() && doc->comp().tracks[t0].notes.empty()) ++t0;
        QVERIFY(t0 < doc->comp().tracks.size());
        const int was = doc->comp().tracks[t0].notes[0].velocity;
        const int softer = was > 20 ? was - 10 : was + 10;
        QVERIFY(doc->apply(QStringLiteral("softer"), [t0, softer](Composition& c) {
            c.tracks[t0].notes[0].velocity = softer;
            return okStatus();
        }));
        QVERIFY(doc->hasPendingEdits());
        QCOMPARE(s.score().tracks[t0].notes[0].velocity, was);  // not stored yet
        if (refused) {
            auto other = ws::DocumentBridge::attach(*doc->workspaceService());
            QVERIFY(other.ok());
            Composition c = other.value().score();
            c.title += " (other writer)";
            QVERIFY(other.value().edit(c, "other writer").ok());
            const std::string theirs = toJson(s.score()).dump();
            QVERIFY(!panel->applyResult());
            QVERIFY2(panel->statusText().contains("were not saved") && panel->statusText().contains("still in the window") &&
                         panel->statusText().contains("Nothing was changed"),
                     qPrintable(panel->statusText()));
            QCOMPARE(toJson(s.score()).dump(), theirs);  // nothing applied
            QVERIFY(doc->hasPendingEdits());
            QCOMPARE(doc->comp().tracks[t0].notes[0].velocity, softer);  // the edit is still in the window
            QVERIFY(panel->preview()->applyEnabled());                   // the result stays for Apply
            return;
        }
        QVERIFY(!panel->applyResult());
        QVERIFY2(panel->statusText().contains("Apply refused (candidate.stale)"), qPrintable(panel->statusText()));
        QCOMPARE(s.score().tracks[t0].notes[0].velocity, softer);  // stored before Apply was judged
        QString why;
        QVERIFY(doc->flushAutosave(&why));
        QCOMPARE(s.score().tracks[t0].notes[0].velocity, softer);  // and never thrown away
        QCOMPARE(doc->comp().tracks[t0].notes[0].velocity, softer);
    }

    // MG-4132 FR-007: when the pending edits cannot be stored, Apply does not run, says why, and keeps the result.
    void applyNotRunWhenEditsCannotBeStored() {
        Song s;
        const std::string before = s.hash();
        std::shared_ptr<ai::ScriptedModelProvider> provider;
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(counted(sectionReply(s, "section_valid.txt"), provider));
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSelection(drums(s));
        panel.setSentence("make the drums half-time here");
        QVERIFY(panel.prepare());
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        panel.setBeforeWrite([] { return QStringLiteral("Your latest edits could not be saved yet; save them first."); });
        QVERIFY(!panel.applyResult());
        QVERIFY2(panel.statusText().startsWith("Your latest edits could not be saved yet") && panel.statusText().contains("Nothing was changed"),
                 qPrintable(panel.statusText()));
        QCOMPARE(s.hash(), before);
        QVERIFY(panel.preview()->applyEnabled());  // the result stays for Apply
        QVERIFY(panel.outcomes().empty());
        panel.setBeforeWrite({});
        QVERIFY(panel.applyResult());
        QVERIFY(s.hash() != before);
        QCOMPARE(provider->calls(), 1);  // nothing sent again
    }
};

MG_QTEST_MAIN(test_ai_verbs_gui, TestAiVerbsGui)
#include "test_ai_verbs_gui.moc"
