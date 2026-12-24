// MG-2577 (backlog.r8_304.ac01, backlog.r8_304.ac02; extends MG-588). Qt-free; planted model lists only, no network.
// Spec: specs/2577-mg-2577-extends-mg-588-automatic-provider-parameters-privacy-provide.
//   ac01: one planned request (the plan's input plus the output limit per request) that does not fit the loaded local
//         context is too_small with the exact warning; a fitting, an equal and an unknown context give no warning; a
//         planted always-fits rule (the MG-588 behaviour) fails the same assertions.
//   ac02: newest-Opus selection skips a retired newer model, then the chosen model's limits are the provider's values
//         when listed, "unknown" with the working assumption named apart when not, and the person's own setting when set.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <functional>
#include <string>

#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/model_parameters.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ai;

DerivedParameters localWith(std::int64_t context) {
    auto p = deriveParameters(metadataFromLocalModel("local-test-model", context));
    return p.ok() ? p.value() : DerivedParameters{};
}

// The AC-1 assertions, run against a fit rule (the real one or the planted one).
int fitAssertions(const std::function<ContextFit(const DerivedParameters&, std::int64_t)>& rule) {
    const DerivedParameters small = localWith(4096);
    CHECK(small.contextTokens.value == 4096 && small.requestOutputTokens.value == 3072);
    const ContextFit tooSmall = rule(small, kPlannedRequestInputTokens);
    CHECK(tooSmall.state == ContextFitState::TooSmall && contextFitStateName(tooSmall.state) == "too_small");
    CHECK(tooSmall.message ==
          "The loaded context (4,096 tokens) is too small for one planned request: about 2,000 input tokens plus the output limit of "
          "3,072 tokens. Load the model with a larger context or lower the output limit.");
    const ContextFit fits = rule(localWith(32768), kPlannedRequestInputTokens);
    CHECK(fits.state == ContextFitState::Fits && fits.message.empty() && fits.context == 32768 && fits.outputLimit == 8192);
    const ContextFit equal = rule(small, 4096 - 3072);
    CHECK(equal.state == ContextFitState::Fits && equal.message.empty());
    const ContextFit unknown = rule(localWith(0), kPlannedRequestInputTokens);
    CHECK(unknown.state == ContextFitState::Unknown && unknown.message.empty());
    return 0;
}

int ac01() {
    if (fitAssertions([](const DerivedParameters& p, std::int64_t in) { return contextFit(p, in); })) return 1;
    // Planted MG-588 behaviour: no context-fit check (everything "fits"). The same assertions must refuse it.
    auto planted = [](const DerivedParameters& p, std::int64_t in) {
        ContextFit f;
        f.state = ContextFitState::Fits;
        f.context = p.contextTokens.value;
        f.plannedInput = in;
        f.outputLimit = p.requestOutputTokens.value;
        return f;
    };
    std::fprintf(stderr, "(planted always-fits rule follows: one CHECK failure is expected)\n");
    CHECK(fitAssertions(planted) != 0);
    return 0;
}

std::vector<ListedClaudeModel> listOf(const std::string& entries) {
    auto p = parseModelsPage("{\"data\":[" + entries + "],\"has_more\":false,\"last_id\":null}", 0);
    return p.ok() ? p.value().models : std::vector<ListedClaudeModel>{};
}

const std::string kRetiredNewest =
    "{\"id\":\"claude-opus-test-newest\",\"display_name\":\"Claude Opus Test Newest\",\"created_at\":\"2026-11-01T00:00:00Z\","
    "\"line\":\"opus\",\"lifecycle\":\"retired\",\"max_input_tokens\":2000000,\"max_tokens\":256000}";

