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
// - MG-1558 (backlog.cap_0192.ac03_roll_uses_system_contrast_palette): while the (simulated) system high-contrast theme
//   is on, Follow system theme and High contrast draw the layered roll in the system pairs: background and row shade in
//   window, text and grid in window text, the selected-note outline and the playhead in highlight; off again, or an
//   explicit Dark choice, gives the token colours back; nothing about the pairs is saved in the settings.
#include "mg_test_main.h"
#include <algorithm>
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QIcon>
#include <QImage>
#include <QLabel>
#include <QMenuBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>
#include <random>
#include <set>

#include "editors.h"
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
    auto* classic = w.findChild<TrackPanel*>();
    QVERIFY2(classic && classic->colorTheme() == t, qPrintable(tag + ": classic track panel"));
}
}  // namespace

class TestThemeTokens : public QObject {
    Q_OBJECT
private slots:
    void cleanup() {
        MainWindow::setSystemThemeProbe({});
        MainWindow::setSystemContrastProbe({});
    }
    void everyViewFollowsEachChoice();
    void classicShellFollowsEachChoice();
    void choiceSurvivesRestartAndBadValues();
    void followSystemTracksTheSystem();
    void iconsBesideTextWithContrast();
    void trackColoursFollowStableIds();
    void systemContrastPairs();
};

// MG-1558: the roll's drawn colours against simulated system pairs.
void TestThemeTokens::systemContrastPairs() {
    std::pair<bool, bool> system{false, true};  // dark, high contrast
    MainWindow::setSystemThemeProbe([&system] { return system; });
    const roll::SystemContrastPairs pairs{{16, 0, 48, 255}, {255, 255, 0, 255}, {0, 230, 255, 255}, {0, 0, 0, 255}};
    MainWindow::setSystemContrastProbe([&pairs] { return std::optional<roll::SystemContrastPairs>(pairs); });
    QTemporaryDir d;
    MainWindow w(opts(d.path()));
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(2), "contrast");
    settle();
    LayeredRollWidget* roll = w.studioShell()->layeredRoll();
    QVERIFY(roll && roll->scene());
    // Show the fixture's notes (pitches 60-61 from the song start), then pick a note the roll draws in its active layer,
    // so its selection outline is drawn too.
    roll->setMinimumSize(800, 400);  // the roll may be collapsed in this window layout
    roll->resize(800, 400);
    settle();
    roll::Viewport vp = roll->viewport();
    vp.width = std::max(vp.width, 800);
    vp.height = std::max(vp.height, 400);
    vp.scrollX = 0;
    vp.scrollY = std::max<std::int64_t>(0, vp.rowOfPitch(61) * vp.rowHeight - vp.height / 2);
    roll->setViewport(vp);
    StableId noteId = 0;
    QString seen;
    for (const roll::DrawBatch& b : roll->currentDrawList().batches) {
        seen += QStringLiteral("[%1:%2:%3]").arg(int(b.layer)).arg(int(b.kind)).arg(b.rects.size());
        if (b.kind == roll::CmdKind::Rects && b.layer == roll::DrawLayer::Active)
            for (const roll::RectCmd& r : b.rects)
                if (!noteId && r.noteId) noteId = r.noteId;
    }
    QVERIFY2(noteId != 0, qPrintable(QStringLiteral("no drawn note; viewport %1x%2 at %3,%4; batches %5")
                                        .arg(roll->viewport().width).arg(roll->viewport().height)
                                        .arg(roll->viewport().scrollX).arg(roll->viewport().scrollY).arg(seen)));
    auto expectSystem = [&](const QString& where) {
        const roll::RenderTheme& th = roll->theme();
        QVERIFY2(th.background == pairs.window && th.rowAlt == pairs.window, qPrintable(where + ": background"));
        QVERIFY2(th.text == pairs.windowText && th.gridBar == pairs.windowText && th.gridBeat == pairs.windowText,
                 qPrintable(where + ": text and grid"));
        QVERIFY2(th.selection == pairs.highlight, qPrintable(where + ": highlight"));
        roll->adoptSelection({noteId});
        roll->setPlayhead(roll::PlayheadView{true, 960, false, {}, false});
        const roll::DrawList dl = roll->currentDrawList();
        bool outline = false, playhead = false, background = false;
        for (const roll::DrawBatch& b : dl.batches) {
            const roll::DrawStyle& st = dl.styles[b.style];
            if (b.layer == roll::DrawLayer::Background && st.fill == pairs.window) background = true;
            if (st.outline == roll::Outline::Thick && st.stroke == pairs.highlight)
                for (const roll::RectCmd& r : b.rects) outline = outline || r.noteId == noteId;
            if (b.kind == roll::CmdKind::Lines && st.stroke == pairs.highlight && !b.lines.empty()) playhead = true;
        }
        QVERIFY2(background, qPrintable(where + ": drawn background"));
        QVERIFY2(outline, qPrintable(where + ": selected note outline"));
        QVERIFY2(playhead, qPrintable(where + ": playhead"));
        roll->adoptSelection({});
    };
    auto expectTokens = [&](roll::Theme t, const QString& where) {
        const auto& pal = roll::TrackPalette::builtin();
        QVERIFY2(roll->theme().background == pal.themeColor(t, "canvas"), qPrintable(where + ": token canvas"));
        QVERIFY2(roll->theme().selection == pal.themeColor(t, "focus"), qPrintable(where + ": token focus"));
        QVERIFY2(!roll->systemContrast(), qPrintable(where + ": no system pairs"));
    };
    QCOMPARE(w.themeChoice(), ThemeChoice::System);
    QCOMPARE(w.resolvedTheme(), roll::Theme::HighContrast);
    expectSystem("follow system");
    w.findChild<QAction*>("actionThemeHighContrast")->trigger();
    settle();
    expectSystem("studio high contrast");
    w.findChild<QAction*>("actionThemeDark")->trigger();  // an explicit Light or Dark choice keeps the studio colours
    settle();
    expectTokens(roll::Theme::Dark, "explicit dark");
    w.findChild<QAction*>("actionThemeSystem")->trigger();
    settle();
    expectSystem("back to follow system");
    system = {false, false};  // the system switches high contrast off while the studio runs
    QEvent themeChange(QEvent::ThemeChange);
    QCoreApplication::sendEvent(&w, &themeChange);
    settle();
    expectTokens(roll::Theme::Light, "system high contrast off");
    system = {false, true};
    QCoreApplication::sendEvent(&w, &themeChange);
    settle();
    expectSystem("system high contrast on again");
    // Display only: the settings hold the theme choice and no colour.
    QSettings s(d.filePath("settings.ini"), QSettings::IniFormat);
    for (const QString& k : s.allKeys()) QVERIFY2(!k.contains("contrast", Qt::CaseInsensitive) || k == "ui/theme", qPrintable(k));
    for (const QString& k : s.allKeys()) QVERIFY2(!s.value(k).toString().contains("#00E6FF", Qt::CaseInsensitive), qPrintable(k));
}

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

