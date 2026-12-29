// MG-524 export assistant in the studio. Checks the dialog's defaults and plan, the explicit overwrite confirmation
// (a replaceable hook; the default is a QMessageBox with Cancel as the default button), that cancelling writes
// nothing, byte identity with File > Export production MIDI, that the song is unchanged, and naming.
// No listening is claimed.
#include "mg_test_main.h"
#include <QAction>
#include <QCheckBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QtTest>

#include "accessible_naming.h"
#include "export_assistant_dialog.h"
#include "mainwindow.h"

#include "midigenesis/export/export_assistant.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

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
    c.title = "Guided";
    c.timeMap.setTempo(0, 120);
    const char* names[] = {"Keys", "Bass", "Drums"};
    for (int i = 0; i < 3; ++i) {
        Track t;
        t.id = c.allocateId();
        t.name = names[i];
        t.channel = i == 2 ? kPercussionChannel : i;
        t.role = i == 2 ? TrackRole::Drums : TrackRole::Piano;
        for (int n = 0; n < 4; ++n) t.notes.push_back({c.allocateId(), Tick(n) * 480, 300, 40 + 10 * i + n, 90});
        c.tracks.push_back(t);
    }
    return c;
}
// The song with two overlapping notes of one key in its first part.
Composition overlapping() {
    Composition c = song();
    c.tracks[0].notes[1].pitch = c.tracks[0].notes[0].pitch;
    c.tracks[0].notes[0].duration = 700;
    return c;
}
// The program's own oscillators, with the name of a SoundFont: nothing of a SoundFont is loaded.
class NamedSoundFont : public exporter::OscillatorBackend {
public:
    std::optional<exporter::SoundFontUse> soundFont() const override {
        return exporter::SoundFontUse{"made-up.sf2", std::string(64, 'a'), "made-up licence", "2.01"};
    }
};
QByteArray read(const QString& p) {
    QFile f(p);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray("<missing>");
}
}  // namespace

class TestExportAssistant : public QObject {
    Q_OBJECT
private slots:
    void dialogDefaultsAndPlan() {  // US1, FR-001, FR-002
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* a = w.findChild<QAction*>("actionExportAssistant");
        QVERIFY(a);
        QVERIFY(a->text().contains("&G"));  // "Guided export": the UX glossary reserves "assistant" for roles
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        for (const char* n : {"exportSongMidi", "exportTrackMidi", "exportStemMetadata"}) QVERIFY2(dlg->findChild<QCheckBox*>(n)->isChecked(), n);
        QVERIFY(!dlg->findChild<QCheckBox*>("exportAudioPreviews")->isChecked());
        QCOMPARE(dlg->findChild<QLineEdit*>("exportName")->text(), QString("Guided"));
        auto* list = dlg->findChild<QListWidget*>("exportPlan");
        QCOMPARE(list->count(), 1 + 3 + 2);
        QVERIFY(dlg->planText().contains("stems/03-Drums.mid"));
        QVERIFY(dlg->planText().contains(QDir::toNativeSeparators(out.filePath("Guided"))) || dlg->planText().contains(out.filePath("Guided")));
        dlg->findChild<QCheckBox*>("exportAudioPreviews")->setChecked(true);
        QCOMPARE(list->count(), 6 + 1 + 3);
        QVERIFY(!QDir(out.filePath("Guided")).exists());  // planning writes nothing
        for (const char* n : {"exportSongMidi", "exportTrackMidi", "exportStemMetadata", "exportAudioPreviews"})
            dlg->findChild<QCheckBox*>(n)->setChecked(false);
        QVERIFY(!dlg->findChild<QPushButton*>("exportRun")->isEnabled());
        QVERIFY(dlg->findChild<QLabel*>("exportStatus")->text().contains("Nothing is selected"));
    }

