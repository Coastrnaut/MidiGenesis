// evidence.e31_empty_arm (MG-1136, research rulings section 46, proposal b63 P3): planted, synthetic checks of the
// E31 summary helper (tools/evidence/entries/e31_summary.h) that replaced the empty-to-0 mean.
//   C1. an arm with no order percentile: the field is null, one no_source entry {field, n 0, reason}.
//   C2. percentiles {0.2, 0.4}: 0.3, as before.
//   C3. an arm with no ok cells: relations_pass and duplicate_flags_per_album both null and both listed, in write order.
//   C5. every relation fails (values all 0.0): 0.0, not null, not listed (a real zero stays distinct from no source).
//   B.  byte identity: for non-empty inputs the canonical bytes equal those of Json(mean(values)); with nothing empty
//       the secondary object gets no no_source key, so its bytes are unchanged.
// The analysis-level case (every A `auto log` refused) is E31-M1136-2 in the E31 research test (test_e31.cpp). Synthetic numbers only.
// Prints "e31_empty_arm: OK" when every check passes; exit 1 otherwise.
#include "canonjson.h"
#include "entries/e31_summary.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <iostream>
#include <string>
#include <vector>

namespace s = mgevidence::entries::e31summary;
using mg::Json;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << what << "\n";
    }
}

std::string bytes(const Json& v) { return mgevidence::dumps(v, mgevidence::Form::Pretty); }

bool entryIs(const Json& e, const std::string& field) {
    return e["field"].asString() == field && e["n"].isInt() && e["n"].asInt() == 0 && e["reason"].asString() == s::kNoSourceReason &&
           e.asObject().size() == 3;
}

void c1() {
    s::NoSource ns;
    const Json a = ns.meanOrNull("order_percentile.A_chosen", {});
    expect(a.isNull(), "C1: empty A percentiles give null");
    expect(ns.entries().size() == 1 && entryIs(ns.entries().asArray()[0], "order_percentile.A_chosen"),
           "C1: one no_source entry for order_percentile.A_chosen with n 0");
    Json secondary = Json::object();
    secondary["order_percentile"] = Json::object();
    secondary["order_percentile"]["A_chosen"] = a;
    ns.writeInto(secondary);
    expect(secondary.contains("no_source") && secondary["no_source"].size() == 1, "C1: secondary.no_source written");
    expect(bytes(secondary).find("\"A_chosen\": null") != std::string::npos, "C1: A_chosen written as null, not 0");
}

void c2() {
    s::NoSource ns;
    const Json a = ns.meanOrNull("order_percentile.A_chosen", {0.2, 0.4});
    expect(a.isNumber() && a.asDouble() == mg::xstats::mean({0.2, 0.4}) && ns.empty(), "C2: {0.2, 0.4} gives the plain mean");
}

void c3() {
    s::NoSource ns;
    const Json rp = ns.meanOrNull("conformance.C.relations_pass", {});
    const Json df = ns.meanOrNull("conformance.C.duplicate_flags_per_album", {});
    const Json other = ns.meanOrNull("conformance.B.relations_pass", {1.0, 0.5});
    expect(rp.isNull() && df.isNull() && other.isNumber(), "C3: the empty arm's fields are null, the other arm's are not");
    expect(ns.entries().size() == 2 && entryIs(ns.entries().asArray()[0], "conformance.C.relations_pass") &&
               entryIs(ns.entries().asArray()[1], "conformance.C.duplicate_flags_per_album"),
           "C3: both fields listed in write order");
}

void c5() {
    s::NoSource ns;
    const Json z = ns.meanOrNull("conformance.A.relations_pass", {0.0, 0.0, 0.0});
    expect(z.isNumber() && z.asDouble() == 0.0 && ns.empty(), "C5: a real 0.0 stays 0.0 and is not listed");
}

void byteIdentity() {
    const std::vector<std::vector<double>> sets = {{0.3}, {0.2, 0.4}, {1.0, 0.5, 0.25}, {0.0}, {40.0, 10.0, 70.0},
                                                   {0.1, 0.2, 0.7000000000000001}, {66.0, 64.0}};
    s::NoSource ns;
    for (const auto& v : sets) {
        const Json before = Json(mg::xstats::mean(v));
        const Json after = ns.meanOrNull("f", v);
        expect(bytes(after) == bytes(before), "B: same canonical bytes as the plain mean for " + bytes(before));
    }
    Json secondary = Json::object();
    secondary["b_c_by_construction"] = Json(true);
    const std::string was = bytes(secondary);
    ns.writeInto(secondary);
    expect(ns.empty() && bytes(secondary) == was, "B: nothing empty -> no no_source key, bytes unchanged");
}

}  // namespace

int main() {
    c1();
    c2();
    c3();
    c5();
    byteIdentity();
    if (failures) {
        std::cout << "e31_empty_arm: " << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "e31_empty_arm: OK\n";
    return 0;
}
