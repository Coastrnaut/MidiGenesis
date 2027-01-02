// MG-5234: see the header.
#include "midigenesis/qt/studio_profile.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QMutex>
#include <QSettings>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <filesystem>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/qt/credentials.h"
#include "midigenesis/workspace/consent_store.h"

namespace fs = std::filesystem;

namespace mg::qt {
namespace {

std::optional<PersonFolders>& standIn() {
    static std::optional<PersonFolders> folders;
    return folders;
}

struct InUse {
    StudioProfile profile;
    std::vector<fs::path> personsPlaces;  // as they were before the profile took their place
};
std::unique_ptr<InUse>& inUse() {
    static std::unique_ptr<InUse> profile;
    return profile;
}

fs::path toPath(const QString& s) { return fs::path(s.toStdU16String()); }

// Keys for one run of the studio. Nothing is ever written to a file or to the computer's key store.
class MemoryKeyStore final : public CredentialStore {
public:
    std::optional<QString> read(const QString& target) const override {
        const QMutexLocker lock(&mutex_);
        const auto it = keys_.constFind(target);
        return it == keys_.constEnd() ? std::nullopt : std::optional<QString>(*it);
    }
    Result<bool> write(const QString& target, const QString& secret) override {
        const auto key = validateStoredSecret(target, secret);  // MG-4613
        if (!key) return Result<bool>::fail(key.error().code, key.error().message);
        const QMutexLocker lock(&mutex_);
        keys_[target] = key.value();
        return true;
    }
    Result<bool> remove(const QString& target) override {
        const QMutexLocker lock(&mutex_);
        return keys_.remove(target) > 0;
    }
    QString backendName() const override { return QStringLiteral("memory only (forgotten when the studio closes)"); }

private:
    mutable QMutex mutex_;
    QMap<QString, QString> keys_;
};

QString appData() { return standIn() && !standIn()->appData.isEmpty() ? standIn()->appData : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
QString appLocalData() { return standIn() && !standIn()->appLocalData.isEmpty() ? standIn()->appLocalData : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation); }
QString documents() { return standIn() && !standIn()->documents.isEmpty() ? standIn()->documents : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation); }

// Where a path really leads: links followed, as far as the path exists.
std::optional<fs::path> resolved(const fs::path& path) {
    std::error_code ec;
    fs::path out = fs::weakly_canonical(path, ec);
    if (ec) return std::nullopt;
    return out;
}

std::vector<fs::path> personsPlaces() {
    if (inUse()) return inUse()->personsPlaces;
    const QSettings settings(QSettings::IniFormat, QSettings::UserScope, QCoreApplication::organizationName(), QCoreApplication::applicationName());
    std::vector<fs::path> out;
    for (const fs::path& place : {toPath(appData()), toPath(appLocalData()), documents().isEmpty() ? fs::path() : toPath(QDir(documents()).filePath(QStringLiteral("MidiGenesis"))),
                                  toPath(QFileInfo(settings.fileName()).absolutePath()), ws::userSettingsFolder()}) {
        if (place.empty()) continue;  // this computer has no such folder
        const auto real = resolved(place);
        out.push_back(real ? *real : place);
    }
    return out;
}

bool samePart(const fs::path& a, const fs::path& b) {
    const QString x = QString::fromStdU16String(a.generic_u16string()), y = QString::fromStdU16String(b.generic_u16string());
#if defined(Q_OS_WIN) || defined(Q_OS_DARWIN)
    return x.compare(y, Qt::CaseInsensitive) == 0;
#else
    return x == y;
#endif
}

// Is one of the two in the other, or are they the same?
bool overlap(const fs::path& a, const fs::path& b) {
    auto x = a.begin();
    auto y = b.begin();
    for (; x != a.end() && y != b.end(); ++x, ++y) {
        if (x->empty() || y->empty()) break;  // a separator at the end
        if (!samePart(*x, *y)) return false;
    }
    return true;
}

Result<StudioProfile> refused(const char* code, const QString& folder, const QString& why) {
    return Result<StudioProfile>::fail(code, QStringLiteral("the folder %1 cannot be used for --profile: %2").arg(QDir::toNativeSeparators(folder), why).toStdString());
}

}  // namespace

