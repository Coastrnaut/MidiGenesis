// MG-1604: File > Import MIDI with a damaged file (offscreen). The Studio asks first and lists the losses; Cancel (the default) changes
// nothing; a file without a readable note is refused without a question.
#include "mg_test_main.h"

#include <QApplication>
#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <cstdint>
#include <vector>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

using namespace mg;
using namespace mg::gui;

namespace {
using Bytes = std::vector<std::uint8_t>;

// One track with a quarter note on middle C and `rest`; the track has no end mark.
Bytes damagedFile(const Bytes& rest) {
    Bytes body = {0x00, 0x90, 60, 90, 0x83, 0x60, 0x80, 60, 0};
    body.insert(body.end(), rest.begin(), rest.end());
    Bytes b = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, 1, 0x01, 0xE0, 'M', 'T', 'r', 'k', 0, 0, 0, static_cast<std::uint8_t>(body.size())};
    b.insert(b.end(), body.begin(), body.end());
    return b;
}

bool save(const QString& path, const Bytes& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size())) == static_cast<qint64>(bytes.size());
}

// MG-4163 (reader a44): a ritardando (40 tempo changes, none on a bar line) and three real losses: a release velocity not
// kept, two bytes after the end mark of track 2, a third track the header does not name (as midi_checks_seen_check).
Bytes ritardWithLosses() {
    auto ev = [](Tick t, std::uint8_t status, std::vector<std::uint8_t> d, std::uint8_t meta = 0) {
        midi::RawEvent e;
        e.tick = t;
        e.status = status;
        e.metaType = meta;
        e.data = std::move(d);
        return e;
    };
    midi::RawTrack c, n;
    c.events.push_back(ev(0, 0xFF, {0x07, 0xA1, 0x20}, 0x51));
    c.events.push_back(ev(0, 0xFF, {4, 2, 24, 8}, 0x58));
    c.events.push_back(ev(0, 0xFF, {0, 0}, 0x59));
    for (int k = 0; k < 40; ++k) {
        const std::uint32_t us = 500000u + 2000u * static_cast<std::uint32_t>(k);
        c.events.push_back(ev(480 * k + 120, 0xFF, {static_cast<std::uint8_t>(us >> 16), static_cast<std::uint8_t>(us >> 8), static_cast<std::uint8_t>(us)}, 0x51));
    }
    n.events.push_back(ev(0, 0xFF, {'L', 'e', 'a', 'd'}, 0x03));
    n.events.push_back(ev(0, 0x90, {60, 90}));
    n.events.push_back(ev(40 * 480, 0x80, {60, 0}));
    n.events.push_back(ev(40 * 480, 0x90, {62, 90}));
    n.events.push_back(ev(41 * 480, 0x80, {62, 30}));
    midi::SmfFile f;
    f.format = 1;
    f.division = 480;
    f.tracks = {c, n};
    Bytes b = midi::writeSmf(f);
    std::size_t at = 0;
    for (std::size_t i = 0; i + 4 <= b.size(); ++i)
        if (b[i] == 'M' && b[i + 1] == 'T' && b[i + 2] == 'r' && b[i + 3] == 'k') at = i;
    std::uint32_t len = (std::uint32_t(b[at + 4]) << 24) | (std::uint32_t(b[at + 5]) << 16) | (std::uint32_t(b[at + 6]) << 8) | b[at + 7];
    len += 2;
    for (int k = 0; k < 4; ++k) b[at + 4 + k] = static_cast<std::uint8_t>(len >> (24 - 8 * k));
    b.push_back(0x00);
    b.push_back(0x00);
    const Bytes extra = {'M', 'T', 'r', 'k', 0, 0, 0, 13, 0x00, 0x90, 64, 90, 0x83, 0x60, 0x80, 64, 0, 0x00, 0xFF, 0x2F, 0x00};
    b.insert(b.end(), extra.begin(), extra.end());
    return b;
}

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
}  // namespace

class TestImportDamaged : public QObject {
    Q_OBJECT
private slots:
    void asksBeforeOpening();
    void refusesWithoutNotes();
    void refusalGivesTheReadersReason();
    void estimateIsAFileType();
    void lossesBeforeTempoNotes();
};

