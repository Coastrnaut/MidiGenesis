// MG-4741: which stored keys a test run may use (see the header).
#include "midigenesis/ai/credential_guard.h"

#include <algorithm>
#include <utility>

#include "midigenesis/ai/live_call_guard.h"

namespace mg::ai {

bool isTestCredentialTarget(std::string_view target) {
    return target.size() > kTestCredentialPrefix.size() && target.substr(0, kTestCredentialPrefix.size()) == kTestCredentialPrefix;
}

std::optional<Error> credentialRefusal(std::string_view target) {
    if (!noLiveCalls() || isTestCredentialTarget(target)) return std::nullopt;
    return Error{kCredentialRefusedCode, "MG_NO_LIVE_CALLS=1 is set: this run may use only test keys (names below " + std::string(kTestCredentialPrefix) +
                                             "); the stored key was not read or changed"};
}

bool defaultKeyRingRecordAllowed(std::string_view targetPrefix) { return !credentialRefusal(targetPrefix); }

namespace {

class GuardedKeyVault final : public KeyVault {
public:
    GuardedKeyVault(std::shared_ptr<KeyVault> inner, std::string prefix) : inner_(std::move(inner)), prefix_(std::move(prefix)) {}

    Status put(const std::string& label, const std::string& secret) override {
        if (const auto refused = credentialRefusal(prefix_ + label)) {
            if (auto s = validateKeyLabel(label); !s.ok()) return s;
            auto key = validateKeySecret(secret);
            if (!key.ok()) return key.error();
            std::fill(key.value().begin(), key.value().end(), '\0');
            return *refused;
        }
        return inner_->put(label, secret);
    }
    Result<bool> remove(const std::string& label) override {
        if (const auto refused = credentialRefusal(prefix_ + label)) {
            if (auto s = validateKeyLabel(label); !s.ok()) return s.error();
            return *refused;
        }
        return inner_->remove(label);
    }
    bool has(const std::string& label) const override { return !credentialRefusal(prefix_ + label) && inner_->has(label); }
    // MG-4683: the store's own answer, so a damaged value or a store that can't be asked is not taken for a free label.
    Result<bool> stored(const std::string& label) const override {
        if (credentialRefusal(prefix_ + label)) {
            if (auto s = validateKeyLabel(label); !s.ok()) return s.error();
            return false;
        }
        return inner_->stored(label);
    }
    bool holdsSecret(const std::string& label, const std::string& secret) const override {
        return !credentialRefusal(prefix_ + label) && inner_->holdsSecret(label, secret);
    }
    // MG-4683: a refused store is not compared; "no key can be read" is what removal treats as "cannot say".
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        if (credentialRefusal(prefix_ + label)) return std::nullopt;
        return inner_->holdsMarked(label, mark);
    }

private:
    std::shared_ptr<KeyVault> inner_;
    std::string prefix_;
};

}  // namespace

std::shared_ptr<KeyVault> guardedKeyVault(std::shared_ptr<KeyVault> inner, std::string targetPrefix) {
    return std::make_shared<GuardedKeyVault>(std::move(inner), std::move(targetPrefix));
}

}  // namespace mg::ai
