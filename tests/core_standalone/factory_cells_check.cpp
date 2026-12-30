// MG-3526 Qt-free check: the bench part of factory attempt records and the cells reader, over the planted mock route of
// factory_run_check (no program is started, no model is called, no connection is opened). Cases: every record of a
// planted run carries a complete bench part with the mapped state; a planned cell with no attempt is not_run; the pin
// has no bench part; an old record is read and marked old; an incomplete record is refused; a record left sending reads
// as stopped; the JSONL check refuses an incomplete line, a cut last line, an unparseable line and an empty file.
#include "mg_test_main.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>

#include "midigenesis/ai/arm_envelope.h"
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

std::vector<Cell> pool(int n) {
    std::vector<Cell> v;
    for (int i = 1; i <= n; ++i) v.push_back(Cell{i, "Song " + std::to_string(i), "a funk song number " + std::to_string(i), 2700 + i});
    return v;
}

// A planted route: counts senders and sends, tracks in-flight sends, answers from a function of the cell number.
struct Planted {
    std::atomic<int> senders{0}, sends{0}, inFlight{0}, peak{0};
    int delayMs = 20;
    bool subscription = false;
    std::function<SendOutcome(int cell)> answer;
    std::map<std::string, int> numberByText;
};
class PlantedSender : public RouteSender {
public:
    explicit PlantedSender(Planted& p) : p_(p) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        ++p_.sends;
        const int now = ++p_.inFlight;
        int old = p_.peak.load();
        while (now > old && !p_.peak.compare_exchange_weak(old, now)) {}
        std::this_thread::sleep_for(std::chrono::milliseconds(p_.delayMs));
        SendOutcome o = p_.answer(p_.numberByText.at(req.turns.front().text));
        --p_.inFlight;
        return o;
    }

private:
    Planted& p_;
};
class PlantedRoute : public Route {
public:
    explicit PlantedRoute(Planted& p) : p_(p) {}
    std::string name() const override { return p_.subscription ? "cli" : "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return p_.subscription; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override {
        ++p_.senders;
        return std::make_unique<PlantedSender>(p_);
    }

private:
    Planted& p_;
};

SendOutcome ok(const std::string& text) {
    SendOutcome o;
    o.response.ok = true;
    o.response.text = text;
    o.response.isMock = true;
    return o;
}
SendOutcome failed(FailureKind k, const std::string& code, const std::string& msg, int httpStatus = 0) {
    SendOutcome o;
    o.response.failure = makeFailure(k, code, msg, httpStatus);
    return o;
}

Arm mockArm(const fs::path& dir, const std::string& model = "mock-model") {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json(model)}, {"mock", Json("mock.json")}});
    return parseArm(j, dir).value();
}

struct Runner {
    fs::path run;
    Planted planted;
    std::int64_t clock = 1800000000;
    std::vector<std::string> lines;
    std::mutex m;
    Result<RunResult> go(const Arm& arm, const std::vector<Cell>& cells, RunOptions o = {}) {
        for (const auto& c : cells) planted.numberByText[cellRequestText(c).value()] = c.number;
        o.runDir = run;
        if (!o.clock) o.clock = [this] { return clock; };
        o.print = [this](const std::string& l) {
            std::lock_guard<std::mutex> lock(m);
            lines.push_back(l);
        };
        RouteResolver r = [this](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> {
            return std::unique_ptr<Route>(new PlantedRoute(planted));
        };
        return runFactory(arm, cells, "pool-sha", r, o);
    }
};


std::string joinLines(const std::vector<Json>& v) {
    std::string s;
    for (const auto& j : v) s += j.dump() + "\n";
    return s;
}

}  // namespace

