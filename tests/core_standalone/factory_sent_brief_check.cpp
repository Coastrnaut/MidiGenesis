// MG-3654 amendment 007 Qt-free check: the sent-brief carrier of a factory arm, on a dev funk pool and the built-in funk
// harness sheet (no program is started, no model is called, no connection is opened). Cases: every cell's request is
// the continuity assembly of its carried brief and hashes to the recorded prompt; an out-of-range pool row is admitted
// with a carrier and refused without one; refusals (file hash, brief hash, prompt hash, missing entry, extra entry,
// duplicate number, unknown field, create-v1, a non-harness sheet); a planted route sends exactly the carried bytes.
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_brief.h"
#include "midigenesis/orchestration/factory_cells.h"
#include "midigenesis/orchestration/factory_from_cell.h"
#include "midigenesis/orchestration/factory_prompt.h"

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
using mg::factory::FactoryBrief;

void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream o(p, std::ios::binary);
    o << s;
}

// Captures every user text sent.
struct Sent {
    std::vector<std::string> texts;
};
class CaptureSender : public RouteSender {
public:
    explicit CaptureSender(Sent& s) : s_(s) {}
    SendOutcome send(const StructuredRequest& req, const fs::path&) override {
        s_.texts.push_back(req.turns.empty() ? std::string() : req.turns.front().text);
        SendOutcome o;
        o.response.ok = true;
        o.response.text = "SONG \"x\"\n";
        o.response.isMock = true;
        return o;
    }

private:
    Sent& s_;
};
class CaptureRoute : public Route {
public:
    explicit CaptureRoute(Sent& s) : s_(s) {}
    std::string name() const override { return "mock"; }
    bool isMock() const override { return true; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<RouteSender> makeSender() override { return std::make_unique<CaptureSender>(s_); }

private:
    Sent& s_;
};

struct Entry {
    int number;
    std::string file, sha256, prompt;
    int twist = 0;
};
Json carrierJson(const std::vector<Entry>& es) {
    JsonArray a;
    for (const auto& e : es)
        a.push_back(Json(JsonObject{{"number", Json(e.number)}, {"file", Json(e.file)}, {"sha256", Json(e.sha256)},
                                    {"prompt_sha256", Json(e.prompt)}, {"twist", Json(e.twist)}}));
    return Json(JsonObject{{"schema", Json("mg.factory.sent-briefs/1")}, {"briefs", Json(a)}});
}

}  // namespace

