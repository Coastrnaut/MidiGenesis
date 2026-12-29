// MG-3066 (additions to MG-722) backlog.mg3066.ac01_max_seconds_incomplete: `studio validity metamorphic --max-seconds N`
// stops before the pair that starts at or after N seconds; every pair not run is skipped with reason time_budget, the
// result carries time_budget {max_seconds, stopped, pairs_not_run} and the outcome is incomplete (violations still
// win). A test-only elapsed-time source makes the stop point exact. Without the option the output is unchanged.
// Planted fault: with the budget ignored, case (a) runs every pair and reports pass. Qt-free, in process, offline.
// Prints "validity_budget_check: OK" on success.
#include "mg_test_main.h"

#include <cstdio>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "studio_core.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

namespace st = mg::studio;
using mg::Json;

namespace {

struct Run {
    int code = -1;
    std::string out;
    Json result;
};

Run studio(std::vector<std::string> args, const std::string& input = {}) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    st::Host host;
    host.program = "validity_budget_check";
    std::ostringstream out, err;
    std::istringstream in(input);
    Run r;
    r.code = st::run(args, host, out, err, in, st::builtinRegistry());
    r.out = out.str() + err.str();
    auto j = Json::parse(out.str());
    if (j.ok()) r.result = j.value()["result"];
    return r;
}

// Elapsed seconds 0 for the first `allowed` checks, then far past any budget.
void allowPairs(int allowed) {
    auto calls = std::make_shared<int>(0);
    st::setValidityElapsedForTest([calls, allowed] { return (*calls)++ < allowed ? 0.0 : 1e9; });
}

int countReason(const Json& skipped, const std::string& reason) {
    int n = 0;
    for (std::size_t i = 0; i < skipped.size(); ++i)
        if (skipped.asArray()[i]["reason"].asString() == reason) ++n;
    return n;
}

}  // namespace

