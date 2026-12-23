// MG-4177 (spec specs/4177-mg-4177-import-role-from-own-names): in the studio window (offscreen), File > Import MIDI of
// a song exported by MidiGenesis reads every track with the role its name says, whatever its instrument, and the import
// message names those tracks. A drum track on channel 10 named "lead" stays the drum track and is not named. A file whose
// track names are not role names comes back with the roles every other reader gives, and today's message.
// judgeImport() is the acceptance. Planted fault (SC-001): the roles of the program-only reading (program_v1, what every
// other reader gives) must fail it.
#include "mg_test_main.h"

#include <QFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>
#include <vector>

#include "document.h"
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

// One track per role, named after it, plus a channel 10 drum track named "lead".
const std::vector<Part> kOwn = {
    {"Drums", TrackRole::Drums, 0, 0, 60},       {"BASS", TrackRole::Bass, 81, 1, 40},       {"piano", TrackRole::Piano, 33, 2, 60},
    {"Lead", TrackRole::Lead, 0, 3, 72},         {"pad 2", TrackRole::Pad, 81, 4, 64},       {"Strings_1", TrackRole::Strings, 0, 5, 67},
    {"arpeggio", TrackRole::Arpeggio, 81, 6, 76}, {"guitar-12", TrackRole::Guitar, 0, 7, 55}, {"winds", TrackRole::Winds, 0, 8, 79},
    {"BRASS", TrackRole::Brass, 0, 10, 58},      {"Chords", TrackRole::Chords, 0, 11, 62},   {"percussion", TrackRole::Percussion, 0, 12, 50},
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
}  // namespace

class TestMg4177ImportRoles : public QObject {
    Q_OBJECT
private slots:
    void ownSongKeepsItsRoles();
    void foreignFileReadsAsBefore();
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

    // planted (SC-001): the roles every other reader gives (program_v1) fail the acceptance
    auto byProgram = midi::openSong(bytes, path.toStdString());
    QVERIFY(byProgram.ok());
    QVERIFY(byProgram->report.namedRoles.empty());
    const Track* arp = trackNamed(byProgram->song, "arpeggio", 6);
    QVERIFY(arp != nullptr && arp->role == TrackRole::Lead);  // what the import gave before MG-4177
    QVERIFY(!judgeImport(byProgram->song, message, kOwn, QString::fromUtf8(kOwnSentence)).isEmpty());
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

MG_QTEST_MAIN(test_mg4177_import_roles, TestMg4177ImportRoles)
#include "test_mg4177_import_roles.moc"