int ac02() {
    // With limits on the chosen model.
    {
        auto models = listOf(kRetiredNewest + ",{\"id\":\"claude-opus-test-a\",\"display_name\":\"Claude Opus Test A\",\"created_at\":"
                                              "\"2026-09-01T00:00:00Z\",\"line\":\"opus\",\"max_input_tokens\":1000000,\"max_tokens\":128000}");
        CHECK(models.size() == 2);
        auto sel = selectNewestOpus(models);
        CHECK(sel.found && sel.model.id == "claude-opus-test-a");  // the retired newer model is skipped
        auto p = deriveParameters(metadataFromListedModel(sel.model));
        CHECK(p.ok());
        auto v = limitsView(p.value());
        CHECK(v.size() == 2 && v[0].key == "context_tokens" && v[1].key == "model_max_output_tokens");
        CHECK(v[0].authority == LimitAuthority::Provider && v[0].value == "1,000,000 tokens" && v[0].source == "from the Claude model list" &&
              v[0].assumption.empty());
        CHECK(v[1].authority == LimitAuthority::Provider && v[1].value == "128,000 tokens");
        // The person's own setting is shown as theirs.
        ParameterOverrides o;
        o.contextTokens = 500000;
        auto mine = deriveParameters(metadataFromListedModel(sel.model), o);
        CHECK(mine.ok());
        auto mv = limitsView(mine.value());
        CHECK(mv[0].authority == LimitAuthority::YourSetting && limitAuthorityName(mv[0].authority) == "your_setting" &&
              mv[0].value == "500,000 tokens" && mv[0].source == "your setting");
    }
    // Without limits on the chosen model: unknown, the assumption named apart, never shown as the limit.
    for (const char* display : {"Claude Opus 4.5", "Claude Opus Unknown Family"}) {
        auto models = listOf(kRetiredNewest + ",{\"id\":\"claude-opus-test-b\",\"display_name\":\"" + std::string(display) +
                             "\",\"created_at\":\"2026-09-01T00:00:00Z\",\"line\":\"opus\"}");
        auto sel = selectNewestOpus(models);
        CHECK(sel.found && sel.model.id == "claude-opus-test-b");
        auto p = deriveParameters(metadataFromListedModel(sel.model));
        CHECK(p.ok() && p->contextTokens.value > 0);  // MG-588 still derives a working value
        for (const auto& l : limitsView(p.value())) {
            CHECK(l.authority == LimitAuthority::Unknown && limitAuthorityName(l.authority) == "unknown" && l.value == "unknown" &&
                  l.source.empty());
            CHECK(l.assumption.rfind("working assumption ", 0) == 0 &&
                  (l.assumption.find("documented model table") != std::string::npos || l.assumption.find("MidiGenesis default") != std::string::npos));
            CHECK(l.value.find("tokens") == std::string::npos);  // no table or default number shown as the limit
        }
    }
    // A local model with an unknown context: unknown and no assumption number for the context.
    auto local = limitsView(localWith(0));
    CHECK(local[0].authority == LimitAuthority::Unknown && local[0].assumption == "none");
    auto loaded = limitsView(localWith(16384));
    CHECK(loaded[0].authority == LimitAuthority::Provider && loaded[0].source == "reported by the local server");
    return 0;
}

