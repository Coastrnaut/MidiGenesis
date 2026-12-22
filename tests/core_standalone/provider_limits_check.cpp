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

}  // namespace

MG_TEST_MAIN_ARGS(provider_limits_check, int argc, char** argv) {
    const std::string part = argc > 1 ? argv[1] : "";
    try {
        if (part == "ac01") {
            if (ac01()) return 1;
        } else if (part == "ac02") {
            if (ac02()) return 1;
        } else {
            std::fprintf(stderr, "usage: provider_limits_check ac01|ac02\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("provider_limits_check: OK\n");
    return 0;
}
