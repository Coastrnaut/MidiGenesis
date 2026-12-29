// MG-4683: a stored key is never lost silently. Several key-ring records can use one key store.
//   key_store_check store|remove|race <own folder>
// Pretend keys and a vault in memory; no network and no key store of the machine.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "../../support/key_ring_writer.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace fs = std::filesystem;
namespace ai = mg::ai;
using std::chrono::milliseconds;

namespace {
int failures = 0;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); \
            ++failures;                                             \
        }                                                           \
    } while (false)

const std::string kA = "sk-ant-api03-FAKE-pretend-key-aaaaaaaaaaaa";
const std::string kB = "sk-ant-api03-FAKE-pretend-key-bbbbbbbbbbbb";
const std::string kC = "sk-ant-api03-FAKE-pretend-key-cccccccccccc";

bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }
bool showsKey(const std::string& text) { return has(text, "pretend-key"); }
std::string bytesOf(const std::string& file) {
    std::ifstream in(mg::pathFromUtf8(file), std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
std::string record(const fs::path& dir, const std::string& name) { return mg::pathToUtf8(dir / name / "ring.json"); }
ai::KeyRingLedger read(const std::string& file) { return ai::loadKeyRingLedger(file).value(); }

void storeCases(const fs::path& dir) {
    // The record was lost: the key under k1 is still stored, and another key is given.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "other-key");
        vault.place("k1", kA);
        const auto r = ai::addKeyToRing(file, vault, "k1", kB);
        CHECK(!r.ok() && r.error().code == "keyring.label_stored" && has(r.error().message, "\"k1\"") && has(r.error().message, "the key you gave was not stored"));
        CHECK(!r.ok() && !showsKey(r.error().message));
        CHECK(vault.text("k1") == kA && vault.puts == 0 && bytesOf(file).empty());
        // The same key: the entry is made and nothing is written to the store. Spaces around it do not matter.
        const auto same = ai::addKeyToRing(file, vault, "k1", "  " + kA + "\n");
        CHECK(same.ok() && same.value().alreadyStored && same.value().ledger.find("k1"));
        CHECK(vault.text("k1") == kA && vault.puts == 0);
        const auto fresh = ai::addKeyToRing(file, vault, "k2", kB);
        CHECK(fresh.ok() && !fresh.value().alreadyStored && vault.text("k2") == kB);
    }
    // Something that is not a Claude key, and a store that cannot say.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "damaged");
        vault.place("k1", "damaged");
        const auto r = ai::addKeyToRing(file, vault, "k1", kB);
        CHECK(!r.ok() && r.error().code == "keyring.label_stored" && vault.text("k1") == "damaged");
        vault.place("k1", kA);
        vault.silent = true;
        const auto s = ai::addKeyToRing(file, vault, "k1", kB);
        CHECK(!s.ok() && s.error().code == "keyring.store_unreadable" && has(s.error().message, "the key you gave was not stored"));
        vault.silent = false;
        CHECK(vault.text("k1") == kA && vault.puts == 0 && bytesOf(file).empty());
    }
    // Another program stores its key between the first look and the storing: it stays, and the record is put back.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "between");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        const std::string before = bytesOf(file);
        std::vector<ai::StoredCredential> mine;
        ai::KeyRingChange c;
        c.apply = [](ai::KeyRingLedger& l) { return ai::addKey(l, "k2"); };
        c.credential = [&] {
            vault.place("k2", kC);
            return ai::storeNewCredential(vault, "k2", kB, mine);
        };
        c.takeBack = [&] { return ai::takeBackCredentials(vault, mine); };
        const auto r = ai::updateKeyRingLedger(file, c);
        CHECK(!r.ok() && r.error().code == "keyring.label_stored" && has(r.error().message, "nothing was changed"));
        CHECK(mine.empty() && vault.text("k2") == kC && bytesOf(file) == before);
    }
    // Undoing: only what this call stored, and only while it is still exactly that key.
    {
        mgtest::MemoryVault vault;
        std::vector<ai::StoredCredential> mine;
        vault.place("k1", kA);
        CHECK(ai::storeNewCredential(vault, "k1", kA, mine).ok() && mine.empty());
        CHECK(ai::storeNewCredential(vault, "k2", kB, mine).ok() && ai::storeNewCredential(vault, "k3", kC, mine).ok() && mine.size() == 2);
        vault.place("k3", kA);  // another program
        const std::string kept = ai::takeBackCredentials(vault, mine);
        CHECK(has(kept, "is stored under \"k3\"; it was kept") && !has(kept, "k2") && !showsKey(kept));
        CHECK(vault.text("k1") == kA && !vault.has("k2") && vault.text("k3") == kA);
        // It cannot be deleted, or the store cannot say: named, without key text.
        vault.place("k2", kB);
        vault.failRemove = true;
        const std::string left = ai::takeBackCredentials(vault, {{"k2", kB}});
        CHECK(has(left, "\"k2\" is stored but has no entry") && !showsKey(left));
        vault.silent = true;
        CHECK(has(ai::takeBackCredentials(vault, {{"k2", kB}}), "\"k2\" may still be stored"));
    }
    // A fault is reported although the key was stored: it is taken out again.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "fault-stored");
        vault.faultAfterPut = true;
        const auto r = ai::addKeyToRing(file, vault, "k1", kA);
        CHECK(!r.ok() && r.error().code == "cred.write_failed" && has(r.error().message, "nothing was changed"));
        CHECK(vault.labels().empty() && read(file).keys.empty());
    }
    // Storing fails and the record cannot be put back: the text says what is stored now, so its advice deletes no good key.
    {
        ai::KeyRingUpdateOptions notBack;
        notBack.putBack.failAt = mg::platform::SaveStep::Replace;
        const auto failed = [&](const std::string& name, const std::function<void(mgtest::MemoryVault&)>& plant) {
            mgtest::MemoryVault vault;
            std::vector<ai::StoredCredential> mine;
            vault.place("k1", kA);
            ai::KeyRingChange c;
            c.apply = [](ai::KeyRingLedger& l) {
                auto s = ai::addKey(l, "k1");
                return s.ok() ? ai::addKey(l, "k2") : s;
            };
            c.credential = [&]() -> mg::Status {
                CHECK(ai::storeNewCredential(vault, "k1", kA, mine).ok());
                plant(vault);
                return ai::storeNewCredential(vault, "k2", kB, mine);
            };
            c.takeBack = [&] { ai::takeBackCredentials(vault, mine); };
            c.tell = [&](bool back) { return back ? ai::stillStoredText(vault, mine) : ai::stillListedText(vault, {{"k1", kA}, {"k2", kB}}, mine); };
            const auto r = ai::updateKeyRingLedger(record(dir, name), c, notBack);
            CHECK(!r.ok() && vault.text("k1") == kA && read(record(dir, name)).find("k2"));
            const std::string text = r.ok() ? std::string() : r.error().message;
            CHECK(!has(text, "nothing was changed") && !has(text, "remove \"k1\"") && !showsKey(text));
            return text;
        };
        const std::string refused = failed("tell-refused", [](mgtest::MemoryVault& v) { v.failPut = true; });
        CHECK(has(refused, "\"k1\" is listed in the ring with the key that was already stored before") && has(refused, "\"k2\" is listed in the ring without its key"));
        const std::string another = failed("tell-another", [](mgtest::MemoryVault& v) { v.place("k2", kC); });
        CHECK(has(another, "the key stored under it is not yours") && has(another, "do not delete that key") && !has(another, "remove \"k2\""));
        const std::string stuck = failed("tell-stuck", [](mgtest::MemoryVault& v) { v.faultAfterPut = true; v.failRemove = true; });
        CHECK(has(stuck, "\"k2\" is listed in the ring and its key is stored") && !has(stuck, "no entry") && !has(stuck, "without its key"));
        const std::string silent = failed("tell-silent", [](mgtest::MemoryVault& v) { v.silent = true; });
        CHECK(has(silent, "\"k2\" is listed in the ring, but the key store could not say") && !has(silent, "without its key"));
    }
    // A label that differs only in upper and lower case is refused, also when the other one is removed.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "case");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        for (int i = 0; i < 2; ++i) {
            const auto r = ai::addKeyToRing(file, vault, "K1", kA);
            CHECK(!r.ok() && r.error().code == "keyring.duplicate_label" && has(r.error().message, "\"k1\"") && read(file).keys.size() == 1);
            ai::KeyRingSession s(read(file), ai::keyRingStore(file));
            CHECK(i > 0 || s.removeKey("k1", vault).ok());
        }
    }
    // The record keeps a check value of its own key, never key text, and an older record without one still loads.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "mark");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        const std::string mark = read(file).find("k1")->mark;
        CHECK(ai::keyHasMark(kA, mark) && !ai::keyHasMark(kB, mark) && !ai::keyHasMark(kA, "") && mark != ai::makeKeyMark(kA) && !showsKey(bytesOf(file)));
        ai::KeyRingLedger l = read(file);
        l.keys.front().mark.clear();
        CHECK(ai::saveKeyRingLedger(file, l).ok() && !has(bytesOf(file), "key_mark") && ai::loadKeyRingLedger(file).ok());
        l.keys.front().mark = "not a mark";
        CHECK(!ai::ledgerFromJson(ai::ledgerToJson(l)).ok());
    }
    // Another program is storing and does not finish.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "busy");
        std::atomic<bool> held{false}, done{false};
        std::thread other([&] {
            mg::platform::NamedProcessLock lock("mgkeyring-store");
            while (!lock.acquire(false)) std::this_thread::sleep_for(milliseconds(2));
            held = true;
            while (!done) std::this_thread::sleep_for(milliseconds(2));
        });
        while (!held) std::this_thread::sleep_for(milliseconds(1));
        ai::KeyRingUpdateOptions shortWait;
        shortWait.lockWait = milliseconds(100);  // the lock is shared by the machine's programs: held briefly
        const auto r = ai::addKeyToRing(file, vault, "k1", kA, ai::kDefaultKeyCapMicros, false, shortWait);
        done = true;
        other.join();
        CHECK(!r.ok() && r.error().code == "keyring.store_busy" && has(r.error().message, "nothing was changed"));
        CHECK(vault.puts == 0 && read(file).keys.empty());
    }
}

