// midigenesis_ws studio ... (MG-662, R6-061): the persistent host of the Qt-free studio command family. The command
// table, envelope and exit codes live in mg_studio_cli (src/cli/studio_core.*); this file only injects the persistent
// SQLite store:
//   read commands   the database opened read-only, without the project lock (never migrates, never writes)
//   write commands  the project lock (refused with ws.cli.in_use while another session holds it) and the health guard
//   --dry-run       a byte copy of the committed database (and its write-ahead journal) in a scratch folder under the
//                   system temp directory, opened there and deleted afterwards; SQLite never opens the project itself,
//                   so every project file keeps its bytes (refused with ws.cli.in_use while a writer holds the lock)
// MG-872: the key ring of `studio keys ...`: a Win32 Credential Manager vault (same targets, blob and persistence as the
// studio's MG-871 CredentialKeyVault; this target may not link the Qt support library, MG-332), the studio's
// machine-wide key-ring ledger and a clipboard reader that opens no window.
// No network, no GUI.
#include "studio_host.h"

#include <filesystem>
#include <optional>
#include <random>
#include <cstdlib>
#include <cwchar>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>
#endif

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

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

Result<studio::ProjectAccess> openStudioProject(const std::string& dir, bool write, bool dryRun) {
    using R = Result<studio::ProjectAccess>;
    if (auto s = checkProjectDir(dir); !s.ok()) return s.error();
    studio::ProjectAccess access;
    if (dryRun) {
        // A byte copy of the committed files (database and write-ahead journal, never the shared-memory index) into a
        // scratch folder: the project is never opened by SQLite, so no project file changes. The copy is consistent
        // only while no writer runs, so the lock is probed before and after copying; a held lock refuses the dry run
        // with ws.cli.in_use (exit 7), as the real write would be refused.
        auto refuseHeld = [&]() -> std::optional<Error> {
            auto probe = probeLock(dir);
            if (!probe.ok()) return probe.error();
            if (probe->held)
                return Error{"ws.cli.in_use", "the workspace is open in another session; the dry run needs a quiet copy and nothing was changed"};
            return std::nullopt;
        };
        if (auto held = refuseHeld()) return *held;
        auto dry = std::make_shared<DryHold>();
        std::random_device rd;
        std::ostringstream name;
        name << "mg-studio-dry-" << std::hex << rd() << rd();
        std::error_code ec;
        fs::path tmp = fs::temp_directory_path(ec);
        // The store opens with QSQLITE_OPEN_NOFOLLOW, and SQLite refuses a path with a symbolic link in any part.
        // macOS temp folders sit under /var -> /private/var (and /tmp -> /private/tmp), so the scratch copy uses the
        // resolved temp folder there (docs/lab/macos.md MAC-RUN-006). Windows keeps the path as given.
#if !defined(_WIN32)
        if (!ec) tmp = fs::canonical(tmp, ec);
#endif
        dry->scratch.path = tmp / name.str();
        if (ec || !fs::create_directories(dry->scratch.path, ec))
            return R::fail("studio.io.scratch", "cannot create the dry-run scratch folder in the temp directory; nothing was changed");
        const fs::path db = pathFromUtf8(dir) / kDatabaseFileName;
        const fs::path copy = dry->scratch.path / kDatabaseFileName;
        fs::copy_file(db, copy, ec);
        if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace for the dry run: " + ec.message() + "; nothing was changed");
        fs::path wal = db;
        wal += "-wal";
        if (fs::exists(wal, ec)) {
            fs::path walCopy = copy;
            walCopy += "-wal";
            fs::copy_file(wal, walCopy, ec);
            if (ec) return R::fail("studio.io.scratch", "cannot copy the workspace journal for the dry run; nothing was changed");
        }
        if (auto held = refuseHeld()) return *held;
        auto rw = SqliteWorkspaceStore::open(pathToUtf8(copy));
        if (!rw.ok()) return rw.error();
        dry->store = std::move(rw).take();
        access.store = std::shared_ptr<WorkspaceStore>(dry, dry->store.get());
        access.hold = dry;
        return access;
    }
    if (!write) {
        auto ro = openReadOnlyStore(dbPathOf(dir));
        if (!ro.ok()) {
            Error e = ro.error();
            e.message += " (opened read-only without the project lock; nothing was changed)";
            return e;
        }
        access.store = std::shared_ptr<WorkspaceStore>(std::move(ro).take());
        return access;
    }
    auto opened = openWorkspaceDirectory(dir, kStudioAppVersion);
    if (!opened.ok()) return opened.error();
    if (opened->readOnly)
        return R::fail("ws.cli.in_use", "the workspace is open in another session; nothing was written. Close it there and run the command again");
    auto hold = std::make_shared<WriteHold>();
    hold->opened = std::move(opened).take();
    hold->guard = std::make_unique<HealthGuardedStore>(*hold->opened.store, [dir] { return freeBytesAt(dir); }, kDefaultMinFreeBytes);
    auto problems = hold->opened.store->integrityProblems();
    const IntegrityState integrity =
        !problems.ok() ? IntegrityState::Unknown : problems->empty() ? IntegrityState::Ok : IntegrityState::Problems;
    if (auto refusal = hold->guard->recheck(integrity); !refusal.ok()) return refusal.error();
    // Non-owning store pointer: the hold owns guard, store and lock.
    access.store = std::shared_ptr<WorkspaceStore>(hold, hold->guard.get());
    access.hold = hold;
    return access;
}

