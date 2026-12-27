// MG-1373 Qt-free check (backlog.cap_0087.ac01_reconcile_dispatched_request_crash_r): a reply saved before the runner
// ended is checked against its receipt and kept, never resent; a crash before any reply stays uncertain at its bound;
// a stale or mismatched reply is never adopted and names why. A planted mock route and planted folders only: no program
// is started, no model is called, no connection is opened.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <string>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace {

const std::string kTestProgramSha256(64, 'e');
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::factory;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}
std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
Json readJson(const fs::path& p) {
    auto j = Json::parse(readFile(p));
    return j.ok() ? j.value() : Json();
}
int countOf(const std::string& text, const std::string& what) {
    int n = 0;
    for (std::size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1)) ++n;
    return n;
}

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    return v;
}

struct Planted {
    std::map<int, int> sendsByCell;
    std::atomic<int> sends{0};
    std::map<std::string, int> numberByText;
    std::function<SendOutcome(int cell)> answer;
};
SendOutcome ok(const std::string& text) {
    SendOutcome o;
    o.response.ok = true;
    o.response.text = text;
    o.response.isMock = true;
    return o;
}
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        ++p_.sends;
        const int n = p_.numberByText.at(req.turns.front().text);
        ++p_.sendsByCell[n];
        return p_.answer(n);
    }

private:
    Planted& p_;
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Planted& p) : p_(p) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<PlantedSender>(p_); }

private:
    Planted& p_;
};

Arm mockArm(const fs::path& dir) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

struct Folder {
    fs::path run;
    Planted planted;
    std::int64_t clock = 1800000000;
    explicit Folder(const fs::path& r) : run(r) {
        planted.answer = [](int n) { return ok("SONG \"" + std::to_string(n) + "\"\nEND OF SONG\n"); };
    }
    Result<RunResult> go(const Arm& arm, int cells, RunOptions o = {}) {
        for (const auto& c : pool(cells)) planted.numberByText[cellRequestText(c).value()] = c.number;
        o.runDir = run;
        o.programSha256 = kTestProgramSha256;
        o.clock = [this] { return clock; };
        RouteResolver r = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(planted));
        };
        return runFactory(arm, pool(cells), "pool-sha", r, o);
    }
    fs::path attempt(int cell, int k = 1) const { return run / "cells" / ("00" + std::to_string(cell)) / ("attempt-" + std::to_string(k)); }
    // C1: two cells, the final record write of cell 1 fails after its reply and receipt are saved; the run stops there.
    void crashAfterReply(const Arm& arm, bool receiptFails = false) {
        RunOptions o;
        o.jobs = 1;
        o.failWriteAt = 2;
        o.failReceiptWrite = receiptFails;
        auto r = go(arm, 2, o);
        check(r.ok() && r.value().state == "stopped" && planted.sends == 1, run.filename().string() + ": the crash point stops the run after cell 1's reply");
        check(readJson(attempt(1) / "record.json")["state"].asString() == "sending", run.filename().string() + ": cell 1's record still says sending");
    }
};

