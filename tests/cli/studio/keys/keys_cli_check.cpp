// MG-872: studio keys list|add|remove|caps through the hosts.
//   r6_studio_keys_cli_check cli <midigenesis_ws> <midigenesis_studio_core> <work dir> <transcript file>
//       cli.r6_studio_keys: the ten scenarios of spec User Story 1 against midigenesis_ws (isolated credential prefix
//       MidiGenesis/test/<random>/ring/ and a scratch ledger), the Qt-free host refusals, and an in-process host double
//       for --key-from clipboard (fake vault, fake clipboard: the person's clipboard is never read).
//   r6_studio_keys_cli_check redaction <midigenesis_ws> <midigenesis_studio_core> <work dir> <report file>
//       cli.r6_studio_keys_redaction: planted fake keys through every command and refusal; every stdout, stderr, JSON
//       envelope, the ledger file and the run log are scanned for each key and each 8-character run of one; a positive
//       control proves the scanner.
//   r6_studio_keys_cli_check import <midigenesis_ws> <midigenesis_studio_core> <work dir> <transcript file>
//       cli.r6_studio_keys_import (chore C34): studio keys import --file on planted key files of fake keys under the
//       isolated credential prefix: counts (imported, skipped duplicate, refused), refusals by line number only, no key
//       character at all (MG-4535: no `masked` field; no 4-character window of a key in any output, the ledger or the log),
//       duplicates skipped (within the file and against the vault), the ring limit, --dry-run, and the
//       source file untouched (sha256 and modification time before and after).
// Fake keys are generated here (never real, never in fixtures). No network. Prints "r6_studio_keys_cli_check: OK <mode>".
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "studio_core.h"

#if !defined(_WIN32)
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;
namespace ai = mg::ai;
using mg::Json;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                     \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            ++g_failures;                                                                      \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                      \
    } while (0)

std::string hex(std::size_t n) {
    static std::random_device rd;
    static const char* d = "0123456789abcdef";
    std::string s;
    for (std::size_t i = 0; i < n; ++i) s += d[rd() % 16];
    return s;
}

std::string fakeKey() { return "sk-ant-test-" + hex(40); }
// MG-4535: a fake key whose tail alternates letters and digits that no output, ledger or log text forms by chance, so a scan
// for each 4-character window of the tail proves that no part of a key is shown.
std::string scanKey() {
    static std::random_device rd;
    static const char* letters = "QXZJKVWY";
    static const char* digits = "23456789";
    std::string s = "sk-ant-test-";
    for (int i = 0; i < 40; ++i) s += i % 2 == 0 ? letters[rd() % 8] : digits[rd() % 8];
    return s;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void writeFile(const fs::path& p, const std::string& s) {
    std::ofstream o(p, std::ios::binary);
    o << s;
}

std::string quoteArg(const std::string& s) {
    std::string o = "\"";
    for (char c : s) o += c == '"' ? std::string("\\\"") : std::string(1, c);
    return o + "\"";
}

struct Proc {
    int exit = -1;
    std::string out, err;
    Json env;
    bool parsed = false;
    std::string code() const { return env["error"]["code"].asString(); }
};

fs::path g_work;
int g_counter = 0;

// Runs exe with args; `stdinText` is fed on standard input (through a scratch file that is deleted at once).
Proc runProc(const std::string& exe, const std::vector<std::string>& args, const std::string& stdinText = {}) {
    const fs::path in = g_work / ("in" + std::to_string(++g_counter) + ".txt");
    const fs::path err = g_work / ("err" + std::to_string(g_counter) + ".txt");
    writeFile(in, stdinText);
    std::string cmd = quoteArg(exe);
    for (const auto& a : args) cmd += " " + quoteArg(a);
    cmd += " < " + quoteArg(in.string()) + " 2> " + quoteArg(err.string());
    Proc r;
#ifdef _WIN32
    FILE* p = _popen(("\"" + cmd + "\"").c_str(), "rb");
#else
    FILE* p = popen(cmd.c_str(), "r");
#endif
    if (p) {
        char buf[8192];
        std::size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, p)) > 0) r.out.append(buf, n);
#ifdef _WIN32
        r.exit = _pclose(p);
#else
        // pclose returns a wait status; the checks compare exit codes (docs/lab/macos.md MAC-TEST-011 class).
        const int status = pclose(p);
        r.exit = status == -1 ? -1 : WIFEXITED(status) ? WEXITSTATUS(status) : 128 + (WIFSIGNALED(status) ? WTERMSIG(status) : 0);
#endif
    }
    r.err = readFile(err);
    std::error_code ec;
    fs::remove(in, ec);
    fs::remove(err, ec);
    auto j = Json::parse(r.out);
    if (j.ok()) {
        r.env = j.value();
        r.parsed = true;
    }
    return r;
}

// ---------------- scratch credentials ----------------
std::string g_prefix;

// MG-4831: midigenesis_ws keeps the made-up keys of a test run in the folder "<test ledger>.test-vault" on every platform, one
// file per key named by the first 32 hex characters of the SHA-256 of prefix and label (src/cli_ws/studio_host.cpp). Only file
// names are used here. The folder lies in the work folder, so a killed test leaves nothing in this computer's key store.
fs::path scratchVault() {
    const char* ledger = std::getenv("MIDIGENESIS_KEYRING_TEST_LEDGER");
    return ledger && *ledger ? mg::pathFromUtf8(std::string(ledger) + ".test-vault") : fs::path();
}

