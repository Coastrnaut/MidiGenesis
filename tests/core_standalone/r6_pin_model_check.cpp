// MG-657 (R6-044) Qt-free check core.r6_pin_model: runs are tied to a model version. A pinned connect selects exactly the
// pinned id even when a newer Opus is listed, every call of the run uses it, and every session audit record carries the
// selection reason, pinned id, pin_held and the capability-probe result (not_probed); a call with another model is refused
// before the provider sees it and a served model that differs is detectable from the record alone. An unpinned connect
// announces "model not pinned; using <id>" before any call and records selection newest. The model-selection run-record
// fragment round-trips, and older audits without the fields still read. MOCK only: a scripted models port over fixture
// model lists (tests/r6/pin_model) and a counting mock provider; no network, no real key (the key contains "fake"), 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"

namespace {
using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const std::string kFakeKey = "sk-ant-api03-fake-pin-model-check-00000000";
const std::string kOld = "claude-opus-fixture-a";    // older Opus: the pin
const std::string kNew = "claude-opus-fixture-b";    // newest Opus of models.json
const std::string kNewer = "claude-opus-fixture-c";  // appears only in models_newer.json

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    if (!in) {
        std::printf("FAIL cannot read %s\n", p.string().c_str());
        ++failures;
    }
    return ss.str();
}

struct MockModels : ClaudeModelsPort {  // scripted MOCK transport: serves one fixture page
    std::string body;
    int fetches = 0;
    ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++fetches;
        return {ProviderFailure{}, body};
    }
    bool isMock() const override { return true; }
};

struct MemoryCommit : ClaudeConnectCommitPort {
    std::string pin;
    std::vector<std::string> extraNotices;
    Status storeKey(const std::string&) override { return okStatus(); }
    Status recordConsent(const ListedClaudeModel&) override { return okStatus(); }
    Status applyProfile(const ListedClaudeModel&) override { return okStatus(); }
    mg::Status rollback() override { return mg::okStatus(); }
    std::vector<std::string> notices() const override { return extraNotices; }
    std::string pinnedModel() const override { return pin; }
};

// Counting MOCK provider: records the model of every request it receives; serves `served` (empty = the requested id).
struct CountingProvider : ModelProvider {
    std::vector<std::string> models;
    std::string served;
    bool silent = false;  // MG-1331: the answer names no model
    std::vector<ToolCall> calls;  // MG-5293: with any, the answer is only these
    std::string name() const override { return "mock:pin-check"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = ProviderKind::Mock;
        c.structuredOutput = true;
        c.systemPrompt = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        models.push_back(req.model);
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        if (!calls.empty()) {
            r.text.clear();
            r.toolCalls = calls;
        }
        r.model = silent ? std::string() : served.empty() ? req.model : served;
        r.providerName = name();
        r.isMock = true;
        return r;
    }
    void cancel() override {}
};

StructuredRequest request(const std::string& model) {
    StructuredRequest r;
    r.model = model;
    r.system = "pin check";
    r.maxTokens = 64;
    return r;
}

ConnectResult connectWith(const std::string& body, const std::string& pin, bool acceptAlternative = false) {
    MockModels models;
    models.body = body;
    MemoryCommit commit;
    commit.pin = pin;
    commit.extraNotices = {"parameter notice"};
    ClaudeConnector c(models, commit);
    c.setPinnedModel(commit.pinnedModel());
    std::atomic<bool> cancel{false};
    return c.connect(kFakeKey, true, cancel, acceptAlternative);
}

std::set<std::string> keys(const Json& o) {
    std::set<std::string> k;
    for (const auto& kv : o.asObject()) k.insert(kv.first);
    return k;
}

bool mentions(const ConnectResult& r, const std::string& id) {
    if (r.statusText.find(id) != std::string::npos || r.announcement.find(id) != std::string::npos) return true;
    for (const auto& n : r.notices)
        if (n.find(id) != std::string::npos) return true;
    return false;
}