// Part 1 (US1): the saved reply is recovered, checked and not resent; the spend stays at its bound.
void part1(const fs::path& root, const Arm& arm) {
    Folder f(root / "c1");
    f.crashAfterReply(arm);
    const fs::path a = f.attempt(1);
    const Json receipt = readJson(a / kReplyReceiptFile);
    check(receipt["schema"].asString() == kReplyReceiptSchema && receipt["cell"].asInt() == 1 && receipt["attempt"].asInt() == 1 &&
              receipt["reply_sha256"].asString() == sha256Hex(readFile(a / "reply.txt")) && receipt["state"].asString() == "replied" &&
              receipt["route_actual"].asString() == "mock" && receipt["mock"].asBool(false) &&
              receipt["request_sha256"].asString() == readJson(a / "record.json")["request_sha256"].asString(),
          "C1: the receipt names the attempt, its request and its reply " + receipt.dump());
    const std::string dumped = receipt.dump();
    check(dumped.find("SONG") == std::string::npos && dumped.find("funk song") == std::string::npos, "C1: the receipt holds no reply and no prompt text");
    const std::string reply = readFile(a / "reply.txt"), record = readFile(a / "record.json");
    const Spend before = spendSoFar(f.run, 2.5);
    auto again = f.go(arm, 2);
    check(again.ok() && again.value().state == "done" && again.value().exitCode == 0, "C1: the second run ends done (the recovered song is finished)");
    check(f.planted.sends == 2 && f.planted.sendsByCell[1] == 1 && f.planted.sendsByCell[2] == 1, "C1: cell 1 sent once across both runs, cell 2 once");
    check(readFile(a / "reply.txt") == reply && readFile(a / "record.json") == record, "C1: reply and record bytes unchanged by the recovery");
    const Json note = readJson(a / "recovery.json");
    check(note["state"].asString() == "replied" && note["class"].asString() == "ok" && note["code"].asString() == "factory.recovered_from_disk" &&
              note["reply_sha256"].asString() == sha256Hex(reply) && note["spend"].asString() == "unknown_at_bound" && !note.contains("receipt_refused"),
          "C1: the recovery note keeps the reply " + note.dump());
    const auto states = cellStates(f.run).value();
    check(states[0].state == "replied" && states[0].code == "factory.recovered_from_disk", "C1: status reads cell 1 replied from disk");
    const Spend after = spendSoFar(f.run, 2.5);
    check(before.atWorst == 1 && before.atReported == 0 && after.atWorst >= 1 && after.atWorst + after.atReported == 2,
          "C1: cell 1 still counts at the worst case; only cell 2's attempt was added");
    const std::string events = readFile(f.run / "events.log");
    check(countOf(events, "\trecovered\t1\t1\t") == 1, "C1: one recovered event");
    (void)f.go(arm, 2);
    check(countOf(readFile(f.run / "events.log"), "\trecovered\t1\t1\t") == 1 && f.planted.sends == 2, "C1: a third opening changes nothing");

    // A reply whose turns were joined: the joined text's hash is in the receipt and checked.
    Folder j(root / "joined");
    j.planted.answer = [](int n) {
        SendOutcome o = ok("SONG \"" + std::to_string(n) + "\"\nA1 B1\nEND OF SONG\n");
        o.turns = {"SONG \"" + std::to_string(n) + "\"\nA1 B1\n", "A1 B1\nEND OF SONG\n"};
        return o;
    };
    j.crashAfterReply(arm);
    const Json jr = readJson(j.attempt(1) / kReplyReceiptFile);
    if (jr.contains("joined_sha256")) {
        check(jr["joined_sha256"].asString() == sha256Hex(readFile(j.attempt(1) / "joined.txt")), "joined: the receipt names the joined text");
        (void)j.go(arm, 2);
        check(cellStates(j.run).value()[0].code == "factory.recovered_from_disk", "joined: a checked joined reply is recovered");
    } else {
        // The planted turns were not joined (held): recovered as held for a person, as without the crash.
        check(jr["state"].asString() == "held" || jr["state"].asString() == "replied", "joined: the receipt names held or replied " + jr.dump());
        (void)j.go(arm, 2);
        const auto s = cellStates(j.run).value()[0];
        check(s.code == "factory.recovered_from_disk" && s.state == jr["state"].asString(), "joined: recovered in the receipt's state " + s.state);
    }
}

