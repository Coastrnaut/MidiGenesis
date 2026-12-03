// MG-588 Qt-free check: automatic provider parameters (derivation from model metadata, the documented family table,
// defaults, local models, overrides and their validation, JSON round trips) link and run against mg_core alone, in every
// preset including the core-only one. No provider is contacted; the model entries are hand-written in the documented
// List Models shape.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>

#include "midigenesis/ai/model_parameters.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}
using namespace mg;
using namespace mg::ai;

ListedClaudeModel listed(const char* body) {
    auto p = parseModelsPage(std::string("{\"data\":[") + body + "],\"has_more\":false,\"last_id\":null}", 0);
    if (!p.ok() || p.value().models.empty()) {
        std::printf("FAIL fixture parse\n");
        ++failures;
        return {};
    }
    return p.value().models[0];
}
const char* kFull =
    "{\"id\":\"claude-opus-5-5\",\"display_name\":\"Claude Opus 5.5\",\"created_at\":\"2026-09-21T00:00:00Z\",\"line\":\"opus\","
    "\"max_input_tokens\":1000000,\"max_tokens\":128000,\"capabilities\":{\"structured_outputs\":{\"supported\":true},"
    "\"effort\":{\"supported\":true,\"low\":{\"supported\":true},\"medium\":{\"supported\":true},\"high\":{\"supported\":true},"
    "\"max\":{\"supported\":true},\"xhigh\":{\"supported\":true}}}}";
}  // namespace

