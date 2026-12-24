// MG-4341: before each send the person reads whether the song has private parts. Every place that starts an AI shows the line above its
// button, for each state of the marks, without a click, also after a mark was set in another window of the same song. Offscreen,
// original music, no provider, no network.
#include "mg_test_main.h"
#include <QAccessible>
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "../core_standalone/private_canary.h"
#include "ai_verb_panel.h"
#include "brief_panel.h"
#include "composer_session.h"
#include "context_action_dialog.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/workspace/service.h"
#include "panels.h"
#include "private_line.h"
#include "revision_request_panel.h"

using namespace mg;
using namespace mg::gui;
namespace pc = private_canary;

namespace {

struct State {
    const char* name;
    Composition song;
    const char* words;
};
std::vector<State> states() {
    return {{"none", pc::song(), "No part of this song is marked private."},
            {"parts", pc::withParts(), "Not sent: parts of this song are marked private"},
            {"whole", pc::whole(), "Not sent: this song is private as a whole. Remove the mark in \"Private parts\" if an AI may see it."},
            {"unreadable", pc::unreadable(), "Not sent: the private marks of this song can't be read"}};
}

// The line that stands directly above `button` in the same panel.
PrivateLine* lineAbove(QWidget* panel, const char* button) {
    auto* b = panel->findChild<QPushButton*>(QString::fromLatin1(button));
    if (!b) return nullptr;
    PrivateLine* best = nullptr;
    int bestY = -1;
    const int limit = b->mapTo(panel, QPoint(0, 0)).y();
    for (auto* l : panel->findChildren<PrivateLine*>()) {
        const int y = l->mapTo(panel, QPoint(0, 0)).y();
        if (y <= limit && y > bestY) {
            best = l;
            bestY = y;
        }
    }
    return best;
}

MainWindow::Options options(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("yard.mgworkspace");
    return o;
}

}  // namespace

class TestPrivateLine : public QObject {
    Q_OBJECT
private slots:
    void every_place();
};

void TestPrivateLine::every_place() {
    QTemporaryDir d;
    MainWindow w(options(d));
    auto* doc = w.document();
    QVERIFY(doc->workspaceService());
    auto& song = *doc->workspaceService();
    QString why;
    const auto set = [&](const Composition& c) {
        doc->setComposition(c, QStringLiteral("test song"));
        return doc->flushAutosave(&why);
    };
    QVERIFY2(set(pc::song()), qPrintable(why));

    orch::ContextActionRequest region;
    region.action = orch::ContextActionKind::Regenerate;
    region.context.activeTrack = doc->comp().tracks[0].id;
    region.context.fromBar = 1;
    region.context.toBar = 2;
    struct Place {
        const char* name;
        std::unique_ptr<QWidget> widget;
        const char* button;  // starts the send; empty: any line of the widget
    };
    std::vector<Place> places;
    places.push_back({"AI verbs", std::make_unique<AiVerbPanel>(song, "main"), "aiVerbSend"});
    places.push_back({"New song with AI and Brief", std::make_unique<AiVerbPanel>(song, "main"), "proofESend"});
    places.push_back({"Regenerate, Vary, Revise", std::make_unique<ContextActionDialog>(song, QStringLiteral("main"), region, ContextProviderInfo{}), "contextActionCreate"});
    places.push_back({"revision of a candidate", std::make_unique<RevisionRequestPanel>(song), "revisionRequestSubmit"});
    places.push_back({"start of the Composer's roles", std::make_unique<ComposerSessionPanel>(doc), "sessionStartPlan"});
    places.push_back({"brief", std::make_unique<BriefPanel>(doc), "briefPlan"});
    auto wizard = std::make_unique<CompositionWizard>();
    w.configureWizard(*wizard);
    places.push_back({"Generate > Compose", std::move(wizard), ""});
    for (auto& p : places) {
        p.widget->resize(700, 1400);
        p.widget->show();
        QVERIFY2(QTest::qWaitForWindowExposed(p.widget.get()), p.name);
    }
    for (const auto& state : states()) {
        QVERIFY2(set(state.song), qPrintable(why));
        for (auto& p : places) {
            PrivateLine* line = *p.button ? lineAbove(p.widget.get(), p.button) : p.widget->findChild<PrivateLine*>();
            QVERIFY2(line, qPrintable(QStringLiteral("no line at: ") + QString::fromUtf8(p.name)));
            QVERIFY2(line->isVisible(), p.name);
            // Nobody clicks: the line follows by itself.
            QTRY_VERIFY2_WITH_TIMEOUT(line->text().startsWith(QString::fromUtf8(state.words)),
                                      qPrintable(QString::fromUtf8(p.name) + ", " + state.name + ": " + line->text()), 8000);
            auto* read = QAccessible::queryAccessibleInterface(line);
            QVERIFY2(read, p.name);
            QCOMPARE(read->text(QAccessible::Name), line->text());
        }
    }

    // A song batch sends briefs only; its pages say so.
    auto* note = w.findChild<QLabel*>(QStringLiteral("factoryPrivateNote"));
    QVERIFY(note);
    QCOMPARE(note->text(), QStringLiteral("A song batch sends no part of the open song."));
    note = w.findChild<QLabel*>(QStringLiteral("studioBatchPrivate"));
    QVERIFY(note);
    QCOMPARE(note->text(), QStringLiteral("This batch holds no part of a song."));
}

MG_QTEST_MAIN(test_private_line, TestPrivateLine)
#include "test_private_line.moc"
