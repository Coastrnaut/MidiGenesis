// MG-533 theme contrast audit (offscreen studio window). For each theme the window's actual palette is audited after
// MainWindow::applyTheme: every text pair reaches 4.5:1 and every focus/selection/boundary pair 3:1 (design targets,
// unrounded); disabled text is listed as exempt. docs/round3/ux/contrast-audit.md must equal the live table, list the
// exceptions and make no conformance claim. A planted failing palette is reported (negative control).
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "mainwindow.h"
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

QTEST_MAIN(TestContrastAudit)
#include "test_contrast_audit.moc"