MG_TEST_MAIN(factory_cells_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_factory_cells_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);
    const Arm arm = mockArm(root / "arm");
    // 1. A planted run, one cell at a time: ok, failed, spend refusal (stops the run), never sent.
    Runner rn;
    rn.run = root / "run";
    rn.planted.answer = [](int cell) -> SendOutcome {
        if (cell == 1) {
            SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
            o.response.model = "mock-model";
            return o;
        }
        if (cell == 2) return failed(FailureKind::ServerError, "http.500", "planted server error", 500);  // ruling 524: by its status, one song's failure
        return failed(FailureKind::SpendLimit, "http.402", "planted spend refusal");
    };
    RunOptions o;
    o.jobs = 1;
    o.programSha256 = "abc123";
    auto r = rn.go(arm, pool(4), o);
    check(r.ok(), "planted run");
    auto cells = readRunCells(rn.run);
    check(cells.ok() && cells.value().size() == 4, "four planned cells");
    if (cells.ok() && cells.value().size() == 4) {
        const auto& v = cells.value();
        check(v[0]["bench"]["state"].asString() == "done" && v[0]["bench"]["reached_model"].asBool(), "cell 1 done, reached the model");
        check(v[1]["bench"]["state"].asString() == "stopped", "cell 2 stopped");
        check(v[2]["bench"]["state"].asString() == "refused", "cell 3 refused");
        check(v[3]["bench"]["state"].asString() == "not_run" && v[3]["attempt"].asInt() == 0, "cell 4 not run");
        for (int i = 0; i < 3; ++i) {
            const Json& b = v[i]["bench"];
            check(!v[i]["old"].asBool() && b["schema"].asString() == kBenchCellSchema, "bench schema " + std::to_string(i + 1));
            check(b["charge"]["billed_usd"].isNumber() && b["charge"]["billed_usd"].asDouble() == 0.0 &&
                      b["charge"]["source"].asString() == "mock: no charge", "mock charge " + std::to_string(i + 1));
            check(b["estimate_usd"].isNull(), "no estimate from the mock " + std::to_string(i + 1));
            check(b["settings"]["model"].asString() == "mock-model" && b["settings"]["route"].asString() == "mock" &&
                      b["settings"]["binary_sha256"].asString() == "abc123" && b["settings"]["max_tokens"].asInt() == arm.maxTokens,
                  "settings " + std::to_string(i + 1));
        }
        auto c = checkBenchCellsJsonl(joinLines(v));
        check(c.ok() && c.value()["lines"].asInt() == 4 && c.value()["old"].asInt() == 0 && c.value()["states"]["done"].asInt() == 1 &&
                  c.value()["states"]["stopped"].asInt() == 1 && c.value()["states"]["refused"].asInt() == 1 &&
                  c.value()["states"]["not_run"].asInt() == 1,
              "the export checks clean");
        check(joinLines(v).find("SONG") == std::string::npos, "no reply text in the cells output");
    }
    check(readFile(rn.run / "run.json").find("bench") == std::string::npos, "the pin has no bench part");
    // 2. Old, incomplete and sending records.
    const fs::path rec1 = rn.run / "cells" / "001" / "attempt-1" / "record.json";
    const std::string original = readFile(rec1);
    Json old = Json::parse(original).value();
    old.mutObject().erase("bench");
    writeFile(rec1, old.dump(1));
    auto oc = readRunCells(rn.run);
    check(oc.ok() && oc.value()[0]["old"].asBool() && oc.value()[0]["bench"]["state"].asString() == "done", "an old record is read and marked old");
    if (oc.ok()) {
        auto c = checkBenchCellsJsonl(joinLines(oc.value()));
        check(c.ok() && c.value()["old"].asInt() == 1, "an old line is counted, not refused");
    }
    Json part = Json::parse(original).value();
    Json b = part["bench"];
    b.mutObject().erase("estimate_usd");
    part["bench"] = b;
    writeFile(rec1, part.dump(1));
    auto ic = readRunCells(rn.run);
    check(!ic.ok() && ic.error().code == "factory.cell_incomplete" && ic.error().message.find("estimate_usd") != std::string::npos,
          "an incomplete record is refused, naming the field");
    Json sending = Json::parse(original).value();
    sending["state"] = Json("sending");
    sending["bench"]["state"] = Json("stopped");
    writeFile(rec1, sending.dump(1));
    auto sc = readRunCells(rn.run);
    check(sc.ok() && sc.value()[0]["bench"]["state"].asString() == "stopped", "a record left sending reads as stopped");
    writeFile(rec1, "{\"state\":");
    auto uc = readRunCells(rn.run);
    check(!uc.ok() && uc.error().code == "factory.cell_unreadable", "an unreadable record is refused");
    writeFile(rec1, original);
    // 3. The JSONL check: incomplete line, cut last line, unparseable line, empty file.
    auto good = readRunCells(rn.run);
    if (good.ok()) {
        const std::string text = joinLines(good.value());
        Json bad = good.value()[1];
        bad["bench"].mutObject().erase("charge");
        auto inc = checkBenchCellsJsonl(good.value()[0].dump() + "\n" + bad.dump() + "\n");
        check(!inc.ok() && inc.error().code == "factory.cell_incomplete" && inc.error().message.find("line 2") != std::string::npos &&
                  inc.error().message.find("charge") != std::string::npos,
              "an incomplete line is refused naming line and field");
        auto cut = checkBenchCellsJsonl(text.substr(0, text.size() - 1));
        check(!cut.ok() && cut.error().code == "factory.cell_cut_line" && cut.error().message.find("line 4") != std::string::npos,
              "a last line without its final newline is refused");
        auto half = checkBenchCellsJsonl(text.substr(0, text.size() - 20) + "\n");
        check(!half.ok() && half.error().code == "factory.cell_cut_line", "a cut line that does not parse is refused");
        auto empty = checkBenchCellsJsonl("");
        check(!empty.ok() && empty.error().code == "factory.cell_cut_line", "an empty file is refused");
        check(checkBenchCellsJsonl(text).ok(), "the complete file passes");
    }
    // 4. MG-4164: answers after a safety stop are their own group. Cells 1-3 answer, cell 4 is refused.
    Runner gr;
    gr.run = root / "groups";
    gr.planted.answer = [](int cell) -> SendOutcome {
        if (cell == 4) return failed(FailureKind::SpendLimit, "http.402", "planted spend refusal");
        SendOutcome o = ok("SONG \"x\"\nEND OF SONG\n");
        o.response.model = "mock-model";
        return o;
    };
    RunOptions go;
    go.jobs = 1;
    check(gr.go(arm, pool(4), go).ok(), "planted group run");
    const auto recOf = [&](int n) { return gr.run / "cells" / ("00" + std::to_string(n)) / "attempt-1" / "record.json"; };
    const auto keysOf = [](const Json& j) {
        std::string k;
        for (const auto& [name, v] : j.asObject()) k += name + ",";
        return k;
    };
    auto plainCells = readRunCells(gr.run);
    if (plainCells.ok()) {  // AC-2: no stop, no new field; the summary keeps its keys
        const std::string text = joinLines(plainCells.value());
        check(text.find("group") == std::string::npos, "a run without a stop: no group on any line");
        auto c = checkBenchCellsJsonl(text, true);
        check(c.ok() && keysOf(c.value()) == "lines,old,states," && c.value()["states"]["done"].asInt() == 3,
              "a run without a stop: today's summary, also with the cell lists asked for");
        std::string before;  // SC-002: each line as it was before MG-4164: these five fields, the bench part as recorded
        for (int n = 1; n <= 4; ++n)
            before += "{\"attempt\":1,\"bench\":" + Json::parse(readFile(recOf(n))).value()["bench"].dump() + ",\"cell\":" +
                      std::to_string(n) + ",\"old\":false,\"title\":\"Song " + std::to_string(n) + "\"}\n";
        check(text == before, "a run without a stop: the export has the bytes from before MG-4164");
        check(c.ok() && c.value().dump() == R"({"lines":4,"old":0,"states":{"done":3,"not_run":0,"refused":1,"stopped":0}})",
              "a run without a stop: the check gives the bytes from before MG-4164");
    }
    const std::string rec3 = readFile(recOf(3)), rec4 = readFile(recOf(4));
    Json marked = Json::parse(rec3).value();
    marked["safety_stop"] = Json(JsonObject{{"stopped", Json(false)}, {"retries", Json(1)}});
    writeFile(recOf(3), marked.dump(1));
    Json refusedMarked = Json::parse(rec4).value();
    refusedMarked["safety_stop"] = Json(JsonObject{{"stopped", Json(true)}});
    writeFile(recOf(4), refusedMarked.dump(1));
    auto gc = readRunCells(gr.run);
    check(gc.ok() && gc.value().size() == 4, "group run read");
    if (gc.ok() && gc.value().size() == 4) {
        const auto& v = gc.value();
        check(v[2]["group"].asString() == kGroupAnsweredAfterSafetyStop, "the block puts an answer in the group");
        check(!v[0].contains("group") && !v[1].contains("group"), "normal answers have no group");
        check(!v[3].contains("group"), "a refusal with a block is no answer and has no group");
        auto c = checkBenchCellsJsonl(joinLines(v));
        check(c.ok() && c.value()["groups"][kGroupAnsweredAfterSafetyStop].asInt() == 1 &&
                  c.value()["groups"][kGroupSafetyStopUnknown].asInt() == 0 && c.value()["states"]["done"].asInt() == 3 &&
                  c.value()["without_groups"]["states"]["done"].asInt() == 2 && c.value()["without_groups"]["lines"].asInt() == 3 &&
                  c.value()["lines"].asInt() == 4 && !c.value()["groups"].contains("answered_after_safety_stop_cells"),
              "the summary: 1 in the group, done 3 with it and 2 without it, no lists without --json");
        auto cl = checkBenchCellsJsonl(joinLines(v), true);
        check(cl.ok() && cl.value()["groups"]["answered_after_safety_stop_cells"].asArray().size() == 1 &&
                  cl.value()["groups"]["answered_after_safety_stop_cells"].asArray()[0].asInt() == 3 &&
                  cl.value()["groups"]["safety_stop_unknown_cells"].asArray().empty(),
              "with the lists: cell 3, as long as the count");
        Json pooled = v[2];  // the planted fault: the mark removed, so the answer is pooled with the normal ones
        pooled.mutObject().erase("group");
        auto pc = checkBenchCellsJsonl(v[0].dump() + "\n" + v[1].dump() + "\n" + pooled.dump() + "\n" + v[3].dump() + "\n");
        check(pc.ok() && !pc.value().contains("groups") && pc.value()["states"]["done"].asInt() == 3,
              "the pooled list shows no group, so a comparison would count 3 normal answers");
        Json wrong = v[2];
        wrong["group"] = Json("maybe");
        auto wc = checkBenchCellsJsonl(wrong.dump() + "\n");
        check(!wc.ok() && wc.error().code == "factory.cell_incomplete" && wc.error().message.find("group") != std::string::npos,
              "a group of another value is refused");
    }
    Json benchOnly = Json::parse(rec3).value();  // the bench mark alone
    benchOnly["bench"]["safety_stop"] = Json(true);
    writeFile(recOf(3), benchOnly.dump(1));
    check(safetyGroupOf(gr.run, 3, "mock") == kGroupAnsweredAfterSafetyStop, "the bench mark puts an answer in the group");
    Json retried = Json::parse(rec3).value();  // Claude Code's own second try, held until a person accepts it
    retried["class"] = Json("safety_retried");
    retried["state"] = Json("held");
    retried["reply_sha256"] = Json(std::string(64, 'a'));
    retried["bench"]["state"] = Json("stopped");
    retried["safety_stop"] = Json(JsonObject{{"stopped", Json(false)}, {"retries", Json(1)}});
    writeFile(recOf(3), retried.dump(1));
    check(safetyGroupOf(gr.run, 3, "mock").empty(), "an unaccepted retry is no answer and has no group");
    writeFile(recOf(3).parent_path() / "acceptance.json",
              Json(JsonObject{{"schema", Json(kRetryAcceptanceSchema)}, {"reply_sha256", Json(std::string(64, 'a'))}}).dump());
    check(safetyGroupOf(gr.run, 3, "mock") == kGroupAnsweredAfterSafetyStop, "an accepted retry is in the group");
    fs::remove(recOf(3).parent_path() / "acceptance.json");
    writeFile(recOf(3), rec3);
    // AC-3: old records of a Claude Code run are decided by their stream.
    const fs::path s1 = recOf(1).parent_path() / "stream.jsonl";
    Json old1 = Json::parse(readFile(recOf(1))).value();
    old1.mutObject().erase("bench");
    writeFile(recOf(1), old1.dump(1));
    check(safetyGroupOf(gr.run, 1, "mock").empty(), "an old answer of a route without a stream has no group");
    check(safetyGroupOf(gr.run, 1, "cli") == kGroupSafetyStopUnknown, "an old Claude Code answer without its stream is unknown");
    writeFile(s1, "");
    check(safetyGroupOf(gr.run, 1, "cli") == kGroupSafetyStopUnknown, "an empty stream is unknown");
    writeFile(s1, "{\"type\":\"user\",\"isSynthetic\":true,\"refusal_retry\":true,\"message\":{\"role\":\"user\",\"content\":[]}}\n"
                  "{\"type\":\"result\",\"subtype\":\"success\",\"is_error\":false,\"result\":\"SONG\"}\n");
    check(safetyGroupOf(gr.run, 1, "cli") == kGroupAnsweredAfterSafetyStop, "an old answer whose stream has a retry line is in the group");
    writeFile(s1, "{\"type\":\"result\",\"subtype\":\"success\",\"is_error\":false,\"result\":\"SONG\"}\n");
    check(safetyGroupOf(gr.run, 1, "cli").empty(), "an old answer with a normal stream has no group");
    fs::remove(s1);
    Json pin = Json::parse(readFile(gr.run / "run.json")).value();  // the export takes the route from the run's arm
    pin["arm"]["route"] = Json("cli");
    writeFile(gr.run / "run.json", pin.dump(1));
    auto uc2 = readRunCells(gr.run);
    check(uc2.ok() && uc2.value()[0]["old"].asBool() && uc2.value()[0]["group"].asString() == kGroupSafetyStopUnknown,
          "the export marks an old Claude Code answer without its stream as unknown");
    if (uc2.ok()) {
        auto c = checkBenchCellsJsonl(joinLines(uc2.value()), true);
        // cells 1-3 are answers of a Claude Code run without a mark and without a stream (this planted run wrote none): unknown
        check(c.ok() && c.value()["groups"][kGroupSafetyStopUnknown].asInt() == 3 &&
                  c.value()["groups"]["safety_stop_unknown_cells"].asArray().size() == 3 &&
                  c.value()["groups"]["safety_stop_unknown_cells"].asArray()[0].asInt() == 1 &&
                  c.value()["groups"]["safety_stop_unknown_cells"].asArray()[1].asInt() == 2 &&
                  c.value()["groups"]["safety_stop_unknown_cells"].asArray()[2].asInt() == 3 && c.value()["without_groups"]["lines"].asInt() == 1 &&
                  c.value()["without_groups"]["old"].asInt() == 0 && c.value()["old"].asInt() == 1,
              "unknown is its own group, apart from the normal answers, its cells 1, 2, 3 in file order (SC-006)");
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures) {
        std::printf("factory_cells_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("factory_cells_check: OK\n");
    return 0;
}
