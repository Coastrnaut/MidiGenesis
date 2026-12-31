// docs/lab/macos.md MAC-SEC-001: the macOS Keychain credential store. The policy below is portable (tested everywhere
// with a mock backend); the Security.framework transport exists only in macOS builds, elsewhere the backend answers
// Unavailable. Same key validation and Windows codes as the other stores; every refusal is an error, never a file.
//
// Transport rules (macOS): generic-password items in the default keychain with service "MidiGenesis" (tests use a
// throwaway service), account = target, label = target; never synchronizable. User interaction is turned off around
// every call, so a locked keychain or an item this program may not use without asking is refused at once instead of
// showing a dialog. A key is replaced with SecItemUpdate (added when missing). Local copies of the secret are zeroed;
// the bytes Security.framework returns live in an immutable CFData that is released at once.
#include "midigenesis/qt/credentials.h"

#include <utility>

#include "midigenesis/ai/credential_guard.h"

#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#endif

namespace mg::qt {

namespace {
void wipe(QByteArray& b) {
    if (!b.isEmpty()) b.fill('\0');
    b.clear();
}

std::string unavailableMessage() {
    return "no usable macOS Keychain was found (the default login keychain is missing or not available to this program); the key "
           "was not saved.";
}
std::string lockedMessage(const char* what) {
    return std::string("the macOS Keychain is locked, or it does not let this program use the MidiGenesis key without asking (a key "
                       "saved by another MidiGenesis program or an earlier build); unlock the keychain or save the key again from "
                       "this program, and try again. ") +
           what;
}
std::string detailOf(const SecretReply& r, const QStringList& secrets) {
    return redactSecrets(r.detail.isEmpty() ? QStringLiteral("no detail") : r.detail, secrets).toStdString();
}
}  // namespace

KeychainCredentialStore::KeychainCredentialStore(std::shared_ptr<SecretServiceBackend> backend) : backend_(std::move(backend)) {}

std::optional<QString> KeychainCredentialStore::read(const QString& target) const {
    if (!backend_ || mg::ai::credentialRefusal(target.toStdString())) return std::nullopt;
    SecretReply r = backend_->lookup(target);
    std::optional<QString> out;
    if (r.status == SecretStatus::Ok && !r.secret.isEmpty()) out = QString::fromUtf8(r.secret);
    wipe(r.secret);
    return out;
}

Result<bool> KeychainCredentialStore::holds(const QString& target) const {
    if (mg::ai::credentialRefusal(target.toStdString())) return false;  // MG-4741: as for a read, "nothing stored"
    if (!backend_) return Result<bool>::fail("cred.keychain_unavailable", "the macOS Keychain could not be reached");
    SecretReply r = backend_->lookup(target);
    wipe(r.secret);
    if (r.status == SecretStatus::Ok) return true;
    if (r.status == SecretStatus::NotFound) return false;
    if (r.status == SecretStatus::Unavailable) return Result<bool>::fail("cred.read_failed", "no usable macOS Keychain was found");
    if (r.status == SecretStatus::Locked) return Result<bool>::fail("cred.read_failed", "the macOS Keychain is locked or does not let this program read the key; unlock it");
    return Result<bool>::fail("cred.read_failed", "the macOS Keychain could not say whether a key is stored");
}

Result<bool> KeychainCredentialStore::write(const QString& target, const QString& secret) {
    auto v = validateStoredSecret(target, secret);
    if (!v) return Result<bool>::fail(v.error().code, v.error().message);
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    if (!backend_) return Result<bool>::fail("cred.keychain_unavailable", unavailableMessage());
    QByteArray blob = v.value().toUtf8();
    SecretReply r = backend_->store(target, blob);
    wipe(blob);
    wipe(r.secret);
    switch (r.status) {
        case SecretStatus::Ok: return true;
        case SecretStatus::Locked: return Result<bool>::fail("cred.keychain_locked", lockedMessage("The key was not saved."));
        case SecretStatus::Unavailable:
        case SecretStatus::NotFound: return Result<bool>::fail("cred.keychain_unavailable", unavailableMessage());
        case SecretStatus::Failed: break;
    }
    return Result<bool>::fail("cred.write_failed", "the macOS Keychain refused to store the key (" + detailOf(r, {v.value()}) + ")");
}

Result<bool> KeychainCredentialStore::remove(const QString& target) {
    if (const auto refused = mg::ai::credentialRefusal(target.toStdString())) return *refused;
    if (!backend_) return false;
    SecretReply r = backend_->clear(target);
    wipe(r.secret);
    switch (r.status) {
        case SecretStatus::Ok: return true;
        case SecretStatus::NotFound:
        case SecretStatus::Unavailable: return false;
        case SecretStatus::Locked: return Result<bool>::fail("cred.keychain_locked", lockedMessage("Nothing was deleted."));
        case SecretStatus::Failed: break;
    }
    return Result<bool>::fail("cred.delete_failed", "the macOS Keychain could not delete the key (" + detailOf(r, {}) + ")");
}

#if defined(__APPLE__)

namespace {
// SecKeychainSetUserInteractionAllowed is deprecated but is the only switch that makes the file-based login keychain
// refuse instead of prompting (kSecUseAuthenticationUIFail covers only data-protection items).
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
class NoInteraction {
public:
    NoInteraction() {
        Boolean allowed = true;
        if (SecKeychainGetUserInteractionAllowed(&allowed) == errSecSuccess) saved_ = allowed;
        SecKeychainSetUserInteractionAllowed(false);
    }
    ~NoInteraction() { SecKeychainSetUserInteractionAllowed(saved_); }
    NoInteraction(const NoInteraction&) = delete;
    NoInteraction& operator=(const NoInteraction&) = delete;

private:
    Boolean saved_ = true;
};
#pragma clang diagnostic pop

template <class T>
struct CfRef {
    T ref = nullptr;
    explicit CfRef(T r = nullptr) : ref(r) {}
    ~CfRef() {
        if (ref) CFRelease(ref);
    }
    CfRef(const CfRef&) = delete;
    CfRef& operator=(const CfRef&) = delete;
};

CFStringRef cfString(const QString& s) {
    const QByteArray u = s.toUtf8();
    return CFStringCreateWithBytes(nullptr, reinterpret_cast<const UInt8*>(u.constData()), u.size(), kCFStringEncodingUTF8, false);
}

SecretReply replyOf(OSStatus st) {
    SecretReply r;
    switch (st) {
        case errSecSuccess: r.status = SecretStatus::Ok; return r;
        case errSecItemNotFound: r.status = SecretStatus::NotFound; return r;
        case errSecInteractionNotAllowed:  // locked keychain with interaction off
        case errSecAuthFailed:             // the item's access list does not include this program
        case errSecInvalidOwnerEdit: r.status = SecretStatus::Locked; break;
        case errSecNotAvailable:
        case errSecNoSuchKeychain:
        case errSecNoDefaultKeychain:
        case errSecMissingEntitlement: r.status = SecretStatus::Unavailable; break;
        default: r.status = SecretStatus::Failed; break;
    }
    CfRef<CFStringRef> text(SecCopyErrorMessageString(st, nullptr));
    QString msg;
    if (text.ref) {
        const CFIndex n = CFStringGetMaximumSizeForEncoding(CFStringGetLength(text.ref), kCFStringEncodingUTF8) + 1;
        QByteArray buf(int(n), '\0');
        if (CFStringGetCString(text.ref, buf.data(), n, kCFStringEncodingUTF8)) msg = QString::fromUtf8(buf.constData());
    }
    r.detail = QStringLiteral("OSStatus %1%2").arg(int(st)).arg(msg.isEmpty() ? QString() : ": " + msg);
    return r;
}

class KeychainBackend final : public SecretServiceBackend {
public:
    explicit KeychainBackend(QString service) : service_(std::move(service)) {}

