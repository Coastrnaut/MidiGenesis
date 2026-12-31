// midigenesis_ws studio ... (MG-662, R6-061): the persistent host of the Qt-free studio command family. The command
// table, envelope and exit codes live in mg_studio_cli (src/cli/studio/studio_core.*); this file only injects the persistent
// SQLite store:
//   read commands   the database opened read-only, without the project lock (never migrates, never writes)
//   write commands  the project lock (refused with ws.cli.in_use while another session holds it) and the health guard
//   --dry-run       a byte copy of the committed database (and its write-ahead journal) in a scratch folder under the
//                   system temp directory, opened there and deleted afterwards; SQLite never opens the project itself,
//                   so every project file keeps its bytes (refused with ws.cli.in_use while a writer holds the lock)
// MG-872: the key ring of `studio keys ...`: a Win32 Credential Manager vault (same targets, blob and persistence as the
// studio's MG-871 CredentialKeyVault, written while this target could not link the Qt support library), the studio's
// machine-wide key-ring ledger and a clipboard reader that opens no window.
// MG-1196 T011 (owner decision, option A): `studio critique s5a` reaches local:qwen through the Qt support library's
// guarded OpenAI-compatible client (Host::localModel below), in local-only network mode: loopback hosts only, every
// resolved address checked before any connection, redirects refused, one request, no retry, no other provider. Nothing
// else in this host uses the network. No GUI.
#include "studio_host.h"
#include "write_guard.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <random>
#include <cstdlib>
#include <cwchar>
#include <sstream>
#include <string_view>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif
#if defined(__APPLE__)
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#endif

#include <QSettings>

#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/fs.h"
#ifndef _WIN32
#include <dlfcn.h>
#endif
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