// Part 2 (US2): a crash before any reply stays uncertain at its bound; an old folder takes today's route; a lost receipt.
void part2(const fs::path& root, const Arm& arm) {
    for (const bool old : {false, true}) {
        Folder f(root / (old ? "n1" : "c2"));
        RunOptions plan;
        plan.dryRun = true;
        (void)f.go(arm, 2, plan);
        const Json pin = readJson(f.run / "run.json");
        Json rec(JsonObject{{"schema", Json(kAttemptSchema)}, {"cell", Json(1)}, {"attempt", Json(1)}, {"state", Json("sending")},
                            {"started_at", Json(f.clock - 10)}, {"route_actual", Json("mock")}, {"mock", Json(true)},
                            {"request_sha256", pin["cells"].asArray()[0]["request_sha256"]}});
        if (!old) rec["run_id"] = Json("run-planted");
        writeFile(f.attempt(1) / "record.json", rec.dump());
        writeFile(f.run / "events.log", "2027-01-15T08:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
        auto r = f.go(arm, 2);
        const Json note = readJson(f.attempt(1) / "recovery.json");
        check(r.ok() && f.planted.sendsByCell[1] == 0 && note["state"].asString() == "uncertain" && note["code"].asString() == "factory.runner_gone" &&
                  note["spend"].asString() == "unknown_at_bound" && !note.contains("receipt_refused"),
              std::string(old ? "N1" : "C2") + ": uncertain at its bound, nothing resent " + note.dump());
    }
    Folder lost(root / "r1");
    lost.crashAfterReply(arm, true);
    check(!fs::exists(lost.attempt(1) / kReplyReceiptFile) && countOf(readFile(lost.run / "events.log"), "\treceipt_unsaved\t1\t1\t") == 1,
          "R1: one receipt_unsaved event, no receipt");
    (void)lost.go(arm, 2);
    check(cellStates(lost.run).value()[0].state == "uncertain" && lost.planted.sendsByCell[1] == 1, "R1: without a receipt cell 1 is uncertain (old route)");
}

// Part 3 (US3): each stale or mismatched reply is refused with its reason and never adopted.
void part3(const fs::path& root, const Arm& arm) {
    struct Spoil {
        const char* name;
        const char* reason;
        std::function<void(Folder&)> edit;
    };
    const auto setReceipt = [](Folder& f, const std::string& key, const Json& value) {
        Json r = readJson(f.attempt(1) / kReplyReceiptFile);
        r[key] = value;
        writeFile(f.attempt(1) / kReplyReceiptFile, r.dump());
    };
    const std::vector<Spoil> spoils = {
        {"s1", "run_id", [&](Folder& f) { setReceipt(f, "run_id", Json("run-from-an-earlier-batch")); }},
        {"s2", "cell", [&](Folder& f) { setReceipt(f, "cell", Json(2)); }},
        {"s3", "attempt", [&](Folder& f) { setReceipt(f, "attempt", Json(3)); }},
        {"s4", "request_hash", [&](Folder& f) { setReceipt(f, "request_sha256", Json(std::string(64, 'a'))); }},
        {"s5", "reply_hash", [&](Folder& f) { writeFile(f.attempt(1) / "reply.txt", "SONG \"stale\"\nEND OF SONG\n"); }},
        {"s6", "route", [&](Folder& f) { setReceipt(f, "route_actual", Json("api")); }},
        {"s7", "receipt_unreadable", [&](Folder& f) { writeFile(f.attempt(1) / kReplyReceiptFile, "{"); }},
        {"s8", "reply_hash", [&](Folder& f) { fs::remove(f.attempt(1) / "reply.txt"); }},
        {"s9", "joined_hash", [&](Folder& f) {
             setReceipt(f, "joined_sha256", Json(std::string(64, 'b')));
             writeFile(f.attempt(1) / "joined.txt", "SONG \"joined\"\nEND OF SONG\n");
         }},
    };
    for (const auto& s : spoils) {
        Folder f(root / s.name);
        f.crashAfterReply(arm);
        s.edit(f);
        auto r = f.go(arm, 2);
        const Json note = readJson(f.attempt(1) / "recovery.json");
        check(r.ok() && f.planted.sendsByCell[1] == 1 && note["state"].asString() == "uncertain" && note["code"].asString() == "factory.runner_gone" &&
                  note["receipt_refused"].asString() == s.reason && note["spend"].asString() == "unknown_at_bound",
              std::string(s.name) + ": refused with " + s.reason + ", not adopted, not resent " + note.dump());
        check(cellStates(f.run).value()[0].state == "uncertain", std::string(s.name) + ": status reads uncertain");
    }
    Folder good(root / "unedited");
    good.crashAfterReply(arm);
    (void)good.go(arm, 2);
    check(cellStates(good.run).value()[0].state == "replied", "an unedited receipt is adopted (0 correct receipts refused)");
}

}  // namespace

MG_TEST_MAIN(factory_reply_recovery_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_reply_recovery_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    const Arm arm = mockArm(root);
    part1(root, arm);
    part2(root, arm);
    part3(root, arm);
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_reply_recovery_check: OK\n");
    return failures == 0 ? 0 : 1;
}