MG_TEST_MAIN(factory_sent_brief_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // keep every line if a check crashes
    auto sheet = mg::factory::findSheet("funk-harness-used-001-200@1");
    if (!sheet.ok()) {  // a build without the embedded guides has no harness sheets
        std::printf("factory_sent_brief_check: OK (no harness sheet in this build)\n");
        return 0;
    }
    const std::string sheetSha = mg::factory::sheetHash(sheet.value());
    const fs::path root = fs::temp_directory_path() / ("mg_sent_brief_check_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);

    // A dev pool of 3 funk briefs; brief 2's tempo is set out of range (hashes recomputed), as a legacy row would be.
    auto made = mg::factory::makePool("funk", 3, 20261299);
    check(made.ok(), "a dev pool is made");
    if (!made.ok()) return 1;
    auto pool = made.value();
    pool.briefs[1].tempo = 999;
    pool.briefs[1].sha256 = mg::factory::briefHash(pool.briefs[1]);
    check(!mg::factory::rangeProblems(pool.briefs[1]).empty(), "brief 2 is out of range");
    writeFile(root / "pool.json", mg::factory::poolToJson(pool).dump(1));

    // The carried briefs: dev texts (the regenerated block minus its final LF), and the recorded prompt hashes.
    std::vector<Entry> entries;
    std::vector<std::string> prompts;
    for (const auto& b : pool.briefs) {
        std::string text = mg::factory::briefBlock(b);
        if (!text.empty() && text.back() == '\n') text.pop_back();
        text = "Sent brief " + std::to_string(b.number) + "\n" + text;  // differs from the pool fields' rendering
        const std::string file = "briefs/" + std::to_string(b.number) + ".txt";
        writeFile(root / file, text);
        mg::factory::ContinuityBrief x;
        x.text = text;
        x.sent = true;
        x.recordedSha256 = sha256Hex(text);
        auto a = mg::factory::assembleContinuity(sheet.value(), b, x);
        check(a.ok(), "the continuity assembly of brief " + std::to_string(b.number) + " works");
        prompts.push_back(a.ok() ? a.value().user : std::string());
        entries.push_back({b.number, file, sha256Hex(text), sha256Hex(prompts.back()), 0});
    }

    int seq = 0;
    // Writes a carrier and an arm; returns the arm file (or "" when the arm itself is refused, with code set).
    auto armWith = [&](const Json& carrier, std::string& code, const std::string& sheetName = "funk-harness-used-001-200@1",
                       const std::string& pinnedSha = "", const std::string* fileSha = nullptr) -> fs::path {
        const fs::path dir = root / ("arm" + std::to_string(++seq));
        const std::string text = carrier.dump(1);
        writeFile(dir / "sent.json", text);
        fs::copy(root / "briefs", dir / "briefs", fs::copy_options::recursive);
        Json arm(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")},
                            {"sheet", Json(sheetName)}, {"sent_briefs", Json("sent.json")},
                            {"sent_briefs_sha256", Json(fileSha ? *fileSha : sha256Hex(text))}});
        if (sheetName != "create-v1") arm["sheet_sha256"] = Json(pinnedSha.empty() ? sheetSha : pinnedSha);
        writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\nEND OF SONG\n"}})");
        writeFile(dir / "arm.json", arm.dump(1));
        auto a = readArm(dir / "arm.json");
        code = a.ok() ? std::string() : a.error().code;
        return a.ok() ? dir / "arm.json" : fs::path();
    };
    auto cellsOf = [&](const fs::path& armFile, std::string& code) {
        auto a = readArm(armFile);
        std::string sha, schema, dialect;
        if (!a.ok()) {
            code = a.error().code;
            return Result<std::vector<Cell>>(a.error());
        }
        auto c = mg::factory::readArmCells(a.value(), armFile, root / "pool.json", sha, schema, dialect);
        code = c.ok() ? std::string() : c.error().code;
        return c;
    };

    // --- the carried bytes
    {
        std::string code;
        const fs::path armFile = armWith(carrierJson(entries), code);
        check(!armFile.empty(), "an arm with a pinned carrier is read: " + code);
        auto c = cellsOf(armFile, code);
        bool same = c.ok() && c.value().size() == 3;
        for (std::size_t i = 0; same && i < 3; ++i) same = c.value()[i].request == prompts[i] && sha256Hex(c.value()[i].request) == entries[i].prompt;
        check(same, "every cell's request is the continuity assembly and hashes to the recorded prompt: " + code);
        check(c.ok() && c.value()[1].request.find("Sent brief 2") != std::string::npos, "the out-of-range row is admitted with its carried brief");
        const Json label = readArm(armFile).value().json;
        check(label["sent_briefs"].asString() == sha256Hex(carrierJson(entries).dump(1)), "the arm label pins the carrier hash, not its path");

        // a planted route sends exactly the carried bytes
        Sent sent;
        RunOptions ro;
        ro.runDir = root / "run";
        ro.jobs = 1;
        ro.clock = [] { return std::int64_t{1800000000}; };
        std::string sha, schema, dialect;
        if (armFile.empty() || !c.ok()) {
            std::printf("FAIL the carried arm cannot be read (%s)\n", code.c_str());
            return 1;
        }
        auto cells = mg::factory::readArmCells(readArm(armFile).value(), armFile, root / "pool.json", sha, schema, dialect);
        ro.poolSchema = schema;
        auto r = runFactory(readArm(armFile).value(), cells.value(), sha,
                            [&](const Arm&, const fs::path&) -> Result<std::unique_ptr<Route>> { return std::unique_ptr<Route>(new CaptureRoute(sent)); }, ro);
        check(r.ok() && sent.texts.size() == 3, "the run sends 3 cells: " + (r.ok() ? std::string() : r.error().code));
        bool exact = sent.texts.size() == 3;
        for (std::size_t i = 0; exact && i < 3; ++i) exact = sha256Hex(sent.texts[i]) == entries[i].prompt;
        check(exact, "each send is exactly the carried bytes");
        const auto pinText = [&] {
            std::ifstream i(root / "run/run.json", std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(i), {});
        }();
        const Json pin = pinText.empty() ? Json() : Json::parse([&] {
                             std::ifstream i(root / "run/run.json", std::ios::binary);
                             return std::string(std::istreambuf_iterator<char>(i), {});
                         }()).value();
        check(pin["cells"].size() == 3 && pin["cells"].asArray().front()["request_sha256"].asString() == entries[0].prompt, "run.json pins the recorded prompt hashes");
    }

    // --- MG-4228: the finished cell of such a run becomes a song record with the brief that was sent, also for the out-of-range row
    {
        const fs::path run = root / "run", at = run / "cells" / "002" / "attempt-1", list = root / "arm1" / "sent.json";
        const auto read = [](const fs::path& p) {
            std::ifstream i(p, std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(i), {});
        };
        Json pin = Json::parse(read(run / "run.json")).value();  // the run's own plan; only the route is planted
        check(pin["arm"]["sent_briefs"].asString() == sha256Hex(read(list)), "run.json keeps the hash of the list");
        pin["arm"]["route"] = Json("cli");
        pin["arm"]["effort"] = Json("high");
        writeFile(run / "run.json", pin.dump());
        const std::string reply = "SONG \"x\"\nEND OF SONG\n", h64(64, 'b');
        writeFile(at / "reply.txt", reply);
        writeFile(at / "record.json",
                  R"({"schema":"mg.factory.attempt/1","purpose":"dev","mock":false,"cell":2,"attempt":1,"state":"replied","class":"ok","reply_sha256":")" + sha256Hex(reply) +
                      R"(","consent_receipt_id":"consent:)" + h64 + R"(","model_served":"m","route_actual":"cli","run_id":"run-20261220T010203Z-0123456789ab","build":{"version":"9.9.9","commit":"1111111111111111111111111111111111111111","binary_sha256":")" +
                      h64 + R"(","gated":true,"gate_ref":"dev"},"started_at_utc":"2026-12-20T03:00:00Z","ended_at_utc":"2026-12-20T03:02:05Z","bench":{"state":"done","reached_model":true},"send_identity":{"cell":{"cli_version":"0.0.0","argv_sha256":")" +
                      h64 + R"(","auth_mode":"subscription","isolation":{"flags":["--x"]},"stream":{"plugins":[]}}}})");
        mg::factory::FromCellInput in;
        in.runDir = mg::pathToUtf8(run);
        in.cell = 2;
        in.songDir = mg::pathToUtf8(root / "song2");
        in.sentBriefsPath = mg::pathToUtf8(list);
        writeFile(root / "arm1" / "briefs" / "1.txt", "another song's brief, changed later");
        const auto filed = mg::factory::recordFromCell(in);
        check(filed.ok(), "the out-of-range cell is filed, although another cell's brief was changed: " + (filed.ok() ? std::string() : filed.error().message));
        if (filed.ok()) {
            const Json& h = filed.value().header;
            check(h["brief"]["sha256"].asString() == entries[1].sha256 && h["from_cell"]["brief"]["source"].asString() == "plan" &&
                      h["from_cell"]["brief"]["pool_brief_sha256"].asString() == pool.briefs[1].sha256 && !h["from_cell"]["brief"].contains("twist"),
                  "the header names the stored brief, the plan and the pool's brief: " + h.dump());
            check(sha256Hex(read(root / "song2" / "brief.txt")) == entries[1].sha256, "brief.txt holds the bytes that were sent");
        }
        const auto one = mg::factory::readStoredBriefs(list, 1), two = mg::factory::readStoredBriefs(list, 2), all = mg::factory::readStoredBriefs(list);
        check(two.ok() && two.value().size() == 3 && !two.value().at(2).text.empty() && two.value().at(1).text.empty(), "only the wanted brief file is read");
        check(!one.ok() && one.error().message.find(entries[0].sha256) != std::string::npos &&
                  one.error().message.find(sha256Hex("another song's brief, changed later")) != std::string::npos && !all.ok(),
              "a changed brief is refused with both hashes");
    }

    // --- without a carrier the out-of-range row is refused
    {
        const fs::path dir = root / "plain";
        Json arm(JsonObject{{"schema", Json(kArmSchema)}, {"route", Json("mock")}, {"model", Json("m")}, {"mock", Json("mock.json")},
                            {"sheet", Json("funk-harness-used-001-200@1")}, {"sheet_sha256", Json(sheetSha)}});
        writeFile(dir / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"SONG \"x\"\n"}})");
        writeFile(dir / "arm.json", arm.dump(1));
        std::string code;
        auto c = cellsOf(dir / "arm.json", code);
        check(!c.ok() && code == "factory.pool", "without a carrier the out-of-range row is refused: " + code);
    }

    // --- refusals
    {
        std::string code;
        const std::string wrong(64, '0');
        check(armWith(carrierJson(entries), code, "funk-harness-used-001-200@1", "", &wrong).empty() && code == "factory.arm",
              "a carrier whose file hash differs from the pin is refused (factory.arm)");
        check(armWith(carrierJson(entries), code, "create-v1").empty() && code == "factory.arm", "a carrier on create-v1 is refused");
        auto refusedCells = [&](std::vector<Entry> es, const std::string& what, const std::function<void(Json&)>& edit = {}) {
            Json j = carrierJson(es);
            if (edit) edit(j);
            std::string c1, c2;
            const fs::path armFile = armWith(j, c1);
            if (armFile.empty()) return check(false, what + ": the arm was refused " + c1);
            auto c = cellsOf(armFile, c2);
            check(!c.ok() && c2 == "factory.sent_brief", what + ": " + c2);
        };
        auto e = entries;
        e[0].sha256 = wrong;
        refusedCells(e, "a brief file that does not hash to its sha256 is refused");
        e = entries;
        e[2].prompt = wrong;
        refusedCells(e, "a prompt that hashes differently is refused");
        e = entries;
        e.pop_back();
        refusedCells(e, "a missing entry is refused");
        e = entries;
        e.push_back({9, entries[0].file, entries[0].sha256, entries[0].prompt, 0});
        refusedCells(e, "an extra entry is refused");
        e = entries;
        e.push_back(entries[0]);
        refusedCells(e, "a duplicate number is refused");
        refusedCells(entries, "an unknown field is refused", [](Json& j) { j["note"] = Json("x"); });

        // a non-harness sheet: the continuity assembly refuses it
        auto legacy = mg::factory::findSheet("funk-chart2@1");
        if (legacy.ok()) {
            std::string c1, c2;
            const fs::path armFile = armWith(carrierJson(entries), c1, "funk-chart2@1", mg::factory::sheetHash(legacy.value()));
            auto c = armFile.empty() ? Result<std::vector<Cell>>::fail(c1, "") : cellsOf(armFile, c2);
            check(!c.ok() && (c2 == "factory.continuity_brief" || c1 == "factory.continuity_brief"), "a non-harness sheet is refused: " + c1 + c2);
        }
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_sent_brief_check: OK\n");
    return failures == 0 ? 0 : 1;
}
