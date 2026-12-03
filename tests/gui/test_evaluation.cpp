// MG-276 evaluation visualization: Qt model, rendered plot and export tests (offscreen; written before implementation).
#include "mg_test_main.h"
#include <algorithm>

#include <QAbstractButton>
#include <QDockWidget>
#include <QFile>
#include <QPushButton>
#include <QTableView>
#include <QTemporaryDir>
#include <QtTest>

#include "evaluation.h"
#include "mainwindow.h"
#include "midigenesis/analysis/calibration.h"

using namespace mg;
using namespace mg::gui;

namespace {
// 8 bars AABA-like: bars 0-1 and 4-5 identical material, bars 2-3 different, bars 6-7 = bars 0-1 transposed (all parts).
Composition fixture() {
    Composition c;
    c.key = {0, "major"};
    c.timeMap.setTempo(0, 120);
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.role = TrackRole::Lead; lead.name = "Lead";
    Track bass; bass.id = c.allocateId(); bass.role = TrackRole::Bass; bass.name = "Bass"; bass.channel = 1;
    auto add = [&](Track& t, Tick s, Tick d, int p, int v) { Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v; t.notes.push_back(n); };
    const int a[] = {60, 62, 64, 65}, b[] = {72, 71, 69, 67};
    for (int bar = 0; bar < 8; ++bar) {
        const bool isB = bar == 2 || bar == 3;
        const int shift = bar >= 6 ? 5 : 0;
        for (int k = 0; k < 4; ++k) add(lead, bar * 1920 + k * 480, 400, (isB ? b[k] : a[k]) + shift, isB ? 110 : 70);
        add(bass, bar * 1920, 1800, 36 + shift, 80);
    }
    c.tracks = {lead, bass};
    return c;
}
QString readAll(const QString& p) { QFile f(p); if (!f.open(QIODevice::ReadOnly)) return {}; return QString::fromUtf8(f.readAll()); }
}  // namespace