namespace mg::wscli {

namespace fs = std::filesystem;
using namespace mg::ws;

namespace {

const char* kStudioAppVersion = "midigenesis_ws " MIDIGENESIS_VERSION;

std::string dbPathOf(const std::string& dir) { return pathToUtf8(pathFromUtf8(dir) / kDatabaseFileName); }

Status checkProjectDir(const std::string& dir) {
    std::error_code ec;
    const fs::path p = pathFromUtf8(dir);
    if (!fs::is_directory(p, ec)) return Status::fail("ws.cli.not_found", "'" + dir + "' is not a directory; pass a song workspace directory");
    if (!fs::is_regular_file(p / kDatabaseFileName, ec))
        return Status::fail("ws.cli.not_workspace", "'" + dir + "' holds no song workspace; nothing was created");
    if (auto song = requireSong(dir); !song.ok()) return Status::fail("ws.cli.not_workspace", song.error().message);  // MG-4856: empty or unfinished
    return okStatus();
}

Result<std::unique_ptr<SqliteWorkspaceStore>> openReadOnlyStore(const std::string& dbPath) {
    SqliteOptions o;
    o.readOnly = true;
    return SqliteWorkspaceStore::open(dbPath, o);
}

struct ScratchDir {
    fs::path path;
    ~ScratchDir() {
        std::error_code ec;
        if (!path.empty()) fs::remove_all(path, ec);
    }
};

struct DryHold {
    ScratchDir scratch;  // declared first: removed after the store is closed
    std::unique_ptr<SqliteWorkspaceStore> store;
};

struct WriteHold {
    OpenedWorkspace opened;  // store closes before the lock is released (member order: guard first, then opened)
    std::unique_ptr<HealthGuardedStore> guard;
    ~WriteHold() { guard.reset(); }
};

std::optional<std::uint64_t> freeBytesAt(const std::string& dir) {
    std::error_code ec;
    const auto info = fs::space(pathFromUtf8(dir), ec);
    if (ec) return std::nullopt;
    return static_cast<std::uint64_t>(info.available);
}

// What a studio dry run and (MG-4961) an export of an older song work on. `what` names the caller in the refusals.
Result<std::shared_ptr<DryHold>> openScratchCopy(const std::string& dir, const std::string& what) {
    using R = Result<std::shared_ptr<DryHold>>;
    const std::string scratch = what == "dry run" ? "dry-run" : what;
    // A byte copy of the committed files (database and write-ahead journal, never the shared-memory index) into a
    // scratch folder: the project is never opened by SQLite, so no project file changes. The copy is consistent
    // only while no writer runs, so the lock is probed before and after copying; a held lock refuses the dry run
    // with ws.cli.in_use (exit 7), as the real write would be refused.
    auto refuseHeld = [&]() -> std::optional<Error> {
        auto probe = probeLock(dir);
        if (!probe.ok()) return probe.error();
        if (probe->held)
            return Error{"ws.cli.in_use", "the workspace is open in another session; the " + what + " needs a quiet copy and nothing was changed"};
        return std::nullopt;
    };
    if (auto held = refuseHeld()) return *held;
    auto dry = std::make_shared<DryHold>();
    std::random_device rd;
    std::ostringstream name;
    name << "mg-studio-dry-" << std::hex << rd() << rd();
    std::error_code ec;
    // Through the platform seam: POSIX resolves the temp folder (the store refuses to follow a symlinked folder; macOS
    // /var -> /private/var, docs/lab/macos.md MAC-RUN-006); Windows keeps the path as given.
    dry->scratch.path = mg::platform::noFollowTempDirectory(ec) / name.str();
    if (ec || !fs::create_directories(dry->scratch.path, ec))
        return R::fail("studio.io.scratch", "cannot create the " + scratch + " scratch folder in the temp directory; nothing was changed");
    const fs::path db = pathFromUtf8(dir) / kDatabaseFileName;
    const fs::path copy = dry->scratch.path / kDatabaseFileName;
    fs::copy_file(db, copy, ec);
    if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace for the " + what + ": " + ec.message() + "; nothing was changed");
    fs::permissions(copy, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::add, ec);  // a write-protected song stays readable
    fs::path wal = db;
    wal += "-wal";
    if (fs::exists(wal, ec)) {
        fs::path walCopy = copy;
        walCopy += "-wal";
        fs::copy_file(wal, walCopy, ec);
        if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace journal for the " + what + "; nothing was changed");
    }
    if (auto held = refuseHeld()) return *held;
    SqliteOptions options;
    options.safetyCopy = false;  // MG-4961
    auto rw = SqliteWorkspaceStore::open(pathToUtf8(copy), options);
    if (!rw.ok()) return rw.error();
    dry->store = std::move(rw).take();
    return dry;
}

Result<studio::ProjectAccess> openStudioProject(const std::string& dir, bool write, bool dryRun) {
    using R = Result<studio::ProjectAccess>;
    if (auto s = checkProjectDir(dir); !s.ok()) return s.error();
    studio::ProjectAccess access;
    if (dryRun) {
        auto dry = openScratchCopy(dir, "dry run");
        if (!dry.ok()) return dry.error();
        access.store = std::shared_ptr<WorkspaceStore>(dry.value(), dry.value()->store.get());
        access.hold = dry.value();
        return access;
    }
    if (!write) {
        auto ro = openReadOnlyStore(dbPathOf(dir));
        if (!ro.ok()) {
            Error e = ro.error();
            e.message += " (opened read-only without the project lock; nothing was changed)";
            if (e.code == "ws.store.read_only")  // MG-4748: the song has an older format, which only a writing open upgrades
                e.message += ". To use this older song, copy its folder and run midigenesis_ws backup on the copy: that upgrades the copy, "
                             "and the original stays as it is. Then use the copy.";
            return e;
        }
        access.store = std::shared_ptr<WorkspaceStore>(std::move(ro).take());
        return access;
    }
    auto opened = openExistingWorkspaceDirectory(dir, kStudioAppVersion);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly)
        return R::fail("ws.cli.in_use", "the workspace is open in another session; nothing was written. Close it there and run the command again");
    if (const auto& copy = opened->store->migrationBackup()) access.note = songUpgradeLine(copy->manifest, copy->directory);  // MG-5235
    auto hold = std::make_shared<WriteHold>();
    hold->opened = std::move(opened).take();
    hold->guard = std::make_unique<HealthGuardedStore>(*hold->opened.store, [dir] { return freeBytesAt(dir); }, kDefaultMinFreeBytes);
    // MG-4113: the write check reads the current versions only (its cost does not grow with the history); the whole
    // history is checked by `midigenesis_ws health`, backups and the studio's opening (MG-4049). MG-4050: the commit
    // record of each current version is part of it, and a refusal has the words of every other writing command.
    if (auto refusal = recheckForStudioWrite(*hold->guard, *hold->opened.store); !refusal.ok()) return refusal.error();
    // Non-owning store pointer: the hold owns guard, store and lock.
    access.store = std::shared_ptr<WorkspaceStore>(hold, hold->guard.get());
    access.hold = hold;
    return access;
}

// ---------------- MG-872 key ring ----------------
[[maybe_unused]] constexpr const char* kRingPrefix = "MidiGenesis/claude-api-key/ring/";

// MG-991: through the platform seam (MG-986); empty when unset, as before. Values are UTF-8 on both platforms, which
// pathFromUtf8 below expects (the old Windows read returned the ANSI code page).
std::string envText(const char* name) { return mg::platform::getEnv(name).value_or(std::string()); }

// The isolated test prefix, only when it starts with MidiGenesis/test/ and ends with '/' (it can never point at the
// production ring prefix or another program's credentials).
std::string testPrefix() {
    const std::string p = envText("MIDIGENESIS_KEYRING_TEST_PREFIX");
    if (ai::isTestCredentialTarget(p) && p.back() == '/') return p;
    return {};
}

// MG-4831: a store below a test name, a file or the real one, takes only made-up keys. Wipes `key` when it is refused.
constexpr std::string_view kMadeUpKey = "sk-ant-test-";
Status madeUpKeyOnly(std::string& key) {
    if (key.compare(0, kMadeUpKey.size(), kMadeUpKey) == 0) return okStatus();
    std::fill(key.begin(), key.end(), '\0');
    return Status::fail("cred.test_keys_only", "this test key store takes only made-up keys that start with " + std::string(kMadeUpKey) + "; the key was not stored");
}

#ifdef _WIN32
std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

class Win32KeyVault : public ai::KeyVault {
public:
    explicit Win32KeyVault(std::string prefix) : prefix_(std::move(prefix)) {}
    Status put(const std::string& label, const std::string& secret) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s;
        auto v = ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        std::string blob = std::move(v).take();
        ai::registerSessionSecret(blob);
        if (ai::isTestCredentialTarget(prefix_))
            if (auto s = madeUpKeyOnly(blob); !s.ok()) return s;
        const std::wstring target = wide(prefix_ + label);
        std::wstring user = L"MidiGenesis";
        CREDENTIALW c{};
        c.Type = CRED_TYPE_GENERIC;
        c.TargetName = const_cast<LPWSTR>(target.c_str());
        c.CredentialBlobSize = static_cast<DWORD>(blob.size());
        c.CredentialBlob = reinterpret_cast<LPBYTE>(blob.data());
        c.Persist = CRED_PERSIST_LOCAL_MACHINE;
        c.UserName = user.data();
        const BOOL ok = CredWriteW(&c, 0);
        const DWORD err = ok ? 0 : GetLastError();
        SecureZeroMemory(blob.data(), blob.size());
        if (!ok) return Status::fail("cred.write_failed", "the Windows Credential Manager refused to store the key (error " + std::to_string(err) + ")");
        return okStatus();
    }
    Result<bool> remove(const std::string& label) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        const std::wstring target = wide(prefix_ + label);
        if (CredDeleteW(target.c_str(), CRED_TYPE_GENERIC, 0)) return true;
        const DWORD err = GetLastError();
        if (err == ERROR_NOT_FOUND) return false;
        return Result<bool>::fail("cred.delete_failed", "the Windows Credential Manager could not delete the key (error " + std::to_string(err) + ")");
    }
    bool has(const std::string& label) const override {
        if (!ai::validateKeyLabel(label).ok()) return false;
        const std::wstring target = wide(prefix_ + label);
        PCREDENTIALW cred = nullptr;
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) return false;
        bool ok = false;
        if (cred->CredentialBlob && cred->CredentialBlobSize > 0) {
            std::string k(reinterpret_cast<const char*>(cred->CredentialBlob), cred->CredentialBlobSize);
            ok = ai::validateKeySecret(k).ok();
            SecureZeroMemory(k.data(), k.size());
            SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
        }
        CredFree(cred);
        return ok;
    }
    Result<bool> stored(const std::string& label) const override {  // MG-4683
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        const std::wstring target = wide(prefix_ + label);
        PCREDENTIALW cred = nullptr;
        if (CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) {
            if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
            CredFree(cred);
            return true;
        }
        const DWORD err = GetLastError();
        if (err == ERROR_NOT_FOUND) return false;
        return Result<bool>::fail("cred.read_failed", "the Windows Credential Manager could not be asked (error " + std::to_string(err) + ")");
    }
    // Chore C34: compares the stored blob with `secret` in constant time over the stored length; wipes the copy.
    bool holdsSecret(const std::string& label, const std::string& secret) const override {
        if (!ai::validateKeyLabel(label).ok()) return false;
        const std::wstring target = wide(prefix_ + label);
        PCREDENTIALW cred = nullptr;
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) return false;
        bool same = false;
        if (cred->CredentialBlob && cred->CredentialBlobSize == secret.size()) {
            unsigned char diff = 0;
            for (DWORD i = 0; i < cred->CredentialBlobSize; ++i) diff |= static_cast<unsigned char>(cred->CredentialBlob[i] ^ static_cast<unsigned char>(secret[i]));
            same = diff == 0;
        }
        if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
        CredFree(cred);
        return same;
    }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {  // MG-4683
        if (!ai::validateKeyLabel(label).ok()) return std::nullopt;
        const std::wstring target = wide(prefix_ + label);
        PCREDENTIALW cred = nullptr;
        if (!CredReadW(target.c_str(), CRED_TYPE_GENERIC, 0, &cred)) return std::nullopt;
        std::string k(reinterpret_cast<const char*>(cred->CredentialBlob), cred->CredentialBlob ? cred->CredentialBlobSize : 0);
        const bool same = ai::keyHasMark(k, mark);
        SecureZeroMemory(k.data(), k.size());
        if (cred->CredentialBlob && cred->CredentialBlobSize) SecureZeroMemory(cred->CredentialBlob, cred->CredentialBlobSize);
        CredFree(cred);
        return same;
    }

