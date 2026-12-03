// MG-440 motif lane panel (offscreen, read-only): spoken names; motif and occurrence rows with relations in words;
// the filter narrows to one motif; keyboard selection of an occurrence emits its exact track and time range; the list
// is rebuilt after a document change; the panel never changes the song.
#include "mg_test_main.h"
#include <QComboBox>
#include <QListWidget>
#include <QSignalSpy>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "midigenesis/generators/generators.h"
#include "motif_lane_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string dump(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "lead";
    c.tracks.push_back(t);
    gen::Motif m;
    m.id = "theme";
    m.degrees = {0, 2, 1, 4};
    m.durations = {480, 480, 240, 960};
    m.velocities = {90, 90, 90, 90};
    gen::Context ctx;
    c.motifs.push_back(gen::toMotifDef(m, "test fixture"));
    for (Tick at : {Tick(0), Tick(3840)})
        for (Note n : gen::placeMotif(at == 0 ? m : gen::invert(m), at, ctx, 60)) {
            n.id = c.allocateId();
            c.tracks[0].notes.push_back(n);
        }
    gen::Motif other = m;
    other.id = "riff";
    for (Note n : gen::placeMotif(other, 7680, ctx, 60)) {
        n.id = c.allocateId();
        c.tracks[0].notes.push_back(n);
    }
    return c;
}
}  // namespace

class TestMotifLanePanel : public QObject {
    Q_OBJECT
private slots:
    void namesRowsFilterAndSelection() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        const std::string before = dump(doc.comp());
        MotifLanePanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        QVERIFY(panel.laneText().contains("Motif 'theme'"));
        QVERIFY(panel.laneText().contains("inverted"));
        QVERIFY(panel.laneText().contains("Unknown motif 'riff'"));

        auto* list = panel.findChild<QListWidget*>("motifLaneList");
        auto* filter = panel.findChild<QComboBox*>("motifLaneFilter");
        QVERIFY(list && filter);
        QCOMPARE(filter->count(), 3);  // all, theme, riff
        const int all = list->count();
        filter->setCurrentIndex(1);
        QVERIFY(list->count() < all);
        for (int i = 0; i < list->count(); ++i) QVERIFY(!list->item(i)->text().contains("riff"));

        QSignalSpy spy(&panel, &MotifLanePanel::occurrenceActivated);
        list->setFocus();
        list->setCurrentRow(0);  // the motif row
        QTest::keyClick(list, Qt::Key_Down);  // first occurrence
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.at(0).at(1).toLongLong(), 0LL);
        QCOMPARE(spy.at(0).at(2).toLongLong(), 2160LL);
        QCOMPARE(spy.at(0).at(0).toULongLong(), quint64(doc.comp().tracks[0].id));
        QCOMPARE(dump(doc.comp()), before);  // read-only
    }

    void rebuildsAfterChange() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        MotifLanePanel panel(&doc);
        QVERIFY(panel.laneText().contains("Unknown motif 'riff'"));
        QVERIFY(doc.apply("store riff", [](Composition& c) {
            c.motifs.push_back({"riff", {0, 2, 1, 4}, {480, 480, 240, 960}, ""});
            return okStatus();
        }));
        QVERIFY(!panel.laneText().contains("Unknown motif 'riff'"));
        QVERIFY(panel.laneText().contains("lineage not stored in the song"));
    }
};

MG_QTEST_MAIN(test_motif_lane_panel, TestMotifLanePanel)
#include "test_motif_lane_panel.moc"
