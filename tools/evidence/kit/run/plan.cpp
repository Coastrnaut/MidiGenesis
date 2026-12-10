// MG-1043: mg.kit.order/1 and `kit plan`. The plan copies the validated definition and the briefs, so `kit run` reads
// one file; it carries its own sha256 (plan_sha256) and every attempt in run order: brief by brief, then definition
// seed by seed, then the brief's arm order. brief_seed is a decimal string (64-bit unsigned, beyond JSON's int64).
#include "run.h"

#include "../promote/promote.h"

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
    c.usage = "--definition FILE --operations FILE --brief-sets FILE (--briefs FILE | --corpus FILE [--split dev|withheld] "
              "[--purpose development|tuning|evaluation] [--exclusions FILE]) --master-seed N --out FILE";
    c.valueOptions = {"definition", "operations", "brief-sets", "briefs", "master-seed", "out", "corpus", "split", "purpose", "exclusions"};
    c.run = [](const Args& a) {
        const std::string defFile = need(a, "definition"), ops = need(a, "operations"), bsets = need(a, "brief-sets"), out = need(a, "out");
        const auto briefsOpt = a.value("briefs"), corpusOpt = a.value("corpus");
        if (briefsOpt.has_value() == corpusOpt.has_value()) usage("give exactly one of --briefs FILE and --corpus FILE");
        if (!corpusOpt && (a.value("split") || a.value("purpose") || a.value("exclusions")))
            usage("--split, --purpose and --exclusions go with --corpus");
        const std::uint64_t master = masterSeed(need(a, "master-seed"));
        refuseExisting(out);
        const Input din = readInput(defFile);
        // MG-1046: a corpus is the brief set the definition names (same id and version); its own sha256 is the hash the
        // brief-set catalog lists. Only the chosen split is planned; withheld briefs only for purpose evaluation.
        std::optional<prom::Corpus> corpus;
        std::string split = "dev", purpose = "development";
        if (corpusOpt) {
            std::optional<fs::path> ex;
            if (const auto e = a.value("exclusions")) ex = pathFromUtf8(*e);
            corpus = prom::loadCorpus(pathFromUtf8(*corpusOpt), ex);
            split = a.value("split").value_or("dev");
            purpose = a.value("purpose").value_or("development");
            if (split != "dev" && split != "withheld") usage("--split is dev or withheld");
            if (purpose != "development" && purpose != "tuning" && purpose != "evaluation") usage("--purpose is development, tuning or evaluation");
            const mg::Json& wantSet = din.doc["brief_set"];
            if (!wantSet.isObject() || wantSet["id"].asString() != corpus->id || !wantSet["version"].isInt() || wantSet["version"].asInt() != corpus->version)
                rec::refuse7("corpus_unknown", "the definition names corpus " + wantSet["id"].asString() + " version " +
                                                   (wantSet["version"].isInt() ? std::to_string(wantSet["version"].asInt()) : std::string("?")) +
                                                   "; the kit has " + corpus->id + " version " + std::to_string(corpus->version));
            if (split == "withheld" && purpose != "evaluation")
                rec::refuse7("withheld_tuning", "the withheld split of " + corpus->id + " is used only with purpose evaluation (purpose " + purpose +
                                                    "); no tuning step may read it");
        }
        const Catalogs cat = loadCatalogs(ops, bsets);
        const Definition def = validateDefinition(din, cat);
        const mg::Json& d = def.doc;
        const std::string bsId = d["brief_set"]["id"].asString();
        const std::int64_t bsVer = d["brief_set"]["version"].asInt();
        const std::string briefsFile = corpusOpt ? *corpusOpt : *briefsOpt;
        mg::Json briefDoc = mg::Json::object();
        std::string got;
        if (corpus) {
            got = corpus->sha256;
            mg::Json list = mg::Json::array();
            for (const auto& b : prom::splitBriefs(*corpus, split)) list.push(b);
            briefDoc["schema"] = kBriefsSchema;
            briefDoc["briefs"] = list;
        } else {
            const Input bin = readInput(briefsFile, 16 * kMaxInputBytes);
            got = lfSha256(bin.bytes);
            briefDoc = bin.doc;
        }
        const std::string want = cat.briefSetHash(bsId, bsVer);
        if (got != want)
            refuse("brief_set_hash", "brief_set", "the briefs file " + briefsFile + " has sha256 " + got + ", the catalog lists " + want +
                                                     " for " + bsId + " version " + std::to_string(bsVer));
        const mg::Json& bdoc = briefDoc;
        if (!bdoc.isObject() || bdoc["schema"].asString() != kBriefsSchema)
            refuse("version_unknown", "schema", "a briefs file is " + std::string(kBriefsSchema) + " (" + briefsFile + ")");
        if (!bdoc["briefs"].isArray()) refuse("type", "briefs", "must be a list (" + briefsFile + ")");
        const auto& briefs = bdoc["briefs"].asArray();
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
        plan["briefs"] = bdoc["briefs"];
        if (corpus) {
            mg::Json cj = mg::Json::object();
            cj["id"] = corpus->id;
            cj["version"] = corpus->version;
            cj["sha256"] = corpus->sha256;
            cj["split"] = split;
            cj["purpose"] = purpose;
            plan["corpus"] = cj;
        }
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
