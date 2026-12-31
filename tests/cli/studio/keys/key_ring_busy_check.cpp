// MG-5239 (FR-008, FR-010, FR-011): while another program holds the key ring file, `studio keys add`, `import`, `caps`, `terms` and
// `remove` change nothing, leave no new secret behind and say why; `list` and the dry runs don't wait. The commands run in this process
// with a host double and a vault in memory. No key store of the machine is opened. Synthetic values only. Each busy command waits the
// full 5 seconds.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

class MemoryVault : public mg::ai::KeyVault {
public:
    std::map<std::string, std::string> keys;
    int writes = 0, removals = 0;
    mg::Status put(const std::string& label, const std::string& secret) override {
        ++writes;
        keys[label] = secret;
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override {
        ++removals;
        return keys.erase(label) > 0;
    }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
};

std::string bytesOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
}  // namespace

MG_TEST_MAIN_ARGS(key_ring_busy_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path dir = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const fs::path file = dir / "ledger.json";
    auto vault = std::make_shared<MemoryVault>();
    mg::studio::Host host;
    host.program = "host-double";
    host.keyRing = [&]() -> mg::Result<mg::studio::KeyRingAccess> {
        mg::studio::KeyRingAccess a;
        a.vault = vault;
        a.defaultLedger = mg::pathToUtf8(file);
        return a;
    };
    struct Run {
        int exit = -1;
        std::string text;
        Json env;
    };
    const auto run = [&](std::vector<std::string> args, const std::string& input = {}) {
        args.insert(args.begin(), {"studio", "keys"});
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in(input);
        Run r;
        r.exit = mg::studio::run(args, host, out, err, in);
        r.text = out.str() + err.str();
        if (auto j = Json::parse(out.str()); j.ok()) r.env = j.value();
        return r;
    };
    const std::string first = "sk-ant-api03-fake-first-key-00000000\n", second = "sk-ant-api03-fake-second-key-0000000\n";
    const fs::path keyFile = dir / "import.txt";
    std::ofstream(keyFile, std::ios::binary) << second;
    check(run({"add", "k1", "--key-from", "stdin"}, first).exit == 0 && vault->writes == 1, "k1 is added while the file is free");
    const std::vector<std::vector<std::string>> changes = {
        {"add", "k2", "--key-from", "stdin"},
        {"import", "--file", mg::pathToUtf8(keyFile)},
        {"caps", "k1", "--cap-usd", "10"},
        {"terms", "k1", "--version", "2026-11-01", "--source", "terms-page"},
        {"remove", "k1"},
    };
    {
        const auto held = mg::ai::holdKeyRing(mg::pathToUtf8(file));
        check(held.ok(), "the test holds the file");
        const std::string before = bytesOf(file);
        for (const auto& args : changes) {
            const auto r = run(args, second);
            const Json& e = r.env["error"];
            check(r.exit != 0 && e["code"].asString() == "keyring.ledger_busy" &&
                      e["message"].asString() == "another program is using the key list; nothing was changed. Try again",
                  args[0] + " says that the file is in use, got " + r.text);
            check(bytesOf(file) == before && vault->writes == 1 && vault->removals == 0 && vault->keys.size() == 1, args[0] + " changes nothing");
        }
        const auto start = std::chrono::steady_clock::now();
        check(run({"list"}).exit == 0, "the list is shown");
        for (auto args : changes) {
            args.push_back("--dry-run");
            check(run(args, second).exit == 0, args[0] + " can be tried");
        }
        check(std::chrono::steady_clock::now() - start < std::chrono::seconds(4), "showing and trying don't wait");
        check(bytesOf(file) == before, "a trial changes nothing");
    }
    for (const auto& args : changes) check(run(args, second).exit == 0, args[0] + " works again");
    const auto l = mg::ai::loadKeyRingLedger(mg::pathToUtf8(file));
    check(l.ok() && l.value().find("k1") && l.value().find("k1")->removed && l.value().find("k1")->capMicros == 10'000'000 &&
              l.value().find("k1")->terms && l.value().find("k2"),
          "every change is in the file");
    if (failures) {
        std::printf("key_ring_busy_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("key_ring_busy_check: OK\n");
    return 0;
}