MG_TEST_MAIN(model_parameters_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);  // failures stay visible even if a later check aborts
    // Full metadata from the Claude model list.
    {
        auto md = metadataFromListedModel(listed(kFull));
        check(md.contextTokens == 1'000'000 && md.maxOutputTokens == 128'000 && md.effortKnown && md.effortLevels.size() == 5, "metadata read");
        auto r = deriveParameters(md);
        if (!r.ok()) std::printf("derive error %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
        check(r.ok(), "derive full");
        if (r.ok()) {
            const auto& p = r.value();
            check(p.contextTokens.value == 1'000'000 && p.contextTokens.source == ParameterSource::ModelsApi, "context from list");
            check(p.modelMaxOutputTokens.value == 128'000 && p.modelMaxOutputTokens.source == ParameterSource::ModelsApi, "max output from list");
            check(p.requestOutputTokens.value == kClaudeDefaultRequestOutputTokens, "modest output cap");
            check(p.effort.value == "medium" && p.effort.source == ParameterSource::ModelsApi, "effort medium");
            check(p.structuredOutput.value && p.structuredOutput.source == ParameterSource::ModelsApi, "structured from list");
            check(p.toolUse.value, "tool use on");
            check(p.timeoutSeconds.value == 120 && p.maxRequestsPerSession.value == 50 && p.sessionTokenBudget.value == 2'000'000, "claude budget defaults");
            check(p.effortLevels.size() == 6 && p.effortLevels[0].empty(), "effort levels offered with model default");
            const auto b = budgetLimitsFrom(p);
            check(b.maxRequests == 50 && b.maxTotalTokens == 2'000'000 && validateLimits(b).ok(), "budget limits");
            const auto rows = describeParameters(p);
            int editable = 0;
            for (const auto& row : rows) editable += row.editable ? 1 : 0;
            check(rows.size() == 9 && editable == 8, "nine rows, eight editable");
            check(rows[0].source == "from the Claude model list" && rows[0].value == "1,000,000 tokens", "row text");
        }
    }
    // Table fallback: no limits or capabilities in the listing.
    {
        auto md = metadataFromListedModel(listed("{\"id\":\"claude-opus-4-5-20251101\",\"display_name\":\"Claude Opus 4.5\",\"line\":\"opus\"}"));
        auto p = deriveParameters(md).value();
        check(p.contextTokens.value == 200'000 && p.contextTokens.source == ParameterSource::CapabilityTable, "table context");
        check(p.modelMaxOutputTokens.value == 64'000 && p.contextTokens.note.find("S1032") != std::string::npos, "table cites source");
        check(p.contextTokens.note.find("Claude Opus 4.5") != std::string::npos, "table names the family");
        check(p.effort.value == "medium" && p.effort.source == ParameterSource::CapabilityTable, "table effort");
        check(std::find(p.effortLevels.begin(), p.effortLevels.end(), "xhigh") == p.effortLevels.end(), "no xhigh for opus 4.5");
        // Longest prefix and version boundary.
        check(findCapabilityRow("Claude Opus 4.1") && std::string(findCapabilityRow("Claude Opus 4.1")->family) == "Claude Opus 4.1", "longest prefix");
        check(findCapabilityRow("Claude Opus 4") && findCapabilityRow("Claude Opus 4")->maxOutputTokens == 32'000, "opus 4");
        check(findCapabilityRow("Claude Opus 45") == nullptr, "version boundary");
        check(findCapabilityRow("Claude Sonnet 5.5") && findCapabilityRow("Claude Sonnet 5.5")->contextTokens == 1'000'000, "sonnet 5.5");
        check(findCapabilityRow("Claude Sonnet 4.6") && !findCapabilityRow("Claude Sonnet 4.6")->xhighEffort, "sonnet 4.6 over sonnet 4");
        check(findCapabilityRow("claude-opus-4-5") == nullptr, "ids are never table keys");
        auto haiku = deriveParameters(metadataFromListedModel(listed("{\"id\":\"claude-haiku-4-5\",\"display_name\":\"Claude Haiku 4.5\",\"line\":\"haiku\"}"))).value();
        check(haiku.effort.value.empty() && haiku.effortLevels.size() == 1, "no effort for haiku 4.5");
    }
    // Unknown model: conservative defaults.
    {
        auto p = deriveParameters(metadataFromListedModel(listed("{\"id\":\"some-new-model\",\"line\":null}"))).value();
        check(p.contextTokens.value == kFallbackContextTokens && p.contextTokens.source == ParameterSource::Default, "fallback context");
        check(p.modelMaxOutputTokens.value == kFallbackMaxOutputTokens, "fallback max output");
        check(p.effort.value.empty(), "unknown model: no effort");
    }
    // Small model ceiling and small context limit the per-request output.
    {
        ModelMetadata md;
        md.modelId = "x";
        md.contextTokens = 16'000;
        md.maxOutputTokens = 2'000;
        check(deriveParameters(md).value().requestOutputTokens.value == 2'000, "capped by model max");
        md.maxOutputTokens = 100'000;
        check(deriveParameters(md).value().requestOutputTokens.value == 4'000, "capped by a quarter of the context");
    }
    // Effort supported but medium not offered: not sent.
    {
        ModelMetadata md;
        md.modelId = "x";
        md.effortKnown = true;
        md.effortSupported = true;
        md.effortLevels = {"high", "max"};
        check(deriveParameters(md).value().effort.value.empty(), "medium missing: model default");
    }
    // Local model (MG-589 interface).
    {
        auto p = deriveParameters(metadataFromLocalModel("qwen/qwen3.8-27b", 65'536)).value();
        check(p.kind == ProviderKind::LocalCompatible && p.contextTokens.value == 65'536 && p.contextTokens.source == ParameterSource::LocalServer, "local context");
        // Owner follow-up 2026-12-02: the output limit follows the loaded context, min(max(context/4, 8192), 32768), and
        // the timeout follows the output (60 s + output / 40 tokens per second, 300..900 s).
        check(p.requestOutputTokens.value == 16'384 && p.timeoutSeconds.value == 469, "local output and timeout");
        check(p.modelMaxOutputTokens.value == 65'536, "local ceiling is the loaded context");
        check(p.maxRequestsPerSession.value == 0 && p.sessionTokenBudget.value == 0, "local unlimited");
        check(p.effort.value.empty() && p.effortLevels.size() == 1, "local no effort");
        check(p.toolUse.value && p.structuredOutput.value, "local flags default on");
        auto unknown = deriveParameters(metadataFromLocalModel("m", 0, false, false)).value();
        check(unknown.contextTokens.value == 0 && unknown.requestOutputTokens.value == 8'192 && unknown.timeoutSeconds.value == 300,
              "local unknown context");
        // The owner's Qwen at 66048 tokens: 16512; as a reasoning model the allowance is context/2 capped at 32768.
        auto owner = deriveParameters(metadataFromLocalModel("qwen/qwen3.8-27b", 66'048)).value();
        check(owner.requestOutputTokens.value == 16'512 && owner.timeoutSeconds.value == 472, "owner context 66048");
        auto reasoning = deriveParameters(metadataFromLocalModel("qwen/qwen3.8-27b", 66'048, std::nullopt, std::nullopt, true)).value();
        check(reasoning.requestOutputTokens.value == 32'768 && reasoning.timeoutSeconds.value == 879, "reasoning model at 66048");
        check(reasoning.requestOutputTokens.value + 66'048 / 4 <= 66'048, "room for input kept");
        auto reasoningUnknown = deriveParameters(metadataFromLocalModel("m", 0, std::nullopt, std::nullopt, true)).value();
        check(reasoningUnknown.requestOutputTokens.value == 16'384, "reasoning model, unknown context");
        // Small contexts: never above what the context allows (a quarter, at least 1024 tokens, stays for the input).
        auto small = deriveParameters(metadataFromLocalModel("m", 8'192)).value();
        check(small.requestOutputTokens.value == 6'144, "8192 context");
        auto tiny = deriveParameters(metadataFromLocalModel("m", 2'048)).value();
        check(tiny.requestOutputTokens.value == 1'024, "2048 context");
        auto big = deriveParameters(metadataFromLocalModel("m", 1'048'576)).value();
        check(big.requestOutputTokens.value == 32'768 && big.timeoutSeconds.value == 879, "large context capped");
        // Overridable, and an override above the context is refused.
        ParameterOverrides more;
        more.requestOutputTokens = 40'000;
        check(deriveParameters(metadataFromLocalModel("m", 66'048), more).value().requestOutputTokens.value == 40'000, "override wins");
        more.requestOutputTokens = 66'048;
        check(!deriveParameters(metadataFromLocalModel("m", 66'048), more).ok(), "override must leave room for input");
        check(!unknown.toolUse.value && unknown.toolUse.source == ParameterSource::LocalServer, "local reported tool flag");
    }
    // Overrides and validation.
    {
        auto md = metadataFromListedModel(listed(kFull));
        ParameterOverrides o;
        o.requestOutputTokens = 32'000;
        o.effort = "high";
        o.toolUse = false;
        o.timeoutSeconds = 300;
        o.maxRequestsPerSession = 0;
        o.sessionTokenBudget = 0;
        o.contextTokens = 500'000;
        o.structuredOutput = false;
        auto p = deriveParameters(md, o).value();
        check(p.requestOutputTokens.value == 32'000 && p.requestOutputTokens.source == ParameterSource::Override, "output override");
        check(p.effort.value == "high" && p.effort.source == ParameterSource::Override, "effort override");
        check(!p.toolUse.value && !p.structuredOutput.value && p.timeoutSeconds.value == 300, "flag and timeout overrides");
        check(p.maxRequestsPerSession.value == 0 && p.contextTokens.value == 500'000, "requests and context overrides");
        check(describeParameters(p)[2].source == "your setting", "override labelled");
        ParameterOverrides none;
        none.effort = "";
        check(deriveParameters(md, none).value().effort.value.empty(), "effort override to model default");
        auto code = [&](ParameterOverrides bad) { auto r = deriveParameters(md, bad); return r.ok() ? std::string() : r.error().code; };
        ParameterOverrides b1; b1.requestOutputTokens = 0;
        check(code(b1) == "params.output", "output too small");
        ParameterOverrides b2; b2.requestOutputTokens = 70'000;
        check(code(b2) == "params.output", "output too large");
        ParameterOverrides b3; b3.effort = "extreme";
        check(code(b3) == "params.effort", "effort unknown");
        ParameterOverrides b4; b4.timeoutSeconds = 601;
        check(code(b4) == "params.timeout", "claude timeout");
        ParameterOverrides b5; b5.maxRequestsPerSession = 10'001;
        check(code(b5) == "params.requests", "requests range");
        ParameterOverrides b6; b6.sessionTokenBudget = -1;
        check(code(b6) == "params.budget", "budget range");
        ParameterOverrides b7; b7.contextTokens = -5;
        check(code(b7) == "params.context", "context range");
        ParameterOverrides b8; b8.contextTokens = 8'000;  // output 8,192 no longer fits
        check(code(b8) == "params.output", "output must leave room for input");
        // Effort the model does not offer.
        auto haiku = metadataFromListedModel(listed("{\"id\":\"claude-haiku-4-5\",\"display_name\":\"Claude Haiku 4.5\",\"line\":\"haiku\"}"));
        ParameterOverrides b9; b9.effort = "medium";
        check(!deriveParameters(haiku, b9).ok(), "effort not offered");
        // A model output maximum below the override.
        ModelMetadata small; small.modelId = "x"; small.maxOutputTokens = 4'000;
        ParameterOverrides b10; b10.requestOutputTokens = 5'000;
        check(!deriveParameters(small, b10).ok(), "override above model max");
    }
    // JSON round trips.
    {
        ParameterOverrides o;
        o.requestOutputTokens = 1234;
        o.effort = "low";
        o.toolUse = false;
        o.sessionTokenBudget = 99;
        auto back = overridesFromJson(overridesToJson(o));
        check(back.ok() && back.value().requestOutputTokens == 1234 && back.value().effort == std::string("low") && back.value().toolUse == false &&
                  back.value().sessionTokenBudget == 99 && !back.value().timeoutSeconds,
              "overrides round trip");
        check(ParameterOverrides{}.empty() && !o.empty(), "empty");
        auto wrong = Json::parse("{\"request_output_tokens\":\"many\"}").value();
        check(!overridesFromJson(wrong).ok() && overridesFromJson(wrong).error().code == "params.json", "wrong type refused");
        check(overridesFromJson(Json::parse("{\"unknown\":1}").value()).value().empty(), "unknown keys ignored");
        auto md = metadataFromLocalModel("m", 65'536, true, std::nullopt, true);
        auto mback = metadataFromJson(metadataToJson(md));
        check(mback.ok() && mback.value().contextTokens == 65'536 && mback.value().kind == ProviderKind::LocalCompatible && mback.value().toolUse == true &&
                  !mback.value().structuredOutput && mback.value().reasoning == true,
              "metadata round trip");
        auto full = metadataFromListedModel(listed(kFull));
        auto fback = metadataFromJson(metadataToJson(full));
        check(fback.ok() && fback.value().effortLevels.size() == 5 && fback.value().maxOutputTokens == 128'000, "claude metadata round trip");
        const std::string dj = derivedToJson(deriveParameters(full).value()).dump();
        check(dj.find("\"request_output_tokens\"") != std::string::npos && dj.find("models_api") != std::string::npos, "derived snapshot json");
    }
    check(parameterSourceName(ParameterSource::CapabilityTable) == "capability_table", "source names");

    if (failures == 0) std::printf("model_parameters_check: OK\n");
    return failures == 0 ? 0 : 1;
}
