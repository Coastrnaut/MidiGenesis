// MG-169/MG-172 amendment: key-file access and the account-aware credential source. No network objects here.
#include "midigenesis/qt/keyfile.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/record_append.h"

namespace mg::qt {

Result<mg::ai::KeyFileParse> loadKeyFile(const QString& path) {
    using R = Result<mg::ai::KeyFileParse>;
    if (path.trimmed().isEmpty()) return R::fail("keyfile.path_empty", "no key file is configured");
    const QFileInfo info(path.trimmed());
    if (!info.exists() || !info.isFile()) return R::fail("keyfile.not_found", "the key file does not exist");
    if (info.size() > static_cast<qint64>(mg::ai::kMaxKeyFileBytes)) return R::fail("keyfile.too_large", "the key file is larger than 64 KiB");
    QFile f(info.absoluteFilePath());
    if (!f.open(QIODevice::ReadOnly)) return R::fail("keyfile.unreadable", "the key file could not be read");
    QByteArray bytes = f.read(static_cast<qint64>(mg::ai::kMaxKeyFileBytes) + 1);
    auto parsed = mg::ai::parseKeyFile(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    bytes.fill('\0');
    return parsed;
}

Result<bool> saveKeyFileAccount(const QString& path, const QString& email, const QString& key) {
    if (path.trimmed().isEmpty()) return Result<bool>::fail("keyfile.path_empty", "choose a key file first");
    const QString p = QFileInfo(path.trimmed()).absoluteFilePath();
    // MG-4916: read, change and replace in one turn, so that two windows never save over each other's account.
    platform::NamedProcessLock turn(recordLockName(pathFromUtf8(p.toStdString())));
    if (!waitForLock(turn, kWindowRecordWait))
        return Result<bool>::fail("keyfile.busy", turn.createFailed() ? "the key file could not be locked on this computer; the file is unchanged"
                                                                      : "another program is using the key file; the file is unchanged. Enter the key again and save");
    QByteArray existing;
    if (QFileInfo::exists(p)) {
        QFile f(p);
        if (!f.open(QIODevice::ReadOnly)) return Result<bool>::fail("keyfile.unreadable", "the key file could not be read");
        if (f.size() > static_cast<qint64>(mg::ai::kMaxKeyFileBytes)) return Result<bool>::fail("keyfile.too_large", "the key file is larger than 64 KiB");
        existing = f.readAll();
    }
    const std::string k = key.toStdString();
    auto text = mg::ai::upsertKeyFileAccount(std::string_view(existing.constData(), static_cast<std::size_t>(existing.size())), email.toStdString(), k);
    existing.fill('\0');
    if (!text) return Result<bool>::fail(text.error().code, text.error().message);
    QSaveFile out(p);
    if (!out.open(QIODevice::WriteOnly)) return Result<bool>::fail("keyfile.write_failed", "the key file could not be written");
    out.write(text.value().data(), static_cast<qint64>(text.value().size()));
    mg::ai::wipeString(text.value());
    if (!out.commit()) return Result<bool>::fail("keyfile.write_failed", "the key file could not be written");
    return true;
}

CredentialSource makeAccountCredentialSource(std::shared_ptr<mg::ai::AccountPool> pool, std::shared_ptr<CredentialStore> store, CredentialPolicy policy) {
    CredentialSource fallback = makeCredentialSource(std::move(store), std::move(policy));
    return [pool, fallback]() -> std::optional<QString> {
        if (pool) {
            if (auto k = pool->activeKey()) return QString::fromStdString(*k);
            if (pool->exhausted()) return std::nullopt;  // never a silent switch to another key source
        }
        return fallback ? fallback() : std::nullopt;
    };
}

}  // namespace mg::qt