void TestImportDamaged::asksBeforeOpening() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(options(d));
    w.show();
    const QString path = d.filePath("damaged.mid");
    QVERIFY(save(path, damagedFile({0x00, 0x90, 64, 90, 0x00})));  // an open note and one byte of the next event
    w.setImportPathProvider([&] { return path; });
    const std::string before = edit::canonicalEventHash(w.document()->comp());
    const QString token = w.document()->revisionToken();

    QString details;
    const auto answer = [&](bool open) {
        QTimer::singleShot(0, &w, [&details, open] {
            QTRY_VERIFY(QApplication::activeModalWidget() != nullptr);
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            QVERIFY(box != nullptr);
            QCOMPARE(box->objectName(), QStringLiteral("importDamagedBox"));
            details = box->informativeText();
            QCOMPARE(box->defaultButton(), qobject_cast<QPushButton*>(box->button(QMessageBox::Cancel)));
            auto* openButton = box->findChild<QPushButton*>("importDamagedOpenButton");
            QVERIFY(openButton != nullptr);
            if (open) openButton->click();
            else QTest::keyClick(box, Qt::Key_Escape);
        });
    };
    answer(false);
    Status st = w.importMidiFileCommand();
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.cancelled"));
    QVERIFY2(details.contains("1 byte could not be read") && details.contains("1 note has no end"), qPrintable(details));
    QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
    QCOMPARE(w.document()->revisionToken(), token);

    // Broken bytes that look like a text of more than 1 MiB: the same question, not a refusal because of a limit.
    QVERIFY(save(path, damagedFile({0x00, 0xFF, 0x01, 0xC0, 0x80, 0x01})));
    answer(false);
    st = w.importMidiFileCommand();
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.cancelled"));
    QVERIFY2(details.contains("6 bytes could not be read"), qPrintable(details));
    QVERIFY(save(path, damagedFile({0x00, 0x90, 64, 90, 0x00})));

    answer(true);
    st = w.importMidiFileCommand();
    QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
    QCOMPARE(w.document()->comp().tracks.size(), std::size_t{1});
    QCOMPARE(w.document()->comp().tracks[0].notes.size(), std::size_t{2});
    QVERIFY2(w.statusBar()->currentMessage().contains("The file was damaged; losses and repairs: 2."), qPrintable(w.statusBar()->currentMessage()));
}

void TestImportDamaged::refusesWithoutNotes() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(options(d));
    w.show();
    const QString path = d.filePath("damaged.mid");
    Bytes b = damagedFile({});
    b[23] = 0xF5;  // the first event cannot be read
    QVERIFY(save(path, b));
    w.setImportPathProvider([&] { return path; });
    const std::string before = edit::canonicalEventHash(w.document()->comp());
    const Status st = w.importMidiFileCommand();  // a question here would wait for an answer until the test's time limit
    QVERIFY(!st.ok());
    // MG-3460 changed this refusal from import.not_midi to import.refused: the file has the MIDI signature, so the message
    // now gives the reader's own reason. What MG-1604 asks for still holds: no question, no notes, the song unchanged.
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.refused"));
    QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
}

// MG-3460: a MIDI file the reader refuses even in lenient mode names the reader's own code and text (import.refused); a
// file without the MIDI signature still "is not a standard MIDI file" (import.not_midi). The song is unchanged each time.
void TestImportDamaged::refusalGivesTheReadersReason() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(options(d));
    w.show();
    QString path;
    w.setImportPathProvider([&] { return path; });
    const std::string before = edit::canonicalEventHash(w.document()->comp());
    Bytes smpte = damagedFile({0x00, 0xFF, 0x2F, 0x00});
    smpte[12] = 0xE7;  // SMPTE time division (25 frames, 40 ticks)
    Bytes format2 = damagedFile({0x00, 0xFF, 0x2F, 0x00});
    format2[9] = 2;  // SMF format 2
    const std::pair<Bytes, const char*> refused[] = {{smpte, "midi.smpte_division"}, {format2, "midi.unsupported_format"}};
    for (const auto& [bytes, code] : refused) {
        path = d.filePath(QStringLiteral("refused.mid"));
        QVERIFY(save(path, bytes));
        const Status st = w.importMidiFileCommand();
        QVERIFY(!st.ok());
        QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.refused"));
        const QString shown = w.statusBar()->currentMessage();
        QVERIFY2(shown.contains(QLatin1String(code)) && shown.contains("refused.mid") && shown.contains("The song is unchanged."), qPrintable(shown));
        QVERIFY2(!shown.contains("is not a standard MIDI file") && !shown.contains(d.path()), qPrintable(shown));
        QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
    }
    path = d.filePath(QStringLiteral("notes.mid"));
    QVERIFY(save(path, Bytes{'n', 'o', 't', ' ', 'm', 'i', 'd', 'i'}));
    const Status st = w.importMidiFileCommand();
    QVERIFY(!st.ok());
    QCOMPARE(QString::fromStdString(st.error().code), QStringLiteral("import.not_midi"));
    QVERIFY2(w.statusBar()->currentMessage().contains("is not a standard MIDI file"), qPrintable(w.statusBar()->currentMessage()));
    QCOMPARE(edit::canonicalEventHash(w.document()->comp()), before);
}