bool credentialExists(const std::string& label) {
    std::error_code ec;
    return !scratchVault().empty() && fs::exists(scratchVault() / mg::sha256Hex(g_prefix + label).substr(0, 32), ec);
}

int scratchCredentialCount() {
    std::error_code ec;
    const fs::path dir = scratchVault();
    return dir.empty() || !fs::is_directory(dir, ec) ? 0 : static_cast<int>(std::distance(fs::directory_iterator(dir, ec), fs::directory_iterator()));
}

void setEnv(const char* k, const std::string& v) {
#ifdef _WIN32
    _putenv_s(k, v.c_str());
#else
    setenv(k, v.c_str(), 1);
#endif
}

const Json* keyOf(const Json& list, const std::string& label) {
    for (const auto& k : list["keys"].asArray())
        if (k["label"].asString() == label) return &k;
    return nullptr;
}

bool approx(double a, double b) { return a - b < 1e-7 && b - a < 1e-7; }

// ---------------- transcript ----------------
std::vector<std::string> g_transcript;
void note(const std::vector<std::string>& args, const Proc& p, const std::string& extra = {}) {
    std::string line = "studio";
    for (std::size_t i = 1; i < args.size(); ++i) {
        std::string a = args[i];
        const std::string w = g_work.generic_string();
        for (std::size_t pos; (pos = a.find(w)) != std::string::npos;) a.replace(pos, w.size(), "{work}");
        if (a.rfind("sk-", 0) == 0) a = "<fake key text>";
        if (a.rfind("--key=", 0) == 0) a = "--key=<fake key text>";
        line += " " + a;
    }
    line += "  -> exit " + std::to_string(p.exit);
    if (p.parsed && !p.env["ok"].asBool()) line += " " + p.code();
    if (!extra.empty()) line += "  " + extra;
    g_transcript.push_back(line);
}

// ---------------- in-process host double (clipboard path) ----------------
class FakeVault : public ai::KeyVault {
public:
    mg::Status put(const std::string& label, const std::string& secret) override {
        auto v = ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        keys[label] = v.value();
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override { return keys.erase(label) > 0; }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        const auto it = keys.find(label);
        return it == keys.end() ? std::nullopt : std::optional<bool>(ai::keyHasMark(it->second, mark));
    }
    std::map<std::string, std::string> keys;
};

void hostDouble(const fs::path& dir) {
    auto vault = std::make_shared<FakeVault>();
    std::string clip = fakeKey();
    mg::studio::Host host;
    host.program = "host-double";
    host.keyRing = [&]() -> mg::Result<mg::studio::KeyRingAccess> {
        mg::studio::KeyRingAccess a;
        a.vault = vault;
        a.defaultLedger = (dir / "double-ledger.json").string();
        a.readClipboard = [&]() -> mg::Result<std::string> { return clip; };
        return a;
    };
    auto run = [&](std::vector<std::string> args) {
        std::ostringstream out, err;
        std::istringstream in;
        const int code = mg::studio::run(args, host, out, err, in);
        Proc p;
        p.exit = code;
        p.out = out.str();
        p.err = err.str();
        auto j = Json::parse(p.out);
        if (j.ok()) {
            p.env = j.value();
            p.parsed = true;
        }
        return p;
    };
    const std::string key = clip;
    Proc a = run({"studio", "keys", "add", "clip1", "--key-from", "clipboard", "--json"});
    EXPECT(a.exit == 0 && vault->keys["clip1"] == key, "host double: --key-from clipboard stores the clipboard key");
    EXPECT(a.out.find(key.substr(12, 8)) == std::string::npos && a.err.find(key.substr(12, 8)) == std::string::npos,
           "host double: the clipboard key is not printed");
    note({"studio", "keys", "add", "clip1", "--key-from", "clipboard", "--json"}, a, "(in-process host double, fake clipboard)");
    clip.clear();
    Proc e = run({"studio", "keys", "add", "clip2", "--key-from", "clipboard", "--json"});
    EXPECT(e.exit == 5 && e.code() == "cred.empty" && !vault->has("clip2"), "host double: an empty clipboard exits 5 cred.empty");
    note({"studio", "keys", "add", "clip2", "--key-from", "clipboard", "--json"}, e, "(empty fake clipboard)");
}

