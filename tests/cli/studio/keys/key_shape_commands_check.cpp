// MG-4060: `studio keys add` and `studio keys import` with the 16 values that are not a Claude key. The command runs in
// this process with a host double: the vault is in memory, takes anything and counts its writes, so only the command's
// own check can refuse. No key store of the machine is opened. Synthetic values only.
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>

#include "../../../support/wrong_claude_keys.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

class CountingVault : public mg::ai::KeyVault {
public:
    std::map<std::string, std::string> keys;
    int writes = 0;
    mg::Status put(const std::string& label, const std::string& secret) override {
        ++writes;
        keys[label] = secret;
        return mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override { return keys.erase(label) > 0; }
    bool has(const std::string& label) const override { return keys.count(label) > 0; }
};

std::string bytesOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

struct Bench {
    fs::path ledger;
    std::shared_ptr<CountingVault> vault = std::make_shared<CountingVault>();
    mg::studio::Host host;
    explicit Bench(const fs::path& dir) : ledger(dir / "ledger.json") {
        host.program = "host-double";
        host.keyRing = [this]() -> mg::Result<mg::studio::KeyRingAccess> {
            mg::studio::KeyRingAccess a;
            a.vault = vault;
            a.defaultLedger = ledger.string();
            return a;
        };
    }
    struct Run {
        int exit = -1;
        std::string text;
        Json env;
    };
    Run run(const std::vector<std::string>& args, const std::string& input = {}) {
        std::ostringstream out, err;
        std::istringstream in(input);
        Run r;
        r.exit = mg::studio::run(args, host, out, err, in);
        r.text = out.str() + err.str();
        if (auto j = Json::parse(out.str()); j.ok()) r.env = j.value();
        return r;
    }
};
}  // namespace

MG_TEST_MAIN_ARGS(key_shape_commands_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path dir = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    const std::string working = "sk-ant-api03-fake-working-key-000000", second = "sk-ant-api03-fake-second-key-0000000";
    Bench b(dir);
    check(b.run({"studio", "keys", "add", "k1", "--key-from", "stdin", "--json"}, working + "\n").exit == 0 && b.vault->keys["k1"] == working,
          "a right key is added");
    const std::string ledger = bytesOf(b.ledger);
    check(!ledger.empty() && b.vault->writes == 1, "the ledger names k1");
    for (const auto& w : mgtest::kWrongClaudeKeys) {
        const std::string at = std::string(w.code) + ": ";
        const auto a = b.run({"studio", "keys", "add", "k2", "--key-from", "stdin", "--json"}, std::string(w.value) + "\n");
        check(a.exit == 5 && a.env["error"]["code"].asString() == w.code, at + "keys add exits 5 with this code, got " + a.text);
        check(!mgtest::holdsPartOf(a.text, w.value), at + "keys add does not repeat the value");

        // An import with one wrong line only, then beside a right one (in a ring of its own).
        const fs::path file = dir / "import.txt";
        std::ofstream(file, std::ios::binary) << w.value << "\n";
        const auto i = b.run({"studio", "keys", "import", "--file", file.string(), "--json"});
        check(i.env["result"]["imported"].size() == 0 && i.env["result"]["refused"].size() == 1 &&
                  i.env["result"]["refused"].asArray().at(0)["code"].asString() == w.code && i.env["result"]["refused"].asArray().at(0)["line"].asInt() == 1,
              at + "keys import names line and code, got " + i.text);
        check(!mgtest::holdsPartOf(i.text, w.value), at + "keys import does not repeat the value");
        check(b.vault->writes == 1 && b.vault->keys.size() == 1 && b.vault->keys["k1"] == working, at + "nothing was written");
        check(bytesOf(b.ledger) == ledger, at + "the ledger is unchanged");
    }
    std::ofstream(dir / "mixed.txt", std::ios::binary) << "platform.claude.com/settings/keys\n" << second << "\n";
    const auto m = b.run({"studio", "keys", "import", "--file", (dir / "mixed.txt").string(), "--json"});
    check(m.env["result"]["imported"].size() == 1 && m.env["result"]["refused"].size() == 1 && b.vault->writes == 2,
          "the right line is taken, the wrong one is named: " + m.text);
    // The two answers below need no key store either, so they are checked here with the vault in memory.
    const auto terms = b.run({"studio", "keys", "terms", "k1", "--version", "2026-11-01", "--source", "terms-page", "--json"});
    check(terms.exit == 0 && terms.env["result"]["terms"]["version"].asString() == "2026-11-01" &&
              terms.env["result"]["terms"]["source"].asString() == "terms-page" && !terms.env["result"]["terms"]["recorded_at"].asString().empty(),
          "keys terms answers with the terms it recorded: " + terms.text);
    // MG-1377 FR-012: a request refused for credit is listed with its documented fields and without its hash.
    auto saved = mg::ai::loadKeyRingLedger(mg::pathToUtf8(b.ledger));
    check(saved.ok() && saved.value().keys.size() == 2, "the ledger names two keys");
    if (saved.ok()) {
        mg::ai::KeyRingSession s(saved.value(), [&](const mg::ai::KeyRingLedger& x) { return mg::ai::saveKeyRingLedger(mg::pathToUtf8(b.ledger), x); }, {}, {},
                                 [] { return std::string("2026-12-06T10:00:00.000Z"); });
        s.setCredentialCheck([](const std::string&) { return true; });
        check(s.creditExhausted("k1", std::string(64, 'c'), 3702, true).ok(), "the refusal is recorded");
    }
    const auto l = b.run({"studio", "keys", "list", "--json"});
    // MG-3528 FR-005, SC-003: the list shows the same terms for the key that has them, and no field for the one that has none.
    bool withTerms = false, without = false;
    for (const Json& k : l.env["result"]["keys"].asArray()) {
        if (k["label"].asString() == "k1")
            withTerms = k["terms"]["version"].asString() == "2026-11-01" && k["terms"]["source"].asString() == "terms-page" &&
                        k["terms"]["recorded_at"].asString() == terms.env["result"]["terms"]["recorded_at"].asString();
        else without = !k.contains("terms");
    }
    check(withTerms && without, "keys list shows the recorded terms of k1 only: " + l.text);
    const Json& refused = l.env["result"]["carryovers"];
    check(refused.isArray() && refused.size() == 1, "one request refused for credit is listed: " + l.text);
    if (refused.isArray() && refused.size() == 1) {
        const Json& row = refused.asArray()[0];
        const double released = row["released_usd"].asDouble();
        check(row.asObject().size() == 10 && row["id"].asString() == "co-1" && row["from"].asString() == "k1" && row["state"].asString() == "open" &&
                  released > 0.0037019 && released < 0.0037021,
              "its keys, state and released amount");
    }
    check(l.text.find(std::string(64, 'c')) == std::string::npos, "no request hash in the list");
    if (failures) {
        std::printf("key_shape_commands_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("key_shape_commands_check: OK\n");
    return 0;
}
