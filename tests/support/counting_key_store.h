// The key store of the real_validation tests (MG-4538): empty, in memory, counts what is read. The machine's own is never opened.
#pragma once

#include <optional>

#include "midigenesis/qt/credentials.h"

namespace mgtest {

class CountingStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override {
        ++reads;
        return std::nullopt;
    }
    mg::Result<bool> write(const QString&, const QString&) override { return mg::Result<bool>::fail("cred.disabled", "test store"); }
    mg::Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "counting (test)"; }
    mutable int reads = 0;
};

}  // namespace mgtest
