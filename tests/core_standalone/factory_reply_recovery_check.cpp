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
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"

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
namespace fp = mg::orch::factory;
namespace frec = mg::factory;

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

// A song folder header: version 1 for the post-step, version 2 for the import of the attempt (as the song commands read them).
Json songHeader(bool v2) {
    const std::string a(64, 'a'), b(64, 'b');
    Json h = Json::object();
    h["schema"] = v2 ? frec::kSongSchemaV2 : frec::kSongSchema;
    h["run_id"] = "run-recovered";
    h["cell"] = 1;
    h["purpose"] = "dev";
    h["mock"] = true;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    if (v2) {
        h["build"]["gated"] = false;
        h["build"]["binary_sha256"] = b;
        h["protocol_sha256"] = a;
    }
    h["brief"] = JsonObject{{"sha256", a}, {"seed", "7"}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", a}};
    h["arm"] = JsonObject{{"label", "mock dev"}, {"route", "api"}, {"model", "m"}, {"effort", "default"}, {"tools", "none"}};
    h["api"] = JsonObject{{"model_id", "m"}, {"key_label", "none"}};
    h["consent"] = "consent-dev";
    return h;
}

// T020 (MG-1373): the song commands on the attempt, with no route at all: the post-step builds a song folder from its
// reply.txt (factory_post) and the import takes it as an ok result (resultFromAttempt, as factory record --attempt reads
// it). "" when both take it; else the first refusal with its code.
std::string useAttempt(const fs::path& root, const std::string& name, const fs::path& attempt) {
    const fs::path post = root / (name + "-post"), imp = root / (name + "-import");
    fs::create_directories(post);
    fs::create_directories(imp);
    if (!frec::writeHeader(post.string(), songHeader(false)).ok() || !frec::writeHeader(imp.string(), songHeader(true)).ok()) return "the song headers";
    fp::PostOptions o;
    o.reply = (attempt / "reply.txt").string();
    o.songDir = post.string();
    auto posted = fp::postReply(o);
    if (!posted.ok()) return "post: " + posted.error().code + " " + posted.error().message;
    const std::string bytes = readFile(attempt / "record.json");
    const Json a = withAcceptedJoin(attempt, readJson(attempt / "record.json"));
    auto text = songText(attempt, a);
    if (!text.ok()) return "song text: " + text.error().code + " " + text.error().message;
    writeFile(imp / "reply.txt", text.value().text);
    auto d = frec::resultFromAttempt(readJson(imp / frec::kRecordFile), a, {{"reply.txt", sha256Hex(text.value().text)}}, sha256Hex(bytes));
    if (!d.ok()) return "import: " + d.error().code + " " + d.error().message;
    if (d.value()["outcome"].asString() != "ok" || d.value()["reply_sha256"].asString() != sha256Hex(text.value().text))
        return "import: not an ok result of the song text " + d.value().dump();
    return "";
}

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

    // T019/T020: the recovered song is built and imported as it is, with no rerun and no send.
    const Json seen = withAcceptedJoin(a, readJson(a / "record.json"));
    check(seen["state"].asString() == "replied" && seen["class"].asString() == "ok" && seen["reply_sha256"].asString() == sha256Hex(reply) &&
              seen["bench"]["state"].asString() == "done" && unfinishedAnswer(seen).empty(),
          "C1: the song commands read the recovered attempt as a finished answer " + seen.dump());
    const std::string used = useAttempt(root, "c1", a);
    check(used.empty(), "C1: the recovered song is built and imported without factory rerun: " + used);
    check(f.planted.sends == 2 && f.planted.sendsByCell[1] == 1 && readFile(a / "record.json") == record,
          "C1: building and importing sent nothing and left the record as written");
    // T022: a reply changed after the recovery reads incomplete, and the song commands refuse it.
    writeFile(a / "reply.txt", reply + "changed\n");
    const auto changed = cellStates(f.run).value()[0];
    check(changed.state == "incomplete" && changed.code == "factory.reply_differs", "C1: a changed recovered reply reads incomplete (" + changed.state + ")");
    check(!songText(a, readJson(a / "record.json")).ok(), "C1: the changed recovered reply is not a song text");
    writeFile(a / "reply.txt", reply);

    // T021 (US1 scenario 3): one planted route whose turns join, one whose turns cannot be joined; both asserted, no branch.
    Folder j(root / "joined");
    j.planted.answer = [](int n) {
        SendOutcome o = ok("SONG \"" + std::to_string(n) + "\"\nA1 B1\nC1 D1\nEND OF SONG\n");
        o.turns = {"SONG \"" + std::to_string(n) + "\"\nA1 B1\n", "C1 D1\nEND OF SONG\n"};
        return o;
    };
    j.crashAfterReply(arm);
    const Json jr = readJson(j.attempt(1) / kReplyReceiptFile);
    check(jr["joined_sha256"].isString() && jr["joined_sha256"].asString() == sha256Hex(readFile(j.attempt(1) / "joined.txt")),
          "joined: the receipt names the joined text " + jr.dump());
    (void)j.go(arm, 2);
    const auto js = cellStates(j.run).value()[0];
    check(js.code == "factory.recovered_from_disk" && js.state == jr["state"].asString() && j.planted.sendsByCell[1] == 1,
          "joined: a checked joined reply is recovered in the receipt's state, not resent (" + js.state + ")");
    const Json ja = withAcceptedJoin(j.attempt(1), readJson(j.attempt(1) / "record.json"));
    auto jt = songText(j.attempt(1), ja);
    check(fs::exists(j.attempt(1) / kJoinedPartFile) && jr["joined_part_sha256"].asString() == sha256Hex(readFile(j.attempt(1) / kJoinedPartFile)) &&
              readFile(j.attempt(1) / kReplyReceiptFile).find("A1 B1") == std::string::npos,
          "joined: the joined part is beside the receipt, named by its sha256; the receipt holds no reply text");
    check(jt.ok() && jt.value().file == "joined.txt" && ja["joined"]["seams"].size() > 0, "joined: the song commands read the joined text with its seams");
    const std::string usedJoined = useAttempt(root, "joined", j.attempt(1));
    check(js.state == "replied" && usedJoined.empty() && j.planted.sends == 2,
          "joined: the recovered joined song (" + js.state + ") is built and imported with no send: " + usedJoined);

    // A receipt that names a joined text but whose joined part is gone (the file deleted, or a receipt written before
    // amendment 001 without joined_part_sha256): recovered from disk, but never built from its last part.
    for (const bool oldReceipt : {false, true}) {
        Folder g(root / (oldReceipt ? "joined-old-receipt" : "joined-part-gone"));
        g.planted.answer = j.planted.answer;
        g.crashAfterReply(arm);
        fs::remove(g.attempt(1) / kJoinedPartFile);
        if (oldReceipt) {
            Json rc = readJson(g.attempt(1) / kReplyReceiptFile);
            JsonObject kept;
            for (const auto& [k, v] : rc.asObject())
                if (k != "joined_part_sha256" && k != "send_identity" && k != "bench") kept.emplace(k, v);
            writeFile(g.attempt(1) / kReplyReceiptFile, Json(kept).dump());
        }
        const std::string name = oldReceipt ? "joined, old receipt" : "joined, part gone";
        check(readJson(g.attempt(1) / kReplyReceiptFile)["joined_sha256"].isString(), name + ": the receipt names the joined text");
        (void)g.go(arm, 2);
        const auto gs = cellStates(g.run).value()[0];
        auto gt = songText(g.attempt(1), withAcceptedJoin(g.attempt(1), readJson(g.attempt(1) / "record.json")));
        check(gs.code == "factory.recovered_from_disk" && g.planted.sendsByCell[1] == 1 && !gt.ok() && gt.error().code == "factory.joined_unresolved" &&
                  gt.error().message.find("not on disk") != std::string::npos,
              name + ": recovered, not resent, and read by hand as an unresolved join (" + (gt.ok() ? std::string("built") : gt.error().message) + ")");
        check(useAttempt(root, oldReceipt ? "joined-old" : "joined-gone", g.attempt(1)).rfind("post: factory.joined_unresolved", 0) == 0 && g.planted.sends == 2,
              name + ": the post-step refuses it and sends nothing");
    }

    Folder u(root / "unjoined");
    u.planted.answer = [](int n) {
        SendOutcome o = ok("SONG \"" + std::to_string(n) + "\"\nA1 B1\nEND OF SONG\n");
        o.turns = {"SONG \"" + std::to_string(n) + "\"\nA1 ", "B1\nEND OF SONG\n"};
        return o;
    };
    u.crashAfterReply(arm);
    const Json ur = readJson(u.attempt(1) / kReplyReceiptFile);
    (void)u.go(arm, 2);
    const auto us = cellStates(u.run).value()[0];
    check(!ur.contains("joined_sha256") && ur["state"].asString() == "held" && us.state == "held" && us.code == "factory.recovered_from_disk" &&
              u.planted.sendsByCell[1] == 1,
          "unjoined: turns that cannot be joined are recovered held for a person, never resent (" + us.state + " " + us.code + ") " + ur.dump());
    const Json ua = withAcceptedJoin(u.attempt(1), readJson(u.attempt(1) / "record.json"));
    auto ut = songText(u.attempt(1), ua);
    check(!ut.ok() && ut.error().code == "factory.joined_unresolved" && !unfinishedAnswer(ua).empty(),
          "unjoined: the song commands refuse it as unjoined, never build its last part (" + (ut.ok() ? std::string("built") : ut.error().code) + ")");
    check(useAttempt(root, "unjoined", u.attempt(1)).rfind("post: factory.joined_unresolved", 0) == 0 && u.planted.sends == 2,
          "unjoined: the post-step refuses it with factory.joined_unresolved and sends nothing");
    // T023 (US1/AC3): held for a person, as without the crash: the person accepts the join and the song is filed, no send.
    // The planted route writes no stream; the turns are put in stream.jsonl as the Claude Code route writes them.
    {
        const std::vector<std::string> turns = {"SONG \"1\"\nA1 ", "B1\nEND OF SONG\n"};
        const auto line = [](const char* id, const std::string& text) {
            return std::string(R"({"type":"assistant","message":{"id":")") + id + R"(","content":[)" +
                   Json(JsonObject{{"type", Json("text")}, {"text", Json(text)}}).dump() + R"(],"stop_reason":null,"usage":{"output_tokens":8}}})" "\n";
        };
        writeFile(u.attempt(1) / "stream.jsonl", line("a", turns[0]) + R"({"type":"user","isSynthetic":true,"message":{"role":"user","content":[]}})" "\n" +
                                                     line("b", turns[1]) + R"({"type":"result","num_turns":2,"usage":{"output_tokens":9}})" "\n");
    }
    auto offer = offerJoin(u.run, 1);
    const auto accepted = offer.ok() ? acceptJoin(u.run, 1, offer.value().sha256, "Person", 1) : Status::fail("none", offer.error().message);
    check(accepted.ok(), "unjoined: a person can accept the recovered held join: " + (accepted.ok() ? std::string() : accepted.error().message));
    const std::string usedAccepted = useAttempt(root, "unjoined-accepted", u.attempt(1));
    check(usedAccepted.empty() && u.planted.sends == 2, "unjoined: once accepted it is built and imported with no send: " + usedAccepted);
}

// Part 1b (amendment 002): a rerun of a song whose paid reply is stored says so first and sends nothing; only a person's second yes
// (RunOptions::payAgain) sends the song again.
void part1b(const fs::path& root, const Arm& arm) {
    RunOptions rerun;
    rerun.jobs = 1;
    rerun.rerunCell = 1;
    Folder f(root / "stored");  // the message names this folder, and its words are looked at below
    f.crashAfterReply(arm);
    for (const char* turn : {"the first rerun after the crash", "the same command once more"}) {
        auto r = f.go(arm, 2, rerun);
        check(!r.ok() && r.error().code == "factory.reply_stored" && r.error().message.find("reply.txt") != std::string::npos &&
                  r.error().message.find("othing was sent") != std::string::npos && r.error().message.find("rerun") == std::string::npos &&
                  r.error().message.find("run ended") == std::string::npos,
              std::string("rerun: ") + turn + " names the stored reply, says that nothing was sent and offers no rerun: " +
                  (r.ok() ? r.value().state : r.error().code + " " + r.error().message));
        check(f.planted.sends == 1 && !fs::exists(f.attempt(1, 2)), std::string("rerun: ") + turn + " sends nothing: " + std::to_string(f.planted.sends) + " sent");
        check(cellStates(f.run).value()[0].state == "replied", std::string("rerun: ") + turn + " leaves the song replied");
    }
    const std::string used = useAttempt(root, "rerun", f.attempt(1));
    check(used.empty(), "rerun: the stored reply is built and imported after the refusal: " + used);
    rerun.payAgain = true;
    check(f.go(arm, 2, rerun).ok() && f.planted.sends == 2 && f.planted.sendsByCell[1] == 2 && fs::exists(f.attempt(1, 2) / "record.json"),
          "rerun: with the person's yes the song is sent once more");
    rerun.payAgain = false;

    // Recovered by an earlier start: the rerun names it too.
    Folder g(root / "rerun-later");
    g.crashAfterReply(arm);
    (void)g.go(arm, 2);
    auto later = g.go(arm, 2, rerun);
    check(!later.ok() && later.error().code == "factory.reply_stored" && g.planted.sends == 2, "rerun: a reply that an earlier start kept is named too");

    // No usable stored reply: the song is uncertain, so the rerun asks for the other yes (MG-4409) and then goes on as before.
    RunOptions sure = rerun;
    sure.acceptUncertain = true;
    Folder s(root / "rerun-changed");
    s.crashAfterReply(arm);
    writeFile(s.attempt(1) / "reply.txt", "SONG \"stale\"\nEND OF SONG\n");
    const auto unsure = s.go(arm, 2, rerun);
    check(!unsure.ok() && unsure.error().code == "factory.rerun_uncertain" && s.planted.sendsByCell[1] == 1, "rerun: a changed reply file is no stored reply: it is asked");
    check(s.go(arm, 2, sure).ok() && s.planted.sendsByCell[1] == 2, "rerun: a changed reply file doesn't stop it");
    Folder n(root / "rerun-no-receipt");
    n.crashAfterReply(arm, true);
    check(n.go(arm, 2, sure).ok() && n.planted.sendsByCell[1] == 2, "rerun: without a receipt it goes on as before");
    // A song that ended in the ordinary way is rerun as before.
    Folder o(root / "rerun-ordinary");
    check(o.go(arm, 2).ok() && o.go(arm, 2, rerun).ok() && o.planted.sendsByCell[1] == 2, "rerun: an ordinary finished song needs no second yes");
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
        check(!unfinishedAnswer(withAcceptedJoin(f.attempt(1), readJson(f.attempt(1) / "record.json"))).empty(),
              std::string(s.name) + ": the song commands still refuse a reply that the recovery did not adopt");
    }
    Folder good(root / "unedited");
    good.crashAfterReply(arm);
    (void)good.go(arm, 2);
    check(cellStates(good.run).value()[0].state == "replied", "an unedited receipt is adopted (0 correct receipts refused)");
}

