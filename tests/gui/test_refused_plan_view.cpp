// MG-624 refused plan view and local repair (offscreen Studio 2.0 window over a real song workspace folder). The
// provider is a scripted mock (ai::ScriptedModelProvider, isMock true): nothing is sent over any network.
// Journey: the model's two plans are refused -> the step panel offers "Show refused plan" -> the dialog shows the reasons
// as text and the kept MGL -> an edit that still fails keeps the Plan step with new reasons -> a valid edit makes the
// attempt a person-repaired proposal and the flow moves to plan review; the mock received only the two original
// requests; reopening the song shows the refusal-free review step without any provider call.
// MG-4149: with the person's name list beside the window's settings file (names invented), a plan with a listed name is
// refused in the window and in the repair field; a list that cannot be read stops the question and the repair. Planted
// faults: the list is not handed over; the repair checks without it; an unreadable list counts as empty.
#include "mg_test_main.h"
#include <QDirIterator>
#include <QDockWidget>
#include <QFile>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <algorithm>
#include <memory>

#include "ai_song_flow.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_artist_scan.h"
#include "refused_plan_dialog.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options opts(QTemporaryDir& d, const QString& folder) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath(folder);
    return o;
}

std::string exampleMgl() {
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") return e.text;
    return {};
}

ai::StructuredResponse reply(std::string text) {
    ai::StructuredResponse r;
    r.text = std::move(text);
    r.stopReason = ai::StopReason::EndTurn;
    return r;
}

void settle() {
    for (int i = 0; i < 5; ++i) QCoreApplication::processEvents();
}

bool writeList(QTemporaryDir& d, const QByteArray& bytes) {
    QFile f(d.filePath("name-list.txt"));
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(bytes) == bytes.size();
}

// Files below the window's folder, the list itself left out, that hold `text`.
QStringList filesHolding(const QTemporaryDir& d, const char* text) {
    QStringList found;
    QDirIterator it(d.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        QFile f(it.next());
        if (!f.fileName().endsWith(QStringLiteral("name-list.txt")) && f.open(QIODevice::ReadOnly) && f.readAll().contains(text)) found << f.fileName();
    }
    return found;
}

const QByteArray kNames = "# private\nZorblax Quintet\nQuib Ferro\n";
const QByteArray kUtf16("\xFF\xFEQ\0u\0i\0b\0", 10);

const char* kBad1 = "MGL 1\nSECTION\n";
const char* kBad2 = "MGL 1\nCOMPOSITION \"Kept\"\nTEMPO 100\nSECTION A EIGHT BARS\n";

}  // namespace

class TestRefusedPlanView : public QObject {
    Q_OBJECT
private slots:
    void viewAndRepair();
    void listedNameIsRefusedAndRepaired();
    void unreadableListStopsQuestionAndRepair();
};