// ---- MG-1331: only an answer that names the pin says "held" ----
struct Told {  // what the record of one pinned call says
    std::size_t recordsBefore = 0;
    std::string status;
    bool pinHeld = false, modelReported = true;
};
using Rule = std::function<void(AuditRecord&)>;  // a planted build changes the record afterwards; {} = the product

// One call under a pin: the answer names `served` ("" = the pin), or no model when `silent`.
Told toldBy(const ModelSelectionRecord& pin, const std::string& served, bool silent, const Rule& planted = {}, const std::string& asked = kOld) {
    CountingProvider inner;
    inner.served = served;
    inner.silent = silent;
    SessionAudit audit;
    audit.modelSelection = pin;
    RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
    Told t;
    t.recordsBefore = audit.records.size();
    (void)rec.send(request(asked));
    if (planted) planted(audit.records.at(0));
    const auto& r = audit.records.at(0);
    t.status = std::string(pinStatus(r));
    t.pinHeld = r.pinHeld;
    t.modelReported = r.modelReported;
    return t;
}

int pinCertifiedOnlyByMatchingReply(const std::string& models) {
    const auto pinned = connectWith(models, kOld);
    check(pinned.connected && pinned.model.id == kOld, "cap0045 the connect finds the pin in a list of several models");

    const Told right = toldBy(pinned.selection, "", false);
    check(right.recordsBefore == 0, "cap0045 the connect alone certifies nothing: no record before the first answer");
    check(right.pinHeld && right.modelReported && right.status == "held", "cap0045 an answer naming the pin: held");
    const Told other = toldBy(pinned.selection, kNew, false);
    check(!other.pinHeld && other.modelReported && other.status == "not held", "cap0045 an answer naming the other listed model: not held");
    const Told silent = toldBy(pinned.selection, "", true);
    check(!silent.pinHeld && !silent.modelReported && silent.status == "not reported", "cap0045 an answer without a model name: not reported");
    // MG-4969: Compose names no model in its request; the connection's own model is the pin, and the record says the same as above.
    const Told unnamed = toldBy(pinned.selection, kOld, false, {}, "");
    check(unnamed.pinHeld && unnamed.modelReported && unnamed.status == "held", "MG-4969 a request without a model, answered by the pin: held, not " + unnamed.status);
    check(toldBy(pinned.selection, kNew, false, {}, "").status == "not held", "MG-4969 a request without a model, answered by another one: not held");
    check(toldBy(pinned.selection, "", true, {}, "").status == "not reported", "MG-4969 a request without a model, no name in the answer: not reported");

    // Planted builds: any listed model counts as the pin; a missing name counts as the pin (what the product did before).
    check(toldBy(pinned.selection, kNew, false, [](AuditRecord& r) { r.pinHeld = true; }).pinHeld != other.pinHeld, "planted P2: refused");
    check(toldBy(pinned.selection, "", true, [](AuditRecord& r) { r.pinHeld = true; }).status != silent.status, "planted P3: refused");

    // No answer at all, a refused request for another model, and a run without a pin.
    AuditRecord failed;
    failed.pinnedModel = failed.model = kOld;
    failed.failureCode = "net.timeout";
    check(pinStatus(failed) == "not reported", "cap0045 a failed call never reads as held");
    AuditRecord refused = failed;
    refused.pinHeld = false;
    refused.model = kNew;
    check(pinStatus(refused) == "not held", "cap0045 a request for another model: not held");
    check(pinStatus(AuditRecord{}).empty(), "cap0045 no pin, no word");

    // A record already written keeps its bytes and is not turned into proof.
    SessionAudit old;
    AuditRecord written;
    written.selection = "pinned";
    written.pinnedModel = written.model = kOld;
    written.modelReported = false;
    old.records.push_back(written);
    const Json before = auditToJson(old);
    auto back = auditFromJson(before);
    check(back.ok() && back.value().records.at(0).pinHeld && pinStatus(back.value().records.at(0)) == "not proven", "cap0045 an old false certificate reads as not proven");
    check(back.ok() && auditToJson(back.value()) == before, "cap0045 an old record is stored back unchanged");
    const auto exported = exportAudit(old, PriceTable{}).calls.asArray();
    check(exported.at(0)["pin_held"].asBool(false) && exported.at(0)["pin_status"].asString() == "not proven", "cap0045 the export shows the word beside the stored value");

    if (failures == 0) std::printf("r6_pin_model_check: OK cap0045_ac01\n");
    return failures == 0 ? 0 : 1;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_pin_model_check, int argc, char** argv) {
    if (argc == 3 && std::string(argv[2]) == "cap0045_ac01") return pinCertifiedOnlyByMatchingReply(readText(fs::path(argv[1]) / "models.json"));
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_pin_model_check <tests/r6/pin_model>\n");
        return 2;
    }
    const fs::path dir(argv[1]);
    const std::string models = readText(dir / "models.json");
    const std::string modelsNewer = readText(dir / "models_newer.json");
    const std::string modelsNoOpus = readText(dir / "models_no_opus.json");
    check(capabilityProbeResult() == "not_probed" && std::string(kCapabilityProbeNotProbed) == "not_probed", "capability probe is not_probed");

    // ---- US1.1 pinned run: the pinned id for every call and in every record, while a newer Opus is listed ----
    const auto pinned = connectWith(models, kOld);
    check(pinned.connected && pinned.pinned && pinned.model.id == kOld, "US1.1 pinned connect selects the pinned (older) Opus");
    check(pinned.selection.selection == SelectionReason::Pinned && pinned.selection.model == kOld && pinned.selection.pinnedModel == kOld,
          "US1.1 selection record: pinned, model and pinned_model = pin");
    check(pinned.selection.capabilityProbe == "not_probed", "US1.1 selection record: capability_probe not_probed");
    check(pinned.announcement.empty(), "US1.1 a pinned connect carries no not-pinned announcement");
    {
        CountingProvider inner;
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        for (int i = 0; i < 3; ++i) check(rec.send(request(pinned.model.id)).ok, "US1.1 call ok");
        check(inner.models.size() == 3 && inner.models == std::vector<std::string>(3, kOld), "US1.1 3/3 calls sent with the pinned id");
        check(audit.records.size() == 3, "US1.1 3 audit records");
        const Json j = auditToJson(audit);
        for (const auto& r : j["records"].asArray()) {
            check(r["selection"].asString() == "pinned", "US1.1 record selection pinned");
            check(r["pinned_model"].asString() == kOld, "US1.1 record pinned_model");
            check(r["model"].asString() == kOld, "US1.1 record model");
            check(r["pin_held"].asBool(false) == true, "US1.1 record pin_held true");
            check(r["capability_probe"].asString() == "not_probed", "US1.1 record capability_probe");
            check(!r.contains("requested_model"), "US1.1 no requested_model when the pin held");
        }
        check(j["model_selection"]["selection"].asString() == "pinned", "US1.1 audit top-level model_selection");
        check(j.dump().find("fake") == std::string::npos, "US1.1 no key material in the audit");
    }

    // ---- US1.2 a newer model appears: the pin still holds, the newer id is never selected ----
    const auto again = connectWith(modelsNewer, kOld);
    check(again.connected && again.model.id == kOld && again.selection.selection == SelectionReason::Pinned, "US1.2 pin holds with a newer Opus listed");
    check(again.announcement.empty() && !mentions(again, kNewer) && again.selection.model != kNewer, "US1.2 the newer model is named nowhere as selected");
    const auto unpinnedNewer = connectWith(modelsNewer, "");
    check(unpinnedNewer.model.id == kNewer, "US1.2 control: without a pin the newer Opus would be chosen");

    // ---- US1.3 negative: a call with another model in a pinned run is refused before the provider ----
    {
        CountingProvider inner;
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        const auto r = rec.send(request(kNewer));
        check(!r.ok && r.failure.code == "connect.pinned_unavailable", "US1.3 wrong-model call refused with connect.pinned_unavailable");
        check(r.failure.kind == FailureKind::PolicyRefused && !r.failure.retryable, "US1.3 refusal is policy_refused, not retryable");
        check(inner.models.empty(), "US1.3 the provider received 0 requests");
        check(audit.records.size() == 1, "US1.3 the refusal is recorded");
        if (!audit.records.empty()) {
            const auto& a = audit.records[0];
            check(!a.pinHeld && a.model == kNewer && a.requestedModel == kOld, "US1.3 record pin_held false, model = sent id, requested_model = pin");
            check(a.failureCode == "connect.pinned_unavailable" && a.selection == "pinned", "US1.3 record failure code and selection");
        }
    }
    // MG-4969: Compose names no model: the connection's own is the pin, so the request is sent as it is.
    {
        CountingProvider inner;
        inner.served = kOld;
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        check(rec.send(request("")).ok && inner.models == std::vector<std::string>{""}, "MG-4969 a request without a model name is sent by the pinned connection");
    }

    // ---- US1.4 negative: the provider serves another model id ----
    {
        CountingProvider inner;
        inner.served = kNewer;
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        rec.send(request(kOld));
        check(inner.models.size() == 1 && inner.models[0] == kOld, "US1.4 the request carried the pin");
        check(audit.records.size() == 1 && !audit.records[0].pinHeld && audit.records[0].model == kNewer && audit.records[0].requestedModel == kOld,
              "US1.4 served id differs: pin_held false, model = served, requested_model = pin");
        check(auditToJson(audit)["records"].asArray()[0]["pin_held"].asBool(true) == false, "US1.4 pin_held false in JSON");
    }

    // ---- MG-1329: only an answer that names the pin is kept, and a refusal stops the run ----
    for (const bool silent : {false, true}) {
        const std::string code = silent ? kPinNotReportedCode : kPinMismatchCode;
        CountingProvider inner;
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        const auto kept = rec.send(request(kOld));
        check(kept.ok && kept.text == "{}", "MG-1329 an answer naming the pin is kept: " + code);
        inner.silent = silent;
        inner.served = kNewer;
        const auto refused = rec.send(request(kOld));
        check(!refused.ok && refused.failure.code == code && !refused.failure.retryable && refused.failure.kind == FailureKind::PolicyRefused, "MG-1329 refused with " + code);
        check(refused.text.empty() && refused.toolCalls.empty() && refused.contentBlocks.empty(), "MG-1329 nothing of the answer is used: " + code);
        check(refused.refusedText == "{}" && answeredByOtherModel(refused) && !failedBeforeSending(refused.failure), "MG-4969 its text is handed on, and it counts as sent: " + code);
        check(refused.failure.message.find(kOld) != std::string::npos && (silent || refused.failure.message.find(kNewer) != std::string::npos), "MG-1329 the refusal names the models: " + code);
        inner.silent = false;
        inner.served.clear();
        const auto stopped = rec.send(request(kOld));
        check(!stopped.ok && stopped.failure.code == code && !stopped.failure.retryable && inner.models.size() == 2, "MG-1329 a later send is refused before the provider: " + code);
        check(stopped.refusedText.empty() && !answeredByOtherModel(stopped) && failedBeforeSending(stopped.failure), "MG-4969 a later refusal is no answer: " + code);
        check(audit.records.size() == 3 && pinStatus(audit.records[0]) == "held" && pinStatus(audit.records[1]) == (silent ? "not reported" : "not held") &&
                  pinStatus(audit.records[2]) == "not reported" && !audit.records[2].pinHeld,
              "MG-1329 the three records: " + code);
        audit.pinStop->store(PinStopReason::None);  // the person connected again
        check(rec.send(request(kOld)).ok && inner.models.size() == 3, "MG-1329 after a new connect the run goes on: " + code);
    }
    {  // MG-5293 FR-007a: another model's answer that is only a tool call is handed on too
        CountingProvider inner;
        inner.served = kNewer;
        inner.calls = {{"t1", "set_tempo", Json::parse(R"({"bpm":90})").value()}};
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        const auto refused = rec.send(request(kOld));
        check(!refused.ok && refused.toolCalls.empty() && answeredByOtherModel(refused), "MG-5293 another model's tool call isn't used");
        check(refused.refusedText == "set_tempo\n{\"bpm\":90}", "MG-5293 its words are handed on: " + refused.refusedText);
    }
    {  // without a pin an answer from another model or without a name is kept as before
        CountingProvider inner;
        inner.served = kNewer;
        SessionAudit audit;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        check(rec.send(request(kOld)).ok, "MG-1329 unpinned: another served model is kept");
        inner.silent = true;
        check(rec.send(request(kOld)).ok && !audit.pinStop, "MG-1329 unpinned: a missing model name is kept");
    }

    // ---- US1.5 unavailable or retired pin: no other model is chosen ----
    for (const std::string& pin : {std::string("claude-opus-not-listed"), std::string("claude-opus-fixture-retired")}) {
        const auto r = connectWith(models, pin);
        check(!r.connected && r.error.code == "connect.pinned_unavailable", "US1.5 unavailable pin refused: " + pin);
        check(r.model.id.empty() && r.selection.model.empty(), "US1.5 no other model chosen: " + pin);
    }

    // ---- US2.1 unpinned: announcement before any call ----
    const auto unpinned = connectWith(models, "");
    check(unpinned.connected && !unpinned.pinned && unpinned.model.id == kNew, "US2.1 unpinned connect selects the newest Opus");
    check(unpinned.announcement == "model not pinned; using " + kNew, "US2.1 exact announcement text");
    check(unpinnedAnnouncement(kNew) == unpinned.announcement, "US2.1 announcement helper");
    check(!unpinned.notices.empty() && unpinned.notices[0] == unpinned.announcement, "US2.1 announcement is the first notice");
    check(unpinned.notices.size() == 2 && unpinned.notices[1] == "parameter notice", "US2.1 the commit port's notices follow");
    check(unpinned.selection.selection == SelectionReason::Newest && unpinned.selection.pinnedModel.empty() &&
              unpinned.selection.announcement == unpinned.announcement,
          "US2.1 selection record newest with the announcement");

    // ---- US2.2 unpinned calls record selection newest ----
    {
        CountingProvider inner;
        SessionAudit audit;
        audit.modelSelection = unpinned.selection;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        check(inner.models.empty(), "US2.2 no call before the announcement");
        rec.send(request(unpinned.model.id));
        rec.send(request(unpinned.model.id));
        const Json auditJson = auditToJson(audit);  // named: the loop refers into it
        for (const auto& r : auditJson["records"].asArray()) {
            check(r["selection"].asString() == "newest" && r["pinned_model"].asString().empty() && r["model"].asString() == kNew,
                  "US2.2 record selection newest, empty pinned_model, newest model");
            check(r["pin_held"].asBool(false) && r["capability_probe"].asString() == "not_probed", "US2.2 record pin_held true, not_probed");
        }
        check(audit.records.size() == 2, "US2.2 2 records");
    }

    // ---- US2.3 no Opus, best available accepted ----
    const auto alt = connectWith(modelsNoOpus, "", true);
    check(alt.connected && alt.selection.selection == SelectionReason::BestAvailable, "US2.3 best_available selection");
    check(alt.announcement == "model not pinned; using claude-sonnet-fixture", "US2.3 announcement names the best available model");

    // ---- US3.1 run-record fragment round trip ----
    const std::set<std::string> fragmentKeys = {"selection", "model", "pinned_model", "reason", "announcement", "capability_probe"};
    for (const auto* rec : {&pinned.selection, &unpinned.selection, &alt.selection}) {
        const Json j = selectionRecordToJson(*rec);
        check(keys(j) == fragmentKeys, "US3.1 fragment has exactly six keys");
        auto back = selectionRecordFromJson(j);
        check(back.ok(), "US3.1 fragment reads back");
        if (back.ok()) {
            const auto& b = back.value();
            check(b.selection == rec->selection && b.model == rec->model && b.pinnedModel == rec->pinnedModel && b.reason == rec->reason &&
                      b.announcement == rec->announcement && b.capabilityProbe == rec->capabilityProbe,
                  "US3.1 0 field differences after round trip");
        }
    }
    check(selectionReasonName(SelectionReason::None) == "none" && selectionReasonName(SelectionReason::BestAvailable) == "best_available",
          "US3.1 selection names");
    {
        auto bad = selectionRecordToJson(pinned.selection).asObject();
        bad["selection"] = Json("latest");
        auto r = selectionRecordFromJson(Json(bad));
        check(!r.ok() && r.error().code == "audit.format", "US3.1 unknown selection refused with audit.format");
    }
    {
        SessionAudit audit;
        audit.modelSelection = pinned.selection;
        auto back = auditFromJson(auditToJson(audit));
        check(back.ok() && back.value().modelSelection.selection == SelectionReason::Pinned && back.value().modelSelection.model == kOld,
              "US3.1 audit model_selection round trip");
    }

    // ---- US3.2 no Claude selection (plain mock run) ----
    {
        CountingProvider inner;
        SessionAudit audit;
        RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
        rec.send(request("mock-model"));
        const Json j = auditToJson(audit);
        const auto& r = j["records"].asArray()[0];
        check(r["selection"].asString() == "none" && r["pinned_model"].asString().empty() && r["pin_held"].asBool(false) &&
                  r["capability_probe"].asString() == "not_probed",
              "US3.2 none run: selection none, empty pin, pin_held true, not_probed");
        check(r["mock"].asBool(false) && r["provider_kind"].asString() == "mock", "US3.2 mock label kept");
        check(j["model_selection"]["selection"].asString() == "none", "US3.2 audit model_selection none");
    }

    // ---- US3.3 an audit written before this feature ----
    {
        const char* old =
            R"({"version":2,"format":"midigenesis.session-audit","session":"s","app_version":"x","created_utc":"t","transcript_included":false,)"
            R"("capabilities":{"max_output_tokens":0,"tool_use":false,"structured_output":true,"system_prompt":true},"overflow":0,"accepted_score_hash":"",)"
            R"("records":[{"seq":1,"provider":"p","provider_kind":"mock","mock":true,"model":"m","schema_hash":"","request_hash":"","response_hash":"",)"
            R"("tools":[],"stop_reason":"end_turn","stop_reason_raw":"","failure_code":"","failure_kind":"","failure_status":0,"request_id":"","usage":{}}]})";
        auto parsed = Json::parse(old);
        check(parsed.ok(), "US3.3 old audit JSON parses");
        auto a = auditFromJson(parsed.value());
        check(a.ok(), "US3.3 old audit reads without error");
        if (a.ok()) {
            check(a.value().modelSelection.selection == SelectionReason::None, "US3.3 old audit selection none");
            const auto& r = a.value().records.at(0);
            check(r.selection == "none" && r.pinHeld && r.pinnedModel.empty() && r.capabilityProbe == "not_probed", "US3.3 old record defaults");
        }
    }

    if (failures == 0) std::printf("r6_pin_model_check: OK\n");
    return failures == 0 ? 0 : 1;
}