    void exportMatchesProductionAndOverwriteIsExplicit() {  // US2, US3, FR-003..FR-005, FR-008, SC-001..SC-003
        QTemporaryDir d, out, ref;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        const std::string before = toJson(w.document()->comp()).dump();
        auto* dlg = w.exportAssistant();
        int asked = 0;
        QStringList shown;
        bool answer = false;
        dlg->setConfirmReplace([&](const std::vector<std::string>& existing) {
            ++asked;
            shown.clear();
            for (const auto& e : existing) shown << QString::fromStdString(e);
            return answer;
        });
        dlg->setFolder(out.path());
        dlg->prepare();
        auto first = dlg->run();
        QVERIFY(first.ok());
        QCOMPARE(asked, 0);  // nothing existed: no confirmation
        QCOMPARE(int(first.value().written.size()), 6);
        // MG-1533 FR-008: the register check's line beside the success message.
        QVERIFY(dlg->findChild<QLabel*>("exportStatus")->text().contains("register check: "));
        // MG-1530 FR-006: the per-track loss preview, accessible by name, one row per preview line of the dialog's choices
        // (defaults: program changes kept, muted tracks kept).
        {
            auto* preview = dlg->findChild<QListWidget*>("exportLossPreview");
            QVERIFY(preview);
            QCOMPARE(preview->accessibleName(), QString("Export loss preview"));
            const auto lines = exporter::trackLossPreviewLines(exporter::trackLossPreview(w.document()->comp(), exporter::LossPreviewOptions{}));
            QCOMPARE(preview->count(), int(lines.size()));
            for (int i = 0; i < preview->count(); ++i) QCOMPARE(preview->item(i)->text(), QString::fromStdString(lines[std::size_t(i)]));
            QVERIFY(dlg->planText().contains(preview->item(0)->text()));
        }
        // Byte-identical to File > Export production MIDI (MG-295) for the same song and name.
        QVERIFY(w.exportProductionMidiTo(ref.path(), "Guided").ok());
        for (const char* f : {"Guided.mid", "stems/01-Keys.mid", "stems/02-Bass.mid", "stems/03-Drums.mid", "stems.json", "daw_import_checklist.md"})
            QCOMPARE(read(out.filePath(QString("Guided/") + f)), read(ref.filePath(QString("Guided/") + f)));
        // An unrelated file in the destination is never touched.
        { QFile f(out.filePath("Guided/readme.txt")); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("mine"); }
        // Second export: every planned file exists -> explicit confirmation naming them; declining writes nothing.
        QVERIFY(w.document()->apply("edit", [](Composition& c) { c.tracks[0].notes[0].pitch = 70; return okStatus(); }));
        const QByteArray songBefore = read(out.filePath("Guided/Guided.mid"));
        dlg->prepare();
        QVERIFY(dlg->planText().contains("will be replaced"));
        answer = false;
        auto declined = dlg->run();
        QVERIFY(declined.ok() && declined.value().cancelled);
        QCOMPARE(asked, 1);
        QCOMPARE(shown.size(), 6);
        QVERIFY(shown.contains("Guided.mid"));
        QCOMPARE(read(out.filePath("Guided/Guided.mid")), songBefore);
        QVERIFY(dlg->findChild<QLabel*>("exportStatus")->text().contains("nothing was written"));
        // Confirming replaces exactly the planned files.
        answer = true;
        auto replaced = dlg->run();
        QVERIFY(replaced.ok() && !replaced.value().cancelled);
        QCOMPARE(int(replaced.value().replaced.size()), 6);
        QVERIFY(read(out.filePath("Guided/Guided.mid")) != songBefore);
        QCOMPARE(read(out.filePath("Guided/readme.txt")), QByteArray("mine"));
        // Exporting never changes the song (beyond the explicit edit above).
        w.document()->undo();
        QCOMPARE(toJson(w.document()->comp()).dump(), before);
        // No staging folder is left behind.
        for (const auto& e : QDir(out.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)) QVERIFY2(!e.contains(".assistant-"), qPrintable(e));
    }

    void noProgramChanges() {  // MG-2246: off by default, remembered, and no file holds a program change
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        auto* box = dlg->findChild<QCheckBox*>("exportNoProgramChanges");
        QVERIFY(box && !box->isChecked() && dlg->choice().programChanges);
        dlg->findChild<QLineEdit*>("exportName")->setText("Usual");
        QVERIFY(dlg->run().ok());
        box->setChecked(true);
        QVERIFY(!dlg->choice().programChanges);
        dlg->findChild<QLineEdit*>("exportName")->setText("Plain");
        QVERIFY(dlg->run().ok());
        const auto programs = [&](const QString& file) {
            const QByteArray bytes = read(out.filePath(file));
            const auto f = midi::readSmf({bytes.begin(), bytes.end()});
            int n = 0;
            if (f.ok())
                for (const auto& t : f.value().tracks)
                    for (const auto& e : t.events) n += !e.isMeta() && !e.isSysEx() && e.kind() == 0xC0 ? 1 : 0;
            return f.ok() ? n : -1;
        };
        for (const char* f : {".mid", ""}) {
            const QString file = *f ? "%1/%1.mid" : "%1/stems/01-Keys.mid";
            QVERIFY(programs(file.arg("Usual")) > 0);
            QCOMPARE(programs(file.arg("Plain")), 0);
        }
        box->setChecked(false);
        dlg->prepare();
        QVERIFY(box->isChecked());  // the last export's choice
    }

