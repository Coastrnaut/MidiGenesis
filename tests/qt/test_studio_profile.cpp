// MG-5234: the studio's own profile (--profile <folder>): the written forms of the switch, the folders that are refused,
// where things are then kept, and the key store in memory. Everything against a stand-in person; no window, no network.
#include "mg_test_main.h"
#include <QProcess>
#include <QSettings>
#include <QtTest>
#include <filesystem>

#include "../support/mg5234_stand_in_person.h"
#include "../support/short_path.h"
#include "midigenesis/qt/auditstore.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/fluidsynth_loader.h"
#include "midigenesis/qt/transcripts.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/name_list.h"

using namespace mg;
using namespace mg::qt;
using mgtest::StandInPerson;

namespace {
QString code(const Result<StudioProfile>& r) { return r.ok() ? QStringLiteral("usable") : QString::fromStdString(r.error().code); }

// A folder that leads to another one. On Windows a junction, which needs no special rights.
bool linkFolder(const QString& link, const QString& target) {
#ifdef Q_OS_WIN
    return QProcess::execute("cmd", {"/c", "mklink", "/J", QDir::toNativeSeparators(link), QDir::toNativeSeparators(target)}) == 0;
#else
    std::error_code ec;
    std::filesystem::create_directory_symlink(target.toStdString(), link.toStdString(), ec);
    return !ec;
#endif
}
// The form a path has on the disk: links followed and short names (C:/Users/RUNNER~1) written in full, as far as it exists;
// the rest as written. Two spellings of one folder give one form.
QString diskForm(const QString& path) {
    std::error_code ec;
    const std::filesystem::path real = std::filesystem::weakly_canonical(std::filesystem::path(QDir::cleanPath(path).toStdU16String()), ec);
    return ec ? QDir::cleanPath(path) : QDir::cleanPath(QString::fromStdU16String(real.generic_u16string()));
}
bool inside(const QString& path, const QString& folder) {
    return diskForm(path).startsWith(diskForm(folder) + '/', Qt::CaseInsensitive);
}
}  // namespace

class TestStudioProfile : public QObject {
    Q_OBJECT
    std::unique_ptr<StandInPerson> person_;
    std::unique_ptr<QTemporaryDir> scratch_;
    QString at(const QString& name) const { return QDir(scratch_->path()).filePath(name); }

private slots:
    // Before any stand-in person: every test program has a documents folder of its own (tests/support/mg_test_runner_main.cpp),
    // so the studio never suggests the real one in a test. The other places are Qt's test folders.
    void initTestCase() {
        const QString documents = studioDocumentsFolder(), real = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        QVERIFY2(!documents.isEmpty() && QDir(documents) != QDir(real), "a test sees the person's real documents");
        QVERIFY2(inside(documents, QDir::tempPath()), qPrintable(documents + QStringLiteral(" in ") + QDir::tempPath()));
        QVERIFY(!inside(QDir(QDir::tempPath()).filePath(QStringLiteral("../mg-beside-temp/documents")), QDir::tempPath()));  // still a real check
        QVERIFY(studioAppDataFolder().contains("qttest"));
        QVERIFY(studioAppLocalDataFolder().contains("qttest"));
    }
    void init() {
        person_ = std::make_unique<StandInPerson>();
        scratch_ = std::make_unique<QTemporaryDir>();
        QVERIFY(scratch_->isValid());
    }
    void cleanup() {
        person_.reset();
        scratch_.reset();
    }

    void writtenForms_data() {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<QString>("folder");  // empty: no profile; "refused": refused
        const QString r = "refused";
        QTest::newRow("no switch") << QStringList{"--smoke-test", "--shell=classic"} << QString();
        QTest::newRow("two words") << QStringList{"--profile", "C:/a b"} << "C:/a b";
        QTest::newRow("one word") << QStringList{"--profile=C:/a=b"} << "C:/a=b";
        QTest::newRow("last, after others") << QStringList{"--smoke-test", "--workspace", "song", "--profile", "p"} << "p";
        QTest::newRow("a song folder with that name") << QStringList{"--workspace", "--profile-song"} << QString();
        QTest::newRow("a monitor folder with that name") << QStringList{"--monitor", "--profile"} << QString();
        QTest::newRow("no folder") << QStringList{"--smoke-test", "--profile"} << r;
        QTest::newRow("another option instead") << QStringList{"--profile", "--smoke-test"} << r;
        QTest::newRow("empty") << QStringList{"--profile", ""} << r;
        QTest::newRow("blank") << QStringList{"--profile", "  "} << r;
        QTest::newRow("empty after =") << QStringList{"--profile="} << r;
        QTest::newRow("twice") << QStringList{"--profile", "a", "--profile", "b"} << r;
        QTest::newRow("twice, both forms") << QStringList{"--profile=a", "--profile", "a"} << r;
        QTest::newRow("misspelt") << QStringList{"--profiles", "a"} << r;
        QTest::newRow("misspelt with =") << QStringList{"--profile-dir=a"} << r;
        QTest::newRow("capital letters") << QStringList{"--Profile", "a"} << r;
    }
    void writtenForms() {
        QFETCH(QStringList, arguments);
        QFETCH(QString, folder);
        const auto got = profileFolderFromArguments(QStringList{"midigenesis_studio"} + arguments);
        if (folder == "refused") {
            QVERIFY(!got.ok());
            QCOMPARE(got.error().code, std::string("profile.arguments"));
            QVERIFY(got.error().message.find("--profile") != std::string::npos);
            return;
        }
        QVERIFY2(got.ok(), got.ok() ? "" : got.error().message.c_str());
        QCOMPARE(got.value().value_or(QString()), folder);
    }

