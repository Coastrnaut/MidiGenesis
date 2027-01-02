// MG-4379: the one place where the studio opens the person's settings (see usersettings.h).
#include "midigenesis/qt/usersettings.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QTemporaryDir>
#include <algorithm>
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
    std::set<QString> strict;                  // names of settings of the last resort: everything in them is lost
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

const QStringList& recordNames() {
    static const QStringList names{kStoredMode, kStoredLimits, kStoredPayload, kStoredBackup, kStoredSessionKey};
    return names;
}
QString recordFile(const QSettings& s) { return s.fileName() + QStringLiteral(".stored"); }
constexpr const char* kEverythingLost = "requests+tokens+cost+payload+retention+backup";

bool lastResort(const QSettings& s) {
    Shared& all = shared();
    const std::lock_guard lock(all.m);
    return all.strict.count(s.fileName()) > 0;
}

// Qt tells only the first QSettings that reads a damaged file. Every later one in the program gets the entries Qt kept from
// it and the status NoError. So the lines are looked at here, by Qt's rule: a section has its "]", an entry has its "=".
// Qt ends every line and writes a zero byte as text, so a last line without an end or a zero byte means that the rest is gone.
bool everyLineReads(const QString& fileName) {
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray text = f.readAll();
    if (text.startsWith("\xEF\xBB\xBF")) text.remove(0, 3);
    if (text.contains('\0') || (!text.isEmpty() && !text.endsWith('\n') && !text.endsWith('\r'))) return false;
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
    s.setValue(kUnconfirmedKey, QString::fromLatin1(kEverythingLost));
    s.setValue(kBatchNotesLostKey, true);
}

// The damaged file written anew by Qt with the lines that can be read and the marks. `untold`: the copy the person was not told
// of yet. False: the file is still damaged.
bool writeAnew(const QString& file, const QString& untold) {
    {
        QSettings s(file, QSettings::IniFormat);
        markEverythingLost(s);
        if (!untold.isEmpty()) s.setValue(kUntoldCopyKey, untold);
        s.sync();
    }
    if (!everyLineReads(file)) return false;
    const QSettings now(file, QSettings::IniFormat);
    return now.contains(kModeLostKey) && now.contains(kUnconfirmedKey);
}

// The last resort, when not even a temporary file can be made: settings under a name that no file has and that cannot be
// written. The loaders take everything protective in them for lost, because settingsTextDamaged knows the name; what is in the
// settings themselves is no help, for Qt shares the entries of one path between all formats. `s.m` is held.
std::unique_ptr<QSettings> strictAndUnwritable(Shared& s, const QString& file) {
    static const QSettings::Format format = QSettings::registerFormat(
        QStringLiteral("mg-lost"), [](QIODevice&, QSettings::SettingsMap&) { return true; },
        [](QIODevice&, const QSettings::SettingsMap&) { return false; });
    auto out = std::make_unique<QSettings>(file + QStringLiteral(".not-kept"), format);
    s.strict.insert(out->fileName());
    return out;
}

