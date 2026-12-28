// MG-4831: the one test that uses the real Windows Credential Manager, for the studio's store and for the store of the
// midigenesis program (T019 of MG-4683). CTest starts it only in the gate and in CI (run_in_gate_only.cmake).
//   windows_real_store_check check <midigenesis_ws> <work dir>
//   windows_real_store_check clean        removes what a killed run left; also done at each start
// Every key is made up here. Every name lies below MidiGenesis/test/real-store/<process>-<start time>-<random>/, and only
// entries of runs that have ended are cleaned up. The person's names are never asked for.
#include "mg_test_main.h"

#include <cstdio>

#if !defined(_WIN32)
MG_TEST_MAIN_ARGS(windows_real_store_check, int, char**) {
    std::printf("SKIPPED: the Windows Credential Manager exists only on Windows\n");
    return 0;
}
#else

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wincred.h>

#include <filesystem>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "midigenesis/ai/credential_guard.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"

namespace fs = std::filesystem;
using namespace mg;

namespace {
const std::string kRoot = "MidiGenesis/test/real-store/";
int g_fail = 0;
void expect(bool ok, const std::string& what) {
    if (ok) return;
    ++g_fail;
    std::printf("FAIL %s\n", what.c_str());
}

std::string randomHex(int n) {
    static std::random_device rd;
    std::string s;
    for (int i = 0; i < n; ++i) s += "0123456789abcdef"[rd() % 16];
    return s;
}
std::string madeUpKey() { return "sk-ant-test-" + randomHex(40); }
std::wstring wide(const std::string& ascii) { return std::wstring(ascii.begin(), ascii.end()); }

// The start time of a running process, 0 when it has ended. A process that can't be asked counts as running (1).
unsigned long long startTime(DWORD pid) {
    HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!p) return GetLastError() == ERROR_INVALID_PARAMETER ? 0 : 1;
    FILETIME created{}, ended{}, kernel{}, user{};
    DWORD code = 0;
    unsigned long long t = 1;
    if (GetProcessTimes(p, &created, &ended, &kernel, &user)) t = (static_cast<unsigned long long>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
    if (GetExitCodeProcess(p, &code) && code != STILL_ACTIVE) t = 0;
    CloseHandle(p);
    return t;
}

// The names (never the values) of the entries below `prefix`, which must lie below this test's own root.
std::vector<std::string> namesBelow(const std::string& prefix) {
    std::vector<std::string> out;
    if (prefix.compare(0, kRoot.size(), kRoot) != 0) return out;
    DWORD count = 0;
    PCREDENTIALW* found = nullptr;
    if (!CredEnumerateW(wide(prefix + "*").c_str(), 0, &count, &found)) return out;
    for (DWORD i = 0; i < count; ++i) {
        if (found[i]->CredentialBlob && found[i]->CredentialBlobSize) SecureZeroMemory(found[i]->CredentialBlob, found[i]->CredentialBlobSize);
        std::string name;
        for (const wchar_t* c = found[i]->TargetName; *c; ++c) name += *c < 128 ? static_cast<char>(*c) : '?';
        if (found[i]->Type == CRED_TYPE_GENERIC && name.compare(0, prefix.size(), prefix) == 0) out.push_back(name);
    }
    CredFree(found);
    return out;
}
bool removeEntry(const std::string& name) {
    return name.compare(0, kRoot.size(), kRoot) == 0 && CredDeleteW(wide(name).c_str(), CRED_TYPE_GENERIC, 0);
}

// Removes the entries of runs that have ended. An unknown form of name is left alone.
void cleanEndedRuns() {
    for (const auto& name : namesBelow(kRoot)) {
        unsigned long pid = 0;
        unsigned long long started = 0;
        if (std::sscanf(name.c_str() + kRoot.size(), "%lu-%llu-", &pid, &started) != 2 || started < 2) continue;
        const unsigned long long now = startTime(pid);
        if (now == started || now == 1) continue;  // that run may still go on
        expect(removeEntry(name), "an entry of an ended run is removed");
    }
}

// The studio's store.
void studioStore(const std::string& prefix) {
    qt::CredentialKeyVault vault(std::make_shared<qt::WindowsCredentialStore>(), QString::fromStdString(prefix));
    const auto stored = [&](const char* label) {
        const auto r = vault.stored(label);
        return r.ok() ? (r.value() ? 1 : 0) : -1;
    };
    const std::string first = madeUpKey(), second = madeUpKey(), mark = ai::makeKeyMark(first);
    std::vector<ai::StoredCredential> mine;
    expect(stored("k1") == 0 && !vault.has("k1"), "studio: nothing is stored at first");
    expect(ai::storeNewCredential(vault, "k1", first, mine).ok(), "studio: a key is stored");
    expect(stored("k1") == 1 && vault.has("k1") && vault.holdsSecret("k1", first) && !vault.holdsSecret("k1", second), "studio: it is found and compared");
    expect(vault.holdsMarked("k1", mark) == true && vault.holdsMarked("k1", ai::makeKeyMark(second)) == false, "studio: it is compared with a check value");
    expect(vault.holdsSecret("K1", first), "studio: names that differ only in case are one entry in Windows");
    const auto other = ai::storeNewCredential(vault, "k1", second, mine);
    expect(!other.ok() && other.error().code == "keyring.label_stored" && vault.holdsSecret("k1", first), "studio: another key does not replace it");
    expect(ai::takeBackCredentials(vault, mine).empty() && stored("k1") == 0, "studio: it is removed");

    // A damaged value, written past the program's check of a key.
    std::string damaged = "damaged";
    std::wstring name = wide(prefix + "k2");
    CREDENTIALW c{};
    c.Type = CRED_TYPE_GENERIC;
    c.TargetName = name.data();
    c.CredentialBlobSize = static_cast<DWORD>(damaged.size());
    c.CredentialBlob = reinterpret_cast<LPBYTE>(damaged.data());
    c.Persist = CRED_PERSIST_SESSION;
    expect(CredWriteW(&c, 0) != FALSE, "studio: a damaged value is planted");
    const auto over = ai::storeNewCredential(vault, "k2", second, mine);
    expect(!vault.has("k2") && stored("k2") == 1 && !over.ok() && over.error().code == "keyring.label_stored", "studio: a damaged value counts as stored and stays");
    const auto gone = vault.remove("k2");
    expect(gone.ok() && gone.value() && stored("k2") == 0, "studio: the damaged value is removed");
}

// The store of the midigenesis program, through its commands. A lost record leaves the key in the store.
void programStore(const std::string& prefix, const std::string& program, const fs::path& work) {
    const fs::path record = work / "ring.json";
    platform::BoundedOptions o;
    o.timeoutSeconds = 30;
    o.cwd = work;
    o.env = {{"MIDIGENESIS_KEYRING_TEST_PREFIX", prefix}, {"MIDIGENESIS_KEYRING_TEST_LEDGER", ""}, {"MIDIGENESIS_KEYRING_TEST_REAL_STORE", pathToUtf8(work)}};
    const auto keys = [&](std::vector<std::string> args, const std::string& key = {}) {
        args.insert(args.begin(), {"studio", "keys"});
        args.insert(args.end(), {"--ledger", pathToUtf8(record), "--json"});
        o.stdinText = key;
        return platform::runBounded(program, args, o);
    };
    const auto is = [](const platform::BoundedResult& r, int code, const std::string& text) {
        return r.kind == platform::RunKind::Exited && r.exitCode == code && r.out.find(text) != std::string::npos;
    };
    const auto lose = [&] {
        std::error_code ec;
        expect(fs::remove(record, ec), "program: the record is removed");
    };
    qt::CredentialKeyVault studio(std::make_shared<qt::WindowsCredentialStore>(), QString::fromStdString(prefix));
    const std::string first = madeUpKey(), second = madeUpKey();
    const std::vector<std::string> add{"add", "k1", "--key-from", "stdin"};
    expect(is(keys(add, first), 0, "\"stored\"") && studio.holdsSecret("k1", first), "program: a key is stored, and the studio's store finds it");
    expect(is(keys({"list"}), 0, "\"credential_present\""), "program: the list asks the store");
    expect(is(keys({"add", "k3", "--key-from", "stdin"}, "sk-ant-live-" + randomHex(40)), 5, "cred.test_keys_only") && !studio.has("k3"),
           "program: a key without the mark of a made-up key is refused");
    lose();
    expect(is(keys(add, second), 7, "keyring.label_stored") && studio.holdsSecret("k1", first), "program: another key does not replace it");
    expect(is(keys(add, first), 0, "was already stored under"), "program: the same key is accepted");
    expect(is(keys({"remove", "k1"}), 0, "\"removed\"") && !studio.has("k1"), "program: it is compared and removed");
}
}  // namespace

