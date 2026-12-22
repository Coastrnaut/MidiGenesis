// MG-2520 (R8-247, extends MG-463). Mode "attribution" (backlog.r8_247.ac01): a period's counted cost is split by each
// attempt row's cost source into reported usage, the reservation's worst case and attempts with an unknown cost (counted,
// never zero); released rows count nowhere; open rows and a completed attempt without reported usage sit in the
// reservation bucket. Planted fault: the MG-463 two-bucket fold (every priced row as reported usage) is refused by the
// same assertions. Mode "denominator" (backlog.r8_247.ac02): the cost per completed attempt, a lower bound with an unknown
// cost and "none" with no completed attempt. Rows are built by hand (no store). Registered in tests/privacy_provider.cmake.
// No network, no spend. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/cost_token_view.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::ws;

namespace {
CostAttemptRow row(AttemptState state, CostSource source, std::optional<std::int64_t> micros, std::string failure = {}) {
    CostAttemptRow r;
    r.record.state = state;
    r.record.failureCode = std::move(failure);
    r.costSource = source;
    r.charge.costMicros = micros;
    r.charge.requests = source == CostSource::None ? 0 : 1;
    return r;
}

CostTokenView view(std::vector<CostAttemptRow> rows) {
    CostTokenView v;
    v.label = "test-period";
    v.budgetExists = true;
    v.currency = "USD";
    v.attempts = std::move(rows);
    return v;
}

struct Expect {
    std::int64_t reported, reserved;
    int reportedN, reservedN, unknownN;
};
const char* bucketProblem(const CostAttribution& a, const Expect& e) {
    if (a.reportedMicros != e.reported || a.reportedAttempts != e.reportedN) return "reported-usage bucket wrong";
    if (a.reservedMicros != e.reserved || a.reservedAttempts != e.reservedN) return "reservation bucket wrong";
    if (a.unknownAttempts != e.unknownN) return "unknown-cost count wrong";
    return nullptr;
}

// The story 1 rows plus an open row and a completed attempt without reported usage (analysis C1).
std::vector<CostAttemptRow> story1() {
    return {row(AttemptState::Completed, CostSource::Estimate, 300000),
            row(AttemptState::Uncertain, CostSource::ReservedEstimate, 500000),
            row(AttemptState::Completed, CostSource::Unknown, std::nullopt),
            row(AttemptState::FailedUnsent, CostSource::None, std::nullopt, "budget.limit"),
            row(AttemptState::Reserved, CostSource::ReservedEstimate, 100000),
            row(AttemptState::Completed, CostSource::ReservedEstimate, 200000)};
}

int attribution() {
    const auto a = costAttribution(view(story1()));
    const Expect e{300000, 800000, 1, 3, 1};
    if (const char* p = bucketProblem(a, e)) { std::fprintf(stderr, "attribution: %s\n", p); return 1; }
    CHECK(a.completed == 3 && a.lowerBound);
    CHECK(a.line == "cost by source: 0.30 USD from reported usage (1 attempts), 0.80 USD at the reservation (3 attempts), 1 with an unknown "
                    "cost; at least 0.366666 USD per completed attempt over 3 completed");
    // Planted fault: MG-463 had two buckets, folding every priced row into reported usage.
    CostAttribution planted = a;
    planted.reportedMicros = a.reportedMicros + a.reservedMicros;
    planted.reportedAttempts = a.reportedAttempts + a.reservedAttempts;
    planted.reservedMicros = 0;
    planted.reservedAttempts = 0;
    const char* why = bucketProblem(planted, e);
    CHECK(why != nullptr);
    std::printf("mg2520_cost_attribution_check: OK (attribution; planted two-bucket fold caught: %s)\n", why);
    return 0;
}

int denominator() {
    // Analysis I1: the story 1 core rows with a second completed attempt, no unknown cost.
    std::vector<CostAttemptRow> rows = {row(AttemptState::Completed, CostSource::Estimate, 300000),
                                        row(AttemptState::Uncertain, CostSource::ReservedEstimate, 500000),
                                        row(AttemptState::FailedUnsent, CostSource::None, std::nullopt, "budget.limit"),
                                        row(AttemptState::Completed, CostSource::Estimate, 100000)};
    const auto exact = costAttribution(view(rows));
    CHECK(exact.completed == 2 && !exact.lowerBound && exact.perCompletedMicros && *exact.perCompletedMicros == 450000);
    CHECK(exact.line.find("; 0.45 USD per completed attempt over 2 completed") != std::string::npos);
    // A failed attempt that was sent still costs money but is not completed.
    rows.push_back(row(AttemptState::FailedSent, CostSource::Estimate, 0, "http.500"));
    CHECK(costAttribution(view(rows)).completed == 2);
    // An unknown cost makes the figure a lower bound.
    rows.push_back(row(AttemptState::Completed, CostSource::Unknown, std::nullopt));
    const auto lower = costAttribution(view(rows));
    CHECK(lower.completed == 3 && lower.lowerBound && lower.perCompletedMicros && *lower.perCompletedMicros == 300000);
    CHECK(lower.line.find("; at least 0.30 USD per completed attempt over 3 completed") != std::string::npos);
    // No completed attempt: no division.
    const auto none = costAttribution(view({row(AttemptState::Uncertain, CostSource::ReservedEstimate, 500000)}));
    CHECK(none.completed == 0 && !none.perCompletedMicros);
    CHECK(none.line.find("; none (0 completed)") != std::string::npos);
    std::printf("mg2520_cost_attribution_check: OK (denominator)\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2520_cost_attribution_check, int argc, char** argv) {
    const std::string mode = argc >= 2 ? argv[1] : "";
    if (mode == "attribution") return attribution();
    if (mode == "denominator") return denominator();
    std::fprintf(stderr, "usage: mg2520_cost_attribution_check attribution|denominator\n");
    return 2;
}
