// MG-4756: `studio keys add|caps|terms|remove|import` while another program changes the same key ring. The commands run in
// this process with a host double: the vault is in memory and the record is in the test's own folder.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <istream>
#include <memory>
#include <sstream>
#include <streambuf>
#include <utility>
#include <string>
#include <vector>

#include "../../../support/key_ring_writer.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "studio_core.h"

namespace fs = std::filesystem;
namespace ai = mg::ai;
using mg::Json;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
constexpr std::int64_t kUsd = 1'000'000;
std::string key(char c) { return "sk-ant-api03-pretend-key-" + std::string(12, c); }
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

// Standard input of a person who takes their time: `meanwhile` happens before the first character comes.
class SlowInput : public std::streambuf {
public:
    SlowInput(std::string text, std::function<void()> meanwhile) : text_(std::move(text)), meanwhile_(std::move(meanwhile)) {}

protected:
    int_type underflow() override {
        if (meanwhile_) std::exchange(meanwhile_, nullptr)();
        if (given_) return traits_type::eof();
        given_ = true;
        setg(text_.data(), text_.data(), text_.data() + text_.size());
        return traits_type::to_int_type(text_.front());
    }

private:
    std::string text_;
    std::function<void()> meanwhile_;
    bool given_ = false;
};

struct Bench {
    std::string record;
    fs::path dir;
    std::shared_ptr<mgtest::MemoryVault> vault = std::make_shared<mgtest::MemoryVault>();
    mg::studio::Host host;
    // A ring with k1 and k2, each with its credential.
    explicit Bench(const fs::path& d) : record(mg::pathToUtf8(d / "ring.json")), dir(d) {
        host.program = "host-double";
        host.keyRing = [this]() -> mg::Result<mg::studio::KeyRingAccess> {
            mg::studio::KeyRingAccess a;
            a.vault = vault;
            a.defaultLedger = record;
            return a;
        };
        for (char c : {'1', '2'}) check(ai::addKeyToRing(record, *vault, std::string("k") + c, key(c)).ok(), "the ring is set up");
    }
    struct Run {
        int exit = -1;
        std::string text;
        Json env;
    };
    Run run(std::vector<std::string> args, const std::string& input = "x", std::function<void()> meanwhile = {}) {
        args.insert(args.begin(), {"studio", "keys"});
        args.push_back("--json");
        std::ostringstream out, err;
        SlowInput buffer(input, std::move(meanwhile));
        std::istream in(&buffer);
        Run r;
        r.exit = mg::studio::run(args, host, out, err, in);
        r.text = out.str() + err.str();
        if (auto j = Json::parse(out.str()); j.ok()) r.env = j.value();
        return r;
    }
    ai::KeyRingLedger now() const {
        auto l = ai::loadKeyRingLedger(record);
        check(l.ok(), "the record can be read");
        return l.ok() ? l.value() : ai::KeyRingLedger{};
    }
    void paired(const std::string& what) const { check(vault->labels() == mgtest::liveLabels(record), what + ": every live key has its credential and no other is stored"); }
};

ai::KeyRingChange capTo(const std::string& label, std::int64_t cap) {
    ai::KeyRingChange c;
    c.apply = [=](ai::KeyRingLedger& l) { return ai::setCap(l, label, cap); };
    return c;
}

