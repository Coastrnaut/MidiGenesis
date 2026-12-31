// MG-4756: one change to the key-ring record, made on the record as it is on disk, under its lock.
//   key_ring_update_check update|session|processes <own folder>
//   key_ring_update_check child-spend <record> <changes>   (started by `processes`)
//   key_ring_update_check child-dies <record> <mark file>  (started by `processes`)
//   key_ring_update_check child-dies-adding|child-dies-removing <record>  (the same)
// Pretend keys and a vault in memory; no network and no key store of the machine.
#include "mg_test_main.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "../../support/key_ring_writer.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;
namespace ai = mg::ai;
using mg::Json;
using std::chrono::milliseconds;
using std::chrono::steady_clock;

namespace {
int failures = 0;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); \
            ++failures;                                             \
        }                                                           \
    } while (false)

const std::string kSecret = "sk-ant-api03-FAKE-pretend-key-aaaaaaaaaaaa";
const std::string kOther = "sk-ant-api03-FAKE-pretend-key-bbbbbbbbbbbb";
constexpr std::int64_t kUsd = 1'000'000;

std::string bytesOf(const std::string& file) {
    std::ifstream in(mg::pathFromUtf8(file), std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

ai::KeyRingLedger ringOf(const std::vector<std::string>& labels) {
    ai::KeyRingLedger l;
    for (const auto& label : labels) {
        CHECK(ai::addKey(l, label).ok());
        l.find(label)->terms = ai::KeyTerms{"2026-11-01", "test fixture terms", "2026-12-18T00:00:00.000Z"};
    }
    return l;
}
// A record of its own for each case.
std::string newRecord(const fs::path& dir, const std::string& name, const std::vector<std::string>& labels) {
    const std::string file = mg::pathToUtf8(dir / name / "ring.json");
    CHECK(ai::saveKeyRingLedger(file, ringOf(labels)).ok());
    return file;
}
ai::KeyRingLedger read(const std::string& file) {
    auto l = ai::loadKeyRingLedger(file);
    CHECK(l.ok());
    return l.ok() ? l.value() : ai::KeyRingLedger{};
}
ai::KeyRingChange capTo(const std::string& label, std::int64_t cap) {
    ai::KeyRingChange c;
    c.apply = [=](ai::KeyRingLedger& l) { return ai::setCap(l, label, cap); };
    return c;
}
ai::KeyRingChange change(std::function<void(ai::KeyRingLedger&)> f, bool settles = false) {
    ai::KeyRingChange c;
    c.apply = [f = std::move(f)](ai::KeyRingLedger& l) {
        f(l);
        return mg::okStatus();
    };
    c.settles = settles;
    return c;
}

void updateCases(const fs::path& dir) {
    // Both changes stay, whichever way the record's path is written.
    {
        const std::string file = newRecord(dir, "both", {"k1", "k2"});
        const std::string sameFile = mg::pathToUtf8(dir / "both" / ".." / "both" / "ring.json");
        bool mine = false;
        CHECK(mgtest::whileAnotherProgramChanges(file, capTo("k1", 50 * kUsd), [&] { mine = ai::updateKeyRingLedger(sameFile, capTo("k2", 60 * kUsd)).ok(); }));
        CHECK(mine && read(file).find("k1")->capMicros == 50 * kUsd && read(file).find("k2")->capMicros == 60 * kUsd);
    }
    // The saved record is returned, and the bytes are those of the plain save.
    {
        const std::string file = newRecord(dir, "bytes", {"k1"});
        auto r = ai::updateKeyRingLedger(file, capTo("k1", 70 * kUsd));
        CHECK(r.ok() && r.value().find("k1")->capMicros == 70 * kUsd);
        const std::string plain = mg::pathToUtf8(dir / "bytes" / "plain.json");
        CHECK(ai::saveKeyRingLedger(plain, read(file)).ok() && bytesOf(plain) == bytesOf(file));
    }
    // Spend never goes down; a key, a removal and a rollover entry never disappear; a reservation only falls for a cost.
    {
        const std::string file = newRecord(dir, "guard", {"k1", "k2"});
        const ai::KeyRingLedger old = read(file);
        CHECK(ai::updateKeyRingLedger(file, change([](ai::KeyRingLedger& l) {
                  l.find("k1")->spentMicros = 5 * kUsd;
                  l.find("k1")->reservedMicros = 2 * kUsd;
                  l.find("k2")->removed = true;
                  l.rollovers.push_back({"2026-12-25T00:00:00.000Z", "k2", "k1", ai::RolloverReason::KeyRemoved, {}});
              })).ok());
        const std::string before = bytesOf(file);
        const std::vector<std::function<void(ai::KeyRingLedger&)>> losses = {
            [&](ai::KeyRingLedger& l) { l = old; },
            [](ai::KeyRingLedger& l) { l.find("k1")->spentMicros -= 1; },
            [](ai::KeyRingLedger& l) { l.find("k1")->reservedMicros -= 1; },
            [](ai::KeyRingLedger& l) { l.find("k2")->removed = false; },
            [](ai::KeyRingLedger& l) { l.keys.pop_back(); },
            [](ai::KeyRingLedger& l) { l.rollovers.clear(); }};
        for (const auto& loss : losses) {
            auto r = ai::updateKeyRingLedger(file, change(loss));
            CHECK(!r.ok() && r.error().code == "keyring.spend_lowered" && bytesOf(file) == before);
        }
        CHECK(ai::updateKeyRingLedger(file, change([](ai::KeyRingLedger& l) { l.find("k1")->reservedMicros = 0; }, true)).ok());
        auto six = ai::updateKeyRingLedger(file, change([](ai::KeyRingLedger& l) {
            for (int i = 0; i < 6; ++i) {
                ai::RingKey k;
                k.label = "x" + std::to_string(i);
                l.keys.push_back(k);
            }
        }));
        CHECK(!six.ok() && six.error().code == "keyring.change_invalid" && ai::loadKeyRingLedger(file).ok());
    }
    // An add stores both halves or neither.
    {
        const std::string file = newRecord(dir, "add", {});
        mgtest::MemoryVault vault;
        CHECK(ai::addKeyToRing(file, vault, "k1", kSecret, 20 * kUsd).ok());
        CHECK(vault.text("k1") == kSecret && read(file).find("k1")->capMicros == 20 * kUsd && read(file).active == "k1");
        const std::string before = bytesOf(file);
        auto taken = ai::addKeyToRing(file, vault, "k1", kOther);
        CHECK(!taken.ok() && taken.error().code == "keyring.duplicate_label" && has(taken.error().message, "was not stored") && vault.text("k1") == kSecret);
        vault.failPut = true;
        auto refused = ai::addKeyToRing(file, vault, "k2", kOther);
        CHECK(!refused.ok() && refused.error().code == "cred.write_failed" && !vault.has("k2"));
        vault.failPut = false;
        ai::KeyRingUpdateOptions notSaved;
        notSaved.save.failAt = mg::platform::SaveStep::Replace;
        auto write = ai::addKeyToRing(file, vault, "k2", kOther, 20 * kUsd, false, notSaved);
        CHECK(!write.ok() && write.error().code == "keyring.ledger_write" && has(write.error().message, "nothing was changed") && !vault.has("k2"));
        CHECK(bytesOf(file) == before && vault.labels() == mgtest::liveLabels(file));
        // Neither the key nor the old record: the person is told which label and what to do, never the key.
        vault.failPut = true;
        ai::KeyRingUpdateOptions notBack;
        notBack.putBack.failAt = mg::platform::SaveStep::Replace;
        auto left = ai::addKeyToRing(file, vault, "k2", kOther, 20 * kUsd, false, notBack);
        CHECK(!left.ok() && has(left.error().message, "\"k2\" is listed in the ring without its key") && !has(left.error().message, "nothing was changed"));
        CHECK(!has(left.error().message, kOther.substr(0, 12)) && read(file).find("k2") && !vault.has("k2"));
        vault.failPut = false;
        // Replaced but not confirmed: the whole change is made, also when the record cannot be read right after.
        ai::KeyRingUpdateOptions unconfirmed;
        unconfirmed.save.failAt = mg::platform::SaveStep::FolderFlush;
        auto in = ai::addKeyToRing(file, vault, "k3", kOther, 20 * kUsd, false, unconfirmed);
        CHECK(!in.ok() && in.error().code == "keyring.ledger_unconfirmed" && has(in.error().message, "is in place") && !has(in.error().message, "nothing was changed"));
        CHECK(vault.text("k3") == kOther && read(file).find("k3"));
        ai::KeyRingChange c;
        c.apply = [](ai::KeyRingLedger& l) { return ai::addKey(l, "k4"); };
        c.credential = [&] {
            CHECK(read(file).find("k4"));  // the entry comes first: a program that ends here leaves something the list shows
            std::ofstream(mg::pathFromUtf8(file), std::ios::binary | std::ios::trunc) << "{";
            return vault.put("k4", kSecret);
        };
        c.takeBack = [&] { return ai::takeBackCredentials(vault, {{"k4", kSecret}}); };
        auto blind = ai::updateKeyRingLedger(file, c, unconfirmed);
        CHECK(!blind.ok() && blind.error().code == "keyring.ledger_unconfirmed" && !has(blind.error().message, "nothing was changed") && vault.has("k4"));
    }
    // A removal: the record first, then the key; each failure is named and nothing is lost.
    {
        const std::string file = newRecord(dir, "removal", {"k1", "k2"});
        const std::string before = bytesOf(file);
        mgtest::MemoryVault vault;
        for (const char* l : {"k1", "k2"}) CHECK(vault.put(l, kSecret).ok());
        const auto removeWith = [&](mg::platform::SaveStep save, mg::platform::SaveStep putBack) {
            ai::KeyRingUpdateOptions o;
            o.save.failAt = save;
            o.putBack.failAt = putBack;
            ai::KeyRingSession s(read(file), ai::KeyRingStore{[&, o](const ai::KeyRingChange& c) { return ai::updateKeyRingLedger(file, c, o); }});
            return s.removeKey("k1", vault, nullptr, true);
        };
        using Step = mg::platform::SaveStep;
        auto unsaved = removeWith(Step::Replace, Step::None);
        CHECK(!unsaved.ok() && unsaved.error().code == "keyring.ledger_write" && has(unsaved.error().message, "nothing was changed") && vault.has("k1") && bytesOf(file) == before);
        vault.failRemove = true;
        auto kept = removeWith(Step::None, Step::None);
        CHECK(!kept.ok() && kept.error().code == "cred.delete_failed" && has(kept.error().message, "nothing was changed") && vault.has("k1") && bytesOf(file) == before);
        auto left = removeWith(Step::None, Step::Replace);
        CHECK(!left.ok() && has(left.error().message, "\"k1\" is removed from the ring, but its key is still stored") && !has(left.error().message, "nothing was changed"));
        CHECK(vault.has("k1") && read(file).find("k1")->removed);
        const auto notices = ai::leftoverKeyNotices(read(file), vault);
        CHECK(notices.size() == 1 && has(notices.front(), "\"k1\""));
    }
    // A lock that does not come free: refused in time, nothing touched. A change inside a change is refused at once.
    {
        const std::string file = newRecord(dir, "busy", {"k1"});
        mgtest::MemoryVault vault;
        ai::KeyRingUpdateOptions shortWait;
        shortWait.lockWait = milliseconds(200);
        CHECK(mgtest::whileAnotherProgramChanges(file, capTo("k1", 50 * kUsd), [&] {
            auto r = ai::addKeyToRing(file, vault, "k2", kSecret, 20 * kUsd, false, shortWait);
            CHECK(!r.ok() && r.error().code == "keyring.ledger_busy" && has(r.error().message, "nothing was changed"));
        }, milliseconds(3000)));
        CHECK(vault.labels().empty() && !read(file).find("k2"));
        CHECK(ai::updateKeyRingLedger(file, change([&](ai::KeyRingLedger&) {
                  auto inner = ai::updateKeyRingLedger(file, capTo("k1", 40 * kUsd));
                  CHECK(!inner.ok() && inner.error().code == "keyring.ledger_busy");
              })).ok());
        CHECK(read(file).find("k1")->capMicros == 50 * kUsd);
    }
    // A record that became damaged is refused and kept, not replaced by a new one.
    {
        const std::string file = newRecord(dir, "damaged", {"k1"});
        std::ofstream(mg::pathFromUtf8(file), std::ios::binary | std::ios::trunc) << "{";
        mgtest::MemoryVault vault;
        CHECK(ai::addKeyToRing(file, vault, "k2", kSecret).error().code == "keyring.ledger_corrupt" && bytesOf(file) == "{" && vault.labels().empty());
    }
}

void sessionCases(const fs::path& dir) {
    // Two sessions that were opened on the same record both book a cost.
    {
        const std::string file = newRecord(dir, "two", {"k1"});
        ai::KeyRingSession a(read(file), ai::keyRingStore(file)), b(read(file), ai::keyRingStore(file));
        for (auto* s : {&a, &b}) CHECK(s->preflight(2 * kUsd).ok());
        CHECK(read(file).find("k1")->reservedMicros == 4 * kUsd);
        for (auto* s : {&a, &b}) CHECK(s->settle("k1", 2 * kUsd, 1 * kUsd, false, false).ok());
        CHECK(read(file).find("k1")->spentMicros == 2 * kUsd && read(file).find("k1")->reservedMicros == 0);
        CHECK(b.snapshot().find("k1")->spentMicros == 2 * kUsd);
    }
    // Another program saves its old copy of the record while a session is open: refused, and the session's cost stays booked.
    {
        const std::string file = newRecord(dir, "stale", {"k1", "k2"});
        const ai::KeyRingLedger old = read(file);
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        CHECK(s.preflight(2 * kUsd).ok() && s.settle("k1", 2 * kUsd, kUsd, false, false).ok());
        const std::string before = bytesOf(file);
        const auto stale = ai::updateKeyRingLedger(file, change([&](ai::KeyRingLedger& l) { l = old; }));
        CHECK(!stale.ok() && stale.error().code == "keyring.spend_lowered" && bytesOf(file) == before);
        CHECK(s.preflight(kUsd).ok() && s.settle("k1", kUsd, kUsd, false, false).ok());
        CHECK(read(file).find("k1")->spentMicros == 2 * kUsd && read(file).find("k1")->reservedMicros == 0);
    }
    // Under an open session another program lowers the cap, removes the key, adds a key.
    {
        const std::string file = newRecord(dir, "open", {"k1", "k2", "k3"});
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        CHECK(s.preflight(kUsd).ok() && s.settle("k1", kUsd, kUsd, false, false).ok());
        CHECK(ai::updateKeyRingLedger(file, capTo("k1", kUsd + 5)).ok());
        CHECK(s.preflight(kUsd).value() == "k2");  // 5 micros are left on k1
        CHECK(s.settle("k2", kUsd, kUsd, false, false).ok());
        CHECK(read(file).find("k1")->capMicros == kUsd + 5);
        mgtest::MemoryVault vault;
        ai::KeyRingSession person(read(file), ai::keyRingStore(file));
        CHECK(person.removeKey("k2", vault, nullptr, true).ok());
        CHECK(ai::addKeyToRing(file, vault, "k4", kSecret).ok());
        const auto next = s.preflight(kUsd);
        CHECK(next.ok() && next.value() == "k3" && s.activeLabel() == "k3");
        CHECK(s.creditExhausted("k3").ok());
        const auto l = read(file);
        CHECK(l.find("k2")->removed && l.find("k2")->spentMicros == kUsd && l.find("k3")->exhausted && l.find("k4") && l.active == "k4");
    }
    // Every other change of a session against a program that is in the middle of its own.
    {
        const std::string file = newRecord(dir, "each", {"k1", "k2"});
        mgtest::MemoryVault vault;
        CHECK(vault.put("k2", kOther).ok());
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        const std::vector<std::function<mg::Status()>> mine = {
            [&] { return s.add("k3"); }, [&] { return s.setKeyCap("k2", 90 * kUsd); }, [&] { return s.recordTerms("k2", "v2", "page"); },
            [&] { return s.clearKeyExhausted("k2"); }, [&] { return s.removeKey("k2", vault, nullptr, true); }};
        std::int64_t cap = 80 * kUsd;
        for (const auto& f : mine) {
            cap -= kUsd;
            CHECK(mgtest::whileAnotherProgramChanges(file, capTo("k1", cap), [&] { CHECK(f().ok()); }, milliseconds(200)));
            CHECK(read(file).find("k1")->capMicros == cap);
        }
        const auto l = read(file);
        CHECK(l.find("k3") && l.find("k2")->capMicros == 90 * kUsd && l.find("k2")->terms->version == "v2" && l.find("k2")->removed && !vault.has("k2"));
    }
    // A cost that cannot be booked in time: its worst case stays reserved and the session sends nothing more.
    {
        const std::string file = newRecord(dir, "unbooked", {"k1"});
        ai::KeyRingUpdateOptions shortWait;
        shortWait.lockWait = milliseconds(200);
        ai::KeyRingSession s(read(file), ai::KeyRingStore{[&](const ai::KeyRingChange& c) { return ai::updateKeyRingLedger(file, c, shortWait); }});
        CHECK(s.preflight(2 * kUsd).ok());
        CHECK(mgtest::whileAnotherProgramChanges(file, capTo("k1", 50 * kUsd), [&] {
            const auto refused = s.preflight(kUsd);
            CHECK(!refused.ok() && refused.error().code == "keyring.ledger_busy" && has(refused.error().message, "nothing was changed or sent"));
            CHECK(s.settle("k1", 2 * kUsd, kUsd, false, false).error().code == "keyring.ledger_busy");
        }, milliseconds(3000)));
        CHECK(read(file).find("k1")->reservedMicros == 2 * kUsd && read(file).find("k1")->capMicros == 50 * kUsd);
        CHECK(s.preflight(1).error().code == "keyring.ledger_unsaved");
        CHECK(s.notices().size() == 1 && s.notices().front().kind == "ledger_unsaved");
    }
    // Booked, but the disk did not confirm it: said as it is, and the session stops.
    for (const bool reserving : {true, false}) {
        const std::string file = newRecord(dir, reserving ? "reserved" : "booked", {"k1"});
        ai::KeyRingUpdateOptions o;
        ai::KeyRingSession s(read(file), ai::KeyRingStore{[&](const ai::KeyRingChange& c) { return ai::updateKeyRingLedger(file, c, o); }});
        if (!reserving) CHECK(s.preflight(2 * kUsd).ok());
        o.save.failAt = mg::platform::SaveStep::FolderFlush;
        if (reserving) {
            const auto r = s.preflight(2 * kUsd);
            CHECK(!r.ok() && r.error().code == "keyring.ledger_unconfirmed" && has(r.error().message, "nothing was sent"));
            CHECK(has(r.error().message, ai::formatMicrosUsd(2 * kUsd) + " stay reserved on \"k1\"") && read(file).find("k1")->reservedMicros == 2 * kUsd);
        } else {
            CHECK(s.settle("k1", 2 * kUsd, kUsd, false, false).error().code == "keyring.ledger_unconfirmed");
            CHECK(read(file).find("k1")->spentMicros == kUsd && read(file).find("k1")->reservedMicros == 0);
            CHECK(s.notices().size() == 1 && has(s.notices().front().text, "is booked") && !has(s.notices().front().text, "stays reserved"));
        }
        CHECK(s.snapshot().find("k1")->spentMicros == read(file).find("k1")->spentMicros && s.snapshot().find("k1")->reservedMicros == read(file).find("k1")->reservedMicros);
        o.save.failAt = mg::platform::SaveStep::None;
        const auto next = s.preflight(1);
        CHECK(!next.ok() && next.error().code == "keyring.ledger_unsaved" && !has(next.error().message, "could not be recorded"));
    }
}

// A program that books `changes` costs of 7 micros on the shared key and gives its own key new terms each time.
int childSpend(const std::string& file, int changes) {
    int made = 0;
    const auto end = steady_clock::now() + std::chrono::seconds(90);
    while (made < changes && steady_clock::now() < end)
        if (ai::updateKeyRingLedger(file, change([](ai::KeyRingLedger& l) { l.find("k1")->spentMicros += 7; })).ok()) ++made;
    std::printf("made=%d\n", made);
    return made == changes ? 0 : 1;
}

void processCases(const std::string& self, const fs::path& dir) {
    const std::string program = "key_ring_update_check";
    mg::platform::BoundedOptions bounded;
    bounded.timeoutSeconds = 120;
    {
        const std::string file = newRecord(dir, "three", {"k1"});
        std::vector<std::thread> threads;
        std::vector<mg::platform::BoundedResult> results(3);
        for (auto& r : results)
            threads.emplace_back([&] { r = mg::platform::runBounded(self, {program, "child-spend", file, "20"}, bounded); });
        for (auto& t : threads) t.join();
        for (const auto& r : results) CHECK(r.exitCode == 0 && has(r.out, "made=20"));
        std::printf("spent %lld of 420\n", static_cast<long long>(read(file).find("k1")->spentMicros));
        CHECK(read(file).find("k1")->spentMicros == 3 * 20 * 7);
    }
    {
        const std::string file = newRecord(dir, "killed", {"k1"});
        const std::string mark = mg::pathToUtf8(dir / "killed" / "inside.txt");
        const auto r = mg::platform::runBounded(self, {program, "child-dies", file, mark}, bounded);
        CHECK(r.exitCode == 9 && fs::exists(mg::pathFromUtf8(mark)));
        const auto start = steady_clock::now();
        CHECK(ai::updateKeyRingLedger(file, capTo("k1", 50 * kUsd)).ok());
        CHECK(steady_clock::now() - start < std::chrono::seconds(2));
        CHECK(read(file).find("k1")->capMicros == 50 * kUsd && read(file).find("k1")->spentMicros == 0);
    }
    // Ended between the record and the key: the entry shows it, for an add and for a removal.
    {
        const std::string file = newRecord(dir, "between", {"k1"});
        CHECK(mg::platform::runBounded(self, {program, "child-dies-adding", file}, bounded).exitCode == 9);
        const Json view = ai::keyRingView(read(file), [](const std::string& l) { return l == "k1"; });
        CHECK(view["keys"].size() == 2 && !view["keys"].asArray()[1]["removed"].asBool() && !view["keys"].asArray()[1]["credential_present"].asBool());
        CHECK(mg::platform::runBounded(self, {program, "child-dies-removing", file}, bounded).exitCode == 9);
        mgtest::MemoryVault left;
        left.place("k1", kSecret);
        CHECK(read(file).find("k1")->removed && ai::leftoverKeyNotices(read(file), left).size() == 1);
    }
}
// A key store in which the program ends when it is asked to store or to delete.
class EndingVault : public ai::KeyVault {
public:
    mg::Status put(const std::string&, const std::string&) override { mg::platform::terminateNow(9); }
    mg::Result<bool> remove(const std::string&) override { mg::platform::terminateNow(9); }
    bool has(const std::string&) const override { return false; }
};
}  // namespace

MG_TEST_MAIN_ARGS(key_ring_update_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[1];
    if (mode == "child-spend" && argc > 3) return childSpend(argv[2], std::atoi(argv[3]));
    if (mode == "child-dies" && argc > 3) {
        (void)ai::updateKeyRingLedger(argv[2], change([&](ai::KeyRingLedger& l) {
            l.find("k1")->spentMicros = 1;
            std::ofstream(mg::pathFromUtf8(argv[3])) << "inside";
            mg::platform::terminateNow(9);
        }));
        return 1;
    }
    if (mode == "child-dies-adding" || mode == "child-dies-removing") {
        EndingVault vault;
        if (mode == "child-dies-adding") return ai::addKeyToRing(argv[2], vault, "k2", kSecret).ok() ? 0 : 1;
        ai::KeyRingSession s(read(argv[2]), ai::keyRingStore(argv[2]));
        return s.removeKey("k1", vault, nullptr, true).ok() ? 0 : 1;
    }
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    if (mode == "update") updateCases(dir);
    else if (mode == "session") sessionCases(dir);
    else if (mode == "processes") processCases(argv[0], dir);
    else return 2;
    if (failures) return 1;
    std::printf("key_ring_update_check: OK %s\n", mode.c_str());
    return 0;
}
