// MG-1046 `kit report --runs DIR [--runs DIR ...] --out FILE` (mg.kit.report/1): kit run folders grouped by the corpus
// id and version of their plans. Each group's denominator is the planned units of its runs (a unit is one brief and
// seed, the plan's pair_key, whatever its attempts' statuses: S9-14); a group lists one row per run (definition id,
// plan sha256, split, planned units, planned attempts and the count of each final attempt status, `not_recorded` for a planned attempt with no line). Versions are never combined: there
// is no total row across groups. Runs planned without a corpus form the group with corpus null.
#include "promote.h"

#include "canonjson.h"

#include <map>
#include <set>

namespace mgevidence::kit::prom {

Command reportCommand() {
    Command c;
    c.name = "kit report";
    c.summary = "MG-1046: report kit runs grouped by corpus id and version, each group with its own denominator";
    c.schema = "mg.kit.report/1";
    c.usage = "--runs DIR [--runs DIR ...] --out FILE";
    c.valueOptions = {"out"};
    c.listOptions = {"runs"};
    c.run = [](const Args& a) {
        const std::string out = need(a, "out");
        const auto it = a.lists.find("runs");
        if (it == a.lists.end() || it->second.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--runs DIR is required");
        std::map<std::string, mg::Json> groups;  // key "<id>\n<version>" (sorted)
        for (const auto& dirText : it->second) {
            const fs::path dir = pathFromUtf8(dirText);
            const mg::Json plan = loadJson(dir / "plan.json", "run plan");
            const rec::Ledger L = rec::readLedger(dir);
            const mg::Json& corpus = plan["corpus"];
            const std::string key = corpus.isObject() ? corpus["id"].asString() + "\n" + std::to_string(100000000 + corpus["version"].asInt()) : std::string();
            mg::Json& g = groups[key];
            if (!g.isObject()) {
                g = mg::Json::object();
                mg::Json cid = mg::Json();
                if (corpus.isObject()) {
                    cid = mg::Json::object();
                    cid["id"] = corpus["id"];
                    cid["version"] = corpus["version"];
                    cid["sha256"] = corpus["sha256"];
                }
                g["corpus"] = cid;
                g["denominator"] = std::int64_t{0};
                g["rows"] = mg::Json::array();
            }
            std::map<std::string, std::int64_t> statuses;
            std::int64_t attempts = 0;
            std::set<std::string> units;
            for (const auto& at : plan["attempts"].asArray()) {
                ++attempts;
                units.insert(at["pair_key"].asString());
                const rec::Attempt* x = L.find(at["attempt_id"].asString());
                ++statuses[x ? x->status : "not_recorded"];
            }
            mg::Json row = mg::Json::object();
            row["run"] = pathToUtf8(dir.filename());
            row["definition_id"] = plan["definition_id"];
            row["plan_sha256"] = plan["plan_sha256"];
            row["split"] = corpus["split"];
            const auto planned = static_cast<std::int64_t>(units.size());
            row["planned_units"] = planned;
            row["planned_attempts"] = attempts;
            mg::Json st = mg::Json::object();
            for (const auto& [k, n] : statuses) st[k] = n;
            row["statuses"] = st;
            g["rows"].push(row);
            g["denominator"] = g["denominator"].asInt() + planned;
        }
        mg::Json gs = mg::Json::array();
        for (auto& [k, g] : groups) gs.push(g);
        mg::Json r = mg::Json::object();
        r["schema"] = "mg.kit.report/1";
        r["groups"] = gs;
        r["note"] = "one group per corpus id and version, each with its own denominator; versions are never combined";
        writeNew(out, dumps(r, Form::PrettyUnicode) + "\n");
        return Outcome::ok(r);
    };
    return c;
}

}  // namespace mgevidence::kit::prom
