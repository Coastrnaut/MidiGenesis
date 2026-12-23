// MG-4379: the one place where the studio opens the person's settings (see usersettings.h).
#include "midigenesis/qt/usersettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <map>
#include <mutex>
#include <set>
#include <vector>

namespace mg::qt {
namespace {

struct Shared {
    std::mutex m;
    std::set<QString> told;                    // copies, or files without a copy, the person was told of
    std::map<QString, QString> standIns;       // damaged file -> the temporary file used instead in this run
    std::unique_ptr<QTemporaryDir> temporary;  // removed when the program ends
    std::function<void(const SettingsDamage&)> listener;
    std::vector<SettingsDamage> waiting;
    int standInCount = 0;
    bool leaveAlone = false;
};
Shared& shared() {
    static Shared s;
    return s;
}

std::unique_ptr<QSettings> openPlain(const QString& file) {
    return file.isEmpty() ? std::make_unique<QSettings>() : std::make_unique<QSettings>(file, QSettings::IniFormat);
}

// Are the settings a text file (an INI file; on Linux also the per-user settings)? Not the registry and not a property list.
bool keptAsText(const QSettings& s) {
#if defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN)
    return s.format() == QSettings::IniFormat || s.format() == QSettings::NativeFormat;
#else
    return s.format() == QSettings::IniFormat;
#endif
}

// Qt tells only the first QSettings that reads a damaged file. Every later one in the program gets the entries Qt kept from
// it and the status NoError. So the lines are looked at here, by Qt's rule: a section has its "]", an entry has its "=".
bool everyLineReads(const QString& fileName) {
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray text = f.readAll();
    if (text.startsWith("\xEF\xBB\xBF")) text.remove(0, 3);
    const auto lines = text.split('\n');
    for (const QByteArray& raw : lines) {
        const QByteArray line = raw.trimmed();
        if (line.isEmpty() || line.startsWith(';')) continue;
        if (!line.contains(line.startsWith('[') ? ']' : '=')) return false;
    }
    return true;
}

std::optional<QByteArray> bytesOf(const QString& file) {
    QFile f(file);
    if (!QFileInfo(file).isFile() || !f.open(QIODevice::ReadOnly)) return std::nullopt;
    const QByteArray b = f.readAll();
    return f.error() == QFileDevice::NoError ? std::optional<QByteArray>(b) : std::nullopt;
}

// A copy "<file>.damaged-1", "-2", ... with exactly these bytes. An earlier copy is never written over; one that already holds
// the same bytes is used. Empty: no copy could be made.
QString copyBeside(const QString& file) {
    const auto bytes = bytesOf(file);
    if (!bytes) return {};
    for (int n = 1; n < 1000; ++n) {
        const QString name = QStringLiteral("%1.damaged-%2").arg(file).arg(n);
        if (QFileInfo::exists(name)) {
            if (bytesOf(name) == bytes) return name;
            continue;
        }
        QFile f(name);
        if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly)) return {};
#ifdef Q_OS_UNIX
        (void)f.setPermissions(QFile::permissions(file));  // no wider than the settings themselves
#endif
        const bool written = f.write(*bytes) == bytes->size() && f.flush();
        f.close();
        if (written && bytesOf(name) == bytes) return name;
        (void)QFile::remove(name);  // the incomplete file made just now
        return {};
    }
    return {};
}

void markEverythingLost(QSettings& s) {
    s.setValue(kModeLostKey, true);
    s.setValue(kUnconfirmedKey, QStringLiteral("requests+tokens+cost+payload+retention"));
}

// The damaged file written anew by Qt with the lines that can be read and the marks. False: the file is still damaged.
bool writeAnew(const QString& file) {
    {
        QSettings s(file, QSettings::IniFormat);
        markEverythingLost(s);
        s.sync();
    }
    if (!everyLineReads(file)) return false;
    const QSettings now(file, QSettings::IniFormat);
    return now.contains(kModeLostKey) && now.contains(kUnconfirmedKey);
}

// The last resort, when not even a temporary file can be made: everything protective is lost, and no write succeeds.
std::unique_ptr<QSettings> strictAndUnwritable(const QString& file) {
    static const QSettings::Format format = QSettings::registerFormat(
        QStringLiteral("mg-lost"),
        [](QIODevice&, QSettings::SettingsMap& map) {
            map.insert(kModeLostKey, true);
            map.insert(kUnconfirmedKey, QStringLiteral("requests+tokens+cost+payload+retention"));
            return true;
        },
        [](QIODevice&, const QSettings::SettingsMap&) { return false; });
    return std::make_unique<QSettings>(file, format);
}