void removeCases(const fs::path& dir) {
    const auto removeK1 = [](const std::string& file, mgtest::MemoryVault& vault) {
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        return s.removeKey("k1", vault);
    };
    const auto leftovers = [](const std::string& file, const mgtest::MemoryVault& vault) {
        return ai::leftoverKeyNotices(read(file), vault).size();
    };
    // A fault although the key was deleted: the store says that nothing is there, so the removal is complete.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "fault-deleted");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        vault.faultAfterRemove = true;
        CHECK(removeK1(file, vault).ok() && read(file).find("k1")->removed && vault.labels().empty());
    }
    // "Nothing deleted" while the key is still there, or while the store cannot say: the entry stays.
    for (const bool silent : {false, true}) {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, silent ? "silent" : "still-there");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        const std::string before = bytesOf(file);
        vault.deletesNothing = true;
        vault.silent = silent;
        const auto r = removeK1(file, vault);
        CHECK(!r.ok() && has(r.error().message, "nothing was changed") && bytesOf(file) == before);
        CHECK(vault.text("k1") == kA);
    }
    // The key was lost before: removing the entry works. A damaged value under a removed entry is shown.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "lost");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok() && vault.remove("k1").ok());
        CHECK(removeK1(file, vault).ok() && read(file).find("k1")->removed && leftovers(file, vault) == 0);
        vault.place("k1", "damaged");
        CHECK(leftovers(file, vault) == 1);
    }
    // Another ring's key is stored under this entry's label, or the stored key cannot be read: it is kept, and the person is told.
    for (const bool unreadable : {false, true}) {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, unreadable ? "kept-unreadable" : "kept-other"), second = record(dir, unreadable ? "second-u" : "second-o");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok() && vault.remove("k1").ok());
        CHECK(ai::addKeyToRing(second, vault, "k1", kB).ok());
        CHECK(leftovers(file, vault) == 1 && leftovers(second, vault) == 0);
        vault.unreadable = unreadable;
        std::string told;
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        CHECK(s.removeKey("k1", vault, &told).ok() && read(file).find("k1")->removed);
        CHECK(vault.text("k1") == kB && has(told, "was kept") && has(told, unreadable ? "could not be compared" : "is not the one this ring added") && !showsKey(told));
    }
    // This ring's own key, and a key of an entry without a check value: deleted, and the answer says for whom.
    for (const bool marked : {true, false}) {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, marked ? "own" : "no-mark");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        ai::KeyRingLedger l = read(file);
        if (!marked) l.keys.front().mark.clear();
        CHECK(ai::saveKeyRingLedger(file, l).ok());
        std::string told;
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        CHECK(s.removeKey("k1", vault, &told, !marked).ok() && vault.labels().empty() && has(told, "is deleted for every ring on this computer"));
    }
    // The disk did not confirm the record: the removal is in place, and the error itself says what happened to the stored key.
    for (const bool own : {true, false}) {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, own ? "unconfirmed-own" : "unconfirmed-other");
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok());
        if (!own) vault.place("k1", kB);
        ai::KeyRingUpdateOptions o;
        o.save.failAt = mg::platform::SaveStep::FolderFlush;
        ai::KeyRingSession s(read(file), ai::keyRingStore(file, o));
        const auto r = s.removeKey("k1", vault);
        CHECK(!r.ok() && r.error().code == "keyring.ledger_unconfirmed" && read(file).find("k1")->removed);
        CHECK(has(r.error().message, own ? "is deleted for every ring on this computer" : "was kept") && !has(r.error().message, "nothing was changed") && !showsKey(r.error().message));
        CHECK(vault.text("k1") == (own ? std::string() : kB));
    }
    // A ring from before that has both "k1" and "K1": one stored key. It goes only with the last entry that may use it.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "both-cases");
        ai::KeyRingLedger l;
        for (const char* label : {"k1", "K1"}) {
            ai::RingKey k;
            k.label = label;
            l.keys.push_back(k);
        }
        l.active = "k1";
        CHECK(ai::saveKeyRingLedger(file, l).ok() && vault.put("K1", kA).ok());
        std::string told;
        ai::KeyRingSession s(read(file), ai::keyRingStore(file));
        CHECK(s.removeKey("k1", vault, &told).ok() && vault.text("K1") == kA && has(told, "because \"K1\"") && leftovers(file, vault) == 0);
        CHECK(s.removeKey("K1", vault, &told, true).ok() && vault.labels().empty());
    }
    // Two entries share the key, so nobody has to be asked. Then another program removes one of them: now the removal would delete
    // the key. It is refused with the question, and nothing is changed until the person agreed.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "question-under-lock");
        ai::KeyRingLedger l;
        for (const char* label : {"k1", "K1"}) {
            ai::RingKey k;
            k.label = label;
            l.keys.push_back(k);
        }
        l.active = "k1";
        CHECK(ai::saveKeyRingLedger(file, l).ok() && vault.put("k1", kA).ok());
        ai::KeyRingSession mine(read(file), ai::keyRingStore(file)), other(read(file), ai::keyRingStore(file));
        CHECK(ai::removalQuestion(mine.snapshot(), "k1").empty());
        CHECK(other.removeKey("K1", vault).ok() && vault.text("k1") == kA);
        const std::string before = bytesOf(file);
        const auto refused = mine.removeKey("k1", vault);
        CHECK(!refused.ok() && refused.error().code == "keyring.confirm_delete" && has(refused.error().message, "also for any other key ring that uses it"));
        CHECK(vault.text("k1") == kA && bytesOf(file) == before);
        CHECK(mine.removeKey("k1", vault, nullptr, true).ok() && vault.labels().empty() && read(file).find("k1")->removed);
    }
    // The store cannot say, and an empty ring: the list says so.
    {
        mgtest::MemoryVault vault;
        const std::string file = record(dir, "list");
        CHECK(leftovers(file, vault) == 1);
        CHECK(ai::addKeyToRing(file, vault, "k1", kA).ok() && leftovers(file, vault) == 0);
        vault.silent = true;
        const auto notices = ai::leftoverKeyNotices(read(file), vault);
        CHECK(notices.size() == 1 && has(notices.front(), "could not say") && has(notices.front(), "\"k1\""));
    }
}

// The store is slow: without one lock for both programs, both would see an empty label.
class SlowVault : public mgtest::MemoryVault {
public:
    mg::Status put(const std::string& label, const std::string& secret) override {
        std::this_thread::sleep_for(milliseconds(20));
        return MemoryVault::put(label, secret);
    }
};

void raceCases(const fs::path& dir) {
    for (int i = 0; i < 20; ++i) {
        SlowVault vault;
        const std::string files[] = {record(dir, "one-" + std::to_string(i)), record(dir, "two-" + std::to_string(i))};
        const std::string keys[] = {kA, kB};
        bool ok[] = {false, false};
        std::string code[2];
        std::vector<std::thread> threads;
        for (int p = 0; p < 2; ++p)
            threads.emplace_back([&, p] {
                const auto r = ai::addKeyToRing(files[p], vault, "k1", keys[p]);
                ok[p] = r.ok();
                if (!r.ok()) code[p] = r.error().code;
            });
        for (auto& t : threads) t.join();
        CHECK(ok[0] != ok[1] && vault.puts == 1);
        const int won = ok[0] ? 0 : 1;
        CHECK(code[1 - won] == "keyring.label_stored" && vault.text("k1") == keys[won]);
        CHECK(read(files[won]).find("k1") && read(files[1 - won]).keys.empty());
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(key_store_check, int argc, char** argv) {
    if (argc < 3) return 2;
    const std::string mode = argv[1];
    const fs::path dir = mg::pathFromUtf8(argv[2]);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    if (mode == "store") storeCases(dir);
    else if (mode == "remove") removeCases(dir);
    else if (mode == "race") raceCases(dir);
    else return 2;
    if (failures) return 1;
    std::printf("key_store_check: OK %s\n", mode.c_str());
    return 0;
}
