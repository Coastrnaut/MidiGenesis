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
struct CliRun {
    int exit = -1;
    QString out, err;
};
// Runs `midigenesis export-guided FILE --dir DIR` with `input` on standard input.
CliRun runGuided(const QString& file, const QString& dir, const QByteArray& input) {
    QProcess cli;
    cli.start(MG_CLI_EXE, {"export-guided", file, "--dir", dir});
    CliRun r;
    if (!cli.waitForStarted(30000)) return r;
    cli.write(input);
    cli.closeWriteChannel();
    if (!cli.waitForFinished(120000)) return r;
    r.exit = cli.exitCode();
    r.out = QString::fromUtf8(cli.readAllStandardOutput());
    r.err = QString::fromUtf8(cli.readAllStandardError());
    return r;
}
// Every answer empty (the defaults), then the name, then `tail`.
QByteArray defaults(const QByteArray& tail = {}) {
    QByteArray in;
    for (std::size_t i = 0; i < exporter::assistantQuestions().size(); ++i) in += "\n";
    return in + "\n" + tail;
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
    // FR-003, US1/AC3 and the edge cases: existing files are listed and replaced only on yes; bad answers, nothing selected,
    // a song without sections and the end of input.
    void cliAsksBeforeReplacingAndRefuses() {
        QTemporaryDir work;
        const QString proj = work.filePath("song.mgproj");
        QVERIFY(saveProject(proj.toStdString(), song()).ok());
        const QString dir = work.filePath("out");
        QVERIFY(QDir().mkpath(dir));
        CliRun first = runGuided(proj, dir, defaults());
        QVERIFY2(first.exit == 0, qPrintable(first.out + first.err));
        const auto before = files(dir);
        QVERIFY(!before.isEmpty());
        // The replace question. Every existing file is first given other bytes ("kept: <name>"), so a replace shows: an
        // export would write the song's bytes over them. End of input, a plain Enter, "n" and "no" must keep every marked
        // file byte for byte (the default is no); "y" must replace them with the export's bytes. Planted fault
        // `replace-default-yes` (MG_PLANT_1528 flips the default in src/cli/main.cpp, temporary patch only): Enter and end
        // of input then overwrite the marked files, and this check fails.
        QMap<QString, QByteArray> marked;
        for (auto it = before.begin(); it != before.end(); ++it) {
            QFile f(dir + "/" + it.key());
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            const QByteArray mark = "kept: " + it.key().toUtf8() + "\n";
            QVERIFY(f.write(mark) == mark.size());
            f.close();
            marked.insert(it.key(), mark);
        }
        QCOMPARE(files(dir), marked);
        for (const QByteArray& answer : {QByteArray(), QByteArray("\n"), QByteArray("n\n"), QByteArray("no\n")}) {
            CliRun again = runGuided(proj, dir, defaults(answer));
            // The bytes first: they are what the person loses when the default is wrong.
            QVERIFY2(files(dir) == marked, qPrintable("answer '" + QString::fromUtf8(answer).trimmed() + "' changed an existing file"));
            QVERIFY2(again.exit == 1, qPrintable(QString::fromUtf8(answer) + ": " + again.out + again.err));
            QVERIFY2(again.out.contains("will replace "), qPrintable(again.out));
            QVERIFY2(again.out.contains("existing files? [y/N]"), qPrintable(again.out));
            QVERIFY2(again.out.contains("cancelled: nothing was written"), qPrintable(again.out));
        }
        // With yes the marked files are replaced by the export's bytes (the first export's, as the answers are the same).
        CliRun yes = runGuided(proj, dir, defaults("y\n"));
        QVERIFY2(yes.exit == 0, qPrintable(yes.out + yes.err));
        QVERIFY2(yes.out.contains("wrote "), qPrintable(yes.out));
        QCOMPARE(files(dir), before);
        // An answer that is not y, yes, n, no or empty is asked again, three times at most, then usage error and nothing written.
        const QString empty = work.filePath("bad");
        QVERIFY(QDir().mkpath(empty));
        CliRun bad = runGuided(proj, empty, "maybe\nmaybe\nmaybe\n");
        QCOMPARE(bad.exit, 2);
        QCOMPARE(bad.out.count("please answer y or n"), 3);
        QVERIFY(files(empty).isEmpty());
        // Nothing selected: the studio's text, nothing written.
        QByteArray none;
        for (const auto& q : exporter::assistantQuestions())
            none += (q.key == "songMidi" || q.key == "trackMidi" || q.key == "stemMetadata" || q.key == "audioPreviews" || q.key == "sectionClips") ? "n\n" : "\n";
        CliRun nothing = runGuided(proj, empty, none + "\n");
        QCOMPARE(nothing.exit, 1);
        QVERIFY2(nothing.err.contains("Nothing is selected to export."), qPrintable(nothing.err));
        QVERIFY(files(empty).isEmpty());
        // A song without sections: the section-clips question is still asked, then answered no with a note.
        QVERIFY(song().sections.empty());
        QVERIFY2(first.out.contains("The song has no sections."), qPrintable(first.out));
        QCOMPARE(missingQuestion(first.out), QString());
        // End of input before every question: the rest take their defaults (the same files as all defaults).
        const QString cut = work.filePath("cut");
        QVERIFY(QDir().mkpath(cut));
        CliRun shortInput = runGuided(proj, cut, "\n\n");
        QVERIFY2(shortInput.exit == 0, qPrintable(shortInput.out + shortInput.err));
        QCOMPARE(files(cut).keys(), before.keys());
    }
};

MG_QTEST_MAIN(test_cli_guided_export, TestCliGuidedExport)
#include "test_cli_guided_export.moc"
