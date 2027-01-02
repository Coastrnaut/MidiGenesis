// MG-4379: a request, token or cost limit is lost from the settings, and no way in the studio sends a paid request.
// Compose and Check status are in test_mg4379_lost_settings_window.cpp; here are the other ways. Each case first sends with
// whole settings (the control), then loses one limit after the other and sends nothing; the message names the lost limit.
// The studio window offscreen (tests/support/studio_accounts.h): invented keys, a MOCK adapter behind the window's real provider
// chain, and for the batch a stand-in server on 127.0.0.1. No request can leave the computer. Only functions that were there
// before the repair are used: on the code before it every case fails.
// Cases (all red before, row 3):
//   planPageSendsNothing      "Ask AI for a plan" on the Create page
//   regionActionSendsNothing  Vary, Regenerate and Revise with AI
//   sessionSendsNothing       the Composer session
//   verbSendsNothing          an AI verb with the Claude API
//   batchSendsNothing         the batch in the Provider studio: no offer, and Send stays off
#include "mg_test_main.h"
#include <QDockWidget>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QtTest>
#include <optional>

#include "../support/studio_accounts.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "ai_verb_panel.h"
#include "ai_verb_transport.h"
#include "brief_panel.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mgtest;

namespace {
struct Limit {
    const char *line, *words;
};
constexpr Limit kLimits[] = {{"studio/budgetMaxRequests", "the request limit"},
                             {"studio/budgetMaxTotalTokens", "the token limit"},
                             {"studio/budgetMaxCost", "the cost limit"}};

// Claude at its own address with all three limits; `lost` is the line that is gone.
Start limited(const char* lost = "") {
    Start s;
    s.paidAddress = true;
    s.maxRequests = 50;
    s.maxTokens = 1000000;
    s.maxCost = 5.0;
    s.lostLine = QString::fromLatin1(lost);
    return s;
}

// The control and the three losses. `press` does what the person does and returns what the window says.
void nothingSentWithoutLimit(QString (*press)(StudioWindow&)) {
    {
        StudioWindow s;
        s.open(limited());
        if (QTest::currentTestFailed()) return;
        const QString said = press(s);
        QVERIFY2(s.requests.count() > 0, qPrintable("control: nothing was sent with whole settings: " + said));
    }
    for (const Limit& l : kLimits) {
        StudioWindow s;
        s.open(limited(l.line));
        if (QTest::currentTestFailed()) return;
        const QString said = press(s);
        QVERIFY2(s.requests.count() == 0, qPrintable(QString("%1 is gone and %2 paid request(s) went out").arg(l.line).arg(s.requests.count())));
        QVERIFY2(said.contains(l.words) && said.contains("Cost and budget") && said.contains("nothing was sent"), qPrintable(said));
    }
}

QString askForPlan(StudioWindow& s) {
    auto* tabs = s.w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    BriefPanel* brief = nullptr;
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String("brief")) brief = qobject_cast<BriefPanel*>(tabs->widget(i));
    if (!brief) return "no brief page";
    composer::SongBrief b;
    b.prompt = "A bright pop song with a clear chorus.";
    b.tempo = 110;
    brief->setBrief(b);
    AiSongFlow* flow = s.w->studioShell()->aiSongFlow();
    (void)flow->askForPlan();
    flow->waitForIdle();
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
    return flow->statusText() + " " + flow->fallbackReason();
}

QString reviseRegion(StudioWindow& s) {
    orch::ContextProviderCall call;
    call.action = "revise";
    call.role = "melody";
    call.payload = R"({"schema":"test"})";
    call.content = ai::SongContent::noSong();  // MG-4338
    auto* connection = findStudioAiConnection(s.w.get());
    if (!connection) return "no connection";
    const auto connected = connection->peek(qt::ProviderEntryPoint::StudioComposeClaude);  // MG-4844: the model it is made for
    call.providerProfile = connected.profileId.toStdString();
    call.model = connected.model.toStdString();
    const auto r = connection->contextReply(call);
    if (!r.ok()) return QString::fromStdString(r.error().message);
    return r.value().failure ? QString::fromStdString(r.value().failure->message) : QString();
}

QString runSession(StudioWindow& s) {
    s.runSession();
    return s.w->composerSession()->logView()->toPlainText();
}

QString createByVerb(StudioWindow& s) {
    auto* connection = findStudioAiConnection(s.w.get());
    if (!connection) return "no connection";
    connection->setVerbApiConsentRunner([](const ai::apiroute::Preview&, const QString&) { return true; });
    if (const QString why = connection->buildVerbApiRoute(); !why.isEmpty()) return why;
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> song(ws::WorkspaceService::create(store, "lost-limit").take());
    AiVerbPanel panel(*song, "main");
    panel.setTransport(currentVerbTransport());
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence("a funk song at 100 BPM");
    if (!panel.prepare() || !panel.confirmSend()) return panel.statusText();
    (void)QTest::qWaitFor([&panel] { return !panel.busy(); }, 20000);
    return panel.statusText();
}
}  // namespace

class TestMg4379EveryPaidWay : public QObject {
    Q_OBJECT
private slots:
    void planPageSendsNothing() { nothingSentWithoutLimit(askForPlan); }
    void regionActionSendsNothing() { nothingSentWithoutLimit(reviseRegion); }
    void sessionSendsNothing() { nothingSentWithoutLimit(runSession); }
    void verbSendsNothing() { nothingSentWithoutLimit(createByVerb); }
    void batchSendsNothing() {
        for (const Limit& l : {Limit{"", ""}, kLimits[0], kLimits[1], kLimits[2]}) {
            const bool control = !*l.line;
            StudioWindow s;
            s.server.body = R"({"id":"msgbatch_T1","type":"message_batch","processing_status":"in_progress","results_url":null})";
            Start how = limited(l.line);
            how.paidAddress = false;  // the batch does not go through the MOCK: it must reach the stand-in on this computer only
            s.open(how);
            if (QTest::currentTestFailed()) return;
            auto* studio = s.w->providerStudio();
            studio->setBatchSave([](const ai::BatchRecord&) { return okStatus(); });
            studio->findChild<QPushButton*>("studioBatchOffer")->click();
            const QString said = studio->findChild<QLabel*>("studioBatchNote")->text();
            auto* send = studio->findChild<QPushButton*>("studioBatchSend");
            QVERIFY2(send->isEnabled() == control, qPrintable(QString(l.line) + ": " + said));
            send->click();
            QCOMPARE(s.server.requests.size(), qsizetype(control ? 1 : 0));
            if (!control) QVERIFY2(said.contains(l.words) && said.contains("Cost and budget") && said.contains("nothing was sent"), qPrintable(said));
        }
    }
};

MG_QTEST_MAIN(test_mg4379_every_paid_way, TestMg4379EveryPaidWay)
#include "test_mg4379_every_paid_way.moc"
