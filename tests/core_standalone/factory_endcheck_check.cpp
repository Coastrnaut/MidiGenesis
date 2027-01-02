// MG-1333 Qt-free check (backlog.cap_0047.ac01_automate_paid_block_end_check): the end check of a finished factory block.
// A clean 3-cell mock block (a planted mock route: no program, no model, no connection) passes all four checks and stays
// byte-identical; each planted fault in a copy of it is caught by its own check while the other three pass: swapped replies
// with the count kept (artifacts), a changed request hash (options), a changed served model (model_pin), an attempt left
// sending (attempts), a changed status table (attempts). Replies of arbitrary bytes with matching recorded hashes pass
// (hash-only). Also: not a run folder, a live runner, a missing attempt, a recovered uncertain attempt, a mock in a real arm,
// old records without the model pin, the path guard, a reply without its recorded hash and a joined reply.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace {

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
Json readJson(const fs::path& p) { return Json::parse(readFile(p)).value(); }
std::map<std::string, std::string> snapshot(const fs::path& dir) {
    std::map<std::string, std::string> files;
    for (const auto& e : fs::recursive_directory_iterator(dir))
        if (e.is_regular_file()) files[e.path().lexically_relative(dir).generic_string()] = sha256Hex(readFile(e.path()));
    return files;
}
void editJson(const fs::path& p, const std::function<void(JsonObject&)>& edit) {
    Json j = readJson(p);
    edit(j.mutObject());
    writeFile(p, j.dump(1) + "\n");
}
fs::path recordOf(const fs::path& run, int cell, int attempt = 1) { return attemptFolder(run, cell, attempt) / "record.json"; }

// The planted mock route: each cell answers with its own text (so swapped replies change the hashes); joinedCell answers in
// two turns that the runner joins at a line end.
struct Planted {
    std::map<std::string, int> numberByText;
    int joinedCell = 0;
};
struct PlantedSender : RouteSender {
    explicit PlantedSender(const Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        const int n = p_.numberByText.at(req.turns.front().text);
        SendOutcome o;
        o.response.ok = true;
        o.response.isMock = true;
        o.response.model = req.model;
        o.response.stopReason = StopReason::EndTurn;
        o.response.text = "SONG \"cell " + std::to_string(n) + "\"\nEND OF SONG\n";
        if (n == p_.joinedCell) {
            o.turns = {"SONG \"a\"\nTEMPO 100\n", "SECTION A\nEND OF SONG\n"};
            o.response.text = o.turns.back();
        }
        return o;
    }
    const Planted& p_;
};
struct PlantedRoute : Route {
    explicit PlantedRoute(const Planted& p) : p_(p) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("mock")}, {"mock", Json(true)}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<PlantedSender>(p_); }
    const Planted& p_;
};

bool passes(const Json& rep, const char* name) { return rep["checks"][name]["pass"].asBool(false) && rep["checks"][name]["failures"].size() == 0; }
bool hasFailure(const Json& rep, const char* name, const std::string& code, int cell) {
    for (const auto& f : rep["checks"][name]["failures"].asArray())
        if (f["code"].asString() == code && f["cell"].asInt() == cell) return true;
    return false;
}
// Only `name` fails (the three other checks pass) and the report does not pass.
bool onlyFails(const Json& rep, const char* name) {
    int failing = 0;
    for (const char* c : {"options", "attempts", "model_pin", "artifacts"})
        if (!passes(rep, c)) ++failing;
    return !rep["pass"].asBool(true) && !passes(rep, name) && failing == 1;
}

}  // namespace

