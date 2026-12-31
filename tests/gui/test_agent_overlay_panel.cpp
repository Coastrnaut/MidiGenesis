// MG-444 agent overlay panel (offscreen): spoken names; legacy mode says AI work lives in a workspace; in an attached
// workspace with a stored agent candidate the grid has one row per track plus harmony and one column per section plus
// "outside", the touched cell names the candidate with exact counts and no percentage, selecting it returns the stored
// revision id and branch, and reading changes nothing.
#include "mg_test_main.h"
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "agent_overlay_panel.h"
#include "document.h"
#include "midigenesis/timeline/cues.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song() {
    Composition c;
    const char* labels[] = {"verse", "chorus"};
    for (int i = 0; i < 2; ++i) {
        Section s;
        s.label = labels[i];
        s.startBar = i * 2;
        s.bars = 2;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < 4; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b, 80});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestAgentOverlayPanel : public QObject {
    Q_OBJECT
private slots:
    void legacyMessage() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        AgentOverlayPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.statusText().contains("recorded only in a workspace"));
        QCOMPARE(panel.rowCount(), 2);     // lead + harmony
        QCOMPARE(panel.columnCount(), 3);  // verse, chorus, outside
    }

    void attachedCandidateResolves() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song();
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        auto head = svc->snapshot("main").value();
        Composition cand = head.envelope.score;
        cand.tracks[0].notes[3].pitch += 2;  // chorus
        auto env = ws::candidateEnvelope(head.envelope, cand, "candidate").value();
        auto saved = ws::saveCandidate(*svc, head, "workbench/ui", env, "workbench", "ui test");
        QVERIFY(saved.ok());
        const auto historyBefore = svc->history("main", 1000).value().size();
        AgentOverlayPanel panel(&doc);
        panel.refresh();
        QVERIFY(panel.statusText().contains("1 stored proposal(s) or candidate(s)"));
        const QString cell = panel.cellText(0, 1);
        QVERIFY(cell.contains("~1"));
        QVERIFY(!cell.contains('%'));
        QVERIFY(panel.cellText(0, 0).isEmpty());
        const QStringList ids = panel.selectCell(0, 1);
        QVERIFY(ids.contains("revision:" + QString::fromStdString(saved->revision.str())));
        QVERIFY(ids.contains("branch:" + QString::fromStdString(saved->branch)));
        QVERIFY(panel.detailLines().join("\n").contains(QString::fromStdString(saved->revision.str())));
        QCOMPARE(svc->history("main", 1000).value().size(), historyBefore);  // read only
        QVERIFY(panel.findChild<QPushButton*>("agentOverlayRefresh")->focusPolicy() != Qt::NoFocus);
        // MG-5345: after an edit the candidate is older work; the line says so in the words that the colour check holds.
        QVERIFY(doc.apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].velocity = 90;
            return okStatus();
        }));
        panel.refresh();
        panel.selectCell(0, 1);
        QString words;
        for (const auto& s : tl::cueCatalog(roll::TrackPalette::builtin(), roll::Theme::Light))
            if (s.surface == "overlay.status" && s.state == "stale") words = QString::fromStdString(s.text);
        QVERIFY(words.startsWith("staged") && words.size() > 6);
        QVERIFY2(panel.detailLines().join("\n").contains(words.mid(6)), qPrintable(panel.detailLines().join("\n")));
    }
};

MG_QTEST_MAIN(test_agent_overlay_panel, TestAgentOverlayPanel)
#include "test_agent_overlay_panel.moc"
