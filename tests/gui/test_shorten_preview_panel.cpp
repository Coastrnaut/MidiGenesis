// MG-3778 (CAP-0198 AC-5) section inspector shorten row (offscreen): the new controls have spoken names; Accept is off
// until a preview lists the removed bars, sections and roles; the preview changes nothing; Accept applies exactly the
// preview as one undo step and keeps the peak; a document change discards the preview.
#include "mg_test_main.h"
#include <QComboBox>
#include <QPushButton>
#include <QSpinBox>
#include <QtTest>

#include "accessible_naming.h"
#include "document.h"
#include "section_edit_panel.h"
#include "midigenesis/arrange/shorten.h"

using namespace mg;
using namespace mg::gui;

namespace {
std::string json(const Composition& c) { return toJson(c).dump(); }
Composition song() {
    Composition c;
    const struct { const char* label; int start, bars; double energy; } secs[] = {
        {"intro", 0, 2, 0.3}, {"chorus", 2, 4, 0.9}, {"chorus", 6, 4, 0.9}, {"outro", 10, 2, 0.2}};
    for (const auto& s : secs) {
        Section x;
        x.label = s.label;
        x.startBar = s.start;
        x.bars = s.bars;
        x.energy = s.energy;
        c.sections.push_back(x);
    }
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = TrackRole::Bass;
    for (int b = 0; b < 12; ++b) t.notes.push_back({c.allocateId(), Tick(b) * 1920, 480, 40 + b, 90});
    c.tracks.push_back(t);
    return c;
}
}  // namespace

class TestShortenPreviewPanel : public QObject {
    Q_OBJECT
private slots:
    void previewThenAccept() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        const auto defects = namingDefects(&panel);
        for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
        QVERIFY(defects.isEmpty());
        auto* accept = panel.findChild<QPushButton*>("sectionEditShortenAccept");
        auto* previewButton = panel.findChild<QPushButton*>("sectionEditShortenPreview");
        QVERIFY(accept && previewButton && panel.findChild<QSpinBox*>("sectionEditShortenTarget") &&
                panel.findChild<QComboBox*>("sectionEditShortenPeak"));
        QVERIFY(!accept->isEnabled());  // nothing to accept before the list is shown

        const std::string before = json(doc.comp());
        panel.setShortenTarget(8);
        QTest::mouseClick(previewButton, Qt::LeftButton);
        QVERIFY(panel.hasShortenPreview());
        QVERIFY(accept->isEnabled());
        QCOMPARE(json(doc.comp()), before);  // the list comes first
        const QString text = panel.summaryText();
        QVERIFY2(text.contains("Shorten from 12 to 8 bars (peak: chorus, bars 3-6)."), qPrintable(text));
        QVERIFY2(text.contains("Removed bars: 7-10."), qPrintable(text));
        QVERIFY2(text.contains("Removed sections: chorus (bars 7-10)."), qPrintable(text));
        QVERIFY2(text.contains("Notes removed: Bass (bass): 4."), qPrintable(text));

        // A change to the song discards the preview.
        QVERIFY(doc.apply(QStringLiteral("touch"), [](Composition& c) { c.tracks[0].notes[0].velocity = 80; return okStatus(); }));
        QVERIFY(!panel.hasShortenPreview());
        QVERIFY(!accept->isEnabled());
        QVERIFY(panel.summaryText().contains("out of date"));
        doc.undo();

        // Preview again and accept: exactly the preview, the peak kept, one undo step.
        QVERIFY(panel.previewShorten());
        auto expected = arrange::previewShorten(doc.comp(), arrange::ShortenRequest{8, std::nullopt});
        QVERIFY(expected.ok());
        QTest::mouseClick(accept, Qt::LeftButton);
        QCOMPARE(json(doc.comp()), json(expected.value().result));
        bool peak = false;
        for (const auto& s : doc.comp().sections) peak = peak || (s.label == "chorus" && s.startBar == 2 && s.bars == 4);
        QVERIFY(peak);
        QVERIFY(panel.statusText().contains("one undo step"));
        doc.undo();
        QCOMPARE(json(doc.comp()), before);
    }

    void refusedKeepsSong() {
        StudioDocument doc;
        doc.setComposition(song(), "load");
        SectionEditPanel panel(&doc);
        const std::string before = json(doc.comp());
        panel.setShortenTarget(3);  // the 4-bar peak cannot fit
        QVERIFY(!panel.previewShorten());
        QVERIFY(panel.summaryText().contains("shorten.cannot_reach"));
        QVERIFY(!panel.hasShortenPreview());
        QVERIFY(!panel.acceptShorten());
        QCOMPARE(json(doc.comp()), before);
    }
};

MG_QTEST_MAIN(test_shorten_preview_panel, TestShortenPreviewPanel)
#include "test_shorten_preview_panel.moc"
