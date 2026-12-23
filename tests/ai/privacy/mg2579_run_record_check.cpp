// MG-2579 (extends MG-589) Qt-free check: the routed run record names the server that received the brief (the profile's
// canonical origin) beside the requested instance id, and keeps the model id the answer returned as reported.
// Modes: "instance" (backlog.r8_306.ac01) and "returned" (backlog.r8_306.ac02). Scripted providers only; no network.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/orchestration/routing.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

const char* kInstance = "qwen/qwen3.8-27b:2";

// Oracle for ac01: the saved record names the receiving server and the requested instance, with no path or secret.
bool namesInstance(const mg::Json& j, const std::string& origin) {
    if (!j.contains("origin") || !j["origin"].isString()) return false;
    const std::string o = j["origin"].asString();
    if (o != origin) return false;
    if (o.find('@') != std::string::npos || o.find('?') != std::string::npos || o.find("sk-") != std::string::npos) return false;
    if (o.find('/', std::string("http://").size()) != std::string::npos) return false;  // no path
    return j["requestedModel"].asString() == kInstance;
}

// Oracle for ac02: the returned id is the reported one, never filled from the request.
bool keepsReturned(const mg::orch::DispatchRecord& r, const std::string& reported) {
    if (r.responseModel != reported) return false;
    if (reported.empty() && !r.responseModel.empty()) return false;
    return r.requestedModel == kInstance;
}

struct Fixture {
    mg::ai::ProviderProfileRegistry reg;
    mg::orch::RoutingTable table;
    mg::ai::ProviderProfile a, b;
};

mg::ai::StructuredRequest request() {
    mg::ai::StructuredRequest req;
    req.turns = {{"user", "x", {}, {}}};
    req.maxTokens = 8;
    return req;
}

mg::ai::StructuredResponse answer(const std::string& model) {
    mg::ai::StructuredResponse s;
    s.ok = true;
    s.text = "ok";
    s.model = model;
    return s;
}

bool setUp(Fixture& f) {
    using namespace mg::ai;
    auto a = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", kInstance, ProfileCapabilities{});
    auto b = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1235/v1", kInstance, ProfileCapabilities{});
    if (!a.ok() || !b.ok()) return false;
    f.a = a.value();
    f.b = b.value();
    return f.reg.add(f.a).ok() && f.reg.add(f.b).ok() &&
           f.table.setRole("percussion_specialist", mg::orch::RouteTarget::profile(f.a.id)).ok() &&
           f.table.setRole("bass_specialist", mg::orch::RouteTarget::profile(f.b.id)).ok();
}

int runInstance() {
    using namespace mg::ai;
    using namespace mg::orch;
    Fixture f;
    check(setUp(f), "fixture");
    if (failures) return 1;
    ScriptedModelProvider pa("mock-a", localCompatibleCapabilities(false), {answer("qwen/qwen3.8-27b")});
    ScriptedModelProvider pb("mock-b", localCompatibleCapabilities(false), {answer("qwen/qwen3.8-27b")});
    RoutedDispatcher d(
        f.table, f.reg, [](const ProviderProfile&) { return ProfileAvailability{true, {}}; },
        [&](const ProviderProfile& p) -> ModelProvider* { return p.id == f.a.id ? &pa : p.id == f.b.id ? &pb : nullptr; });
    const auto ra = d.dispatch("percussion_specialist", "verse.drums", request());
    const auto rb = d.dispatch("bass_specialist", "verse.bass", request());
    check(ra.record.sent && rb.record.sent, "both sent to their scripted provider");
    check(ra.record.origin == "http://127.0.0.1:1234" && rb.record.origin == "http://127.0.0.1:1235", "record names the server");
    const mg::Json ja = dispatchRecordToJson(ra.record), jb = dispatchRecordToJson(rb.record);
    check(namesInstance(ja, "http://127.0.0.1:1234"), "saved record names server 1234 and the instance");
    check(namesInstance(jb, "http://127.0.0.1:1235"), "saved record names server 1235 and the instance");
    check(ja["origin"].asString() != jb["origin"].asString(), "two servers with the same instance id are told apart");
    check(ja["profileId"].asString() == f.a.id && ja["kind"].asString() == providerKindName(ProviderKind::LocalCompatible),
          "existing keys unchanged");

    // Refused routes: offline names no server; a missing profile names none either.
    const auto off = d.dispatch("melody_specialist", "verse.melody", request());
    check(off.record.offline && off.record.origin.empty() && dispatchRecordToJson(off.record)["origin"].asString().empty(),
          "offline route names no server");
    RoutingTable missingTable;
    check(missingTable.setRole("percussion_specialist", RouteTarget::profile("pp_0000000000000000")).ok(), "missing route");
    RoutedDispatcher dm(
        missingTable, f.reg, [](const ProviderProfile&) { return ProfileAvailability{true, {}}; },
        [](const ProviderProfile&) -> ModelProvider* { return nullptr; });
    const auto miss = dm.dispatch("percussion_specialist", "verse.drums", request());
    check(!miss.record.sent && miss.record.failureCode == "routing.profile_missing" && miss.record.origin.empty(),
          "missing profile names no server");

    // Planted fault: the MG-589 record form (no server named) must fail the oracle.
    mg::Json planted = ja;
    planted.mutObject().erase("origin");
    const bool caught = !namesInstance(planted, "http://127.0.0.1:1234");
    check(caught, "planted record without the server is caught");
    std::printf("planted fault (record without origin): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2579_run_record_check instance: OK\n");
    return 0;
}

int runReturned() {
    using namespace mg::ai;
    using namespace mg::orch;
    Fixture f;
    check(setUp(f), "fixture");
    if (failures) return 1;
    ScriptedModelProvider pa("mock-a", localCompatibleCapabilities(false), {answer("qwen/qwen3.8-27b")});
    ScriptedModelProvider pb("mock-b", localCompatibleCapabilities(false), {answer("")});
    RoutedDispatcher d(
        f.table, f.reg, [](const ProviderProfile&) { return ProfileAvailability{true, {}}; },
        [&](const ProviderProfile& p) -> ModelProvider* { return p.id == f.a.id ? &pa : p.id == f.b.id ? &pb : nullptr; });
    const auto ra = d.dispatch("percussion_specialist", "verse.drums", request());
    const auto rb = d.dispatch("bass_specialist", "verse.bass", request());
    check(keepsReturned(ra.record, "qwen/qwen3.8-27b"), "a differing returned id is kept as reported");
    check(keepsReturned(rb.record, ""), "an answer naming no model leaves the returned id empty");
    check(dispatchRecordToJson(ra.record)["responseModel"].asString() == "qwen/qwen3.8-27b" &&
              dispatchRecordToJson(rb.record)["responseModel"].asString().empty(),
          "saved record keeps the returned id");

    // Planted fault: a record whose returned id is copied from the request must fail the oracle.
    DispatchRecord planted = rb.record;
    planted.responseModel = planted.requestedModel;
    const bool caught = !keepsReturned(planted, "");
    check(caught, "planted copy of the requested id is caught");
    std::printf("planted fault (returned id copied from the request): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2579_run_record_check returned: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2579_run_record_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "instance") return runInstance();
    if (mode == "returned") return runReturned();
    std::printf("usage: mg2579_run_record_check instance|returned\n");
    return 2;
}
