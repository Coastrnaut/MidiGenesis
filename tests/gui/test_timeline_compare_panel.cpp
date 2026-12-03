// MG-445 timeline comparison panel (offscreen): spoken names; side-by-side labels name before and after; keyboard zoom
// and scrolling on either view, and the scroll bar, keep both views on the same viewport; overlay hides the before view
// and shows the difference strip; the difference text; comparing, toggling and scrolling never change the open song,
// its undo depth, any branch head, the version history or the latest checkpoint; legacy mode compares the saved file.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLabel>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "timeline_compare_panel.h"
#include "timeline_view.h"

using namespace mg;
using namespace mg::gui;

namespace {
Composition song(int bars) {
    Composition c;
    for (int i = 0; i * 4 < bars; ++i) {
        Section s;
        s.label = "s" + std::to_string(i);
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    for (int b = 0; b < bars; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 60 + b % 12, 80});
    c.tracks.push_back(t);
    return c;
}
std::string dump(const Composition& c) { return toJson(c).dump(); }
bool sameVp(const roll::Viewport& a, const roll::Viewport& b) { return a.scrollX == b.scrollX && a.xOfTick(1920 * 7) == b.xOfTick(1920 * 7); }
int undoDepth(StudioDocument& doc) {
    int n = 0;
    while (doc.canUndo()) { doc.undo(); ++n; }
    for (int i = 0; i < n; ++i) doc.redo();
    return n;
}
}  // namespace

class TestTimelineComparePanel : public QObject {
    Q_OBJECT
private slots:
    void attachedSideBySideOverlayAndReadOnly() {
        QTemporaryDir dir;
        StudioDocument doc;
        QVERIFY(doc.attachWorkspace(dir.filePath("ws")).ok());
        QVERIFY(doc.apply("seed", [](Composition& c) {
            c = song(16);
            return okStatus();
        }));
        auto* svc = doc.workspaceService();
        auto head = svc->snapshot("main").value();
        auto alt = svc->createBranch("template/pop-3", ws::BranchKind::Alternative, head.revision.id.str(), ws::Actor::user());
        QVERIFY(alt.ok());
        {
            Composition a = song(24);  // a longer alternative
            a.tracks[0].notes[2].pitch += 5;
            ws::ChangeRequest req;
            req.branch = alt->name;
            req.baseToken = head.token.str();
            req.proposed = ws::envelopeWithScore(head.envelope, a, "alt").value();
            req.kind = ws::ChangeKind::ManualEdit;
            QVERIFY(svc->commit(req, ws::Actor::user()).ok());
        }
        auto heads = [&] {
            QStringList v;
            auto all = svc->branches().take(); for (const auto& b : all) v << QString::fromStdString(b.name + "=" + (b.head ? b.head->str() : ""));
            return v;
        };
        const QStringList h0 = heads();
        QCOMPARE(h0.size(), 2);
        const auto n0 = svc->history("main", 1000).value().size();
        const std::string song0 = dump(doc.comp());
        const QString token0 = doc.revisionToken();

        TimelineComparisonPanel panel(&doc);
        panel.resize(900, 700);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.versionRefs().contains("main") && panel.versionRefs().contains("template/pop-3"));
        QVERIFY(panel.compare("main", "template/pop-3"));
        QVERIFY(panel.findChild<QLabel*>("timelineCompareBeforeLabel")->text().startsWith("Before: main @ w1-"));
        QVERIFY(panel.findChild<QLabel*>("timelineCompareAfterLabel")->text().startsWith("After: template/pop-3 @ w1-"));
        QVERIFY(panel.differenceText().contains("Track lead:"));
        QVERIFY(panel.differenceText().contains("Section s4: added"));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());

        auto* bv = panel.beforeView();
        auto* av = panel.afterView();
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        // zoom in on the before view, scroll the after view, move the after scroll bar: always identical
        bv->setFocus();
        QTest::keyClick(bv, Qt::Key_Plus);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        av->setFocus();
        QTest::keyClick(av, Qt::Key_PageDown);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        if (auto* bar = av->findChild<QScrollBar*>("timelineScrollBar")) {
            bar->setValue(bar->value() + bar->singleStep());
            QVERIFY(sameVp(bv->viewport(), av->viewport()));
        }
        // overlay
        panel.setOverlay(true);
        QVERIFY(!bv->isVisible());
        QVERIFY(panel.findChild<QWidget*>("timelineCompareStrip")->isVisible());
        av->setFocus();
        QTest::keyClick(av, Qt::Key_Minus);
        QVERIFY(sameVp(bv->viewport(), av->viewport()));
        panel.setOverlay(false);
        QVERIFY(bv->isVisible());
        // identical
        QVERIFY(panel.compare("main", "main"));
        QVERIFY(panel.statusText().contains("identical"));

        // nothing changed anywhere
        QCOMPARE(heads(), h0);
        QCOMPARE(svc->history("main", 1000).value().size(), n0);
        QCOMPARE(dump(doc.comp()), song0);
        QCOMPARE(doc.revisionToken(), token0);
        QVERIFY(!panel.compare("no-such-branch", "main"));
        QVERIFY(panel.statusText().startsWith("Not compared"));
    }

    void legacyComparesSavedFile() {
        QTemporaryDir dir;
        StudioDocument doc;
        TimelineComparisonPanel none(&doc);
        QVERIFY(!none.compare("file", "open"));
        doc.setComposition(song(8), "load");
        QVERIFY(doc.save(dir.filePath("s.mgproj")).ok());
        QVERIFY(doc.apply("edit", [](Composition& c) {
            c.tracks[0].notes[0].pitch += 2;
            return okStatus();
        }));
        const int depth = undoDepth(doc);
        TimelineComparisonPanel panel(&doc);
        QVERIFY(panel.compare("file", "open"));
        QVERIFY(panel.differenceText().contains("~1"));
        QCOMPARE(undoDepth(doc), depth);
    }
};

MG_QTEST_MAIN(test_timeline_compare_panel, TestTimelineComparePanel)
#include "test_timeline_compare_panel.moc"