// ---------------- MG-872 key ring ----------------
[[maybe_unused]] constexpr const char* kRingPrefix = "MidiGenesis/claude-api-key/ring/";
constexpr const char* kTestPrefixStart = "MidiGenesis/test/";

// MG-991: through the platform seam (MG-986); empty when unset, as before. Values are UTF-8 on both platforms, which
// pathFromUtf8 below expects (the old Windows read returned the ANSI code page).
std::string envText(const char* name) { return mg::platform::getEnv(name).value_or(std::string()); }

// The isolated test prefix, only when it starts with MidiGenesis/test/ and ends with '/' (it can never point at the
// production ring prefix or another program's credentials).
[[maybe_unused]] std::string testPrefix() {
    const std::string p = envText("MIDIGENESIS_KEYRING_TEST_PREFIX");
    if (p.size() > std::string_view(kTestPrefixStart).size() && p.rfind(kTestPrefixStart, 0) == 0 && p.back() == '/') return p;
    return {};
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

private:
    std::string prefix_;
};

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

Result<studio::KeyRingAccess> openKeyRing() {
#ifdef _WIN32
    studio::KeyRingAccess a;
    const std::string test = testPrefix();
    a.vault = std::make_shared<Win32KeyVault>(test.empty() ? std::string(kRingPrefix) : test);
    // The studio's ledger (QStandardPaths::AppLocalDataLocation of organisation MidiGenesis, application MidiGenesis
    // Studio). With a valid test prefix, MIDIGENESIS_KEYRING_TEST_LEDGER replaces it so tests never read the person's.
    const std::string testLedger = test.empty() ? std::string() : envText("MIDIGENESIS_KEYRING_TEST_LEDGER");
    if (!testLedger.empty()) {
        a.defaultLedger = testLedger;
    } else if (!test.empty()) {
        a.defaultLedger.clear();  // a test run without a test ledger must pass --ledger
    } else {
        const std::string base = envText("LOCALAPPDATA");
        if (!base.empty()) a.defaultLedger = pathToUtf8(pathFromUtf8(base) / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json");
    }
    a.readClipboard = readClipboardText;
    return a;
#else
    return Result<studio::KeyRingAccess>::fail("studio.host.no_key_store", "no secure key store on this platform");
#endif
}

}  // namespace

const studio::Host& studioHost() {
    static const studio::Host host = [] {
        studio::Host h;
        h.program = "midigenesis_ws";
        h.openProject = openStudioProject;
        h.storeOpener = sqliteStoreOpener();  // MG-691: portable archive of the project
        h.keyRing = openKeyRing;  // MG-872
        return h;
    }();
    return host;
}

}  // namespace mg::wscli
