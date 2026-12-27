// MG-1329 FR-012 (offscreen): Claude Code answers with another model than the one the person chose. The answer was paid for:
// it is used like any other answer, the window names both models, the call record and the candidate keep both, and nothing is
// sent again. The person's way: the AI verbs panel (question and section edit) and the sentence-to-song window, each through
// the real send preview and route. The stand-in program only (planted streams), never the real one; no key; no network.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLabel>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "brief_editor.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/store.h"
#include "../core_standalone/proof_d_case.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;
namespace v = mg::ai::verbs;
namespace pd = mg::test::proofd;
namespace fs = std::filesystem;

namespace {
const fs::path kProofD = fs::path(MG_PROOF_D_FIXTURES);
const fs::path kRoot = kProofD / ".." / ".." / "..";
const std::string kAsked = "claude-opus-5-5";  // entered by the person; the product holds no model id
const std::string kOther = "claude-sonnet-5";

// One run of the stand-in: the model of its start line, the model of its answer, and the answer. "" leaves the name out.
std::string stream(const std::string& startModel, const std::string& answerModel, const std::string& text, const char* tools = "[]") {
    const auto name = [](const std::string& m) { return m.empty() ? std::string() : "\"model\":\"" + m + "\","; };
    const std::string quoted = Json(text).dump();
    return "{\"type\":\"system\",\"subtype\":\"init\",\"session_id\":\"fake-s\"," + name(startModel) + "\"tools\":" + tools +
           ",\"mcp_servers\":[],\"plugins\":[],\"apiKeySource\":\"none\",\"claude_code_version\":\"0.0.0-fake\"}\n"
           "{\"type\":\"assistant\",\"message\":{\"id\":\"m\"," + name(answerModel) + "\"content\":[{\"type\":\"text\",\"text\":" + quoted +
           "}],\"stop_reason\":\"end_turn\",\"usage\":{\"input_tokens\":50,\"output_tokens\":5}}}\n"
           "{\"type\":\"result\",\"subtype\":\"success\",\"is_error\":false,\"num_turns\":1,\"result\":" + quoted + ",\"session_id\":\"fake-s\"}\n";
}

// A song with the AI verbs panel, connected to the stand-in through the studio's own route and preview.
struct Bench {
    QTemporaryDir tmp;
    ws::MemoryWorkspaceStore store;
    decltype(pd::repeatableIds()) ids = pd::repeatableIds();
    std::optional<ws::WorkspaceService> svc;
    std::optional<pd::CapturedCase> song;
    std::shared_ptr<CliStudioRoute> route;
    std::shared_ptr<CliRouteVerbTransport> transport;
    std::unique_ptr<AiVerbPanel> panel;

    bool open(const char* caseId) {
        svc.emplace(ws::WorkspaceService::create(store, "other-model", *ids).take());
        std::string error;
        song = pd::loadCase(kProofD / "cases" / caseId, error);
        if (!song || !pd::setupSong(*svc, *song, kRoot).empty()) return false;
        route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        if (!route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = kAsked;
        if (!route->setSettings(s).ok()) return false;
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", tmp.filePath("rec.json").toStdString()},
                      {"FAKE_CLAUDE_FIXTURE", tmp.filePath("stream.jsonl").toStdString()}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        route->setProgram(p);
        // The guard takes a usage reading only when it is newer than the last start (cli_send_guard.cpp, readingFresh). The
        // dialog stamps a reading with the wall clock in whole seconds and the fake answers at once, so the second ask could
        // fall into the second of the first start (cli.usage.unknown, nothing sent). The dialog and the guard both read
        // the route's clock, so this clock moves on by one second at every look: a reading entered after a start is always
        // newer than it, with no wait and the guard unchanged.
        route->setClock([t = QDateTime::currentSecsSinceEpoch() - 300]() mutable { return ++t; });
        if (!route->recordConsent(svc->info().id.str()).ok()) return false;
        transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"), [](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            const QString shown = dlg.pressSend();
            if (!dlg.outcome()) qWarning("nothing sent; Send gave %s: %s", qPrintable(shown), qPrintable(dlg.statusText()));
            return dlg.outcome();
        });
        panel = std::make_unique<AiVerbPanel>(*svc, "main");
        panel->setTransport(transport);
        return true;
    }
    bool plant(const std::string& text) {
        QFile f(tmp.filePath("stream.jsonl"));
        return f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromStdString(text)) == static_cast<qint64>(text.size());
    }
    // Ask, as the person does it; true when an answer or a refusal arrived.
    bool ask() {
        panel->setVerb(v::Verb::Ask);
        panel->setSentence(QStringLiteral("what is the tempo of this song"));
        const std::size_t before = panel->outcomes().size();
        return panel->prepare() && panel->questionText().isEmpty() && panel->confirmSend() &&
               QTest::qWaitFor([&] { return !panel->busy() && panel->outcomes().size() > before; }, 30000);
    }
    Json lastCall() const {
        const QByteArray all = readAll(CliStudioRoute::providerFolder(transport->projectDir()) + "/calls.jsonl").trimmed();
        const auto line = all.mid(all.lastIndexOf('\n') + 1).toStdString();
        auto j = Json::parse(line);
        return j.ok() ? j.value() : Json();
    }
    bool noteShown() const {
        const auto* l = panel->findChild<QLabel*>("aiVerbModelNote");
        return l && !l->isHidden();
    }
};
}  // namespace