// MG-1362 (backlog.cap_0076.ac02_core_retirement_metadata): the retirement date is read from the model list, kept in the
// saved metadata only when stated, and shown by the six rules of contracts/retirement-view.md.
int cap0076Ac02() {
    const auto page = parseModelsPage(R"({"data":[
        {"id":"m-dated","display_name":"Claude Test","created_at":"2026-01-01T00:00:00Z","lifecycle":"deprecated","retires_at":"2027-03-01T00:00:00Z"},
        {"id":"m-null","display_name":"Claude Test","created_at":"2026-01-01T00:00:00Z","retires_at":null},
        {"id":"m-bad","display_name":"Claude Test","created_at":"2026-01-01T00:00:00Z","retires_at":"not-a-date"},
        {"id":"m-offset","display_name":"Claude Test","created_at":"2026-01-01T00:00:00Z","retires_at":"2027-03-01T23:30:00-02:00"}],
        "has_more":false})", 0);
    CHECK(page.ok() && page.value().models.size() == 4);
    const auto& ms = page.value().models;
    CHECK(ms[0].retiresAt == "2027-03-01T00:00:00Z" && ms[0].retiresEpoch > 0);
    const ModelMetadata dated = metadataFromListedModel(ms[0]);
    CHECK(dated.retiresOn == "2027-03-01" && dated.lifecycle == "deprecated");
    CHECK(metadataFromListedModel(ms[1]).retiresOn.empty() && metadataFromListedModel(ms[2]).retiresOn.empty());
    CHECK(ms[2].retiresAt == "not-a-date" && ms[2].retiresEpoch == 0);  // kept as text, never a guessed date
    CHECK(metadataFromListedModel(ms[3]).retiresOn == "2027-03-02");    // the UTC calendar date
    CHECK(metadataFromListedModel(ms[1]).lifecycle.empty());            // active reads as empty

    // Snapshots: the new keys are written only when set; an older snapshot reads and writes back byte for byte.
    const mg::Json old = metadataToJson(metadataFromLocalModel("local-test-model", 8192));
    CHECK(!old.contains("retires_on") && !old.contains("lifecycle") && !old.contains("previous_retires_on"));
    const auto back = metadataFromJson(old);
    CHECK(back.ok() && metadataToJson(back.value()).dump() == old.dump());
    ModelMetadata saved = dated;
    saved.previousRetiresOn = "2027-01-15";
    const auto round = metadataFromJson(metadataToJson(saved));
    CHECK(round.ok() && round.value().retiresOn == "2027-03-01" && round.value().previousRetiresOn == "2027-01-15" &&
          round.value().lifecycle == "deprecated");
    mg::Json odd = metadataToJson(saved);
    odd["retires_on"] = mg::Json(20270301);
    odd["previous_retires_on"] = mg::Json("next spring");
    odd["lifecycle"] = mg::Json("sunset");
    const auto ignored = metadataFromJson(odd);
    CHECK(ignored.ok() && ignored.value().retiresOn.empty() && ignored.value().previousRetiresOn.empty() && ignored.value().lifecycle.empty());

    // The six rows of the contract, today 2026-12-22.
    const std::string_view today = "2026-12-22";
    ModelMetadata v = dated;
    CHECK(retirementView(v, today).state == "scheduled" && retirementView(v, today).text == "Retires on 2027-03-01 (deprecated)");
    v.lifecycle.clear();
    CHECK(retirementView(v, today).text == "Retires on 2027-03-01");
    v.previousRetiresOn = "2027-01-15";
    CHECK(retirementView(v, today).state == "changed" && retirementView(v, today).text == "Retires on 2027-03-01, changed from 2027-01-15" &&
          retirementView(v, today).previous == "2027-01-15");
    v.previousRetiresOn = "2027-03-01";
    CHECK(retirementView(v, today).state == "scheduled");  // the same date again: no change note
    v.previousRetiresOn.clear();
    v.retiresOn = "2026-11-01";
    v.lifecycle = "deprecated";
    CHECK(retirementView(v, today).state == "overdue" && retirementView(v, today).text == "Retirement scheduled for 2026-11-01 is overdue (deprecated)");
    v.lifecycle = "retired";
    CHECK(retirementView(v, today).state == "retired" && retirementView(v, today).text == "Retired: requests to this model fail");
    v.lifecycle.clear();
    v.retiresOn.clear();
    CHECK(retirementView(v, today).state == "not_stated" && retirementView(v, today).text == "No retirement date stated by the provider");
    CHECK(retirementView(metadataFromLocalModel("local-test-model", 8192), today).text == "No retirement date stated by the local server");
    CHECK(utcDateOf(0).empty() && utcDateOf(951782400) == "2000-02-29");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(provider_limits_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    try {
        if (part == "ac01") {
            if (ac01()) return 1;
        } else if (part == "ac02") {
            if (ac02()) return 1;
        } else if (part == "cap0076_ac02") {
            if (cap0076Ac02()) return 1;
        } else {
            std::fprintf(stderr, "usage: provider_limits_check ac01|ac02|cap0076_ac02\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("provider_limits_check: OK\n");
    return 0;
}