Result<std::optional<QString>> profileFolderFromArguments(const QStringList& arguments) {
    const auto wrong = [](const QString& why) {
        return Result<std::optional<QString>>::fail("profile.arguments", why.toStdString());  // gate 12 list, B4 (decision 476)
    };
    const QString option = QStringLiteral("--profile"), withValue = QStringLiteral("--profile=");
    std::optional<QString> folder;
    for (qsizetype i = 1; i < arguments.size(); ++i) {
        const QString& a = arguments[i];
        if (a == QLatin1String("--workspace") || a == QLatin1String("--monitor")) {
            ++i;  // the next word is a folder, whatever it is called
            continue;
        }
        if (!a.startsWith(option, Qt::CaseInsensitive)) continue;
        QString value;
        if (a.startsWith(withValue)) value = a.mid(withValue.size());
        else if (a != option) return wrong(a + QStringLiteral(" is not an option. Did you mean --profile <folder>?"));
        else if (i + 1 < arguments.size() && !arguments[i + 1].startsWith(QLatin1String("--"))) value = arguments[++i];
        if (value.trimmed().isEmpty()) return wrong(QStringLiteral("--profile needs a folder. Use --profile <folder> once."));
        if (folder) return wrong(QStringLiteral("--profile is given twice. Use --profile <folder> once."));
        folder = value;
    }
    return folder;
}

Result<StudioProfile> openStudioProfile(const QString& folder) {
    StudioProfile p;
    p.folder = QDir::cleanPath(QFileInfo(folder).absoluteFilePath());
    const QDir root(p.folder);
    const QString settingsDir = root.filePath(QCoreApplication::organizationName());
    p.settingsFile = QDir(settingsDir).filePath(QCoreApplication::applicationName() + QStringLiteral(".ini"));
    p.dataDir = root.filePath(QStringLiteral("data"));
    p.songsDir = root.filePath(QStringLiteral("songs"));
    const QStringList places{p.folder, settingsDir, p.dataDir, p.songsDir};

    // First whose places they are, so that nothing is made in one of the person's.
    const std::vector<fs::path> persons = personsPlaces();
    for (const QString& place : places) {
        const auto real = resolved(toPath(place));
        if (!real) return refused("profile.folder", p.folder, QStringLiteral("MidiGenesis can't tell where this folder leads"));
        for (const fs::path& own : persons)
            if (overlap(*real, own)) return refused("profile.persons_place", p.folder, QStringLiteral("it holds or lies in a folder where the studio keeps your own things"));
    }
    for (const QString& place : places) {
        const bool made = QDir().mkpath(place);  // false for a file of that name
        QTemporaryFile probe(QDir(place).filePath(QStringLiteral("profile-check-XXXXXX")));  // taken away again at once
        if (!made || !probe.open() || probe.write("x") != 1 || !probe.flush())
            return refused("profile.folder", p.folder, QStringLiteral("nothing can be written in ") + QDir::toNativeSeparators(place));
    }
    p.keys = std::make_shared<MemoryKeyStore>();
    return p;
}

void useStudioProfile(const StudioProfile& profile) {
    inUse() = std::make_unique<InUse>(InUse{profile, personsPlaces()});
    // Settings opened with and without a file name are now the same file.
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, profile.folder);
    QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, QDir(profile.folder).filePath(QStringLiteral("system")));
    ws::setUserSettingsFolder(toPath(QFileInfo(profile.settingsFile).absolutePath()));
}

const StudioProfile* studioProfile() { return inUse() ? &inUse()->profile : nullptr; }

QString studioAppDataFolder() { return inUse() ? inUse()->profile.dataDir : appData(); }
QString studioAppLocalDataFolder() { return inUse() ? inUse()->profile.dataDir : appLocalData(); }
QString studioDocumentsFolder() { return inUse() ? inUse()->profile.songsDir : documents(); }
QString sharedPersonDataFolder() { return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation); }
QString studioHomeFolder() { return inUse() ? QString() : QDir::homePath(); }

QString keyStoreWords(QString text) {
    if (!inUse()) return text;
    const QString memory = QStringLiteral("this studio's memory (forgotten when it closes)");
    // The longer wordings first, because the shorter ones are parts of them.
    for (const char* name : {"Windows Credential Manager key", "Credential Manager key"}) text.replace(QLatin1String(name), QStringLiteral("key in ") + memory);
    for (const char* name : {"the Windows Credential Manager", "Windows Credential Manager", "Credential Manager", "credential-manager"})
        text.replace(QLatin1String(name), memory);
    return text;
}

QString ownProfileNote() {
    if (!inUse()) return {};
    return QStringLiteral("Own profile: %1. Keys are forgotten when the studio closes.").arg(QDir(inUse()->profile.folder).dirName());
}

std::optional<PersonFolders> setPersonFoldersForTests(std::optional<PersonFolders> folders) { return std::exchange(standIn(), std::move(folders)); }

void clearStudioProfileForTests() {
    inUse().reset();
    ws::setUserSettingsFolder(std::nullopt);
}

}  // namespace mg::qt
