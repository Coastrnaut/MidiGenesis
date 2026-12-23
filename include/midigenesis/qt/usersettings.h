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
#include <QSettings>
#include <QString>
#include <functional>
#include <memory>
#include <optional>

namespace mg::qt {

inline constexpr const char* kModeChosenKey = "network/modeChosen";    // the person chose a mode: network/mode must be there
inline constexpr const char* kModeLostKey = "network/modeLost";        // after damage, until a mode is chosen
inline constexpr const char* kUnconfirmedKey = "studio/unconfirmed";   // names (see studioprefs.h) the person must confirm

// `file` empty: the per-user settings (registry, property list or text file). Any thread.
std::unique_ptr<QSettings> openUserSettings(const QString& file = {});

// Do these settings lie in a text file that exists and cannot be read line by line? Reads the file, writes nothing.
bool settingsTextDamaged(const QSettings& s);

struct SettingsDamage {
    QString file;
    QString copy;         // empty: no copy could be made, so nothing is written over the file
    QString text() const; // for the person
};
// Copies a damaged file beside itself, writes nothing else and answers what to tell; nullopt when it reads, or when the person
// was already told in this run. MainWindow::launch asks before the window exists, so the person knows before anything is written.
std::optional<SettingsDamage> copyDamagedSettings(const QString& file = {});
// Told of damage that is met while the program runs, on any thread. Without a listener it waits for the next one.
void setSettingsDamageListener(std::function<void(const SettingsDamage&)> listener);
// The smoke test never writes the person's settings: a damaged file is then judged strictly, and neither copied nor written.
void setDamagedSettingsLeftAlone(bool leave);

}  // namespace mg::qt