// MG-1602 amendment 002: the dialog of File > Import MIDI has a second file type that also estimates sections and chords; the first type,
// without the estimate, is chosen at the start. The real dialog is used; offscreen it is a Qt dialog.
void TestImportDamaged::estimateIsAFileType() {
    for (const bool estimate : {false, true}) {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        MainWindow w(options(d));
        w.show();
        const QString path = d.filePath("idea.mid");
        QVERIFY(save(path, damagedFile({0x00, 0xFF, 0x2F, 0x00})));  // with its end mark: a whole file
        QString first;
        QStringList types;
        QTimer::singleShot(0, &w, [&] {
            QTRY_VERIFY(qobject_cast<QFileDialog*>(QApplication::activeModalWidget()) != nullptr);
            auto* dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
            first = dialog->selectedNameFilter();
            types = dialog->nameFilters();
            if (estimate && types.size() == 2) dialog->selectNameFilter(types[1]);
            dialog->selectFile(path);
            QTimer::singleShot(0, &w, [&w] {  // MG-2995: then the parts are shown
                QTRY_VERIFY(w.findChild<QPushButton*>("importPreviewImport") != nullptr);
                w.findChild<QPushButton*>("importPreviewImport")->click();
            });
            QMetaObject::invokeMethod(dialog, "accept");
        });
        const Status st = w.importMidiFileCommand();
        QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
        QCOMPARE(types.size(), qsizetype{2});
        QCOMPARE(first, types[0]);
        const QString message = w.statusBar()->currentMessage();
        QVERIFY2(message.contains("estimated") == estimate, qPrintable(message));
    }
}

MG_QTEST_MAIN(test_import_damaged, TestImportDamaged)
// MG-4163 (reader a44): the status line counts only warnings, names the real losses first and the 40 tempo notes in one
// sentence (the Studio keeps release velocity, so two losses here). PF-7: the message as it was built before (every line counted, notes in report order, losses after the notes).
void TestImportDamaged::lossesBeforeTempoNotes() {
    QTemporaryDir d;
    QVERIFY(d.isValid());
    MainWindow w(options(d));
    w.show();
    const QString path = d.filePath("ritard.mid");
    const Bytes bytes = ritardWithLosses();
    QVERIFY(save(path, bytes));
    w.setImportPathProvider([&] { return path; });
    const Status st = w.importMidiFileCommand();
    QVERIFY2(st.ok(), st.ok() ? "" : st.error().message.c_str());
    const QString m = w.statusBar()->currentMessage();
    midi::OpenOptions kept;
    kept.keepReleaseVelocity = true;  // as the Studio imports (MG-3556): the release velocity is kept, not lost
    auto opened = midi::openSong(bytes, path.toStdString(), kept);
    QVERIFY(opened.ok());
    const int warnings = midi::importWarningCount(opened->report);
    QVERIFY2(m.contains(QStringLiteral(" notes, %1 import warnings.").arg(warnings)), qPrintable(m));
    QVERIFY(warnings < 40);
    const int lost = m.indexOf(QStringLiteral("Lost: the file has 1 more track"));
    const int tempo = m.indexOf(QStringLiteral("Note: 40 tempo changes are inside a bar and kept at their ticks; the first: tempo change to 120 BPM at bar 1 beat 1 (tick 120)"));
    QVERIFY2(lost > 0 && tempo > lost, qPrintable(m));
    QVERIFY2(m.contains(QStringLiteral("Lost: 2 bytes after the end mark")) && !m.contains(QStringLiteral("release velocity")), qPrintable(m));
    QCOMPARE(m.count(QStringLiteral("tempo change to")), 1);
    // PF-7: the message before counted every line and named each tempo change, losses last.
    QString before = QStringLiteral("%1 import warnings.").arg(opened->report.warnings.size());
    for (const auto& x : opened->report.warnings)
        if (midi::isOpenNote(x.code)) before += QStringLiteral(" Note: ") + QString::fromStdString(x.message) + QLatin1Char('.');
    QVERIFY(before.count(QStringLiteral("tempo change to")) == 40 && !m.contains(QStringLiteral("%1 import warnings.").arg(opened->report.warnings.size())));
    QVERIFY(before.indexOf(QStringLiteral("the file has 1 more track")) > before.indexOf(QStringLiteral("tempo change to")));
}

#include "test_import_damaged.moc"
