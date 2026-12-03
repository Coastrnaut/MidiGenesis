// MG-529: Qt-free wording for track colours and track descriptions (mg_core, pianoroll module).
// Colour words are approximate (hue family + light/dark); the track number and pattern remain the exact cues.
#include "mg_test_main.h"
#include <QtTest>

#include "midigenesis/pianoroll/naming.h"
#include "midigenesis/pianoroll/palette.h"

using namespace mg;
using namespace mg::roll;

namespace {
Rgba hex(const char* s) { return parseHexColor(s).value(); }
}  // namespace

class TestTrackNaming : public QObject {
    Q_OBJECT
private slots:
    void colourWords() {
        QCOMPARE(QString::fromStdString(colorWords(hex("#FF0000"))), QString("red"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#0055BB"))), QString("blue"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#77AAFF"))), QString("light blue"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#663377"))), QString("dark purple"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#EE5511"))), QString("orange"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#8B4513"))), QString("brown"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#00EEEE"))), QString("cyan"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#556633"))), QString("dark green"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#DD33FF"))), QString("fuchsia"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#EE99AA"))), QString("light pink"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#808080"))), QString("grey"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#000000"))), QString("black"));
        QCOMPARE(QString::fromStdString(colorWords(hex("#FFFFFF"))), QString("white"));
    }
    void everyPaletteColourHasWords() {
        const auto& p = TrackPalette::builtin();
        for (Theme t : {Theme::Light, Theme::Dark, Theme::HighContrast})
            for (const auto& c : p.colors(t)) {
                const std::string w = colorWords(c);
                QVERIFY2(!w.empty() && w.find_first_of("abcdefghijklmnopqrstuvwxyz") != std::string::npos, toHex(c).c_str());
            }
    }
    void patterns() {
        QCOMPARE(QString::fromUtf8(patternName(FillPattern::Solid).data()), QString("solid"));
        QCOMPARE(QString::fromUtf8(patternName(FillPattern::Diagonal).data()), QString("diagonal"));
        QCOMPARE(QString::fromUtf8(patternName(FillPattern::Dots).data()), QString("dots"));
        QCOMPARE(QString::fromUtf8(patternName(FillPattern::CrossHatch).data()), QString("cross-hatch"));
    }
    void trackDescriptionHasAllParts() {
        const auto& p = TrackPalette::builtin();
        const TrackStyle st = trackStyle(p, 15, Theme::Dark);  // ID 15: colour index 3, pattern index 1 (diagonal)
        const std::string d = trackDescription(st, "Bass", "bass", TrackStates{true, false, true});
        QCOMPARE(QString::fromStdString(d), QString("Track 15, Bass, colour %1, diagonal pattern, role bass, muted, locked")
                                                .arg(QString::fromStdString(colorWords(st.color))));
        const std::string plain = trackDescription(trackStyle(p, 1, Theme::Light), "", "melody", TrackStates{});
        QCOMPARE(QString::fromStdString(plain), QString("Track 1, colour %1, solid pattern, role melody")
                                                    .arg(QString::fromStdString(colorWords(trackStyle(p, 1, Theme::Light).color))));
        const std::string solo = trackDescription(trackStyle(p, 2, Theme::Light), "Lead", "", TrackStates{false, true, false});
        QVERIFY(QString::fromStdString(solo).endsWith(", soloed"));
        QVERIFY(!QString::fromStdString(solo).contains("role"));
    }
};

MG_QTEST_MAIN(test_track_naming, TestTrackNaming)
#include "test_track_naming.moc"
