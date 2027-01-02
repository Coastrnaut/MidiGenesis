// MG-2995: File > Import MIDI shows the parts and their roles first (offscreen): the chosen part is the lead of the opened song, the roles
// shown are the roles opened, no choice changes nothing, Cancel keeps the song, and all of it works with the keyboard.
#include "mg_test_main.h"

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <functional>

#include "document.h"
#include "import_preview_dialog.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options options(const QTemporaryDir& d) {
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

Track part(const char* name, int channel, int program, int pitch) {
    Track t;
    t.name = name;
    t.channel = channel;
    t.program = program;
    for (int i = 0; i < 16; ++i) {
        Note n;
        n.start = Tick{480} * i;
        n.duration = 480;
        n.pitch = pitch + i % 3;
        n.velocity = 80;
        t.notes.push_back(n);
    }
    return t;
}

QString writeFile(const QTemporaryDir& d) {
    Composition c;
    c.tracks = {part("Kit", 9, 0, 36), part("Low", 1, 33, 40), part("<b>Flute</b>", 2, 73, 76), part("Pad", 3, 89, 60)};
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    const QString path = d.filePath("tune.mid");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size()));
    return path;
}

QStringList shownRoles(const QDialog& dialog) {
    const auto* table = dialog.findChild<QTableWidget*>("importPreviewTable");
    QStringList roles;
    for (int row = 0; row < table->rowCount(); ++row) roles << table->item(row, 3)->text();
    return roles;
}

QStringList rolesOf(const Composition& song) {
    QStringList roles;
    for (const Track& t : song.tracks) roles << QString::fromStdString(roleName(t.role));
    return roles;
}
}  // namespace

class TestImportPreview : public QObject {
    Q_OBJECT
private slots:
    void init();
    void chosenPartLeads();
    void withoutChoiceNothingChanges();
    void cancelKeepsTheSong();
    void keyboardOnly();
    void overALimitNamesTheLimit();
    void anMglPlanIsNamedAndNotOpened();

private:
    // Runs the import; `act` gets the open preview and must close it.
    Status run(MainWindow& w, const std::function<void(ImportPreviewDialog&)>& act);
    std::unique_ptr<QTemporaryDir> dir_;
    QString path_;
};

void TestImportPreview::init() {
    dir_ = std::make_unique<QTemporaryDir>();
    QVERIFY(dir_->isValid());
    path_ = writeFile(*dir_);
    QVERIFY(!path_.isEmpty());
}

Status TestImportPreview::run(MainWindow& w, const std::function<void(ImportPreviewDialog&)>& act) {
    w.setImportPathProvider([this] { return path_; });
    w.setImportPreviewShown(true);
    bool seen = false;
    QTimer::singleShot(0, &w, [&] {
        auto* dialog = qobject_cast<ImportPreviewDialog*>(QApplication::activeModalWidget());
        seen = dialog != nullptr;
        if (dialog) act(*dialog);
    });
    const Status st = w.importMidiFileCommand();
    if (!seen) return Status::fail("test.no_preview", "no preview was shown");
    return st;
}

void TestImportPreview::chosenPartLeads() {
    MainWindow w(options(*dir_));
    w.show();
    const std::string before = edit::canonicalEventHash(w.document()->comp());
    QStringList shown;
    QString suggestion;
    const Status st = run(w, [&](ImportPreviewDialog& d) {
        QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);  // nothing is open yet
        const auto* table = d.findChild<QTableWidget*>("importPreviewTable");
        QCOMPARE(table->rowCount(), 4);
        QCOMPARE(table->item(2, 1)->text(), QStringLiteral("<b>Flute</b>"));
        QCOMPARE(table->item(2, 2)->text(), QStringLiteral("16"));
        QVERIFY(!shownRoles(d).contains(QString::fromStdString(roleName(TrackRole::Lead))));
        const auto* hint = d.findChild<QLabel*>("importPreviewSuggestion");
        suggestion = hint->text();
        QCOMPARE(hint->textFormat(), Qt::PlainText);
        auto* lead = d.findChild<QComboBox*>("importPreviewLead");
        QCOMPARE(lead->count(), 4);  // keep, and three parts that are not drums
        lead->setCurrentIndex(lead->findData(2));
        shown = shownRoles(d);
        d.findChild<QPushButton*>("importPreviewImport")->click();
    });
    QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
    QVERIFY2(suggestion.contains("3 <b>Flute</b>"), qPrintable(suggestion));
    QCOMPARE(shown[2], QString::fromStdString(roleName(TrackRole::Lead)));
    QCOMPARE(rolesOf(w.document()->comp()), shown);
    QCOMPARE(shown.count(shown[2]), 1);
}

void TestImportPreview::withoutChoiceNothingChanges() {
    MainWindow plain(options(*dir_));
    plain.show();
    QVERIFY(plain.importMidiFile(path_).ok());
    QTemporaryDir other;
    MainWindow w(options(other));
    w.show();
    const Status st = run(w, [](ImportPreviewDialog& d) { d.accept(); });
    QVERIFY(st.ok());
    QCOMPARE(edit::canonicalEventHash(w.document()->comp()), edit::canonicalEventHash(plain.document()->comp()));
    QCOMPARE(rolesOf(w.document()->comp()), rolesOf(plain.document()->comp()));
}

