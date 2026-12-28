// MG-5234: see the header.
#include "midigenesis/qt/studio_profile.h"

#include <QStandardPaths>

namespace mg::qt {
namespace {
std::optional<PersonFolders>& standIn() {
    static std::optional<PersonFolders> folders;
    return folders;
}
std::unique_ptr<StudioProfile>& inUse() {
    static std::unique_ptr<StudioProfile> profile;
    return profile;
}
}  // namespace

Result<std::optional<QString>> profileFolderFromArguments(const QStringList&) { return std::optional<QString>(); }

Result<StudioProfile> openStudioProfile(const QString& folder) { return StudioProfile{folder, {}, {}, {}, nullptr}; }

void useStudioProfile(const StudioProfile&) {}

const StudioProfile* studioProfile() { return inUse().get(); }

QString studioAppDataFolder() {
    return standIn() ? standIn()->appData : QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString studioAppLocalDataFolder() {
    return standIn() ? standIn()->appLocalData : QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
}

QString studioDocumentsFolder() {
    return standIn() ? standIn()->documents : QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

void setPersonFoldersForTests(std::optional<PersonFolders> folders) { standIn() = std::move(folders); }

void clearStudioProfileForTests() { inUse().reset(); }

}  // namespace mg::qt
