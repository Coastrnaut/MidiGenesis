// MG-540 owner Narrator walkthrough preparation: the review document's expected-announcement table
// (docs/lab/engineering/rounds/round3/evaluation/accessibility-review.md) must match what the live studio exposes to assistive technology.
// For each row the widget is found by object name in the listed shell(s) (studio2, or both studio2 and classic), its
// accessible interface is queried and its role (QAccessible::Role key) and accessible name are compared with the row.
// The keyboard reference is opened first because its controls exist only on demand. This is automated evidence about
// the software's accessibility tree, not a Narrator observation; the owner walkthrough stays pending.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDockWidget>
#include <QAccessible>
#include <QAction>
#include <QFile>
#include <QMetaEnum>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "mainwindow.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Row {
    QString object, shell, role, name, scripts;
};

QList<Row> readRows(QStringList* scriptIds) {
    QFile f(QStringLiteral(MG_DOCS_DIR "/lab/engineering/rounds/round3/evaluation/accessibility-review.md"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    QList<Row> rows;
    bool inSection = false, header = true;
    for (const QString& raw : lines) {
        const QString ln = raw.trimmed();
        if (ln.startsWith(QStringLiteral("## "))) {
            inSection = ln == QStringLiteral("## Expected announcements");
            header = true;
            continue;
        }
        if (!inSection || !ln.startsWith('|')) continue;
        if (QRegularExpression(QStringLiteral("^[|\\-: ]+$")).match(ln).hasMatch()) continue;
        if (header) {
            header = false;
            continue;
        }
        QStringList c = ln.mid(1, ln.size() - 2).split('|');
        for (auto& s : c) s = s.trimmed();
        if (c.size() != 5) continue;
        Row r{c[0].remove('`'), c[1], c[2], c[3], c[4]};
        rows << r;
        for (const QString& s : r.scripts.split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts))
            if (!scriptIds->contains(s)) *scriptIds << s;
    }
    return rows;
}

MainWindow::Options opts(QTemporaryDir& d, const QString& shell) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = shell;
    return o;
}

QString roleKey(QAccessible::Role r) {
    const char* k = QMetaEnum::fromType<QAccessible::Role>().valueToKey(r);
    return k ? QString::fromLatin1(k) : QString::number(int(r));
}

// "object: expected role/name, actual role/name" for every mismatch in this window.
QStringList compare(MainWindow& w, const QString& shell, const QList<Row>& rows, int* checked) {
    QStringList bad;
    if (auto* a = w.findChild<QAction*>(QStringLiteral("actionKeyboardReference"))) a->trigger();  // MG-538, on demand
    for (const Row& r : rows) {
        if (r.shell != QStringLiteral("both") && r.shell != shell) continue;
        QWidget* wid = w.findChild<QWidget*>(r.object);
        if (!wid) {
            const auto tops = QApplication::topLevelWidgets();
            for (QWidget* top : tops)
                if (!wid && (top->objectName() == r.object || top->findChild<QWidget*>(r.object)))
                    wid = top->objectName() == r.object ? top : top->findChild<QWidget*>(r.object);
        }
        if (!wid) {
            bad << QStringLiteral("%1 (%2): widget not found").arg(r.object, shell);
            continue;
        }
        QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(wid);
        if (!iface) {
            bad << QStringLiteral("%1 (%2): no accessible interface").arg(r.object, shell);
            continue;
        }
        QString role = roleKey(iface->role());
#if QT_VERSION < QT_VERSION_CHECK(6, 11, 0)
        // The hosted CI builds with Qt 6.8.3, whose dock widgets report the Window role; the shipped Qt 6.11 reports
        // Pane, which is what the table records. Accept the older role only for a dock widget on an older Qt.
        if (r.role == QStringLiteral("Pane") && role == QStringLiteral("Window") && qobject_cast<QDockWidget*>(wid))
            role = r.role;
#endif
        QString name = iface->text(QAccessible::Name);
#if defined(Q_OS_UNIX)
        // MAC-TEST-023: Qt's combo-box Name is the current text on Q_OS_UNIX; read the Windows rule (accessible name or
        // buddy label) through the scanner, so the table checks the same naming on every platform.
        if (qobject_cast<QComboBox*>(wid)) name = mg::gui::spokenName(wid);
#endif
        ++*checked;
        if (role != r.role || name != r.name)
            bad << QStringLiteral("%1 (%2): expected %3 \"%4\", live %5 \"%6\"").arg(r.object, shell, r.role, r.name, role, name);
    }
    return bad;
}
}  // namespace

class TestAccessibilityReview : public QObject {
    Q_OBJECT
private slots:
    void tableIsComplete();
    void announcementsMatchStudio2();
    void announcementsMatchClassic();
};

void TestAccessibilityReview::tableIsComplete() {
    QStringList ids;
    const QList<Row> rows = readRows(&ids);
    QVERIFY2(rows.size() >= 20, qPrintable(QStringLiteral("%1 rows").arg(rows.size())));
    for (const char* s : {"NR1", "NR2", "NR3", "NR4", "NR5"}) QVERIFY2(ids.contains(QLatin1String(s)), s);
    for (const Row& r : rows) {
        QVERIFY2(r.shell == QStringLiteral("both") || r.shell == QStringLiteral("studio2"), qPrintable(r.object));
        QVERIFY2(!r.name.isEmpty(), qPrintable(r.object));
    }
}

void TestAccessibilityReview::announcementsMatchStudio2() {
    QStringList ids;
    const QList<Row> rows = readRows(&ids);
    QTemporaryDir d;
    MainWindow w(opts(d, QStringLiteral("studio2")));
    int checked = 0;
    const QStringList bad = compare(w, QStringLiteral("studio2"), rows, &checked);
    QVERIFY2(bad.isEmpty(), qPrintable(bad.join('\n')));
    QCOMPARE(checked, static_cast<int>(rows.size()));
    qInfo("studio2: %d expected announcements match the live accessibility tree", checked);
}

void TestAccessibilityReview::announcementsMatchClassic() {
    QStringList ids;
    const QList<Row> rows = readRows(&ids);
    QTemporaryDir d;
    MainWindow w(opts(d, QString()));
    int checked = 0;
    const QStringList bad = compare(w, QStringLiteral("classic"), rows, &checked);
    QVERIFY2(bad.isEmpty(), qPrintable(bad.join('\n')));
    QVERIFY(checked > 0);
    qInfo("classic: %d window-level expected announcements match", checked);
}

MG_QTEST_MAIN(test_accessibility_review, TestAccessibilityReview)
#include "test_accessibility_review.moc"
