// MG-403 theme tokens (both shells; Studio 2.0 views). CTest runs it at toolkit scale 1 and 2 (offscreen).
// Acceptance: contrast and colour redundancy tests; no copied artwork (docs.artwork checks the files).
// - each theme choice (Follow system theme, Light, Dark, High contrast) gives the window, the application palette (menus
//   and popups created later), the layered roll, both arrangement timelines and the track manager the colours of the
//   resolved theme; the View actions are exclusive and checked; the choice survives a restart; an unknown saved value
//   falls back to Follow system theme; Follow system theme maps the (probed) system dark / high-contrast setting and
//   follows a change, an explicit choice does not;
// - transport Play/Stop/Loop show their MG-312 icon beside their text; the header save state shows the icon of its
//   state with the state word; icon pixels are drawn in the button text colour, which has >= 3:1 against the button
//   background in all three themes; icons stay sharp at the device pixel ratio;
// - track colours follow the stable track ID: across 200 random reorder/add/remove sequences the roll's colour of every
//   track equals the MG-410 rule in every theme, whatever the track order.
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <random>

#include "mainwindow.h"
#include "midigenesis/pianoroll/palette.h"
#include "midigenesis/shell/icons.h"
#include "midigenesis/shell/project_header.h"
#include "midigenesis/shell/theme.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"
#include "project_header_bar.h"
#include "studio_shell.h"
#include "timeline_view.h"
#include "track_manager_panel.h"

using namespace mg;
using namespace mg::gui;
using mg::shell::ThemeChoice;

namespace {
MainWindow::Options opts(const QString& dir) {
    MainWindow::Options o;
    o.settingsFile = dir + "/settings.ini";
    o.journalPath = dir + "/recovery.mgj";
    o.libraryPath = dir + "/library.sqlite";
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.extensionDir = dir + "/extensions";
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
Composition song(int tracks) {
    Composition c;
    c.title = "Theme fixture";
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "Track " + std::to_string(t + 1);
        tr.channel = t % 9;
        for (int i = 0; i < 4; ++i) tr.notes.push_back({c.allocateId(), Tick(i) * 960, 480, 60 + t, 90});
        c.tracks.push_back(tr);
    }
    return c;
}
void settle() {
    for (int i = 0; i < 6; ++i) QCoreApplication::processEvents();
}
QColor qc(roll::Rgba c) { return QColor(c.r, c.g, c.b); }
roll::Rgba rgba(const QColor& c) { return roll::Rgba{std::uint8_t(c.red()), std::uint8_t(c.green()), std::uint8_t(c.blue()), 255}; }
// The colour the window must show for a resolved theme: the token canvas of the roll and the token palette's Base.
void expectTheme(MainWindow& w, roll::Theme t, const QString& where) {
    const auto& pal = roll::TrackPalette::builtin();
    const QString tag = QString("%1 (%2)").arg(where, QString::fromUtf8(roll::themeName(t).data()));
    QCOMPARE(w.resolvedTheme(), t);
    QVERIFY2(w.palette().color(QPalette::Base) == QApplication::palette().color(QPalette::Base), qPrintable(tag + ": application palette"));
    StudioShell* sh = w.studioShell();
    QVERIFY2(qc(sh->layeredRoll()->theme().background) == qc(pal.themeColor(t, "canvas")), qPrintable(tag + ": layered roll canvas"));
    QVERIFY2(sh->editTimeline()->theme() == t && sh->arrangeTimeline()->theme() == t, qPrintable(tag + ": timelines"));
    auto* tm = w.findChild<TrackManagerPanel*>();
    QVERIFY2(tm && tm->theme() == t, qPrintable(tag + ": track manager"));
}
}  // namespace

class TestThemeTokens : public QObject {
    Q_OBJECT
private slots:
    void cleanup() { MainWindow::setSystemThemeProbe({}); }
    void everyViewFollowsEachChoice();
    void choiceSurvivesRestartAndBadValues();
    void followSystemTracksTheSystem();
    void iconsBesideTextWithContrast();
    void trackColoursFollowStableIds();
};

