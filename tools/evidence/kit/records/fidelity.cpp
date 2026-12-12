// MG-1044 `kit fidelity` (mg.kit.fidelity/1): the S-8/S9 treatment-fidelity checker. The rules are data
// (mg.kit.fidelity_rules/1, its sha256 given on the command line): the arm map (arm -> mechanism M1..M8, route, optional
// `also` mechanism for the Q sub-arms), per-mechanism required fields and named checks, the required-field lists, the
// S9-6 checks for paid and loopback cells (`global`) and for every arm (`every`), the P06 constants and the flag rate.
// Each named check is one fixed native function below, one per clause item (no expression language). Every ledger
// attempt gets one verdict (a failure never removes an attempt); the per-arm table counts units (first attempts),
// failing units, the rate and the flag (rate above flag_rate). Rules that need the wire log report not_checked
// without --wire-log. Exit 5 evidence.kit.fidelity when any verdict fails (the output file is written first);
// exit 7 evidence.kit.rules_hash / evidence.kit.rules_invalid. Reads records, manifest, plan, pins and rules only.
#include "record.h"

#include "../run/run.h"
#include "canonjson.h"

#include <algorithm>
#include <functional>
#include <sstream>

namespace mgevidence::kit::rec {

namespace {

constexpr const char* kCheckerVersion = "kit-fidelity/1 (MG-1044)";

struct Rules {
    mg::Json doc;
    std::map<std::string, std::string> constants;
    struct ArmRow {
        std::string mechanism, route, also;
    };
    std::map<std::string, ArmRow> arms;
    std::map<std::string, std::vector<std::string>> required, checks;
    std::vector<std::string> global, every, coreRequired, callRequired, paidRequired;
    double flagRate = 0.05;
};

struct Ctx;
using CheckFn = std::function<void(Ctx&)>;

// One attempt being checked.
struct Ctx {
    const Rules& rules;
    const mg::Json& rec;
    const Ledger& ledger;
    const Attempt& at;
    const mg::Json& brief;  // manifest row ({} when absent)
    const mg::Json& pins;
    const Rules::ArmRow& arm;
    std::vector<std::pair<std::string, std::string>> codes;
    void fail(const std::string& code, const std::string& field) {
        const auto p = std::make_pair(code, field);
        if (std::find(codes.begin(), codes.end(), p) == codes.end()) codes.push_back(p);
    }
    std::string s(const char* f) const { return rec[f].isString() ? rec[f].asString() : (rec[f].isInt() ? std::to_string(rec[f].asInt()) : ""); }
    std::int64_t calls() const { return rec["provider_calls"].isInt() ? rec["provider_calls"].asInt() : 0; }
    std::string c(const char* k) const { return rules.constants.count(k) ? rules.constants.at(k) : std::string(); }
    std::vector<std::string> list(const char* f) const {
        std::vector<std::string> v;
        if (rec[f].isArray())
            for (const auto& x : rec[f].asArray()) v.push_back(x.asString());
        else if (rec[f].isString())
            v.push_back(rec[f].asString());
        return v;
    }
    const Attempt* paired() const { return ledger.find(s("paired_attempt_id")); }
    bool refusedWithoutWorkspaceCode() const {
        return rec.contains("refusal_code") && s("status") == "refused" && s("refusal_code").rfind("ws.", 0) != 0;
    }
};

bool isLoopback(const std::string& h) { return h == "localhost" || h == "::1" || h == "[::1]" || h.rfind("127.", 0) == 0; }

void lockIsBrief(Ctx& x) {
    if (x.s("lock_table_sha256") != x.brief["lock_set_sha256"].asString()) x.fail("lock_not_applied", "lock_table_sha256");
}
void lockIsEmpty(Ctx& x) {
    if (x.s("lock_table_sha256") != x.c("empty_lock_sha256")) x.fail("lock_applied", "lock_table_sha256");
}
void noCalls(Ctx& x) {
    if (x.calls() != 0) x.fail("provider_called", "provider_calls");
}
void refusalWorkspace(Ctx& x) {
    if (x.refusedWithoutWorkspaceCode()) x.fail("refusal_code_missing", "refusal_code");
}

const std::map<std::string, CheckFn>& checkTable() {
    static const std::map<std::string, CheckFn> t = {
        {"S9-7.lock", lockIsBrief},
        {"S9-7.refusal", refusalWorkspace},
        {"S9-8.lock", lockIsEmpty},
        {"S9-8.template",
         [](Ctx& x) {
             if (x.s("request_template_sha256") != x.c("template_W")) x.fail("template_mismatch", "request_template_sha256");
         }},
        {"S9-8.request",  // FR-013: W first request = paired S scope-stripped request
         [](Ctx& x) {
             const Attempt* p = x.paired();
             if (!p || !x.rec.contains("first_request_sha256")) return;
             if (x.s("first_request_sha256") != p->merged["scope_stripped_request_sha256"].asString())
                 x.fail("request_differs", "first_request_sha256");
         }},
        {"S9-9.lock", lockIsEmpty},
        {"S9-9.request",
         [](Ctx& x) {
             const Attempt* p = x.paired();
             if (x.s("request_template_sha256") != x.c("template_S")) x.fail("request_differs", "request_template_sha256");
             if (!p || p->merged["brief_id"].asString() != x.s("brief_id")) x.fail("request_differs", "brief_id");
             else if (x.rec.contains("first_request_sha256") && x.s("first_request_sha256") != p->merged["first_request_sha256"].asString())
                 x.fail("request_differs", "first_request_sha256");
         }},
        {"S9-9.refusal", refusalWorkspace},
        {"S9-10.output",
         [](Ctx& x) {
             if (x.s("output_sha256") != x.s("base_sha256")) x.fail("output_not_base", "output_sha256");
         }},
        {"S9-10.calls", noCalls},
        {"S9-11.calls", noCalls},
        {"S9-11.lock", lockIsBrief},
        {"S9-12.host",
         [](Ctx& x) {
             for (const auto& h : x.list("endpoint_host"))
                 if (!isLoopback(h)) x.fail("non_loopback", "endpoint_host");
         }},
        {"S9-12.model",
         [](Ctx& x) {
             for (const auto& m : x.list("model_served"))
                 if (m != x.c("pinned_qwen")) x.fail("model_mismatch", "model_served");
         }},
        {"S9-12a.lock", lockIsBrief},
        {"S9-12a.context",
         [](Ctx& x) {
             const std::string k = x.brief["declared_context_sha256"].asString();
             if (k.empty() || k == x.c("empty_context_sha256")) x.fail("context_empty", "declared_context_sha256");
             else if (x.s("context_sha256") != k) x.fail("context_mismatch", "context_sha256");
         }},
        {"S9-12a.pair",  // C only (route none): the paired B cell has the same brief, seed, locks and scope
         [](Ctx& x) {
             if (x.arm.route != "none") return;
             const Attempt* p = x.paired();
             if (!p) {
                 x.fail("pair_differs", "paired_attempt_id");
                 return;
             }
             for (const char* f : {"brief_id", "brief_seed", "lock_table_sha256", "regen_scope_sha256"})
                 if (!(p->merged[f] == x.rec[f])) x.fail("pair_differs", f);
         }},
        {"S9-12a.d",  // D only (route paid)
         [](Ctx& x) {
             if (x.arm.route != "paid") return;
             if (x.s("request_template_sha256") != x.c("template_D")) x.fail("template_mismatch", "request_template_sha256");
             if (x.refusedWithoutWorkspaceCode()) x.fail("refusal_code_missing", "refusal_code");
         }},
        {"S9-12b.calls", noCalls},
        {"S9-12b.lock", lockIsEmpty},
        {"S9-12b.context",
         [](Ctx& x) {
             if (x.s("context_sha256") != x.c("empty_context_sha256")) x.fail("context_given", "context_sha256");
         }},
        {"S9-12b.scope",
         [](Ctx& x) {
             if (x.s("regen_scope_sha256") != x.brief["whole_song_scope_sha256"].asString()) x.fail("scope_not_whole", "regen_scope_sha256");
         }},
        // S9-6 (global, paid and loopback cells)
        {"S9-6a",
         [](Ctx& x) {
             const std::string pinned = x.s("model_pinned");
             if (x.s("model_requested") != pinned) x.fail("model_mismatch", "model_requested");
             if (x.arm.route == "paid" && pinned != x.pins["model_pinned"].asString()) x.fail("model_mismatch", "model_pinned");
             for (const auto& m : x.list("model_served"))
                 if (m != pinned) x.fail("model_mismatch", "model_served");
         }},
        {"S9-6b",
         [](Ctx& x) {
             if (x.s("effort") != x.pins["effort"].asString()) x.fail("effort_mismatch", "effort");
         }},
        {"S9-6e",
         [](Ctx& x) {
             for (const auto& o : x.ledger.attempts) {
                 if (o.id == x.at.id) break;
                 if (o.status == "uncertain" && o.merged["brief_id"] == x.rec["brief_id"] && o.merged["arm"] == x.rec["arm"] &&
                     o.merged["replicate"] == x.rec["replicate"])
                     x.fail("resend_uncertain", "status");
             }
         }},
        {"S9-6g",
         [](Ctx& x) {
             if (x.rec["repairs"].isInt() && x.rec["repairs"].asInt() > 1) x.fail("repair_limit", "repairs");
         }},
        {"S9-6d",
         [](Ctx& x) {
             for (const char* f : {"protocol_sha256", "release_sha"})
                 if (x.s(f) != x.pins[f].asString()) x.fail("record_pin_mismatch", f);
         }},
        // S9-6c and S9-6f need the plan and the wire log; they are evaluated in the command (names listed here)
        {"S9-6c", [](Ctx&) {}},
        {"S9-6f", [](Ctx&) {}},
    };
    return t;
}

const std::set<std::string> kMechanisms = {"M1", "M2", "M3", "M4", "M5", "M6", "M7", "M8"};
const std::vector<std::string> kPreDispatch = {"lock_table_sha256", "request_template_sha256", "model_requested",  "model_pinned",
                                               "base_sha256",       "brief_seed",              "arm_order_index",  "protocol_sha256",
                                               "release_sha",       "route",                   "context_sha256",   "regen_scope_sha256",
                                               "first_request_sha256", "scope_stripped_request_sha256"};

[[noreturn]] void invalid(const std::string& why) { refuse7("rules_invalid", "the rules file is invalid: " + why); }

std::vector<std::string> strings(const mg::Json& v, const std::string& what) {
    if (!v.isArray()) invalid(what + " must be a list");
    std::vector<std::string> out;
    for (const auto& x : v.asArray()) {
        if (!x.isString() || x.asString().empty()) invalid(what + " holds a non-string");
        out.push_back(x.asString());
    }
    return out;
}

Rules loadRules(const std::string& file, const std::string& wantSha) {
    const auto bytes = readBytes(pathFromUtf8(file));
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.not_found", "cannot read " + file);
    const std::string got = sha256(*bytes);
    if (got != wantSha) refuse7("rules_hash", "the rules file " + file + " has sha256 " + got + ", --rules-sha256 says " + wantSha);
    auto parsed = mg::Json::parse(*bytes);
    if (!parsed.ok() || !parsed.value().isObject()) invalid("not a JSON object");
    Rules R;
    R.doc = parsed.value();
    const mg::Json& d = R.doc;
    if (d["schema"].asString() != "mg.kit.fidelity_rules/1") invalid("schema must be mg.kit.fidelity_rules/1");
    for (const char* k : {"empty_lock_sha256", "empty_context_sha256", "template_S", "template_W", "template_D", "pinned_qwen"}) {
        if (!d["constants"][k].isString() || d["constants"][k].asString().empty()) invalid(std::string("constants.") + k + " is required");
        R.constants[k] = d["constants"][k].asString();
    }
    if (!d["arm_map"].isArray()) invalid("arm_map must be a list");
    for (const auto& row : d["arm_map"].asArray()) {
        Rules::ArmRow a{row["mechanism"].asString(), row["route"].asString(), row["also"].isString() ? row["also"].asString() : ""};
        if (!kMechanisms.count(a.mechanism)) invalid("arm " + row["arm"].asString() + ": mechanism " + a.mechanism + " is outside M1-M8");
        if (!a.also.empty() && !kMechanisms.count(a.also)) invalid("arm " + row["arm"].asString() + ": also " + a.also + " is outside M1-M8");
        if (a.route != "none" && a.route != "paid" && a.route != "loopback") invalid("arm " + row["arm"].asString() + ": route " + a.route);
        if (R.arms.count(row["arm"].asString())) invalid("arm " + row["arm"].asString() + " is listed twice");
        R.arms[row["arm"].asString()] = a;
    }
    if (!d["mechanisms"].isObject()) invalid("mechanisms must be an object");
    for (const auto& [m, body] : d["mechanisms"].asObject()) {
        if (!kMechanisms.count(m)) invalid("mechanism " + m + " is outside M1-M8");
        R.required[m] = strings(body["required"], m + ".required");
        R.checks[m] = strings(body["checks"], m + ".checks");
        for (const auto& c : R.checks[m])
            if (!checkTable().count(c)) invalid("mechanism " + m + ": unknown check " + c);
    }
    R.global = strings(d["global"], "global");
    R.every = strings(d["every"], "every");
    for (const auto& c : R.global)
        if (!checkTable().count(c)) invalid("global: unknown check " + c);
    for (const auto& c : R.every)
        if (!checkTable().count(c)) invalid("every: unknown check " + c);
    R.coreRequired = strings(d["core_required"], "core_required");
    R.callRequired = strings(d["call_required"], "call_required");
    R.paidRequired = strings(d["paid_required"], "paid_required");
    if (!d["flag_rate"].isNumber()) invalid("flag_rate must be a number");
    R.flagRate = d["flag_rate"].asDouble();
    return R;
}

bool emptyValue(const mg::Json& v) {
    return v.isNull() || (v.isString() && v.asString().empty()) || (v.isArray() && v.size() == 0);
}

std::string asText(const mg::Json& v) {
    if (v.isString()) return v.asString();
    if (v.isInt()) return std::to_string(v.asInt());
    return "";
}

}  // namespace

Command fidelityCommand() {
    Command c;
    c.name = "kit fidelity";
    c.summary = "MG-1044: check every attempt of a block against the fidelity rules file (S-8/S9), per-arm table and 5% flag";
    c.schema = "mg.kit.fidelity/1";
    c.usage = "--records DIR --rules FILE --rules-sha256 HEX --manifest FILE --plan FILE --pins FILE [--wire-log FILE] --out FILE";
    c.valueOptions = {"records", "rules", "rules-sha256", "manifest", "plan", "pins", "wire-log", "out"};
    c.run = [](const Args& a) {
        const std::string out = need(a, "out");
        refuseExisting(out);
        const Rules R = loadRules(need(a, "rules"), need(a, "rules-sha256"));
        const Input man = readInput(need(a, "manifest"), 16 * kMaxInputBytes);
        const Input pinsIn = readInput(need(a, "pins"));
        const Input planIn = readInput(need(a, "plan"), 64 * kMaxInputBytes);
        if (man.doc["schema"].asString() != "mg.kit.brief_manifest/1") refuse("version_unknown", "schema", "a brief manifest is mg.kit.brief_manifest/1");
        if (pinsIn.doc["schema"].asString() != "mg.kit.pins/1") refuse("version_unknown", "schema", "a pins file is mg.kit.pins/1");
        const mg::Json& plan = planIn.doc;
        if (plan["schema"].asString() != kPlanSchema || plan["plan_sha256"].asString() != planSha256(plan))
            refuse7("plan_tampered", "the plan does not match its plan_sha256");
        std::map<std::string, mg::Json> briefs;
        for (const auto& b : man.doc["briefs"].asArray()) briefs[b["brief_id"].asString()] = b;
        const Ledger L = readLedger(pathFromUtf8(need(a, "records")));

        // wire log: per attempt the first call time, hosts; rollover announcements
        const bool haveWire = a.value("wire-log").has_value();
        std::map<std::string, std::string> firstWire;
        std::set<std::string> rollover;  // attempts whose first call on a new key came before its announcement
        if (haveWire) {
            const auto wb = readBytes(pathFromUtf8(*a.value("wire-log")));
            if (!wb) throw EvidenceError(kExitIo, "evidence.io.not_found", "cannot read the wire log");
            std::istringstream in(*wb);
            std::map<std::string, std::string> announced, firstOnKey;
            std::string firstKey;
            std::vector<mg::Json> calls;
            for (std::string l; std::getline(in, l);) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (l.empty()) continue;
                auto p = mg::Json::parse(l);
                if (!p.ok()) fail5("wire_log", "the wire log has an invalid line");
                const mg::Json& w = p.value();
                if (w.contains("announce")) {
                    if (!announced.count(w["announce"].asString())) announced[w["announce"].asString()] = w["logged_at"].asString();
                    continue;
                }
                calls.push_back(w);
            }
            for (const auto& w : calls) {
                const std::string id = w["attempt_id"].asString(), t = w["logged_at"].asString(), key = w["key_label"].asString();
                if (!firstWire.count(id) || t < firstWire[id]) firstWire[id] = t;
                if (firstKey.empty()) firstKey = key;
                if (key != firstKey && !firstOnKey.count(key)) {
                    firstOnKey[key] = id;
                    if (!announced.count(key) || !(announced[key] < t)) rollover.insert(id);
                }
            }
        }

        // the order generator's expected values per (brief index, arm, seed)
        const mg::Json& def = plan["definition"];
        std::vector<std::string> armIds;
        for (const auto& x : def["arms"].asArray()) armIds.push_back(x["id"].asString());
        std::map<std::string, std::size_t> briefIndex;
        for (std::size_t i = 0; i < plan["briefs"].size(); ++i) briefIndex[plan["briefs"].asArray()[i]["id"].asString()] = i;
        const std::uint64_t master = static_cast<std::uint64_t>(plan["master_seed"].asInt());

        mg::Json verdicts = mg::Json::array(), notChecked = mg::Json::array();
        struct ArmTally {
            std::int64_t units = 0, failing = 0;
            std::map<std::string, std::int64_t> byCode;
        };
        std::map<std::string, ArmTally> tally;
        bool anyFail = false;
        static const mg::Json kEmpty = mg::Json::object();
        static const Rules::ArmRow kNoArm{"", "", ""};
        for (const auto& at : L.attempts) {
            const mg::Json& rec = at.merged;
            const std::string armName = rec["arm"].asString();
            const auto armIt = R.arms.find(armName);
            const Rules::ArmRow& arm = armIt == R.arms.end() ? kNoArm : armIt->second;
            const auto bIt = briefs.find(rec["brief_id"].asString());
            Ctx x{R, rec, L, at, bIt == briefs.end() ? kEmpty : bIt->second, pinsIn.doc, arm, {}};
            if (armIt == R.arms.end()) x.fail("route_mismatch", "arm");
            // required fields (S9-3)
            if (!rec.contains("refusal_code")) x.fail("field_missing", "refusal_code");
            std::vector<std::string> req = R.coreRequired;
            if (x.calls() > 0) req.insert(req.end(), R.callRequired.begin(), R.callRequired.end());
            if (arm.route == "paid" || arm.route == "loopback") req.insert(req.end(), R.paidRequired.begin(), R.paidRequired.end());
            for (const auto& m : {arm.mechanism, arm.also})
                if (R.required.count(m)) req.insert(req.end(), R.required.at(m).begin(), R.required.at(m).end());
            for (const auto& f : req)
                if (emptyValue(rec[f])) x.fail("field_missing", f);
            // S9-5 route and context, on every arm
            if (armIt != R.arms.end()) {
                if (x.s("route") != arm.route) x.fail("route_mismatch", "route");
                if (arm.route == "none" && x.calls() != 0) x.fail("provider_called", "provider_calls");
                if (arm.mechanism != "M7" && x.s("context_sha256") != x.c("empty_context_sha256")) x.fail("context_given", "context_sha256");
            }
            // FR-003: a code with any status but refused
            if (!x.s("refusal_code").empty() && x.s("status") != "refused") x.fail("refusal_code_unexpected", "refusal_code");
            // mechanism checks (and the paired rule of a Q sub-arm)
            for (const auto& m : {arm.mechanism, arm.also})
                if (R.checks.count(m))
                    for (const auto& c2 : R.checks.at(m)) checkTable().at(c2)(x);
            auto runNamed = [&](const std::string& name) {
                if (name == "S9-6c") {
                    const auto bi = briefIndex.find(x.s("brief_id"));
                    const auto ai = std::find(armIds.begin(), armIds.end(), armName);
                    if (bi == briefIndex.end() || ai == armIds.end()) {
                        x.fail("seed_mismatch", "brief_seed");
                        return;
                    }
                    OrderGen g(master, bi->second);
                    const auto order = armOrder(g, armIds.size());
                    const auto pos = std::find(order.begin(), order.end(), static_cast<std::size_t>(ai - armIds.begin())) - order.begin();
                    std::string wantSeed;
                    const std::int64_t mySeed = rec["seed"].isInt() ? rec["seed"].asInt() : def["seeds"].asArray()[0].asInt();
                    for (const auto& sv : def["seeds"].asArray()) {
                        const std::string bs = std::to_string(g.next() ^ static_cast<std::uint64_t>(sv.asInt()));
                        if (sv.asInt() == mySeed) wantSeed = bs;
                    }
                    if (!rec["arm_order_index"].isInt() || rec["arm_order_index"].asInt() != static_cast<std::int64_t>(pos))
                        x.fail("seed_mismatch", "arm_order_index");
                    if (asText(rec["brief_seed"]) != wantSeed) x.fail("seed_mismatch", "brief_seed");
                } else if (name == "S9-6f") {
                    if (x.calls() == 0) return;
                    if (!haveWire) {
                        mg::Json n = mg::Json::object();
                        n["attempt_id"] = at.id;
                        n["rule"] = "S9-6f";
                        notChecked.push(n);
                    } else if (rollover.count(at.id)) {
                        x.fail("rollover_unannounced", "key_label");
                    }
                } else {
                    checkTable().at(name)(x);
                }
            };
            for (const auto& name : R.every) runNamed(name);
            if (arm.route == "paid" || arm.route == "loopback")
                for (const auto& name : R.global) runNamed(name);
            // S9-2 timing: each pre-dispatch field's first line is earlier than the attempt's first wire-log line
            if (x.calls() > 0) {
                if (!haveWire) {
                    mg::Json n = mg::Json::object();
                    n["attempt_id"] = at.id;
                    n["rule"] = "S9-2 pre-dispatch timing";
                    notChecked.push(n);
                } else if (firstWire.count(at.id)) {
                    for (const auto& f : kPreDispatch) {
                        for (const auto& l : at.lines)
                            if (l.doc.contains(f)) {
                                const std::string t = l.doc["logged_at"].asString();
                                if (t.empty() || !(t < firstWire[at.id])) x.fail("field_missing", f);
                                break;
                            }
                    }
                }
            }
            mg::Json codes = mg::Json::array();
            for (const auto& [code, field] : x.codes) {
                mg::Json cf = mg::Json::object();
                cf["code"] = code;
                cf["field"] = field;
                codes.push(cf);
            }
            const bool first = at.retryOf.empty();
            mg::Json v = mg::Json::object();
            v["attempt_id"] = at.id;
            v["arm"] = armName;
            v["unit"] = at.unit;
            v["first"] = first;
            v["status"] = at.status;
            v["refusal_code"] = x.s("refusal_code");
            v["pass"] = x.codes.empty();
            v["codes"] = codes;
            verdicts.push(v);
            anyFail = anyFail || !x.codes.empty();
            if (first) {
                auto& t = tally[armName];
                ++t.units;
                if (!x.codes.empty()) ++t.failing;
                for (const auto& [code, field] : x.codes) ++t.byCode[code];
            }
        }
        mg::Json perArm = mg::Json::array();
        for (const auto& [armName, t] : tally) {
            mg::Json row = mg::Json::object();
            row["arm"] = armName;
            row["units"] = t.units;
            row["failing_units"] = t.failing;
            const double rate = t.units ? static_cast<double>(t.failing) / static_cast<double>(t.units) : 0.0;
            row["rate"] = rate;
            row["flagged"] = rate > R.flagRate;
            mg::Json bc = mg::Json::object();
            for (const auto& [code, n] : t.byCode) bc[code] = n;
            row["by_code"] = bc;
            perArm.push(row);
        }
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.fidelity/1";
        r["checker_version"] = kCheckerVersion;
        r["rules_sha256"] = need(a, "rules-sha256");
        r["attempts_total"] = static_cast<std::int64_t>(L.attempts.size());
        r["verdicts"] = verdicts;
        r["per_arm"] = perArm;
        r["not_checked"] = notChecked;
        r["invalid_lines"] = L.invalidLines;
        r["tool_version"] = toolVersion();
        writeNew(out, dumps(r, Form::PrettyUnicode) + "\n");
        if (anyFail) {
            std::int64_t n = 0;
            for (const auto& v : verdicts.asArray()) n += v["pass"].asBool() ? 0 : 1;
            throw EvidenceError(kExitValidation, "evidence.kit.fidelity", std::to_string(n) + " of " + std::to_string(verdicts.size()) +
                                                                               " attempts fail a fidelity rule (" + out + ")");
        }
        return Outcome::ok(r);
    };
    return c;
}

Command lineageCommand();
Command verifyCommand();
Command recoverCommand();
Command sanitizeCommand();
Command curateCommand();
Command replayCommand();

std::vector<Command> recordCommands() {
    return {lineageCommand(), verifyCommand(), sanitizeCommand(), recoverCommand(), curateCommand(), replayCommand(), fidelityCommand()};
}

}  // namespace mgevidence::kit::rec
