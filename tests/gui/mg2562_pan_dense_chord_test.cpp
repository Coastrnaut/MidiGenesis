// MG-2562 (extends MG-545, backlog.r8_289.ac01): panning a dense chord passage stays within the 100 ms interaction budget.
// A deterministic dense chord song (7 tracks x 16 bars, an 8-note chord on every sixteenth, 14,336 notes, pitches 36..91)
// is shown in the real layered roll like the MG-545 bench (StudioDocument + LayeredRollEditor + LayeredRollWidget,
// 1200x600, row height 8, zoom 1/13, top row 96). Real QWheelEvents (Shift = horizontal, plain = vertical, one notch each,
// timestamps 1 s apart so each is its own movement) are delivered with QCoreApplication::sendEvent; each sample ends after
// the roll has drawn the resulting frame through its own paintEvent (QWidget::render, synchronous). Every sample must move
// the view and draw exactly one frame; the nearest-rank p95 over all samples must be at most 100 ms. One untimed warm-up step per
// direction. The report mg2562_pan_dense_chord.json is written into the working folder (the build tree). Planted faults:
// a sample without movement and a sample set over budget must fail the oracle. Offscreen, offline.
#include "mg_test_main.h"
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QWheelEvent>
#include <QtTest>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <string>
#include <vector>

#include "document.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/stress.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

using namespace mg;
using namespace mg::roll;
using Clock = std::chrono::steady_clock;

namespace {

constexpr int kW = 1200, kH = 600;
constexpr double kBudgetMs = 100.0;
constexpr int kHorizontal = 120, kVertical = 60;

struct PanSample {
    bool horizontal = true;
    double ms = 0;
    bool moved = false;
    int frames = 0;
};

struct Stats {
    std::size_t n = 0;
    double p50 = 0, p95 = 0, max = 0;
};

struct Verdict {
    bool ok = false;
    QString reason;
    Stats all;
};

double nearestRank(std::vector<double> v, double q) {
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end());
    const auto rank = std::size_t(std::ceil(q * double(v.size())));
    return v[std::clamp<std::size_t>(rank, 1, v.size()) - 1];
}

Stats statsOf(const std::vector<PanSample>& s, int which) {  // which: 0 all, 1 horizontal, 2 vertical
    std::vector<double> ms;
    for (const PanSample& p : s)
        if (which == 0 || (which == 1) == p.horizontal) ms.push_back(p.ms);
    Stats st;
    st.n = ms.size();
    st.p50 = nearestRank(ms, 0.50);
    st.p95 = nearestRank(ms, 0.95);
    st.max = ms.empty() ? 0 : *std::max_element(ms.begin(), ms.end());
    return st;
}

// The oracle: every sample moved the view and drew exactly one frame, and p95 is within budget.
Verdict judge(const std::vector<PanSample>& s, double budgetMs) {
    Verdict v;
    v.all = statsOf(s, 0);
    if (s.empty()) v.reason = QStringLiteral("no samples");
    else if (std::any_of(s.begin(), s.end(), [](const PanSample& p) { return !p.moved; })) v.reason = QStringLiteral("no movement");
    else if (std::any_of(s.begin(), s.end(), [](const PanSample& p) { return p.frames < 1; })) v.reason = QStringLiteral("no frame");
    else if (std::any_of(s.begin(), s.end(), [](const PanSample& p) { return p.frames > 1; })) v.reason = QStringLiteral("more than one frame");
    else if (v.all.p95 > budgetMs) v.reason = QStringLiteral("p95 over budget");
    else v.ok = true;
    return v;
}

Composition denseChordSong() {
    Composition c;
    for (int k = 0; k < 7; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = "Chords " + std::to_string(k + 1);
        t.channel = k;
        for (int step = 0; step < 16 * 16; ++step)
            for (int v = 0; v < 8; ++v) {
                Note n;
                n.id = c.allocateId();
                n.start = Tick(step) * 120;
                n.duration = 120;
                n.pitch = 36 + 8 * k + v;
                n.velocity = 90;
                t.notes.push_back(n);
            }
        c.tracks.push_back(std::move(t));
    }
    return c;
}

class PaintCounter : public QObject {
public:
    int paints = 0;
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::Paint) ++paints;
        return QObject::eventFilter(o, e);
    }
};

QJsonObject statsJson(const Stats& s) {
    auto r4 = [](double x) { return std::round(x * 10000.0) / 10000.0; };
    return QJsonObject{{"samples", qint64(s.n)}, {"p50_ms", r4(s.p50)}, {"p95_ms", r4(s.p95)}, {"max_ms", r4(s.max)}};
}

}  // namespace

class TestMg2562PanDenseChord : public QObject {
    Q_OBJECT
private slots:
    void panDenseChordWithinBudget();
};