// FR-002: the classic shell too: the window, its widgets and the track panel change at once.
void TestThemeTokens::classicShellFollowsEachChoice() {
    MainWindow::setSystemThemeProbe([] { return std::make_pair(false, false); });
    QTemporaryDir d;
    auto o = opts(d.path());
    o.shell = QStringLiteral("classic");
    MainWindow w(o);
    w.resize(1400, 900);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    w.document()->setComposition(song(3), "theme");
    settle();
    QCOMPARE(w.shellName(), QStringLiteral("classic"));
    auto* tracks = w.findChild<TrackPanel*>();
    QVERIFY(tracks);
    std::set<QRgb> bases;
    for (ThemeChoice c : {ThemeChoice::Light, ThemeChoice::Dark, ThemeChoice::HighContrast}) {
        auto* a = w.findChild<QAction*>(QString::fromUtf8(shell::themeChoiceAction(c).data()));
        QVERIFY(a);
        a->trigger();
        settle();
        const roll::Theme t = shell::resolveTheme(c, false, false);
        QCOMPARE(w.resolvedTheme(), t);
        QCOMPARE(tracks->colorTheme(), t);
        const QColor base = QApplication::palette().color(QPalette::Base);
        QCOMPARE(w.palette().color(QPalette::Base), base);
        QCOMPARE(tracks->palette().color(QPalette::Base), base);
        QCOMPARE(w.menuBar()->palette().color(QPalette::Base), base);
        bases.insert(base.rgb());
    }
    QCOMPARE(bases.size(), std::size_t(3));  // three themes, three colours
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
