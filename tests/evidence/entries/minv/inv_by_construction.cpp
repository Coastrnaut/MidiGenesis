// evidence.r8_inv_by_construction (Round 8 MG-1016, F31-B, R8F31-AC05): when E31's arm C equals arm B, the B-C
// comparison is reported as by construction, not as an effect. Fixture-fed: E31 recorded dev case `support`
// (tests/r6/e31/recorded.tar.gz) with every arm-C `album links` reply replaced at test time by the arm-B reply of the
// same album and seed; analysed by `mg_evidence entry analyze` as a subprocess (no studio, provider, registered run or
// out/). Hand-written expectations (merged contract, MG-937): the B-C secondary has estimate 0 over the 15 unrelated
// albums, `b_c_by_construction` is true and the primary outcome stays support (INV-BC1); a second analysis of the same
// run gives the same record, canonical JSON byte for byte (INV-BC2: no retrospective edit). Whether the approved
// estimand should instead be not_estimable is an open research decision (spec Assumptions); this test asserts the
// merged contract only. --mutate c-differs skips the reply replacement (the mutant test must fail).
#include "entry_cases.h"
#include "files.h"
#include "report.h"

#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

using r7e::Envelope;

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// Makes every arm-C links reply equal to its arm-B twin; returns the number of replaced calls (0 when unpaired).
std::size_t makeCEqualB(const r7e::fs::path& run) {
    std::map<std::string, int> bCall;               // ws-<album>-<seed> -> arm-B call number
    std::vector<std::pair<int, std::string>> cCall;  // arm-C call number, ws-<album>-<seed>
    for (const auto& row : r7e::Entry::listing(run)) {
        const auto* argv = row.find("argv");
        if (!argv || argv->items.size() < 6 || argv->items[2].text != "album" || argv->items[3].text != "links") continue;
        const std::string ws = argv->items[5].text;
        const int call = std::stoi(r7e::text(row.find("call")));
        if (endsWith(ws, "-B")) bCall[ws.substr(0, ws.size() - 2)] = call;
        if (endsWith(ws, "-C")) cCall.emplace_back(call, ws.substr(0, ws.size() - 2));
    }
    if (cCall.empty() || cCall.size() != bCall.size()) return 0;
    for (const auto& [call, key] : cCall) {
        const auto twin = bCall.find(key);
        if (twin == bCall.end()) return 0;
        r7e::Entry::setCall(run, call, r7e::Entry::callBytes(run, twin->second), 0);
    }
    return cCall.size();
}

}  // namespace

MG_TEST_MAIN_ARGS(r8_inv_by_construction, int argc, char** argv) {
    const r7e::Args a = r7e::parseArgs(argc, argv, "e31");
    mgh::Report r("r8_inv_by_construction");
    if (!r.check(a.error.empty(), "INV-BC.ARGS", a.error)) return r.finish();
    if (!r.check(a.mutate.empty() || a.mutate == "c-differs", "INV-BC.ARGS", "unknown --mutate " + a.mutate))
        return r.finish();
    r7e::Work work(a.work);
    const r7e::Entry e(a, "E31");
    e.verifyFixtures(r, "INV-BC.F");

    const auto run = e.build("support", "bc");
    const std::size_t replaced = a.mutate == "c-differs" ? 0 : makeCEqualB(run);
    if (a.mutate.empty() && !r.check(replaced > 0, "INV-BC.plant", "every arm-C links call has an arm-B twin"))
        return r.finish();
    const Envelope res = e.analyzeCase("support", run);
    long long n = -1;
    double est = 1.0;
    for (std::size_t i = 0; i < res.count("/result/result/secondaries"); ++i) {
        const std::string at = "/result/result/secondaries/" + std::to_string(i) + "/";
        if (res.str(at + "id") != "B-C") continue;
        n = res.integer(at + "n_units");
        est = res.num(at + "estimate");
    }
    const auto* bc = res.at("/result/result/secondary/b_c_by_construction");
    r.check(res.exit == 0 && res.str("/result/result/outcome") == "support" && n == 15 && est == 0.0 && bc &&
                bc->kind == mgh::JsonValue::Kind::Bool && bc->boolean,
            "INV-BC1", "B = C: B-C estimate 0 over 15 albums, b_c_by_construction true, outcome support: n=" +
                           std::to_string(n) + " " + res.brief());
    const Envelope again = e.analyzeCase("support", run);
    const auto* first = res.at("/result/result");
    const auto* second = again.at("/result/result");
    r.check(first && second && r7e::dump(*first) == r7e::dump(*second), "INV-BC2",
            "the record of a second analysis of the same run is identical");
    return r.finish();
}