private:
    std::string prefix_;
};

#endif

#if defined(__APPLE__)
// docs/lab/macos.md MAC-SEC-001: one Keychain generic password per label (service "MidiGenesis", account <prefix><label>,
// never synchronizable), the same item shape as the studio's Keychain credential store (src/qt/credentials_keychain.cpp).
// User interaction is off around every call: a locked keychain, or an item this program may not use without asking
// (saved by another program or an earlier build), is refused at once with cred.keychain_locked, never a dialog.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"  // the only switch that stops file-keychain prompts
class KeychainQuiet {
public:
    KeychainQuiet() {
        Boolean allowed = true;
        if (SecKeychainGetUserInteractionAllowed(&allowed) == errSecSuccess) saved_ = allowed;
        SecKeychainSetUserInteractionAllowed(false);
    }
    ~KeychainQuiet() { SecKeychainSetUserInteractionAllowed(saved_); }
    KeychainQuiet(const KeychainQuiet&) = delete;
    KeychainQuiet& operator=(const KeychainQuiet&) = delete;

private:
    Boolean saved_ = true;
};
#pragma clang diagnostic pop

struct CfHold {
    CFTypeRef ref = nullptr;
    explicit CfHold(CFTypeRef r = nullptr) : ref(r) {}
    ~CfHold() {
        if (ref) CFRelease(ref);
    }
    CfHold(const CfHold&) = delete;
    CfHold& operator=(const CfHold&) = delete;
};

