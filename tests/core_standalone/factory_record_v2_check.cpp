// MG-3689 Qt-free check: the version 2 song record (mg.factory.song/2) over planted routes (no program is started, no
// model is called, no connection is opened). Cases: a route that reports a served model other than the requested one,
// imported from the runner's attempt record with its MG-3690 order stamp; a route that reports none is refused for
// study; import mismatches (mock flag, cell, order, reply not named, not an attempt, version 1 record); header refusals
// (binary sha256, gated without a reference, protocol, order, route none, conformance in version 1); route none refuses
// a send; study edits refused and other edits flagged; the protocol and trace pending study rules; served model shape and
// the secret rule; the scripted mock route imports too.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_record.h"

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
namespace af = mg::ai::factory;
namespace rec = mg::factory;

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

const std::string h64(64, 'a');
const std::string b64(64, 'b');

// A planted route: not a mock, no subscription guard; each cell's reply reports the model in `served` ("" = none).
class PlantedSender : public af::RouteSender {
public:
    explicit PlantedSender(std::map<int, std::string> served) : served_(std::move(served)) {}
    af::SendOutcome send(const mg::ai::StructuredRequest& req, const fs::path&) override {
        af::SendOutcome o;
        o.response.ok = true;
        const std::string t = req.turns.front().text;
        int cell = t.find("song 2") != std::string::npos ? 2 : 1;
        o.response.text = "SONG \"" + std::to_string(cell) + "\"\nEND OF SONG\n";
        o.response.model = served_[cell];
        o.response.providerName = "planted";
        return o;
    }

private:
    std::map<int, std::string> served_;
};
class PlantedRoute : public af::Route {
public:
    explicit PlantedRoute(std::map<int, std::string> served) : served_(std::move(served)) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return false; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<af::RouteSender> makeSender() override { return std::make_unique<PlantedSender>(served_); }

private:
    std::map<int, std::string> served_;
};

af::Arm arm(const fs::path& dir) {
    writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"m\"\nEND OF SONG\n"}})");
    Json j(JsonObject{{"schema", Json(af::kArmSchema)}, {"route", Json("mock")}, {"model", Json("model-a")}, {"mock", Json("mock.json")}});
    return af::parseArm(j, dir).value();
}

Json header(const std::string& purpose, bool mock, int cell) {
    Json h = Json::parse(R"({"schema":"mg.factory.song/2","run_id":"run-v2","build":{"version":"0.0.0-test","commit":"0000000",
        "gated":false},"prompt":{"schema":"mg.factory.prompt/1"},
        "arm":{"label":"mock x funk","route":"api","model":"model-a","effort":"default","tools":"none"},
        "api":{"model_id":"model-a","key_label":"none"},"consent":"consent-test"})").value();
    h["build"]["binary_sha256"] = b64;
    h["purpose"] = purpose;
    h["mock"] = mock;
    h["cell"] = static_cast<std::int64_t>(cell);
    h["brief"] = Json(JsonObject{{"sha256", Json(h64)}, {"seed", Json("1")}});
    h["prompt"]["sha256"] = h64;
    h["protocol_sha256"] = h64;
    return h;
}

rec::EventInput tool(const std::string& kind) {
    rec::EventInput in;
    in.kind = kind;
    in.authorKind = "tool";
    in.author = "midigenesis";
    in.authorVersion = "0";
    in.utc = "2026-12-17T12:00:00Z";
    return in;
}

// A song folder from `h` with one send; reply.txt copied from the attempt folder (when given).
bool song(const fs::path& dir, const Json& h, const fs::path& attemptDir) {
    if (!rec::writeHeader(dir.string(), h).ok()) return false;
    auto send = tool("send");
    send.data = Json(JsonObject{{"attempt", Json("first")}, {"user_sha256", Json(h64)}, {"system_sha256", Json("absent")}});
    if (!rec::appendEvent(dir.string(), send).ok()) return false;
    if (!attemptDir.empty()) writeFile(dir / "reply.txt", readFile(attemptDir / "reply.txt"));
    return true;
}
Result<Json> importAttempt(const fs::path& dir, const fs::path& attemptDir, bool nameReply = true) {
    std::vector<std::pair<std::string, std::string>> named;
    if (nameReply) named.emplace_back("reply.txt", sha256Hex(readFile(dir / "reply.txt")));
    auto d = rec::resultFromAttempt(readJson(dir / rec::kRecordFile), readJson(attemptDir / "record.json"), named,
                                    sha256Hex(readFile(attemptDir / "record.json")));
    if (!d.ok()) return d;
    auto ev = tool("result");
    ev.files = {"reply.txt"};
    ev.data = d.value();
    auto r = rec::appendEvent(dir.string(), ev);
    if (!r.ok()) return Result<Json>(r.error());
    return d;
}
bool has(const rec::RecordCheck& c, const std::string& code) {
    for (const auto& p : c.problems)
        if (p.code == code) return true;
    return false;
}
template <class T>
std::string codeOf(const Result<T>& r) { return r.ok() ? std::string() : r.error().code; }

}  // namespace