// The person types the key; another command ends before they are done.
void whileTyping(const fs::path& dir) {
    struct Case {
        const char* name;
        std::vector<std::string> other;
        std::string otherInput;
        std::function<bool(const ai::KeyRingLedger&)> kept;
    };
    const std::vector<Case> cases = {
        {"another key", {"add", "k3", "--key-from", "stdin"}, key('3'), [](const ai::KeyRingLedger& l) { return l.find("k3") && !l.find("k3")->removed; }},
        {"a lowered cap", {"caps", "k1", "--cap-usd", "50"}, "x", [](const ai::KeyRingLedger& l) { return l.find("k1")->capMicros == 50 * kUsd; }},
        {"terms", {"terms", "k1", "--version", "2026-12-01", "--source", "terms page"}, "x",
         [](const ai::KeyRingLedger& l) { return l.find("k1")->terms && l.find("k1")->terms->version == "2026-12-01"; }},
        {"a removal", {"remove", "k1"}, "x", [](const ai::KeyRingLedger& l) { return l.find("k1")->removed && l.active == "k2"; }}};
    int n = 0;
    for (const auto& c : cases) {
        Bench b(dir / ("typing-" + std::to_string(++n)));
        const auto r = b.run({"add", "k9", "--key-from", "stdin"}, key('9'), [&] {
            const auto o = b.run(c.other, c.otherInput);
            check(o.exit == 0, std::string(c.name) + ": the other command: " + o.text);
        });
        check(r.exit == 0 && b.now().find("k9") && b.vault->text("k9") == key('9'), std::string(c.name) + ": the added key is there: " + r.text);
        check(c.kept(b.now()), std::string(c.name) + ": what the other command saved is still there");
        b.paired(c.name);
    }
    // The label was taken meanwhile: the first one keeps its credential.
    Bench b(dir / "taken");
    const auto r = b.run({"add", "k9", "--key-from", "stdin"}, key('8'), [&] { check(b.run({"add", "k9", "--key-from", "stdin"}, key('9')).exit == 0, "the first k9"); });
    check(r.exit == 7 && r.env["error"]["code"].asString() == "keyring.duplicate_label" && has(r.text, "the key you gave was not stored"), "taken label: " + r.text);
    check(b.vault->text("k9") == key('9') && !has(r.text, key('8')), "taken label: the first credential is untouched and no key is shown");
    b.paired("taken label");
}

// Another program holds the lock while the command makes its change.
void whileLocked(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    const fs::path keyFile = dir / "import.txt";
    std::ofstream(keyFile, std::ios::binary) << key('7') << "\n";
    struct Case {
        std::vector<std::string> args;
        std::function<bool(const ai::KeyRingLedger&)> made;
    };
    const std::vector<Case> cases = {
        {{"add", "k9", "--key-from", "stdin"}, [](const ai::KeyRingLedger& l) { return l.find("k9") != nullptr; }},
        {{"caps", "k2", "--cap-usd", "60"}, [](const ai::KeyRingLedger& l) { return l.find("k2")->capMicros == 60 * kUsd; }},
        {{"terms", "k2", "--version", "v2", "--source", "page"}, [](const ai::KeyRingLedger& l) { return l.find("k2")->terms.has_value(); }},
        {{"remove", "k2"}, [](const ai::KeyRingLedger& l) { return l.find("k2")->removed; }},
        {{"import", "--file", mg::pathToUtf8(keyFile)}, [](const ai::KeyRingLedger& l) { return l.find("key-1") != nullptr; }}};
    for (const auto& c : cases) {
        const std::string name = c.args.front();
        Bench b(dir / ("locked-" + name));
        Bench::Run r;
        ai::KeyRingChange other;  // a session books a cost and a person lowers the cap
        other.apply = [](ai::KeyRingLedger& l) {
            l.find("k1")->spentMicros += 3 * kUsd;
            return ai::setCap(l, "k1", 50 * kUsd);
        };
        check(mgtest::whileAnotherProgramChanges(b.record, other, [&] { r = b.run(c.args, key('9')); }), name + ": the other change was saved");
        check(r.exit == 0 && c.made(b.now()), name + ": its own change is there: " + r.text);
        check(b.now().find("k1")->capMicros == 50 * kUsd && b.now().find("k1")->spentMicros == 3 * kUsd, name + ": the lowered cap and the spend are there");
        b.paired(name);
    }
    // The key was removed meanwhile: refused, and it stays removed.
    for (const auto& args : {std::vector<std::string>{"caps", "k2", "--cap-usd", "60"}, {"terms", "k2", "--version", "v2", "--source", "page"}, {"remove", "k2"}}) {
        Bench b(dir / ("gone-" + args.front()));
        ai::KeyRingChange other;
        other.apply = [](ai::KeyRingLedger& l) {
            l.find("k2")->removed = true;
            return mg::okStatus();
        };
        other.credential = [&] { return b.vault->remove("k2").ok() ? mg::okStatus() : mg::Status::fail("test", "vault"); };
        Bench::Run r;
        check(mgtest::whileAnotherProgramChanges(b.record, other, [&] { r = b.run(args); }), args.front() + ": the removal was saved");
        check(r.exit == 7 && r.env["error"]["code"].asString() == "keyring.unknown_label" && b.now().find("k2")->removed, args.front() + " of a removed key: " + r.text);
        b.paired(args.front() + " of a removed key");
    }
    // An import takes the labels that are free when it saves.
    {
        Bench b(dir / "import-label");
        ai::KeyRingChange other;
        other.apply = [](ai::KeyRingLedger& l) { return ai::addKey(l, "key-1"); };
        other.credential = [&] { return b.vault->put("key-1", key('6')); };
        Bench::Run r;
        check(mgtest::whileAnotherProgramChanges(b.record, other, [&] { r = b.run({"import", "--file", mg::pathToUtf8(keyFile)}); }), "import: the other key was saved");
        check(r.exit == 0 && b.vault->text("key-1") == key('6') && b.vault->text("key-2") == key('7'), "import: the next free label is used: " + r.text);
        b.paired("import");
    }
    // A program that does not finish: told within 7 seconds, nothing stored.
    {
        Bench b(dir / "stuck");
        const auto start = std::chrono::steady_clock::now();
        std::chrono::steady_clock::duration waited{};
        Bench::Run r;
        (void)mgtest::whileAnotherProgramChanges(b.record, capTo("k1", 50 * kUsd), [&] {
            r = b.run({"add", "k9", "--key-from", "stdin"}, key('9'));
            waited = std::chrono::steady_clock::now() - start;
        }, std::chrono::seconds(20));
        check(r.exit == 3 && r.env["error"]["code"].asString() == "keyring.ledger_busy" && has(r.text, "nothing was changed"), "stuck: " + r.text);
        check(waited >= std::chrono::milliseconds(4900) && waited < std::chrono::seconds(7), "stuck: answered after 5 seconds");
        check(!b.vault->has("k9") && b.now().find("k1")->capMicros == 50 * kUsd, "stuck: nothing was stored");
        b.paired("stuck");
    }
}