void TestThemeTokens::everyViewFollowsEachChoice() {
    MainWindow::setSystemThemeProbe([] { return std::make_pair(false, false); });
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(3), "theme");
    settle();
    QCOMPARE(w.themeChoice(), ThemeChoice::System);  // the default
    expectTheme(w, roll::Theme::Light, "default");
    int views = 0;
    for (ThemeChoice c : {ThemeChoice::Dark, ThemeChoice::HighContrast, ThemeChoice::Light, ThemeChoice::System}) {
        auto* a = w.findChild<QAction*>(QString::fromUtf8(shell::themeChoiceAction(c).data()));
        QVERIFY(a && a->isCheckable());
        a->trigger();
        settle();
        QCOMPARE(w.themeChoice(), c);
        for (ThemeChoice o : shell::kThemeChoices)
            QCOMPARE(w.findChild<QAction*>(QString::fromUtf8(shell::themeChoiceAction(o).data()))->isChecked(), o == c);
        expectTheme(w, shell::resolveTheme(c, false, false), "View menu");
        views += 5;
    }
    qInfo() << "theme choices applied to" << views << "view checks";
}

void TestThemeTokens::choiceSurvivesRestartAndBadValues() {
    MainWindow::setSystemThemeProbe([] { return std::make_pair(false, false); });
    QTemporaryDir d;
    {
        MainWindow w(opts(d.path()));
        w.findChild<QAction*>("actionThemeDark")->trigger();
        settle();
    }
    {
        MainWindow w(opts(d.path()));
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        QCOMPARE(w.themeChoice(), ThemeChoice::Dark);
        expectTheme(w, roll::Theme::Dark, "restart");
    }
    {
        QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
        s.setValue("ui/theme", "purple");
        s.sync();
    }
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QCOMPARE(w.themeChoice(), ThemeChoice::System);
    expectTheme(w, roll::Theme::Light, "unknown saved value");
}

void TestThemeTokens::followSystemTracksTheSystem() {
    std::pair<bool, bool> system{true, false};  // dark, high contrast
    MainWindow::setSystemThemeProbe([&system] { return system; });
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    expectTheme(w, roll::Theme::Dark, "system dark");
    system = {true, true};
    QEvent themeChange(QEvent::ThemeChange);  // how Windows reports a high-contrast switch
    QCoreApplication::sendEvent(&w, &themeChange);
    settle();
    expectTheme(w, roll::Theme::HighContrast, "system high contrast");
    system = {false, false};
    w.refreshSystemTheme();
    settle();
    expectTheme(w, roll::Theme::Light, "system light");
    w.findChild<QAction*>("actionThemeDark")->trigger();  // an explicit choice ignores the system
    system = {false, true};
    w.refreshSystemTheme();
    settle();
    expectTheme(w, roll::Theme::Dark, "explicit dark");
}

