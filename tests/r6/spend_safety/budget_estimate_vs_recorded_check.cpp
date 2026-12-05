// RP-179 C12-R1: core.budget_estimate_vs_recorded. The spend preflight admits requests on an estimate (input tokens from
// a character heuristic, output from max_tokens, cost from the person's prices), not on a provider count. This check
// compares that estimate with the input-token counts the provider reported in the MG-286 real Claude run (committed copies)
// (tests/fixtures/r6/spend_safety/mg286/wire.jsonl: one "dispatch" line with the preflight estimate and
// one "result" line with the reported usage per request) and asserts:
//   1. the preflight estimate is labelled as an estimate (label text, providerCount = false, cost reason);
//   2. every recorded request is within the documented tolerance kPreflightInputTolerance (|reported/estimate - 1| <=
//      0.25); requests where the provider counted more than the estimate are reported as deviations (the estimate is
//      not a guaranteed upper bound), with their count and the largest excess;
//   3. the current preflight reproduces the recorded estimate of each cell's first request, rebuilt with the MG-286
//      bench code (system prompt, user text, tools) from the committed tuning prompts, when the bench system prompt is
//      still the recorded one (sha256 in result.json), otherwise with a system prompt of the recorded length.
// Committed files only: Qt-free, no provider, no network, 0 USD. Argument: the repository root.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/comparative_benchmark.h"

using namespace mg;

#define EV_CHECK(x) do { if (!(x)) { std::printf("budget_estimate_vs_recorded_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
// Byte-exact copies (wire.jsonl, cells.jsonl, result.json; -text in .gitattributes) of the MG-286 run recorded in
// .autonomy/evidence/MG-286/real-claude-20261201T2103Z, which is local-only (owner 2026-12-05): the test reads the copies.
constexpr const char* kRun = "tests/fixtures/r6/spend_safety/mg286";

bool readFile(const std::string& path, std::string* out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::ostringstream s;
    s << f.rdbuf();
    *out = s.str();
    return true;
}

std::vector<Json> readJsonLines(const std::string& text) {
    std::vector<Json> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (!j.ok()) return {};
        out.push_back(j.value());
    }
    return out;
}

// Records the request it receives and answers with a failure, so the bench stops after its first request.
class CapturingProvider final : public ai::ModelProvider {
public:
    std::vector<ai::StructuredRequest> seen;
    std::string name() const override { return "capture"; }
    bool isMock() const override { return false; }  // the bench refuses mocks; nothing here contacts anything
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        seen.push_back(req);
        ai::StructuredResponse r;
        r.ok = false;
        r.failure = ai::makeFailure(ai::FailureKind::Offline, "capture.stop", "captured; not sent");
        return r;
    }
    void cancel() override {}
};

struct Pair {
    std::int64_t estimate = 0;
    std::int64_t reported = 0;  // input + cache creation + cache read, as the provider reported it
    int turns = 0;
    int toolsOffered = 0;
    std::int64_t systemChars = 0;
};
}  // namespace