// Part 4 (MG-4885): a reply that was not adopted names each kept reply file before the rerun, and says that the rerun is a new paid send.
const std::string kCommon =
    "The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again.";
std::string rerunStep(int cell) { return "Check your account first, then: factory rerun --cell " + std::to_string(cell) + ". Sending this song again is a new request and uses allowance again."; }
std::string expectedNext(int cell, const std::string& kept, bool unmatched = false) {
    return kCommon +
           (kept.empty() ? std::string()
                         : " Kept: " + kept + (unmatched ? ". It could not be matched to this request, so it is not used." : ". This answer may be incomplete.")) +
           " " + rerunStep(cell);
}
std::string names(const Json& list) {
    std::string out;
    if (!list.isArray()) return "(no list)";
    for (const auto& k : list.asArray()) out += (out.empty() ? "" : ", ") + k.asString();
    return out;
}
// A "sending" record of cell 1 with no receipt, planted by hand (as in part 2), and the reply files named.
void plantSending(Folder& f, const Arm& arm, const std::vector<std::string>& files) {
    RunOptions plan;
    plan.dryRun = true;
    (void)f.go(arm, 2, plan);
    const Json pin = readJson(f.run / "run.json");
    Json rec(JsonObject{{"schema", Json(kAttemptSchema)}, {"cell", Json(1)}, {"attempt", Json(1)}, {"state", Json("sending")},
                        {"started_at", Json(f.clock - 10)}, {"route_actual", Json("mock")}, {"mock", Json(true)},
                        {"request_sha256", pin["cells"].asArray()[0]["request_sha256"]}, {"run_id", Json("run-planted")}});
    writeFile(f.attempt(1) / "record.json", rec.dump());
    writeFile(f.run / "events.log", "2027-01-15T08:00:00Z\tstart\t1\t1\tsending\t\n");  // the runner writes it before each send (MG-4833)
    for (const auto& name : files) writeFile(f.attempt(1) / name, "SONG \"part\"\nA1 B1\n");
}
void part4(const fs::path& root, const Arm& arm) {
    struct Case {
        const char* name;
        std::vector<std::string> files;
        std::string kept;
    };
    const std::vector<Case> cases = {
        {"k1", {"reply-1.txt", "reply-2.txt"}, "reply-1.txt, reply-2.txt"},
        {"k2", {"reply.txt"}, "reply.txt"},
        {"k3", {"reply-3.txt", "reply-1.txt", "reply-x.txt", "reply-01.txt", "joined.txt"}, "reply-1.txt, reply-3.txt"},
        {"k0", {}, ""},
    };
    for (const auto& c : cases) {
        Folder f(root / c.name);
        plantSending(f, arm, c.files);
        const auto before = cellStates(f.run).value()[0];
        check(before.state == "uncertain" && before.cls == "uncertain" && before.nextAction == expectedNext(1, c.kept),
              std::string(c.name) + ": status before reopening names the kept files, then the rerun and its cost: " + before.nextAction);
        const std::string recordBytes = readFile(f.attempt(1) / "record.json");
        auto r = f.go(arm, 2);
        const Json note = readJson(f.attempt(1) / "recovery.json");
        check(r.ok() && f.planted.sendsByCell[1] == 0 && note["state"].asString() == "uncertain" && note["class"].asString() == "uncertain" &&
                  note["code"].asString() == "factory.runner_gone" && note["spend"].asString() == "unknown_at_bound",
              std::string(c.name) + ": the outcome stays as MG-1373 FR-007 says, nothing sent " + note.dump());
        check(note["next_action"].asString() == expectedNext(1, c.kept), std::string(c.name) + ": the note's next action " + note["next_action"].asString());
        check(note["kept_files"].isArray() && names(note["kept_files"]) == c.kept, std::string(c.name) + ": kept_files " + note.dump());
        check(readFile(f.attempt(1) / "record.json") == recordBytes, std::string(c.name) + ": record.json is never rewritten");
        const auto after = cellStates(f.run).value()[0];
        check(after.nextAction == expectedNext(1, c.kept) && after.code == "factory.runner_gone", std::string(c.name) + ": status after reopening");
        if (c.kept.empty())
            check(note["next_action"].asString().find("Kept:") == std::string::npos && note["next_action"].asString().find(".txt") == std::string::npos,
                  "k0: no kept text, no file named");
        else
            check(note["next_action"].asString().find("Kept:") < note["next_action"].asString().find("factory rerun"),
                  std::string(c.name) + ": the kept files come before the rerun");
    }
    // The unsaved receipt (MG-1373's crash seam): reply.txt is kept and named; the route counted one send for cell 1.
    Folder lost(root / "k4");
    lost.crashAfterReply(arm, true);
    (void)lost.go(arm, 2);
    const Json ln = readJson(lost.attempt(1) / "recovery.json");
    check(lost.planted.sendsByCell[1] == 1 && ln["code"].asString() == "factory.runner_gone" && names(ln["kept_files"]) == "reply.txt" &&
              ln["next_action"].asString() == expectedNext(1, "reply.txt"),
          "k4: the unsaved receipt names reply.txt, one send " + ln.dump());
    // A refused receipt: the same sentences; the reason stays in receipt_refused.
    Folder bad(root / "k5");
    bad.crashAfterReply(arm);
    Json rc = readJson(bad.attempt(1) / kReplyReceiptFile);
    rc["run_id"] = Json("run-from-an-earlier-batch");
    writeFile(bad.attempt(1) / kReplyReceiptFile, rc.dump());
    {  // FR-007: status before any runner took the folder uses the same check
        std::string onDisk;
        for (const auto& k : keptReplyFiles(bad.attempt(1))) onDisk += (onDisk.empty() ? "" : ", ") + k;
        const auto pre = cellStates(bad.run).value()[0];
        check(pre.nextAction == expectedNext(1, onDisk, true), "k5: status before reopening gives the unmatched words: " + pre.nextAction);
    }
    (void)bad.go(arm, 2);
    const Json bn = readJson(bad.attempt(1) / "recovery.json");
    check(bad.planted.sendsByCell[1] == 1 && bn["receipt_refused"].asString() == "run_id" &&
              bn["next_action"].asString() == expectedNext(1, names(bn["kept_files"]), true) && names(bn["kept_files"]).rfind("reply.txt", 0) == 0,
          "k5: a refused receipt keeps its reason and its files are not offered as this song's " + bn.dump());
    check(bn["next_action"].asString().find("may be incomplete") == std::string::npos, "k5: a refused receipt's file is not called this answer");
    // An adopted reply (MG-1373) has no kept_files and keeps its own words.
    Folder good(root / "k6");
    good.crashAfterReply(arm);
    (void)good.go(arm, 2);
    const Json gn = readJson(good.attempt(1) / "recovery.json");
    check(gn["code"].asString() == "factory.recovered_from_disk" && !gn.contains("kept_files") && gn["next_action"].asString().find("Kept:") == std::string::npos,
          "k6: an adopted note has no kept_files " + gn.dump());
    // A file that cannot be read is not named (a folder named reply-7.txt stands in for one).
    fs::path dir = root / "k7";
    fs::create_directories(dir / "reply-7.txt");
    writeFile(dir / "reply-2.txt", "x");
    const auto kept = keptReplyFiles(dir);
    check(kept.size() == 1 && kept[0] == "reply-2.txt", "k7: a reply-N.txt that is not a readable file is not named");
}

}  // namespace

MG_TEST_MAIN(factory_reply_recovery_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_reply_recovery_" + std::to_string(platform::currentProcessId()));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    const Arm arm = mockArm(root);
    part1(root, arm);
    part1b(root, arm);
    part2(root, arm);
    part3(root, arm);
    part4(root, arm);
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_reply_recovery_check: OK\n");
    return failures == 0 ? 0 : 1;
}