    void usableFolders() {
        for (const QString& name : {QStringLiteral("new"), QStringLiteral("deep/er/still"), QString::fromUtf8("m\xc3\xbcsic \xe6\xad\x8c")}) {
            const auto p = openStudioProfile(at(name));
            QCOMPARE(code(p), QStringLiteral("usable"));
            QCOMPARE(QDir(p.value().folder), QDir(at(name)));
            for (const QString& place : {QFileInfo(p.value().settingsFile).absolutePath(), p.value().dataDir, p.value().songsDir}) {
                QVERIFY2(inside(place, at(name)), qPrintable(place));
                QVERIFY2(QFileInfo(place).isDir(), qPrintable(place));
            }
        }
        QCOMPARE(code(openStudioProfile(at("new"))), QStringLiteral("usable"));  // a second time
        // Trying the folder out leaves no file behind.
        for (const QString& what : mgtest::contents(at("new"))) QCOMPARE(what, QStringLiteral("folder"));
        // A relative folder counts from the current one.
        const QString before = QDir::currentPath();
        QVERIFY(QDir::setCurrent(scratch_->path()));
        const auto relative = openStudioProfile("beside");
        QVERIFY(QDir::setCurrent(before));
        QCOMPARE(code(relative), QStringLiteral("usable"));
        QVERIFY(QFileInfo(relative.value().folder).isAbsolute());
        QCOMPARE(QFileInfo(relative.value().folder).canonicalFilePath(), QFileInfo(at("beside")).canonicalFilePath());
    }

