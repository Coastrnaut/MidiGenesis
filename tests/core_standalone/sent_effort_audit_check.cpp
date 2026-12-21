// MG-2620 (R8-347) Qt-free check backlog.r8_347.ac01: every session audit record joins, per provider call, the effort
// value the request carried when it was handed to the transport (effort_sent) with the model the provider served
// (model) and the requested or pinned id when it differs (requested_model). Four planted calls through
// RecordingProvider: effort "high" served as requested; no effort (null); local thinking "off"; effort "medium" served by
// another model. The JSON round-trips, an older record without the field reads as none, and an over-long value is
// bounded to 16 characters. Scripted provider only: no network, no key, no request text in the record.
#include "mg_test_main.h"

#include <cstdio>
#include <string>

#include "midigenesis/ai/audit.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// Scripted provider standing in for an adapter: reports `effort` as the value it put on the wire and serves `served`
// (empty = the requested id).
struct PlantedProvider : ModelProvider {
    std::string effort;
    std::string served;
    std::string name() const override { return "planted:effort"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = ProviderKind::Mock;
        c.structuredOutput = true;
        c.systemPrompt = true;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        StructuredResponse r;
        r.ok = true;
        r.text = "{}";
        r.stopReason = StopReason::EndTurn;
        r.model = served.empty() ? req.model : served;
        r.providerName = name();
        r.isMock = true;
        r.sentEffort = effort;
        return r;
    }
    void cancel() override {}
};

StructuredRequest request(const std::string& model) {
    StructuredRequest r;
    r.model = model;
    r.system = "sent effort check PLANTED-PROMPT-TEXT";
    r.maxTokens = 64;
    return r;
}

struct Case {
    std::string effort, requested, served, wantModel, wantRequested;
};

}  // namespace

MG_TEST_MAIN(sent_effort_audit_check) {
    const Case cases[] = {
        {"high", "model-a", "", "model-a", ""},
        {"", "model-a", "", "model-a", ""},
        {"off", "local-model-b", "", "local-model-b", ""},
        {"medium", "model-a", "model-c", "model-c", "model-a"},
    };
    SessionAudit audit;
    PlantedProvider inner;
    RecordingProvider rec(inner, audit, false, PrivacyPolicy{});
    for (const auto& c : cases) {
        inner.effort = c.effort;
        inner.served = c.served;
        check(rec.send(request(c.requested)).ok, "call ok " + c.effort);
    }
    check(audit.records.size() == 4, "four records");
    for (std::size_t i = 0; i < audit.records.size() && i < 4; ++i) {
        const auto& r = audit.records[i];
        const auto& c = cases[i];
        const std::string tag = "record " + std::to_string(i + 1);
        check(r.effortSent == c.effort, tag + " effortSent");
        check(r.model == c.wantModel, tag + " served model");
        check(r.requestedModel == c.wantRequested, tag + " requested model");
    }
    const Json j = auditToJson(audit);
    const auto& recs = j["records"].asArray();
    check(recs.size() == 4, "four JSON records");
    if (recs.size() == 4) {
        check(recs[0]["effort_sent"].asString() == "high", "JSON high");
        check(recs[1]["effort_sent"].isNull() && recs[1].asObject().count("effort_sent") == 1, "JSON none is null, present");
        check(recs[2]["effort_sent"].asString() == "off", "JSON off");
        check(recs[3]["effort_sent"].asString() == "medium", "JSON medium");
        check(recs[3]["model"].asString() == "model-c" && recs[3]["requested_model"].asString() == "model-a",
              "JSON joins served and requested model with the effort");
    }
    check(j.dump().find("PLANTED-PROMPT-TEXT") == std::string::npos, "no request text in the audit");
    auto back = auditFromJson(j);
    check(back.ok(), "audit reads back");
    if (back.ok() && back.value().records.size() == 4) {
        check(back.value().records[0].effortSent == "high", "round trip high");
        check(back.value().records[1].effortSent.empty(), "round trip none");
        check(back.value().records[3].effortSent == "medium", "round trip medium");
    }
    // An audit written before MG-2620 has no effort_sent: it reads as none.
    Json old = j;
    JsonArray oldRecs = old["records"].asArray();
    for (auto& r : oldRecs) {
        JsonObject o = r.asObject();
        o.erase("effort_sent");
        r = Json(o);
    }
    old["records"] = Json(oldRecs);
    auto oldBack = auditFromJson(old);
    check(oldBack.ok(), "older audit reads");
    if (oldBack.ok())
        for (const auto& r : oldBack.value().records) check(r.effortSent.empty(), "older record reads as none");
    // A value is bounded to 16 printable characters.
    SessionAudit audit2;
    PlantedProvider inner2;
    inner2.effort = std::string(40, 'x') + "\n";
    RecordingProvider rec2(inner2, audit2, false, PrivacyPolicy{});
    check(rec2.send(request("model-a")).ok, "long call ok");
    check(audit2.records.size() == 1 && audit2.records[0].effortSent == std::string(16, 'x'), "bounded to 16");
    if (failures != 0) return 1;
    std::printf("sent_effort_audit_check: OK\n");
    return 0;
}