MG_TEST_MAIN(factory_record_v2_check) {
    const fs::path root = fs::temp_directory_path() / ("mg_record_v2_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);

    // --- a planted run: cell 1's route reports "served-x" (model-a was asked for), cell 2's reports nothing; positions
    // from an interleave pin (MG-3690) give every attempt record its order stamp.
    const fs::path run = root / "run";
    const af::Arm a = arm(root / "arm");
    std::vector<af::Cell> cells = {af::Cell{1, "One", "funk song 1", 101}, af::Cell{2, "Two", "funk song 2", 102}};
    af::RunOptions o;
    o.runDir = run;
    o.jobs = 1;
    o.purpose = "smoke";
    o.clock = [] { return std::int64_t{1800000000}; };
    const std::string orderSha = std::string(64, 'c');
    o.interleave = Json(JsonObject{{"name", Json("A")}, {"order_seed", Json(std::int64_t{7})}, {"order_sha256", Json(orderSha)},
                                   {"positions", Json(JsonArray{Json(JsonObject{{"cell", Json(1)}, {"position", Json(2)}}),
                                                                Json(JsonObject{{"cell", Json(2)}, {"position", Json(1)}})})}});
    std::map<int, std::string> served = {{1, "served-x"}, {2, ""}};
    af::RouteResolver planted = [&](const af::Arm&, const fs::path&) -> Result<std::unique_ptr<af::Route>> {
        return std::unique_ptr<af::Route>(new PlantedRoute(served));
    };
    auto ran = af::runFactory(a, cells, sha256Hex("pool"), planted, o);
    check(ran.ok() && ran.value().exitCode == 0, "the planted run sends both cells");
    const fs::path a1 = run / "cells" / "001" / "attempt-1", a2 = run / "cells" / "002" / "attempt-1";
    check(readJson(a1 / "record.json")["model_served"].asString() == "served-x", "the runner keeps the served model");
    const Json order1(JsonObject{{"seed", Json(std::int64_t{7})}, {"position", Json(2)}, {"order_sha256", Json(orderSha)}});

    // --- US1: the served model as the route reported it, with the order stamp
    {
        const fs::path s = root / "s1";
        Json h = header("study", false, 1);
        h["order"] = order1;
        check(song(s, h, a1), "study song 1 written");
        auto d = importAttempt(s, a1);
        check(d.ok(), "attempt 1 imported: " + codeOf(d));
        if (d.ok()) {
            check(d.value()["served_model"].asString() == "served-x" && d.value()["served_by"].asString() == "mock", "served model and route");
            check(d.value()["requested_model"].asString() == "model-a", "the requested model stays model-a");
            check(d.value()["order"]["position"].asInt() == 2 && d.value()["order"]["order_sha256"].asString() == orderSha, "the order stamp is carried");
            check(d.value()["attempt_record_sha256"].asString() == sha256Hex(readFile(a1 / "record.json")), "the attempt file is cited by hash");
        }
        const auto c = rec::checkRecord(s.string(), true);
        check(c.problems.empty() && c.state == "replied", "a complete study record passes the study check");
        if (!c.problems.empty()) std::printf("  first problem: %s %s\n", c.problems[0].code.c_str(), c.problems[0].detail.c_str());
    }
    // --- US1: no served model reported -> refused for study, fine otherwise
    {
        const fs::path s = root / "s2";
        check(song(s, header("study", false, 2), a2), "study song 2 written");
        auto d = importAttempt(s, a2);
        check(d.ok() && !d.value().contains("served_model") && !d.value().contains("served_by"), "nothing reported: no served model");
        check(has(rec::checkRecord(s.string(), true), "factory.record_no_served_model"), "study: no served model refused");
        check(!has(rec::checkRecord(s.string(), false), "factory.record_no_served_model"), "plain check: no served model is fine");
        const fs::path p = root / "s2smoke";
        check(song(p, header("smoke", false, 2), a2) && importAttempt(p, a2).ok(), "smoke song 2");
        check(rec::checkRecord(p.string(), false).problems.empty(), "a smoke record without a served model checks clean");
    }
    // --- US1: import refusals; nothing is appended
    {
        auto refusedWith = [&](const std::string& tag, const Json& h, const fs::path& att, bool nameReply, const std::string& code) {
            const fs::path s = root / tag;
            if (!song(s, h, att)) return false;
            const auto before = rec::checkRecord(s.string()).events;
            auto d = importAttempt(s, att, nameReply);
            return !d.ok() && d.error().code == code && rec::checkRecord(s.string()).events == before;
        };
        check(refusedWith("m1", header("smoke", true, 1), a1, true, "factory.record_attempt_mismatch"), "mock flag mismatch refused");
        check(refusedWith("m2", header("smoke", false, 2), a1, true, "factory.record_attempt_mismatch"), "cell mismatch refused");
        Json other = header("smoke", false, 1);
        other["order"] = order1;
        other["order"]["position"] = Json(5);
        check(refusedWith("m3", other, a1, true, "factory.record_attempt_mismatch"), "order mismatch refused");
        check(refusedWith("m4", header("smoke", false, 1), a1, false, "factory.record_attempt_mismatch"), "reply not named refused");
        const fs::path bad = root / "notattempt";
        writeFile(bad / "record.json", R"({"schema":"mg.factory.cell/1","state":"replied"})");
        writeFile(bad / "reply.txt", "x");
        check(refusedWith("m5", header("smoke", false, 1), bad, true, "factory.record_attempt"), "not an attempt record refused");
        Json v1 = header("smoke", false, 1);
        v1["schema"] = "mg.factory.song/1";
        for (const char* k : {"protocol_sha256"}) v1.mutObject().erase(k);
        check(refusedWith("m6", v1, a1, true, "factory.record_schema"), "a version 1 record cannot import");
    }
    // --- US2/US3/US6: header rules
    {
        auto refused = [&](const std::string& tag, const Json& h) {
            auto r = rec::writeHeader((root / tag).string(), h);
            return !r.ok() && r.error().code == "factory.record_schema" && !fs::exists(root / tag / rec::kRecordFile);
        };
        Json h = header("smoke", false, 1);
        h["build"].mutObject().erase("binary_sha256");
        check(refused("h1", h), "no binary sha256 refused");
        h = header("smoke", false, 1);
        h["build"].mutObject().erase("gated");
        check(refused("h2", h), "no gated flag refused");
        h = header("smoke", false, 1);
        h["build"]["gated"] = true;
        check(refused("h3", h), "gated without a gate reference refused");
        h["build"]["gate_ref"] = "gate G-1 manifest";
        check(rec::writeHeader((root / "h3ok").string(), h).ok(), "gated with a reference accepted");
        h = header("smoke", false, 1);
        h.mutObject().erase("protocol_sha256");
        check(refused("h4", h), "no protocol field refused");
        h = header("smoke", false, 1);
        h["order"] = Json(JsonObject{{"seed", Json("7")}, {"position", Json(1)}, {"order_sha256", Json(orderSha)}});
        check(refused("h5", h), "a malformed order refused");
        h = header("conformance", false, 1);
        h["arm"]["route"] = "none";
        check(refused("h6", h), "route none with an api block refused");
        h.mutObject().erase("api");
        h["protocol_sha256"] = Json();
        check(rec::writeHeader((root / "none").string(), h).ok(), "a conformance record with route none accepted");
        h["purpose"] = "study";
        check(refused("h7", h), "study with route none refused");
        Json v1 = header("conformance", false, 1);
        v1["schema"] = "mg.factory.song/1";
        check(refused("h8", v1), "version 1 still refuses conformance");
        v1["purpose"] = "dev";
        v1["arm"]["route"] = "none";
        v1.mutObject().erase("api");
        check(refused("h9", v1), "version 1 still refuses route none");
        h = header("smoke", false, 1);
        h["build"]["binary_sha256"] = "sk-ant-api03-abcdefghijklmnopqrstuvwxyz0123456789";
        check(!rec::writeHeader((root / "h10").string(), h).ok(), "a key-like binary hash is refused");
    }
    // --- US3: route none never sends
    {
        auto send = tool("send");
        send.data = Json(JsonObject{{"attempt", Json("first")}, {"user_sha256", Json(h64)}, {"system_sha256", Json("absent")}});
        check(codeOf(rec::appendEvent((root / "none").string(), send)) == "factory.record_route_none", "route none: a send is refused");
        auto step = tool("step");
        writeFile(root / "none" / "chart.mgchart", "SONG \"x\"\n");
        step.files = {"chart.mgchart"};
        step.data = Json(JsonObject{{"name", Json("chart")}, {"input_sha256", Json(h64)}, {"output_sha256", Json(h64)}});
        check(rec::appendEvent((root / "none").string(), step).ok(), "route none: a step is accepted");
        check(rec::checkRecord((root / "none").string()).problems.empty(), "route none record checks clean");
    }
    // --- US5: hand edits and overrides
    {
        const fs::path st = root / "s1";
        auto hand = tool("hand_edit");
        hand.authorKind = "person";
        hand.author = "tester";
        hand.authorVersion.clear();
        hand.reason = "fix a bar";
        check(codeOf(rec::appendEvent(st.string(), hand)) == "factory.record_study_edit", "study: a hand edit is refused");
        auto over = tool("override");
        over.data = Json(JsonObject{{"rule", Json("guard.x")}});
        check(codeOf(rec::appendEvent(st.string(), over)) == "factory.record_study_edit", "study: an override is refused");
        const fs::path sm = root / "s2smoke";
        check(rec::appendEvent(sm.string(), hand).ok() && rec::appendEvent(sm.string(), over).ok(), "smoke: both accepted");
        const auto c = rec::checkRecord(sm.string());
        check(c.problems.empty() && c.flags.size() == 2 && c.flags[0].code == "factory.record_hand_edit" &&
                  c.flags[1].code == "factory.record_override",
              "smoke: both flagged, no problem");
        check(rec::checkRecord((root / "s1").string()).flags.empty(), "a clean study record has no flags");
    }
    // --- US2: the protocol study rule
    {
        const fs::path s = root / "np";
        Json h = header("study", false, 1);
        h["protocol_sha256"] = Json();
        h["order"] = order1;
        check(song(s, h, a1) && importAttempt(s, a1).ok(), "study record with no protocol written");
        check(has(rec::checkRecord(s.string(), true), "factory.record_no_protocol"), "study: no protocol refused");
        check(!has(rec::checkRecord(s.string(), false), "factory.record_no_protocol"), "plain check: no protocol is fine");
    }
    // --- US4: trace states as the post-step writes them
    {
        const fs::path s = root / "tr";
        Json h = header("study", false, 1);
        h["order"] = order1;
        check(song(s, h, a1) && importAttempt(s, a1).ok(), "trace song written");
        writeFile(s / "attempt-1" / "chart.mgchart", "SONG \"1\"\n");
        auto chart = tool("repair");
        chart.reason = "a repair";
        chart.files = {"attempt-1/chart.mgchart"};
        chart.data = Json(JsonObject{{"attempt", Json(1)}, {"trace", Json(JsonObject{{"state", Json("pending")}})}});
        check(rec::appendEvent(s.string(), chart).ok(), "a pending trace is accepted");
        check(has(rec::checkRecord(s.string(), true), "factory.record_trace_pending"), "study: pending trace refused");
        auto bad = tool("step");
        bad.data = Json(JsonObject{{"name", Json("trace")}, {"input_sha256", Json(h64)}, {"output_sha256", Json(h64)},
                                   {"trace", Json(JsonObject{{"state", Json("recorded")}})}});
        check(codeOf(rec::appendEvent(s.string(), bad)) == "factory.record_schema", "recorded without a sha256 refused");
        auto tr = tool("step");
        tr.data = Json(JsonObject{{"name", Json("trace")}, {"input_sha256", Json(h64)}, {"output_sha256", Json(b64)}});
        check(rec::appendEvent(s.string(), tr).ok(), "a trace step event appended");
        check(rec::checkRecord(s.string(), true).problems.empty(), "the trace step resolves pending");
    }
    // --- events written into the log by hand (a valid chain): check still reports a send in a route none record and a
    // hand edit in a study record
    {
        auto plant = [&](const fs::path& dir, const std::string& kind, const Json& data) {
            const Json hdr = readJson(dir / rec::kRecordFile);
            std::string prev = hdr["sha256"].asString();
            int seq = 1;
            {
                std::ifstream in(dir / rec::kEventsFile, std::ios::binary);
                for (std::string line; std::getline(in, line); ++seq) prev = Json::parse(line).value()["sha256"].asString();
            }
            Json e(JsonObject{{"schema", Json(rec::kEventSchema)}, {"seq", Json(seq)}, {"kind", Json(kind)},
                              {"author", Json(JsonObject{{"kind", Json("person")}, {"name", Json("tester")}})}, {"reason", Json("planted")},
                              {"time", Json(JsonObject{{"utc", Json("2026-12-17T12:00:00Z")}, {"est", Json("2026-12-17T07:00:00-05:00")}})},
                              {"files", Json(JsonArray{})}, {"data", data}, {"prev", Json(prev)}});
            e["sha256"] = sha256Hex(e.dump());
            std::ofstream out(dir / rec::kEventsFile, std::ios::binary | std::ios::app);
            out << e.dump() << "\n";
        };
        plant(root / "none", "send", Json(JsonObject{{"attempt", Json("first")}, {"user_sha256", Json(h64)}, {"system_sha256", Json("absent")}}));
        check(has(rec::checkRecord((root / "none").string()), "factory.record_route_none"), "check: a planted send in route none");
        const fs::path st = root / "planted-study";
        Json h = header("study", false, 1);
        h["order"] = order1;
        check(song(st, h, a1) && importAttempt(st, a1).ok(), "planted study song");
        plant(st, "hand_edit", Json::object());
        const auto c = rec::checkRecord(st.string());
        check(has(c, "factory.record_study_edit") && !has(c, "factory.record_chain"), "check: a planted hand edit in a study record");
    }
    // --- served model shape and the secret rule
    {
        const fs::path s = root / "shape";
        check(song(s, header("smoke", false, 1), a1), "shape song");
        auto r = tool("result");
        r.files = {"reply.txt"};
        const std::string reply = sha256Hex(readFile(s / "reply.txt"));
        r.data = Json(JsonObject{{"outcome", Json("ok")}, {"reply_sha256", Json(reply)}, {"served_model", Json("")}, {"served_by", Json("api")}});
        check(codeOf(rec::appendEvent(s.string(), r)) == "factory.record_schema", "an empty served model refused");
        r.data = Json(JsonObject{{"outcome", Json("ok")}, {"reply_sha256", Json(reply)}, {"served_by", Json("api")}});
        check(codeOf(rec::appendEvent(s.string(), r)) == "factory.record_schema", "served_by alone refused");
        r.data = Json(JsonObject{{"outcome", Json("ok")}, {"reply_sha256", Json(reply)}, {"served_model", Json("x")}});
        check(codeOf(rec::appendEvent(s.string(), r)) == "factory.record_schema", "served_model without served_by refused");
        r.data = Json(JsonObject{{"outcome", Json("ok")}, {"reply_sha256", Json(reply)},
                                 {"served_model", Json("sk-ant-api03-abcdefghijklmnopqrstuvwxyz0123456789")}, {"served_by", Json("api")}});
        check(codeOf(rec::appendEvent(s.string(), r)) == "factory.record_secret", "a key-like served model refused");
    }
    // --- the scripted mock route (mg.factory.mock/1): every record a mock; it imports into a mock record
    {
        const fs::path mrun = root / "mockrun";
        af::RunOptions mo = o;
        mo.runDir = mrun;
        mo.interleave = Json();
        af::RouteResolver mock = [](const af::Arm& arm, const fs::path&) { return af::makeMockRoute(arm); };
        auto m = af::runFactory(a, {cells[0]}, sha256Hex("pool m"), mock, mo);
        check(m.ok() && m.value().exitCode == 0, "the mock route run");
        const fs::path ma = mrun / "cells" / "001" / "attempt-1";
        const fs::path s = root / "mocksong";
        check(song(s, header("smoke", true, 1), ma), "mock song written");
        auto d = importAttempt(s, ma);
        check(d.ok(), "the mock attempt imports into a mock record: " + codeOf(d));
        if (d.ok() && d.value().contains("served_model")) check(d.value()["served_by"].asString() == "mock", "mock served_by");
        check(has(rec::checkRecord(s.string(), true), "factory.record_not_study"), "a mock record is never a study sample");
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_record_v2_check: OK\n");
    return failures == 0 ? 0 : 1;
}
