// MG-1372: unreported usage measure, comparison with an independent figure and the record check.
#include "midigenesis/orchestration/usage_measure.h"

namespace mg::orch {

namespace {

bool validSource(const std::string& s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s) {
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' ||
                        c == '-' || c == '_';
        if (!ok) return false;
    }
    return true;
}

}  // namespace

UsageMeasure usageMeasureOf(const SessionUsage& u) {
    UsageMeasure m;
    m.reportedOutputTokens = u.outputTokens;
    m.unreportedCalls = u.unreportedCalls;
    m.outputTokensBound = u.unreportedCalls > 0 ? u.outputTokensBound : u.outputTokens;
    return m;
}

UsageComparison compareUsage(const UsageMeasure& m, const IndependentUsage& i) {
    UsageComparison c;
    c.measure = m;
    c.independent = i.outputTokens;
    c.source = i.source;
    if (!i.outputTokens || *i.outputTokens < 0 || !validSource(i.source))
        c.verdict = "not_available";
    else if (*i.outputTokens < m.reportedOutputTokens)
        c.verdict = "below_reported";
    else if (*i.outputTokens > m.outputTokensBound)
        c.verdict = "above_bound";
    else
        c.verdict = "agrees";
    return c;
}

Json usageComparisonJson(const UsageComparison& c) {
    Json j = Json::object();
    j["verdict"] = c.verdict;
    j["reported_output_tokens"] = c.measure.reportedOutputTokens;
    j["output_tokens_bound"] = c.measure.outputTokensBound;
    j["unreported_calls"] = c.measure.unreportedCalls;
    j["independent_output_tokens"] = c.independent ? Json(*c.independent) : Json();
    j["source"] = c.source;
    return j;
}

std::vector<std::string> usageMeasureProblems(const Json& usage) {
    std::vector<std::string> out;
    if (!usage.isObject() || !usage.contains("unreported_calls")) return out;  // old route: no added keys
    const std::int64_t unreported = usage["unreported_calls"].asInt();
    const std::int64_t reported = usage.contains("output_tokens") ? usage["output_tokens"].asInt() : 0;
    const bool hasBound = usage.contains("output_tokens_bound");
    const std::int64_t bound = hasBound ? usage["output_tokens_bound"].asInt() : 0;
    const bool observedNumber = usage.contains("output_tokens_observed") && usage["output_tokens_observed"].isNumber();
    if (hasBound && bound < reported)  // checked first, so a record below its reported sum names only this code
        out.push_back("bound_below_reported");
    else if (unreported > 0 && (observedNumber || (hasBound && reported >= bound)))
        out.push_back("bound_as_actual");
    return out;
}

}  // namespace mg::orch
