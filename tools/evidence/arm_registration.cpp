// MG-1340 (CAP-0054): `mg_evidence arm-registration check`
// (specs/1340-mg-1340-privacy-provider-evaluation-metric-catalog-and-calibration-r/contracts/arm-registration-check.md).
// Checks the paid tool's dry run of a one-shot arm against the researcher's registration before any paid send: the same
// arm, model and effort, no repair turn, exactly k plans per registered brief with distinct seeds, no unregistered brief,
// a real no-send dry run, and a run worst that equals both the cell sum and the registered worst within the paid tool's
// own micro-dollar rounding and stays under the cap. Reads exactly the two named files and writes only --out; starts no
// program, opens no network connection and reads no environment variable or credential.
#include "canonjson.h"
#include "cli.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/core/json.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace mgevidence {

namespace {

constexpr const char* kRegistrationSchema = "mg.evidence.arm_registration/1";
constexpr const char* kDryRunSchema = "mg.real.dry_run/1";
constexpr const char* kSchema = "mg.evidence.arm_registration_check/1";

// The paid tool's rounding of a USD amount to micro-dollars (worstMicrosOf, tests/tools/real_validation.cpp:471).
std::int64_t micros(double usd) { return static_cast<std::int64_t>(std::ceil(usd * 1e6 - 1e-6)); }

[[noreturn]] void malformed(const std::string& what) {
    throw EvidenceError(kExitIo, "evidence.arm_registration.malformed", what);
}

mg::Json readObject(const std::string& path, const char* what) {
    const auto bytes = readBytes(pathFromUtf8(path));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read the ") + what + " file");
    const auto j = parseJson(*bytes);
    if (!j || !j->isObject()) malformed(std::string("the ") + what + " file is not a JSON object");
    return *j;
}

bool finiteNumber(const mg::Json& v) { return v.isNumber() && std::isfinite(v.asDouble()); }

struct Registration {
    std::string arm, model, effort;
    std::int64_t k = 0;
    std::vector<std::string> briefs;
    double registeredWorst = 0, cap = 0;
};

Registration readRegistration(const mg::Json& r) {
    Registration g;
    if (r["schema"].asString() != kRegistrationSchema) malformed(std::string("schema: must be ") + kRegistrationSchema);
    for (const char* f : {"arm", "model", "effort"})
        if (!r[f].isString() || r[f].asString().empty()) malformed(std::string(f) + ": a non-empty text is required");
    g.arm = r["arm"].asString();
    g.model = r["model"].asString();
    g.effort = r["effort"].asString();
    if (!r["k"].isInt() || r["k"].asInt() < 1 || r["k"].asInt() > 100) malformed("k: an integer 1..100 is required");
    g.k = r["k"].asInt();
    if (!r["briefs"].isArray() || r["briefs"].asArray().empty() || r["briefs"].asArray().size() > 200)
        malformed("briefs: 1..200 brief ids are required");
    std::set<std::string> seen;
    for (const auto& b : r["briefs"].asArray()) {
        if (!b.isString() || b.asString().empty()) malformed("briefs: every id must be a non-empty text");
        if (!seen.insert(b.asString()).second) malformed("briefs: id repeated: " + b.asString());
        g.briefs.push_back(b.asString());
    }
    if (!r["repairs"].isInt() || r["repairs"].asInt() != 0) malformed("repairs: must be 0 for a one-shot arm");
    if (!finiteNumber(r["registered_worst_usd"]) || r["registered_worst_usd"].asDouble() < 0)
        malformed("registered_worst_usd: a finite number >= 0 is required");
    if (!finiteNumber(r["cap_usd"]) || r["cap_usd"].asDouble() <= 0) malformed("cap_usd: a finite number > 0 is required");
    g.registeredWorst = r["registered_worst_usd"].asDouble();
    g.cap = r["cap_usd"].asDouble();
    return g;
}

void readDryRun(const mg::Json& d) {
    if (d["schema"].asString() != kDryRunSchema) malformed(std::string("dry run schema: must be ") + kDryRunSchema);
    if (!d["cells"].isArray() || d["cells"].asArray().empty()) malformed("dry run cells: a non-empty list is required");
    for (const auto& c : d["cells"].asArray())
        if (!c.isObject() || !c["prompt"].isString() || !c["arm"].isString() || !finiteNumber(c["worst_usd"]) ||
            !c.contains("seed"))
            malformed("dry run cells: every cell needs prompt, arm, seed and a finite worst_usd");
    if (!finiteNumber(d["run_worst_usd"])) malformed("dry run run_worst_usd: a finite number is required");
}

struct Reasons {
    mg::JsonArray list;
    std::vector<std::string> codes;
    void add(const std::string& rule, const std::string& message) { add(rule, message, mg::Json::object()); }
    void add(const std::string& rule, const std::string& message, mg::Json extra) {
        const std::string code = "evidence.arm_registration." + rule;
        if (codes.empty() || codes.back() != code) codes.push_back(code);
        mg::Json r = mg::Json::object();
        r["code"] = code;
        for (const auto& [k, v] : extra.asObject()) r[k] = v;
        r["message"] = message;
        list.push_back(r);
    }
};

Outcome runCheck(const Args& a) {
    const auto regPath = a.value("registration");
    const auto dryPath = a.value("dry-run");
    if (!regPath || regPath->empty() || !dryPath || dryPath->empty())
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--registration FILE and --dry-run FILE are required");
    const mg::Json regDoc = readObject(*regPath, "registration");
    const mg::Json dry = readObject(*dryPath, "dry run");
    const Registration g = readRegistration(regDoc);
    readDryRun(dry);
    const auto& cells = dry["cells"].asArray();
    const auto cellCount = static_cast<std::int64_t>(cells.size());

    Reasons why;
    // R1..R4: a real no-send bench dry run that the paid tool accepted.
    if (dry["command"].asString() != "bench") why.add("command", "the dry run is not of the bench command");
    if (dry["mock"].asBool()) why.add("mock", "the dry run is mock-labelled");
    bool sent = !dry["sent"].isInt() || dry["sent"].asInt() != 0;
    if (dry["transport_spy"].isObject())
        for (const auto& [name, n] : dry["transport_spy"].asObject())
            if (!n.isInt() || n.asInt() != 0) sent = true;
    if (sent) why.add("not_dry", "the dry run sent a request or touched the transport");
    if (dry["verdict"].asString() != "accepted") why.add("verdict", "the dry run's verdict is not accepted");
    // R5, R6: the registered model and effort; no repair turn.
    if (dry["model"].asString() != g.model || dry["effort"].asString() != g.effort)
        why.add("model", "model or effort differs from the registration");
    if (!dry["repairs"].isInt() || dry["repairs"].asInt() != 0) why.add("repairs", "the dry run allows repair turns");
    // R7: one arm.
    for (const auto& c : cells)
        if (c["arm"].asString() != g.arm) {
            why.add("arm", "cell " + c["cell"].dump() + " is of another arm");
            break;
        }
    // R8..R10: exactly k plans per registered brief, distinct seeds, no other brief.
    const std::set<std::string> registered(g.briefs.begin(), g.briefs.end());
    std::map<std::string, std::int64_t> perBrief;
    std::map<std::string, std::set<std::string>> seeds;
    std::set<std::string> repeated, unregistered;
    for (const auto& c : cells) {
        const std::string p = c["prompt"].asString();
        if (!registered.count(p)) {
            unregistered.insert(p);
            continue;
        }
        ++perBrief[p];
        if (!seeds[p].insert(c["seed"].dump()).second) repeated.insert(p);
    }
    for (const auto& p : unregistered) {
        mg::Json x = mg::Json::object();
        x["brief"] = p;
        why.add("brief_unregistered", "brief " + p + " is not registered", x);
    }
    for (const auto& b : g.briefs) {
        const std::int64_t found = perBrief.count(b) ? perBrief.at(b) : 0;
        if (found != g.k) {
            mg::Json x = mg::Json::object();
            x["brief"] = b;
            x["found"] = found;
            x["expected"] = g.k;
            why.add("plan_count", "brief " + b + ": " + std::to_string(found) + " plans, expected " + std::to_string(g.k), x);
        }
    }
    for (const auto& b : g.briefs)
        if (repeated.count(b)) {
            mg::Json x = mg::Json::object();
            x["brief"] = b;
            why.add("seed_repeat", "brief " + b + " repeats a seed", x);
        }
    // R11..R13: the money, in the paid tool's micro-dollars; each cell may round up by one.
    const std::int64_t run = micros(dry["run_worst_usd"].asDouble());
    std::int64_t sum = 0;
    for (const auto& c : cells) sum += micros(c["worst_usd"].asDouble());
    const std::int64_t reg = micros(g.registeredWorst), cap = micros(g.cap);
    if (std::llabs(run - sum) > cellCount) why.add("budget_sum", "the run worst differs from the sum of the cells' worst");
    if (std::llabs(run - reg) > cellCount) why.add("budget_registration", "the run worst differs from the registered worst");
    if (run > cap) why.add("budget_cap", "the run worst is above the cap");

    const bool accepted = why.list.empty();
    mg::Json r = mg::Json::object();
    r["schema"] = kSchema;
    r["verdict"] = accepted ? "accepted" : "refused";
    r["arm"] = g.arm;
    r["k"] = g.k;
    r["briefs"] = static_cast<std::int64_t>(g.briefs.size());
    r["cells"] = cellCount;
    mg::Json per = mg::Json::object();  // brief -> cell count (canonical JSON sorts the keys)
    for (const auto& b : g.briefs) per[b] = perBrief.count(b) ? perBrief.at(b) : std::int64_t{0};
    r["per_brief"] = per;
    r["run_worst_micros"] = run;
    r["cell_sum_micros"] = sum;
    r["registered_worst_micros"] = reg;
    r["cap_micros"] = cap;
    r["reasons"] = mg::Json(why.list);

    if (const auto out = a.value("out"))
        if (!atomicWrite(pathFromUtf8(*out), dumps(r, Form::Compact) + "\n"))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the --out file");

    std::string text;
    if (accepted) {
        text = "arm registration accepted: " + std::to_string(g.briefs.size()) + " briefs x " + std::to_string(g.k) +
               " plans, worst " + dumps(mg::Json(g.registeredWorst), Form::Compact) + " USD, cap " +
               dumps(mg::Json(g.cap), Form::Compact) + " USD\n";
    } else {
        text = "arm registration refused: ";
        for (std::size_t i = 0; i < why.codes.size(); ++i) text += (i ? ", " : "") + why.codes[i];
        text += "\n";
        for (const auto& x : why.list) text += "  " + x["code"].asString() + ": " + x["message"].asString() + "\n";
    }
    Outcome o = Outcome::ok(r);
    o.text = text;
    if (!accepted) o.exit = kExitRefused;
    return o;
}

}  // namespace

Command armRegistrationCommand() {
    Command c;
    c.name = "arm-registration check";
    c.summary = "check a paid arm's dry run against its registration before any send (MG-1340)";
    c.schema = kSchema;
    c.usage = "--registration FILE --dry-run FILE [--out FILE] [--json]";
    c.valueOptions = {"registration", "dry-run", "out"};
    c.run = runCheck;
    return c;
}

}  // namespace mgevidence
