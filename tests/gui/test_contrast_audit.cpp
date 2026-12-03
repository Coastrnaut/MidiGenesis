// MG-533 theme contrast audit (offscreen studio window). For each theme the window's actual palette is audited after
// MainWindow::applyTheme: every text pair reaches 4.5:1 and every focus/selection/boundary pair 3:1 (design targets,
// unrounded); disabled text is listed as exempt. docs/round3/ux/contrast-audit.md must equal the live table, list the
// exceptions and make no conformance claim. A planted failing palette is reported (negative control).
#include "mg_test_main.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QHash>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/pianoroll/palette.h"
#include "theme_palette.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.manifestDir = QString(MG_FIXTURE_DIR) + "/../../models/manifests";
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}
QString docText() {
    QFile f(QString(MG_FIXTURE_DIR) + "/../../docs/round3/ux/contrast-audit.md");
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll());
}
const QStringList kThemes = {"light", "dark", "high-contrast"};

roll::Rgba px(QRgb c) { return {std::uint8_t(qRed(c)), std::uint8_t(qGreen(c)), std::uint8_t(qBlue(c)), 255}; }

// Contrast of a control's label as the style actually draws it: the control is rendered (QWidget::grab), the face is
// the most frequent colour inside the control (frame inset), and the text colour is the inner pixel with the highest
// contrast against that face (glyph stems reach the full text colour). Unrounded WCAG ratio.
double renderedTextContrast(QWidget* w, QString* detail) {
    const QImage img = w->grab().toImage().convertToFormat(QImage::Format_RGB32);
    const QRect inner = img.rect().adjusted(4, 4, -4, -4);
    QHash<QRgb, int> freq;
    for (int y = inner.top(); y <= inner.bottom(); ++y)
        for (int x = inner.left(); x <= inner.right(); ++x) ++freq[img.pixel(x, y) & 0xFFFFFF];
    QRgb face = 0;
    int best = -1;
    for (auto it = freq.cbegin(); it != freq.cend(); ++it)
        if (it.value() > best) best = it.value(), face = it.key();
    double ratio = 1.0;
    QRgb text = face;
    for (auto it = freq.cbegin(); it != freq.cend(); ++it) {
        const double r = roll::contrastRatio(px(it.key()), px(face));
        if (r > ratio) ratio = r, text = it.key();
    }
    *detail = QString("text #%1 on face #%2").arg(text & 0xFFFFFF, 6, 16, QLatin1Char('0')).arg(face & 0xFFFFFF, 6, 16, QLatin1Char('0'));
    return ratio;
}

// Simulated Windows colour scheme (the MG-302 native capture ran with the dark scheme): the toolkit's colour-scheme
// request plus the window's system-theme probe. Restored by the caller.
void simulateSystemScheme(bool dark) {
    QGuiApplication::styleHints()->setColorScheme(dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    MainWindow::setSystemThemeProbe([dark] { return std::make_pair(dark, false); });
}
}  // namespace