class TestEvaluation : public QObject {
    Q_OBJECT
private slots:
    void coreViewAndErrors() {
        auto v = analysis::buildEvaluationView(fixture());
        QVERIFY(v.ok());
        QCOMPARE(v.value().bars, 8);
        QCOMPARE(v.value().selfSimilarity.size(), std::size_t(8));
        QCOMPARE(v.value().selfSimilarity[0][4], 1.0);   // identical material
        QCOMPARE(v.value().selfSimilarity[0][6], 1.0);   // transposition-normalized
        QVERIFY(v.value().selfSimilarity[0][2] < 1.0);
        QCOMPARE(v.value().tension.size(), std::size_t(8));
        QCOMPARE(v.value().energy.size(), std::size_t(8));
        double mx = 0; for (const auto& p : v.value().energy) mx = std::max(mx, p.value.value_or(0));
        QCOMPARE(mx, 1.0);
        QVERIFY(*v.value().energy[2].value > *v.value().energy[0].value);  // louder bars 2-3
        QCOMPARE(v.value().tracks.size(), std::size_t(2));
        QCOMPARE(v.value().tracks[0].metrics.size(), analysis::defaultBreakdownMetrics().size());
        QCOMPARE(analysis::buildEvaluationView(fixture(), {"no.such.metric"}).error().code, std::string("evaluation.unknown_metric"));
        QCOMPARE(analysis::buildEvaluationView(fixture(), {"audio.rms_dbfs"}).error().code, std::string("evaluation.unsupported_family"));
        auto empty = analysis::buildEvaluationView(Composition{}).value();
        QCOMPARE(empty.bars, 0);
        QVERIFY(empty.selfSimilarity.empty() && empty.tracks.empty());
    }
    void candidateDifferencesSorted() {
        std::vector<analysis::MetricValue> a = {{"x.a", 0.1, "", 0.1, 1, false, ""}, {"x.b", 0.5, "", 0.5, 1, false, ""}, {"x.c", 0, "", 0, 0, true, ""}};
        std::vector<analysis::MetricValue> b = {{"x.a", 0.2, "", 0.2, 1, false, ""}, {"x.b", 0.0, "", 0.0, 1, false, ""}, {"x.c", 0.3, "", 0.3, 1, false, ""}};
        auto d = analysis::candidateDifferences(a, b);
        QCOMPARE(d.size(), std::size_t(3));
        QCOMPARE(d[0].metricId, std::string("x.b"));
        QVERIFY(std::abs(*d[0].delta + 0.5) < 1e-12);
        QCOMPARE(d[1].metricId, std::string("x.a"));
        QCOMPARE(d[2].metricId, std::string("x.c"));  // unknown last
        QVERIFY(!d[2].delta);
        auto csv = analysis::differencesCsv(d);
        QVERIFY(csv.rfind("metric,a,b,delta\n", 0) == 0);
        QVERIFY(csv.find("x.c,,0.3,\n") != std::string::npos);
    }
    void models() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        EvaluationPanel panel(&doc);
        panel.refresh();
        auto* h = panel.heatmapModel();
        QCOMPARE(h->rowCount(), 8);
        QCOMPARE(h->columnCount(), 8);
        QCOMPARE(h->data(h->index(0, 4), Qt::UserRole).toDouble(), 1.0);
        QCOMPARE(h->data(h->index(0, 4)).toString(), QString("1.000"));
        QCOMPARE(h->data(h->index(0, 4), Qt::BackgroundRole).value<QColor>(), SimilarityHeatmapModel::heatColor(1.0));
        QVERIFY(h->data(h->index(0, 2), Qt::ToolTipRole).toString().contains("bars 1 / 3"));
        QCOMPARE(h->headerData(0, Qt::Horizontal).toString(), QString("Bar 1"));
        auto* c = panel.curveModel();
        QCOMPARE(c->rowCount(), 8);
        QCOMPARE(c->columnCount(), 3);
        QCOMPARE(c->data(c->index(2, 2), Qt::UserRole).toDouble(), *panel.view().energy[2].value);
        auto* t = panel.breakdownModel();
        QCOMPARE(t->rowCount(), 2);
        QCOMPARE(t->columnCount(), 2 + int(analysis::defaultBreakdownMetrics().size()));
        QCOMPARE(t->data(t->index(0, 0)).toString(), QString("Lead"));
        QCOMPARE(t->headerData(2, Qt::Horizontal).toString(), QString::fromStdString(analysis::defaultBreakdownMetrics()[0]));
        // candidate differences
        auto other = fixture();
        for (auto& n : other.tracks[0].notes) n.pitch += 7;
        other.tracks[0].notes.pop_back();
        panel.setCandidates(fixture(), other, "A", "B");
        auto* d = panel.diffModel();
        QCOMPARE(d->rowCount(), int(analysis::computeSymbolicMetrics(other).size()));
        QCOMPARE(d->columnCount(), 4);
        QCOMPARE(d->headerData(3, Qt::Horizontal).toString(), QString("B - A"));
        const double first = std::abs(d->data(d->index(0, 3), Qt::UserRole).toDouble());
        for (int r = 1; r < d->rowCount(); ++r) {
            auto v = d->data(d->index(r, 3), Qt::UserRole);
            if (v.isValid()) QVERIFY(std::abs(v.toDouble()) <= first + 1e-12);
        }
        // document changes are picked up (panel not visible: marked stale, recomputed on refresh)
        doc.setComposition(Composition{}, "clear");
        QCoreApplication::processEvents();
        QVERIFY(panel.stale());
        panel.refresh();
        QCOMPARE(h->rowCount(), 0);
        QCOMPARE(t->rowCount(), 0);
    }
    void renderedPlot() {
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        EvaluationPanel panel(&doc);
        panel.refresh();
        auto* plot = panel.plot();
        const QSize size(400, 200);
        QImage img = plot->render(size);
        QCOMPARE(img.size(), size);
        // heatmap cells: diagonal / repeated material dark (similarity 1), A vs B section lighter
        const QRect hr = plot->heatmapRect(size);
        const double cell = double(hr.width()) / 8;
        auto cellCenter = [&](int i, int j) { return QPoint(int(hr.left() + (j + 0.5) * cell), int(hr.top() + (i + 0.5) * cell)); };
        const double s02 = panel.view().selfSimilarity[0][2];
        QCOMPARE(img.pixelColor(cellCenter(0, 0)), SimilarityHeatmapModel::heatColor(1.0));
        QCOMPARE(img.pixelColor(cellCenter(0, 4)), SimilarityHeatmapModel::heatColor(1.0));
        QCOMPARE(img.pixelColor(cellCenter(0, 2)), SimilarityHeatmapModel::heatColor(s02));
        QVERIFY(img.pixelColor(cellCenter(0, 2)).lightness() > img.pixelColor(cellCenter(0, 0)).lightness());
        // curves: the energy maximum (bar 2) is drawn at the top of the curve area in the energy colour
        const QPoint ep = plot->curvePoint(size, 2, *panel.view().energy[2].value);
        bool energyFound = false, tensionFound = false;
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy) energyFound |= img.pixelColor(ep + QPoint(dx, dy)) == EvaluationPlot::energyColor();
        QVERIFY(energyFound);
        for (const auto& p : panel.view().tension) {
            if (!p.value) continue;
            const QPoint tp = plot->curvePoint(size, p.bar, *p.value);
            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy) tensionFound |= img.pixelColor(tp + QPoint(dx, dy)) == EvaluationPlot::tensionColor();
        }
        QVERIFY(tensionFound);
        // empty view: white
        StudioDocument empty;
        EvaluationPanel ep2(&empty);
        ep2.refresh();
        QImage blank = ep2.plot()->render(size);
        QCOMPARE(blank.pixelColor(10, 10), QColor(Qt::white));
    }
    void silentBar() {
        auto c = fixture();
        for (auto& t : c.tracks)
            t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.start >= 3 * 1920 && n.start < 4 * 1920; }), t.notes.end());
        StudioDocument doc;
        doc.setComposition(c, "silent bar 4");
        EvaluationPanel panel(&doc);
        panel.refresh();
        const auto& v = panel.view();
        QCOMPARE(v.bars, 8);
        QVERIFY(!v.tension[3].value);              // no sounding material: unknown, not 0
        QCOMPARE(*v.energy[3].value, 0.0);         // no onsets: energy 0
        auto* m = panel.curveModel();
        QCOMPARE(m->data(m->index(3, 1)).toString(), QString("unknown"));
        QCOMPARE(m->data(m->index(3, 2)).toString(), QString("0.000"));
        QVERIFY(!m->data(m->index(3, 1), Qt::UserRole).isValid());
        QImage img = panel.plot()->render(QSize(400, 200));
        QVERIFY(!img.isNull());
    }
    void exportJsonCsv() {
        QTemporaryDir dir;
        StudioDocument doc;
        doc.setComposition(fixture(), "fixture");
        EvaluationPanel panel(&doc);
        panel.refresh();
        auto other = fixture();
        other.tracks[1].notes.clear();
        panel.setCandidates(fixture(), other, "with bass", "without bass");
        QVERIFY(panel.exportJson(dir.filePath("e.json")));
        auto j = Json::parse(readAll(dir.filePath("e.json")).toStdString());
        QVERIFY(j.ok());
        QCOMPARE(j.value()["schema"].asString(), std::string(analysis::kEvaluationViewSchemaVersion));
        QCOMPARE(j.value()["self_similarity"].size(), std::size_t(8));
        QCOMPARE(j.value()["tension"].size(), std::size_t(8));
        QCOMPARE(j.value()["tracks"].size(), std::size_t(2));
        QCOMPARE(j.value()["candidates"]["b"].asString(), std::string("without bass"));
        QVERIFY(j.value()["candidates"]["differences"].size() > 0);
        QVERIFY(panel.exportCsv(dir.filePath("e.csv")));
        const QStringList lines = readAll(dir.filePath("e.csv")).split('\n', Qt::SkipEmptyParts);
        QCOMPARE(lines.front(), QString("kind,row,column,value"));
        QCOMPARE(lines.filter(QRegularExpression("^similarity,")).size(), 64);
        QCOMPARE(lines.filter(QRegularExpression("^tension,")).size(), 8);
        QCOMPARE(lines.filter(QRegularExpression("^energy,")).size(), 8);
        QCOMPARE(lines.filter(QRegularExpression("^track_metric,")).size(), 2 * int(analysis::defaultBreakdownMetrics().size()));
        QVERIFY(lines.filter(QRegularExpression("^difference,")).size() > 0);
        for (const auto& l : lines) QCOMPARE(l.count(','), 3);  // no field contains a comma for this fixture
        QString err;
        QVERIFY(!panel.exportJson(dir.filePath("missing/dir/e.json"), &err));
        QVERIFY(!err.isEmpty());
    }
    void studioDockAndAccessibility() {
        QTemporaryDir d;
        MainWindow::Options o;
        o.settingsFile = d.filePath("settings.ini");
        o.journalPath = d.filePath("recovery.mgj");
        o.libraryPath = d.filePath("library.sqlite");
        o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
        o.autosaveMs = 0;
        o.audioDevice = false;
        MainWindow w(o);
        auto* dock = w.findChild<QDockWidget*>("dockEvaluation");
        QVERIFY(dock);
        auto* panel = w.findChild<EvaluationPanel*>("evaluationPanel");
        QVERIFY(panel);
        for (const char* name : {"evaluationRefresh", "evaluationExportJson", "evaluationExportCsv"}) {
            auto* b = panel->findChild<QPushButton*>(name);
            QVERIFY2(b, name);
            QVERIFY2(!b->accessibleName().isEmpty(), name);
        }
        for (QAbstractButton* b : panel->findChildren<QAbstractButton*>()) QVERIFY2(!b->accessibleName().isEmpty() || !b->text().isEmpty(), b->metaObject()->className());
        for (QTableView* t : panel->findChildren<QTableView*>()) {
            QVERIFY(!t->accessibleName().isEmpty());
            for (QAbstractButton* b : t->findChildren<QAbstractButton*>(QString(), Qt::FindDirectChildrenOnly))
                if (b->inherits("QTableCornerButton")) QVERIFY(!b->accessibleName().isEmpty());
        }
        w.document()->setComposition(fixture(), "fixture");
        dock->show();
        dock->raise();
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QTRY_VERIFY(!panel->stale());
        QCOMPARE(panel->heatmapModel()->rowCount(), 8);
    }
};

MG_QTEST_MAIN(test_evaluation, TestEvaluation)
#include "test_evaluation.moc"
