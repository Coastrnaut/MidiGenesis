// MG-4379: what happens to a damaged settings file, and how the person puts a lost setting right. These cases use the functions
// that came with the repair (usersettings.h, confirmLimits), so they do not build on the code before it.
// Offscreen; files in a folder of the test's own; no network, no provider.
// Cases:
//   copyIsNeverWrittenOver    earlier copies stay; the same bytes are not copied twice; every new damage gets its own copy
//   withoutCopyNothingIsWritten no copy possible: the file stays byte for byte, the changes go to a stand-in, the person is told
//   everythingLostAfterDamage after the file was written anew: Offline, limits lost, payload shown, retention deletes nothing
//   toldBeforeAnythingIsWritten the start tells while the damaged file is still untouched and its copy exists
//   toldAtNextStart           damage first met by the closing window is told at the next start, once, with the copy's name
//   lastResortIsStrict        neither a copy nor a temporary file: Offline, limits lost, nothing written, and it is said
//   noBackupDeleted           after damage a song's backups are made and never deleted, and the status says so
//   smokeStartAddsNoRecord    a smoke start and its close add neither the mark nor the record
//   retentionPutRight         the number of days that is shown, typed again, confirms the transcript time
//   smokeStartLeavesFileAlone a smoke start tells nothing and neither copies nor writes
//   toldWhileRunning          damage met while the window is open becomes a warning of that window, and both pages show their notes
//   lossSeenWhenPageIsShown   a limit lost while the window is open: the page shows the note and the value it still knows
//   limitsPutRight            "Use these limits" and a changed limit make limits known again; other changes do not
//   payloadPutRight           the person's own choice for the payload counts again
//   modePutRight              only choosing a mode makes it known again; editing a host does not
//   closeAddsTheMark          a normal close marks and records the stored settings of an earlier build; what was never chosen gets neither
#include "mg_test_main.h"
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QSettings>
#include <QShowEvent>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QtTest>
#include <map>

#include "../support/mg4379_stores.h"
#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/studioprefs.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/shell/notifications.h"
#include "midigenesis/workspace/backup_schedule.h"
#include "notification_area.h"
#include "panels.h"
#include "provider_studio.h"

using namespace mg;
using namespace mg::gui;
using mgtest::Store4379;

namespace {
const QByteArray kDamaged = "[network]\nmode=remote\nmodeChosen=true\n\n[studio]\nversion=1\nbudgetMaxRequests=3\nbudgetMaxTotalTokens=0\n"
                            "budgetMaxCost=0\ninspectPayload=false\nallowUnpricedBillable=false\ntranscriptRetentionDays=0\n"
                            "transcriptRetentionConfirmedDays=0\n\n[ui]\ntheme=dark\nbroken line\n";

class NoStore : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "memory (test)"; }
};
MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.credentialStore = std::make_shared<NoStore>();
    return o;
}
QStringList copies(const QTemporaryDir& d) { return QDir(d.path()).entryList({"settings.ini.damaged-*"}, QDir::AllEntries, QDir::Name); }
qt::StudioProviderPrefs prefsIn(const QString& file) {
    QSettings s(file, QSettings::IniFormat);
    return qt::loadStudioProviderPrefs(s);
}
void lose(const QString& file, const QString& key) {
    QSettings s(file, QSettings::IniFormat);
    QVERIFY(s.contains(key));
    s.remove(key);
    s.sync();
}
}  // namespace