class TestContrastAudit : public QObject {
    Q_OBJECT
private slots:
    void liveThemesMeetTargets() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QStringList failures;
        int rows = 0;
        for (const QString& theme : kThemes) {
            w.applyTheme(theme);
            QCOMPARE(w.theme(), theme);
            // The window and a child (here the tracks panel) hold the same palette.
            QCOMPARE(w.trackPanel()->palette().color(QPalette::Text), w.palette().color(QPalette::Text));
            for (const auto& r : contrastAudit(w.palette(), theme)) {
                ++rows;
                if (!r.pass) failures << QString("%1: %2 on %3 = %4:1 (target %5:1)").arg(r.theme, r.foreground, r.background).arg(r.ratio, 0, 'f', 2).arg(r.target, 0, 'f', 1);
            }
        }
        for (const auto& f : failures) qWarning().noquote() << "below target:" << f;
        qInfo().noquote() << QString("%1 rows audited over 3 themes, %2 below target").arg(rows).arg(failures.size());
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join("\n")));
        w.applyTheme("high-contrast");
        QCOMPARE(w.palette().color(QPalette::Base), QColor(Qt::black));  // MG-119 expectation kept
    }

    void documentEqualsLiveAudit() {
        QTemporaryDir d;
        MainWindow w(opts(d));
        QString live;
        for (const QString& theme : kThemes) {
            w.applyTheme(theme);
            live += "\n### " + theme + "\n\n" + contrastAuditMarkdown(contrastAudit(w.palette(), theme));
        }
        const QString doc = docText();
        QVERIFY2(!doc.isEmpty(), "docs/round3/ux/contrast-audit.md missing");
        const int b = doc.indexOf("<!-- contrast-audit:begin -->"), e = doc.indexOf("<!-- contrast-audit:end -->");
        QVERIFY(b >= 0 && e > b);
        const QString table = doc.mid(b + int(strlen("<!-- contrast-audit:begin -->")), e - b - int(strlen("<!-- contrast-audit:begin -->")));
        if (table.trimmed() != live.trimmed()) qWarning().noquote() << "live audit:\n" << live;
        QCOMPARE(table.trimmed(), live.trimmed());
        // Exceptions are documented; no conformance claim anywhere.
        QVERIFY(doc.contains("## Exceptions"));
        for (const char* topic : {"Disabled text", "context notes", "Windows contrast themes", "native"}) QVERIFY2(doc.contains(topic, Qt::CaseInsensitive), topic);
        const QRegularExpression claim("(conforms to|complies with|compliant with|meets) (the )?WCAG", QRegularExpression::CaseInsensitiveOption);
        QVERIFY(!claim.match(doc).hasMatch());
        QVERIFY(doc.contains("design target", Qt::CaseInsensitive));
    }

    void plantedFailureIsReported() {
        QPalette p = tokenPalette("light");
        p.setColor(QPalette::PlaceholderText, QColor(200, 200, 200));  // light grey on white
        bool found = false;
        for (const auto& r : contrastAudit(p, "light"))
            if (r.foreground == "PlaceholderText") found = !r.pass && r.ratio < 4.5;
        QVERIFY(found);
        // Unrounded: a ratio of 4.499 fails.
        ContrastRow r;
        r.ratio = 4.499;
        r.target = 4.5;
        QVERIFY(!(r.ratio >= r.target));
    }

    // MG-302 finding (owner: "Fix light-theme bug"): under the app's light theme with the dark Windows scheme, standard
    // dialog buttons showed light text on a light face. For every theme and both simulated system schemes, starting
    // from the Windows 11 style (the style of the native studio; the platform default if it is missing), the text of
    // each standard control as drawn (dialog box buttons including the default button, a push button, a tool button,
    // a combo box, a check box, a radio button, a line edit, a spin box and a label) reaches 4.5:1 against the drawn
    // face. The label is the control that shows glyphs are rendered at all on this platform.
    void renderedControlsReadableUnderEitherSystemScheme() {
        const bool haveWin11 = QStyleFactory::keys().contains(QStringLiteral("windows11"), Qt::CaseInsensitive);
        QStyle* style = haveWin11 ? QStyleFactory::create(QStringLiteral("windows11")) : nullptr;
        if (style) QApplication::setStyle(style);  // the application owns it from here
        qInfo().noquote() << "style" << QApplication::style()->name() << "platform" << QGuiApplication::platformName();
        QStringList failures;
        int checked = 0;
        for (const bool dark : {true, false}) {
            simulateSystemScheme(dark);
            QTemporaryDir d;
            MainWindow w(opts(d));
            for (const QString& theme : kThemes) {
                w.applyTheme(theme);
                QDialog dlg(&w);
                auto* lay = new QVBoxLayout(&dlg);
                auto* combo = new QComboBox(&dlg);
                combo->addItem(QStringLiteral("None"));
                auto* refresh = new QPushButton(QStringLiteral("Refresh list"), &dlg);
                auto* budget = new QToolButton(&dlg);
                budget->setText(QStringLiteral("Apply budget"));
                auto* check = new QCheckBox(QStringLiteral("Show the payload"), &dlg);
                auto* radio = new QRadioButton(QStringLiteral("Offline only"), &dlg);
                auto* edit = new QLineEdit(QStringLiteral("Budget 2.50"), &dlg);
                auto* spin = new QSpinBox(&dlg);
                spin->setValue(42);
                auto* text = new QLabel(QStringLiteral("MIDI input: off"), &dlg);
                auto* box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel | QDialogButtonBox::Close, &dlg);
                for (QWidget* c : std::initializer_list<QWidget*>{text, combo, refresh, budget, check, radio, edit, spin, box}) lay->addWidget(c);
                dlg.show();
                QVERIFY(QTest::qWaitForWindowExposed(&dlg));
                QList<QWidget*> controls{text, combo, refresh, budget, check, radio, edit, spin};
                for (auto* b : box->buttons()) controls << b;
                for (QWidget* c : controls) {
                    QString detail;
                    const double ratio = renderedTextContrast(c, &detail);
                    ++checked;
                    auto* button = qobject_cast<QAbstractButton*>(c);
                    const QString label = button ? button->text() : c->metaObject()->className() == QByteArray("QLabel") ? qobject_cast<QLabel*>(c)->text() : QString();
                    const QString row = QString("system %1, theme %2, %3 '%4': %5:1 (%6)")
                                            .arg(dark ? "dark" : "light", theme, QString::fromLatin1(c->metaObject()->className()), label)
                                            .arg(ratio, 0, 'f', 2)
                                            .arg(detail);
                    qInfo().noquote() << row;
                    if (!(ratio >= 4.5)) failures << row;
                }
                qInfo().noquote() << QString("system %1, theme %2: style %3").arg(dark ? "dark" : "light", theme, QApplication::style()->name());
            }
        }
        QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Unknown);
        MainWindow::setSystemThemeProbe({});
        qInfo().noquote() << QString("%1 rendered controls checked, %2 below 4.5:1").arg(checked).arg(failures.size());
        QVERIFY2(failures.isEmpty(), qPrintable(failures.join("\n")));
    }

    // The style rule behind the fix: a scheme-driven style (Windows 11) is kept only while the effective colour scheme
    // agrees with the theme (Unknown counts as dark, as that style draws it); other styles are always kept.
    void styleFollowsThemeAndScheme() {
        using CS = Qt::ColorScheme;
        QCOMPARE(styleForTheme("windows11", true, CS::Light), QStringLiteral("windows11"));
        QCOMPARE(styleForTheme("windows11", true, CS::Dark), QStringLiteral("fusion"));
        QCOMPARE(styleForTheme("windows11", true, CS::Unknown), QStringLiteral("fusion"));
        QCOMPARE(styleForTheme("windows11", false, CS::Dark), QStringLiteral("windows11"));
        QCOMPARE(styleForTheme("windows11", false, CS::Unknown), QStringLiteral("windows11"));
        QCOMPARE(styleForTheme("windows11", false, CS::Light), QStringLiteral("fusion"));
        QCOMPARE(styleForTheme("Windows11", true, CS::Dark), QStringLiteral("fusion"));
        QCOMPARE(styleForTheme("fusion", true, CS::Dark), QStringLiteral("fusion"));
        QCOMPARE(styleForTheme("windowsvista", true, CS::Dark), QStringLiteral("windowsvista"));
    }

    void tokenPaletteFollowsTokens() {
        for (const QString& theme : kThemes) {
            const QPalette p = tokenPalette(theme);
            QVERIFY(p.color(QPalette::Window).isValid());
            QVERIFY(p.color(QPalette::Window) != QColor(255, 0, 255));  // every token resolved
            QVERIFY(p.color(QPalette::Highlight) != p.color(QPalette::Base));
        }
        QCOMPARE(tokenPalette("no-such-theme").color(QPalette::Window), tokenPalette("light").color(QPalette::Window));
    }
};

MG_QTEST_MAIN(test_contrast_audit, TestContrastAudit)
#include "test_contrast_audit.moc"