// ---------------- modes ----------------
int modeCli(const std::string& ws, const std::string& core, const fs::path& transcript) {
    const std::string ledger = (g_work / "keyring-ledger.json").string();
    setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", ledger);
    auto runWs = [&](std::vector<std::string> args, const std::string& in = {}) {
        Proc p = runProc(ws, args, in);
        note(args, p);
        return p;
    };
    auto list = [&]() { return runWs({"studio", "keys", "list", "--json"}); };

    // 1. add k1 from standard input.
    Proc p = runWs({"studio", "keys", "add", "k1", "--key-from", "stdin", "--json"}, fakeKey() + "\n");
    EXPECT(p.exit == 0 && p.env["result"]["label"].asString() == "k1" && approx(p.env["result"]["cap_usd"].asDouble(), 200.0) &&
               p.env["result"]["active"].asString() == "k1",
           "1: add k1 exits 0 with cap 200 USD and active k1");
    EXPECT(credentialExists("k1"), "1: the k1 credential is in secure storage under the scratch target");
    // 2. three keys listed.
    EXPECT(runWs({"studio", "keys", "add", "k2", "--key-from", "stdin", "--json"}, fakeKey()).exit == 0, "2: add k2");
    EXPECT(runWs({"studio", "keys", "add", "k3", "--key-from", "stdin", "--json"}, fakeKey()).exit == 0, "2: add k3");
    p = list();
    EXPECT(p.exit == 0 && p.env["result"]["keys"].size() == 3, "2: list shows three keys");
    for (const char* l : {"k1", "k2", "k3"}) {
        const Json* k = keyOf(p.env["result"], l);
        EXPECT(k && (*k)["cap_usd"].isNumber() && (*k)["spent_usd"].isNumber() && (*k)["reserved_usd"].isNumber() &&
                   (*k)["remaining_usd"].isNumber() && (*k)["active"].isBool() && (*k)["exhausted"].isBool() && (*k)["removed"].isBool() &&
                   (*k)["credential_present"].asBool(),
               std::string("2: list fields of ") + l);
    }
    EXPECT(approx(p.env["result"]["combined_cap_usd"].asDouble(), 1000.0) && p.env["result"]["combined_spent_usd"].isNumber() &&
               p.env["result"]["combined_remaining_usd"].isNumber() && p.env["result"]["rollovers"].isArray(),
           "2: combined cap 1000 USD (chore C32), combined spent/remaining and the rollover log");
    // 3. caps.
    p = runWs({"studio", "keys", "caps", "k1", "--cap-usd", "50", "--json"});
    EXPECT(p.exit == 0 && approx(p.env["result"]["cap_usd"].asDouble(), 50.0), "3: cap 50 USD");
    p = runWs({"studio", "keys", "caps", "k1", "--cap-usd", "250", "--json"});
    EXPECT(p.exit == 7 && p.code() == "keyring.cap_above_default", "3: 250 USD without --owner-override exits 7");
    EXPECT(approx((*keyOf(list().env["result"], "k1"))["cap_usd"].asDouble(), 50.0), "3: the refused cap changed nothing");
    p = runWs({"studio", "keys", "caps", "k1", "--cap-usd", "250", "--owner-override", "--json"});
    EXPECT(p.exit == 0 && approx(p.env["result"]["cap_usd"].asDouble(), 250.0), "3: 250 USD with --owner-override exits 0");
    p = runWs({"studio", "keys", "caps", "k1", "--cap-usd", "0", "--json"});
    EXPECT(p.exit == 5, "3: a cap of 0 exits 5");
    // 4. combined cap fixed.
    p = runWs({"studio", "keys", "caps", "--combined-usd", "600", "--json"});
    EXPECT(p.exit == 7 && p.code() == "studio.keys.combined_cap_fixed", "4: --combined-usd exits 7");
    EXPECT(approx(list().env["result"]["combined_cap_usd"].asDouble(), 1000.0), "4: the combined cap stays 1000 USD");
    // 5. remove k2 with spend.
    {
        auto l = ai::loadKeyRingLedger(ledger);
        EXPECT(l.ok(), "5: ledger readable");
        if (l.ok()) {
            auto led = l.value();
            led.find("k2")->spentMicros = 1'234'567;
            EXPECT(ai::saveKeyRingLedger(ledger, led).ok(), "5: spend planted on k2");
        }
    }
    p = runWs({"studio", "keys", "remove", "k2", "--json"});
    EXPECT(p.exit == 0 && p.env["result"]["removed"].asBool(), "5: remove k2 exits 0");
    EXPECT(!credentialExists("k2"), "5: the k2 credential is deleted");
    p = list();
    {
        const Json* k2 = keyOf(p.env["result"], "k2");
        EXPECT(k2 && (*k2)["removed"].asBool() && approx((*k2)["spent_usd"].asDouble(), 1.234567) && !(*k2)["credential_present"].asBool(),
               "5: k2 listed as removed with its spend");
        EXPECT(p.env["result"]["combined_spent_usd"].asDouble() >= 1.234567 - 1e-7, "5: k2 spend counts in the combined spend");
    }
    // 6. a sixth live key.
    for (const char* l : {"k4", "k5", "k6"})
        EXPECT(runWs({"studio", "keys", "add", l, "--key-from", "stdin", "--json"}, fakeKey()).exit == 0, std::string("6: add ") + l);
    p = runWs({"studio", "keys", "add", "k7", "--key-from", "stdin", "--json"}, fakeKey());
    EXPECT(p.exit == 7 && p.code() == "keyring.too_many_keys" && !credentialExists("k7"), "6: a sixth key exits 7 and stores nothing");
    // 7. --key on the command line.
    const std::string onLine = fakeKey();
    for (const std::vector<std::string>& args : {std::vector<std::string>{"studio", "keys", "add", "k8", "--key", onLine, "--json"},
                                                 std::vector<std::string>{"studio", "keys", "add", "k8", "--key=" + onLine, "--json"}}) {
        p = runWs(args);
        EXPECT(p.exit == 2 && p.code() == "studio.keys.key_on_command_line", "7: --key exits 2");
        EXPECT(p.out.find(onLine.substr(12)) == std::string::npos && p.err.find(onLine.substr(12)) == std::string::npos,
               "7: the --key text appears nowhere");
    }
    EXPECT(!credentialExists("k8"), "7: nothing stored");
    // 8. empty or malformed input.
    p = runWs({"studio", "keys", "remove", "k6", "--json"});  // room for one more key
    EXPECT(p.exit == 0, "8: remove k6");
    p = runWs({"studio", "keys", "add", "k9", "--key-from", "stdin", "--json"}, "");
    EXPECT(p.exit == 5 && p.code() == "cred.empty" && !credentialExists("k9"), "8: empty standard input exits 5 cred.empty");
    p = runWs({"studio", "keys", "add", "k9", "--key-from", "stdin", "--json"}, "short");
    EXPECT(p.exit == 5 && p.code() == "cred.too_short" && !credentialExists("k9"), "8: a malformed key exits 5");
    p = runWs({"studio", "keys", "add", "k9", "--key-from", "stdin", "--json"}, "sk-ant-test with spaces 0123456789");
    EXPECT(p.exit == 5 && p.code() == "cred.bad_chars" && !credentialExists("k9"), "8: a key with spaces exits 5");
    p = runWs({"studio", "keys", "add", "sk-ant-pasted", "--key-from", "stdin", "--json"}, fakeKey());
    EXPECT(p.exit == 5 && p.code() == "keyring.bad_label", "8: a key-like label exits 5");
    // 9. the Qt-free host.
    for (const std::vector<std::string>& args :
         {std::vector<std::string>{"studio", "keys", "list", "--json"},
          std::vector<std::string>{"studio", "keys", "add", "k9", "--key-from", "stdin", "--json"},
          std::vector<std::string>{"studio", "keys", "remove", "k1", "--json"},
          std::vector<std::string>{"studio", "keys", "caps", "k1", "--cap-usd", "10", "--json"}}) {
        p = runProc(core, args, fakeKey());
        note(args, p, "(midigenesis_studio_core)");
        EXPECT(p.exit == 7 && p.code() == "studio.host.no_key_store", "9: the Qt-free host refuses with studio.host.no_key_store");
    }
    p = runProc(core, {"studio", "keys", "list", "--ledger", ledger, "--json"});
    note({"studio", "keys", "list", "--ledger", ledger, "--json"}, p, "(midigenesis_studio_core, read-only)");
    EXPECT(p.exit == 0 && keyOf(p.env["result"], "k1") && !(*keyOf(p.env["result"], "k1"))["credential_present"].asBool(),
           "9: keys list --ledger on the Qt-free host is read-only with credential_present false");
    // 10. a scripted MG-871 rollover in the ledger.
    {
        auto l = ai::loadKeyRingLedger(ledger);
        EXPECT(l.ok(), "10: ledger readable");
        if (l.ok()) {
            ai::KeyRingSession s(l.value(), [&](const ai::KeyRingLedger& x) { return ai::saveKeyRingLedger(ledger, x); }, {}, {},
                                 [] { return std::string("2026-12-06T10:00:00.000Z"); });
            s.setCredentialCheck([](const std::string&) { return true; });
            EXPECT(s.creditExhausted("k1", std::string(64, 'c'), 3702, true).ok(), "10: scripted credit-exhausted rollover");
        }
    }
    p = list();
    {
        bool found = false;
        for (const auto& r : p.env["result"]["rollovers"].asArray())
            found = found || (r["reason"].asString() == "credit_exhausted" && r["from"].asString() == "k1" && r["to"].asString() == "k3" &&
                              r["at"].asString() == "2026-12-06T10:00:00.000Z" && r["spent_micros"].isObject());
        EXPECT(found, "10: the rollover log shows time, from, to, reason and spent per key");
        // MG-1377 FR-012: the refused request is listed, with its documented fields and no request hash
        const Json& refused = p.env["result"]["carryovers"];
        EXPECT(refused.isArray() && refused.size() == 1, "10: one request refused for credit is listed");
        if (refused.size() == 1) {
            const Json& row = refused.asArray()[0];
            EXPECT(row.asObject().size() == 10 && row["id"].asString() == "co-1" && row["from"].asString() == "k1" && row["to"].asString() == "k3" &&
                       row["state"].asString() == "open" && approx(row["released_usd"].asDouble(), 0.003702),
                   "10: its keys, state and released amount");
        }
        EXPECT(p.env.dump().find(std::string(64, 'c')) == std::string::npos, "10: no request hash in the list");
        EXPECT(p.env["result"]["active"].asString() == "k3" && (*keyOf(p.env["result"], "k1"))["exhausted"].asBool(), "10: k3 active, k1 exhausted");
    }
    p = runWs({"studio", "keys", "caps", "k1", "--clear-exhausted", "--json"});
    EXPECT(p.exit == 0 && !p.env["result"]["exhausted"].asBool(), "10: --clear-exhausted clears the mark");
    p = runWs({"studio", "keys", "terms", "k1", "--version", "2026-11-01", "--source", "terms-page", "--json"});
    EXPECT(p.exit == 0 && p.env["result"]["terms"]["version"].asString() == "2026-11-01" && p.env["result"]["terms"]["source"].asString() == "terms-page" &&
               !p.env["result"]["terms"]["recorded_at"].asString().empty(),
           "10: keys terms answers with the terms it recorded");

    // 11. MG-4683 T019: the ledger is lost, the key store is not. The host's own store answers.
    {
        const std::string first = fakeKey();
        const auto lose = [&] {
            std::error_code ec;
            EXPECT(fs::remove(ledger, ec), "11: the scratch ledger is removed");
        };
        lose();
        EXPECT(runWs({"studio", "keys", "add", "m1", "--key-from", "stdin", "--json"}, first).exit == 0, "11: a free label is taken");
        lose();
        p = runWs({"studio", "keys", "add", "m1", "--key-from", "stdin", "--json"}, fakeKey());
        EXPECT(p.exit == 7 && p.code() == "keyring.label_stored" && credentialExists("m1"), "11: another key under a stored label exits 7");
        p = runWs({"studio", "keys", "add", "m1", "--key-from", "stdin", "--json"}, first);
        EXPECT(p.exit == 0 && p.out.find("was already stored under") != std::string::npos, "11: the first key is still the stored one");
    }

    // 12. MG-4831: the test key store takes only made-up keys, and only a test run opens it.
    {
        const int before = scratchCredentialCount();
        EXPECT(before > 0, "12: the test's keys are in the test's own folder");
        const std::string unmarked = "sk-ant-live-" + hex(40);  // made up too, but without the mark of a made-up key
        const auto nowhere = [&](const Proc& q) {
            EXPECT(q.out.find(unmarked.substr(12)) == std::string::npos && q.err.find(unmarked.substr(12)) == std::string::npos, "12: the refusal shows no key");
            for (const auto& e : fs::recursive_directory_iterator(g_work))
                if (e.is_regular_file()) EXPECT(readFile(e.path()).find(unmarked.substr(12)) == std::string::npos, "12: no file holds the key");
        };
        p = runWs({"studio", "keys", "add", "real", "--key-from", "stdin", "--json"}, unmarked);
        EXPECT(p.exit == 5 && p.code() == "cred.test_keys_only" && scratchCredentialCount() == before, "12: add refuses a key without the mark");
        nowhere(p);
        const fs::path file = g_work / "unmarked.txt";
        writeFile(file, unmarked + "\n");
        p = runWs({"studio", "keys", "import", "--file", file.string(), "--label-prefix", "real", "--json"});
        fs::remove(file);
        EXPECT(p.out.find("cred.test_keys_only") != std::string::npos && scratchCredentialCount() == before, "12: import refuses a key without the mark");
        nowhere(p);
        EXPECT(!keyOf(list().env["result"], "real") && !keyOf(list().env["result"], "real-1"), "12: the ring has no entry for it");

        // Whoever sees a test store is told so, so a made-up key can't pass for a real one.
        EXPECT(runWs({"studio", "keys", "list", "--json"}).out.find("this is a test key store") != std::string::npos, "12: the list names the test store");

        // Each case leaves out what opens the store; none may reach this computer's store, so the made-up prefix stays set.
        setEnv("MG_NO_LIVE_CALLS", "0");
        p = runWs({"studio", "keys", "add", "other", "--key-from", "stdin", "--json"}, fakeKey());
        setEnv("MG_NO_LIVE_CALLS", "1");
        EXPECT(p.exit == 7 && p.code() == "studio.host.no_key_store" && scratchCredentialCount() == before, "12: refused without the mark of a test run");
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", "");
        p = runWs({"studio", "keys", "add", "other", "--key-from", "stdin", "--ledger", ledger, "--json"}, fakeKey());
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", ledger);
        EXPECT(p.exit == 7 && p.code() == "studio.host.no_key_store" && scratchCredentialCount() == before, "12: refused without a test record");
        // The real-store setting beside a test record changes nothing: the key goes into the test's folder.
        setEnv("MIDIGENESIS_KEYRING_TEST_REAL_STORE", g_work.string());
        p = runWs({"studio", "keys", "remove", "m1", "--json"});
        setEnv("MIDIGENESIS_KEYRING_TEST_REAL_STORE", "");
        EXPECT(p.exit == 0 && scratchCredentialCount() == before - 1 && !credentialExists("m1"), "12: a test record always means the test's folder");
    }

    // 13. MG-4831: a test store opens only records inside the test's own folder. Every record here is made up; the "person's"
    // lies where the studio would keep it, below a planted folder.
    {
        const fs::path own = g_work / "own", person = own / "person";
#ifdef __APPLE__
        const fs::path studio = person / "Library" / "Application Support" / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json";
#elif defined(_WIN32)
        const fs::path studio = person / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json";
#else
        const fs::path studio = person / ".local" / "share" / "MidiGenesis" / "MidiGenesis Studio" / "keyring-ledger.json";
#endif
        ai::KeyRingLedger planted;
        EXPECT(ai::addKey(planted, "theirs", 7'000'000).ok(), "13: the planted record");
        const fs::path outside = g_work / "outside.json", inside = own / "second.json";
        for (const auto& f : {outside, inside, studio}) EXPECT(ai::saveKeyRingLedger(f.string(), planted).ok(), "13: save a planted record");
        const std::string before = readFile(outside);
        const char* names[] = {"LOCALAPPDATA", "HOME", "XDG_DATA_HOME"};
        std::string was[3];
        for (int i = 0; i < 3; ++i) {
            const char* v = std::getenv(names[i]);
            was[i] = v ? v : "";
            setEnv(names[i], i == 2 ? std::string() : person.string());
        }
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", (own / "ring.json").string());
        const auto refused = [&](const std::vector<std::string>& extra, const std::string& what) {
            const std::vector<std::vector<std::string>> commands{{"list"}, {"caps", "theirs", "--cap-usd", "5"}, {"remove", "theirs", "--confirm-delete"},
                                                                 {"terms", "theirs", "--version", "v1", "--source", "planted"}, {"add", "mine", "--key-from", "stdin"}};
            for (const auto& c : commands) {
                std::vector<std::string> args{"studio", "keys"};
                args.insert(args.end(), c.begin(), c.end());
                args.insert(args.end(), extra.begin(), extra.end());
                args.push_back("--json");
                const Proc q = runWs(args, c[0] == "add" ? fakeKey() : std::string());
                EXPECT(q.exit == 7 && q.code() == "keyring.test_record_only" && q.out.find("theirs") == std::string::npos, "13: " + c[0] + " refuses " + what);
            }
        };
        refused({"--ledger", outside.string()}, "a record outside the test's folder");
        refused({"--ledger", (own / ".." / "outside.json").string()}, "the way out of the test's folder");
        refused({"--ledger", studio.string()}, "the person's record, also inside the test's folder");
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", studio.string());
        refused({}, "the person's record as the test's record");
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", (own / "ring.json").string());
        EXPECT(readFile(outside) == before && readFile(studio) == before, "13: the refused records keep their bytes");
        p = runWs({"studio", "keys", "list", "--ledger", inside.string(), "--json"});
        EXPECT(p.exit == 0 && p.out.find("theirs") != std::string::npos, "13: another record inside the test's folder is opened");
        for (int i = 0; i < 3; ++i) setEnv(names[i], was[i]);
        setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", ledger);
    }

    hostDouble(g_work);

    // The ledger never holds key text: it has labels and amounts only (checked in depth by the redaction mode).
    std::ofstream t(transcript, std::ios::binary);
    t << "# MG-872 cli.r6_studio_keys transcript (labels and amounts only; paths as {work})\n";
    for (const auto& l : g_transcript) t << l << "\n";
    return 0;
}

