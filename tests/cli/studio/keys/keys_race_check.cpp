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
std::string key(char c) { return "sk-ant-api03-FAKE-pretend-key-" + std::string(12, c); }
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
    mg::platform::SaveStep failRemovalSave = mg::platform::SaveStep::None;
    // A ring with k1 and k2, each with its credential.
    explicit Bench(const fs::path& d) : record(mg::pathToUtf8(d / "ring.json")), dir(d) {
        host.program = "host-double";
        host.keyRing = [this]() -> mg::Result<mg::studio::KeyRingAccess> {
            mg::studio::KeyRingAccess a;
            a.vault = vault;
            a.defaultLedger = record;
            a.failRemovalSave = failRemovalSave;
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
        check(!has(r.text, "pretend-key"), "no output shows a key: " + args[2]);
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
// MG-4683: the record is lost, the key store is not. No key that was stored before is replaced or deleted.
void lostRecord(const fs::path& dir) {
    std::error_code ec;
    fs::create_directories(dir, ec);
    const auto file = [&](const std::string& name, const std::string& text) {
        std::ofstream(dir / name, std::ios::binary) << text;
        return mg::pathToUtf8(dir / name);
    };
    const std::string one = file("one.txt", key('7') + "\n"), swapped = file("swapped.txt", key('2') + "\n" + key('1') + "\n");
    const std::string mixed = file("mixed.txt", key('1') + "\n" + key('7') + "\n" + key('8') + "\n");
    const auto lose = [&](Bench& b) { check(fs::remove(mg::pathFromUtf8(b.record), ec), "the record is gone"); };
    {
        Bench b(dir / "add");
        lose(b);
        for (const bool dry : {true, false}) {
            std::vector<std::string> args{"add", "k1", "--key-from", "stdin"};
            if (dry) args.push_back("--dry-run");
            const auto other = b.run(args, key('9'));
            check(other.exit == 7 && other.env["error"]["code"].asString() == "keyring.label_stored" && b.vault->text("k1") == key('1'), "another key: " + other.text);
            check(!has(other.text, key('9')) && !has(other.text, key('1')) && b.now().keys.empty(), "another key: no key is shown and the ring is empty");
        }
        b.vault->silent = true;
        const auto silent = b.run({"add", "k3", "--key-from", "stdin"}, key('9'));
        check(silent.exit == 3 && silent.env["error"]["code"].asString() == "keyring.store_unreadable", "a store that cannot say: " + silent.text);
        const auto import = b.run({"import", "--file", one});
        check(import.exit == 3 && has(import.text, "nothing was changed") && b.now().keys.empty(), "import, a store that cannot say: " + import.text);
        const auto dryImport = b.run({"import", "--file", one, "--dry-run"});
        check(dryImport.exit == 3 && dryImport.env["error"]["code"].asString() == "keyring.store_unreadable" && has(dryImport.text, "nothing was changed"),
              "a dry import, a store that cannot say: " + dryImport.text);
        b.vault->silent = false;
        check(has(b.run({"list"}).text, "lost or another key-ring record"), "the list of an empty ring says what it does not show");
        const auto same = b.run({"add", "k1", "--key-from", "stdin"}, key('1'));
        check(same.exit == 0 && has(same.text, "was already stored under") && b.now().find("k1"), "the same key: " + same.text);
    }
    {
        Bench b(dir / "import");
        b.vault->place("key-1", key('1'));
        b.vault->place("key-2", key('2'));
        lose(b);
        const auto r = b.run({"import", "--file", one});
        check(r.exit == 0 && b.vault->text("key-1") == key('1') && b.vault->text("key-2") == key('2') && b.vault->text("key-3") == key('7'), "import passes over stored labels: " + r.text);
        lose(b);
        const int puts = b.vault->puts;
        const auto back = b.run({"import", "--file", swapped});
        check(back.exit == 0 && b.vault->puts == puts && b.now().find("key-1") && b.now().find("key-2") && !b.now().find("key-3") && has(back.text, "was already stored under"),
              "import finds the keys that are stored: " + back.text);
        // The store refuses the second new key: the first is taken back, the one from before stays.
        lose(b);
        check(b.vault->remove("key-3").ok(), "key-3 is free again");
        b.vault->putsLeft = 1;
        const auto half = b.run({"import", "--file", mixed});
        check(half.exit != 0 && has(half.text, "nothing was changed") && b.now().keys.empty(), "half import: " + half.text);
        check(b.vault->text("key-1") == key('1') && b.vault->text("key-2") == key('2') && !b.vault->has("key-3") && !b.vault->has("key-4"), "half import: the store is as before");
    }
    // MG-4683: a store with a key under every name. The search ends, and the person is told why.
    {
        Bench b(dir / "no-free-label");
        for (int i = 1; i <= 80; ++i) b.vault->place("key-" + std::to_string(i), key('3'));
        const auto before = b.vault->labels();
        const auto full = b.run({"import", "--file", one});
        check(full.exit == 7 && full.env["error"]["code"].asString() == "keyring.no_free_label" && has(full.text, "\\\"key-64\\\"") && has(full.text, "nothing was changed") &&
                  has(full.text, "--label-prefix"), "no free label: " + full.text);
        check(b.vault->labels() == before && b.now().keys.size() == 2, "no free label: nothing is stored or listed");
        const auto elsewhere = b.run({"import", "--file", one, "--label-prefix", "mine"});
        check(elsewhere.exit == 0 && b.vault->text("mine-1") == key('7'), "another prefix works: " + elsewhere.text);
        // The key itself is stored under the last name that is tried: that name is used again.
        lose(b);
        b.vault->place("key-64", key('7'));
        const auto same = b.run({"import", "--file", one});
        check(same.exit == 0 && b.now().find("key-64") && has(same.text, "was already stored under"), "the key's own label: " + same.text);
    }
    // MG-4683: "KEY-1" and "key-1" are one name in the key store. An import passes over it, also when that entry is removed.
    {
        Bench b(dir / "other-case");
        check(b.run({"add", "KEY-1", "--key-from", "stdin"}, key('5')).exit == 0, "KEY-1 is in the ring");
        const auto r = b.run({"import", "--file", one});
        check(r.exit == 0 && b.now().find("key-2") && !b.now().find("key-1") && b.vault->text("key-2") == key('7'), "import passes over KEY-1: " + r.text);
        check(b.vault->text("KEY-1") == key('5'), "the key of KEY-1 is unchanged");
        check(b.run({"remove", "KEY-1"}).exit == 0, "KEY-1 is removed");
        const auto after = b.run({"import", "--file", file("eight.txt", key('8') + "\n")});
        check(after.exit == 0 && b.now().find("key-3") && !b.now().find("key-1") && !b.vault->has("KEY-1"), "import passes over the removed KEY-1: " + after.text);
    }
    // MG-4683: what the store could not say. The list names the labels; a removal keeps a key that can't be compared, and says so.
    {
        Bench b(dir / "cannot-say");
        b.vault->silent = true;
        const auto list = b.run({"list"});
        check(list.exit == 0 && has(list.text, "could not say whether keys are stored under") && has(list.text, "\\\"k1\\\", \\\"k2\\\""), "the list says what it does not know: " + list.text);
        b.vault->silent = false;
        b.vault->unreadable = true;
        const auto r = b.run({"remove", "k1"});
        check(r.exit == 0 && has(r.text, "could not be compared") && has(r.text, "was kept") && b.vault->text("k1") == key('1') && b.now().find("k1")->removed,
              "remove, a key that can't be compared: " + r.text);
    }
    // Both answers of a store that can't be used now end with the exit code for reading and writing.
    for (const char* code : {"keyring.store_unreadable", "keyring.store_busy"}) check(mg::studio::exitCodeFor(code) == 3, std::string("the exit code of ") + code);
    // An entry from an older version: its removal is explained first, and nothing happens without the flag.
    {
        Bench b(dir / "older-entry");
        ai::KeyRingLedger l = b.now();
        l.find("k1")->mark.clear();
        check(ai::saveKeyRingLedger(b.record, l).ok(), "the entry has no check value");
        const auto asked = b.run({"remove", "k1"});
        check(asked.exit == 7 && asked.env["error"]["code"].asString() == "keyring.confirm_delete" && has(asked.text, "also for any other key ring that uses it") &&
                  has(asked.text, "nothing was changed") && b.vault->text("k1") == key('1') && !b.now().find("k1")->removed, "asked first: " + asked.text);
        const auto dry = b.run({"remove", "k1", "--dry-run"});
        check(dry.exit == 0 && has(dry.text, "also for any other key ring that uses it") && b.vault->has("k1") && !b.now().find("k1")->removed, "dry run: " + dry.text);
        const auto done = b.run({"remove", "k1", "--confirm-delete"});
        check(done.exit == 0 && !b.vault->has("k1") && b.now().find("k1")->removed, "confirmed: " + done.text);
        check(b.run({"remove", "k2"}).exit == 0, "an entry with a check value needs no flag");
    }
    // The question depends on the record under the lock: "K1" shares the key when the command starts, and is removed while it waits.
    {
        Bench b(dir / "question-under-lock");
        ai::KeyRingLedger l = b.now();
        l.find("k1")->mark.clear();
        ai::RingKey twin;
        twin.label = "K1";
        l.keys.push_back(twin);
        check(ai::saveKeyRingLedger(b.record, l).ok() && ai::removalQuestion(b.now(), "k1").empty(), "k1 and K1 share a key");
        ai::KeyRingChange other;
        other.apply = [](ai::KeyRingLedger& ring) {
            ring.find("K1")->removed = true;
            return mg::okStatus();
        };
        Bench::Run r;
        check(mgtest::whileAnotherProgramChanges(b.record, other, [&] { r = b.run({"remove", "k1"}); }), "K1 is removed by another program");
        check(r.exit == 7 && r.env["error"]["code"].asString() == "keyring.confirm_delete" && has(r.text, "add --confirm-delete"), "asked now: " + r.text);
        check(b.vault->text("k1") == key('1') && !b.now().find("k1")->removed && b.now().find("K1")->removed, "and nothing was removed");
    }
    // The disk does not confirm the record: the command still says whether the key was deleted or kept.
    for (const bool own : {true, false}) {
        Bench b(dir / (own ? "unconfirmed-own" : "unconfirmed-other"));
        if (!own) b.vault->place("k1", key('9'));
        b.failRemovalSave = mg::platform::SaveStep::FolderFlush;
        const auto r = b.run({"remove", "k1"});
        check(r.exit != 0 && r.env["error"]["code"].asString() == "keyring.ledger_unconfirmed" && b.now().find("k1")->removed, "remove, not confirmed: " + r.text);
        check(has(r.text, own ? "is deleted for every ring on this computer" : "was kept") && !has(r.text, "nothing was changed"), "it says what happened to the key: " + r.text);
        check(b.vault->text("k1") == (own ? std::string() : key('9')), "and that is what happened");
    }
    // Another ring's key lies under this ring's label: remove keeps it and says so. "K1" beside "k1" is refused.
    {
        Bench b(dir / "other-ring");
        b.vault->place("k1", key('9'));
        check(has(b.run({"list"}).text, "is not the one this ring added"), "the list names a key of another ring");
        const auto r = b.run({"remove", "k1"});
        check(r.exit == 0 && has(r.text, "was kept") && b.vault->text("k1") == key('9') && b.now().find("k1")->removed, "remove keeps another ring's key: " + r.text);
        const auto own = b.run({"remove", "k2"});
        check(own.exit == 0 && has(own.text, "is deleted for every ring") && !b.vault->has("k2"), "remove deletes its own key: " + own.text);
        const auto upper = b.run({"add", "K2", "--key-from", "stdin"}, key('8'));
        check(upper.exit != 0 && upper.env["error"]["code"].asString() == "keyring.duplicate_label" && !b.vault->has("k2"), "K2 after k2: " + upper.text);
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(keys_race_check, int argc, char** argv) {
    if (argc < 2) return 2;
    const fs::path dir = mg::pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    if (argc > 2 && std::string(argv[2]) == "lost-record") {
        lostRecord(dir);
    } else {
        whileTyping(dir / "typing");
        whileLocked(dir / "locked");
        notWritable(dir / "writing");
    }
    if (failures) {
        std::printf("keys_race_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("keys_race_check: OK\n");
    return 0;
}
