// MG-3592 T010 (offscreen): the 24 captured proof D cases and the 2 round trips through the real studio path: the AI
// verbs panel, the verb transport over the Claude Code route (CliRouteVerbTransport), the route's send preview with its
// consent and guard, and the fake claude in case mode (MG_FAKE_CLAUDE_CASE), which refuses unless the transmitted text
// equals the case's expected_request.txt byte for byte. The song starts as in core.proof_d_cases (same fixture, locks,
// manual edits and repeatable ids), so the request bytes are the same in both halves. Prints one result line per case,
// then "proof_d: 24/24 cases, round_trip: 2/2, real_calls: 0". The fake only; never the real program.
#include "mg_test_main.h"
#include <QApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QMessageBox>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <filesystem>
#include <memory>

#include "ai_answer_box.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "brief_editor.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/orchestration/chart_patch.h"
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
const fs::path kCases = fs::path(MG_PROOF_D_FIXTURES) / "cases";
const fs::path kRoot = fs::path(MG_PROOF_D_FIXTURES) / ".." / ".." / "..";

CliProgram caseProgram(const pd::CapturedCase& c, const QString& record) {
    CliProgram p;
    p.program = fakeProgram();
    p.prefixArgs = {fakeName()};
    p.cliVersion = "0.0.0-fake (Claude Code fake)";
    p.fake = true;
    p.environmentSource = cleanEnvironment;
    p.extraEnv = {{"FAKE_CLAUDE_RECORD", record.toStdString()},
                  {"MG_FAKE_CLAUDE_CASE", c.dir.string()},
                  {"MG_FAKE_CLAUDE_CASE_ID", c.id}};
    p.timeoutMs = 20000;
    p.idleTimeoutMs = 10000;
    return p;
}

v::Verb verbOf(const std::string& s) {
    return s == "create" ? v::Verb::Create : s == "ask" ? v::Verb::Ask : s == "section_edit" ? v::Verb::SectionEdit : v::Verb::GlobalChange;
}

std::int64_t versions(ws::WorkspaceService& svc) {
    auto h = svc.history("main", 1000);
    return h.ok() ? static_cast<std::int64_t>(h.value().size()) : 0;
}

std::string scoreHash(ws::WorkspaceService& svc) {
    auto h = svc.snapshot("main");
    return h.ok() ? edit::canonicalEventHash(h.value().envelope.score) : std::string();
}

struct CaseRun {
    std::string outcome;
    bool textOk = true, deltaOk = true;
    int realStarts = 0, starts = 0;
};

// MG-4374 T014: the person presses Send in the send window, answers the consent question with "Do not allow" and closes the
// window with Cancel. Two timers, because the question opens inside the first one's click.
class ConsentRefuser {
public:
    ConsentRefuser() {
        answer_.setInterval(20);
        QObject::connect(&answer_, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box) return;
            for (auto* b : box->buttons())
                if (b->text() == QLatin1String("Do not allow")) {
                    answer_.stop();
                    ++asked;
                    b->click();
                    return;
                }
        });
        press_.setInterval(20);
        QObject::connect(&press_, &QTimer::timeout, [this] {
            auto* dlg = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!dlg) return;
            press_.stop();
            answer_.start();
            dlg->findChild<QPushButton*>("cliPreviewSend")->click();
            answer_.stop();
            shown = dlg->statusText();
            dlg->findChild<QPushButton*>("cliPreviewCancel")->click();
        });
        press_.start();
    }
    int asked = 0;
    QString shown;

private:
    QTimer press_, answer_;
};

// Claude Code chosen, with a model, the stand-in as its program and no consent for any song.
std::shared_ptr<CliStudioRoute> routeWithoutConsent(const QTemporaryDir& tmp, const pd::CapturedCase& c) {
    auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
    if (!route->choose(true).ok()) return nullptr;
    auto m = route->state().settings;
    m.model = "claude-opus-5-5";
    if (!route->setSettings(m).ok()) return nullptr;
    CliProgram program = caseProgram(c, tmp.filePath("rec.json"));
    program.extraEnv["FAKE_CLAUDE_COUNT"] = tmp.filePath("starts.txt").toStdString();
    route->setProgram(program);
    return route;
}
}  // namespace

