#pragma once
// MG-4741: stand-ins for the operating system's side of the three platform credential stores. They count every call and
// keep values in memory, so a test (or a planted fault) can never reach a real stored key.
#include <QString>
#include <map>
#include <memory>

#include "midigenesis/qt/credentials.h"

namespace mgtest {

class CountingWindowsApi : public mg::qt::WindowsCredentialApi {
public:
    std::map<QString, QString> items;
    int reads = 0, writes = 0, removes = 0;
    int calls() const { return reads + writes + removes; }
    std::optional<QString> read(const QString& target) override {
        ++reads;
        const auto it = items.find(target);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    unsigned long write(const QString& target, const QString& key) override {
        ++writes;
        items[target] = key;
        return 0;
    }
    unsigned long remove(const QString& target) override {
        ++removes;
        return items.erase(target) ? 0 : 1168;  // ERROR_NOT_FOUND
    }
};

// The Keychain and Secret Service side.
class CountingKeyring : public mg::qt::SecretServiceBackend {
public:
    std::map<QString, QByteArray> items;
    int reads = 0, writes = 0, removes = 0;
    int calls() const { return reads + writes + removes; }
    mg::qt::SecretReply lookup(const QString& target) override {
        ++reads;
        const auto it = items.find(target);
        if (it == items.end()) return {mg::qt::SecretStatus::NotFound, {}, {}};
        return {mg::qt::SecretStatus::Ok, QByteArray(it->second.constData(), it->second.size()), {}};
    }
    mg::qt::SecretReply store(const QString& target, const QByteArray& secret) override {
        ++writes;
        items[target] = QByteArray(secret.constData(), secret.size());
        return {mg::qt::SecretStatus::Ok, {}, {}};
    }
    mg::qt::SecretReply clear(const QString& target) override {
        ++removes;
        return {items.erase(target) ? mg::qt::SecretStatus::Ok : mg::qt::SecretStatus::NotFound, {}, {}};
    }
};

}  // namespace mgtest