    void leaveOutMutedTracks() {  // MG-1532: off by default, remembered, and the list follows the box
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        Composition c = song();
        c.tracks[1].muted = true;
        w.document()->setComposition(c, "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        auto* box = dlg->findChild<QCheckBox*>("exportExcludeMuted");
        QVERIFY(box && !box->isChecked() && dlg->planText().contains("stems/02-Bass.mid"));
        box->setChecked(true);
        QVERIFY(dlg->choice().excludeMuted && !dlg->planText().contains("stems/02-Bass.mid"));
        QVERIFY(dlg->run().ok());
        QVERIFY(QFile::exists(out.filePath("Guided/stems/03-Drums.mid")) && !QFile::exists(out.filePath("Guided/stems/02-Bass.mid")));
        box->setChecked(false);
        dlg->prepare();
        QVERIFY(box->isChecked());  // the last export's choice
    }

    void sectionClipsBox() {  // MG-3555: off by default, remembered, keyboard and spoken name, greyed out without sections
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        Composition c = song();
        w.document()->setComposition(c, "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        auto* box = dlg->findChild<QCheckBox*>("exportSectionClips");
        QVERIFY(box && !box->isChecked() && !box->isEnabled());  // the song has no sections
        QVERIFY(!box->toolTip().isEmpty());
        QVERIFY(box->text().contains("&s"));
        QVERIFY(!box->text().remove('&').isEmpty());
        c.sections = {{"intro", "intro", 0, 1, 0.5, 0.5, false}, {"intro", "intro", 1, 1, 0.5, 0.5, false}};
        for (auto& t : c.tracks) t.notes.push_back({c.allocateId(), 1920, 300, 70, 90});
        w.document()->setComposition(c, "test");
        dlg->prepare();
        QVERIFY(box->isEnabled() && box->toolTip().isEmpty());
        QVERIFY(!dlg->planText().contains("clips/"));
        box->setChecked(true);
        QVERIFY(dlg->choice().sectionClips);
        QVERIFY(dlg->planText().contains("clips/intro/01-Keys.mid") && dlg->planText().contains("clips/intro 2/03-Drums.mid"));
        QVERIFY(dlg->run().ok());
        QVERIFY(QFile::exists(out.filePath("Guided/clips/intro 2/02-Bass.mid")));
        box->setChecked(false);
        dlg->prepare();
        QVERIFY(box->isChecked());  // the last export's choice
    }

    void changedTargetShowsTheListAgain() {  // MG-1529
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->setConfirmReplace([](const std::vector<std::string>&) { return true; });
        dlg->setFolder(out.path());
        dlg->prepare();
        QVERIFY(!dlg->planText().contains("will be replaced"));
        QVERIFY(QDir().mkpath(out.filePath("Guided")));
        { QFile f(out.filePath("Guided/Guided.mid")); QVERIFY(f.open(QIODevice::WriteOnly)); f.write("mine"); }
        const auto stopped = dlg->run();
        QVERIFY(!stopped.ok());
        QCOMPARE(QString::fromStdString(stopped.error().code), QString("export.target_changed"));
        QCOMPARE(read(out.filePath("Guided/Guided.mid")), QByteArray("mine"));
        QVERIFY(dlg->planText().contains("will be replaced"));
        QVERIFY(dlg->run().ok());
        QVERIFY(read(out.filePath("Guided/Guided.mid")) != QByteArray("mine"));
    }

    void audioPreviewsAndNaming() {  // FR-007, FR-009
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        auto* dlg = w.exportAssistant();
        dlg->setFolder(out.path());
        dlg->prepare();
        dlg->findChild<QCheckBox*>("exportAudioPreviews")->setChecked(true);
        auto r = dlg->run();
        QVERIFY(r.ok());
        QVERIFY(r.value().audioError.empty());
        QVERIFY(QFile::exists(out.filePath("Guided/audio/Guided.wav")));
        QVERIFY(QFile::exists(out.filePath("Guided/audio/02-Bass.wav")));
        QVERIFY(read(out.filePath("Guided/audio/02-Bass.wav")).startsWith("RIFF"));
        dlg->show();
        const auto defects = namingDefects(dlg);
        for (const auto& df : defects) qWarning("%s %s", qPrintable(df.rule), qPrintable(df.path));
        QVERIFY(defects.isEmpty());
        QCOMPARE(dlg->findChild<QPushButton*>("exportRun")->text().remove('&'), QString("Export"));
        dlg->close();
    }

    void statusShowsTheExportReport() {  // MG-1517 FR-003
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        auto* dlg = w.exportAssistant();
        dlg->setConfirmReplace([](const std::vector<std::string>&) { return true; });
        const auto status = [dlg] { return dlg->findChild<QLabel*>("exportStatus")->text(); };
        // A song that the file can hold as it is: no report.
        w.document()->setComposition(song(), "test");
        dlg->setFolder(out.path());
        dlg->prepare();
        QVERIFY(dlg->run().ok());
        QVERIFY2(status().startsWith("Exported ") && !status().contains("export_report:") && !status().contains("midi_rewritten:"), qPrintable(status()));
        // Two notes of one key that overlap: the first is made shorter in the file, and the person is told.
        w.document()->setComposition(overlapping(), "test");
        dlg->prepare();
        const auto r = dlg->run();
        QVERIFY(r.ok());
        QStringList lines;
        for (const auto& line : exporter::midiExportReportText(r.value().songFile, r.value().midiReport)) lines << QString::fromStdString(line);
        QCOMPARE(int(lines.size()), 3);
        QCOMPARE(lines.front(), QString("export_report: Guided.mid items=1"));
        QVERIFY(lines[1].startsWith("midi_rewritten: "));
        QCOMPARE(lines[2], QString("export_drop: same_pitch_overlap=1"));
        QVERIFY2(status().startsWith("Exported ") && status().endsWith(QLatin1Char('\n') + lines.join(QLatin1Char('\n'))), qPrintable(status()));
    }

    void soundFontRecordsAreInTheList() {  // MG-3701 FR-006
        QTemporaryDir d, out;
        MainWindow w(opts(d));
        w.document()->setComposition(song(), "test");
        const NamedSoundFont backend;
        ExportAssistantDialog dlg(w.document(), [&backend] { return &backend; }, [&d] { return d.filePath("assistant.ini"); });
        dlg.setConfirmReplace([](const std::vector<std::string>&) { return true; });
        dlg.setFolder(out.path());
        dlg.prepare();
        const auto listed = [&dlg] {
            QStringList files;
            const auto* list = dlg.findChild<QListWidget*>("exportPlan");
            for (int i = 0; i < list->count(); ++i) files << list->item(i)->text();
            files.sort();
            return files;
        };
        QVERIFY(listed().filter(".soundfont.json").isEmpty());  // no sound is written yet, so no record either
        dlg.findChild<QCheckBox*>("exportAudioPreviews")->setChecked(true);
        QCOMPARE(int(listed().filter(".wav.soundfont.json").size()), 4);  // one beside the song's preview and each part's
        const QStringList shown = listed();
        const auto r = dlg.run();
        QVERIFY2(r.ok(), r.ok() ? "" : r.error().message.c_str());  // not refused as changed
        QVERIFY2(r.value().audioError.empty(), r.value().audioError.c_str());
        QStringList written;
        const QDir folder(out.filePath("Guided"));
        for (QDirIterator it(folder.path(), QDir::Files, QDirIterator::Subdirectories); it.hasNext();) written << folder.relativeFilePath(it.next());
        written.sort();
        QCOMPARE(written, shown);
    }

    void bundleMessageNamesTheThreeCounts() {  // MG-1530 FR-008
        QTemporaryDir d;
        MainWindow w(opts(d));
        Composition c = overlapping();
        c.tracks[1].notes[1].pitch = c.tracks[1].notes[0].pitch;  // a second overlap, on another part
        c.tracks[1].notes[0].duration = 700;
        c.key = KeySignature{2, "dorian"};  // a key that a MIDI file can't name
        w.document()->setComposition(c, "test");
        exporter::BundleOptions bo;
        bo.renderAudio = false;
        QVERIFY2(w.exportBundleTo(d.path(), "counted", bo).ok(), qPrintable(w.statusBar()->currentMessage()));
        // Counted by hand from the file the message speaks of.
        const auto report = Json::parse(read(d.filePath("counted/export_report.json")).toStdString());
        QVERIFY(report.ok());
        int midi = 0, score = 0, keys = 0;
        for (const auto& item : report.value()["items"].asArray()) {
            if (item["kind"].asString() == "key_change") ++keys;
            else if (item["target"].asString() == "score.musicxml") ++score;
            else ++midi;
        }
        QVERIFY2(midi >= 2 && keys >= 1, qPrintable(QString("midi %1, key names %2").arg(midi).arg(keys)));
        const QString said = w.statusBar()->currentMessage();
        QVERIFY2(said.contains(QString("(MIDI losses %1, MusicXML losses %2, key name changes %3)").arg(midi).arg(score).arg(keys)), qPrintable(said));
        QVERIFY2(said.contains(QString("; %1 export difference(s) listed in export_report.json").arg(midi + score + keys)), qPrintable(said));  // MG-648 FR-008
    }
};

MG_QTEST_MAIN(test_export_assistant, TestExportAssistant)
#include "test_export_assistant.moc"
