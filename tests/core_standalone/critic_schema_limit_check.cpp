// MG-1349 (CAP-0063): every critic and critique schema that a send path hands to a provider stays inside the provider's
// schema limits; a planted unsupported keyword fails naming the schema and its path; the same planted schema with the
// check step skipped gives no finding (the failure the test exists to catch). Builds requests and tools only: nothing
// is sent, no tool handler is called, no model is used (specs/1349-mg-1349-privacy-provider-critique-report-system-persist).
#include "mg_test_main.h"

#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/structured.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/critic_schemas.h"
#include "midigenesis/orchestration/durable_critique.h"

using namespace mg;
using namespace mg::orch;

namespace {

int g_failures = 0;

void fail(const std::string& code, const std::string& what) {
    ++g_failures;
    std::printf("%s %s\n", code.c_str(), what.c_str());
}

bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

const CriticSchemaEntry* entryNamed(const std::vector<CriticSchemaEntry>& list, const std::string& name) {
    for (const auto& e : list)
        if (e.name == name) return &e;
    return nullptr;
}

// One finding of `findings` must start with `prefix` and contain `text`; otherwise critic_schema.planted_missed.
void expectFinding(const std::vector<std::string>& findings, const std::string& planted, const std::string& prefix, const std::string& text) {
    for (const auto& f : findings)
        if (startsWith(f, prefix) && contains(f, text)) {
            std::printf("planted %s reported: %s\n", planted.c_str(), f.c_str());
            return;
        }
    std::string all;
    for (const auto& f : findings) all += " [" + f + "]";
    fail("critic_schema.planted_missed", planted + " (wanted " + prefix + " ... " + text + "; got" + all + ")");
}

Json objectSchema(int optionalProperties) {
    Json s = Json::object();
    s["type"] = "object";
    s["additionalProperties"] = false;
    Json props = Json::object();
    for (int i = 0; i < optionalProperties; ++i) {
        Json p = Json::object();
        p["type"] = "string";
        props["p" + std::to_string(100 + i)] = p;
    }
    s["properties"] = props;
    return s;
}

}  // namespace

MG_TEST_MAIN(critic_schema_limit_check) {
    const auto list = criticProviderSchemas();

    // ---- US1: the real list is inside the limits, and it is complete ----
    {
        std::set<std::string> names;
        for (const auto& e : list)
            if (!names.insert(e.name).second) fail("critic_schema.unlisted", "duplicate entry " + e.name);
        const auto findings = criticSchemaFindings(list, ai::checkProviderSchema);
        for (const auto& f : findings) fail("critic_schema.limit", f);
        if (!entryNamed(list, "critic.mgl_diff") || !entryNamed(list, "critic.mgl_diff")->sent)
            fail("critic_schema.unlisted", "critic.mgl_diff");
        const Composition empty;
        std::set<std::string> toolNames;
        for (const auto& t : critiqueClientTools(CritiqueToolContext{&empty, nullptr})) {
            toolNames.insert("critique.tool." + t.definition.name);
            const auto* e = entryNamed(list, "critique.tool." + t.definition.name);
            if (!e) fail("critic_schema.unlisted", "critique.tool." + t.definition.name);
            else if (!e->sent || e->role != "tool_input" || e->schema.dump() != t.definition.inputSchema.dump())
                fail("critic_schema.unlisted", "critique.tool." + t.definition.name + " differs from the offered tool");
        }
        if (toolNames.empty()) fail("critic_schema.unlisted", "the critique tool set is empty");
        for (const auto& e : list)
            if (startsWith(e.name, "critique.tool.") && !toolNames.count(e.name))
                fail("critic_schema.unlisted", e.name + " is listed but not offered");
        const auto* report = entryNamed(list, "critique.report.v1");
        if (!report || report->sent) fail("critic_schema.unlisted", "critique.report.v1 (validation-only)");
        std::printf("real list: %zu entries, %zu findings\n", list.size(), findings.size());
    }

    // ---- US2: planted defects fail naming the schema and the path ----
    std::vector<CriticSchemaEntry> planted;
    if (const auto* diff = entryNamed(list, "critic.mgl_diff")) {
        CriticSchemaEntry p = *diff;
        if (p.schema["properties"]["changes"].isObject()) p.schema["properties"]["changes"]["maxItems"] = 3;
        else fail("critic_schema.planted_missed", "critic.mgl_diff has no properties.changes");
        planted.push_back(p);
    } else {
        fail("critic_schema.planted_missed", "critic.mgl_diff is not listed");
        planted.push_back(CriticSchemaEntry{"critic.mgl_diff", "reply", true, Json::object()});
    }
    std::string diagnoseProperty;
    if (const auto* diag = entryNamed(list, "critique.tool.evaluate_diagnose")) {
        CriticSchemaEntry p = *diag;
        if (p.schema["properties"].isObject() && !p.schema["properties"].asObject().empty()) {
            diagnoseProperty = p.schema["properties"].asObject().begin()->first;
            p.schema["properties"][diagnoseProperty]["minimum"] = 1;
        }
        planted.push_back(p);
    } else {
        fail("critic_schema.planted_missed", "critique.tool.evaluate_diagnose is not listed");
    }
    planted.push_back(CriticSchemaEntry{"planted.size", "reply", true, objectSchema(25)});
    {
        auto rec = Json::parse(R"({"type":"object","additionalProperties":false,"required":["next"],)"
                               R"("properties":{"next":{"$ref":"#/$defs/node"}},)"
                               R"("$defs":{"node":{"type":"object","additionalProperties":false,"required":["next"],)"
                               R"("properties":{"next":{"$ref":"#/$defs/node"}}}}})");
        planted.push_back(CriticSchemaEntry{"planted.recursive", "reply", true, rec.ok() ? rec.value() : Json::object()});
    }
    const auto plantedFindings = criticSchemaFindings(planted, ai::checkProviderSchema);
    expectFinding(plantedFindings, "maxItems in the critic diff reply", "critic.mgl_diff:/changes:", "'maxItems'");
    expectFinding(plantedFindings, "minimum in the diagnose tool input", "critique.tool.evaluate_diagnose:/" + diagnoseProperty + ":", "'minimum'");
    expectFinding(plantedFindings, "25 optional properties", "planted.size:/:", "25 optional parameters exceed the limit of 24");
    expectFinding(plantedFindings, "a recursive $ref", "planted.recursive:", "recursive schemas are not supported");
    // A validation-only entry is never checked, even when it holds keywords the provider does not take.
    if (!criticSchemaFindings({CriticSchemaEntry{"planted.validation_only", "reply", false, planted.front().schema}}, ai::checkProviderSchema).empty())
        fail("critic_schema.limit", "a validation-only entry was checked");

    // ---- US3: with the check step skipped, the planted keyword is not reported ----
    {
        const auto acceptAll = [](const Json&) { return ai::ProviderSchemaReport{}; };
        const auto skipped = criticSchemaFindings({planted.front()}, acceptAll);
        if (!skipped.empty()) fail("critic_schema.step_not_proven", skipped.front());
        else std::printf("step skipped: planted keyword not reported\n");
    }

    if (g_failures) {
        std::printf("critic_schema_limit_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("critic_schema_limit_check: OK\n");
    return 0;
}
