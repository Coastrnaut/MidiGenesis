// MG-1043: mg.kit.order/1 and `kit plan`. The plan copies the validated definition and the briefs, so `kit run` reads
// one file; it carries its own sha256 (plan_sha256) and every attempt in run order: brief by brief, then definition
// seed by seed, then the brief's arm order. brief_seed is a decimal string (64-bit unsigned, beyond JSON's int64).
#include "run.h"

#include "canonjson.h"
#include "files.h"

namespace mgevidence::kit {

namespace {
constexpr std::uint64_t kGolden = 0x9E3779B97F4A7C15ULL;
}

OrderGen::OrderGen(std::uint64_t master, std::uint64_t briefIndex) : s(master ^ (briefIndex * kGolden)) {}

std::uint64_t OrderGen::next() {
    s += kGolden;
    std::uint64_t z = s;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

std::vector<std::size_t> armOrder(OrderGen& g, std::size_t arms) {
    std::vector<std::size_t> order(arms);
    for (std::size_t i = 0; i < arms; ++i) order[i] = i;
    for (std::size_t i = arms; i-- > 1;) {
        const std::size_t j = static_cast<std::size_t>(g.next() % (i + 1));
        std::swap(order[i], order[j]);
    }
    return order;
}

std::string planSha256(const mg::Json& plan) {
    mg::Json copy = mg::Json::object();
    for (const auto& [k, v] : plan.asObject())
        if (k != "plan_sha256") copy[k] = v;
    return sha256(dumps(copy, Form::Compact) + "\n");
}

namespace {

[[noreturn]] void usage(const std::string& why) { throw EvidenceError(kExitUsage, "evidence.usage.argument", why); }

std::string need(const Args& a, const std::string& name) {
    const auto v = a.value(name);
    if (!v || v->empty()) usage("--" + name + " is required");
    return *v;
}

std::uint64_t masterSeed(const std::string& s) {
    if (s.empty() || s.size() > 19 || s.find_first_not_of("0123456789") != std::string::npos || (s.size() > 1 && s[0] == '0'))
        refuse("range", "--master-seed", "must be an integer 0-9223372036854775807");
    const unsigned long long v = std::stoull(s);
    if (v > 9223372036854775807ULL) refuse("range", "--master-seed", "must be an integer 0-9223372036854775807");
    return v;
}

}  // namespace

Command planCommand() {
    Command c;
    c.name = "kit plan";
    c.summary = "MG-1043: plan a kit definition: attempt ids, pairing and the seeded per-brief arm order (mg.kit.order/1)";
    c.schema = kPlanSchema;
    c.usage = "--definition FILE --operations FILE --brief-sets FILE --briefs FILE --master-seed N --out FILE";
    c.valueOptions = {"definition", "operations", "brief-sets", "briefs", "master-seed", "out"};
    c.run = [](const Args& a) {
        const std::string defFile = need(a, "definition"), ops = need(a, "operations"), bsets = need(a, "brief-sets"),
                          briefsFile = need(a, "briefs"), out = need(a, "out");
        const std::uint64_t master = masterSeed(need(a, "master-seed"));
        refuseExisting(out);
        const Input din = readInput(defFile);
        const Catalogs cat = loadCatalogs(ops, bsets);
        const Definition def = validateDefinition(din, cat);
        const Input bin = readInput(briefsFile, 16 * kMaxInputBytes);
        const mg::Json& d = def.doc;
        const std::string bsId = d["brief_set"]["id"].asString();
        const std::int64_t bsVer = d["brief_set"]["version"].asInt();
        const std::string want = cat.briefSetHash(bsId, bsVer), got = lfSha256(bin.bytes);
        if (got != want)
            refuse("brief_set_hash", "brief_set", "the briefs file " + briefsFile + " has sha256 " + got + ", the catalog lists " + want +
                                                     " for " + bsId + " version " + std::to_string(bsVer));
        if (!bin.doc.isObject() || bin.doc["schema"].asString() != kBriefsSchema)
            refuse("version_unknown", "schema", "a briefs file is " + std::string(kBriefsSchema) + " (" + briefsFile + ")");
        if (!bin.doc["briefs"].isArray()) refuse("type", "briefs", "must be a list (" + briefsFile + ")");
        const auto& briefs = bin.doc["briefs"].asArray();
        if (briefs.empty() || briefs.size() > 10000) refuse("range", "briefs", "a plan holds 1-10000 briefs");
        for (std::size_t i = 0; i < briefs.size(); ++i) {
            if (!briefs[i].isObject()) refuse("type", "briefs[" + std::to_string(i) + "]", "a brief is an object");
            requireSimpleId(briefs[i]["id"], "briefs[" + std::to_string(i) + "].id");
        }
        const auto& arms = d["arms"].asArray();
        if (arms.empty() || arms.size() > 16) refuse("range", "arms", "a plan holds 1-16 arms");
        const std::string unit = d["design"]["unit"].asString(), pairing = d["design"]["pairing"].asString();
        mg::Json attempts = mg::Json::array();
        for (std::size_t b = 0; b < briefs.size(); ++b) {
            OrderGen g(master, b);
            const auto order = armOrder(g, arms.size());
            for (const auto& seedV : d["seeds"].asArray()) {
                const std::uint64_t seed = static_cast<std::uint64_t>(seedV.asInt());
                const std::string briefSeed = std::to_string(g.next() ^ seed);
                for (std::size_t k = 0; k < order.size(); ++k) {
                    const mg::Json& arm = arms[order[k]];
                    const std::string armId = arm["id"].asString();
                    const std::string attemptId = def.id + "-" + std::to_string(b) + "-" + std::to_string(seed) + "-" + armId;
                    mg::Json at = mg::Json::object();
                    at["attempt_id"] = attemptId;
                    at["brief_index"] = static_cast<std::int64_t>(b);
                    at["seed"] = static_cast<std::int64_t>(seed);
                    at["arm"] = armId;
                    at["operation"] = arm["operation"];
                    at["version"] = arm["version"];
                    at["unit"] = unit;
                    at["pair_key"] = pairing == "brief_seed" ? std::to_string(b) + "-" + std::to_string(seed)
                                     : pairing == "brief"    ? std::to_string(b)
                                                             : attemptId;
                    at["arm_order_index"] = static_cast<std::int64_t>(k);
                    at["brief_seed"] = briefSeed;
                    attempts.push(at);
                }
            }
        }
        mg::Json plan = mg::Json::object();
        plan["schema"] = kPlanSchema;
        plan["definition_id"] = def.id;
        plan["definition_sha256"] = def.sha256;
        plan["definition"] = d;
        mg::Json bs = mg::Json::object();
        bs["id"] = bsId;
        bs["version"] = bsVer;
        bs["sha256"] = got;
        plan["brief_set"] = bs;
        plan["briefs"] = bin.doc["briefs"];
        plan["master_seed"] = static_cast<std::int64_t>(master);
        plan["generator"] = kOrderGenerator;
        plan["mode"] = d["requested_mode"];
        plan["attempts"] = attempts;
        plan["plan_sha256"] = planSha256(plan);
        const std::string bytes = dumps(plan, Form::PrettyUnicode) + "\n";
        writeNew(out, bytes);
        mg::Json r = mg::Json::object();
        r["schema"] = kPlanSchema;
        r["plan_sha256"] = plan["plan_sha256"];
        r["attempts"] = static_cast<std::int64_t>(attempts.size());
        r["tool_version"] = toolVersion();
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit
