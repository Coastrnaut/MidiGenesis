// MG-5239 (User Story 2): several writers of one key ring file. Two threads and two programs lose nothing; a run decides on the file as
// it is at that moment; a file that is in use, older, gone or damaged is left as it is, and the run sends nothing more. Starts copies of
// itself as the other programs. Offline, invented keys without secrets, 0 sends.
//   key_ring_file_check run <self exe> <work folder>
#include "mg_test_main.h"
#include "../../support/lock_name_taken.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"

namespace fs = std::filesystem;
namespace ai = mg::ai;
using namespace std::chrono_literals;

namespace {
int failures = 0;
std::string self;
constexpr const char* kBusy = "another program is using the key list; nothing was changed. Try again";
constexpr const char* kNoLock = "the lock of the key list could not be made on this computer; nothing was changed";
// What a paid run says: from a request on "nothing was changed" isn't true for it (FR-029).
constexpr const char* kBusyRun = "another program is using the key list";
constexpr const char* kNoLockRun = "the lock of the key list could not be made on this computer";
constexpr const char* kChanged = "the key list is older than what this program has seen (a key or an amount is missing); it was left as it is";

void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

std::string bytesOf(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
void put(const fs::path& p, const std::string& text) { std::ofstream(p, std::ios::binary | std::ios::trunc) << text; }

ai::KeyRingLedger ring(std::vector<std::string> labels) {
    ai::KeyRingLedger l;
    for (const auto& label : labels) {
        check(ai::addKey(l, label, 1'000'000).ok(), "a key is added");
        l.keys.back().terms = ai::KeyTerms{"2026-11-01", "test terms", "2026-12-01T00:00:00.000Z"};
    }
    return l;
}
ai::KeyRingLedger saved(const std::string& file) {
    auto l = ai::loadKeyRingLedger(file);
    check(l.ok(), "the file can be read");
    return l.ok() ? l.value() : ai::KeyRingLedger{};
}

// A session as the paid client makes one.
struct Run {
    std::vector<std::string> notices;
    ai::KeyRingSession session;
    explicit Run(const std::string& file, std::chrono::milliseconds wait = 60s)
        : session(saved(file), [file](const ai::KeyRingLedger& l) { return ai::saveKeyRingLedger(file, l); }, {},
                  [this](const ai::KeyRingNotice& n) { notices.push_back(n.kind + ": " + n.text); }, [] { return std::string("2026-12-06T10:00:00.000Z"); }) {
        session.followFile(file, wait);
    }
};
void saysForARun(const Run& run, const std::string& reason, const std::string& also, const std::string& what) {
    const std::string text = run.notices.empty() ? std::string() : run.notices.back();
    check(text.find("Paid Claude work stopped") != std::string::npos && text.find(reason) != std::string::npos && text.find(also) != std::string::npos &&
              text.find("The run was stopped") != std::string::npos,
          what + ", got: " + text);
    for (const auto& n : run.notices) check(n.find("nothing was changed") == std::string::npos, what + ": a run says that nothing was changed: " + n);
}

// Changes for the counting test: each step of either kind is one change of the file. "pay" is a run that reserves and books 1; "cap" is
// a person who raises the limit by 1.
bool changeMany(const std::string& what, const std::string& file, int steps) {
    bool ok = true;
    if (what == "pay") {
        Run run(file);
        for (int i = 0; i < steps / 2; ++i) ok = run.session.preflight(1).ok() && run.session.settle("k1", 1, 1, false, false).ok() && ok;
    } else {
        for (int i = 0; i < steps; ++i) {
            auto held = ai::holdKeyRing(file, 60s);
            if (!held.ok()) return false;
            ai::KeyRingLedger l = held.value().ledger;
            l.find("k1")->capMicros += 1;
            ok = ai::saveKeyRingLedger(file, l).ok() && ok;
        }
    }
    return ok;
}

mg::platform::BoundedResult child(const std::vector<std::string>& args) {
    mg::platform::BoundedOptions o;
    o.timeoutSeconds = 240;
    std::vector<std::string> all{"key_ring_file_check", "child"};
    all.insert(all.end(), args.begin(), args.end());
    return mg::platform::runBounded(self, all, o);
}

bool waitForFile(const fs::path& p) {
    std::error_code ec;
    for (int i = 0; i < 6000 && !fs::exists(p, ec); ++i) std::this_thread::sleep_for(5ms);
    return fs::exists(p, ec);
}

int childMain(const std::vector<std::string>& a) {
    if (a[0] == "change") return changeMany(a[1], a[2], std::atoi(a[3].c_str())) ? 0 : 1;
    // hold <file> <mark>: takes the file, says so and ends without letting go of it.
    const auto held = ai::holdKeyRing(a[1]);
    if (!held.ok()) return 1;
    put(mg::pathFromUtf8(a[2]), "held");
    std::this_thread::sleep_for(2s);
    std::_Exit(7);
}

// SC-002: 200 changes of each of two writers at the same time, first as threads, then as programs.
void nothingIsLost(const fs::path& dir) {
    for (const bool programs : {false, true}) {
        const std::string how = programs ? "two programs" : "two threads";
        const std::string file = mg::pathToUtf8(dir / (programs ? "programs.json" : "threads.json"));
        check(ai::saveKeyRingLedger(file, ring({"k1"})).ok(), "the file is made");
        bool ok[2] = {false, false};
        std::vector<std::thread> writers;
        for (int i = 0; i < 2; ++i)
            writers.emplace_back([&, i] {
                const std::string what = i == 0 ? "pay" : "cap";
                ok[i] = programs ? child({"change", what, file, "200"}).exitCode.value_or(-1) == 0 : changeMany(what, file, 200);
            });
        for (auto& w : writers) w.join();
        const auto l = saved(file);
        const ai::RingKey* k = l.find("k1");
        check(ok[0] && ok[1], how + ": every step succeeds");
        check(k && k->spentMicros == 100 && k->reservedMicros == 0 && k->capMicros == 1'000'200, how + ": 400 of 400 changes are in the file");
    }
}

// Scenarios 1 to 4.
void aRunSeesTheFile(const fs::path& dir) {
    const std::string file = mg::pathToUtf8(dir / "run.json");
    check(ai::saveKeyRingLedger(file, ring({"k1", "k2"})).ok(), "the file is made");
    Run run(file);
    check(run.session.preflight(1000).ok(), "the first request is reserved");
    {   // the person adds a key, removes nothing yet
        auto held = ai::holdKeyRing(file);
        check(held.ok() && ai::addKey(held.value().ledger, "k3", 500'000).ok(), "the person adds k3");
        if (held.ok()) {
            held.value().ledger.find("k3")->terms = ai::KeyTerms{"2026-11-01", "test terms", "2026-12-01T00:00:00.000Z"};
            check(ai::saveKeyRingLedger(file, held.value().ledger).ok(), "it is saved");
        }
    }
    check(run.session.settle("k1", 1000, 700, false, false).ok(), "the answer is booked");
    auto l = saved(file);
    check(l.find("k3") && l.find("k1")->spentMicros == 700 && l.find("k1")->reservedMicros == 0, "1: the new key and the booked amount are in the file");
    {
        auto held = ai::holdKeyRing(file);
        check(held.ok() && ai::setCap(held.value().ledger, "k1", 5'000).ok() && ai::saveKeyRingLedger(file, held.value().ledger).ok(), "the person lowers a limit");
    }
    l = saved(file);
    check(l.find("k1")->spentMicros == 700 && l.find("k1")->capMicros == 5'000, "2: the booked amount and the new limit are in the file");
    const auto over = run.session.preflight(4'400);
    check(over.ok() && over.value() == "k2", "4: a request over the lowered limit goes to the next key");
    check(over.ok() && run.session.settle("k2", 4'400, {}, true, false).ok(), "it is given back");
    {
        auto held = ai::holdKeyRing(file);
        check(held.ok(), "the person removes the active key");
        if (held.ok()) {
            held.value().ledger.find("k2")->removed = true;
            held.value().ledger.active = "k3";
            check(ai::saveKeyRingLedger(file, held.value().ledger).ok(), "it is saved");
        }
    }
    const auto next = run.session.preflight(10'000);
    check(next.ok() && next.value() == "k3" && saved(file).find("k2")->removed, "3: the removed key isn't used and stays removed");
}

// Scenario 5, for each step of a run and for a person's change.
void whileAnotherProgramHoldsIt(const fs::path& dir) {
    const std::string file = mg::pathToUtf8(dir / "busy.json");
    check(ai::saveKeyRingLedger(file, ring({"k1", "k2"})).ok(), "the file is made");
    Run person(file, 200ms), reserving(file, 200ms), booking(file, 200ms), refused(file, 200ms);
    check(booking.session.preflight(100).ok(), "one request is under way");
    std::string before;
    {
        const auto held = ai::holdKeyRing(file);
        check(held.ok(), "the test holds the file");
        before = bytesOf(dir / "busy.json");
        const auto again = ai::holdKeyRing(mg::pathToUtf8(dir / "x" / ".." / "busy.json"), 200ms);
        check(!again.ok() && again.error().code == "keyring.ledger_busy" && again.error().message == kBusy, "another way to write the path is the same file");
        const auto cap = person.session.setKeyCap("k1", 2'000'000);
        check(!cap.ok() && cap.error().code == "keyring.ledger_busy" && cap.error().message == kBusy, "5: a change is refused with its reason");
        const auto r = reserving.session.preflight(100);
        check(!r.ok() && r.error().code == "keyring.ledger_busy" && r.error().message == std::string(kBusyRun) + "; this request was not sent", "5: a run doesn't reserve");
        check(!booking.session.settle("k1", 100, 60, false, false).ok(), "5: a run doesn't book");
        check(!refused.session.creditExhausted("k1").ok(), "5: a run doesn't mark a key");
        check(bytesOf(dir / "busy.json") == before, "5: nothing is changed");
        const auto start = std::chrono::steady_clock::now();
        check(ai::loadKeyRingLedger(file).ok() && std::chrono::steady_clock::now() - start < 2s, "reading the list doesn't wait");
    }
    check(person.session.setKeyCap("k1", 2'000'000).ok(), "a person can try again");
    before = bytesOf(dir / "busy.json");
    for (Run* run : {&reserving, &booking, &refused}) {
        check(!run->session.preflight(1).ok(), "5: a run that was stopped sends nothing more");
        saysForARun(*run, kBusyRun, run == &reserving ? "this request was not sent" : "", "5: it says why");
    }
    saysForARun(booking, kBusyRun, "Its worst case stays reserved on key \"k1\"", "5: the cost was below the reservation");
    saysForARun(refused, kBusyRun, "Paid Claude work stopped: key \"k1\" has no credit left, and this could not be recorded: ", "5: a key without credit");
    check(bytesOf(dir / "busy.json") == before, "5: a stopped run writes nothing");
}

// Scenario 6: each way in which the file can hold less than the run knows.
void anOlderFile(const fs::path& dir) {
    struct Row {
        std::string what;
        std::function<void(ai::KeyRingLedger&)> damage;
        std::string code = "keyring.ledger_changed";
    };
    const std::vector<Row> rows = {
        {"a key is missing", [](ai::KeyRingLedger& l) { l.keys.pop_back(); }},
        {"a removed key is back", [](ai::KeyRingLedger& l) { l.find("k0")->removed = false; }},
        {"an amount spent is lower", [](ai::KeyRingLedger& l) { l.find("k1")->spentMicros -= 1; }},
        {"an amount reserved is lower", [](ai::KeyRingLedger& l) { l.find("k1")->reservedMicros -= 1; }},
        {"a change of key is missing", [](ai::KeyRingLedger& l) { l.rollovers.clear(); }},
        {"the file is gone", {}},
        {"the file is damaged", {}, "keyring.ledger_corrupt"},
    };
    const fs::path path = dir / "older.json";
    const std::string file = mg::pathToUtf8(path);
    for (const Row& row : rows)
        for (const bool booking : {false, true}) {
            auto l = ring({"k0", "k1", "k2"});
            l.find("k0")->removed = true;
            l.active = "k1";
            l.find("k1")->spentMicros = 500;
            l.rollovers.push_back({"2026-12-05T10:00:00.000Z", "k0", "k1", ai::RolloverReason::KeyRemoved, {}});
            check(ai::saveKeyRingLedger(file, l).ok(), "the file is made");
            Run run(file);
            check(run.session.preflight(100).ok(), "one request is under way");
            l = saved(file);
            if (row.damage) {
                row.damage(l);
                check(ai::saveKeyRingLedger(file, l).ok(), "the older file is in place");
            } else if (row.code == "keyring.ledger_corrupt") {
                put(path, "{ half a file");
            } else {
                fs::remove(path);
            }
            const std::string before = bytesOf(path);
            const std::string what = "6: " + row.what + (booking ? ", booking" : ", reserving");
            std::string code, text;
            if (booking) {
                const auto s = run.session.settle("k1", 100, 60, false, false);
                if (!s.ok()) code = s.error().code, text = s.error().message;
            } else {
                const auto s = run.session.preflight(1);
                if (!s.ok()) code = s.error().code, text = s.error().message;
            }
            check(code == row.code && (code != "keyring.ledger_changed" || text == std::string(kChanged) + (booking ? "" : "; this request was not sent")), what + ": refused, got " + code + " " + text);
            check(!run.session.preflight(1).ok() && !run.notices.empty(), what + ": the run sends nothing more and says so");
            check(bytesOf(path) == before && fs::exists(path) == (row.what != "the file is gone"), what + ": the file is left as it is");
        }
    // What a person may change at any time is no older file, and a paid run may give a reservation back while a person decides.
    auto l = ring({"k1", "k2"});
    l.find("k1")->exhausted = true;
    l.find("k1")->reservedMicros = 900;
    check(ai::saveKeyRingLedger(file, l).ok(), "the file is made");
    Run run(file), person(file);
    l.find("k1")->exhausted = false;
    l.find("k1")->capMicros = 400'000;
    l.find("k1")->terms.reset();
    l.active = "k2";
    check(ai::saveKeyRingLedger(file, l).ok() && run.session.preflight(100).ok(), "a limit, the terms, the credit mark and the active key may change");
    l = saved(file);
    l.find("k1")->reservedMicros = 0;
    check(ai::saveKeyRingLedger(file, l).ok() && person.session.setKeyCap("k1", 300'000).ok(), "a reservation given back doesn't stop a person's change");
}

// Ruling 466: no lock means no, at once and with the true reason.
void aLockThatCannotBeMade(const fs::path& dir) {
    const std::string file = mg::pathToUtf8(dir / "nolock.json");
    check(ai::saveKeyRingLedger(file, ring({"k1"})).ok(), "the file is made");
    Run person(file), reserving(file), booking(file);
    check(booking.session.preflight(100).ok(), "one request is under way");
    const std::string before = bytesOf(dir / "nolock.json");
    const auto says = [](const auto& r) { return !r.ok() && r.error().code == "keyring.lock_failed" && r.error().message == kNoLock; };
    {
        const mgtest::LockNameTaken name(file);
        check(name.taken(), "the name is taken");
        const auto start = std::chrono::steady_clock::now();
        check(says(ai::holdKeyRing(file)), "no lock: the file can't be held");
        check(says(person.session.setKeyCap("k1", 2'000'000)), "no lock: a change is refused");
        const auto r = reserving.session.preflight(1);
        check(!r.ok() && r.error().code == "keyring.lock_failed" && r.error().message == std::string(kNoLockRun) + "; this request was not sent", "no lock: a run doesn't reserve");
        check(!booking.session.settle("k1", 100, 60, false, false).ok(), "no lock: a run doesn't book");
        check(std::chrono::steady_clock::now() - start < 5s, "no lock: nobody waits for it");
    }
    for (Run* run : {&reserving, &booking}) {
        check(!run->session.preflight(1).ok(), "no lock: a run that was stopped sends nothing more");
        saysForARun(*run, kNoLockRun, "", "no lock: it says why");
    }
    check(bytesOf(dir / "nolock.json") == before, "no lock: nothing is changed");
    check(person.session.setKeyCap("k1", 2'000'000).ok(), "with the lock a person can try again");
}

// FR-026: the part of an answer's cost above its reservation is handed out before the file is asked for, and again when it is booked.
void whatIsAboveTheReservation(const fs::path& dir) {
    const std::string file = mg::pathToUtf8(dir / "above.json");
    check(ai::saveKeyRingLedger(file, ring({"k1"})).ok(), "the file is made");
    Run run(file, 200ms);
    std::vector<std::string> told;  // label, amount, booked, and what the file held at that moment
    run.session.setExtraRecord([&](const std::string& label, std::int64_t extra, bool booked) {
        const auto l = saved(file);
        told.push_back(label + " " + std::to_string(extra) + (booked ? " booked " : " missing ") + std::to_string(l.find("k1")->spentMicros) + "/" +
                       std::to_string(l.find("k1")->reservedMicros));
        return mg::okStatus();
    });
    const auto is = [&](const std::vector<std::string>& expected, const std::string& what) {
        std::string got;
        for (const auto& t : told) got += "[" + t + "]";
        check(told == expected, what + ", got " + got);
        told.clear();
    };
    check(run.session.preflight(100).ok() && run.session.settle("k1", 100, 60, false, false).ok(), "an answer below its reservation");
    check(run.session.preflight(100).ok() && run.session.settle("k1", 100, 100, false, false).ok(), "an answer that cost its reservation");
    check(run.session.preflight(100).ok() && run.session.settle("k1", 100, {}, true, false).ok(), "a free refusal");
    is({}, "FR-026: nothing is above the reservation");
    check(run.session.preflight(100).ok() && run.session.settle("k1", 100, 170, false, false).ok(), "an answer above its reservation");
    is({"k1 70 missing 160/100", "k1 70 booked 330/0"}, "FR-026: before and after the file is written");
    check(run.session.preflight(100).ok(), "one more request");
    {
        const auto held = ai::holdKeyRing(file);
        check(held.ok() && !run.session.settle("k1", 100, 11'406, false, false).ok(), "the list is in use");
    }
    is({"k1 11306 missing 330/100"}, "FR-026: it isn't booked");
    saysForARun(run, kBusyRun, "0.011306 USD are not yet counted on key \"k1\"; the next paid run counts them first", "FR-026: key and amount");
    check(!run.session.preflight(1).ok() && saved(file).find("k1")->spentMicros == 330 && saved(file).find("k1")->reservedMicros == 100, "the run stopped");
    // Nobody keeps the amount (the studio's own runs): the text promises nothing.
    Run alone(file, 200ms);
    check(alone.session.preflight(100).ok(), "a run without a record of its own");
    {
        const auto held = ai::holdKeyRing(file);
        check(held.ok() && !alone.session.settle("k1", 100, 170, false, false).ok(), "the list is in use");
    }
    saysForARun(alone, kBusyRun, "0.000070 USD are not yet counted on key \"k1\"", "FR-026: key and amount");
    check(!alone.notices.empty() && alone.notices.back().find("next paid run") == std::string::npos, "no promise that nobody keeps");
}

void edges(const fs::path& dir) {
    // No file yet: both writers' keys are in it afterwards.
    const std::string fresh = mg::pathToUtf8(dir / "fresh" / "ring.json");
    std::vector<std::thread> writers;
    bool ok[2] = {false, false};
    for (int i = 0; i < 2; ++i)
        writers.emplace_back([&, i] {
            auto held = ai::holdKeyRing(fresh);
            ok[i] = held.ok() && ai::addKey(held.value().ledger, "k" + std::to_string(i)).ok() && ai::saveKeyRingLedger(fresh, held.value().ledger).ok();
        });
    for (auto& w : writers) w.join();
    const auto l = saved(fresh);
    check(ok[0] && ok[1] && l.find("k0") && l.find("k1"), "a file that doesn't exist yet gets both keys");
    // A program that ends while it holds the file blocks nobody.
    const std::string file = mg::pathToUtf8(dir / "ended.json");
    check(ai::saveKeyRingLedger(file, ring({"k1"})).ok(), "the file is made");
    const std::string before = bytesOf(dir / "ended.json");
    int exitCode = -1;
    std::thread other([&] { exitCode = child({"hold", file, mg::pathToUtf8(dir / "held.mark")}).exitCode.value_or(-1); });
    check(waitForFile(dir / "held.mark"), "the other program holds the file");
    const auto busy = ai::holdKeyRing(file, 0ms);
    check(!busy.ok() && busy.error().code == "keyring.ledger_busy", "the file is in use by another program");
    const auto held = ai::holdKeyRing(file);
    other.join();
    check(exitCode == 7 && held.ok() && bytesOf(dir / "ended.json") == before, "after its end the next one gets the file, unchanged");
}
}  // namespace

MG_TEST_MAIN_ARGS(key_ring_file_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "child" && argc > 4) return childMain(std::vector<std::string>(argv + 2, argv + argc));
    if (mode != "run" || argc != 4) {
        std::printf("usage: key_ring_file_check run <self exe> <work folder>\n");
        return 2;
    }
    self = argv[2];
    const fs::path work = mg::pathFromUtf8(argv[3]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    nothingIsLost(work);
    aRunSeesTheFile(work);
    whileAnotherProgramHoldsIt(work);
    aLockThatCannotBeMade(work);
    whatIsAboveTheReservation(work);
    anOlderFile(work);
    edges(work);
    if (failures) {
        std::printf("key_ring_file_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("key_ring_file_check: OK\n");
    return 0;
}