void TestRefusedPlanView::viewAndRepair() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    const std::string good = exampleMgl();
    QVERIFY(!good.empty());
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-refusing-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{reply(kBad1), reply(kBad2)});
    {
        auto w = std::make_unique<MainWindow>(opts(d, "refused.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        QVERIFY(flow);
        flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
        QVERIFY(w->composeWithAi());
        settle();
        auto* panel = w->findChild<AiSongFlowPanel*>();
        QVERIFY(panel);
        QVERIFY(!panel->refusedButton()->isVisibleTo(panel));
        auto* briefTab = w->findChild<BriefPanel*>();
        QVERIFY(briefTab);
        composer::SongBrief brief;
        brief.prompt = "A calm song with soft keys.";
        briefTab->setBrief(brief);

        QVERIFY(panel->triggerPrimary());
        flow->waitForIdle();
        settle();
        QCOMPARE(mock->calls(), 2);
        QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
        QVERIFY(flow->fallbackAnnounced());
        auto refused = flow->refusedAttempt();
        QVERIFY(refused.has_value());
        QCOMPARE(QString::fromStdString(refused->refusedMgl), QString::fromUtf8(kBad2));
        QVERIFY(panel->refusedButton()->isVisibleTo(panel));
        QVERIFY(!panel->refusedButton()->accessibleName().isEmpty());
        QVERIFY2(flow->statusText().contains(QStringLiteral("Show refused plan")), qPrintable(flow->statusText()));

        RefusedPlanDialog* dlg = panel->openRefusedPlan();
        QVERIFY(dlg);
        settle();
        QCOMPARE(dlg->editor()->toPlainText(), QString::fromUtf8(kBad2));
        QVERIFY(!dlg->reasonsLabel()->text().isEmpty());
        QVERIFY2(dlg->reasonsLabel()->text().contains(QString::fromStdString(refused->reasons.front().code)), qPrintable(dlg->reasonsLabel()->text()));
        QVERIFY(!dlg->editor()->accessibleName().isEmpty());
        QVERIFY(!dlg->checkButton()->accessibleName().isEmpty());
        QVERIFY(dlg->editor()->focusPolicy() & Qt::TabFocus);
        QVERIFY(dlg->checkButton()->focusPolicy() & Qt::TabFocus);

        // Still invalid: stays in the Plan step, new reasons shown, nothing sent.
        dlg->editor()->setPlainText(QStringLiteral("MGL 1\nCOMPOSITION \"Kept\"\nTEMPO 100\n\nSECTION A EIGHT\n"));
        QVERIFY(!dlg->checkAgain());
        QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
        QVERIFY(dlg->resultLabel()->text().contains(QStringLiteral("not valid")));
        QCOMPARE(flow->refusedAttempt()->repairs, 1);

        // Valid: the flow moves to plan review with a person-repaired plan.
        bool ready = false;
        QString readySource;
        connect(flow, &AiSongFlow::planReady, this, [&](const orch::PlanDraft&, const QString&, const QString& source) {
            ready = true;
            readySource = source;
        });
        dlg->editor()->setPlainText(QString::fromStdString(good));
        QVERIFY2(dlg->checkAgain(), qPrintable(dlg->resultLabel()->text()));
        settle();
        QVERIFY(ready);
        QVERIFY2(readySource.contains(QStringLiteral("repaired by you")), qPrintable(readySource));
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QVERIFY(flow->proposal().has_value() && flow->proposal()->provenance.personRepaired);
        QVERIFY(!flow->refusedAttempt().has_value());
        QCOMPARE(mock->calls(), 2);  // nothing was resent
    }
    {
        // Reopen: the step is derived from the saved work; no provider call.
        auto w = std::make_unique<MainWindow>(opts(d, "refused.mgworkspace"));
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
        AiSongFlow* flow = w->studioShell()->aiSongFlow();
        QVERIFY(flow && flow->begin());
        QCOMPARE(flow->step(), composer::AiFlowStep::Review);
        QCOMPARE(mock->calls(), 2);
    }
}

void TestRefusedPlanView::listedNameIsRefusedAndRepaired() {
    QTemporaryDir d;
    QVERIFY(d.isValid() && writeList(d, kNames));
    const std::string clean = exampleMgl();
    std::string named = clean;
    const auto at = named.find("Minimal form");
    QVERIFY(at != std::string::npos);
    named.replace(at, std::string("Minimal form").size(), "Zorblax Quintet tribute");
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-naming-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{reply(named), reply(named)});
    auto w = std::make_unique<MainWindow>(opts(d, "named.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    QVERIFY(flow);
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QStringList told;
    connect(flow, &AiSongFlow::statusChanged, this, [&](const QString& text) { told << text; });
    QVERIFY(w->composeWithAi());
    settle();
    auto* panel = w->findChild<AiSongFlowPanel*>();
    auto* briefTab = w->findChild<BriefPanel*>();
    QVERIFY(panel && briefTab);
    composer::SongBrief brief;
    brief.prompt = "A calm song with soft keys.";
    briefTab->setBrief(brief);

    QVERIFY(panel->triggerPrimary());
    flow->waitForIdle();
    settle();
    QCOMPARE(mock->calls(), 2);
    QVERIFY2(!told.filter(QStringLiteral("2 name(s) of your list are checked.")).isEmpty(), qPrintable(told.join('\n')));
    QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
    QVERIFY(!flow->proposal().has_value());
    const auto refused = flow->refusedAttempt();
    QVERIFY(refused.has_value());
    const auto byName = [](const std::vector<orch::PlanReason>& reasons) {
        return std::any_of(reasons.begin(), reasons.end(), [](const orch::PlanReason& r) { return r.code == orch::kPlanArtistReferenceCode && r.where == "line 2"; });
    };
    QVERIFY(byName(refused->reasons));

    // The repair field checks with the list too: the unchanged text stays refused, the text without the name is accepted.
    RefusedPlanDialog* dlg = panel->openRefusedPlan();
    QVERIFY(dlg);
    settle();
    QVERIFY(byName(flow->checkRepair(dlg->editor()->toPlainText())));
    QVERIFY(!dlg->checkAgain());
    QVERIFY(byName(flow->refusedAttempt()->reasons));
    QVERIFY2(dlg->reasonsLabel()->text().contains(QString::fromUtf8(orch::kPlanArtistReferenceCode)) && dlg->reasonsLabel()->text().contains(QStringLiteral("line 2")),
             qPrintable(dlg->reasonsLabel()->text()));
    QVERIFY(!dlg->reasonsLabel()->text().contains(QStringLiteral("Quib Ferro")));
    QVERIFY(!flow->proposal().has_value());
    dlg->editor()->setPlainText(QString::fromStdString(clean));
    QVERIFY2(dlg->checkAgain(), qPrintable(dlg->resultLabel()->text()));
    settle();
    QCOMPARE(flow->step(), composer::AiFlowStep::Review);
    QVERIFY(flow->proposal().has_value() && flow->proposal()->provenance.personRepaired);
    QCOMPARE(mock->calls(), 2);
    QVERIFY2(told.filter(QStringLiteral("Quib Ferro")).isEmpty(), qPrintable(told.join('\n')));

    // The song, the journal and the records of the window hold the refused plan's own words, and no other name of the list.
    w.reset();
    QVERIFY(!filesHolding(d, "Zorblax Quintet").isEmpty());  // control: the search finds what is kept
    const QStringList leaked = filesHolding(d, "Quib Ferro");
    QVERIFY2(leaked.isEmpty(), qPrintable(leaked.join(QStringLiteral(", "))));
}

void TestRefusedPlanView::unreadableListStopsQuestionAndRepair() {
    QTemporaryDir d;
    QVERIFY(d.isValid() && writeList(d, kUtf16));
    const QString file = QStringLiteral("name-list.txt");
    auto mock = std::make_shared<ai::ScriptedModelProvider>("scripted-refusing-mock", ai::localCompatibleCapabilities(false),
                                                            std::vector<ai::StructuredResponse>{reply(kBad1), reply(kBad2)});
    auto w = std::make_unique<MainWindow>(opts(d, "unreadable.mgworkspace"));
    w->show();
    QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    AiSongFlow* flow = w->studioShell()->aiSongFlow();
    QVERIFY(flow);
    flow->setProviderSource([mock] { return AiSongFlow::Connection{mock, {}, {}}; });
    QVERIFY(w->composeWithAi());
    settle();
    auto* panel = w->findChild<AiSongFlowPanel*>();
    auto* briefTab = w->findChild<BriefPanel*>();
    QVERIFY(panel && briefTab);
    composer::SongBrief brief;
    brief.prompt = "A calm song with soft keys.";
    briefTab->setBrief(brief);

    const auto before = flow->step();
    (void)panel->triggerPrimary();
    flow->waitForIdle();
    settle();
    QCOMPARE(mock->calls(), 0);
    QCOMPARE(flow->step(), before);
    QVERIFY(!flow->refusedAttempt().has_value() && !flow->proposal().has_value() && !flow->fallbackAnnounced());
    QVERIFY2(flow->statusText().startsWith(QStringLiteral("Nothing was asked:")) && flow->statusText().contains(file) &&
                 flow->statusText().contains(QStringLiteral("UTF-8")),
             qPrintable(flow->statusText()));

    // The list is repaired: the question goes out. Then the list breaks again: the repaired plan is not saved.
    QVERIFY(writeList(d, kNames));
    QVERIFY(panel->triggerPrimary());
    flow->waitForIdle();
    settle();
    QCOMPARE(mock->calls(), 2);
    QVERIFY(flow->refusedAttempt().has_value());
    const int repairs = flow->refusedAttempt()->repairs;
    RefusedPlanDialog* dlg = panel->openRefusedPlan();
    QVERIFY(dlg);
    settle();
    QVERIFY(writeList(d, kUtf16));
    dlg->editor()->setPlainText(QString::fromStdString(exampleMgl()));
    QVERIFY(!dlg->checkAgain());
    QVERIFY2(dlg->resultLabel()->text().startsWith(QStringLiteral("Not saved")) && dlg->resultLabel()->text().contains(file), qPrintable(dlg->resultLabel()->text()));
    QCOMPARE(flow->refusedAttempt()->repairs, repairs);
    QVERIFY(!flow->proposal().has_value());
    QCOMPARE(flow->step(), composer::AiFlowStep::Plan);
}

MG_QTEST_MAIN(test_refused_plan_view, TestRefusedPlanView)
#include "test_refused_plan_view.moc"