class TestProofDCases : public QObject {
    Q_OBJECT
private:
    CaseRun runCase(pd::CapturedCase& c) {
        CaseRun run;
        QTemporaryDir tmp;
        ws::MemoryWorkspaceStore store;
        auto ids = pd::repeatableIds();
        auto svc = ws::WorkspaceService::create(store, "proof-d", *ids).value();
        if (const auto why = pd::setupSong(svc, c, kRoot); !why.empty()) {
            run.outcome = why;
            return run;
        }
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        if (!route->choose(true).ok()) return run;
        auto m = route->state().settings;
        m.model = "claude-opus-5-5";  // entered by the person; the product holds no model id
        if (!route->setSettings(m).ok()) return run;
        route->setProgram(caseProgram(c, tmp.filePath("rec.json")));
        (void)route->recordConsent(svc.info().id.str());  // the person allowed Claude Code for this project earlier

        const mg::Json& steps = c.steps;
        bool textOk = true;
        auto transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"), [&](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            // The preview shows exactly what the fake compares: the expected request bytes.
            if (!c.hasExpectedRequest || dlg.preview().transmittedText() != c.expectedRequest || dlg.outboundText().toStdString() != c.expectedRequest) {
                textOk = false;
                std::printf("%s preview: %s\n", c.id.c_str(), pd::firstDifference(c.expectedRequest, dlg.preview().transmittedText()).c_str());
            }
            if (steps["cancel_at"].asString() == "sending") return std::nullopt;  // the person closes the send window
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            (void)dlg.pressSend();
            // The person edited the song while the AI answered. An edit before the start stops the request (MG-4805).
            if (steps["manual_edit"].asString() == "during_answer")
                (void)pd::commitScore(svc, pd::manualEdit(svc.snapshot("main").value().envelope.score), "manual edit");
            return dlg.outcome();
        });

        AiVerbPanel panel(svc, "main");
        panel.setTransport(transport);
        panel.setVerb(verbOf(c.verb));
        panel.setSentence(QString::fromStdString(c.sentence));
        const auto base = svc.snapshot("main").value().envelope.score;
        const std::int64_t versionsBefore = versions(svc);
        const std::string hashBefore = scoreHash(svc);
        if (c.selection.isObject()) {
            v::VerbScope s;
            s.occurrenceId = c.selection["occurrence"].asString();
            for (const auto& l : c.selection["lanes"].asArray()) s.lanes.push_back(l.asString());
            if (c.selection["begin_bar"].asInt() > 0) {
                s.begin = base.timeMap.barToTick(static_cast<int>(c.selection["begin_bar"].asInt()) - 1);
                s.end = base.timeMap.barToTick(static_cast<int>(c.selection["end_bar"].asInt()) - 1);
            }
            panel.setSelection(s);
        }
        if (steps["controls"]["tempo"].asInt() > 0) {
            v::VerbControls ctl;
            ctl.tempo = static_cast<int>(steps["controls"]["tempo"].asInt());
            panel.setControls(ctl);
        }
        std::int64_t candidates = 0;
        std::string resultHash;
        auto finish = [&](std::string outcome) {
            run.outcome = std::move(outcome);
            if (run.outcome.rfind("cli.", 0) == 0)  // the fake's record says what it received
                std::printf("%s fake record: %s\n", c.id.c_str(), readJson(tmp.filePath("rec.json"))["stdin_bytes"].dump().c_str());
            run.textOk = textOk;
            // T004: every start the route allowed must be the fake's (its own record proves it ran); anything else is a
            // real call.
            run.starts = route->programStarts();
            const bool fakeRan = QFileInfo::exists(tmp.filePath("rec.json"));
            const bool fakeProgramOnly = route->program() && route->program()->fake && route->program()->program == fakeProgram() &&
                                         QFileInfo(fakeProgram()).isAbsolute();
            run.realStarts = fakeProgramOnly ? std::max(0, run.starts - (fakeRan ? 1 : 0)) : run.starts;
            const std::int64_t added = versions(svc) - versionsBefore;
            const std::string after = scoreHash(svc);
            bool ok = added == c.delta.versionsAdded && candidates == c.delta.candidatesAdded;
            if (c.delta.scoreHashAfter == "base") ok = ok && after == hashBefore;
            if (c.delta.scoreHashAfter == "result" && c.verb != "create" && c.kind != "stale") ok = ok && after == resultHash;
            if (!ok)
                std::printf("%s delta: versions %lld, candidates %lld, score %s\n", c.id.c_str(), static_cast<long long>(added),
                            static_cast<long long>(candidates), after == hashBefore ? "unchanged" : "changed");
            run.deltaOk = ok;
            return run;
        };

        if (!panel.prepare()) return finish(panel.statusText().section('(', 1).section(')', 0, 0).toStdString());
        if (!panel.questionText().isEmpty()) {
            const auto choices = panel.questionChoices();
            const bool target = !choices.isEmpty() && choices.front().startsWith('s') && choices.front().contains(' ');
            return finish(target ? "question.ambiguous_target" : "question.conflicting_control");
        }
        if (!panel.confirmSend()) return finish("not_sent");
        if (!QTest::qWaitFor([&] { return !panel.busy() && (!panel.outcomes().empty() || panel.preview()->applyEnabled()); }, 30000))
            return finish("timeout");
        if (panel.outcomes().empty() && !panel.preview()->applyEnabled()) return finish("no_result");
        if (!panel.outcomes().empty()) {
            const auto& o = panel.outcomes().back();
            if (o.kind == "answered") {
                const bool stale = o.code == "ai.verb.older_version" || QString::fromStdString(c.expectedRequest).contains("out of date");
                return finish(stale ? "answered.stale" : "answered");
            }
            if (o.kind == "refused" && o.code == "ai.verb.unreadable") return finish("diagnostics");
            if (o.kind == "refused") return finish(o.code);
            return finish(o.kind);
        }
        // A result is shown: an edit result was kept as a candidate before it was shown.
        if (panel.keptCandidate()) candidates = 1;
        const std::optional<std::string> kept = panel.keptCandidate();
        if (steps["cancel_at"].asString() == "preview") {
            panel.cancelResult();
            return finish("cancelled");
        }
        if (steps["manual_edit"].asString() == "before_apply") {
            if (c.verb == "create") {
                (void)ws::chartproj::importChart(svc, "main",
                                                 "SONG \"Open\"\nTEMPO 100\nMETRE 4/4\nKEY C D E F G A B\nPAT p BASS\nG X... : C2\nSECTION \"A\" bars=1\n1 p\nEND OF SONG\n",
                                                 chart::Dialect::Industrial, "claude-test", ws::Actor::user());
            } else {
                (void)pd::commitScore(svc, pd::manualEdit(svc.snapshot("main").value().envelope.score), "manual edit");
            }
        }
        const bool applied = panel.applyResult();
        if (!applied) {
            const auto& o = panel.outcomes();
            return finish(o.empty() ? std::string("apply_refused") : o.back().code);
        }
        resultHash = scoreHash(svc);
        if (steps["round_trip"].asBool() && kept) {
            auto flow = orch::CandidateFlow::open(svc, "main");
            if (!flow.ok() || !flow.value().undo(*kept, ws::Actor::user()).ok()) return finish("undo_refused");
            return finish("applied.undone");
        }
        return finish("applied");
    }