class MacKeyVault : public ai::KeyVault {
public:
    explicit MacKeyVault(std::string prefix) : prefix_(std::move(prefix)) {}
    Status put(const std::string& label, const std::string& secret) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s;
        auto v = ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        std::string blob = std::move(v).take();
        ai::registerSessionSecret(blob);
        KeychainQuiet quiet;
        CfHold value(CFDataCreateWithBytesNoCopy(nullptr, reinterpret_cast<const UInt8*>(blob.data()), static_cast<CFIndex>(blob.size()),
                                                 kCFAllocatorNull));
        CfHold q(query(label));
        CfHold change(CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks));
        CFDictionarySetValue((CFMutableDictionaryRef)change.ref, kSecValueData, value.ref);
        OSStatus st = SecItemUpdate((CFDictionaryRef)q.ref, (CFDictionaryRef)change.ref);
        if (st == errSecItemNotFound) {
            CfHold labelText(cfText(prefix_ + label));
            CFDictionarySetValue((CFMutableDictionaryRef)q.ref, kSecValueData, value.ref);
            CFDictionarySetValue((CFMutableDictionaryRef)q.ref, kSecAttrLabel, labelText.ref);
            st = SecItemAdd((CFDictionaryRef)q.ref, nullptr);
        }
        std::fill(blob.begin(), blob.end(), '\0');
        if (st == errSecSuccess) return okStatus();
        return refusal(st, "cred.write_failed", "the macOS Keychain refused to store the key", "The key was not saved.");
    }
    Result<bool> remove(const std::string& label) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        KeychainQuiet quiet;
        CfHold q(query(label));
        const OSStatus st = SecItemDelete((CFDictionaryRef)q.ref);
        if (st == errSecSuccess) return true;
        if (st == errSecItemNotFound) return false;
        return refusal(st, "cred.delete_failed", "the macOS Keychain could not delete the key", "Nothing was deleted.").error();
    }
    bool has(const std::string& label) const override {
        bool ok = false;
        withStored(label, [&](const char* p, std::size_t n) {
            std::string k(p, n);
            ok = ai::validateKeySecret(k).ok();
            std::fill(k.begin(), k.end(), '\0');
        });
        return ok;
    }
    Result<bool> stored(const std::string& label) const override {  // MG-4683
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        KeychainQuiet quiet;
        CfHold q(query(label));
        CFDictionarySetValue((CFMutableDictionaryRef)q.ref, kSecMatchLimit, kSecMatchLimitOne);
        const OSStatus st = SecItemCopyMatching((CFDictionaryRef)q.ref, nullptr);
        if (st == errSecSuccess) return true;
        if (st == errSecItemNotFound) return false;
        return refusal(st, "cred.read_failed", "the macOS Keychain could not be asked", "Nothing was changed.").error();
    }
    // Chore C34: constant-time comparison over the stored length; the local copy is wiped.
    bool holdsSecret(const std::string& label, const std::string& secret) const override {
        bool same = false;
        withStored(label, [&](const char* p, std::size_t n) {
            if (n != secret.size()) return;
            unsigned char diff = 0;
            for (std::size_t i = 0; i < n; ++i) diff |= static_cast<unsigned char>(p[i] ^ secret[i]);
            same = diff == 0;
        });
        return same;
    }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {  // MG-4683
        std::optional<bool> same;
        withStored(label, [&](const char* p, std::size_t n) { same = ai::keyHasMark(std::string_view(p, n), mark); });
        return same;
    }