MG_TEST_MAIN(factory_endcheck_check) {
    const fs::path root = fs::temp_directory_path() /
                          ("mg_endcheck_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    writeFile(root / "arm" / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    const Json armJson(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("mock-model")}, {"mock", Json("mock.json")}});
    const Arm arm = parseArm(armJson, root / "arm").value();
    std::vector<Cell> cells;
    for (int i = 1; i <= 3; ++i) cells.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    const auto makeBlock = [&](const fs::path& dir, int joinedCell) {
        Planted p;
        p.joinedCell = joinedCell;
        for (const auto& c : cells) p.numberByText[cellRequestText(c).value()] = c.number;
        RunOptions o;
        o.runDir = dir;
        o.jobs = 1;
        o.programSha256 = std::string(64, 'e');
        o.print = [](const std::string&) {};
        RouteResolver resolve = [&p](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(p));
        };
        auto res = runFactory(arm, cells, "pool-sha", resolve, o);
        return res.ok() && (joinedCell > 0 || res.value().state == "done");
    };
    const fs::path clean = root / "clean";
    check(makeBlock(clean, 0), "the clean mock block ran");
    int copies = 0;
    const auto copyOf = [&](const fs::path& from) {
        const fs::path to = root / ("copy-" + std::to_string(++copies));
        fs::copy(from, to, fs::copy_options::recursive);
        return to;
    };
    const auto endCheck = [](const fs::path& run) -> Json {
        auto r = blockEndCheck(run);
        return r.ok() ? r.value() : Json(JsonObject{{"error", Json(r.error().code)}});
    };

    // --- clean: 4/4, tally, nothing written
    {
        const auto before = snapshot(clean);
        const Json rep = endCheck(clean);
        check(rep["schema"].asString() == kEndCheckSchema && rep["checker"].asString() == "factory-endcheck/1 (MG-1333)" &&
                  rep["label"].asString() == arm.label && rep["plan_sha256"].asString() == planSha256(readJson(clean / "run.json")),
              "the report names its schema, checker, label and plan hash");
        check(rep["pass"].asBool(false) && passes(rep, "options") && passes(rep, "attempts") && passes(rep, "model_pin") && passes(rep, "artifacts"),
              "the clean block passes all four checks: " + rep.dump());
        const Json& t = rep["tally"];
        check(t["cells"].asInt() == 3 && t["replied"].asInt() == 3 && t["held"].asInt() == 0 && t["refused"].asInt() == 0 && t["failed"].asInt() == 0 &&
                  t["uncertain"].asInt() == 0 && t["not_run"].asInt() == 0 && t["not_run_pilot"].asInt() == 0,
              "tally: 3 cells, 3 replied: " + t.dump());
        check(rep["route"].asString() == "mock", "a mock block is stated as mock");
        check(snapshot(clean) == before, "the end check writes nothing in the block");
    }
    // --- refusals
    {
        fs::create_directories(root / "plain");
        auto r = blockEndCheck(root / "plain");
        check(!r.ok() && r.error().code == "factory.run", "not a run folder: factory.run");
        const fs::path busy = copyOf(clean);
        const std::int64_t now = 1900000000;
        const std::string lock = "{\"host\":\"test-host\",\"pid\":4242,\"start_time\":\"t0\",\"heartbeat_at\":" + std::to_string(now) + "}";
        writeFile(busy / "runner.lock", lock);
        Liveness live;
        live.host = "test-host";
        live.alive = [](long long, const std::string&) { return true; };
        auto b = blockEndCheck(busy, now, live);
        check(!b.ok() && b.error().code == "factory.runner_busy", "a live runner: factory.runner_busy");
        check(readFile(busy / "runner.lock") == lock, "the lock is only read");
    }
    // --- F1: two cells' replies swapped, count kept
    {
        const fs::path d = copyOf(clean);
        const std::string a = readFile(attemptFolder(d, 1, 1) / "reply.txt"), b = readFile(attemptFolder(d, 2, 1) / "reply.txt");
        check(a != b, "planted replies differ per cell");
        writeFile(attemptFolder(d, 1, 1) / "reply.txt", b);
        writeFile(attemptFolder(d, 2, 1) / "reply.txt", a);
        const Json rep = endCheck(d);
        check(onlyFails(rep, "artifacts") && hasFailure(rep, "artifacts", "artifacts.hash_mismatch", 1) &&
                  hasFailure(rep, "artifacts", "artifacts.hash_mismatch", 2) && rep["checks"]["artifacts"]["failures"].size() == 2,
              "F1 swapped replies: artifacts.hash_mismatch for cells 1 and 2 only: " + rep.dump());
        check(rep["tally"]["replied"].asInt() == 3, "F1: the tally keeps the records' states");
    }
    // --- F2: one record's request hash changed
    {
        const fs::path d = copyOf(clean);
        editJson(recordOf(d, 2), [](JsonObject& r) { r["request_sha256"] = Json(std::string(64, '0')); });
        const Json rep = endCheck(d);
        check(onlyFails(rep, "options") && hasFailure(rep, "options", "options.request_hash", 2), "F2 request hash: options.request_hash: " + rep.dump());
    }
    // --- F3: one record's served model changed
    {
        const fs::path d = copyOf(clean);
        editJson(recordOf(d, 3), [](JsonObject& r) { r["model_served"] = Json("another-model"); });
        const Json rep = endCheck(d);
        check(onlyFails(rep, "model_pin") && hasFailure(rep, "model_pin", "model.mismatch", 3), "F3 served model: model.mismatch: " + rep.dump());
    }
    // --- F4: a last attempt left sending with no recovery
    {
        const fs::path d = copyOf(clean);
        editJson(recordOf(d, 3), [](JsonObject& r) { r["state"] = Json("sending"); });
        const Json rep = endCheck(d);
        check(onlyFails(rep, "attempts") && hasFailure(rep, "attempts", "attempts.open", 3), "F4 left sending: attempts.open: " + rep.dump());
        check(rep["tally"]["uncertain"].asInt() == 1 && rep["tally"]["replied"].asInt() == 2 && rep["tally"]["cells"].asInt() == 3, "F4 tally");
    }
    // --- F5: one status table row's state changed
    {
        const fs::path d = copyOf(clean);
        std::string table = readFile(d / "status.tsv");
        const std::size_t row = table.find("\n2\t");
        const std::size_t at = row == std::string::npos ? row : table.find("\treplied\t", row);
        check(at != std::string::npos, "the status table has cell 2 replied");
        if (at != std::string::npos) table.replace(at, 9, "\tfailed\t");
        writeFile(d / "status.tsv", table);
        const Json rep = endCheck(d);
        check(onlyFails(rep, "attempts") && hasFailure(rep, "attempts", "attempts.summary_differs", 2), "F5 status table: attempts.summary_differs: " + rep.dump());
    }
    // --- a cell without its attempt; a recovered uncertain attempt
    {
        const fs::path d = copyOf(clean);
        fs::remove_all(attemptFolder(d, 2, 1));
        const Json rep = endCheck(d);
        check(!passes(rep, "attempts") && hasFailure(rep, "attempts", "attempts.missing", 2) && rep["tally"]["not_run"].asInt() == 1,
              "a missing attempt: attempts.missing: " + rep.dump());
        const fs::path u = copyOf(clean);
        editJson(recordOf(u, 3), [](JsonObject& r) { r["state"] = Json("sending"); });
        writeFile(attemptFolder(u, 3, 1) / "recovery.json",
                  std::string("{\"schema\":\"") + kRecoverySchema + "\",\"state\":\"uncertain\",\"class\":\"uncertain\",\"code\":\"factory.runner_gone\"}\n");
        const Json ru = endCheck(u);
        check(hasFailure(ru, "attempts", "attempts.open", 3) && ru["tally"]["uncertain"].asInt() == 1, "a recovered uncertain attempt is open: " + ru.dump());
    }
    // --- a mock in a real arm; old records without the model pin
    {
        const fs::path d = copyOf(clean);
        editJson(d / "run.json", [](JsonObject& r) { r["arm"].mutObject()["route"] = Json("api"); });
        const Json rep = endCheck(d);
        check(hasFailure(rep, "model_pin", "model.mock_in_real_arm", 1) && hasFailure(rep, "options", "options.route", 1) && rep["route"].asString() == "api",
              "a mock record in an api arm: model.mock_in_real_arm and options.route: " + rep.dump());
        const fs::path old = copyOf(clean);
        for (int c = 1; c <= 3; ++c) editJson(recordOf(old, c), [](JsonObject& r) { r.erase("model_pinned"); });
        const Json ro = endCheck(old);
        check(ro["pass"].asBool(false) && passes(ro, "model_pin"), "records without model_pinned compare with arm.model: " + ro.dump());
    }
    // --- N1: arbitrary bytes with matching recorded hashes pass; the report holds none of them
    {
        const fs::path d = copyOf(clean);
        std::vector<std::string> planted;
        for (int c = 1; c <= 3; ++c) {
            std::string bytes = "QZJ-planted-" + std::to_string(c) + "-";
            for (int i = 0; i < 64; ++i) bytes += static_cast<char>((i * 37 + c * 11) % 256);
            planted.push_back("QZJ-planted-" + std::to_string(c));
            writeFile(attemptFolder(d, c, 1) / "reply.txt", bytes);
            const std::string sum = sha256Hex(bytes);
            editJson(recordOf(d, c), [&sum](JsonObject& r) { r["reply_sha256"] = Json(sum); });
        }
        const Json rep = endCheck(d);
        check(rep["pass"].asBool(false), "N1 arbitrary bytes with matching hashes pass: " + rep.dump());
        const std::string dumped = rep.dump();
        for (const auto& p : planted) check(dumped.find(p) == std::string::npos, "the report holds no reply byte (" + p + ")");
        check(dumped.find("SONG") == std::string::npos && dumped.find("funk song") == std::string::npos, "no reply or brief text in the report");
    }
    // --- the path guard, a reply without its recorded hash
    {
        check(endCheckPathAllowed(clean, attemptFolder(clean, 1, 1) / "reply.txt"), "a reply in the block is allowed");
        check(!endCheckPathAllowed(clean, clean / ".." / "outside.txt"), "a path outside the block is refused");
        check(!endCheckPathAllowed(clean, clean / "cells" / "HoldOut-plant.txt"), "a path naming holdout in any case is refused");
        const fs::path guarded = root / "block-HoldOut-plant";
        fs::copy(clean, guarded, fs::copy_options::recursive);
        const Json rg = endCheck(guarded);
        check(hasFailure(rg, "artifacts", "artifacts.path_refused", 1) && rg["checks"]["artifacts"]["failures"].size() == 3 &&
                  !hasFailure(rg, "artifacts", "artifacts.hash_mismatch", 1),
              "every hash in a holdout-named folder is refused, none is taken: " + rg.dump());
        const fs::path d = copyOf(clean);
        editJson(recordOf(d, 1), [](JsonObject& r) { r.erase("reply_sha256"); });
        const Json rep = endCheck(d);
        check(onlyFails(rep, "artifacts") && hasFailure(rep, "artifacts", "artifacts.no_recorded_hash", 1), "a replied record without its hash: " + rep.dump());
    }
    // --- the guard comes before any hash: a guarded folder whose status table names a changed reply. Its replies are not
    // opened, so nothing confirms the table's word and the table is reported.
    {
        const fs::path guarded = root / "changed-HoldOut-plant";
        fs::copy(clean, guarded, fs::copy_options::recursive);
        writeFile(attemptFolder(guarded, 1, 1) / "reply.txt", "SONG \"changed\"\nEND OF SONG\n");
        const auto changedRow = [](const fs::path& run) {
            std::string table = readFile(run / "status.tsv");
            const std::size_t at = table.find("\treplied\t", table.find("\n1\t"));
            check(at != std::string::npos, "the status table has cell 1 replied");
            if (at != std::string::npos) table.replace(at, 9, "\tincomplete\t");
            writeFile(run / "status.tsv", table);
        };
        changedRow(guarded);
        const Json rg = endCheck(guarded);
        check(rg["checks"]["artifacts"]["failures"].size() == 3 && !hasFailure(rg, "artifacts", "artifacts.hash_mismatch", 1) &&
                  hasFailure(rg, "attempts", "attempts.summary_differs", 1) && rg["tally"]["replied"].asInt() == 3,
              "guarded folder: no reply is opened to confirm the status table: " + rg.dump());
        // Outside a guarded folder the same change is found by the artifacts check, and the table agrees with it.
        const fs::path d = copyOf(clean);
        writeFile(attemptFolder(d, 1, 1) / "reply.txt", "SONG \"changed\"\nEND OF SONG\n");
        changedRow(d);
        const Json rep = endCheck(d);
        check(onlyFails(rep, "artifacts") && hasFailure(rep, "artifacts", "artifacts.hash_mismatch", 1), "a changed reply named incomplete: " + rep.dump());
        fs::remove(attemptFolder(d, 1, 1) / "reply.txt");
        check(hasFailure(endCheck(d), "artifacts", "artifacts.missing_file", 1), "a missing reply: artifacts.missing_file");
    }
    // --- a reply recovered from disk: its served model and its joined file are checked with the receipt
    {
        const fs::path joinedBlock = root / "joined-recovered";
        check(makeBlock(joinedBlock, 2), "the joined block for the recovery ran");
        const auto recover = [&](const fs::path& run) {  // the runner died after the receipt, before the record's end
            const Json rec = readJson(recordOf(run, 2));
            editJson(recordOf(run, 2), [](JsonObject& r) {
                r["state"] = Json("sending");
                for (const char* k : {"model_served", "model_pinned", "reply_sha256", "joined"}) r.erase(k);
            });
            writeFile(attemptFolder(run, 2, 1) / "recovery.json",
                      Json(JsonObject{{"schema", Json(kRecoverySchema)}, {"state", Json("replied")}, {"class", Json("ok")},
                                      {"code", Json("factory.recovered_from_disk")}, {"reply_sha256", rec["reply_sha256"]}}).dump() + "\n");
        };
        const fs::path receiptOf = attemptFolder(joinedBlock, 2, 1) / kReplyReceiptFile;
        check(fs::exists(receiptOf) && readJson(receiptOf).contains("joined_sha256"), "the runner wrote a receipt with the joined file's hash");
        recover(joinedBlock);
        const auto pinAndFiles = [&](const fs::path& run) {
            const Json rep = endCheck(run);
            return std::pair(rep, passes(rep, "model_pin") && passes(rep, "artifacts"));
        };
        check(pinAndFiles(joinedBlock).second, "a recovered joined reply passes: " + pinAndFiles(joinedBlock).first.dump());
        const fs::path other = copyOf(joinedBlock);
        editJson(attemptFolder(other, 2, 1) / kReplyReceiptFile, [](JsonObject& r) { r["model_served"] = Json("another-model"); });
        const Json ro = endCheck(other);
        check(hasFailure(ro, "model_pin", "model.mismatch", 2) && passes(ro, "artifacts"), "a recovered reply from another model: " + ro.dump());
        const fs::path noReceipt = copyOf(joinedBlock);
        fs::remove(attemptFolder(noReceipt, 2, 1) / kReplyReceiptFile);
        check(hasFailure(endCheck(noReceipt), "model_pin", "model.mismatch", 2), "a recovered reply without its receipt has no known model");
        const fs::path changed = copyOf(joinedBlock);
        writeFile(attemptFolder(changed, 2, 1) / "joined.txt", "SONG \"changed\"\nEND OF SONG\n");
        const Json rc = endCheck(changed);
        check(hasFailure(rc, "artifacts", "artifacts.hash_mismatch", 2) && passes(rc, "model_pin"), "a recovered reply's changed joined.txt: " + rc.dump());
    }
    // --- an alias arm: compared with the models the run recorded and a person accepted, never with the record's own copy
    {
        const fs::path d = copyOf(clean);
        editJson(d / "run.json", [](JsonObject& r) { r["arm"].mutObject()["model_alias"] = Json("mock-model"); });
        const auto served = [&d](int cell, const char* model) {
            editJson(recordOf(d, cell), [model](JsonObject& r) { r["model_alias"] = Json("mock-model"); r["model_served"] = r["model_resolved"] = Json(model); });
        };
        served(1, "model-a");
        served(2, "model-a");
        served(3, "model-b");
        const auto resolved = [&d](const char* acceptedAt) {
            writeFile(d / kModelResolvedFile, std::string(R"({"alias":"mock-model","model":"model-a","boundaries":[{"from":"model-a","to":"model-b","accepted_at":)") +
                                                  acceptedAt + "}]}\n");
        };
        check(hasFailure(endCheck(d), "model_pin", "model.mismatch", 1), "an alias arm without model-resolved.json is not passed");
        resolved("null");
        const Json open = endCheck(d);
        check(onlyFails(open, "model_pin") && hasFailure(open, "model_pin", "model.mismatch", 3) && open["checks"]["model_pin"]["failures"].size() == 1,
              "an alias arm: a model change nobody accepted: " + open.dump());
        resolved("1900000000");
        check(endCheck(d)["pass"].asBool(false), "an alias arm: an accepted model change passes");
    }
    // --- events.log: missing, and a start without its end; an earlier attempt left open
    {
        const fs::path d = copyOf(clean);
        fs::remove(d / "events.log");
        const Json rep = endCheck(d);
        check(onlyFails(rep, "attempts") && hasFailure(rep, "attempts", "attempts.event_unmatched", 0), "no events.log: attempts.event_unmatched: " + rep.dump());
        const fs::path e = copyOf(clean);
        std::string log = readFile(e / "events.log");
        const std::size_t at = log.find("\tend\t2\t1\t");
        check(at != std::string::npos, "the event log ends cell 2");
        if (at != std::string::npos) log.replace(at, 5, "\tnote\t");
        writeFile(e / "events.log", log);
        const Json un = endCheck(e);
        check(onlyFails(un, "attempts") && hasFailure(un, "attempts", "attempts.event_unmatched", 2), "a start without its end: " + un.dump());
        // MG-4858: a start that was taken back, because nothing was started, is no open attempt; the same start once more needs its end
        const std::string back = "2027-01-15T08:00:00Z\tstart\t1\t2\tsending\t\n2027-01-15T08:00:01Z\tend\t1\t2\tpending\tcli.usage.weekly_stop\n";
        const fs::path t = copyOf(clean);
        writeFile(t / "events.log", readFile(t / "events.log") + back);
        check(endCheck(t)["pass"].asBool(false), "a start that was taken back passes: " + endCheck(t).dump());
        writeFile(t / "events.log", readFile(t / "events.log") + back.substr(0, back.find('\n') + 1));
        check(hasFailure(endCheck(t), "attempts", "attempts.event_unmatched", 1), "started again after it: the open start is found");
        const fs::path f = copyOf(clean);
        fs::copy(attemptFolder(f, 2, 1), attemptFolder(f, 2, 2), fs::copy_options::recursive);
        editJson(recordOf(f, 2, 1), [](JsonObject& r) { r["state"] = Json("sending"); });
        bool named = false;
        const Json early = endCheck(f);
        for (const auto& x : early["checks"]["attempts"]["failures"].asArray())
            named = named || (x["code"].asString() == "attempts.open" && x["cell"].asInt() == 2 && x["attempt"].asInt() == 1);
        check(named, "an earlier attempt left sending: attempts.open: " + early.dump());
        const fs::path g = copyOf(clean);
        writeFile(recordOf(g, 2), "{ cut off");
        check(hasFailure(endCheck(g), "attempts", "attempts.unreadable", 2), "a record that cannot be read: attempts.unreadable");
        // The event log names a second attempt whose folder is gone: missing, not unreadable, and the first attempt doesn't stand in for it.
        const fs::path h = copyOf(clean);
        std::string more = readFile(h / "events.log");
        for (const std::string& line : {std::string("\tstart\t2\t1\t"), std::string("\tend\t2\t1\t")}) {
            const std::size_t mid = more.find(line);
            check(mid != std::string::npos, "the event log names cell 2");
            if (mid == std::string::npos) continue;
            const std::size_t from = more.rfind('\n', mid) == std::string::npos ? 0 : more.rfind('\n', mid) + 1;
            std::string second = more.substr(from, more.find('\n', mid) + 1 - from);
            second.replace(second.find("\t2\t1\t"), 5, "\t2\t2\t");
            more += second;
        }
        writeFile(h / "events.log", more);
        const Json two = endCheck(h);
        check(hasFailure(two, "attempts", "attempts.missing", 2) && !hasFailure(two, "attempts", "attempts.unreadable", 2) &&
                  two["tally"]["uncertain"].asInt() == 1 && two["tally"]["not_run"].asInt() == 0,
              "a second attempt without its folder: attempts.missing: " + two.dump());
    }
    // --- the options codes one by one
    {
        struct Option {
            const char* key;
            Json value;
            const char* code;
        };
        const std::vector<Option> cases = {{"label", Json("another-label"), "options.label"},
                                           {"seed", Json(1), "options.seed"},
                                           {"route_actual", Json("api"), "options.route"},
                                           {"route_identity", Json(JsonObject{{"route", Json("mock")}, {"flags_sha256", Json("other")}}), "options.flags"}};
        for (const auto& c : cases) {
            const fs::path d = copyOf(clean);
            editJson(recordOf(d, 2), [&c](JsonObject& r) { r[c.key] = c.value; });
            const Json rep = endCheck(d);
            check(onlyFails(rep, "options") && hasFailure(rep, "options", c.code, 2), std::string(c.code) + " (" + c.key + "): " + rep.dump());
        }
    }
    // --- the pilot tally: cells after an unreleased pilot are not_run_pilot, not missing
    {
        const fs::path d = copyOf(clean);
        editJson(d / "run.json", [](JsonObject& r) { r["pilot"] = Json(2); });
        fs::remove_all(attemptFolder(d, 3, 1).parent_path());
        const std::string events = readFile(d / "events.log");
        // MG-5243: the folder and the status row of a song that the event log names as started are gone: lost, and maybe paid
        const auto lost = [&](const std::string& what) {
            const Json r = endCheck(d);
            check(!r["pass"].asBool(true) && hasFailure(r, "attempts", "attempts.lost_maybe_paid", 3) && r["tally"]["not_run_pilot"].asInt() == 0 &&
                      r["tally"]["uncertain"].asInt() == 1,
                  "a started song that is gone fails the check of an unreleased pilot, " + what + ": " + r.dump());
        };
        lost("with its status row");
        const std::string status = readFile(d / "status.tsv");
        std::string without, started, line;
        for (std::istringstream in(status); std::getline(in, line);)
            if (line.rfind("3\t", 0) != 0) without += line + "\n";
        check(without != status, "the status row of cell 3 was there");
        writeFile(d / "status.tsv", without);
        lost("without its status row");
        fs::remove(d / "status.tsv");
        lost("without status.tsv");
        for (std::istringstream in(events); std::getline(in, line);)
            if (line.find("\t3\t") == std::string::npos) started += line + "\n";
        check(started != events, "the event log names cell 3");
        writeFile(d / "events.log", started + "2027-01-15T08:00:00Z\tstart\t3\t1\tsending\t\n");
        lost("its start alone");
        {  // the status table of a song that waits
            std::string waiting, head;
            std::istringstream in(status);
            std::getline(in, head);
            waiting = head + "\n";
            while (std::getline(in, line)) {
                if (line.rfind("3\t", 0) != 0) {
                    waiting += line + "\n";
                    continue;
                }
                std::istringstream names(head), values(line);
                std::string row;
                for (std::string name, value; std::getline(names, name, '\t');) {
                    value.clear();
                    std::getline(values, value, '\t');
                    row += (row.empty() ? "" : "\t") + (name == "state" ? std::string("waiting") : name == "attempts" ? std::string("0") : value);
                }
                waiting += row + "\n";
            }
            writeFile(d / "status.tsv", waiting);
        }
        writeFile(d / "events.log", started + "2027-01-15T08:00:00Z\tstart\t3\t1\tsending\t\n2027-01-15T08:00:01Z\tend\t3\t1\tpending\tcli.usage.weekly_stop\n");
        check(endCheck(d)["tally"]["not_run_pilot"].asInt() == 1 && endCheck(d)["pass"].asBool(false), "a start that was taken back is none: " + endCheck(d).dump());
        writeFile(d / "events.log", started);  // never started
        const Json rep = endCheck(d);
        check(rep["pass"].asBool(false), "a song behind the pilot that never started passes: " + rep.dump());
        check(rep["tally"]["not_run_pilot"].asInt() == 1 && rep["tally"]["not_run"].asInt() == 0 && !hasFailure(rep, "attempts", "attempts.missing", 3),
              "an unreleased pilot: not_run_pilot: " + rep.dump());
        writeFile(d / "release.json", "{}\n");
        check(hasFailure(endCheck(d), "attempts", "attempts.missing", 3), "the same block after the release: attempts.missing");
    }
    // --- a joined reply: the clean block passes; a changed joined.txt fails
    {
        const fs::path j = root / "joined";
        check(makeBlock(j, 2), "the joined block ran");
        const Json rec = readJson(recordOf(j, 2));
        check(rec["joined"]["resolved"].asBool(false) && fs::exists(attemptFolder(j, 2, 1) / "joined.txt"), "cell 2 was joined from two turns");
        const Json rep = endCheck(j);
        check(rep["pass"].asBool(false), "a clean joined block passes: " + rep.dump());
        writeFile(attemptFolder(j, 2, 1) / "joined.txt", "SONG \"changed\"\nEND OF SONG\n");
        const Json bad = endCheck(j);
        check(onlyFails(bad, "artifacts") && hasFailure(bad, "artifacts", "artifacts.hash_mismatch", 2), "a changed joined.txt: " + bad.dump());
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_endcheck_check: OK\n");
    return failures == 0 ? 0 : 1;
}