void TestMg2562PanDenseChord::panDenseChordWithinBudget() {
    const Composition song = denseChordSong();
    std::size_t total = 0;
    for (const Track& t : song.tracks) total += t.notes.size();
    QCOMPARE(total, std::size_t(14336));

    gui::StudioDocument doc;
    doc.setComposition(song, QStringLiteral("dense chord"));
    gui::LayeredRollWidget view;
    view.resize(kW, kH);
    view.show();
    gui::LayeredRollEditor editor(&doc, &view);
    PaintCounter painted;
    view.installEventFilter(&painted);
    QImage frame(kW, kH, QImage::Format_ARGB32_Premultiplied);
    Viewport vp = view.viewport();
    vp.width = kW;
    vp.height = kH;
    vp.rowHeight = 8;
    vp.zoom = {1, 13};
    vp.scrollX = 0;
    vp.scrollY = std::int64_t(127 - 96) * vp.rowHeight;
    view.setViewport(vp);
    view.render(&frame);
    const std::size_t inView = drawnNotes(view.currentDrawList(), *view.scene()).size();
    QVERIFY2(inView >= 1000, qPrintable(QStringLiteral("only %1 notes in view").arg(inView)));

    ulong stamp = 1000;
    int hDir = -1, vDir = -1;  // angle delta sign: negative scrolls right / down
    auto step = [&](bool horizontal, bool timed) {
        PanSample s;
        s.horizontal = horizontal;
        for (int attempt = 0; attempt < 2; ++attempt) {
            const Viewport before = view.viewport();
            const int dir = horizontal ? hDir : vDir;
            const QPointF at(kW / 2.0, kH / 2.0);
            QWheelEvent e(at, view.mapToGlobal(at), QPoint(), QPoint(0, 120 * dir), Qt::NoButton,
                          horizontal ? Qt::ShiftModifier : Qt::NoModifier, Qt::NoScrollPhase, false);
            e.setTimestamp(stamp += 1000);
            const int paintsBefore = painted.paints;
            const auto t0 = Clock::now();
            QCoreApplication::sendEvent(&view, &e);
            view.render(&frame);
            s.ms = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
            s.frames = painted.paints - paintsBefore;
            const Viewport after = view.viewport();
            s.moved = horizontal ? after.scrollX != before.scrollX : after.scrollY != before.scrollY;
            if (s.moved || !timed) break;
            // At the song's end or the top row: reverse and take the step again.
            (horizontal ? hDir : vDir) = -dir;
        }
        return s;
    };
    (void)step(true, false);  // warm-up, untimed
    (void)step(false, false);
    std::vector<PanSample> samples;
    for (int i = 0; i < kHorizontal; ++i) samples.push_back(step(true, true));
    for (int i = 0; i < kVertical; ++i) samples.push_back(step(false, true));

    const Verdict v = judge(samples, kBudgetMs);
    const Stats h = statsOf(samples, 1), vert = statsOf(samples, 2);

    QJsonObject report{
        {"format", "mg.pan_latency/1"},
        {"budget_ms", kBudgetMs},
        {"case", QJsonObject{{"name", "dense_chord"}, {"notes", qint64(total)}, {"notes_in_view", qint64(inView)},
                             {"fingerprint", QString::fromStdString(stressFingerprint(song))}}},
        {"platform", QGuiApplication::platformName()},
        {"cpu", QString::fromStdString(mg::platform::cpuBrand().value_or("unknown CPU"))},
        {"horizontal", statsJson(h)},
        {"vertical", statsJson(vert)},
        {"all", statsJson(v.all)},
        {"ok", v.ok},
    };
    if (!v.ok) report["reason"] = v.reason;
    QFile out(QStringLiteral("mg2562_pan_dense_chord.json"));
    QVERIFY(out.open(QIODevice::WriteOnly | QIODevice::Truncate));
    out.write(QJsonDocument(report).toJson(QJsonDocument::Indented));
    out.close();
    std::printf("mg2562 pan dense_chord: %zu samples (%zu horizontal, %zu vertical), %zu notes in view, p50 %.2f ms, p95 %.2f ms, "
                "max %.2f ms, budget %.0f ms\n",
                v.all.n, h.n, vert.n, inView, v.all.p50, v.all.p95, v.all.max, kBudgetMs);
    QVERIFY2(v.ok, qPrintable(v.reason));
    QCOMPARE(h.n, std::size_t(kHorizontal));
    QCOMPARE(vert.n, std::size_t(kVertical));

    // Planted faults: the oracle must reject a pan that did not move and a sample set over budget.
    std::vector<PanSample> still = samples;
    still[still.size() / 2].moved = false;
    const Verdict a = judge(still, kBudgetMs);
    std::vector<PanSample> slow = samples;
    for (PanSample& p : slow) p.ms += kBudgetMs + 1.0;
    const Verdict b = judge(slow, kBudgetMs);
    std::vector<PanSample> twice = samples;  // FR-003: a step that draws the roll twice
    twice[twice.size() / 2].frames = 2;
    const Verdict c = judge(twice, kBudgetMs);
    std::printf("planted fault (two frames): %s\n", !c.ok && c.reason == QLatin1String("more than one frame") ? "caught" : "MISSED");
    std::printf("planted fault (no movement): %s\n", !a.ok && a.reason == QLatin1String("no movement") ? "caught" : "MISSED");
    std::printf("planted fault (over budget): %s\n", !b.ok && b.reason == QLatin1String("p95 over budget") ? "caught" : "MISSED");
    QVERIFY(!a.ok && a.reason == QLatin1String("no movement"));
    QVERIFY(!b.ok && b.reason == QLatin1String("p95 over budget"));
    QVERIFY(!c.ok && c.reason == QLatin1String("more than one frame"));
}

MG_QTEST_MAIN(mg2562_pan_dense_chord, TestMg2562PanDenseChord)
#include "mg2562_pan_dense_chord_test.moc"