void TestImportPreview::cancelKeepsTheSong() {
    MainWindow w(options(*dir_));
    w.show();
    const std::string before = edit::canonicalEventHash(w.document()->comp());
    const QString token = w.document()->revisionToken();
    const Status st = run(w, [](ImportPreviewDialog& d) {
        auto* lead = d.findChild<QComboBox*>("importPreviewLead");
        lead->setCurrentIndex(lead->findData(2));
        QTest::keyClick(&d, Qt::Key_Escape);
    });
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.cancelled"));
    QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
    QCOMPARE(w.document()->revisionToken(), token);
    QCOMPARE(w.statusBar()->currentMessage(), QStringLiteral("Import cancelled; the song is unchanged."));
}

void TestImportPreview::keyboardOnly() {
    MainWindow w(options(*dir_));
    w.show();
    const Status st = run(w, [](ImportPreviewDialog& d) {
        auto* lead = d.findChild<QComboBox*>("importPreviewLead");
        auto* table = d.findChild<QTableWidget*>("importPreviewTable");
        QVERIFY(!lead->accessibleName().isEmpty() && !lead->accessibleDescription().isEmpty() && !table->accessibleName().isEmpty());
        QTRY_VERIFY(lead->hasFocus());
        QSet<QWidget*> reached;
        for (int i = 0; i < 6; ++i) {
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
            reached.insert(QApplication::focusWidget());
        }
        QVERIFY(reached.contains(table) && reached.contains(d.findChild<QPushButton*>("importPreviewImport")));
        lead->setFocus();
        QTest::keyClick(lead, Qt::Key_Down);
        QTest::keyClick(lead, Qt::Key_Down);
        QCOMPARE(d.chosenLead(), std::optional<std::size_t>(2));
        QTest::keyClick(lead, Qt::Key_Return);
        if (d.isVisible()) QTest::keyClick(&d, Qt::Key_Return);
    });
    QVERIFY(st.ok());
    QCOMPARE(w.document()->comp().tracks[2].role, TrackRole::Lead);
}

// MG-1601 FR-003: a MIDI file over a limit is not called "not a MIDI file"; the person reads the number and the limit.
void TestImportPreview::overALimitNamesTheLimit() {
    MainWindow w(options(*dir_));
    Composition open;
    open.title = "Mine";
    open.tracks = {part("Keys", 0, 0, 60)};
    w.document()->setComposition(open, "test");
    const std::string before = toJson(w.document()->comp()).dump();
    const QString path = dir_->filePath("many.mid");
    {
        QFile f(path);  // a header that announces 65535 tracks
        QVERIFY(f.open(QIODevice::WriteOnly) && f.write(QByteArray::fromHex("4d546864000000060001ffff01e0")) == 14);
    }
    const Status st = w.importMidiFile(path);
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.over_limit"));
    const QString said = w.statusBar()->currentMessage();
    QVERIFY2(said.startsWith("Not imported: many.mid is over a limit for MIDI files: track count exceeds limit: 65535 tracks, limit 256 tracks"), qPrintable(said));
    QVERIFY2(said.endsWith("The song is unchanged.") && !said.contains("standard MIDI file"), qPrintable(said));
    QCOMPARE(toJson(w.document()->comp()).dump(), before);
}

// MG-2238: an MGL plan is known by its content on every way to open or import a file, and the song stays as it was.
void TestImportPreview::anMglPlanIsNamedAndNotOpened() {
    QTemporaryDir d;
    MainWindow w(options(d));
    Composition open;
    open.title = "Mine";
    open.tracks = {part("Keys", 0, 0, 60)};
    w.document()->setComposition(open, "test");
    const std::string before = toJson(w.document()->comp()).dump();
    const QByteArray plan = "/* mine */\nMGL 1\nCOMPOSITION \"Plan\"\nKEY C_MAJOR\nTEMPO 100\nSECTION A 4 BARS\nHARMONY main { C | F | G | C }\n";
    for (const char* file : {"plan.txt", "plan.mid", "plan.mgproj", "plan"}) {
        const QString path = d.filePath(file);
        {
            QFile f(path);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write(plan) == plan.size());
        }
        const auto refused = [&](const char* way, const Status& st) {
            QVERIFY2(!st.ok() && st.error().code == "input.mgl_plan", way);
            QCOMPARE(w.statusBar()->currentMessage(),
                     QStringLiteral("Not opened: %1: this is an MGL plan; paste its text into the \"MGL plan\" panel. The song is unchanged.").arg(file));
            QCOMPARE(toJson(w.document()->comp()).dump(), before);
        };
        refused("import MIDI", w.importMidiFile(path));
        refused("song text", w.importSongText(path));
        refused("open", w.openProject(path));
        refused("library", w.openLibraryEntry(path));
    }
}

MG_QTEST_MAIN(test_import_preview, TestImportPreview)
#include "test_import_preview.moc"
