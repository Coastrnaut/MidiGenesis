// MG-3798 (R8-347), Qt-free. Two parts, chosen by the first argument:
// outputs: the five real writers of call records (session audit, table of calls, factory cell record, factory run record,
//   direct call record) get planted answers of "served-x" while "pinned-a" was asked for; one check reads them all.
// drafts: two drafts of two pinned models stay apart in the comparison, also when one model answered both.
// Planted providers only: nothing is contacted and no program is started.
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/model_names.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/compare_metrics.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/variant_jobs.h"
#include "session_mode_fixture.h"

namespace {
namespace fs = std::filesystem;
namespace af = mg::ai::factory;
using namespace mg;

int failures = 0;
#define CHECK(c)                                                    \
    do {                                                            \
        if (!(c)) {                                                 \
            std::printf("FAIL line %d: %s\n", __LINE__, #c);        \
            ++failures;                                             \
        }                                                           \
    } while (0)

const char* kPinned = "pinned-a";
const char* kServed = "served-x";
const char* kKey = "sk-ant-fake-not-real-0000";  // planted; must be in no output
const char* kPrompt = "PLANTED-PROMPT-TEXT";

std::string readFile(const fs::path& p) {
    std::ifstream i(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(i), {});
}
void writeFile(const fs::path& p, const std::string& s) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << s;
}
Json lastLine(const std::string& text) {
    const auto end = text.find_last_not_of('\n');
    const auto start = text.rfind('\n', end);
    return Json::parse(text.substr(start == std::string::npos ? 0 : start + 1, end - (start == std::string::npos ? 0 : start + 1) + 1)).value();
}

ai::StructuredResponse answer(const std::string& served) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = "SONG \"1\"\nEND OF SONG\n";
    r.model = served;
    r.providerName = "planted";
    r.isMock = true;
    r.stopReason = ai::StopReason::EndTurn;
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 5;
    return r;
}

struct Planted : ai::ModelProvider {
    std::string served = kServed;
    std::string name() const override { return "planted"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::Claude;
        c.systemPrompt = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override { return answer(served); }
};

ai::SessionAudit auditOf(const std::vector<std::string>& pins, const std::string& served) {
    ai::SessionAudit audit;
    audit.modelSelection.selection = ai::SelectionReason::Pinned;
    Planted inner;
    inner.served = served;
    ai::RecordingProvider rec(inner, audit, false, ai::PrivacyPolicy{});
    for (const auto& pin : pins) {
        audit.modelSelection.model = audit.modelSelection.pinnedModel = pin;
        audit.pinStop.reset();  // MG-1329: another pin is another run; an answer from another model stops only its own
        ai::StructuredRequest q;
        q.model = pin;
        q.system = std::string(kPrompt) + " " + kKey;
        q.maxTokens = 64;
        q.turns = {{"user", kPrompt}};
        (void)rec.send(q);
    }
    return audit;
}

struct PlantedRoute : af::Route {
    struct Sender : af::RouteSender {
        af::SendOutcome send(const ai::StructuredRequest&, const fs::path&) override {
            af::SendOutcome o;
            o.response = answer(kServed);
            return o;
        }
    };
    std::string name() const override { return "mock"; }
    bool isMock() const override { return false; }
    bool usesSubscriptionGuard() const override { return false; }
    Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
    std::unique_ptr<af::RouteSender> makeSender() override { return std::make_unique<Sender>(); }
};

void outputs(const fs::path& root) {
    std::vector<std::pair<std::string, Json>> all;

    const auto audit = auditOf({kPinned}, kServed);
    const Json auditJson = ai::auditToJson(audit);
    all.emplace_back("session audit", auditJson);
    CHECK(auditJson["records"].asArray()[0]["model"].asString() == kServed && auditJson["records"].asArray()[0]["pinned_model"].asString() == kPinned);

    const auto table = ai::exportAudit(audit, ai::PriceTable{});
    const Json tableJson(JsonObject{{"calls", table.calls}, {"summary", table.summary}});
    all.emplace_back("table of calls", tableJson);
    CHECK(table.calls.asArray()[0]["model"].asString() == kServed && table.calls.asArray()[0]["pinned_model"].asString() == kPinned);
    CHECK(table.summary.asArray()[0]["configuration"]["pinned_model"].asString() == kPinned);

    writeFile(root / "arm" / "mock.json", R"({"schema":"mg.factory.mock/1","default":{"text":"x"}})");
    const auto arm = af::parseArm(Json(JsonObject{{"schema", Json(af::kArmSchema)}, {"route", Json("mock")}, {"model", Json(kPinned)}, {"mock", Json("mock.json")}}),
                                  root / "arm").value();
    af::RunOptions o;
    o.runDir = root / "run";
    o.jobs = 1;
    o.purpose = "smoke";
    o.clock = [] { return std::int64_t{1800000000}; };
    const auto ran = af::runFactory(arm, {af::Cell{1, "One", kPrompt, 101}}, sha256Hex("pool"),
                                    [](const af::Arm&, const fs::path&) -> Result<std::unique_ptr<af::Route>> { return std::unique_ptr<af::Route>(new PlantedRoute); }, o);
    CHECK(ran.ok() && ran.value().exitCode == 0);
    const fs::path attempt = root / "run" / "cells" / "001" / "attempt-1";
    const Json cell = Json::parse(readFile(attempt / "record.json")).value();
    all.emplace_back("factory cell record", cell);
    CHECK(cell["model_served"].asString() == kServed && cell["model_pinned"].asString() == kPinned);

    Json head = Json::object();
    head["schema"] = "mg.factory.song/2";
    head["arm"] = Json(JsonObject{{"model", Json(kPinned)}});
    head["mock"] = false;
    head["cell"] = 1;
    const auto result = factory::resultFromAttempt(head, cell, {{"reply.txt", cell["reply_sha256"].asString()}}, "");
    CHECK(result.ok());
    if (result.ok()) all.emplace_back("factory run record", result.value());

    ai::apiroute::Options api;
    api.model = kPinned;
    api.keyLabel = "studio";
    api.capMicros = 5'000'000;
    api.maxOutputTokens = 100;
    api.folder = root / "api";
    ai::ModelPrice price;
    price.model = kPinned;
    price.inputPerMTok = 10.0;
    price.outputPerMTok = 50.0;
    (void)api.prices.set(price);
    auto route = ai::apiroute::ApiVerbRoute::create(std::make_shared<Planted>(), api);
    CHECK(route.ok() && route.value()->grantConsent("p").ok() && route.value()->send("p", kPrompt, ai::SongContent::noSong()).ok);
    const std::string calls = readFile(root / "api" / "projects" / ai::apiroute::projectKey("p") / "calls.jsonl");
    all.emplace_back("direct call record", lastLine(calls));
    CHECK(all.back().second["model_served"].asString() == kServed && all.back().second["model_pinned"].asString() == kPinned);

    CHECK(all.size() == 5);
    for (const auto& [name, json] : all) {
        const auto found = ai::modelNameFindings(name, json);
        for (const auto& f : found) std::printf("  %s: %s lacks the %s model\n", f.output.c_str(), f.place.c_str(), f.missing.c_str());
        CHECK(found.empty());
        CHECK(json.dump().find(kKey) == std::string::npos && json.dump().find(kPrompt) == std::string::npos);
        CHECK(json.dump().find(kServed) != std::string::npos && json.dump().find(kPinned) != std::string::npos);
    }

    // Planted faults: one missing name each, exactly one finding each.
    Json noServed = auditJson, noPinned = auditJson;
    noServed["records"].mutArray()[0].mutObject().erase("model");
    noPinned["records"].mutArray()[0].mutObject().erase("pinned_model");
    CHECK((ai::modelNameFindings("planted", noServed) == std::vector<ai::ModelNameFinding>{{"planted", "records[0]", "served"}}));
    CHECK((ai::modelNameFindings("planted", noPinned) == std::vector<ai::ModelNameFinding>{{"planted", "records[0]", "pinned"}}));

    // An accepted answer without a model name is marked, in the audit and in the table; nothing else is.
    const auto silent = auditOf({kPinned}, "");
    const Json silentJson = ai::auditToJson(silent);
    CHECK(silentJson["records"].asArray()[0]["model_reported"].isBool() && !silentJson["records"].asArray()[0]["model_reported"].asBool(true));
    CHECK(!ai::exportAudit(silent, {}).calls.asArray()[0]["model_reported"].asBool(true));
    CHECK(!auditJson["records"].asArray()[0].contains("model_reported") && !table.calls.asArray()[0].contains("model_reported"));
    const auto back = ai::auditFromJson(silentJson);
    CHECK(back.ok() && back.value().records[0].modelReported == false);

    // An audit written before the field reads as reported.
    const auto old = ai::auditFromJson(auditJson);
    CHECK(old.ok() && old.value().records[0].modelReported);

    // Two pinned models are two configurations, also when one model answered both.
    CHECK(ai::exportAudit(auditOf({kPinned, "pinned-b"}, kServed), {}).summary.asArray().size() == 2);
}

// One stored draft of `pinned`, answered by `served`; the provenance is planted as a real provider's, so that the text
// names the models (a mock draft reads "scripted test result").
std::string draft(ws::WorkspaceService& song, orch::VariantJobService& jobs, const ws::TaskId& task, const std::string& pinned, const std::string& served) {
    orch::VariantJobSpec s;
    s.task = task;
    s.count = 1;
    s.baseSeed = pinned.back();  // another note for each draft
    s.tracks = {"Bass"};
    s.engine = "claude";
    s.providerProfile = "pp_0011223344556677";
    s.model = pinned;
    s.tokensPerVariant = 100;
    s.limits.maxRequests = 1;
    auto job = jobs.request(s, orch::TaskActor::user());
    if (!job.ok()) return job.error().code;
    auto done = jobs.run(job->id, [&](const orch::VariantWork& w) -> Result<orch::VariantProduct> {
        orch::NotePatch p;
        const int bar = w.scope.wholeSong ? 1 : w.scope.fromBar;
        p.add = {orch::NoteAdd{"Bass", 40 + static_cast<int>(w.seed % 12), (bar - 1) * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        orch::VariantProduct out;
        out.roleResult = orch::roleResultDocument("planted", {}, p);
        out.requests = 1;
        out.servedModel = served;
        return out;
    }, orch::TaskActor::user());
    if (!done.ok()) return done.error().code;
    const auto& row = done->rows[0];
    (void)song;
    return row.result && row.result->outcome == orch::VariantOutcome::Stored ? row.result->candidate : "not stored: " + (row.result ? row.result->code : "");
}

void drafts() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "drafts", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    orch::SessionService sessions(store, ids, mgtest::StepClock{});
    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    orch::VariantJobService jobs(song, sessions, ids, mgtest::StepClock{});
    const auto task = mgtest::taskId(sessions, sid, "bass@s01");

    auto compare = [&](const std::string& a, const std::string& b) {
        orch::CompareMetricsRequest req;
        req.candidates = {a, b};
        auto r = orch::compareCandidateMetrics(song, req);
        if (!r.ok()) std::printf("  compare: %s %s | %s | %s\n", r.error().code.c_str(), r.error().message.c_str(), a.c_str(), b.c_str());
        CHECK(r.ok());
        return r.ok() ? std::optional(r.value()) : std::nullopt;
    };
    // Each answered by its own model.
    if (auto c = compare(draft(song, jobs, task, "model-a", "model-a"), draft(song, jobs, task, "model-b", "model-b"))) {
        CHECK(c->columns[1].model == "model-a" && c->columns[2].model == "model-b");
        CHECK(c->columns[1].servedModel.empty() && c->columns[2].servedModel.empty());
        CHECK(!c->toJson()["columns"].asArray()[1].contains("servedModel"));
        CHECK(c->text().find(" model-a") != std::string::npos && c->text().find(" model-b") != std::string::npos);
        CHECK(c->text().find("pinned") == std::string::npos);
    }
    // Both answered by one other model: still two provenances.
    const std::string d1 = draft(song, jobs, task, "model-c", kServed), d2 = draft(song, jobs, task, "model-d", kServed);
    if (auto c = compare(d1, d2)) {
        CHECK(c->text().find("served-x, pinned model-c") != std::string::npos && c->text().find("served-x, pinned model-d") != std::string::npos);
        const Json j = c->toJson();
        CHECK(j["columns"].asArray()[1]["model"].asString() == "model-c" && j["columns"].asArray()[1]["servedModel"].asString() == kServed);
        CHECK(j["columns"].asArray()[2]["model"].asString() == "model-d" && j["columns"].asArray()[2]["servedModel"].asString() == kServed);
    }
    const auto loaded = orch::loadCandidate(song, d1);
    CHECK(loaded.ok() && loaded.value().record.provenance.servedModel == kServed);
    // No name reported, and a draft from before the field: the pinned name only.
    const auto quiet = orch::loadCandidate(song, draft(song, jobs, task, "model-e", ""));
    CHECK(quiet.ok() && quiet.value().record.provenance.servedModel.empty() && quiet.value().record.provenance.model == "model-e");
    CHECK(ai::modelNamesText("", "model-e") == "model-e" && ai::modelNamesText("model-e", "model-e") == "model-e");
}

}  // namespace

MG_TEST_MAIN_ARGS(model_names_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    if (part == "outputs") {
        const fs::path root = fs::temp_directory_path() / ("mg_model_names_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        outputs(root);
        std::error_code ec;
        fs::remove_all(root, ec);
    } else if (part == "drafts") {
        drafts();
    } else {
        std::printf("usage: model_names_check outputs|drafts\n");
        return 2;
    }
    if (failures == 0) std::printf("model_names_check %s: OK\n", part.c_str());
    return failures == 0 ? 0 : 1;
}
