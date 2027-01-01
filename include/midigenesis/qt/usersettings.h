#pragma once
// MG-4379: the person's settings, opened in one place. A lost or damaged protective setting is never read as permission.
//
// Qt gives a damaged settings text file to every reader after the first one as if it were whole, and the next write makes the
// loss final. So the studio opens its settings here. A damaged text file is first copied beside itself (never over an earlier
// copy), the person is told, and only then the file is written anew with the lines that can still be read and with the marks
// kModeLostKey and kUnconfirmedKey: the network mode, the limits, "show the payload" and the transcript retention count as lost
// until the person chooses or confirms them. When the copy or the new file fails, nothing is written over the damaged file:
// this run of the program uses a temporary file with the same marks, and the person is told that changes are not kept.
// The registry and property lists are not text and cannot be damaged in this way; single values there are judged by the loaders.
//
// A file that was cut off between two lines looks whole. So a record outside the settings names what was ever stored: what it
// names and the settings lack is lost, not "never set". It is the file "<settings file>.stored", or a value outside the groups
// (registry, property list), and holds names only.
#include <QSettings>
#include <QString>
#include <QStringList>
#include <functional>
#include <memory>
#include <optional>

namespace mg::qt {

inline constexpr const char* kModeChosenKey = "network/modeChosen";    // the person chose a mode: network/mode must be there
inline constexpr const char* kModeLostKey = "network/modeLost";        // after damage, until a mode is chosen
inline constexpr const char* kUnconfirmedKey = "studio/unconfirmed";   // names (see studioprefs.h) the person must confirm
inline constexpr const char* kUntoldCopyKey = "damage/copy";           // a copy of a damaged file the person was not told of yet
inline constexpr const char* kSessionKeyBatches = "sessionKeyBatches";  // MG-1302: a group; the open batches sent with a key of one session
inline constexpr const char* kBatchNotesLostKey = "damage/batchNotes";  // MG-1302: notes of kSessionKeyBatches may be gone; no confirmation takes it away
inline constexpr const char* kStoredRecordKey = "protectionStored";    // the record in the registry or a property list
// The names in the record.
inline constexpr const char* kStoredMode = "mode";
inline constexpr const char* kStoredLimits = "limits";
inline constexpr const char* kStoredPayload = "payload";
inline constexpr const char* kStoredBackup = "backup";
inline constexpr const char* kStoredSessionKey = "sessionkey";  // MG-1302: the last Claude key was kept for one session only

// `file` empty: the per-user settings (registry, property list or text file). Any thread.
std::unique_ptr<QSettings> openUserSettings(const QString& file = {});

// Do these settings lie in a text file that exists and is not whole: a line that cannot be read, a last line without an end, a
// zero byte? Also true for the settings of the last resort (no copy and no temporary file possible). Reads, writes nothing.
bool settingsTextDamaged(const QSettings& s);
// Are these the settings of this run only, in place of a damaged file that could not be written anew? The next start won't have them.
bool settingsForThisRunOnly(const QSettings& s);

// These settings are the temporary file of a damaged one that could not be written: its name; empty otherwise. What is taken out
// of these settings is still in that file.
QString damagedFileBehind(const QSettings& s);

// What was ever stored, by name. A record that cannot be read names everything. Call these outside a settings group.
QStringList storedRecord(const QSettings& s);
QString storedRecordPlace(const QSettings& s);  // the file it lies in, or the settings themselves
void recordStored(QSettings& s, const QStringList& names);      // adds names; does nothing in a smoke test
void setStoredRecord(QSettings& s, const QStringList& names);   // exactly these names; the undo of a connection
// MG-4379: nobody knows how many song backups the person wants to keep (after damage, or the settings are gone).
bool backupSettingsLost(const QSettings& s);

struct SettingsDamage {
    QString file;
    QString copy;         // empty: no copy could be made, so nothing is written over the file
    bool earlier = false; // met when no window could tell it any more; the file was written anew then
    QString text() const; // for the person
};
// Copies a damaged file beside itself, writes nothing else and answers what to tell; nullopt when it reads, or when the person
// was already told in this run. MainWindow::launch asks before the window exists, so the person knows before anything is written.
// Also answers damage of the last run that was never shown.
std::optional<SettingsDamage> copyDamagedSettings(const QString& file = {});
// The person has seen this damage: it is not told again at the next start.
void settingsDamageShown(const SettingsDamage& d);
// Told of damage that is met while the program runs, on any thread. Without a listener it waits for the next one.
void setSettingsDamageListener(std::function<void(const SettingsDamage&)> listener);
// The smoke test never writes the person's settings: a damaged file is then judged strictly, and neither copied nor written, and
// no mark or record is added.
void setDamagedSettingsLeftAlone(bool leave);
bool settingsLeftAlone();

}  // namespace mg::qt