MG_TEST_MAIN_ARGS(budget_estimate_vs_recorded_check, int argc, char** argv) {
    EV_CHECK(argc >= 2);
    const std::string root = argv[1];
    const std::string run = root + "/" + kRun;

    // 1. The preflight estimate is labelled as an estimate, never as a provider count.
    {
        ai::StructuredRequest req;
        req.model = "priced-model";
        req.system = "system";
        req.turns = {{"user", "Compose a short piece.", {}, {}}};
        req.maxTokens = 100;
        ai::PriceTable prices;
        ai::ModelPrice p;
        p.model = "priced-model";
        p.inputPerMTok = 3.0;
        p.outputPerMTok = 15.0;
        EV_CHECK(prices.set(p).ok());
        const auto e = ai::preflightEstimate(req, prices, "priced-model");
        EV_CHECK(!e.providerCount);
        EV_CHECK(e.label.find("estimate") != std::string::npos);
        EV_CHECK(e.label.find("not a provider count") != std::string::npos);
        EV_CHECK(e.label.find("provider's reported usage") != std::string::npos);
        EV_CHECK(e.inputTokens == ai::estimateInputTokensUpperBound(req));
        EV_CHECK(e.outputTokens == 100);
        EV_CHECK(e.cost.known);
        EV_CHECK(ai::formatCost(e.cost).find("estimate") != std::string::npos);
        const auto unknown = ai::preflightEstimate(req, prices, "unpriced-model");
        EV_CHECK(!unknown.cost.known);
        EV_CHECK(ai::formatCost(unknown.cost).find("unknown") == 0);
        static_assert(ai::kPreflightInputTolerance == 0.25, "preflight input tolerance is 25 percent");
    }

    // 2. Recorded estimates against recorded provider counts.
    std::string wireText, cellsText, resultText;
    EV_CHECK(readFile(run + "/wire.jsonl", &wireText));
    EV_CHECK(readFile(run + "/cells.jsonl", &cellsText));
    EV_CHECK(readFile(run + "/result.json", &resultText));
    const auto wire = readJsonLines(wireText);
    const auto cells = readJsonLines(cellsText);
    EV_CHECK(!wire.empty());
    EV_CHECK(!cells.empty());

    std::vector<std::string> order;  // dispatch ids in order
    std::map<std::string, Pair> pairs;
    int unreported = 0;
    for (const auto& w : wire) {
        const std::string ev = w["event"].asString();
        const std::string id = w["id"].asString();
        if (ev == "dispatch") {
            EV_CHECK(!pairs.count(id));
            Pair p;
            p.estimate = w["input_upper_estimate"].asInt(-1);
            p.turns = static_cast<int>(w["turns"].asInt());
            p.toolsOffered = static_cast<int>(w["tools_offered"].asInt());
            p.systemChars = w["system_chars"].asInt();
            EV_CHECK(p.estimate > 0);
            pairs[id] = p;
            order.push_back(id);
        } else if (ev == "result") {
            EV_CHECK(pairs.count(id) == 1);
            if (!w["usage_reported"].asBool()) {
                ++unreported;
                pairs[id].reported = -1;
                continue;
            }
            pairs[id].reported = w["input_tokens"].asInt() + w["cache_creation_tokens"].asInt() + w["cache_read_tokens"].asInt();
        }
    }
    int compared = 0, outside = 0, above = 0;
    double maxExcess = 0, maxShortfall = 0, sumRatio = 0;
    for (const auto& id : order) {
        const Pair& p = pairs[id];
        if (p.reported < 0) continue;
        EV_CHECK(p.reported > 0);
        const double ratio = static_cast<double>(p.reported) / static_cast<double>(p.estimate);
        ++compared;
        sumRatio += ratio;
        if (std::fabs(ratio - 1.0) > ai::kPreflightInputTolerance) {
            ++outside;
            std::printf("budget_estimate_vs_recorded_check: deviation outside tolerance: %s estimate %lld reported %lld (ratio %.3f)\n",
                        id.c_str(), static_cast<long long>(p.estimate), static_cast<long long>(p.reported), ratio);
        }
        if (ratio > 1.0) {
            ++above;
            maxExcess = std::max(maxExcess, ratio - 1.0);
        } else {
            maxShortfall = std::max(maxShortfall, 1.0 - ratio);
        }
    }
    EV_CHECK(compared > 300);  // the MG-286 run recorded 334 requests with reported usage
    std::printf("budget_estimate_vs_recorded_check: %d requests compared (%d without reported usage), mean reported/estimate %.3f, "
                "%d outside the +/-%.0f%% tolerance\n",
                compared, unreported, sumRatio / compared, outside, ai::kPreflightInputTolerance * 100);
    std::printf("budget_estimate_vs_recorded_check: deviation reported: the provider counted more input tokens than the preflight "
                "estimate in %d of %d requests (largest excess %.1f%%; largest shortfall %.1f%%): the estimate is not an upper bound\n",
                above, compared, maxExcess * 100, maxShortfall * 100);
    EV_CHECK(outside == 0);

    // 3. The current estimator reproduces the recorded estimates of first requests (when the bench prompt is unchanged).
    auto result = Json::parse(resultText);
    EV_CHECK(result.ok());
    std::string recordedSha;
    {
        const Json& r = result.value();
        if (r["budget"].isObject()) recordedSha = r["budget"]["system_prompt_sha256"].asString();
        if (recordedSha.empty() && r["real"].isObject()) recordedSha = r["real"]["budget"]["system_prompt_sha256"].asString();
    }
    if (recordedSha.empty()) {
        // The hash may sit deeper (merged report): search the text.
        const auto at = resultText.find("\"system_prompt_sha256\"");
        if (at != std::string::npos) {
            const auto q1 = resultText.find('"', resultText.find(':', at) + 1);
            const auto q2 = resultText.find('"', q1 + 1);
            if (q1 != std::string::npos && q2 != std::string::npos) recordedSha = resultText.substr(q1 + 1, q2 - q1 - 1);
        }
    }
    EV_CHECK(recordedSha.size() == 64);
    const std::string currentSha = sha256Hex(bench::realArmSystemPrompt());
    const bool samePrompt = currentSha == recordedSha;
    if (!samePrompt)
        std::printf("budget_estimate_vs_recorded_check: the bench system prompt changed since MG-286 (recorded %s, current %s): "
                    "first requests are rebuilt with a system prompt of the recorded length\n", recordedSha.c_str(), currentSha.c_str());
    {
        std::string promptsText;
        EV_CHECK(readFile(root + "/docs/lab/engineering/protocol/prompts/tuning.json", &promptsText));
        auto set = bench::loadPromptSet(promptsText, "", bench::PromptMode::Development);
        EV_CHECK(set.ok());
        std::map<std::string, bench::Prompt> byId;
        for (const auto& p : set.value().prompts) byId[p.id] = p;
        std::size_t next = 0;
        int rebuilt = 0, matched = 0;
        for (const auto& c : cells) {
            const int requests = static_cast<int>(c["requests"].asInt());
            if (requests <= 0) continue;
            EV_CHECK(next + static_cast<std::size_t>(requests) <= order.size());
            const Pair& first = pairs[order[next]];
            next += static_cast<std::size_t>(requests);
            const std::string arm = c["arm"].asString();
            if (arm != "claude-direct-mgl" && arm != "claude-tools") continue;
            EV_CHECK(first.turns == 1);
            EV_CHECK(first.toolsOffered == (arm == "claude-tools" ? 2 : 0));
            const auto it = byId.find(c["prompt"].asString());
            EV_CHECK(it != byId.end());
            CapturingProvider cap;
            bench::BenchConfig cfg;
            bench::RealArmBudget budget;
            bench::Cell cell;
            (void)bench::generateRealArm(arm, it->second, static_cast<std::uint64_t>(c["seed"].asInt()), cfg, budget, cap, &cell);
            EV_CHECK(!cap.seen.empty());
            ai::StructuredRequest req = cap.seen.front();
            EV_CHECK(req.turns.size() == 1);
            if (!samePrompt) req.system.assign(static_cast<std::size_t>(first.systemChars), 'x');
            EV_CHECK(static_cast<std::int64_t>(req.system.size()) == first.systemChars);
            ++rebuilt;
            const auto est = ai::preflightEstimate(req, {}, req.model).inputTokens;
            if (est == first.estimate) ++matched;
            else
                std::printf("budget_estimate_vs_recorded_check: %s %s %lld: current estimate %lld, recorded %lld\n", arm.c_str(),
                            it->first.c_str(), static_cast<long long>(c["seed"].asInt()), static_cast<long long>(est),
                            static_cast<long long>(first.estimate));
        }
        EV_CHECK(next == order.size());
        std::printf("budget_estimate_vs_recorded_check: first requests rebuilt %d, recorded estimate reproduced by the current "
                    "preflight %d\n", rebuilt, matched);
        EV_CHECK(rebuilt > 0);
        EV_CHECK(matched == rebuilt);
    }
    std::printf("budget_estimate_vs_recorded_check: OK\n");
    return 0;
}