int hits(const std::string& text, const std::vector<std::string>& keys) {
    int n = 0;
    for (const auto& k : keys)
        for (std::size_t i = 0; i + 8 <= k.size(); ++i)
            if (text.find(k.substr(i, 8)) != std::string::npos) ++n;
    return n;
}

int modeRedaction(const std::string& ws, const std::string& core, const fs::path& report) {
    const std::string ledger = (g_work / "keyring-ledger.json").string();
    setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", ledger);
    std::vector<std::string> keys;
    for (int i = 0; i < 4; ++i) keys.push_back(fakeKey());
    std::string captured;  // every stdout and stderr
    std::string log;
    int runs = 0;
    auto go = [&](const std::string& exe, const std::vector<std::string>& args, const std::string& in = {}) {
        Proc p = runProc(exe, args, in);
        ++runs;
        captured += p.out + "\n" + p.err + "\n";
        std::string line = "run";
        for (std::size_t i = 1; i < args.size(); ++i) line += " " + std::string(args[i].rfind("sk-", 0) == 0 || args[i].rfind("--key=", 0) == 0 ? "<key>" : args[i]);
        log += line + " -> " + std::to_string(p.exit) + " " + p.out + p.err + "\n";
        return p;
    };
    EXPECT(go(ws, {"studio", "keys", "add", "r1", "--key-from", "stdin", "--json"}, keys[0]).exit == 0, "add r1");
    EXPECT(go(ws, {"studio", "keys", "add", "r2", "--key-from", "stdin"}, keys[1] + "\r\n").exit == 0, "add r2 (text output)");
    EXPECT(go(ws, {"studio", "keys", "add", "r3", "--key-from", "stdin", "--cap-usd", "10", "--json"}, keys[2]).exit == 0, "add r3");
    go(ws, {"studio", "keys", "add", "r1", "--key-from", "stdin", "--json"}, keys[3]);           // duplicate label
    go(ws, {"studio", "keys", "add", "r4", "--key-from", "stdin", "--json"}, keys[3] + " x");    // bad chars around a key
    go(ws, {"studio", "keys", "add", "r4", "--key-from", "stdin", "--json"}, keys[3].substr(0, 12));  // too short
    go(ws, {"studio", "keys", "add", "r4", "--key", keys[3], "--json"});
    go(ws, {"studio", "keys", "add", "r4", "--key=" + keys[3]});
    go(ws, {"studio", "keys", "add", keys[3], "--key-from", "stdin", "--json"}, keys[3]);       // a key as the label
    go(ws, {"studio", "keys", "add", "r4", "--key-from", "stdin", "--dry-run", "--json"}, keys[3]);
    go(ws, {"studio", "keys", "list", "--json"});
    go(ws, {"studio", "keys", "list"});
    go(ws, {"studio", "keys", "caps", "r1", "--cap-usd", "250", "--json"});
    go(ws, {"studio", "keys", "caps", "r1", "--cap-usd", "20", "--json"});
    go(ws, {"studio", "keys", "caps", "--combined-usd", "1", "--json"});
    go(ws, {"studio", "keys", "remove", "r2", "--json"});
    go(ws, {"studio", "keys", "remove", "r2", "--json"});
    go(ws, {"studio", "keys", "list", "--json"});
    go(ws, {"studio", "--help", "--json"});
    go(core, {"studio", "keys", "add", "r5", "--key-from", "stdin", "--json"}, keys[3]);
    go(core, {"studio", "keys", "add", "r5", "--key", keys[3], "--json"});
    EXPECT(credentialExists("r1") && credentialExists("r3") && !credentialExists("r2") && !credentialExists("r4"), "credentials as expected");

    const fs::path logFile = g_work / "run.log";
    writeFile(logFile, log);
    struct Scanned {
        std::string name, bytes;
    };
    std::vector<Scanned> scanned{{"stdout and stderr of every run", captured}, {"keyring-ledger.json", readFile(ledger)}, {"run.log", readFile(logFile)}};
    EXPECT(hits("control " + keys[1] + " text", keys) > 0, "positive control: the scanner finds a planted key");
    Json rep = Json::object();
    rep["format"] = "mg.r6.studio_keys_redaction_scan/1";
    rep["planted_keys"] = Json(static_cast<std::int64_t>(keys.size()));
    rep["window"] = 8;
    rep["runs"] = runs;
    Json files = Json::array();
    int total = 0;
    for (const auto& s : scanned) {
        const int h = hits(s.bytes, keys);
        total += h;
        Json f = Json::object();
        f["name"] = s.name;
        f["bytes"] = Json(static_cast<std::int64_t>(s.bytes.size()));
        f["hits"] = h;
        files.push(f);
        EXPECT(!s.bytes.empty(), s.name + " captured");
        EXPECT(h == 0, "planted key material in " + s.name);
    }
    rep["scanned"] = files;
    rep["total_hits"] = total;
    writeFile(report, rep.dump(2) + "\n");
    return 0;
}