MG_TEST_MAIN_ARGS(windows_real_store_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (!ai::noLiveCalls() || !((mode == "clean" && argc == 2) || (mode == "check" && argc == 4))) {
        std::printf("usage: windows_real_store_check check <midigenesis_ws> <work dir> | clean, with MG_NO_LIVE_CALLS=1\n");
        return 2;
    }
    cleanEndedRuns();
    if (mode == "check") {
        const std::string run = kRoot + std::to_string(GetCurrentProcessId()) + "-" + std::to_string(startTime(GetCurrentProcessId())) + "-" + randomHex(16) + "/";
        expect(ai::isTestCredentialTarget(run + "studio/k1"), "the names are test names");
        const fs::path work = pathFromUtf8(argv[3]);
        std::error_code ec;
        fs::remove_all(work, ec);
        fs::create_directories(work, ec);
        if (!g_fail) {
            studioStore(run + "studio/");
            programStore(run + "program/", argv[2], work);
        }
        const auto left = namesBelow(run);
        expect(left.empty() || g_fail, "the checks removed their own entries");
        for (const auto& name : left) (void)removeEntry(name);
        expect(namesBelow(run).empty(), "nothing is left behind");
    }
    if (g_fail) return 1;
    std::printf("windows_real_store_check: OK %s\n", mode.c_str());
    return 0;
}
#endif
