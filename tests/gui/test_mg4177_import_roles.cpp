// MG-4177 (spec specs/4177-mg-4177-import-role-from-own-names): in the studio window (offscreen), File > Import MIDI of
// a song exported by MidiGenesis reads every track with the role its name says, whatever its instrument, and the import
// message names those tracks. A drum track on channel 10 named "lead" stays the drum track and is not named. A file whose
// track names are not role names comes back with the roles every other reader gives, and today's message.
// A track named for drums on another channel than 10 keeps the role every other reader gives and is named in the message:
// a drum role there would be refused by the store, and the imported song would disappear. The song is therefore judged as
// it comes back from the stored workspace after the window was closed.
// judgeImport() is the acceptance. Planted faults: the roles of the program-only reading (program_v1, what every other
// reader gives; SC-001) must fail it, and the store must refuse a song with a drum role off channel 10 (SC-006).
#include "mg_test_main.h"

#include <QApplication>
#include <QFile>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <vector>

#include "document.h"
#include "import_preview_dialog.h"
#include "mainwindow.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"

using namespace mg;
using namespace mg::gui;

namespace {
struct Part {
    const char* name;
    TrackRole role;  // the role in the song before export
    int program;     // alone, it reads as another role
    int channel;
    int pitch;
};

// One track per role, named after it, plus a channel 10 drum track named "lead". The drum parts are on channel 10, as in
// every song the studio stores and exports.
const std::vector<Part> kOwn = {
    {"Drums", TrackRole::Drums, 0, kPercussionChannel, 36}, {"BASS", TrackRole::Bass, 81, 1, 40},       {"piano", TrackRole::Piano, 33, 2, 60},
    {"Lead", TrackRole::Lead, 0, 3, 72},         {"pad 2", TrackRole::Pad, 81, 4, 64},       {"Strings_1", TrackRole::Strings, 0, 5, 67},
    {"arpeggio", TrackRole::Arpeggio, 81, 6, 76}, {"guitar-12", TrackRole::Guitar, 0, 7, 55}, {"winds", TrackRole::Winds, 0, 8, 79},
    {"BRASS", TrackRole::Brass, 0, 10, 58},      {"Chords", TrackRole::Chords, 0, 11, 62},   {"percussion", TrackRole::Percussion, 0, kPercussionChannel, 50},
    {"OTHER 7", TrackRole::Other, 0, 13, 65},    {"lead", TrackRole::Drums, 0, kPercussionChannel, 38},
};
const char* kOwnSentence =
    " Roles from track names: Drums (drums), BASS (bass), piano (piano), Lead (lead), pad 2 (pad), Strings_1 (strings), "
    "arpeggio (arpeggio), guitar-12 (guitar), winds (winds), BRASS (brass), Chords (chords), percussion (percussion), OTHER 7 (other).";

Composition songOf(const std::vector<Part>& parts) {
    Composition c;
    c.title = "Own roles";
    for (const auto& p : parts) {
        Track t;
        t.id = c.allocateId();
        t.name = p.name;
        t.role = p.role;
        t.program = p.program;
        t.channel = p.channel;
        for (int i = 0; i < 4; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 240;
            n.pitch = p.pitch;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

bool save(const QString& path, const std::vector<std::uint8_t>& bytes) {
    QFile f(path);
    return f.open(QIODevice::WriteOnly) && f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<qint64>(bytes.size())) == static_cast<qint64>(bytes.size());
}

const Track* trackNamed(const Composition& c, const std::string& name, int channel) {
    for (const auto& t : c.tracks)
        if (t.name == name && t.channel == channel) return &t;
    return nullptr;
}

// Every part has the role it was exported with, and the message ends with the sentence: "" when that holds.
QString judgeImport(const Composition& song, const QString& message, const std::vector<Part>& parts, const QString& sentence) {
    for (const auto& p : parts) {
        const Track* t = trackNamed(song, p.name, p.channel);
        if (!t) return QString("no track '%1'").arg(p.name);
        if (t->role != p.role)
            return QString("track '%1' came back as %2, it was %3").arg(p.name, QString::fromStdString(roleName(t->role)), QString::fromStdString(roleName(p.role)));
    }
    if (!message.endsWith(sentence)) return "the message does not end with the named roles: " + message;
    return {};
}

MainWindow::Options options(const QTemporaryDir& d, const QTemporaryDir& ws) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = ws.filePath("song");  // saved as it goes: no question about unsaved changes
    return o;
}
// Notes, channels, names and roles, track by track.
QString songRows(const Composition& c) {
    QString s;
    for (const auto& t : c.tracks) {
        s += QString("%1 | %2 | channel %3 | program %4:").arg(QString::fromStdString(t.name), QString::fromStdString(roleName(t.role))).arg(t.channel + 1).arg(t.program);
        for (const auto& n : t.notes) s += QString(" %1+%2 p%3 v%4").arg(n.start).arg(n.duration).arg(n.pitch).arg(n.velocity);
        s += QLatin1Char('\n');
    }
    return s;
}
}  // namespace

class TestMg4177ImportRoles : public QObject {
    Q_OBJECT
private slots:
    void ownSongKeepsItsRoles();
    void previewShowsTheNamedRole();
    void foreignFileReadsAsBefore();
    void drumNamesAreStoredAndReopened_data();
    void drumNamesAreStoredAndReopened();
    void storeRefusesADrumRoleOffChannel10();
};

void TestMg4177ImportRoles::ownSongKeepsItsRoles() {
    QTemporaryDir d, ws;
    MainWindow w(options(d, ws));
    w.show();
    const QString path = d.filePath("own.mid");
    const auto bytes = midi::writeSmf(midi::compositionToSmf(songOf(kOwn)));
    QVERIFY(save(path, bytes));
    w.setImportPathProvider([&] { return path; });
    QVERIFY(w.importMidiFileCommand().ok());

    const QString message = w.statusBar()->currentMessage();
    const QString why = judgeImport(w.document()->comp(), message, kOwn, QString::fromUtf8(kOwnSentence));
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QVERIFY2(message.startsWith("Imported own.mid: 14 tracks"), qPrintable(message));

    // the store takes the song: it is still the one shown after its pending edits were stored
    QString refused;
    QVERIFY2(w.document()->flushAutosave(&refused), qPrintable(refused));
    const QString stored = judgeImport(w.document()->comp(), message, kOwn, QString::fromUtf8(kOwnSentence));
    QVERIFY2(stored.isEmpty(), qPrintable(stored));

    // planted (SC-001): the roles every other reader gives (program_v1) fail the acceptance
    auto byProgram = midi::openSong(bytes, path.toStdString());
    QVERIFY(byProgram.ok());
    QVERIFY(byProgram->report.namedRoles.empty());
    const Track* arp = trackNamed(byProgram->song, "arpeggio", 6);
    QVERIFY(arp != nullptr && arp->role == TrackRole::Lead);  // what the import gave before MG-4177
    QVERIFY(!judgeImport(byProgram->song, message, kOwn, QString::fromUtf8(kOwnSentence)).isEmpty());
}

// US1 scenario 5 (FR-013): the preview shows the arpeggio role that the import then gives, not the lead its program says.
void TestMg4177ImportRoles::previewShowsTheNamedRole() {
    QTemporaryDir d, ws;
    MainWindow w(options(d, ws));
    w.show();
    const QString path = d.filePath("preview.mid");
    QVERIFY(save(path, midi::writeSmf(midi::compositionToSmf(songOf({{"arpeggio", TrackRole::Arpeggio, 81, 6, 76}})))));
    w.setImportPathProvider([&] { return path; });
    w.setImportPreviewShown(true);
    QString name, role;
    QTimer::singleShot(0, &w, [&] {
        auto* dialog = qobject_cast<ImportPreviewDialog*>(QApplication::activeModalWidget());
        if (!dialog) return;
        const auto* table = dialog->findChild<QTableWidget*>("importPreviewTable");
        if (table && table->rowCount() == 1) {
            name = table->item(0, 1)->text();
            role = table->item(0, 3)->text();
        }
        dialog->findChild<QPushButton*>("importPreviewImport")->click();
    });
    QVERIFY(w.importMidiFileCommand().ok());
    QCOMPARE(name, QStringLiteral("arpeggio"));
    QCOMPARE(role, QStringLiteral("arpeggio"));
    const Track* opened = trackNamed(w.document()->comp(), "arpeggio", 6);
    QVERIFY(opened != nullptr && opened->role == TrackRole::Arpeggio);
}

void TestMg4177ImportRoles::foreignFileReadsAsBefore() {
    QTemporaryDir d, ws;
    MainWindow w(options(d, ws));
    w.show();
    const std::vector<Part> foreign = {{"Synth 1", TrackRole::Other, 81, 0, 72}, {"ARP", TrackRole::Other, 81, 1, 76},
                                       {"Lead Guitar", TrackRole::Other, 0, 2, 60}, {"pad 2024", TrackRole::Other, 48, 3, 64},
                                       {"Low line", TrackRole::Other, 0, 4, 36}};
    const QString path = d.filePath("foreign.mid");
    const auto bytes = midi::writeSmf(midi::compositionToSmf(songOf(foreign)));
    QVERIFY(save(path, bytes));
    w.setImportPathProvider([&] { return path; });
    QVERIFY(w.importMidiFileCommand().ok());
    const QString message = w.statusBar()->currentMessage();
    QVERIFY2(!message.contains("Roles from track names"), qPrintable(message));

    auto today = midi::openSong(bytes, path.toStdString());  // every other reader: program_v1
    QVERIFY(today.ok());
    std::vector<Part> expected = foreign;
    for (auto& p : expected) {
        const Track* t = trackNamed(today->song, p.name, p.channel);
        QVERIFY(t != nullptr);
        p.role = t->role;
    }
    const QString why = judgeImport(w.document()->comp(), message, expected, QStringLiteral("."));
    QVERIFY2(why.isEmpty(), qPrintable(why));
    QVERIFY(trackNamed(w.document()->comp(), "Low line", 4)->role == TrackRole::Bass);  // bass by register, as today
}

void TestMg4177ImportRoles::drumNamesAreStoredAndReopened_data() {
    QTest::addColumn<bool>("off");  // parts named for drums on other channels
    QTest::addColumn<bool>("on");   // and on channel 10
    QTest::newRow("off channel 10") << true << false;
    QTest::newRow("on channel 10") << false << true;
    QTest::newRow("both") << true << true;
}

// The whole way of a person: import the file, let the workspace store it, close the window, open the song again.
void TestMg4177ImportRoles::drumNamesAreStoredAndReopened() {
    QFETCH(bool, off);
    QFETCH(bool, on);
    std::vector<Part> parts = {{"Lead", TrackRole::Lead, 0, 5, 72}};
    if (off) {
        parts.push_back({"Drums", TrackRole::Piano, 0, 0, 38});  // the role every other reader gives
        parts.push_back({"percussion", TrackRole::Lead, 81, 12, 50});
        parts.push_back({"kit", TrackRole::Strings, 48, 3, 60});
    }
    if (on) {
        parts.push_back({"Drums", TrackRole::Drums, 0, kPercussionChannel, 36});
        parts.push_back({"percussion", TrackRole::Percussion, 0, kPercussionChannel, 50});
        parts.push_back({"kit", TrackRole::Drums, 0, kPercussionChannel, 42});
    }
    QString sentence = QStringLiteral(" Roles from track names: Lead (lead)");
    if (on) sentence += QStringLiteral(", Drums (drums), percussion (percussion)");
    sentence += QLatin1Char('.');
    if (off)
        sentence += QStringLiteral(" Named for drums but not on channel 10, so kept as melodic parts: Drums (piano, channel 1), percussion (lead, channel 13)."
                                   " Notes and channels are unchanged.");

    QTemporaryDir d, d2, ws;
    const QString path = d.filePath("drums.mid");
    QVERIFY(save(path, midi::writeSmf(midi::compositionToSmf(songOf(parts)))));
    QString shown;
    {
        MainWindow w(options(d, ws));
        w.show();
        const QString before = w.document()->revisionToken();
        w.setImportPathProvider([&] { return path; });
        QVERIFY(w.importMidiFileCommand().ok());
        const QString message = w.statusBar()->currentMessage();
        QString why = judgeImport(w.document()->comp(), message, parts, sentence);
        QVERIFY2(why.isEmpty(), qPrintable(why));
        shown = songRows(w.document()->comp());
        QString refused;
        QVERIFY2(w.document()->flushAutosave(&refused), qPrintable(refused));
        QVERIFY(w.document()->revisionToken() != before);  // stored: a new version is the head
        QCOMPARE(songRows(w.document()->comp()), shown);   // and the store gave no other song back
    }
    MainWindow again(options(d2, ws));
    QVERIFY(again.document()->attached() && !again.document()->workspaceReadOnly());
    const Composition& reopened = again.document()->comp();
    QCOMPARE(songRows(reopened), shown);
    QCOMPARE(reopened.tracks.size(), parts.size());
    for (const Part& p : parts) {
        const Track* t = trackNamed(reopened, p.name, p.channel);
        QVERIFY2(t != nullptr, p.name);
        QCOMPARE(static_cast<int>(t->notes.size()), 4);
        for (int i = 0; i < 4; ++i) QVERIFY(t->notes[i].pitch == p.pitch && t->notes[i].start == i * 480 && t->notes[i].duration == 240);
    }
}

// Why the names count on channel 10 only: the store refuses the song otherwise and shows the last one again (planted: the
// first form of names_v2). The check of the test above would see it.
void TestMg4177ImportRoles::storeRefusesADrumRoleOffChannel10() {
    QTemporaryDir d, ws;
    MainWindow w(options(d, ws));
    w.show();
    const QString before = w.document()->revisionToken();
    const QString last = songRows(w.document()->comp());
    // MG-3935 (locks): a new song is stored at once, so the refusal comes back from loadSong itself.
    QVERIFY(!w.document()->loadSong(songOf({{"Drums", TrackRole::Drums, 0, 0, 38}}), QStringLiteral("planted")).ok());
    QVERIFY(w.document()->flushAutosave());  // and nothing of it waits to be stored later
    QCOMPARE(w.document()->revisionToken(), before);
    QCOMPARE(songRows(w.document()->comp()), last);
}

MG_QTEST_MAIN(test_mg4177_import_roles, TestMg4177ImportRoles)
#include "test_mg4177_import_roles.moc"
