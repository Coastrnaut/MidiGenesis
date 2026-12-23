// MG-1528 (backlog.cap_0173.ac07_cli_guided_export_matches_studio, CAP-0173 AC-7/AC-8): the command line's guided export
// (`midigenesis export-guided`) asks the studio's guided export questions and writes the same files for the same
// answers. The dialog's check boxes are compared with exporter::assistantQuestions() (text without '&', default, order);
// a planted three-track song with one muted track is exported by the dialog and by the command with two answer sets into
// separate folders, and the folders are compared name by name and byte by byte. Planted contrast: the command's
// transcript with one question removed is reported as missing that question. Offline; no audio (previews answered no).
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLineEdit>
#include <QMap>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest>

#include "export_assistant_dialog.h"
#include "mainwindow.h"

#include "midigenesis/core/project.h"
#include "midigenesis/export/export_assistant.h"

using namespace mg;
using namespace mg::gui;

namespace {
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.midiInputPortFactory = [] { return std::unique_ptr<qt::MidiInputPort>(new qt::MockMidiInputPort()); };
    o.midiOutputPortFactory = [] { return std::unique_ptr<qt::MidiOutputPort>(new qt::MockMidiOutputPort()); };
    return o;
}
Composition song() {
    Composition c;
    c.title = "Guided CLI";
    c.timeMap.setTempo(0, 120);
    const char* names[] = {"Keys", "Bass", "Drums"};
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.channel = i == 2 ? kPercussionChannel : i;
        t.role = i == 2 ? TrackRole::Drums : TrackRole::Piano;
        t.program = i == 1 ? 33 : 0;
        t.muted = i == 1;  // one muted track, so "leave out muted tracks" changes the files
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 300, 40 + 10 * i + n, 90});
        c.tracks.push_back(t);
    }
    return c;
}
const QMap<QString, QString>& boxNames() {
    static const QMap<QString, QString> m{{"songMidi", "exportSongMidi"},         {"trackMidi", "exportTrackMidi"},
                                         {"stemMetadata", "exportStemMetadata"}, {"audioPreviews", "exportAudioPreviews"},
                                         {"noProgramChanges", "exportNoProgramChanges"}, {"excludeMuted", "exportExcludeMuted"},
                                         {"sectionClips", "exportSectionClips"}};
    return m;
}
// Relative path -> bytes of every file under `root`.
QMap<QString, QByteArray> files(const QString& root) {
    QMap<QString, QByteArray> out;
    QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString p = it.next();
        QFile f(p);
        if (f.open(QIODevice::ReadOnly)) out.insert(QDir(root).relativeFilePath(p), f.readAll());
    }
    return out;
}
// The first question of the shared list that the transcript does not ask, in order; "" when all are asked.
QString missingQuestion(const QString& transcript) {
    int from = 0;
    for (const auto& q : exporter::assistantQuestions()) {
        const QString line = QString::fromStdString(q.text) + (q.defaultYes ? "? [Y/n]" : "? [y/N]");
        const int at = transcript.indexOf(line, from);
        if (at < 0) return QString::fromStdString(q.key);
        from = at + line.size();
    }
    return transcript.indexOf("Name [", from) < 0 ? QString("name") : QString();
}
}  // namespace

class TestCliGuidedExport : public QObject {
    Q_OBJECT
private slots:
    void questionsMatchTheDialog() {  // FR-001, SC-002
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        QStringList order;
        for (auto* box : dlg->findChildren<QCheckBox*>())
            if (boxNames().values().contains(box->objectName())) order << box->objectName();
        QStringList want;
        for (const auto& q : exporter::assistantQuestions()) {
            const QString key = QString::fromStdString(q.key);
            QVERIFY2(boxNames().contains(key), qPrintable(key));
            auto* box = dlg->findChild<QCheckBox*>(boxNames().value(key));
            QVERIFY2(box, qPrintable(key));
            QCOMPARE(box->text().remove('&'), QString::fromStdString(q.text));
            QCOMPARE(box->isChecked(), q.defaultYes);
            want << boxNames().value(key);
        }
        QCOMPARE(order, want);  // the same order; no dialog box outside the list
        QCOMPARE(static_cast<int>(exporter::assistantQuestions().size()), boxNames().size());
    }

