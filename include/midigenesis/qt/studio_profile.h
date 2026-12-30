// MG-5234: where the studio keeps things, and the switch that moves all of it: `midigenesis_studio --profile <folder>`.
//
// Without the switch these are the person's places, as always. With it, everything is below one folder and keys are kept
// in memory only; sharedPersonDataFolder is the one exception. No other file of src/gui or src/qt asks the computer for one of these places
// (tests/cmake/studio_own_profile_test.cmake checks that).
#pragma once

#include <QString>
#include <QStringList>
#include <memory>
#include <optional>

#include "midigenesis/core/result.h"

namespace mg::qt {

class CredentialStore;

struct StudioProfile {
    QString folder;        // as an absolute path
    QString settingsFile;  // the consent record, the name list and the recent songs are beside it
    QString dataDir;       // app data
    QString songsDir;      // suggested for new songs, exports and recovery copies
    std::shared_ptr<CredentialStore> keys;  // in memory
};

// The folder named by --profile, none without the switch, or why the switch cannot be used (profile.arguments).
Result<std::optional<QString>> profileFolderFromArguments(const QStringList& arguments);

// Makes the folder ready. Refuses with profile.folder (not a folder, cannot be made or written) or profile.persons_place
// (a place of the profile would be, hold or lie in one of the person's places).
Result<StudioProfile> openStudioProfile(const QString& folder);

// From now on this program keeps everything there. Called once, before the first window.
void useStudioProfile(const StudioProfile& profile);
const StudioProfile* studioProfile();  // null: the person's places

// The folders, of the profile in use or else of the person.
QString studioAppDataFolder();
QString studioAppLocalDataFolder();
QString studioDocumentsFolder();
// The person's data folder that all MidiGenesis programs share, the same with a profile: the holds of a Claude Code sign-in lie
// there (MG-4858). A profile has no sign-in of its own, and a send that didn't see a hold could cost money. Empty: none.
QString sharedPersonDataFolder();
// The person's user folder, to propose a place in it. Empty with a profile: then nothing outside the profile is proposed.
QString studioHomeFolder();

// A text that tells the person where a key is kept, with the store in use. Every text that names Windows Credential
// Manager goes through here before it is shown. Without a profile it comes back as it is.
QString keyStoreWords(QString text);
// The lasting note of a window with a profile of its own; empty without one.
QString ownProfileNote();

// Tests only: the folders of a stand-in person, and the way back from a profile. An empty one is the computer's.
struct PersonFolders {
    QString appData, appLocalData, documents;
};
std::optional<PersonFolders> setPersonFoldersForTests(std::optional<PersonFolders> folders);  // returns what was set before
void clearStudioProfileForTests();

}  // namespace mg::qt
