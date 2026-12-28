// MG-5234: a stand-in person for the tests of the studio's own profile: settings, recent songs, consent record, name
// list, app data and documents in a temporary folder, and a key store that counts. The real person's places are never used.
#pragma once

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QSettings>
#include <QTemporaryDir>
#include <memory>

#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/studio_profile.h"

namespace mgtest {

inline const QString kInventedKey = QStringLiteral("sk-ant-api03-FAKE-invented-0123456789abcdefghijklmnop");

// Holds a key under every name and counts each question.
class CountingKeyStore final : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { ++calls; return kInventedKey; }
    mg::Result<bool> write(const QString&, const QString&) override { ++calls; return true; }
    mg::Result<bool> remove(const QString&) override { ++calls; return true; }
    QString backendName() const override { return QStringLiteral("the stand-in person's key store"); }
    mutable int calls = 0;
};

inline void writeFile(const QString& path, const QByteArray& bytes) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write(bytes);
}

// Every folder and file below a folder: name, size, time of the last change and SHA-256.
inline QMap<QString, QString> contents(const QString& folder) {
    QMap<QString, QString> out;
    QDirIterator it(folder, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString name = QDir(folder).relativeFilePath(info.filePath());
        if (info.isDir()) {
            out[name] = QStringLiteral("folder");
            continue;
        }
        QFile f(info.filePath());
        QCryptographicHash hash(QCryptographicHash::Sha256);
        const bool read = f.open(QIODevice::ReadOnly) && hash.addData(&f);
        out[name] = QStringLiteral("%1 bytes, %2, %3").arg(info.size()).arg(info.lastModified().toString(Qt::ISODateWithMs),
                                                                             read ? QString::fromLatin1(hash.result().toHex()) : QStringLiteral("not readable"));
    }
    return out;
}

// What differs between two such lists, one line for each file; empty when nothing does.
inline QString differences(const QMap<QString, QString>& before, const QMap<QString, QString>& after) {
    QStringList out;
    for (auto it = before.begin(); it != before.end(); ++it)
        if (!after.contains(it.key())) out << "gone: " + it.key();
        else if (after[it.key()] != it.value()) out << "changed: " + it.key() + ": " + it.value() + " -> " + after[it.key()];
    for (auto it = after.begin(); it != after.end(); ++it)
        if (!before.contains(it.key())) out << "new: " + it.key();
    return out.join('\n');
}

class StandInPerson {
public:
    StandInPerson() {
        const QFileInfo own(QSettings().fileName());  // <root>/<organisation>/<application>.ini, set by mg_test_main.h
        settingsBefore_ = QFileInfo(own.absolutePath()).absolutePath();
        for (const char* name : {"APPDATA", "LOCALAPPDATA", "MIDIGENESIS_CONSENT_STORE", "MIDIGENESIS_NAME_LIST"}) environment_[name] = qgetenv(name);
        for (const char* name : {"roaming/MidiGenesis/MidiGenesis Studio", "local/MidiGenesis/MidiGenesis Studio", "documents", "settings"}) QDir(root()).mkpath(name);
        qputenv("APPDATA", at("roaming").toUtf8());
        qputenv("LOCALAPPDATA", at("local").toUtf8());
        qputenv("MIDIGENESIS_CONSENT_STORE", at("roaming/MidiGenesis/consent-store.json").toUtf8());
        qputenv("MIDIGENESIS_NAME_LIST", at("roaming/MidiGenesis/name-list.txt").toUtf8());
        writeFile(at("roaming/MidiGenesis/name-list.txt"), "A Name Of The Stand-In\n");
        settingsHere();
        foldersBefore_ = mg::qt::setPersonFoldersForTests(mg::qt::PersonFolders{at("roaming/MidiGenesis/MidiGenesis Studio"), at("local/MidiGenesis/MidiGenesis Studio"), at("documents")});
        mg::qt::setPlatformCredentialStoreForTests([k = keys] { return k; });
    }
    ~StandInPerson() {
        mg::qt::clearStudioProfileForTests();
        mg::qt::setPersonFoldersForTests(foldersBefore_);
        mg::qt::setPlatformCredentialStoreForTests({});
        for (auto it = environment_.begin(); it != environment_.end(); ++it)
            if (it.value().isNull()) qunsetenv(it.key().constData());
            else qputenv(it.key().constData(), it.value());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settingsBefore_);
    }
    StandInPerson(const StandInPerson&) = delete;
    StandInPerson& operator=(const StandInPerson&) = delete;

    // The settings of the person again, after a start with a profile moved them.
    void settingsHere() const {
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, at("settings"));
        QSettings::setPath(QSettings::IniFormat, QSettings::SystemScope, at("system-settings"));
    }
    QString root() const { return dir_.path(); }
    QString at(const QString& name) const { return QDir(root()).filePath(name); }

    std::shared_ptr<CountingKeyStore> keys = std::make_shared<CountingKeyStore>();

private:
    QTemporaryDir dir_;
    QString settingsBefore_;
    std::optional<mg::qt::PersonFolders> foldersBefore_;
    QMap<QByteArray, QByteArray> environment_;
};

}  // namespace mgtest