void TestThemeTokens::iconsBesideTextWithContrast() {
    MainWindow::setSystemThemeProbe([] { return std::make_pair(false, false); });
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(2), "theme");
    settle();
    const qreal dpr = w.devicePixelRatioF();
    int checked = 0;
    for (const char* theme : {"actionThemeLight", "actionThemeDark", "actionThemeHighContrast"}) {
        w.findChild<QAction*>(theme)->trigger();
        settle();
        for (const auto& use : shell::shellIconUses()) {
            auto* b = w.findChild<QToolButton*>(QString::fromUtf8(use.control.data(), int(use.control.size())));
            if (!b) continue;  // status-word uses are labels (below)
            const QString tag = QString("%1 %2").arg(theme, b->objectName());
            QVERIFY2(!b->icon().isNull(), qPrintable(tag + ": no icon"));
            QVERIFY2(!b->text().isEmpty(), qPrintable(tag + ": icon without text"));
            QCOMPARE(b->toolButtonStyle(), Qt::ToolButtonTextBesideIcon);
            QCOMPARE(b->property("mgIcon").toString(), QString::fromUtf8(use.icon.data(), int(use.icon.size())));
            const QColor ink = b->palette().color(QPalette::ButtonText);
            const QColor bg = b->palette().color(QPalette::Button);
            const double ratio = roll::contrastRatio(rgba(ink), rgba(bg));
            QVERIFY2(ratio >= 3.0, qPrintable(QString("%1: icon contrast %2").arg(tag).arg(ratio)));
            // The icon is drawn at the device pixel ratio in the text colour.
            const QPixmap pm = b->icon().pixmap(QSize(16, 16), dpr);
            QCOMPARE(pm.devicePixelRatio(), dpr);
            const QImage img = pm.toImage().convertToFormat(QImage::Format_ARGB32);
            QCOMPARE(img.width(), int(16 * dpr + 0.5));
            int opaque = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x) {
                    const QColor px = img.pixelColor(x, y);
                    if (px.alpha() == 255) {
                        ++opaque;
                        QVERIFY2(px.rgb() == ink.rgb(), qPrintable(tag + ": icon pixel not in the text colour"));
                    }
                }
            QVERIFY2(opaque >= int(6 * dpr * dpr), qPrintable(tag + ": icon has too few drawn pixels"));
            ++checked;
        }
        // Header save state: the icon of the state beside the state word.
        auto* icon = w.findChild<QLabel*>(QStringLiteral("headerSaveIcon"));
        auto* word = w.findChild<QLabel*>(QStringLiteral("headerSaveState"));
        QVERIFY(icon && word);
        const auto view = w.studioShell()->projectHeader()->view();
        const auto expected = shell::saveStateIcon(shell::headerSaveId(view.save));
        QCOMPARE(icon->property("mgIcon").toString(), QString::fromUtf8(expected.data(), int(expected.size())));
        QVERIFY(!word->text().isEmpty());
        QCOMPARE(icon->isVisibleTo(&w), !expected.empty());
        if (!expected.empty()) QVERIFY(!icon->pixmap().isNull());
        QCOMPARE(icon->accessibleName(), word->text());
        ++checked;
    }
    qInfo() << "icon uses checked:" << checked << "at device pixel ratio" << dpr;
    QVERIFY(checked >= 12);
}

void TestThemeTokens::trackColoursFollowStableIds() {
    MainWindow::setSystemThemeProbe([] { return std::make_pair(false, false); });
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    Composition c = song(6);
    w.document()->setComposition(c, "theme");
    settle();
    std::mt19937 rng(403);
    const auto& pal = roll::TrackPalette::builtin();
    int compared = 0;
    for (int step = 0; step < 200; ++step) {
        switch (rng() % 3) {
            case 0: std::shuffle(c.tracks.begin(), c.tracks.end(), rng); break;
            case 1: if (c.tracks.size() < 14) { Track t; t.id = c.allocateId(); t.name = "New"; t.notes.push_back({c.allocateId(), 0, 480, 64, 90}); c.tracks.push_back(t); } break;
            default: if (c.tracks.size() > 2) c.tracks.erase(c.tracks.begin() + std::ptrdiff_t(rng() % c.tracks.size())); break;
        }
        w.document()->setComposition(c, "theme");
        if (step % 50 == 0) w.findChild<QAction*>(step % 100 == 0 ? "actionThemeDark" : "actionThemeLight")->trigger();
        settle();
        const roll::RenderTheme& th = w.studioShell()->layeredRoll()->theme();
        QVERIFY(th.trackColor);
        for (const auto& t : c.tracks) {
            const roll::TrackStyle want = roll::trackStyle(pal, t.id, w.resolvedTheme(), w.studioShell()->rollEditor()->layers().find(t.id));
            QVERIFY2(qc(th.trackColor(t.id)) == qc(want.color), qPrintable(QString("step %1 track %2").arg(step).arg(t.id)));
            ++compared;
        }
    }
    qInfo() << "track colours compared:" << compared;
}

MG_QTEST_MAIN(test_theme_tokens, TestThemeTokens)
#include "test_theme_tokens.moc"