// Used in place of a damaged file that is not written. `s.m` is held.
std::unique_ptr<QSettings> standInFor(Shared& s, const QString& file) {
    if (const auto it = s.standIns.find(file); it != s.standIns.end()) return openPlain(it->second);
    if (!s.temporary) s.temporary = std::make_unique<QTemporaryDir>();
    if (!s.temporary->isValid()) return strictAndUnwritable(file);
    const QString name = s.temporary->filePath(QStringLiteral("settings-%1.ini").arg(++s.standInCount));
    {
        const QSettings damaged(file, QSettings::IniFormat);
        QSettings t(name, QSettings::IniFormat);
        for (const QString& key : damaged.allKeys()) t.setValue(key, damaged.value(key));
        markEverythingLost(t);
        t.sync();
        if (t.status() != QSettings::NoError) return strictAndUnwritable(file);
    }
    s.standIns[file] = name;
    return openPlain(name);
}

// What to tell, once per copy (or per file without one) in a run. `s.m` is held.
std::optional<SettingsDamage> tellOnce(Shared& s, const SettingsDamage& d) {
    if (!s.told.insert(d.copy.isEmpty() ? d.file : d.copy).second) return std::nullopt;
    return d;
}

}  // namespace

QString SettingsDamage::text() const {
    const char* ctx = "SettingsDamage";
    const QString shown = QDir::toNativeSeparators(file);
    if (copy.isEmpty())
        return QCoreApplication::translate(ctx, "The settings file %1 is damaged and could not be copied or written anew, so it is left as it is. "
                                                "Until the program ends, the network mode is Offline, no paid request is sent before you confirm the "
                                                "limits in the Provider studio (Cost and budget), and changed settings are not kept. Free the file or "
                                                "its folder for writing, then start the program again.")
            .arg(shown);
    return QCoreApplication::translate(ctx, "The settings file %1 is damaged. A copy of it is kept as %2, and the file is written anew with what can "
                                            "still be read. Please choose the network mode again (Models > Network mode; it is Offline until then), "
                                            "confirm the request, token and cost limits (Provider studio > Cost and budget; no paid request is sent "
                                            "until then), and check \"Show the payload before sending\" and the transcript retention.")
        .arg(shown, QDir::toNativeSeparators(copy));
}

bool settingsTextDamaged(const QSettings& s) {
    if (!keptAsText(s)) return false;
    const QFileInfo file(s.fileName());
    // A folder, a file that cannot be opened, or a damaged file in place of the settings. No file: nothing was stored.
    return file.exists() && (!file.isFile() || !everyLineReads(s.fileName()));
}

std::optional<SettingsDamage> copyDamagedSettings(const QString& file) {
    const auto plain = openPlain(file);
    if (!settingsTextDamaged(*plain)) return std::nullopt;
    Shared& s = shared();
    const std::lock_guard lock(s.m);
    return tellOnce(s, {plain->fileName(), copyBeside(plain->fileName())});
}

std::unique_ptr<QSettings> openUserSettings(const QString& file) {
    auto plain = openPlain(file);
    if (!settingsTextDamaged(*plain)) return plain;
    const QString name = plain->fileName();
    plain.reset();
    Shared& s = shared();
    std::unique_ptr<QSettings> out;
    std::optional<SettingsDamage> tell;
    std::function<void(const SettingsDamage&)> listener;
    {
        const std::lock_guard lock(s.m);
        if (!settingsTextDamaged(*openPlain(file))) return openPlain(file);  // another thread was here first
        if (s.leaveAlone) return standInFor(s, name);
        if (const auto it = s.standIns.find(name); it != s.standIns.end()) return openPlain(it->second);
        SettingsDamage d{name, copyBeside(name)};
        if (!d.copy.isEmpty() && writeAnew(name)) out = openPlain(file);
        else {
            d.copy.clear();
            out = standInFor(s, name);
        }
        tell = tellOnce(s, d);
        listener = s.listener;
        if (tell && !listener) s.waiting.push_back(*tell);
    }
    if (tell && listener) listener(*tell);
    return out;
}

void setSettingsDamageListener(std::function<void(const SettingsDamage&)> listener) {
    std::vector<SettingsDamage> waiting;
    {
        Shared& s = shared();
        const std::lock_guard lock(s.m);
        s.listener = listener;
        if (listener) waiting.swap(s.waiting);
    }
    for (const auto& d : waiting) listener(d);
}

void setDamagedSettingsLeftAlone(bool leave) {
    Shared& s = shared();
    const std::lock_guard lock(s.m);
    s.leaveAlone = leave;
    s.standIns.clear();
}

}  // namespace mg::qt
