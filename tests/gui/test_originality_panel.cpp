// MG-3808: the page "Originality" of the Evaluation panel, in the real studio window (offscreen). The songs are made up
// here: a reference of 32 notes, and a song that has it in bars 9 to 16 between notes of its own.
#include "mg_test_main.h"
#include <QComboBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QtTest>

#include "evaluation.h"
#include "mainwindow.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "originality_panel.h"

using namespace mg;
using namespace mg::gui;

namespace {

MainWindow::Options windowOptions(QTemporaryDir& dir) {
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

// Quarter notes that jump about, other ones for every seed.
std::vector<int> madeUpLine(std::uint32_t seed, int count) {
    std::vector<int> pitches;
    for (int i = 0; i < count; ++i) {
        seed = seed * 1664525u + 1013904223u;
        pitches.push_back(55 + static_cast<int>((seed >> 16) % 18u));
    }
    return pitches;
}

Composition songOf(const std::string& title, const std::vector<int>& pitches) {
    Composition c;
    c.title = title;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    for (std::size_t i = 0; i < pitches.size(); ++i)
        lead.notes.push_back({c.allocateId(), static_cast<Tick>(i) * 480, 480, pitches[i], 90});
    c.tracks = {lead};
    return c;
}

std::vector<int> plantedReference() { return madeUpLine(11, 32); }

Composition songWithPlantedCopy() {
    std::vector<int> pitches = madeUpLine(22, 32);
    for (int p : plantedReference()) pitches.push_back(p);
    for (int p : madeUpLine(33, 32)) pitches.push_back(p);
    return songOf("Song", pitches);
}

QByteArray bytesOf(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

struct Page {
    OriginalityPanel* panel;
    QLineEdit* name = panel->findChild<QLineEdit*>("originalityName");
    QLineEdit* approver = panel->findChild<QLineEdit*>("originalityApprover");
    QLineEdit* version = panel->findChild<QLineEdit*>("originalityVersion");
    QComboBox* approval = panel->findChild<QComboBox*>("originalityApproval");
    QComboBox* mode = panel->findChild<QComboBox*>("originalityMode");
    QPushButton* add = panel->findChild<QPushButton*>("originalityAdd");
    QPushButton* run = panel->findChild<QPushButton*>("originalityRun");
    QTableWidget* list = panel->findChild<QTableWidget*>("originalityReferences");
    QLabel* status = panel->findChild<QLabel*>("originalityStatus");
    QPlainTextEdit* result = panel->findChild<QPlainTextEdit*>("originalityResult");
    QString cell(int row, int column) const { return list->item(row, column)->text(); }
    QString resultText() const { return result->toPlainText(); }
};

}  // namespace

class TestOriginalityPanel : public QObject {
    Q_OBJECT
private slots:
    void referencePicker() {  // backlog.r8_360.ac10
        QTemporaryDir dir;
        const QString planted = dir.filePath("planted.mgproj"), own = dir.filePath("own.mgproj");
        QVERIFY(saveProject(planted.toStdString(), songOf("Planted", plantedReference())).ok());
        QVERIFY(saveProject(own.toStdString(), songOf("Own", madeUpLine(44, 32))).ok());
        MainWindow window(windowOptions(dir));
        window.document()->setComposition(songWithPlantedCopy(), "test");
        const std::string songBefore = toJson(window.document()->comp()).dump();
        Page page{window.evaluation()->originality()};

        // Every control has a name for a screen reader and can be reached with the keyboard.
        for (QWidget* control : std::initializer_list<QWidget*>{page.name, page.approver, page.version, page.approval, page.mode,
                                                                page.list, page.result}) {
            QVERIFY(control != nullptr);
            QVERIFY2(!control->accessibleName().isEmpty(), qPrintable(control->objectName()));
            QVERIFY2(control->focusPolicy() & Qt::TabFocus, qPrintable(control->objectName()));
        }

        // Without a reference there is nothing to run, and the page says what is needed.
        QVERIFY(page.add->isEnabled());
        QVERIFY(!page.run->isEnabled());
        QVERIFY(page.status->text().contains("at least one reference"));

        // An approved reference needs the name of who approved it.
        page.approval->setCurrentIndex(1);
        QVERIFY(!page.panel->addReferenceFile(planted));
        QVERIFY2(page.status->text().contains("Approved by"), qPrintable(page.status->text()));
        QCOMPARE(page.list->rowCount(), 0);

        page.approver->setText("Test Approver");
        page.version->setText("take 2");
        QVERIFY2(page.panel->addReferenceFile(planted), qPrintable(page.status->text()));
        QVERIFY(!page.panel->addReferenceFile(planted));  // the name is taken
        QVERIFY(!page.panel->addReferenceFile(dir.filePath("missing.mid")));
        page.approval->setCurrentIndex(0);
        QVERIFY2(page.panel->addReferenceFile(own), qPrintable(page.status->text()));
        QCOMPARE(page.list->rowCount(), 2);
        QCOMPARE(page.cell(0, 0), "planted");
        QCOMPARE(page.cell(0, 1), "take 2");
        QCOMPARE(page.cell(0, 3), "Test Approver");
        QVERIFY(page.cell(1, 1).startsWith("sha256:"));
        QCOMPARE(page.cell(1, 2), "own work");

        // The run finds the planted copy and shows both places and who approved the reference.
        QVERIFY(page.run->isEnabled());
        page.run->click();
        QVERIFY(page.panel->report().has_value());
        const QString text = page.resultText();
        for (const char* expected : {"Outcome: hit", "in the song: Lead, bars 9-16", "in the reference: Lead, bars 1-8",
                                     "- planted, version take 2; approved for this use; approved by: Test Approver; file: planted.mgproj",
                                     "own work", "planted synthetic pairs", "not error rates for real music", "false hits:", "misses:",
                                     "not a judgement"})
            QVERIFY2(text.contains(expected), qPrintable(QString("missing: %1 in\n%2").arg(expected, text)));
        QCOMPARE(QString::fromStdString(toJson(window.document()->comp()).dump()), QString::fromStdString(songBefore));

        // The other modes run too; combined finds the same passage.
        for (int i = 1; i < page.mode->count(); ++i) {
            page.mode->setCurrentIndex(i);
            QVERIFY(page.panel->runScreen());
            QVERIFY2(page.resultText().contains("Outcome: hit"), qPrintable(page.resultText()));
            QVERIFY2(page.resultText().contains("bars 9-16"), qPrintable(page.resultText()));
        }

        // After an edit the result is marked as old, and a run makes it new.
        QVERIFY(!page.panel->resultIsOld());
        window.document()->setComposition(songOf("Song", madeUpLine(55, 32)), "edit");
        QVERIFY(page.panel->resultIsOld());
        QVERIFY(page.resultText().startsWith("This result is old"));
        QVERIFY(page.panel->runScreen());
        QVERIFY(!page.panel->resultIsOld());
        QVERIFY(page.resultText().contains("Outcome: clear"));

        // Without references the run is off again.
        page.panel->removeReference(1);
        page.panel->removeReference(0);
        QVERIFY(page.panel->references().empty());
        QVERIFY(page.panel->resultIsOld());
        QVERIFY(!page.run->isEnabled());
    }

    void notCompared() {  // MG-5009: the page never says "clear" or "not screened" when nothing could be compared
        QTemporaryDir dir;
        Composition kit = songOf("Kit", std::vector<int>(32, 38));
        kit.tracks[0].role = TrackRole::Drums;
        kit.tracks[0].channel = 9;  // a song file with a drum track on another channel is refused
        const QString drums = dir.filePath("kit.mgproj"), other = dir.filePath("other.mgproj");
        QVERIFY(saveProject(drums.toStdString(), kit).ok());
        QVERIFY(saveProject(other.toStdString(), songOf("Other", madeUpLine(44, 32))).ok());
        MainWindow window(windowOptions(dir));
        window.document()->setComposition(songWithPlantedCopy(), "test");
        Page page{window.evaluation()->originality()};
        QVERIFY2(page.panel->addReferenceFile(drums), qPrintable(page.status->text()));
        const QString left = "References that were not compared\n- kit: the reference has no pitched notes to compare";
        for (int mode = 0; mode < page.mode->count(); ++mode) {
            page.mode->setCurrentIndex(mode);
            QVERIFY(page.panel->runScreen());
            QVERIFY2(page.resultText().startsWith("Outcome: not compared. No reference could be compared with the song in this mode."), qPrintable(page.resultText()));
            QVERIFY2(page.resultText().contains(left), qPrintable(page.resultText()));
        }
        page.mode->setCurrentIndex(0);
        QVERIFY2(page.panel->addReferenceFile(other), qPrintable(page.status->text()));
        QVERIFY(page.panel->runScreen());
        QVERIFY2(page.resultText().startsWith("Outcome: not all compared. No shared passage was found, but some references could not be compared."),
                 qPrintable(page.resultText()));
        QVERIFY2(page.resultText().contains(left), qPrintable(page.resultText()));
        QVERIFY(!page.resultText().contains("- other: the reference"));
    }

    void exportScreenFile() {  // backlog.r8_360.ac11
        QTemporaryDir dir;
        const QString planted = dir.filePath("planted.mgproj");
        QVERIFY(saveProject(planted.toStdString(), songOf("Planted", plantedReference())).ok());
        MainWindow window(windowOptions(dir));
        window.document()->setComposition(songWithPlantedCopy(), "test");
        Page page{window.evaluation()->originality()};
        exporter::BundleOptions options;
        options.renderAudio = false;

        const auto sameFileAsTheWriter = [&](const QString& name, const char* outcome) {
            QVERIFY(window.exportBundleTo(dir.path(), name, options).ok());
            exporter::BundleOptions core = options;
            core.originalityScreen = true;
            core.screenSources = page.panel->references();
            const auto written = exporter::exportBundle(window.document()->comp(), nullptr, dir.path().toStdString(),
                                                        (name + "_core").toStdString(), core);
            QVERIFY(written.ok());
            const QByteArray studio = bytesOf(dir.filePath(name + "/originality_screen.json"));
            QVERIFY2(!studio.isEmpty(), "the window's export has no originality_screen.json");
            QCOMPARE(studio, bytesOf(dir.filePath(name + "_core/originality_screen.json")));
            const auto report = Json::parse(studio.toStdString());
            QVERIFY(report.ok());
            QCOMPARE(QString::fromStdString(report.value()["outcome"].asString()), QString(outcome));
        };

        sameFileAsTheWriter("without", "not_screened");
        if (QTest::currentTestFailed()) return;

        page.approval->setCurrentIndex(1);
        page.approver->setText("Test Approver");
        QVERIFY2(page.panel->addReferenceFile(planted), qPrintable(page.status->text()));
        sameFileAsTheWriter("with", "hit");
        if (QTest::currentTestFailed()) return;
        const QByteArray file = bytesOf(dir.filePath("with/originality_screen.json"));
        QVERIFY(file.contains("Test Approver"));
        QVERIFY(!file.contains(dir.path().toUtf8()));  // the file's name, never its folder

        // The page's result in the mode of the export has the same content.
        QVERIFY(page.panel->runScreen());
        QCOMPARE(QByteArray::fromStdString(page.panel->report()->dump(1) + "\n"), file);
    }

    // backlog.mg4007.window_export_mode: the reference lies under a higher voice of the same track. The page and the file say the
    // same in every mode, and a choice made after the run counts for the file.
    void exportMode() {
        QTemporaryDir dir;
        const std::vector<int> tune = {72, 74, 76, 77, 79, 81, 79, 76};
        const QString file = dir.filePath("tune.mgproj");
        QVERIFY(saveProject(file.toStdString(), songOf("Tune", tune)).ok());
        Composition song = songOf("Song", tune);
        for (std::size_t i = 0; i < tune.size(); ++i) song.tracks[0].notes.push_back({song.allocateId(), static_cast<Tick>(i) * 480, 480, 84, 90});
        MainWindow window(windowOptions(dir));
        window.document()->setComposition(song, "test");
        Page page{window.evaluation()->originality()};
        page.approval->setCurrentIndex(1);
        page.approver->setText("Test Approver");
        QVERIFY2(page.panel->addReferenceFile(file), qPrintable(page.status->text()));
        exporter::BundleOptions options;
        options.renderAudio = false;
        const auto exported = [&](const QString& name) {
            return window.exportBundleTo(dir.path(), name, options).ok() ? bytesOf(dir.filePath(name + "/originality_screen.json")) : QByteArray();
        };
        const std::pair<const char*, const char*> expected[] = {{"top", "clear"}, {"all_voice", "hit"}, {"combined", "hit"}};
        for (const auto& [mode, outcome] : expected) {
            page.mode->setCurrentIndex(page.mode->findData(QString(mode)));
            QVERIFY(page.panel->runScreen());
            const Json& shown = *page.panel->report();
            QCOMPARE(QString::fromStdString(shown["mode"].asString()), QString(mode));
            QCOMPARE(QString::fromStdString(shown["outcome"].asString()), QString(outcome));
            QCOMPARE(exported(QString("song_") + mode), QByteArray::fromStdString(shown.dump(1) + "\n"));
        }
        // The last run was All tracks together; now Top line is chosen and nothing is run.
        page.mode->setCurrentIndex(page.mode->findData(QString("top")));
        QCOMPARE(exported("after_the_change"), bytesOf(dir.filePath("song_top/originality_screen.json")));
        bool told = false;
        for (const QLabel* label : page.panel->findChildren<QLabel*>()) {
            QVERIFY2(!label->text().contains("always in the mode"), qPrintable(label->text()));
            told = told || label->text().contains("in the mode chosen here");
        }
        QVERIFY(told);
    }
};

MG_QTEST_MAIN(test_originality_panel, TestOriginalityPanel)
#include "test_originality_panel.moc"