class TestClaudeCliOtherModel : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        qputenv("PATH", QByteArray::fromStdString(pd::pathWithoutClaude(qEnvironmentVariable("PATH").toStdString())));
    }

    // MG-4774: a cut-off last line in the call and outcome records costs only itself; the records of this ask can be read.
    void recordsAfterACutOffLineCanBeRead() {
        Bench b;
        QVERIFY(b.open("a-01"));
        QVERIFY(b.plant(stream(kAsked, kAsked, "The tempo is steady.")));
        b.transport->setProject(b.svc->info().id.str());  // as the panel does at each send; before it the folder is another one
        const QString folder = CliStudioRoute::providerFolder(b.transport->projectDir());
        QVERIFY(QDir().mkpath(folder));
        const QByteArray half = "{\"schema\":\"mg.st";
        for (const char* name : {"/calls.jsonl", "/outcomes.jsonl"}) {
            QFile f(folder + name);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(half) == half.size());
        }
        QVERIFY2(b.ask(), qPrintable(b.panel->statusText()));
        for (const char* name : {"/calls.jsonl", "/outcomes.jsonl"}) {
            const QList<QByteArray> lines = readAll(folder + name).split('\n');
            QVERIFY2(lines.size() == 3 && lines[0] == half && lines[2].isEmpty(), name);
            QVERIFY2(Json::parse(lines[1].toStdString()).ok(), name);
        }
    }
    // MG-4774 FR-013: the call's record can't be written: the answer stays, the person is told, nothing is sent again.
    void aLostCallRecordIsTold() {
        Bench b;
        QVERIFY(b.open("a-01"));
        QVERIFY(b.plant(stream(kAsked, kAsked, "The tempo is steady.")));
        b.transport->setProject(b.svc->info().id.str());
        QVERIFY(QDir().mkpath(CliStudioRoute::providerFolder(b.transport->projectDir()) + "/calls.jsonl/in-the-way"));
        QVERIFY2(b.ask(), qPrintable(b.panel->statusText()));
        QVERIFY2(b.panel->answerText().contains("The tempo is steady."), qPrintable(b.panel->answerText()));
        QVERIFY2(b.panel->statusText().contains("The answer is here, but the record of this call couldn't be saved."), qPrintable(b.panel->statusText()));
        QCOMPARE(b.route->programStarts(), 1);
    }

    void answerIsKeptAndNamed_data() {
        QTest::addColumn<QString>("start");
        QTest::addColumn<QString>("answer");
        QTest::addColumn<QString>("served");  // "-" = no note
        const QString asked = QString::fromStdString(kAsked), other = QString::fromStdString(kOther);
        QTest::newRow("another model from the start") << other << other << other;
        QTest::newRow("changed during the answer") << asked << other << other;
        QTest::newRow("no model named") << QString() << QString() << QString();
        QTest::newRow("the model asked for") << asked << asked << QStringLiteral("-");
        QTest::newRow("a message of the program itself") << asked << QStringLiteral("<synthetic>") << QStringLiteral("-");
    }
    void answerIsKeptAndNamed() {
        QFETCH(QString, start);
        QFETCH(QString, answer);
        QFETCH(QString, served);
        Bench b;
        QVERIFY(b.open("a-01"));
        QVERIFY(b.plant(stream(start.toStdString(), answer.toStdString(), "The tempo is steady.")));
        QVERIFY2(b.ask(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.panel->outcomes().back().kind, std::string("answered"));
        QVERIFY2(b.panel->answerText().contains("The tempo is steady."), qPrintable(b.panel->answerText()));
        QCOMPARE(b.route->programStarts(), 1);  // never sent again by itself
        const QString note = b.panel->modelNote();
        const Json call = b.lastCall();
        QCOMPARE(call["model"].asString(), kAsked);
        QCOMPARE(call["failure_code"].asString(), std::string());
        if (served == "-") {
            QVERIFY2(note.isEmpty() && !b.noteShown(), qPrintable(note));
            QVERIFY(!call.contains("model_served") && !call.contains("model_pinned"));
            return;
        }
        QVERIFY(b.noteShown());
        QVERIFY2(note.contains("kept") && note.contains("Nothing was sent again") && note.contains(QString::fromStdString(kAsked)), qPrintable(note));
        if (served.isEmpty()) QVERIFY2(note.contains("does not say which model"), qPrintable(note));
        else QVERIFY2(note.contains("'" + served + "' answered"), qPrintable(note));
        QVERIFY(call.contains("model_served"));
        QCOMPARE(QString::fromStdString(call["model_served"].asString()), served);
        QCOMPARE(call["model_pinned"].asString(), kAsked);

        // It stops nothing: the next request goes out, and the note of the earlier answer is gone.
        QVERIFY(b.plant(stream(kAsked, kAsked, "Still steady.")));
        QVERIFY2(b.ask(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.route->programStarts(), 2);
        QVERIFY(b.panel->answerText().contains("Still steady."));
        QVERIFY(b.panel->modelNote().isEmpty() && !b.noteShown());
    }

    // The other rules of a run hold: a run that offered a tool is refused whatever model answered.
    void aBadRunStaysRefused() {
        Bench b;
        QVERIFY(b.open("a-01"));
        QVERIFY(b.plant(stream(kOther, kOther, "The tempo is steady.", "[\"Bash\"]")));
        QVERIFY(b.ask());
        QCOMPARE(b.panel->outcomes().back().code, std::string("cli.isolation_void"));
        QVERIFY(b.panel->modelNote().isEmpty());
        QVERIFY(!b.panel->answerText().contains("steady"));
    }

    // An edit: kept as a candidate with both names, and the person can apply it.
    void theCandidateKeepsBothNames() {
        Bench b;
        QVERIFY(b.open("s-01"));
        QVERIFY(b.plant(stream(kOther, kOther, b.song->reply)));
        b.panel->setVerb(v::Verb::SectionEdit);
        b.panel->setSentence(QString::fromStdString(b.song->sentence));
        const auto base = b.svc->snapshot("main").value().envelope.score;
        v::VerbScope sc;
        sc.occurrenceId = "s2";
        sc.lanes = {"KICK", "SNARE", "HATS"};
        sc.begin = base.timeMap.barToTick(4);
        sc.end = base.timeMap.barToTick(8);
        b.panel->setSelection(sc);
        QVERIFY(b.panel->prepare());
        QVERIFY(b.panel->confirmSend());
        QVERIFY2(QTest::qWaitFor([&] { return !b.panel->busy() && b.panel->preview()->applyEnabled(); }, 30000), qPrintable(b.panel->statusText()));
        const auto kept = b.panel->keptCandidate();
        QVERIFY(kept.has_value());
        QVERIFY2(b.panel->modelNote().contains(QString::fromStdString(kOther)), qPrintable(b.panel->modelNote()));
        auto flow = orch::CandidateFlow::open(*b.svc, "main");
        QVERIFY(flow.ok());
        const auto list = flow.value().list();
        bool found = false;
        for (const auto& c : list) {
            if (c.record.id != *kept) continue;
            found = true;
            QCOMPARE(c.record.details.parameters.at("model_served"), kOther);
            QCOMPARE(c.record.details.parameters.at("model_pinned"), kAsked);
        }
        QVERIFY(found);
        QVERIFY(b.panel->applyResult());
        QCOMPARE(b.route->programStarts(), 1);
    }

    // The sentence-to-song window reads the same answers: it names the model too, until its next send.
    void theSongWindowNamesTheModel() {
        Bench b;
        QVERIFY(b.open("a-01"));
        QFile brief(QStringLiteral(MG_PROOF_D_FIXTURES) + "/../proof_e/brief_funk.json");
        QVERIFY(brief.open(QIODevice::ReadOnly));
        QVERIFY(b.plant(stream(kOther, kOther, brief.readAll().toStdString())));
        ProofEPanel window(*b.svc);
        window.setTransport(b.transport);
        window.setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
        QVERIFY2(window.prepareAiBrief(), qPrintable(window.statusText()));
        QVERIFY(window.modelNote().isEmpty());
        QVERIFY2(window.confirmSend(), qPrintable(window.statusText()));
        QVERIFY(window.editor()->hasBrief());
        QVERIFY2(window.modelNote().contains("'" + QString::fromStdString(kOther) + "' answered"), qPrintable(window.modelNote()));
        QCOMPARE(b.route->programStarts(), 1);
    }
};

MG_QTEST_MAIN(test_claude_cli_other_model, TestClaudeCliOtherModel)
#include "test_claude_cli_other_model.moc"