class TestMg4379DamagedSettingsFile : public QObject {
    Q_OBJECT
private slots:
    void cleanup() {
        // A damage met without a listener waits for the next one: taken here, so that it is not counted in the next case.
        qt::setSettingsDamageListener([](const qt::SettingsDamage&) {});
        qt::setSettingsDamageListener({});
        qt::setDamagedSettingsLeftAlone(false);
    }
    void copyIsNeverWrittenOver() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        Store4379::write(file + ".damaged-1", "the person's own file");
        Store4379::write(file, kDamaged);
        const auto first = qt::copyDamagedSettings(file);
        QVERIFY(first && first->copy == file + ".damaged-2");
        QVERIFY(first->text().contains("settings.ini.damaged-2") && first->text().contains("network mode"));
        QCOMPARE(Store4379::read(file), kDamaged);  // copying writes nothing over it
        (void)qt::openUserSettings(file);
        QCOMPARE(copies(d), (QStringList{"settings.ini.damaged-1", "settings.ini.damaged-2"}));  // the same bytes: no second copy
        QCOMPARE(Store4379::read(file + ".damaged-1"), QByteArray("the person's own file"));
        QCOMPARE(Store4379::read(file + ".damaged-2"), kDamaged);
        QVERIFY(Store4379::read(file) != kDamaged);
        const QByteArray again = kDamaged + "again\n";
        Store4379::write(file, again);
        (void)qt::openUserSettings(file);
        QCOMPARE(Store4379::read(file + ".damaged-2"), kDamaged);
        QCOMPARE(Store4379::read(file + ".damaged-3"), again);
    }
    void withoutCopyNothingIsWritten() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        // Every name a copy could have is taken by a folder, so no copy can be made (the same on every platform).
        for (int n = 1; n < 1000; ++n) QVERIFY(QDir(d.path()).mkdir(QString("settings.ini.damaged-%1").arg(n)));
        Store4379::write(file, kDamaged);
        QString told;
        int times = 0;
        qt::setSettingsDamageListener([&](const qt::SettingsDamage& x) {
            told = x.text();
            ++times;
        });
        {
            auto s = qt::openUserSettings(file);
            QVERIFY(qt::networkModeLost(*s));
            QVERIFY(qt::loadStudioProviderPrefs(*s).limitLost());
            s->setValue("ui/theme", "light");
            s->sync();
        }
        QCOMPARE(qt::openUserSettings(file)->value("ui/theme").toString(), QString("light"));  // kept for this run only
        QCOMPARE(Store4379::read(file), kDamaged);
        QCOMPARE(times, 1);
        QVERIFY2(told.contains("could not be copied") && told.contains("not kept"), qPrintable(told));
    }
    void everythingLostAfterDamage() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        Store4379::write(file, kDamaged);
        const auto s = qt::openUserSettings(file);
        QVERIFY(!qt::settingsTextDamaged(*s));
        QCOMPARE(s->value("ui/theme").toString(), QString("dark"));  // what can be read is kept
        QVERIFY(qt::networkModeLost(*s));
        QVERIFY(qt::loadNetworkSettings(*s).mode == qt::NetworkMode::Offline);
        const auto p = qt::loadStudioProviderPrefs(*s);
        QCOMPARE(qt::lostLimitsText(p), QString("the request limit, the token limit, the cost limit"));
        QVERIFY(p.inspectPayload);
        QVERIFY(qt::readStoredRetention(*s).state == qt::RetentionState::AfterDamage);  // 0 days and confirmed, still nothing goes
    }
    void toldBeforeAnythingIsWritten() {
        QTemporaryDir d;
        auto o = opts(d);
        Store4379::write(o.settingsFile, kDamaged);
        QByteArray fileWhenTold;
        QStringList copiesWhenTold;
        int times = 0;
        o.settingsDamageTeller = [&](const QString& text) {
            ++times;
            fileWhenTold = Store4379::read(o.settingsFile);
            copiesWhenTold = copies(d);
            QVERIFY2(text.contains("settings.ini.damaged-1"), qPrintable(text));
        };
        const auto w = MainWindow::launch(o, false);
        QCOMPARE(times, 1);
        QCOMPARE(fileWhenTold, kDamaged);
        QCOMPARE(copiesWhenTold, QStringList{"settings.ini.damaged-1"});
        QCOMPARE(Store4379::read(d.filePath("settings.ini.damaged-1")), kDamaged);
    }
    void smokeStartLeavesFileAlone() {
        QTemporaryDir d;
        auto o = opts(d);
        Store4379::write(o.settingsFile, kDamaged);
        int times = 0;
        o.settingsDamageTeller = [&times](const QString&) { ++times; };
        {
            const auto w = MainWindow::launch(o, true);
            QVERIFY(w->models()->networkSettings().mode == qt::NetworkMode::Offline);
            QVERIFY(!w->providerStudio()->lostLimitsNote().isEmpty());
        }
        QCOMPARE(times, 0);
        QVERIFY(copies(d).isEmpty());
        QCOMPARE(Store4379::read(o.settingsFile), kDamaged);
    }
    void toldWhileRunning() {
        QTemporaryDir d;
        const auto o = opts(d);
        MainWindow w(o);
        Store4379::write(o.settingsFile, kDamaged);
        w.saveLayout();
        QTest::qWait(50);
        auto* hub = w.findChild<NotificationHub*>();
        QVERIFY(hub);
        int found = 0;
        for (const auto& n : hub->center().notices()) found += n.title.find("settings.ini.damaged-1") != std::string::npos;
        QCOMPARE(found, 1);
        const auto banner = hub->center().banner();  // only a warning or an error stands there
        QVERIFY2(banner && banner->title.find("settings.ini.damaged-1") != std::string::npos, "the warning became a plain information");
        QCOMPARE(Store4379::read(d.filePath("settings.ini.damaged-1")), kDamaged);
        QVERIFY(!w.providerStudio()->findChild<QLabel*>("studioLimitsLost")->isHidden());
        auto* modeNote = w.models()->findChild<QLabel*>("networkModeUnchosen");
        QVERIFY(!modeNote->isHidden() && modeNote->text().contains("cannot be read"));
    }
    void toldAtNextStart() {
        QTemporaryDir d;
        auto o = opts(d);
        QStringList told;
        o.settingsDamageTeller = [&told](const QString& text) { told << text; };
        {
            const auto w = MainWindow::launch(o, false);
            Store4379::write(o.settingsFile, kDamaged);
            QVERIFY(w->close());
            QTest::qWait(50);  // what the closing window was asked to show is delivered while it is still there
        }
        QVERIFY(told.isEmpty());
        QCOMPARE(copies(d), QStringList{"settings.ini.damaged-1"});
        qt::setDamagedSettingsLeftAlone(false);  // a new start of the program knows nothing of the last one
        QVERIFY(MainWindow::launch(o, false)->close());
        QCOMPARE(told.size(), qsizetype(1));
        QVERIFY2(told.front().contains("settings.ini.damaged-1") && told.front().contains("was damaged"), qPrintable(told.front()));
        QVERIFY(MainWindow::launch(o, false)->close());
        QCOMPARE(told.size(), qsizetype(1));
    }
    void lastResortIsStrict() {
        QTemporaryDir d;
        const QString file = d.filePath("settings.ini");
        for (int n = 1; n < 1000; ++n) QVERIFY(QDir(d.path()).mkdir(QString("settings.ini.damaged-%1").arg(n)));
        Store4379::write(file, kDamaged);
        // The system's folder for temporary files is a file, so no temporary file can be made.
        const QString notAFolder = d.filePath("no-folder");
        Store4379::write(notAFolder, "x");
        const char* const names[] = {"TMP", "TEMP", "TMPDIR"};
        std::map<QByteArray, QByteArray> before;
        for (const char* name : names) {
            before[name] = qgetenv(name);
            qputenv(name, notAFolder.toLocal8Bit());
        }
        QString told;
        qt::setSettingsDamageListener([&told](const qt::SettingsDamage& x) { told = x.text(); });
        const bool impossible = !QTemporaryDir().isValid();
        for (int reader = 1; reader <= 3; ++reader) {
            auto s = qt::openUserSettings(file);
            const bool lost = qt::networkModeLost(*s) && qt::loadNetworkSettings(*s).mode == qt::NetworkMode::Offline;
            const auto p = qt::loadStudioProviderPrefs(*s);
            const bool retentionKept = !qt::readStoredRetention(*s).stored();
            qt::saveStudioProviderPrefs(*s, qt::StudioProviderPrefs{});  // a page that saves changes nothing in this run
            s->sync();
            if (!lost || !p.limitLost() || !p.inspectPayload || !retentionKept || !qt::backupSettingsLost(*s) || told.isEmpty() || !impossible) {
                for (const auto& [name, value] : before) qputenv(name.constData(), value);
                QVERIFY2(impossible, "precondition: a temporary folder could still be made");
                QFAIL(qPrintable(QString("reader %1: mode lost %2, limits lost %3, told \"%4\"").arg(reader).arg(lost).arg(p.limitLost()).arg(told)));
            }
        }
        for (const auto& [name, value] : before) value.isEmpty() ? qunsetenv(name.constData()) : qputenv(name.constData(), value);
        QCOMPARE(Store4379::read(file), kDamaged);
        QVERIFY2(told.contains("not kept"), qPrintable(told));
        QVERIFY(QDir(d.path()).entryList({"settings.ini*"}, QDir::Files) == QStringList{"settings.ini"});  // nothing else was left behind
    }
    void noBackupDeleted() {
        for (const bool damaged : {false, true}) {
            QTemporaryDir d;
            auto o = opts(d);
            o.workspaceDir = d.filePath("song");
            Store4379::write(o.settingsFile, QByteArray("[backup]\nkeep=1\nintervalHours=1\n") + (damaged ? "broken line\n" : ""));
            MainWindow w(o);
            QVERIFY(w.document()->attached());
            const auto status = w.document()->backupStatus();
            QVERIFY(status && status->lastSuccessAt.has_value());  // the first backup was made in both cases
            QCOMPARE(status->deletesNothing, damaged);  // what that means for the files: workspace_backup_schedule_check
            QCOMPARE(w.document()->backupStatusText().contains("no backup is deleted"), damaged);
        }
    }
    void smokeStartAddsNoRecord() {
        QTemporaryDir d;
        const auto o = opts(d);
        Store4379::write(o.settingsFile, "[network]\nmode=local\n");
        QVERIFY(MainWindow::launch(o, true)->close());
        QSettings s(o.settingsFile, QSettings::IniFormat);
        QVERIFY(!s.contains(qt::kModeChosenKey));
        QVERIFY(!QFile::exists(o.settingsFile + ".stored"));
    }
    void retentionPutRight() {
        QTemporaryDir d;
        const auto o = opts(d);
        Store4379::write(o.settingsFile, kDamaged);
        MainWindow w(o);
        auto* days = w.providerStudio()->findChild<QSpinBox*>("studioRetention");
        QVERIFY(days);
        QVERIFY(prefsIn(o.settingsFile).unconfirmed.contains(qt::kLostRetention));
        const QString shown = QString::number(days->value());
        days->selectAll();
        QTest::keyClicks(days, shown);
        QTest::keyClick(days, Qt::Key_Return);
        QVERIFY(!prefsIn(o.settingsFile).unconfirmed.contains(qt::kLostRetention));
        QSettings s(o.settingsFile, QSettings::IniFormat);
        QVERIFY(qt::readStoredRetention(s).stored());
    }
    void lossSeenWhenPageIsShown() {
        QTemporaryDir d;
        const auto o = opts(d);
        {
            QSettings s(o.settingsFile, QSettings::IniFormat);
            qt::StudioProviderPrefs p;
            p.budgetMaxCost = 5.0;
            qt::saveStudioProviderPrefs(s, p);
        }
        MainWindow w(o);
        auto* page = w.providerStudio();
        auto* note = page->findChild<QLabel*>("studioLimitsLost");
        QVERIFY(note->isHidden());
        lose(o.settingsFile, "studio/budgetMaxCost");
        QShowEvent shown;
        QCoreApplication::sendEvent(page, &shown);
        QVERIFY(!note->isHidden() && note->text().contains("the cost limit"));
        page->findChild<QPushButton*>("studioConfirmLimits")->click();
        QVERIFY(note->isHidden() && !prefsIn(o.settingsFile).limitLost());
        QCOMPARE(prefsIn(o.settingsFile).budgetMaxCost, 5.0);
    }
    void limitsPutRight() {
        QTemporaryDir d;
        const auto o = opts(d);
        Store4379::write(o.settingsFile, kDamaged);
        MainWindow w(o);
        auto* page = w.providerStudio();
        auto* note = page->findChild<QLabel*>("studioLimitsLost");
        auto* use = page->findChild<QPushButton*>("studioConfirmLimits");
        QVERIFY(note && use && !note->isHidden() && !use->isHidden());
        QVERIFY(note->text().contains("the request limit, the token limit, the cost limit") && note->text().contains("0 = no limit"));
        page->setSharing(true, false);  // another preference confirms nothing
        QVERIFY(prefsIn(o.settingsFile).limitLost());
        QVERIFY(page->setBudget(3, 0, 2.5));  // only the cost limit is changed (3 requests is what could still be read)
        QCOMPARE(qt::lostLimitsText(prefsIn(o.settingsFile)), QString("the request limit, the token limit"));
        use->click();
        const auto p = prefsIn(o.settingsFile);
        QVERIFY(!p.limitLost());
        QCOMPARE(p.budgetMaxRequests, 3);
        QCOMPARE(p.budgetMaxCost, 2.5);
        QVERIFY(note->isHidden() && use->isHidden());
        QVERIFY(p.unconfirmed.contains(qt::kLostRetention));  // the limits say nothing about deleting transcripts
        QVERIFY(page->setTranscriptRetention(30));
        page->setSharing(false, false);
        QVERIFY(!prefsIn(o.settingsFile).unconfirmed.contains(qt::kLostRetention));
    }
    void payloadPutRight() {
        QTemporaryDir d;
        const auto o = opts(d);
        Store4379::write(o.settingsFile, kDamaged);
        MainWindow w(o);
        auto* page = w.providerStudio();
        QVERIFY(page->prefs().inspectPayload);
        QVERIFY(!page->findChild<QLabel*>("studioPayloadLost")->isHidden());
        page->setInspectPayload(false);
        QVERIFY(!prefsIn(o.settingsFile).inspectPayload);
        QVERIFY(page->findChild<QLabel*>("studioPayloadLost")->isHidden());
    }
    void modePutRight() {
        QTemporaryDir d;
        const auto o = opts(d);
        {
            MainWindow w(o);
            w.models()->setNetworkMode(qt::NetworkMode::ApprovedRemote);
        }
        lose(o.settingsFile, "network/mode");
        MainWindow w(o);
        auto* note = w.findChild<QLabel*>("networkModeUnchosen");
        QVERIFY(note && !note->isHidden());
        QVERIFY2(note->text().contains("cannot be read") && note->text().contains("Claude Code too"), qPrintable(note->text()));
        w.models()->setProvider(qt::ProviderChoice::Claude);
        QVERIFY(w.models()->setProviderModel("test-model"));
        QVERIFY2(w.models()->providerGateReason().contains("cannot be read"), qPrintable(w.models()->providerGateReason()));
        const auto lost = [&o] {
            QSettings s(o.settingsFile, QSettings::IniFormat);
            return qt::networkModeLost(s);
        };
        QVERIFY(w.models()->addCustomHost("llm.example.org"));
        QVERIFY2(lost(), "adding a host passed for choosing a network mode");
        auto* box = w.findChild<QComboBox*>("networkMode");
        QVERIFY(box);
        emit box->activated(box->currentIndex());  // the person picks the Offline that is shown
        QVERIFY(!lost());
        QVERIFY(note->isHidden());
        QSettings s(o.settingsFile, QSettings::IniFormat);
        QCOMPARE(s.value("network/mode").toString(), QString("offline"));
        QCOMPARE(qt::loadNetworkSettings(s).allowlist.size(), std::size_t(1));  // the host is still there
    }
    void closeAddsTheMark() {
        for (const bool stored : {true, false}) {
            QTemporaryDir d;
            const auto o = opts(d);
            Store4379::write(o.settingsFile, stored ? "[network]\nmode=local\n" : "[network]\nallowlist=[]\n");
            {
                MainWindow w(o);
                QVERIFY(w.models()->networkModeStored() == stored);
                w.saveLayout();
            }
            QSettings s(o.settingsFile, QSettings::IniFormat);
            QCOMPARE(s.contains(qt::kModeChosenKey), stored);
            QCOMPARE(QString::fromUtf8(Store4379::read(o.settingsFile + ".stored")), stored ? QString("mode\n") : QString());
            QVERIFY(!qt::networkModeLost(s));
        }
    }
};

MG_QTEST_MAIN(test_mg4379_damaged_settings_file, TestMg4379DamagedSettingsFile)
#include "test_mg4379_damaged_settings_file.moc"