private:
    static CFStringRef cfText(const std::string& s) {
        return CFStringCreateWithBytes(nullptr, reinterpret_cast<const UInt8*>(s.data()), static_cast<CFIndex>(s.size()), kCFStringEncodingUTF8, false);
    }
    CFMutableDictionaryRef query(const std::string& label) const {
        CFMutableDictionaryRef q = CFDictionaryCreateMutable(nullptr, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
        CfHold service(cfText("MidiGenesis"));
        CfHold account(cfText(prefix_ + label));
        CFDictionarySetValue(q, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(q, kSecAttrService, service.ref);
        CFDictionarySetValue(q, kSecAttrAccount, account.ref);
        CFDictionarySetValue(q, kSecAttrSynchronizable, kCFBooleanFalse);
        return q;
    }
    template <class F>
    void withStored(const std::string& label, F&& use) const {
        if (!ai::validateKeyLabel(label).ok()) return;
        KeychainQuiet quiet;
        CfHold q(query(label));
        CFDictionarySetValue((CFMutableDictionaryRef)q.ref, kSecReturnData, kCFBooleanTrue);
        CFDictionarySetValue((CFMutableDictionaryRef)q.ref, kSecMatchLimit, kSecMatchLimitOne);
        CFTypeRef out = nullptr;
        if (SecItemCopyMatching((CFDictionaryRef)q.ref, &out) != errSecSuccess) return;
        CfHold data(out);
        if (!data.ref || CFGetTypeID(data.ref) != CFDataGetTypeID()) return;
        const auto d = static_cast<CFDataRef>(data.ref);
        use(reinterpret_cast<const char*>(CFDataGetBytePtr(d)), static_cast<std::size_t>(CFDataGetLength(d)));
    }
    static Status refusal(OSStatus st, const char* failCode, const char* failText, const char* tail) {
        if (st == errSecInteractionNotAllowed || st == errSecAuthFailed || st == errSecInvalidOwnerEdit)
            return Status::fail("cred.keychain_locked",
                                std::string("the macOS Keychain is locked, or it does not let this program use the MidiGenesis key without "
                                            "asking (a key saved by another MidiGenesis program or an earlier build); unlock the keychain "
                                            "or save the key again from this program, and try again. ") + tail);
        if (st == errSecNotAvailable || st == errSecNoSuchKeychain || st == errSecNoDefaultKeychain || st == errSecMissingEntitlement)
            return Status::fail("cred.keychain_unavailable", std::string("no usable macOS Keychain was found. ") + tail);
        return Status::fail(failCode, std::string(failText) + " (OSStatus " + std::to_string(static_cast<int>(st)) + ")");
    }

    std::string prefix_;
};
#endif

// MG-4831: the key store of a test run, on every platform: a test never writes to this computer's key store. openTestKeyRing()
// below opens it only with all three settings of a test. Each key is one file in the folder "<test record>.test-vault" (0600
// off Windows). It takes only made-up keys, so a real key can never end up in such a file.
class TestFileKeyVault : public ai::KeyVault {
public:
    TestFileKeyVault(std::string prefix, std::filesystem::path dir) : prefix_(std::move(prefix)), dir_(std::move(dir)) {}
    Status put(const std::string& label, const std::string& secret) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s;
        auto v = ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        std::string blob = std::move(v).take();
        ai::registerSessionSecret(blob);
        if (auto s = madeUpKeyOnly(blob); !s.ok()) return s;
        std::error_code ec;
        std::filesystem::create_directories(dir_, ec);
        std::filesystem::permissions(dir_, std::filesystem::perms::owner_all, std::filesystem::perm_options::replace, ec);
        const std::filesystem::path f = file(label);
        bool ok = false;
        {
            std::ofstream out(f, std::ios::binary | std::ios::trunc);
            std::filesystem::permissions(f, std::filesystem::perms::owner_read | std::filesystem::perms::owner_write,
                                         std::filesystem::perm_options::replace, ec);
            out.write(blob.data(), static_cast<std::streamsize>(blob.size()));
            ok = static_cast<bool>(out);
        }
        std::fill(blob.begin(), blob.end(), '\0');
        if (!ok) return Status::fail("cred.write_failed", "the test key store could not write the key");
        return okStatus();
    }
    Result<bool> remove(const std::string& label) override {
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        std::error_code ec;
        const bool removed = std::filesystem::remove(file(label), ec);
        if (ec) return Result<bool>::fail("cred.delete_failed", "the test key store could not delete the key");
        return removed;
    }
    bool has(const std::string& label) const override {
        if (!ai::validateKeyLabel(label).ok()) return false;
        std::string k = read(label);
        const bool ok = !k.empty() && ai::validateKeySecret(k).ok();
        std::fill(k.begin(), k.end(), '\0');
        return ok;
    }
    Result<bool> stored(const std::string& label) const override {  // MG-4683
        if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
        std::error_code ec;
        const bool there = std::filesystem::exists(file(label), ec);
        if (ec) return Result<bool>::fail("cred.read_failed", "the test key store could not be asked");
        return there;
    }
    bool holdsSecret(const std::string& label, const std::string& secret) const override {
        if (!ai::validateKeyLabel(label).ok()) return false;
        std::string k = read(label);
        bool same = false;
        if (k.size() == secret.size()) {
            unsigned char diff = 0;
            for (std::size_t i = 0; i < k.size(); ++i) diff |= static_cast<unsigned char>(k[i] ^ secret[i]);
            same = diff == 0;
        }
        std::fill(k.begin(), k.end(), '\0');
        return same;
    }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {  // MG-4683
        if (!ai::validateKeyLabel(label).ok()) return std::nullopt;
        std::string k = read(label);
        if (k.empty()) return std::nullopt;
        const bool same = ai::keyHasMark(k, mark);
        std::fill(k.begin(), k.end(), '\0');
        return same;
    }

private:
    // Labels that differ only in case are one key, as in the Windows store. A short name keeps the path short on Windows.
    std::filesystem::path file(std::string label) const {
        std::transform(label.begin(), label.end(), label.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return dir_ / sha256Hex(prefix_ + label).substr(0, 32);
    }
    std::string read(const std::string& label) const {
        std::ifstream in(file(label), std::ios::binary);
        if (!in) return {};
        std::string k((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        return k;
    }
    std::string prefix_;
    std::filesystem::path dir_;
};

#ifdef _WIN32
// CF_UNICODETEXT of the clipboard as UTF-8, read without a window; the local copy is wiped by the caller.
Result<std::string> readClipboardText() {
    if (!OpenClipboard(nullptr)) return Result<std::string>::fail("studio.io.key_input", "the clipboard is in use");
    std::string out;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) {
        if (const auto* w = static_cast<const wchar_t*>(GlobalLock(h))) {
            const int len = static_cast<int>(wcsnlen(w, 8192));
            const int n = WideCharToMultiByte(CP_UTF8, 0, w, len, nullptr, 0, nullptr, nullptr);
            out.assign(static_cast<std::size_t>(n), '\0');
            WideCharToMultiByte(CP_UTF8, 0, w, len, out.data(), n, nullptr, nullptr);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return out;
}
#endif

#ifdef _WIN32
std::shared_ptr<ai::KeyVault> windowsKeyVault(const std::string& prefix) { return ai::guardedKeyVault(std::make_shared<Win32KeyVault>(prefix), prefix); }
#endif

// The studio's record (QStandardPaths::AppLocalDataLocation of organisation MidiGenesis, application MidiGenesis Studio).
std::string personRecordPath() {
#ifdef _WIN32
    const std::string base = envText("LOCALAPPDATA");
    if (base.empty()) return {};
    const fs::path data = pathFromUtf8(base);
#else
    const std::string home = envText("HOME");
    if (home.empty()) return {};
#ifdef __APPLE__
    const fs::path data = pathFromUtf8(home) / "Library" / "Application Support";
#else
    const std::string xdg = envText("XDG_DATA_HOME");
    const fs::path data = xdg.empty() ? pathFromUtf8(home) / ".local" / "share" : pathFromUtf8(xdg);
#endif
#endif
    return pathToUtf8(data / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json");
}

// MG-4831: a valid test prefix never opens the person's keys or record. No clipboard: a test must not read the person's.
Result<studio::KeyRingAccess> openTestKeyRing(const std::string& prefix) {
    using R = Result<studio::KeyRingAccess>;
    if (!ai::noLiveCalls()) return R::fail("studio.host.no_key_store", "a test key prefix works only in a test run (MG_NO_LIVE_CALLS=1)");
    studio::KeyRingAccess a;
    a.testNotice = "this is a test key store: its keys are made up and none of your own keys are shown or changed. If you did not start a test, "
                   "remove MIDIGENESIS_KEYRING_TEST_PREFIX from the environment";
    a.personRecord = personRecordPath();
    a.defaultLedger = envText("MIDIGENESIS_KEYRING_TEST_LEDGER");
    if (!a.defaultLedger.empty()) {
        std::error_code ec;
        a.testFolder = pathToUtf8(fs::absolute(pathFromUtf8(a.defaultLedger), ec).parent_path());
        a.vault = std::make_shared<TestFileKeyVault>(prefix, pathFromUtf8(a.defaultLedger + ".test-vault"));
        return a;
    }
#ifdef _WIN32
    // Only the test real.windows_credential_store asks for this: the real store, below the test prefix, no default record.
    // The setting names the test's own folder; the record is named with --ledger and must lie in it.
    if (a.testFolder = envText("MIDIGENESIS_KEYRING_TEST_REAL_STORE"); !a.testFolder.empty()) {
        a.vault = windowsKeyVault(prefix);
        return a;
    }
#endif
    return R::fail("studio.host.no_key_store", "a test key prefix needs MIDIGENESIS_KEYRING_TEST_LEDGER; no key store was opened");
}

Result<studio::KeyRingAccess> openKeyRing() {
    if (const std::string test = testPrefix(); !test.empty()) return openTestKeyRing(test);
#ifdef _WIN32
    studio::KeyRingAccess a;
    // MG-4741: with MG_NO_LIVE_CALLS=1 the person's store and record stay closed: the command asks for --ledger.
    const std::string prefix(kRingPrefix);
    a.vault = windowsKeyVault(prefix);
    if (ai::defaultKeyRingRecordAllowed(prefix)) a.defaultLedger = personRecordPath();
    a.readClipboard = readClipboardText;
    return a;
#elif defined(__APPLE__)
    // docs/lab/macos.md MAC-SEC-001: the macOS Keychain (MacKeyVault above; one generic password per label under the
    // same ring prefix). The ledger is where the studio keeps it (AppLocalDataLocation of organisation
    // MidiGenesis, application MidiGenesis Studio). No clipboard reader: `--key-from clipboard` is refused on macOS.
    studio::KeyRingAccess a;
    a.vault = ai::guardedKeyVault(std::make_shared<MacKeyVault>(std::string(kRingPrefix)), std::string(kRingPrefix));  // MG-4741
    if (ai::defaultKeyRingRecordAllowed(kRingPrefix)) a.defaultLedger = personRecordPath();
    return a;
#else
    return Result<studio::KeyRingAccess>::fail("studio.host.no_key_store", "no secure key store on this platform");
#endif
}

// MG-1140: the FluidSynth render path of `studio listen packet` (MG-294 approval rules; no search, no download, no
// fallback). Only the provider factory and provider settings headers of midigenesis/qt may be included in this file
// (dependency rule wscli-no-gui-network, for `studio critique s5a`), not its FluidSynth loader, so the library is opened here with the platform loader from its absolute path; the entry points, version floor and SoundFont approval are
// the core's MG-294 checks. Every failure is listen.renderer_unavailable with the reason.
struct ListenFluidLibrary {
    exporter::FluidApi api;
    void* module = nullptr;
    ~ListenFluidLibrary() {
#ifdef _WIN32
        if (module) FreeLibrary(static_cast<HMODULE>(module));
#else
        if (module) dlclose(module);
#endif
    }
};

Result<studio::ListenRenderer> openListenFluidSynth(const studio::ListenRendererRequest& r) {
    using R = Result<studio::ListenRenderer>;
    auto refuse = [](const std::string& why) { return R::fail("listen.renderer_unavailable", why); };
    if (r.library.empty() || r.soundFont.empty() || r.approvalManifest.empty())
        return refuse("the config names no FluidSynth library, SoundFont or approval manifest");
    if (!fs::path(r.library).is_absolute()) return refuse("the FluidSynth library path must be absolute");
    auto libSha = sha256File(r.library);
    if (!libSha) return refuse("the FluidSynth library cannot be read: " + libSha.error().message);
    std::string want = r.librarySha256;
    std::transform(want.begin(), want.end(), want.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (libSha.value().first != want) return refuse("the FluidSynth library's sha256 differs from fluidsynth_sha256 in the config");
    auto lib = std::make_shared<ListenFluidLibrary>();
#ifdef _WIN32
    DWORD oldMode = 0;
    SetThreadErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX, &oldMode);
    HMODULE h = LoadLibraryExW(fs::path(r.library).wstring().c_str(), nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    SetThreadErrorMode(oldMode, nullptr);
    if (!h) return refuse("the FluidSynth library could not be loaded");
    lib->module = h;
    exporter::bindFluidApi(lib->api, [h](const char* name) { return reinterpret_cast<void*>(GetProcAddress(h, name)); });
#else
    void* h = dlopen(r.library.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!h) return refuse("the FluidSynth library could not be loaded");
    lib->module = h;
    exporter::bindFluidApi(lib->api, [h](const char* name) { return dlsym(h, name); });
#endif
    if (const auto missing = lib->api.missing(); !missing.empty()) {  // named as the Studio's loader names them (MG-4125)
        std::string list;
        for (const auto& m : missing) list += (list.empty() ? "" : ", ") + m;
        return refuse("the library does not export the FluidSynth entry points: " + list);
    }
    const char* v = lib->api.versionStr();
    if (exporter::fluidMajorVersion(v ? v : "") < exporter::kMinFluidMajor) return refuse("FluidSynth 2.0 or newer is required");
    const std::shared_ptr<const exporter::FluidApi> api(lib, &lib->api);
    auto sf = exporter::inspectSoundFont(r.soundFont);
    if (!sf) return refuse(sf.error().code + ": " + sf.error().message);
    auto manifestText = readText(r.approvalManifest, 4u * 1024u * 1024u);
    if (!manifestText) return refuse("the approval manifest cannot be read");
    auto manifest = exporter::parseSoundFontManifest(manifestText.value());
    if (!manifest) return refuse("the approval manifest does not parse: " + manifest.error().message);
    const auto* entry = exporter::findApproval(manifest.value(), sf.value().sha256);
    if (!entry) return refuse("the SoundFont is not approved by sha256 in the approval manifest");
    if (auto probe = exporter::probeSoundFont(*api, sf.value().path); !probe) return refuse(probe.error().message);
    exporter::FluidSynthConfig cfg;
    cfg.libraryPath = r.library;
    cfg.soundFontPath = sf.value().path;
    cfg.gain = 0.6;
    cfg.soundFontLicence = entry->license;  // MG-3522 (the listen packet writes no record; its outputs are unchanged)
    auto backend = std::make_shared<exporter::FluidSynthBackend>(api, cfg, sf.value().sha256);
    studio::ListenRenderer out;
    out.name = backend->name();
    out.version = backend->version();
    out.librarySha256 = libSha.value().first;
    out.soundFontSha256 = sf.value().sha256;
    out.backend = backend;
    return out;
}

// MG-4227: the settings of the studio window (its organization and program name, src/gui/main.cpp), only read here for the
// stored network mode. MIDIGENESIS_STUDIO_SETTINGS names another settings file (a test, or a studio started with its own).
std::unique_ptr<QSettings> openStudioSettings() {
    const QString file = qEnvironmentVariable("MIDIGENESIS_STUDIO_SETTINGS");
    if (!file.isEmpty()) return std::make_unique<QSettings>(file, QSettings::IniFormat);
    return std::make_unique<QSettings>(QStringLiteral("MidiGenesis"), QStringLiteral("MidiGenesis Studio"));
}

// MG-1196 T011: one request to the loopback OpenAI-compatible server (LM Studio) for `studio critique s5a`, built as the
// full-song runner builds its local provider (src/qt providersettings localConfigFrom, local-only network mode, base URL
// <origin>/v1). The command has already checked the recorded consent and that the endpoint names a loopback host; the
// guarded transport checks again before any network object exists: a name resolving to any non-loopback address and a
// redirect are refused (studio.provider.not_loopback). Sent at most once; never retried, never another provider. The outcome
// says whether the request left this program and whether the privacy filter changed its text, from the exact body sent.
studio::LocalModelOutcome callLocalModel(const studio::LocalModelCall& c) {
    using R = Result<studio::LocalModelReply>;
    studio::LocalModelOutcome out{R(studio::LocalModelReply{}), false, false, {}};
    const auto fail = [&out](const char* code, const std::string& message) {
        out.reply = R::fail(code, message + (out.requestSent ? "; the request had been sent" : "; nothing was sent"));
        return out;
    };
    // MG-4036 send-rights: material: the command's request carries the song's material (studio critique run and s5a set
    // it); an imported song the person has not confirmed is refused here, before any network object exists.
    if (auto rights = ai::sendrights::checkRequest(c.request.material); !rights.ok())
        return fail("studio.consent.send_rights_unconfirmed", rights.error().message);
    qt::ProviderSettings ps;
    ps.provider = qt::ProviderChoice::LocalCompatible;
    ps.localModel = QString::fromStdString(c.request.model);
    ps.localEndpoint = QString::fromStdString(c.endpoint) + QStringLiteral("/v1");
    ps.limits.maxOutputTokens = c.request.maxTokens;
    ps.limits.timeoutSeconds = std::clamp(c.timeoutSeconds, 1, 600);
    ps.local.timeoutSeconds = std::clamp(c.timeoutSeconds, 1, qt::kMaxLocalTimeoutSeconds);
    qt::NetworkSettings net;
    net.mode = qt::NetworkMode::LocalOnly;  // loopback only: no local-network profiles, no allowlisted remote host
    qt::ProviderChainOptions o;
    // MG-4227: Offline stored in the studio, or settings that cannot be read, refuse the request, also while it runs. Any
    // other stored mode, or none, leaves this loopback-only request as it is (MG-589).
    o.liveNetwork = qt::offlineStopsSource(openStudioSettings, net);
    o.entry = qt::ProviderEntryPoint::StudioCliCritic;
    o.retryOwner = qt::RetryOwner::DurablePolicy;  // exactly one call per send, no automatic retry of any kind
    // The consent was checked by the command against the studio window's recorded grant before this call.
    o.local = qt::localConfigFrom(ps, net, [] { return true; });
    o.local->onTransport = [&out, &c](const QByteArray& body, bool sent) {
        if (!sent) return;
        const std::string bytes = body.toStdString();
        out.requestSent = true;
        out.requestSha256 = sha256Hex(bytes);
        // Compare what was sent with what prompt.json records. An unreadable body counts as changed.
        const auto j = Json::parse(bytes);
        out.textRedacted = !j.ok() || j.value()["messages"].size() != 2 ||
                           j.value()["messages"].asArray()[0]["content"].asString() != c.request.system ||
                           j.value()["messages"].asArray()[1]["content"].asString() != c.request.turns.front().text;
    };
    // The privacy layer refuses a longer text (MG-4314). The limit here is the longest text this command builds: the plan
    // limit plus the facts limit, as the consent text says; the redaction of names, paths and e-mail addresses stays on.
    ai::PrivacyPolicy privacy = qt::defaultPrivacyPolicy();
    privacy.maxTurnChars = orch::kS5aUserTextBound;
    o.privacy = privacy;
    // MG-1228 T016: the request is recorded before it is sent (sampler values and runtime identity; no prompt, answer or
    // path) in provider-calls.jsonl of the per-user MidiGenesis folder that holds the consent store and the send-rights
    // records; a record that cannot be written sends nothing (identity.write_failed).
    qt::ProviderFactory factory;
    factory.setCallIdentityLog(std::make_shared<ai::CallIdentityLog>(ws::resolveConsentStorePath().parent_path() / "provider-calls.jsonl", ai::kCliCriticLogPlace));
    auto chain = factory.build(std::move(o));
    if (!chain.ok()) return fail("studio.provider.failed", "the local client was not built (" + chain.error().code + ": " + chain.error().message + ")");
    const auto r = chain.value()->send(c.request);
    if (!r.ok) {
        const std::string code = r.failure.code;
        if (ai::isPrivateRefusal(code)) {  // MG-4338: a whole sentence for the person
            out.reply = Error{code, r.failure.message};
            return out;
        }
        const std::string why = code + ": " + r.failure.message;
        if (code == "net.local_only" || code == "net.resolved_private" || code == "net.redirect")
            return fail("studio.provider.not_loopback", "the local server was refused (" + why + ")");
        if (code == "net.offline")  // MG-4227: nothing was sent (a request that had left is net.uncertain_delivery)
            return fail("studio.provider.offline", "networking is Offline in the studio, or the studio's settings cannot be read; choose "
                                                  "Local only or Approved remote in its Models panel first (" + why + ")");
        if (r.failure.kind == ai::FailureKind::Timeout) return fail("studio.provider.timeout", "the local server did not answer in time (" + why + ")");
        return fail("studio.provider.failed", "the local server request failed (" + why + ")");
    }
    out.reply = studio::LocalModelReply{r.text, r.stopReason == ai::StopReason::MaxTokens};
    return out;
}

}  // namespace

Result<std::shared_ptr<WorkspaceStore>> openUpgradedCopy(const std::string& dir) {
    auto copy = openScratchCopy(dir, "export");
    if (!copy.ok()) return copy.error();
    return std::shared_ptr<WorkspaceStore>(copy.value(), copy.value()->store.get());
}

const studio::Host& studioHost() {
    static const studio::Host host = [] {
        studio::Host h;
        h.program = "midigenesis_ws";
        h.openProject = openStudioProject;
        h.storeOpener = sqliteStoreOpener();  // MG-691: portable archive of the project
        h.keyRing = openKeyRing;  // MG-872
        h.fluidSynth = openListenFluidSynth;  // MG-1140
        h.localModel = callLocalModel;  // MG-1196 T011
        return h;
    }();
    return host;
}

}  // namespace mg::wscli