    SecretReply lookup(const QString& target) override {
        NoInteraction quiet;
        CfRef<CFMutableDictionaryRef> q(query(target));
        CFDictionarySetValue(q.ref, kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue(q.ref, kSecMatchLimit, kSecMatchLimitOne);
        CFTypeRef out = nullptr;
        const OSStatus st = SecItemCopyMatching(q.ref, &out);
        CfRef<CFTypeRef> data(out);
        SecretReply r = replyOf(st);
        if (st == errSecSuccess && data.ref && CFGetTypeID(data.ref) == CFDataGetTypeID()) {
            const auto d = static_cast<CFDataRef>(data.ref);
            r.secret = QByteArray(reinterpret_cast<const char*>(CFDataGetBytePtr(d)), int(CFDataGetLength(d)));
        }
        return r;
    }

    SecretReply store(const QString& target, const QByteArray& secret) override {
        NoInteraction quiet;
        // The CFData borrows the caller's buffer (no copy), which the store policy zeroes afterwards.
        CfRef<CFDataRef> value(CFDataCreateWithBytesNoCopy(nullptr, reinterpret_cast<const UInt8*>(secret.constData()), secret.size(),
                                                           kCFAllocatorNull));
        CfRef<CFMutableDictionaryRef> q(query(target));
        CfRef<CFMutableDictionaryRef> change(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
        CFDictionarySetValue(change.ref, kSecValueData, value.ref);
        OSStatus st = SecItemUpdate(q.ref, change.ref);
        if (st == errSecItemNotFound) {
            CfRef<CFStringRef> label(cfString(target));
            CfRef<CFStringRef> description(cfString(QStringLiteral("MidiGenesis API key")));
            CFDictionarySetValue(q.ref, kSecValueData, value.ref);
            CFDictionarySetValue(q.ref, kSecAttrLabel, label.ref);
            CFDictionarySetValue(q.ref, kSecAttrDescription, description.ref);
            st = SecItemAdd(q.ref, nullptr);
        }
        return replyOf(st);
    }

    SecretReply clear(const QString& target) override {
        NoInteraction quiet;
        CfRef<CFMutableDictionaryRef> q(query(target));
        return replyOf(SecItemDelete(q.ref));
    }

private:
    // {class: generic password, service, account: target, never synchronizable}
    CFMutableDictionaryRef query(const QString& target) const {
        CFMutableDictionaryRef q = CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CfRef<CFStringRef> service(cfString(service_));
        CfRef<CFStringRef> account(cfString(target));
        CFDictionarySetValue(q, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(q, kSecAttrService, service.ref);
        CFDictionarySetValue(q, kSecAttrAccount, account.ref);
        CFDictionarySetValue(q, kSecAttrSynchronizable, kCFBooleanFalse);
        return q;
    }

    QString service_;
};
}  // namespace

std::shared_ptr<SecretServiceBackend> makeKeychainBackend(const QString& service) { return std::make_shared<KeychainBackend>(service); }

#else

namespace {
class UnavailableKeychain final : public SecretServiceBackend {
public:
    SecretReply lookup(const QString&) override { return unavailable(); }
    SecretReply store(const QString&, const QByteArray&) override { return unavailable(); }
    SecretReply clear(const QString&) override { return unavailable(); }

private:
    static SecretReply unavailable() {
        SecretReply r;
        r.status = SecretStatus::Unavailable;
        r.detail = QStringLiteral("no macOS Keychain in this build");
        return r;
    }
};
}  // namespace

std::shared_ptr<SecretServiceBackend> makeKeychainBackend(const QString&) { return std::make_shared<UnavailableKeychain>(); }

#endif

}  // namespace mg::qt
