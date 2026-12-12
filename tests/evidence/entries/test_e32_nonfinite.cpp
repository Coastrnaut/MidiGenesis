// evidence.r8_e32_nonfinite: planted, synthetic checks of the E32 non-finite guards (tools/evidence/entries/e32_guards.h)
// and of the canonical JSON writer's non-finite refusal (tools/evidence/canonjson.h). RC1's E32 run of record ended
// not_run "analysis_error: RuntimeError" on a non-finite number that the writer refused without naming where it sat.
// Synthetic numbers only; no recorded run, no studio process.
//   1. empty positive group: RT-C18-1 AUC null, upheld null, status not_estimable with a reason; the result writes.
//   2. empty intended-reuse group: the same with its own reason.
//   3. n = 1 (and n = 0): the t interval is null and the MDE from its NaN SD writes as null.
//   4. k = +inf or -inf (no finite threshold keeps the reuse false-flag rate): k null, k_status infinite, k_reason;
//      a NaN k: k null, k_status not_a_number, k_reason.
//   5. a NaN or inf reaching the canonical writer names its path ("/a/b/1"; "/" for a bare number).
//   6. finite inputs: the guards write the plain numbers and add no status keys.
// Prints "r8_e32_nonfinite: OK" when every check passes; exit 1 otherwise.
#include "canonjson.h"
#include "entries/e32_guards.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace g = mgevidence::entries::e32guards;
using mg::Json;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::cout << "FAIL: " << what << "\n";
    }
}

bool writes(const Json& v) {
    try {
        (void)mgevidence::dumps(v, mgevidence::Form::Pretty);
        return true;
    } catch (const mgevidence::CanonError& e) {
        std::cout << "  canon: " << e.what() << "\n";
        return false;
    }
}

std::string canonMessage(const Json& v, mgevidence::Form form = mgevidence::Form::Pretty) {
    try {
        (void)mgevidence::dumps(v, form);
        return "";
    } catch (const mgevidence::CanonError& e) {
        return e.what();
    }
}

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

void emptyGroups() {
    const Json a = g::rtAuc({}, {0.4, 0.9}, 0.6);
    expect(a["auc_near_duplicate_vs_shared_bible"].isNull() && a["upheld"].isNull() &&
               a["status"].asString() == "not_estimable" && a["reason"].asString() == "no measured positive pair",
           "1: empty positive group gives a null AUC, not_estimable and a reason");
    Json doc = Json::object();
    doc["secondary"] = Json::object();
    doc["secondary"]["rt_c18_1"] = a;
    expect(writes(doc), "1: the result with an empty positive group writes");

    const Json b = g::rtAuc({1.2, 0.8}, {}, 0.6);
    expect(b["auc_near_duplicate_vs_shared_bible"].isNull() && b["upheld"].isNull() &&
               b["status"].asString() == "not_estimable" && b["reason"].asString() == "no measured intended-reuse pair",
           "2: empty reuse group gives a null AUC, not_estimable and a reason");
    expect(writes(b), "2: the RT-C18-1 record with an empty reuse group writes");
}

void smallN() {
    for (const std::vector<double>& vals : {std::vector<double>{0.75}, std::vector<double>{}}) {
        const auto [interval, sd] = g::tInterval(vals);
        Json primary = Json::object();
        primary["interval"] = interval;
        primary["mde"] = g::finiteOrNull(0.52 * sd);
        expect(interval.isNull() && std::isnan(sd) && primary["mde"].isNull() && writes(primary),
               "3: n = " + std::to_string(vals.size()) + " gives a null interval and a null MDE that write");
    }
}

void infiniteThreshold() {
    Json o = Json::object();
    o["fold"] = Json("A");
    g::writeThreshold(o, std::numeric_limits<double>::infinity(), "A", 0.05);
    expect(o["k"].isNull() && o["k_status"].asString() == "infinite" &&
               o["k_reason"].asString().find("fold A") != std::string::npos &&
               o["k_reason"].asString().find("0.05") != std::string::npos,
           "4: k = inf writes k null, k_status infinite and a reason naming the fold and the rate");
    Json m = Json::object();
    g::writeThreshold(m, -std::numeric_limits<double>::infinity(), "B", 0.05);
    expect(m["k"].isNull() && m["k_status"].asString() == "infinite" &&
               m["k_reason"].asString().find("fold B") != std::string::npos,
           "4: k = -inf writes k null, k_status infinite and a reason");
    Json nn = Json::object();
    g::writeThreshold(nn, std::nan(""), "A", 0.05);
    expect(nn["k"].isNull() && nn["k_status"].asString() == "not_a_number" && nn["k_reason"].isString() && writes(nn),
           "4: a NaN k writes k null, k_status not_a_number and a reason");
    Json doc = Json::object();
    doc["thresholds"] = Json::object();
    doc["thresholds"]["A"] = o;
    expect(writes(doc), "4: the thresholds with k = inf write");
}

void canonPath() {
    const double nan = std::nan("");
    const double inf = std::numeric_limits<double>::infinity();
    Json doc = Json::object();
    doc["a"] = Json::object();
    doc["a"]["b"] = Json(mg::JsonArray{Json(1.0), Json(nan)});
    doc["z"] = Json(2.0);
    for (auto form : {mgevidence::Form::Pretty, mgevidence::Form::Compact, mgevidence::Form::Indent1}) {
        const std::string m = canonMessage(doc, form);
        expect(endsWith(m, " at /a/b/1") && m.find("non-finite number (Python allow_nan=False)") == 0,
               std::string("5: a NaN names its path in form ") + mgevidence::formName(form) + ": " + m);
    }
    Json t = Json::object();
    t["primary"] = Json::object();
    t["primary"]["thresholds"] = Json::object();
    t["primary"]["thresholds"]["A"] = Json(inf);
    const std::string mi = canonMessage(t);
    expect(endsWith(mi, " at /primary/thresholds/A"), "5: an inf names its path: " + mi);
    const std::string mr = canonMessage(Json(-inf));
    expect(endsWith(mr, " at /"), "5: a bare non-finite number names the root: " + mr);
    expect(canonMessage(Json(mg::JsonArray{Json(0.5), Json(1.0)})).empty(), "5: finite numbers still write");
}

void finiteUnchanged() {
    const Json a = g::rtAuc({0.9, 1.4}, {0.2, 0.5}, 0.6);
    expect(a["auc_near_duplicate_vs_shared_bible"].isNumber() && a["upheld"].isBool() && !a.contains("status") &&
               !a.contains("reason"),
           "6: finite AUC writes the number and no status keys");
    Json o = Json::object();
    g::writeThreshold(o, 1.25, "B", 0.05);
    expect(o["k"].isNumber() && o["k"].asDouble() == 1.25 && !o.contains("k_status"), "6: finite k written as is");
    const auto [interval, sd] = g::tInterval({0.5, 1.0, 0.75});
    expect(interval.isArray() && interval.size() == 2 && std::isfinite(sd), "6: n = 3 gives a two-sided interval");
    expect(g::finiteOrNull(0.25).isNumber() && g::finiteOrNull(std::nan("")).isNull(), "6: finiteOrNull");
}

}  // namespace

int main() {
    emptyGroups();
    smallN();
    infiniteThreshold();
    canonPath();
    finiteUnchanged();
    if (failures) {
        std::cout << "r8_e32_nonfinite: " << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "r8_e32_nonfinite: OK\n";
    return 0;
}