private slots:
    void initTestCase() {
        // T004: no `claude` on this process's PATH (the fake is passed by absolute path).
        qputenv("PATH", QByteArray::fromStdString(pd::pathWithoutClaude(qEnvironmentVariable("PATH").toStdString())));
    }
    // The owner's refusal path at 23:00, clicked as the owner will (weekly usage at 100%, the stop since MG-3907; it was 81%
    // against the old 79% stop): AI verbs tab, Prepare send,
    // Send; in the "Send to Claude Code (subscription)" window type the readings, "Use these readings", "Send". The guard
    // refuses cli.usage.weekly_stop, the window shows the code and message, nothing starts, the refusal is written to
    // refusals.jsonl; "Cancel" closes the window and the AI verbs tab shows the code; the outcome goes to outcomes.jsonl.
    void weeklyStopRefusalAsTheOwnerClicks() {
        QTemporaryDir tmp;
        std::string error;
        auto c = pd::loadCase(kCases / "a-01", error);
        QVERIFY2(c.has_value(), error.c_str());
        ws::MemoryWorkspaceStore store;
        auto ids = pd::repeatableIds();
        auto svc = ws::WorkspaceService::create(store, "proof-d", *ids).value();
        QVERIFY(pd::setupSong(svc, *c, kRoot).empty());
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route->choose(true).ok());
        auto m = route->state().settings;
        m.model = "claude-opus-5-5";
        m.proofRun = ai::ProofRun::D;
        QVERIFY(route->setSettings(m).ok());
        CliProgram program = caseProgram(*c, tmp.filePath("rec.json"));
        program.extraEnv["FAKE_CLAUDE_COUNT"] = tmp.filePath("starts.txt").toStdString();
        program.extraEnv["FAKE_CLAUDE_USAGE_FIXTURE"] = fixture("usage_ok.txt").toStdString();
        route->setProgram(program);
        QVERIFY(route->recordConsent(svc.info().id.str()).ok());
        auto transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"));  // the studio's own modal window
        AiVerbPanel panel(svc, "main");
        panel.setTransport(transport);
        panel.setVerb(v::Verb::Ask);
        panel.setSentence(QString::fromStdString(c->sentence));
        v::VerbScope occ;
        occ.occurrenceId = "s4";  // "Occurrence:" the second chorus
        panel.setSelection(occ);
        QVERIFY(panel.prepare());  // "Prepare send..."
        QVERIFY(panel.questionText().isEmpty());
        QString shown;
        int starts = -1;
        QTimer clicker;  // acts once the modal send window is open (it runs its own event loop)
        clicker.setInterval(20);
        QObject::connect(&clicker, &QTimer::timeout, [&] {
            auto* dlg = qobject_cast<CliSendPreviewDialog*>(QApplication::activeModalWidget());
            if (!dlg) return;
            clicker.stop();
            dlg->findChild<QDoubleSpinBox*>("cliPreviewFiveHour")->setValue(40);
            dlg->findChild<QDoubleSpinBox*>("cliPreviewWeekly")->setValue(100);
            QTest::mouseClick(dlg->findChild<QPushButton*>("cliPreviewUseReadings"), Qt::LeftButton);
            QTest::mouseClick(dlg->findChild<QPushButton*>("cliPreviewSend"), Qt::LeftButton);
            shown = dlg->statusText();
            starts = route->programStarts();
            QTest::mouseClick(dlg->findChild<QPushButton*>("cliPreviewCancel"), Qt::LeftButton);
        });
        clicker.start();
        QVERIFY(panel.confirmSend());  // "Send" in the AI verbs tab
        QVERIFY(QTest::qWaitFor([&] { return !panel.busy() && !panel.outcomes().empty(); }, 30000));
        QCOMPARE(shown, QString("cli.usage.weekly_stop: weekly usage is 100% (entered), at or above the 100% stop; Claude Code sends stop for this session"));
        QCOMPARE(starts, 0);
        QCOMPARE(route->programStarts(), 0);
        // MG-4439: the window may have started the usage report before the person typed; nothing else ran.
        for (const QByteArray& start : readAll(tmp.filePath("starts.txt")).split('\n')) QVERIFY2(start.isEmpty() || start.contains("/usage"), start.constData());
        QCOMPARE(panel.outcomes().back().kind, std::string("refused"));
        QCOMPARE(panel.outcomes().back().code, std::string("cli.usage.weekly_stop"));
        QVERIFY(panel.statusText().contains("cli.usage.weekly_stop"));
        const QString folder = CliStudioRoute::providerFolder(transport->projectDir());
        QVERIFY(readAll(folder + "/refusals.jsonl").contains("\"code\":\"cli.usage.weekly_stop\""));
        QVERIFY(readAll(folder + "/outcomes.jsonl").contains("\"code\":\"cli.usage.weekly_stop\""));
        QVERIFY(!QFileInfo::exists(folder + "/calls.jsonl"));  // no call record: nothing was sent
        std::printf("weekly stop path: %s\n", qPrintable(folder));
    }
    // MG-4374 T014, FR-004: after a refused consent the line in outcomes.jsonl names consent.required and holds no text.
    void refusedConsentIsNamedInTheOutcomeRecord() {
        QTemporaryDir tmp;
        std::string error;
        auto c = pd::loadCase(kCases / "a-01", error);
        QVERIFY2(c.has_value(), error.c_str());
        ws::MemoryWorkspaceStore store;
        auto ids = pd::repeatableIds();
        auto svc = ws::WorkspaceService::create(store, "proof-d", *ids).value();
        QVERIFY(pd::setupSong(svc, *c, kRoot).empty());
        auto route = routeWithoutConsent(tmp, *c);
        QVERIFY(route);
        auto transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"));  // the studio's own modal window
        AiVerbPanel panel(svc, "main");
        panel.setTransport(transport);
        panel.setVerb(v::Verb::Ask);
        panel.setSentence(QString::fromStdString(c->sentence));
        v::VerbScope occ;
        occ.occurrenceId = "s4";
        panel.setSelection(occ);
        QVERIFY(panel.prepare());
        ConsentRefuser person;
        QVERIFY(panel.confirmSend());
        QVERIFY(QTest::qWaitFor([&] { return !panel.busy() && !panel.outcomes().empty(); }, 30000));
        QCOMPARE(person.asked, 1);
        QVERIFY2(person.shown.startsWith("consent.required"), qPrintable(person.shown));
        QCOMPARE(route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(tmp.filePath("starts.txt")));
        QCOMPARE(panel.outcomes().back().code, std::string("consent.required"));
        const QString folder = CliStudioRoute::providerFolder(transport->projectDir());
        const QByteArrayList lines = readAll(folder + "/outcomes.jsonl").trimmed().split('\n');
        QCOMPARE(lines.size(), 1);
        const Json line = Json::parse(lines.front().toStdString()).value();
        QCOMPARE(line["code"].asString(), std::string("consent.required"));
        QCOMPARE(line["outcome"].asString(), std::string("refused"));
        QCOMPARE(line["call_number"].asInt(-1), std::int64_t{0});
        QVERIFY2(!lines.front().contains(QByteArray::fromStdString(c->sentence)) && !lines.front().contains("not allowed"), lines.front().constData());
        QVERIFY(!QFileInfo::exists(folder + "/calls.jsonl"));
    }
    // The same for a draft of the Create page: the send's entry in the song names consent.required and holds no text.
    void refusedConsentIsNamedInTheDraft() {
        QTemporaryDir tmp;
        std::string error;
        auto c = pd::loadCase(kCases / "a-01", error);
        QVERIFY2(c.has_value(), error.c_str());
        ws::MemoryWorkspaceStore store;
        auto ids = pd::repeatableIds();
        auto svc = ws::WorkspaceService::create(store, "draft", *ids).value();
        auto route = routeWithoutConsent(tmp, *c);
        QVERIFY(route);
        const QString sentence = QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break");
        ProofEPanel panel(svc);
        panel.setTransport(std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data")));
        panel.setSentence(sentence);
        QVERIFY(panel.prepareAiBrief());
        ConsentRefuser person;
        QVERIFY(!panel.confirmSend());
        QCOMPARE(person.asked, 1);
        QCOMPARE(route->programStarts(), 0);
        QVERIFY(!QFileInfo::exists(tmp.filePath("starts.txt")));
        int entries = 0;
        auto reader = std::move(store.read()).take();
        for (const auto& e : reader->events(100000).value()) {
            if (e.kind != orch::chartpatch::kRepairOutcomeEvent) continue;
            ++entries;
            const Json j = Json::parse(e.payload).value();
            QCOMPARE(j["status"].asString(), std::string("failed"));
            QCOMPARE(j["code"].asString(), std::string("consent.required"));
            QVERIFY2(e.payload.find("slap bass") == std::string::npos && e.payload.find("not allowed") == std::string::npos, e.payload.c_str());
        }
        QCOMPARE(entries, 1);
    }
    // Reader L3: one outcome per call. A shown section-edit result that a new Prepare drops is recorded "declined" and
    // its kept candidate is discarded; the song is unchanged.
    void supersededResultDeclined() {
        QTemporaryDir tmp;
        std::string error;
        auto c = pd::loadCase(kCases / "s-01", error);
        QVERIFY2(c.has_value(), error.c_str());
        ws::MemoryWorkspaceStore store;
        auto ids = pd::repeatableIds();
        auto svc = ws::WorkspaceService::create(store, "proof-d", *ids).value();
        QVERIFY(pd::setupSong(svc, *c, kRoot).empty());
        auto route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        QVERIFY(route->choose(true).ok());
        auto m = route->state().settings;
        m.model = "claude-opus-5-5";
        QVERIFY(route->setSettings(m).ok());
        route->setProgram(caseProgram(*c, tmp.filePath("rec.json")));
        QVERIFY(route->recordConsent(svc.info().id.str()).ok());
        auto transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"), [](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            (void)dlg.pressSend();
            return dlg.outcome();
        });
        AiVerbPanel panel(svc, "main");
        panel.setTransport(transport);
        panel.setVerb(v::Verb::SectionEdit);
        panel.setSentence(QString::fromStdString(c->sentence));
        const auto base = svc.snapshot("main").value().envelope.score;
        v::VerbScope sc;
        sc.occurrenceId = "s2";
        sc.lanes = {"KICK", "SNARE", "HATS"};
        sc.begin = base.timeMap.barToTick(4);
        sc.end = base.timeMap.barToTick(8);
        panel.setSelection(sc);
        const std::string before = scoreHash(svc);
        QVERIFY(panel.prepare());
        QVERIFY(panel.confirmSend());
        QVERIFY(QTest::qWaitFor([&] { return !panel.busy() && panel.preview()->applyEnabled(); }, 30000));
        const auto kept = panel.keptCandidate();
        QVERIFY(kept.has_value());
        // MG-4260 FR-012: the panel names the file in which the route stored the answer.
        const QString replies = CliStudioRoute::providerFolder(transport->projectDir()) + "/replies";
        const QStringList files = QDir(replies).entryList({"call-*.txt"}, QDir::Files);
        QCOMPARE(files.size(), 1);
        QVERIFY2(panel.answerBox()->whereText().contains("The full reply is saved in") && panel.answerBox()->whereText().contains(files.front()),
                 qPrintable(panel.answerBox()->whereText()));
        QCOMPARE(readAll(replies + "/" + files.front()).toStdString(), panel.answerBox()->bytes());
        QVERIFY(panel.outcomes().empty());  // shown, not decided yet
        QVERIFY(panel.prepare());           // the person prepares something else
        QCOMPARE(panel.outcomes().size(), std::size_t(1));
        QCOMPARE(panel.outcomes().back().kind, std::string("declined"));
        QVERIFY(!panel.keptCandidate().has_value());
        auto flow = orch::CandidateFlow::open(svc, "main");
        QVERIFY(flow.ok());
        QVERIFY(!flow.value().apply(*kept, ws::Actor::user(), "late apply").ok());  // discarded: cannot be applied
        QCOMPARE(scoreHash(svc), before);
    }
    void capturedCases() {
        int cases = 0, passed = 0, trips = 0, tripsPassed = 0, realCalls = 0;
        for (const auto& dir : pd::caseFolders(kCases)) {
            std::string error;
            auto c = pd::loadCase(dir, error);
            QVERIFY2(c.has_value(), error.c_str());
            const CaseRun r = runCase(*c);
            realCalls += r.realStarts;
            const std::string line = pd::resultLine(*c, r.outcome, r.textOk, r.deltaOk);
            std::printf("%s\n", line.c_str());
            const bool pass = line.compare(line.size() - 4, 4, "PASS") == 0;
            if (c->id.rfind("ra-", 0) == 0) {
                ++trips;
                tripsPassed += pass;
            } else {
                ++cases;
                passed += pass;
            }
        }
        std::printf("proof_d: %d/%d cases, round_trip: %d/%d, real_calls: %d\n", passed, cases, tripsPassed, trips, realCalls);
        QCOMPARE(cases, 24);
        QCOMPARE(passed, 24);
        QCOMPARE(trips, 2);
        QCOMPARE(tripsPassed, 2);
        QCOMPARE(realCalls, 0);
    }
};

MG_QTEST_MAIN(test_proof_d_cases, TestProofDCases)
#include "test_proof_d_cases.moc"