// Used in place of a damaged file that is not written. `s.m` is held.
std::unique_ptr<QSettings> standInFor(Shared& s, const QString& file) {
    if (const auto it = s.standIns.find(file); it != s.standIns.end()) return openPlain(it->second);
    if (!s.temporary) s.temporary = std::make_unique<QTemporaryDir>();
    if (!s.temporary->isValid()) return strictAndUnwritable(s, file);
    const QString name = s.temporary->filePath(QStringLiteral("settings-%1.ini").arg(++s.standInCount));
    {
        const QSettings damaged(file, QSettings::IniFormat);
        QSettings t(name, QSettings::IniFormat);
        for (const QString& key : damaged.allKeys()) t.setValue(key, damaged.value(key));
        markEverythingLost(t);
        t.sync();
        if (t.status() != QSettings::NoError) return strictAndUnwritable(s, file);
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
    const QString what = earlier ? QCoreApplication::translate(ctx, "The settings file %1 was damaged when the studio was last closed. A copy of the "
                                                                    "damaged file is kept as %2, and the file was written anew with what could still be read.")
                                 : QCoreApplication::translate(ctx, "The settings file %1 is damaged. A copy of it is kept as %2, and the file is written "
                                                                    "anew with what can still be read.");
    return what.arg(shown, QDir::toNativeSeparators(copy)) + QLatin1Char(' ') +
           QCoreApplication::translate(ctx, "Please choose the network mode again (Models > Network mode; it is Offline until then), "
                                            "confirm the request, token and cost limits (Provider studio > Cost and budget; no paid request is sent "
                                            "until then), and check \"Show the payload before sending\" and the transcript retention.");
}

QString damagedFileBehind(const QSettings& s) {
    Shared& all = shared();
    const std::lock_guard lock(all.m);
    for (const auto& [file, temporary] : all.standIns)
        if (QFileInfo(temporary) == QFileInfo(s.fileName())) return file;
    return {};
}

bool settingsTextDamaged(const QSettings& s) {
    if (!keptAsText(s)) return lastResort(s);
    const QFileInfo file(s.fileName());
    // A folder, a file that cannot be opened, or a damaged file in place of the settings. No file: nothing was stored.
    return file.exists() && (!file.isFile() || !everyLineReads(s.fileName()));
}

bool settingsForThisRunOnly(const QSettings& s) {
    Shared& all = shared();
    const std::lock_guard lock(all.m);
    return all.strict.count(s.fileName()) > 0 ||
           std::any_of(all.standIns.begin(), all.standIns.end(), [&s](const auto& i) { return QFileInfo(i.second) == QFileInfo(s.fileName()); });
}

QStringList storedRecord(const QSettings& s) {
    if (!keptAsText(s)) return s.value(kStoredRecordKey).toString().split('+', Qt::SkipEmptyParts);
    const QFileInfo file(recordFile(s));
    if (!file.exists()) return {};
    const QByteArray text = bytesOf(file.filePath()).value_or(QByteArray());
    QStringList names = QString::fromLatin1(text.chopped(std::min<qsizetype>(1, text.size()))).split('+');
    bool reads = text.endsWith('\n');
    for (const QString& n : names) reads = reads && recordNames().contains(n);
    return reads ? names : recordNames();
}

QString storedRecordPlace(const QSettings& s) { return keptAsText(s) ? recordFile(s) : s.fileName(); }

void setStoredRecord(QSettings& s, const QStringList& names) {
    if (lastResort(s)) return;
    QStringList sorted;
    for (const QString& n : recordNames())
        if (names.contains(n)) sorted << n;
    if (!keptAsText(s)) {
        if (sorted.isEmpty()) s.remove(kStoredRecordKey);
        else s.setValue(kStoredRecordKey, sorted.join('+'));
        return;
    }
    const QString name = recordFile(s);
    if (sorted.isEmpty()) {
        (void)QFile::remove(name);
        return;
    }
    (void)QDir().mkpath(QFileInfo(name).absolutePath());
    QSaveFile f(name);  // replaced in one step. When it cannot be written, the marks in the settings still tell most losses.
    if (f.open(QIODevice::WriteOnly) && f.write((sorted.join('+') + QLatin1Char('\n')).toLatin1()) > 0) (void)f.commit();
}

bool settingsLeftAlone() {
    Shared& all = shared();
    const std::lock_guard lock(all.m);
    return all.leaveAlone;
}

void recordStored(QSettings& s, const QStringList& names) {
    if (settingsLeftAlone()) return;
    const QStringList before = storedRecord(s);
    QStringList all = before;
    for (const QString& n : names)
        if (!all.contains(n)) all << n;
    if (all != before) setStoredRecord(s, all);
}

bool backupSettingsLost(const QSettings& s) {
    if (s.status() != QSettings::NoError || settingsTextDamaged(s)) return true;
    if (s.value(kUnconfirmedKey).toString().split('+').contains(kStoredBackup)) return true;
    if (!storedRecord(s).contains(kStoredBackup)) return false;
    const QStringList keys = s.allKeys();
    return std::none_of(keys.begin(), keys.end(), [](const QString& k) { return k.startsWith("backup/"); });
}

std::optional<SettingsDamage> copyDamagedSettings(const QString& file) {
    const auto plain = openPlain(file);
    if (!settingsTextDamaged(*plain)) {
        const QString copy = plain->value(kUntoldCopyKey).toString();
        if (copy.isEmpty()) return std::nullopt;
        return SettingsDamage{plain->fileName(), copy, true};
    }
    Shared& s = shared();
    const std::lock_guard lock(s.m);
    return tellOnce(s, {plain->fileName(), copyBeside(plain->fileName())});
}

void settingsDamageShown(const SettingsDamage& d) {
    if (d.copy.isEmpty()) return;  // nothing was stored: the damaged file itself tells the next start
    QSettings s(d.file, QSettings::IniFormat);
    if (settingsTextDamaged(s) || s.value(kUntoldCopyKey).toString() != d.copy) return;
    s.remove(kUntoldCopyKey);
    s.sync();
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
        if (!d.copy.isEmpty() && writeAnew(name, s.told.count(d.copy) ? QString() : d.copy)) out = openPlain(file);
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
    s.strict.clear();
    s.temporary.reset();
}

}  // namespace mg::qt