MG_TEST_MAIN(validity_budget_check) {
    const std::vector<std::string> census = {"validity", "metamorphic", "--metrics", "harmony.scale_alignment,melody.range_usage",
                                             "--cases", "5", "--seed", "11"};
    // Baseline without the option: N runs, no time_budget key, byte-identical twice (US2).
    auto base = studio(census);
    CHECK_MSG(base.code == 0, base.out);
    const int n = static_cast<int>(base.result["runs"].size());
    CHECK_MSG(n >= 4, base.out);
    CHECK(!base.result.contains("time_budget"));
    CHECK(countReason(base.result["skipped"], "time_budget") == 0);
    auto again = studio(census);
    CHECK(again.out == base.out);

    // (a) the budget runs out after 3 pairs
    allowPairs(3);
    auto args = census;
    args.insert(args.end(), {"--max-seconds", "5"});
    auto a = studio(args);
    st::setValidityElapsedForTest({});
    CHECK_MSG(a.code == 0, a.out);
    CHECK_MSG(a.result["runs"].size() == 3, a.out);
    CHECK(countReason(a.result["skipped"], "time_budget") == n - 3);
    CHECK(a.result["time_budget"]["max_seconds"].asInt() == 5);
    CHECK(a.result["time_budget"]["stopped"].asBool());
    CHECK(a.result["time_budget"]["pairs_not_run"].asInt() == n - 3);
    CHECK_MSG(a.result["outcome"].asString() == (base.result["outcome"].asString() == "violations" &&
                                                         a.result["totals"]["violation_pairs"].asInt() > 0
                                                     ? "violations"
                                                     : "incomplete"),
              a.out);
    // the pairs that ran are the first three of the baseline, in order
    for (std::size_t i = 0; i < 3; ++i) {
        CHECK(a.result["runs"].asArray()[i]["metric"].asString() == base.result["runs"].asArray()[i]["metric"].asString());
        CHECK(a.result["runs"].asArray()[i]["relation"].asString() == base.result["runs"].asArray()[i]["relation"].asString());
    }

    // (b) a zero budget runs nothing (real clock)
    auto zero = census;
    zero.insert(zero.end(), {"--max-seconds", "0"});
    auto b = studio(zero);
    CHECK_MSG(b.code == 0, b.out);
    CHECK(b.result["runs"].size() == 0);
    CHECK(countReason(b.result["skipped"], "time_budget") == n);
    CHECK(b.result["outcome"].asString() == "incomplete");
    CHECK(b.result["time_budget"]["pairs_not_run"].asInt() == n);

    // (c) an ample budget changes nothing but the record
    auto ample = census;
    ample.insert(ample.end(), {"--max-seconds", "86400"});
    auto c = studio(ample);
    CHECK_MSG(c.code == 0, c.out);
    CHECK(c.result["runs"].dump() == base.result["runs"].dump());
    CHECK(c.result["outcome"].asString() == base.result["outcome"].asString());
    CHECK(!c.result["time_budget"]["stopped"].asBool() && c.result["time_budget"]["pairs_not_run"].asInt() == 0);

    // (d) the canary's violating pair runs before the budget stops: outcome violations
    const std::vector<std::string> canary = {"validity", "metamorphic", "--component", "canary", "--relation", "all", "--cases", "20"};
    auto cbase = studio(canary);
    CHECK_MSG(cbase.code == 0 && cbase.result["outcome"].asString() == "violations", cbase.out);
    int violating = -1;
    for (std::size_t i = 0; i < cbase.result["runs"].size(); ++i)
        if (cbase.result["runs"].asArray()[i]["violations"].asInt() > 0) { violating = static_cast<int>(i); break; }
    CHECK(violating >= 0);
    const int canaryRuns = static_cast<int>(cbase.result["runs"].size());
    allowPairs(violating + 1);
    auto cargs = canary;
    cargs.insert(cargs.end(), {"--max-seconds", "1"});
    auto d = studio(cargs);
    st::setValidityElapsedForTest({});
    CHECK_MSG(d.code == 0 && d.result["outcome"].asString() == "violations", d.out);
    CHECK(d.result["time_budget"]["pairs_not_run"].asInt() == canaryRuns - violating - 1);

    // (e) values outside 0..86400 are refused before anything runs
    for (const std::string bad : {"86401", "-1", "1.5", "abc"}) {
        auto e = census;
        e.insert(e.end(), {"--max-seconds", bad});
        auto r = studio(e);
        // "-1" may be read as an option by the parser; any usage refusal (exit 2) is a refusal before anything runs
        CHECK_MSG(r.code == 2 && (bad == "-1" || r.out.find("studio.usage.max_seconds") != std::string::npos), bad + ": " + r.out);
    }

    // (f) FR-002a: a request document takes the same budget as the parameter max_seconds, with the same result as the option
    const auto request = [](const std::string& seconds) {
        return R"({"command":"validity metamorphic","params":{"metrics":"harmony.scale_alignment,melody.range_usage","cases":"5","max_seconds":")" + seconds + "\"}}";
    };
    allowPairs(3);
    auto f = studio({"--request", "-", "--seed", "11"}, request("5"));
    st::setValidityElapsedForTest({});
    CHECK_MSG(f.code == 0, f.out);
    CHECK_MSG(f.result["skipped"].dump() == a.result["skipped"].dump() && f.result["runs"].dump() == a.result["runs"].dump(), f.out);
    CHECK_MSG(f.result["time_budget"].dump() == a.result["time_budget"].dump() && f.result["outcome"].dump() == a.result["outcome"].dump(), f.out);
    auto over = studio({"--request", "-", "--seed", "11"}, request("86401"));
    CHECK_MSG(over.code == 2 && over.out.find("studio.usage.max_seconds") != std::string::npos, over.out);
    // the pairs not run are listed in the order they would have run (the rest of the baseline)
    std::vector<std::string> left, rest;
    for (std::size_t i = 0; i < a.result["skipped"].size(); ++i) {
        const Json& s = a.result["skipped"].asArray()[i];
        if (s["reason"].asString() == "time_budget") left.push_back(s["metric"].asString() + " " + s["relation"].asString());
    }
    for (std::size_t i = 3; i < base.result["runs"].size(); ++i) {
        const Json& s = base.result["runs"].asArray()[i];
        rest.push_back(s["metric"].asString() + " " + s["relation"].asString());
    }
    CHECK_MSG(left == rest, a.out);
    std::printf("validity_budget_check: OK\n");
    return 0;
}