    void cliWritesTheStudioFiles() {  // FR-002..FR-004, FR-006, SC-001, SC-003
        QTemporaryDir d, work;
        const QString proj = work.filePath("song.mgproj");
        QVERIFY(saveProject(proj.toStdString(), song()).ok());
        auto loaded = loadProject(proj.toStdString());
        QVERIFY(loaded.ok());
        struct Set {
            const char* label;
            QMap<QString, bool> answers;  // only the answers that differ from the default
        };
        const std::vector<Set> sets{{"defaults", {}}, {"changed", {{"trackMidi", false}, {"noProgramChanges", true}, {"excludeMuted", true}}}};
        for (const auto& set : sets) {
            const QString cliDir = work.filePath(QString("cli-") + set.label), studioDir = work.filePath(QString("studio-") + set.label);
            QVERIFY(QDir().mkpath(cliDir) && QDir().mkpath(studioDir));
            // The command line: one line per question, then the name (empty = the song title).
            QByteArray input;
            for (const auto& q : exporter::assistantQuestions()) {
                const QString key = QString::fromStdString(q.key);
                input += set.answers.contains(key) ? (set.answers.value(key) ? "y\n" : "n\n") : "\n";
            }
            input += "\n";
            QProcess cli;
            cli.start(MG_CLI_EXE, {"export-guided", proj, "--dir", cliDir});
            QVERIFY(cli.waitForStarted(30000));
            cli.write(input);
            cli.closeWriteChannel();
            QVERIFY(cli.waitForFinished(120000));
            const QString transcript = QString::fromUtf8(cli.readAllStandardOutput());
            QVERIFY2(cli.exitCode() == 0, qPrintable(transcript + QString::fromUtf8(cli.readAllStandardError())));
            QCOMPARE(missingQuestion(transcript), QString());
            // The studio: the same song file, the same answers.
            MainWindow w(opts(d));
            w.document()->setComposition(loaded.value(), "test");
            auto* dlg = w.exportAssistant();
            dlg->setFolder(studioDir);
            dlg->prepare();
            for (const auto& q : exporter::assistantQuestions()) {
                const QString key = QString::fromStdString(q.key);
                dlg->findChild<QCheckBox*>(boxNames().value(key))->setChecked(set.answers.value(key, q.defaultYes));
            }
            dlg->setConfirmReplace([](const std::vector<std::string>&) { return false; });
            QVERIFY(dlg->run().ok());
            const auto a = files(cliDir), b = files(studioDir);
            QVERIFY2(!a.isEmpty(), set.label);
            QCOMPARE(a.keys(), b.keys());
            for (const QString& k : a.keys()) QVERIFY2(a.value(k) == b.value(k), qPrintable(QString(set.label) + ": " + k));
            if (QString(set.label) == "changed") {  // the changed answers changed the files
                for (const QString& k : a.keys()) QVERIFY2(!k.contains("Bass"), qPrintable(k));
            }
            // Planted contrast: the transcript without one question is caught, and names that question.
            for (const auto& q : exporter::assistantQuestions()) {
                QString cut = transcript;
                const QString line = QString::fromStdString(q.text) + (q.defaultYes ? "? [Y/n]" : "? [y/N]");
                QVERIFY(cut.contains(line));
                cut.remove(line);
                QCOMPARE(missingQuestion(cut), QString::fromStdString(q.key));
            }
        }
    }
};

MG_QTEST_MAIN(test_cli_guided_export, TestCliGuidedExport)
#include "test_cli_guided_export.moc"