// The record cannot be written: a folder stands where the new record is prepared.
void notWritable(const fs::path& dir) {
    Bench b(dir / "write");
    const fs::path blocker = mg::pathFromUtf8(b.record + ".partial");
    std::error_code ec;
    fs::create_directories(blocker, ec);
    std::ofstream(dir / "two.txt", std::ios::binary) << key('6') << "\n" << key('7') << "\n";
    const auto add = b.run({"add", "k9", "--key-from", "stdin"}, key('9'));
    check(add.exit == 3 && has(add.text, "nothing was changed"), "add: " + add.text);
    const auto import = b.run({"import", "--file", mg::pathToUtf8(dir / "two.txt")});
    check(import.exit == 3 && has(import.text, "nothing was changed"), "import: " + import.text);
    b.paired("add and import that could not be written");
    const auto unsaved = b.run({"remove", "k2"});
    check(unsaved.exit == 3 && has(unsaved.text, "nothing was changed") && b.vault->has("k2") && !b.now().find("k2")->removed, "remove: " + unsaved.text);
    fs::remove_all(blocker, ec);
    // The store takes the first key, refuses the second and does not give the first one back.
    b.vault->putsLeft = 1;
    const auto half = b.run({"import", "--file", mg::pathToUtf8(dir / "two.txt")});
    check(half.exit != 0 && has(half.text, "nothing was changed") && !b.now().find("key-1"), "half import: " + half.text);
    b.paired("half import");
    b.vault->putsLeft = 1;
    b.vault->failRemove = true;
    const auto left = b.run({"import", "--file", mg::pathToUtf8(dir / "two.txt")});
    check(left.exit != 0 && has(left.text, "key-1") && has(left.text, "is stored but has no entry") && !has(left.text, "nothing was changed"), "left behind: " + left.text);
    check(!has(left.text, key('6')) && !has(left.text, key('7')), "left behind: no key is shown");
    b.vault->putsLeft = 1000;
    const auto kept = b.run({"remove", "k2"});
    check(kept.exit != 0 && has(kept.text, "nothing was changed") && b.vault->has("k2") && !b.now().find("k2")->removed, "not deleted: " + kept.text);
    b.vault->failRemove = false;
    check(b.vault->remove("key-1").ok() && b.run({"remove", "k2"}).exit == 0, "removing it again finishes the job");
    b.paired("removed at the second try");
    // A key still stored under a removed entry is named by the list.
    check(!has(b.run({"list"}).text, "is still stored") && b.vault->put("k2", key('2')).ok() && has(b.run({"list"}).text, "is still stored under \\\"k2\\\""), "the list names a leftover key");
}
}  // namespace

MG_TEST_MAIN_ARGS(keys_race_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path dir = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    whileTyping(dir / "typing");
    whileLocked(dir / "locked");
    notWritable(dir / "writing");
    if (failures) {
        std::printf("keys_race_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("keys_race_check: OK\n");
    return 0;
}
