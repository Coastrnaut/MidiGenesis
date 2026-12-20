// MG-1707 (CAP-0253 AC-1): studio terms are listed in the user guide with the glossary wording, and each main label's
// tooltip begins with the glossary definition. Offscreen Studio 2.0 window; the guide is read from the source tree
// (MG_DOCS_DIR). Offline: nothing is sent.
// Planted failure: a tooltip or a guide entry that differs from the glossary (the message names the word).
#include "mg_test_main.h"
#include <QFile>
#include <QRegularExpression>
#include <QTabBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QtTest>

#include "mainwindow.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/studio_glossary.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    return o;
}
QString def(const QString& term) {
    const auto d = shell::glossaryDefinition(term.toStdString());
    return QString::fromUtf8(d.data(), static_cast<qsizetype>(d.size()));
}
}  // namespace

class TestGlossaryTooltips : public QObject {
    Q_OBJECT
private slots:
    void tooltipsMatchGlossary();
};

void TestGlossaryTooltips::tooltipsMatchGlossary() {
    // 1. The glossary: unique words, one sentence each.
    QStringList terms;
    for (const auto& w : shell::studioGlossary()) {
        const QString t = QString::fromUtf8(w.term.data(), static_cast<qsizetype>(w.term.size()));
        const QString d = QString::fromUtf8(w.definition.data(), static_cast<qsizetype>(w.definition.size()));
        QVERIFY2(!terms.contains(t), qPrintable(t));
        QVERIFY2(d.endsWith('.') && !d.contains('\n') && d.count(". ") == 0, qPrintable(t));
        terms << t;
    }
    QCOMPARE(terms, (QStringList{"Create", "Edit", "Arrange", "Review", "Studio", "Panels", "Simple", "Professional"}));

    // 2. The guide's "Studio words" list equals the glossary word for word, in order, with nothing else.
    QFile f(QStringLiteral(MG_DOCS_DIR) + "/guides/quickstart.md");
    QVERIFY(f.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString guide = QString::fromUtf8(f.readAll());
    const qsizetype at = guide.indexOf("\n## Studio words\n");
    QVERIFY2(at >= 0, "the guide has no Studio words section");
    const qsizetype end = guide.indexOf("\n## ", at + 5);
    const QString section = guide.mid(at, end < 0 ? -1 : end - at);
    static const QRegularExpression entry(QStringLiteral("^- \\*\\*(.+?)\\*\\*: (.+)$"), QRegularExpression::MultilineOption);
    QStringList listed;
    for (auto it = entry.globalMatch(section); it.hasNext();) {
        const auto m = it.next();
        listed << m.captured(1);
        QVERIFY2(m.captured(2) == def(m.captured(1)), qPrintable("guide differs from the glossary for " + m.captured(1)));
    }
    QCOMPARE(listed, terms);

    // 3. Each main label's tooltip begins with its definition; the shortcut hint follows.
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    auto* pages = w.findChild<QTabBar*>(QStringLiteral("workspaceTabs"));
    auto* top = w.findChild<QTabBar*>(QStringLiteral("studioPanelsTabs"));
    auto* level = w.findChild<QToolButton*>(QStringLiteral("levelToggle"));
    QVERIFY(pages && top && level);
    int checked = 0;
    auto expectTip = [&](const QString& label, const QString& tip) {
        QVERIFY2(!def(label).isEmpty(), qPrintable("label not in the glossary: " + label));
        QVERIFY2(tip.startsWith(def(label) + ' '), qPrintable("tooltip differs from the glossary for " + label + ": " + tip));
        ++checked;
    };
    for (int i = 0; i < pages->count(); ++i) {
        expectTip(pages->tabText(i), pages->tabToolTip(i));
        QVERIFY(pages->tabToolTip(i).contains(QString("Ctrl+%1").arg(i + 1)));
    }
    for (int i = 0; i < top->count(); ++i) {
        expectTip(top->tabText(i), top->tabToolTip(i));
        QVERIFY(top->tabToolTip(i).contains("Ctrl+Tab"));
    }
    expectTip(level->text(), level->toolTip());
    QVERIFY(level->toolTip().contains("Ctrl+Shift+L"));
    QCOMPARE(checked, 7);  // every glossary word with a label (all but Simple)
}

MG_QTEST_MAIN(test_glossary_tooltips, TestGlossaryTooltips)
#include "test_glossary_tooltips.moc"