// ---------------- chore C34: keys import ----------------
int modeImport(const std::string& ws, const std::string& core, const fs::path& transcript) {
    const std::string ledger = (g_work / "keyring-ledger.json").string();
    setEnv("MIDIGENESIS_KEYRING_TEST_LEDGER", ledger);
    auto runWs = [&](std::vector<std::string> args) {
        Proc p = runProc(ws, args);
        note(args, p);
        return p;
    };
    std::vector<std::string> keys;
    for (int i = 0; i < 6; ++i) keys.push_back(scanKey());
    const std::string marker = "zzMALFORMEDmarker" + hex(8);
    // Line numbers: 1 comment, 2 bare key, 3 blank, 4 e-mail line, 5 its key, 6 "email key", 7 duplicate of line 2,
    // 8 two non-key words (malformed), 9 too short, 10 "email,key" CRLF.
    const std::string fileText = "# planted fake keys (never real)\n" + keys[0] + "\n\nacct-a@fixture.invalid\n" + keys[1] + "\nacct-b@fixture.invalid " +
                                 keys[2] + "\n" + keys[0] + "\n" + marker + " " + marker + "x\nshort\r\nacct-c@fixture.invalid," + keys[3] + "\r\n";
    const fs::path file = g_work / "planted-keys.txt";
    writeFile(file, fileText);
    const std::string shaBefore = mg::sha256Hex(readFile(file));
    std::error_code ec;
    const auto mtimeBefore = fs::last_write_time(file, ec);
    std::string captured;

    Proc p = runWs({"studio", "keys", "import", "--file", file.string(), "--json"});
    captured += p.out + p.err;
    const Json& r = p.env["result"];
    EXPECT(p.exit == 0 && p.env["ok"].asBool(), "1: import exits 0");
    EXPECT(r["counts"]["imported"].asInt() == 4 && r["counts"]["skipped_duplicate"].asInt() == 1 && r["counts"]["refused"].asInt() == 2,
           "1: counts imported 4, skipped duplicate 1, refused 2");
    std::vector<std::string> labels;
    for (const auto& x : r["imported"].asArray()) labels.push_back(x["label"].asString());
    EXPECT((labels == std::vector<std::string>{"key-1", "key-2", "key-3", "key-4"}), "1: labels key-1..key-4 in file order");
    for (std::size_t i = 0; i < r["imported"].size() && i < 4; ++i) {
        const Json& x = r["imported"].asArray()[i];
        EXPECT(!x.contains("masked") && x.asObject().size() == 3 && x.contains("line") && x.contains("label") && x.contains("cap_usd"),
               "1 (MG-4535): an imported line is named by line, label and cap only; no masked field and no fingerprint");
        EXPECT(approx(x["cap_usd"].asDouble(), 200.0), "1: the per-key cap 200 USD");
        EXPECT(credentialExists(labels[i]), "1: the credential is in secure storage under the scratch target");
    }
    EXPECT(r["imported"].size() == 4 && r["imported"].asArray()[0]["line"].asInt() == 2 && r["imported"].asArray()[3]["line"].asInt() == 10,
           "1: imported lines 2 and 10 named");
    EXPECT(r["skipped_duplicate"].size() == 1 && r["skipped_duplicate"].asArray()[0]["line"].asInt() == 7 &&
               r["skipped_duplicate"].asArray()[0]["duplicate_of"].asString() == "key-1",
           "1: line 7 skipped as a duplicate of key-1");
    EXPECT(r["refused"].size() == 2 && r["refused"].asArray()[0]["line"].asInt() == 8 &&
               r["refused"].asArray()[0]["code"].asString() == "keyring.import_malformed_line" && r["refused"].asArray()[1]["line"].asInt() == 9 &&
               r["refused"].asArray()[1]["code"].asString() == "cred.too_short",
           "1: lines 8 and 9 refused by line number and code");
    EXPECT(r["active"].asString() == "key-1", "1: the first imported key is active");
    EXPECT(captured.find(marker) == std::string::npos && captured.find("fixture.invalid") == std::string::npos,
           "1: no line content is echoed (malformed text, e-mails)");

    // 2. The same file again: every key is already in the vault.
    p = runWs({"studio", "keys", "import", "--file", file.string(), "--json"});
    captured += p.out + p.err;
    EXPECT(p.exit == 0 && p.env["result"]["counts"]["imported"].asInt() == 0 && p.env["result"]["counts"]["skipped_duplicate"].asInt() == 5 &&
               p.env["result"]["counts"]["refused"].asInt() == 2 && !p.env["result"]["stored"].asBool(),
           "2: a second import skips every key as a duplicate (4 against the vault, 1 within the file)");
    {
        auto l = ai::loadKeyRingLedger(ledger);
        EXPECT(l.ok() && l.value().liveKeys() == 4, "2: the ring still has 4 keys");
    }

    // 3. The ring limit: one more key fits (5 keys at most), the next is refused by its line number.
    const fs::path file2 = g_work / "planted-keys-2.txt";
    writeFile(file2, keys[4] + "\n" + keys[5] + "\n");
    p = runWs({"studio", "keys", "import", "--file", file2.string(), "--label-prefix", "imp", "--dry-run", "--json"});
    captured += p.out + p.err;
    EXPECT(p.exit == 0 && p.env["result"]["counts"]["imported"].asInt() == 1 && !p.env["result"]["stored"].asBool() && !credentialExists("imp-1"),
           "3: --dry-run checks but stores nothing");
    p = runWs({"studio", "keys", "import", "--file", file2.string(), "--label-prefix", "imp", "--json"});
    captured += p.out + p.err;
    EXPECT(p.exit == 0 && p.env["result"]["counts"]["imported"].asInt() == 1 && p.env["result"]["counts"]["refused"].asInt() == 1 &&
               p.env["result"]["refused"].asArray()[0]["line"].asInt() == 2 &&
               p.env["result"]["refused"].asArray()[0]["code"].asString() == "keyring.too_many_keys",
           "3: the fifth key is imported as imp-1, the sixth refused (keyring.too_many_keys, line 2)");
    EXPECT(credentialExists("imp-1") && !credentialExists("imp-2"), "3: only the fitting key is stored");

    // 4. Refusals before anything is stored.
    p = runWs({"studio", "keys", "import", "--file", (g_work / "absent.txt").string(), "--json"});
    EXPECT(p.exit == 3 && p.code() == "studio.io.key_file", "4: a missing file exits 3 studio.io.key_file");
    p = runWs({"studio", "keys", "import", "--json"});
    EXPECT(p.exit == 2, "4: no --file is a usage error");
    p = runWs({"studio", "keys", "import", "--file", file.string(), "--label-prefix", "sk-ant", "--json"});
    EXPECT(p.exit == 5 && p.code() == "keyring.bad_label", "4: a key-like label prefix is refused");
    p = runProc(core, {"studio", "keys", "import", "--file", file.string(), "--json"});
    note({"studio", "keys", "import", "--file", "{work}/planted-keys.txt", "--json"}, p, "(midigenesis_studio_core)");
    captured += p.out + p.err;
    EXPECT(p.exit == 7 && p.code() == "studio.host.no_key_store", "4: the Qt-free host refuses with studio.host.no_key_store");

    // 5. The source file is untouched: same bytes (sha256), same modification time, still there.
    EXPECT(fs::exists(file) && fs::exists(file2), "5: the key files still exist");
    EXPECT(mg::sha256Hex(readFile(file)) == shaBefore, "5: the key file's sha256 is unchanged");
    EXPECT(fs::last_write_time(file, ec) == mtimeBefore, "5: the key file's modification time is unchanged");

    // 6. MG-4535: no key character anywhere: every keys command's output (list too), the ledger and the log, 4-character windows
    // of each key's tail.
    {
        Proc l = runWs({"studio", "keys", "list", "--json"});
        captured += l.out + l.err;
        EXPECT(l.exit == 0, "6: studio keys list exits 0");
    }
    std::string logText;
    for (const auto& l : g_transcript) logText += l + "\n";
    const std::string ledgerText = readFile(ledger);
    int found = 0;
    for (const auto& k : keys)
        for (std::size_t i = std::string("sk-ant-test-").size(); i + 4 <= k.size(); ++i) {
            const std::string w = k.substr(i, 4);
            found += (captured.find(w) != std::string::npos) + (ledgerText.find(w) != std::string::npos) + (logText.find(w) != std::string::npos);
        }
    EXPECT(found == 0, "6 (MG-4535): no 4-character window of a planted key in any output, the ledger or the log (" + std::to_string(found) + " found)");
    std::ofstream t(transcript, std::ios::binary);
    t << "# chore C34 cli.r6_studio_keys_import transcript (labels, counts and line numbers only; paths as {work})\n";
    for (const auto& l : g_transcript) t << l << "\n";
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_keys_cli_check, int argc, char** argv) {
    if (argc < 6) {
        std::fprintf(stderr, "usage: r6_studio_keys_cli_check cli|redaction|import <midigenesis_ws> <midigenesis_studio_core> <work dir> <out file>\n");
        return 2;
    }
    const std::string mode = argv[1];
    g_work = mg::pathFromUtf8(argv[4]);
    std::error_code ec;
    fs::remove_all(g_work, ec);
    fs::create_directories(g_work, ec);
    g_prefix = "MidiGenesis/test/keys-" + hex(16) + "/ring/";
    setEnv("MIDIGENESIS_KEYRING_TEST_PREFIX", g_prefix);
    int rc = 2;
    try {  // MG-4741: the made-up keys go away also when a check throws
        if (mode == "cli") rc = modeCli(argv[2], argv[3], mg::pathFromUtf8(argv[5]));
        else if (mode == "redaction") rc = modeRedaction(argv[2], argv[3], mg::pathFromUtf8(argv[5]));
        else if (mode == "import") rc = modeImport(argv[2], argv[3], mg::pathFromUtf8(argv[5]));
    } catch (const std::exception& e) {
        EXPECT(false, e.what());
    }
    if (rc != 0 || g_failures) {
        std::printf("r6_studio_keys_cli_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_keys_cli_check: OK %s\n", mode.c_str());
    return 0;
}