    void unusableFolders() {
        mgtest::writeFile(at("file"), "a file");
        mgtest::writeFile(at("taken/data"), "a file where a folder has to be");
        mgtest::writeFile(at("taken-too/" + QCoreApplication::organizationName()), "a file where a folder has to be");
        for (const QString& name : {"file", "file/below", "taken", "taken-too"}) {
            const auto p = openStudioProfile(at(name));
            QVERIFY2(code(p) == "profile.folder", qPrintable(name + ": " + code(p)));
            QVERIFY2(p.error().message.find(QFileInfo(name).fileName().toStdString()) != std::string::npos, p.error().message.c_str());
        }
#ifndef Q_OS_WIN  // on Windows a folder's read-only mark doesn't stop anybody from writing into it
        QVERIFY(QDir().mkpath(at("closed")));
        QVERIFY(QFile::setPermissions(at("closed"), QFile::ReadOwner | QFile::ExeOwner));
        const bool stillWritable = QFileInfo(at("closed")).isWritable();  // the super user may write anywhere
        const auto closed = openStudioProfile(at("closed"));
        QFile::setPermissions(at("closed"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        if (!stillWritable) QCOMPARE(code(closed), QStringLiteral("profile.folder"));
#endif
    }

    void neverInThePersonsPlaces() {
        const auto before = mgtest::contents(person_->root());
        QVERIFY2(linkFolder(at("link"), person_->at("roaming")), "the link could not be made");
        QStringList folders{person_->at("roaming/MidiGenesis/MidiGenesis Studio"),        // on it
                            person_->at("local/MidiGenesis/MidiGenesis Studio/audits"),    // in it
                            person_->at("roaming/MidiGenesis"), person_->at("roaming"),    // its settings folder would be the person's
                            person_->at("documents/MidiGenesis/a song"),                    // among the person's songs
                            person_->at("documents/../roaming"), at("link"), at("link/MidiGenesis/new")};
#ifdef Q_OS_WIN
        folders << person_->at("roaming/MidiGenesis").toUpper();
#endif
        // A short name (C:/Users/RUNNER~1/...) of one of the person's places is that place too, where the disk keeps short names.
        if (const auto shortForm = mgtest::shortFormOf(person_->at("roaming/MidiGenesis/MidiGenesis Studio").toStdU16String()))
            folders << QString::fromStdU16String(shortForm->u16string());
        else
            qInfo("no short names on this disk: the short-name spelling is not checked");
        for (const QString& folder : folders) {
            const auto p = openStudioProfile(folder);
            QVERIFY2(code(p) == "profile.persons_place", qPrintable(folder + ": " + code(p)));
        }
        // The other way round: one of the person's places would lie in the profile.
        setPersonFoldersForTests(PersonFolders{at("around/data/roaming"), person_->at("local"), person_->at("documents")});
        QCOMPARE(code(openStudioProfile(at("around"))), QStringLiteral("profile.persons_place"));
        QVERIFY(!QFileInfo::exists(at("around")));
        QCOMPARE(mgtest::differences(before, mgtest::contents(person_->root())), QString());
        // Of the documents only the songs' folder is the person's place; a folder that would hold it is refused too.
        QCOMPARE(code(openStudioProfile(person_->at("documents"))), QStringLiteral("profile.persons_place"));
        QCOMPARE(code(openStudioProfile(person_->at("documents/try"))), QStringLiteral("usable"));
        // A folder beside them is fine, also one with a name that begins alike.
        setPersonFoldersForTests(PersonFolders{at("a/roaming"), at("a/local"), at("a/documents")});
        QCOMPARE(code(openStudioProfile(at("a/roaming2"))), QStringLiteral("usable"));
    }

    void everythingIsInTheProfile() {
        QSettings().setValue("mark", "the person's");
        const auto before = mgtest::contents(person_->root());
        const auto p = openStudioProfile(at("own"));
        QCOMPARE(code(p), QStringLiteral("usable"));
        QVERIFY(!studioProfile());
        QSettings::setDefaultFormat(QSettings::NativeFormat);  // as in the program; no settings are opened in this form
        useStudioProfile(p.value());
        QVERIFY(studioProfile());
        QCOMPARE(studioProfile()->folder, p.value().folder);

        QCOMPARE(studioAppDataFolder(), p.value().dataDir);
        QCOMPARE(studioAppLocalDataFolder(), p.value().dataDir);
        QCOMPARE(studioDocumentsFolder(), p.value().songsDir);
        QVERIFY(studioHomeFolder().isEmpty());
        for (const QString& place : {defaultAuditDirectory(), defaultTranscriptDirectory(), defaultUserSoundFontManifest()})
            QVERIFY2(inside(place, at("own")), qPrintable(place));

        // The same settings file, opened with and without its name, also where the default is the computer's own form.
        QCOMPARE(QSettings::defaultFormat(), QSettings::IniFormat);
        QVERIFY(!QSettings().contains("mark"));
        openUserSettings()->setValue("mark", "the profile's");
        QCOMPARE(openUserSettings(p.value().settingsFile)->value("mark").toString(), QStringLiteral("the profile's"));
        QCOMPARE(QFileInfo(QSettings().fileName()), QFileInfo(p.value().settingsFile));

        // The consent record and the name list too, although the environment names the person's.
        const auto record = [](const std::string& settings) { return QString::fromStdWString(ws::resolveConsentStorePath(settings).wstring()); };
        QVERIFY2(inside(record({}), at("own")), qPrintable(record({})));
        QCOMPARE(QFileInfo(record({})), QFileInfo(record(p.value().settingsFile.toStdString())));
        QVERIFY(ws::readNameList({}).ok());
        const auto none = ws::readNameList({}).value();
        mgtest::writeFile(QFileInfo(p.value().settingsFile).dir().filePath(ws::kNameListFileName), "A Name Of The Profile\n");
        QVERIFY(ws::readNameList({}).ok());
        QVERIFY(ws::readNameList({}).value().names.size() == none.names.size() + 1);
        QVERIFY(none.names.empty());

        QCOMPARE(mgtest::differences(before, mgtest::contents(person_->root())), QString());
    }

    // MG-4365 with MG-5234: a studio with a profile has its own record of withdrawals. "Revoke all" there takes nothing from the
    // person, and the person's takes nothing from the profile. Each finds its own again after a restart.
    void withdrawalsStayInTheProfile() {
        ConsentRequest cr;
        cr.providerName = "claude";
        cr.destination = "https://api.anthropic.com";
        cr.model = "a-model";
        const auto stands = [&](const QString& settings) {
            ws::ConsentWithdrawals::forgetAllForTest();  // as after a restart
            return ConsentStore(settings).grantFor(cr) == ConsentScope::Persistent;
        };
        const QString record = person_->at("roaming/MidiGenesis/consent-withdrawals");
        ConsentStore({}).grant(cr, ConsentScope::Persistent);
        QVERIFY(stands({}));
        const auto before = mgtest::contents(person_->root());

        const auto p = openStudioProfile(at("own"));
        QCOMPARE(code(p), QStringLiteral("usable"));
        const QString settings = p.value().settingsFile, ownRecord = QFileInfo(settings).dir().filePath("consent-withdrawals");
        useStudioProfile(p.value());
        QVERIFY(!stands(settings));  // the person's yes is not the profile's
        ConsentStore(settings).grant(cr, ConsentScope::Persistent);
        QVERIFY(stands(settings) && stands({}));
        QVERIFY(!ConsentStore(settings).revokeAll().notStored);
        QVERIFY(!stands(settings) && !stands({}));
        QVERIFY(QFileInfo(ownRecord).isDir());
        QCOMPARE(mgtest::differences(before, mgtest::contents(person_->root())), QString());
        ConsentStore(settings).grant(cr, ConsentScope::Persistent);  // a new yes, for the way back
        const auto own = mgtest::contents(at("own"));

        clearStudioProfileForTests();
        person_->settingsHere();
        QVERIFY(stands({}));
        QVERIFY(!QFileInfo::exists(record));
        QVERIFY(!ConsentStore({}).revokeAll().notStored);
        QVERIFY(!stands({}) && QFileInfo(record).isDir());
        QCOMPARE(mgtest::differences(own, mgtest::contents(at("own"))), QString());
        QVERIFY(stands(settings));
    }

    void keysStayInMemory() {
        const auto p = openStudioProfile(at("own"));
        QCOMPARE(code(p), QStringLiteral("usable"));
        QVERIFY(p.value().keys);
        useStudioProfile(p.value());
        const auto store = makePlatformCredentialStore();
        const QString target = "MidiGenesis/test/mg5234";
        QVERIFY(!store->read(target));
        QVERIFY(!store->write(target, "not a key").ok());
        QVERIFY(store->write(target, "  " + mgtest::kInventedKey + "\n").ok());
        // Whoever asks for the computer's store gets this one.
        QCOMPARE(makePlatformCredentialStore()->read(target).value_or(QString()), mgtest::kInventedKey);
        QVERIFY2(store->backendName().contains("memory"), qPrintable(store->backendName()));
        for (const QString& name : mgtest::contents(at("own")).keys()) {
            QFile f(at("own/" + name));
            if (f.open(QIODevice::ReadOnly)) QVERIFY2(!f.readAll().contains("FAKE-invented"), qPrintable(name));
        }
        QVERIFY(store->remove(target).value());
        QVERIFY(!store->remove(target).value());
        QVERIFY(!store->read(target));
        QCOMPARE(person_->keys->calls, 0);
        // Another start with the same folder has no key.
        QVERIFY(store->write(target, mgtest::kInventedKey).ok());
        const auto again = openStudioProfile(at("own"));
        QCOMPARE(code(again), QStringLiteral("usable"));
        QVERIFY(!again.value().keys->read(target));
    }

    // Without the switch: the person's places, as before.
    void withoutAProfile() {
        QVERIFY(!studioProfile());
        QCOMPARE(studioAppDataFolder(), person_->at("roaming/MidiGenesis/MidiGenesis Studio"));
        QCOMPARE(studioAppLocalDataFolder(), person_->at("local/MidiGenesis/MidiGenesis Studio"));
        QCOMPARE(studioDocumentsFolder(), person_->at("documents"));
        QCOMPARE(studioHomeFolder(), QDir::homePath());
        QVERIFY(makePlatformCredentialStore()->read("MidiGenesis/test/mg5234"));
        QCOMPARE(person_->keys->calls, 1);
        QVERIFY(ws::readNameList({}).value().names.size() == 1);
        QVERIFY(inside(QString::fromStdWString(ws::resolveConsentStorePath().wstring()), person_->root()));
        setPersonFoldersForTests(std::nullopt);
        QCOMPARE(studioAppDataFolder(), QStandardPaths::writableLocation(QStandardPaths::AppDataLocation));
        QCOMPARE(studioAppLocalDataFolder(), QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation));
        QCOMPARE(studioDocumentsFolder(), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
    }
};

MG_QTEST_MAIN(test_studio_profile, TestStudioProfile)
#include "test_studio_profile.moc"
