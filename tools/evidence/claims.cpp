// See claims.h. Wording, order and the JSON documents follow evidence.py (MG-820); Holm is mg_core's port of stats.holm.
#include "claims.h"

#include "canonjson.h"
#include "cli.h"
#include "entries.h"
#include "experiments.h"
#include "pyfmt.h"
#include "results.h"

#include "midigenesis/analysis/experiment_stats.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;

constexpr std::int64_t kRoundThreshold = 6;  // R4: at least six reasons newly backed

[[noreturn]] void internal(const std::string& what) { throw EvidenceError(kExitInternal, "evidence.internal.claims", what); }

bool runOutcome(const Json& o) {
    return o.isString() && (o.asString() == "support" || o.asString() == "null" || o.asString() == "contrary");
}

// HOLM_BOUND `holm_p\s*<=?\s*([0-9]*\.?[0-9]+)` searched in the rule; 0.05 when it states none.
double ruleThreshold(const std::optional<std::string>& rule) {
    const std::string s = rule.value_or("");
    for (std::size_t at = s.find("holm_p"); at != std::string::npos; at = s.find("holm_p", at + 1)) {
        std::size_t k = at + 6;
        auto spaces = [&] {
            while (k < s.size() && (s[k] == ' ' || (s[k] >= '\t' && s[k] <= '\r'))) ++k;
        };
        spaces();
        if (k >= s.size() || s[k] != '<') continue;
        ++k;
        if (k < s.size() && s[k] == '=') ++k;
        spaces();
        std::size_t d = k;
        while (d < s.size() && s[d] >= '0' && s[d] <= '9') ++d;
        std::size_t end = 0;
        if (d < s.size() && s[d] == '.' && d + 1 < s.size() && s[d + 1] >= '0' && s[d + 1] <= '9') {
            end = d + 1;
            while (end < s.size() && s[end] >= '0' && s[end] <= '9') ++end;
        } else if (d > k) {
            end = d;
        }
        if (end) return std::strtod(s.substr(k, end - k).c_str(), nullptr);
    }
    return 0.05;
}

mg::Json strList(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Json optStr(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }

struct Inputs {
    Entries entries;
    std::map<std::string, Json> rows;
    std::string rules;
};

Inputs claimsInputs(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / kExperimentsFile, ec))
        throw EvidenceError(kExitIo, "evidence.io.experiments", std::string(kExperimentsFile) + " missing");
    const auto got = rulesSha256(root);
    std::optional<Json> frozen;
    if (fs::is_regular_file(root / kFrozenFile, ec)) {
        frozen = parseJson(readTextLf(root / kFrozenFile).value_or(""));
        if (!frozen) internal("JSONDecodeError in " + std::string(kFrozenFile));
    }
    if (!got || !frozen)
        throw EvidenceError(kExitValidation, "evidence.validation.rules",
                            std::string(!got ? kRulesFile : kFrozenFile) + " missing");
    Json want;
    try {
        const Json& ctr = pyGet(*frozen, "claim_table_rules");
        want = pyTruthy(ctr) ? pyGet(ctr, "sha256") : Json();
    } catch (const PyError& e) {
        internal(e.type + ": " + e.text);
    }
    if (!pyEqual(Json(*got), want))
        throw EvidenceError(kExitValidation, "evidence.validation.rules",
                            "claim-table-rules.md sha256 " + *got + " differs from the frozen " + pyStr(want));
    const Json reg = resultsBuild(root);
    if (!reg["problems"].asArray().empty()) {
        std::string j;
        for (const auto& p : reg["problems"].asArray()) j += (j.empty() ? "" : "; ") + p.asString();
        throw EvidenceError(kExitValidation, "evidence.validation.registry", "results registry problem: " + j);
    }
    Inputs in;
    in.entries = loadEntries(root);
    for (const auto& r : reg["entries"].asArray()) in.rows[r["id"].asString()] = r;
    in.rules = *got;
    return in;
}

Json member(const Entry& e, const Json& row) {
    const Json& p = row["p_raw"];
    const bool run = runOutcome(row["outcome"]) && p.isNumber();
    Json m = Json::object();
    m["id"] = Json(e.id);
    m["weight"] = Json(e.weight);
    m["family"] = optStr(e.family);
    m["moves"] = strList(e.moves);
    m["support_rule"] = optStr(e.supportRule);
    m["threshold"] = Json(ruleThreshold(e.supportRule));
    m["outcome"] = row["outcome"];
    m["status"] = row["status"];
    m["reason"] = row["reason"];
    m["p_raw"] = p;
    m["p_used"] = Json(run ? p.asDouble() : 1.0);
    m["run"] = Json(run);
    return m;
}

Json adjust(std::vector<Json> members) {
    std::vector<mg::xstats::PCell> cells;
    for (const auto& m : members)
        cells.emplace_back(m["id"], m["run"].asBool() ? std::optional<double>(m["p_raw"].asDouble()) : std::nullopt);
    const Json h = mg::xstats::holm(cells);
    Json out = Json::array();
    for (std::size_t i = 0; i < members.size(); ++i) {
        Json m = members[i];
        const double adj = h.asArray()[i]["adjusted_p"].asDouble();
        m["adjusted_p"] = Json(adj);
        m["rule_holds"] = Json(pyEqual(std::as_const(m)["outcome"], Json("support")) && std::as_const(m)["run"].asBool() &&
                               adj < std::as_const(m)["threshold"].asDouble());
        out.push(m);
    }
    return out;
}

// [(CNN-RN, claim title, before)] in inventory order.
std::vector<std::vector<std::string>> inventoryReasons(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / kInventoryFile, ec))
        throw EvidenceError(kExitIo, "evidence.io.inventory", std::string(kInventoryFile) + " missing");
    std::vector<std::vector<std::string>> out;
    std::optional<std::string> claim;
    std::string title;
    auto isDigit = [](char c) { return c >= '0' && c <= '9'; };
    for (const auto& line : splitLf(readTextLf(root / kInventoryFile).value_or(""))) {
        // ^(#+)\s+(C\d\d)\s+-\s+(.*)$ with group 1 == "###"
        std::size_t h = 0;
        while (h < line.size() && line[h] == '#') ++h;
        if (h > 0) {
            const auto cps = utf8CodePoints(line.substr(h));
            std::size_t k = 0;
            const std::string rest = line.substr(h);
            std::vector<std::size_t> off;
            utf8CodePoints(rest, &off);
            std::size_t s0 = k;
            while (k < cps.size() && pyIsSpaceCp(cps[k])) ++k;
            bool ok = k > s0 && k + 3 <= cps.size() && cps[k] == 'C' && k + 2 < cps.size() && cps[k + 1] < 0x80 &&
                      isDigit(static_cast<char>(cps[k + 1])) && cps[k + 2] < 0x80 && isDigit(static_cast<char>(cps[k + 2]));
            std::string cid;
            if (ok) {
                cid = rest.substr(off[k], 3);
                k += 3;
                std::size_t s1 = k;
                while (k < cps.size() && pyIsSpaceCp(cps[k])) ++k;
                ok = k > s1 && k < cps.size() && cps[k] == '-';
                if (ok) {
                    ++k;
                    std::size_t s2 = k;
                    while (k < cps.size() && pyIsSpaceCp(cps[k])) ++k;
                    ok = k > s2;
                    // \s+ then (.*): when the line ends in spaces only, \s+ gives one back to (.*)
                }
            }
            if (ok && h == 3) {
                claim = cid;
                title = pyStrip(rest.substr(off[k]));
                continue;
            }
            claim.reset();
            continue;
        }
        // ^\|\s*(R\d+)\s*\|
        if (!claim || line.empty() || line[0] != '|') continue;
        auto ws = [](char c) { return c == ' ' || (c >= '\t' && c <= '\r'); };
        std::size_t k = 1;
        while (k < line.size() && ws(line[k])) ++k;
        if (k >= line.size() || line[k] != 'R') continue;
        std::size_t d = k + 1;
        while (d < line.size() && isDigit(line[d])) ++d;
        if (d == k + 1) continue;
        const std::string rid = line.substr(k, d - k);
        std::size_t q = d;
        while (q < line.size() && ws(line[q])) ++q;
        if (q >= line.size() || line[q] != '|') continue;
        // re.split(r"(?<!\\)\|", line)[1:-1], stripped
        std::vector<std::string> parts;
        std::string cur;
        for (std::size_t i = 0; i < line.size(); ++i) {
            if (line[i] == '|' && (i == 0 || line[i - 1] != '\\')) {
                parts.push_back(cur);
                cur.clear();
            } else {
                cur.push_back(line[i]);
            }
        }
        parts.push_back(cur);
        std::vector<std::string> cells;
        for (std::size_t i = 1; i + 1 < parts.size(); ++i) cells.push_back(pyStrip(parts[i]));
        out.push_back({*claim + "-" + rid, title, cells.size() > 5 ? cells[5] : std::string()});
    }
    return out;
}

std::string statusAfter(const std::vector<Json>& members) {
    std::vector<const Json*> ran;
    for (const auto& m : members)
        if (runOutcome(m["outcome"])) ran.push_back(&m);
    for (const auto& m : members)
        if (pyEqual(m["outcome"], Json("contrary"))) return "measured: contrary";
    for (const auto& m : members)
        if (pyTruthy(m["rule_holds"])) return "newly backed";
    bool allNull = !ran.empty();
    for (const auto* m : ran) allNull = allNull && pyEqual((*m)["outcome"], Json("null"));
    if (allNull) return "measured: null";
    if (!ran.empty()) return "measured: not backed after Holm";
    return "untested";
}

}  // namespace

Json familyTable(const fs::path& root) {
    const Inputs in = claimsInputs(root);
    std::vector<const Entry*> primaries;
    for (const auto& e : in.entries.list)
        if (e.weight == "contrast" && e.family) primaries.push_back(&e);
    std::set<std::string> names;
    for (const auto* e : primaries) names.insert(*e->family);
    Json families = Json::array();
    for (const auto& fam : names) {
        std::vector<Json> ms;
        for (const auto* e : primaries)
            if (*e->family == fam) ms.push_back(member(*e, in.rows.at(e->id)));
        const Json adj = adjust(ms);
        Json p1 = Json::array();
        for (const auto& m : adj.asArray())
            if (!m["run"].asBool()) {
                Json x = Json::object();
                x["id"] = m["id"];
                x["outcome"] = m["outcome"];
                x["reason"] = m["reason"];
                p1.push(x);
            }
        Json f = Json::object();
        f["family"] = Json(fam);
        f["m"] = Json(static_cast<std::int64_t>(ms.size()));
        f["members"] = adj;
        f["p1_named"] = p1;
        families.push(f);
    }
    std::vector<Json> all;
    for (const auto* e : primaries) all.push_back(member(*e, in.rows.at(e->id)));
    Json level = Json::object();
    level["m"] = Json(static_cast<std::int64_t>(all.size()));
    level["members"] = adjust(all);
    level["threshold"] = Json(kRoundThreshold);
    Json ft = Json::object();
    ft["schema"] = Json(kFamilySchema);
    ft["rules_sha256"] = Json(in.rules);
    ft["alpha"] = Json(0.05);
    ft["families"] = families;
    ft["round_level"] = level;
    return ft;
}

Json claimTable(const fs::path& root, const Json& ft) {
    const Inputs in = claimsInputs(root);
    try {
        if (!pyEqual(pyGet(ft, "rules_sha256"), Json(in.rules)))
            throw EvidenceError(kExitValidation, "evidence.validation.rules",
                                "family-table.json was made under other claim-table rules; run claims holm again");
        const Json emptyArr = Json::array(), emptyObj = Json::object();
        std::map<std::string, Json> fams;
        for (const auto& f : pyIter(ft.contains("families") ? ft["families"] : emptyArr)) {
            const Json& name = pyItem(f, "family");
            hashable(name);
            if (name.isString()) fams[name.asString()] = f;
        }
        std::map<std::string, Json> level;
        const Json& rl = ft.contains("round_level") ? ft["round_level"] : emptyObj;
        if (!rl.isObject()) raise("AttributeError", "'" + pyTypeName(rl) + "' object has no attribute 'get'");
        for (const auto& m : pyIter(rl.contains("members") ? rl["members"] : emptyArr)) {
            const Json& id = pyItem(m, "id");
            if (id.isString()) level[id.asString()] = m;
        }
        auto famOf = [&](const std::string& n) -> const Json* {
            auto it = fams.find(n);
            return it != fams.end() && pyTruthy(it->second) ? &it->second : nullptr;
        };
        auto listed = [&](const std::string& reason) {
            Json out = Json::array();
            for (const auto& e : in.entries.list) {
                const bool moves = std::find(e.moves.begin(), e.moves.end(), reason) != e.moves.end();
                const bool isFam = e.family && *e.family == reason;
                if (!moves && !isFam) continue;
                const Json* fam = isFam && e.weight == "contrast" ? famOf(*e.family) : nullptr;
                const Json* m = nullptr;
                if (fam)
                    for (const auto& x : pyItem(*fam, "members").asArray())
                        if (pyEqual(pyItem(x, "id"), Json(e.id))) {
                            m = &x;
                            break;
                        }
                Json row;
                if (m && pyTruthy(*m)) {
                    row = *m;
                } else {
                    row = member(e, in.rows.at(e.id));
                    row["adjusted_p"] = Json();
                    row["rule_holds"] = Json(false);
                }
                row["role"] = Json(m && pyTruthy(*m) ? "family member" : "description or check");
                out.push(row);
            }
            return out;
        };
        Json reasons = Json::array();
        std::set<std::string> known;
        for (const auto& r : inventoryReasons(root)) {
            known.insert(r[0]);
            const Json* fam = famOf(r[0]);
            std::vector<Json> members;
            if (fam) members = pyIter(pyItem(*fam, "members"));
            Json x = Json::object();
            x["id"] = Json(r[0]);
            x["claim"] = Json(r[1]);
            x["before"] = Json(r[2]);
            x["after"] = Json(statusAfter(members));
            x["entries"] = listed(r[0]);
            x["p1_named"] = fam ? pyItem(*fam, "p1_named") : Json::array();
            reasons.push(x);
        }
        std::vector<std::string> counted;
        for (const auto& [f, x] : fams) {
            bool contrary = false, holds = false;
            for (const auto& m : pyIter(pyItem(x, "members"))) {
                contrary = contrary || pyEqual(pyGet(m, "outcome"), Json("contrary"));
                const Json& id = pyItem(m, "id");
                if (id.isString() && level.count(id.asString()))
                    holds = holds || pyTruthy(pyGet(level.at(id.asString()), "rule_holds"));
            }
            if (!contrary && holds) counted.push_back(f);
        }
        std::set<std::string> named;
        for (const auto& e : in.entries.list) {
            for (const auto& r : e.moves) named.insert(r);
            if (e.family) named.insert(*e.family);
        }
        Json unknown = Json::array();
        for (const auto& r : named) {
            if (known.count(r)) continue;
            Json ids = Json::array();
            for (const auto& e : in.entries.list)
                if (std::find(e.moves.begin(), e.moves.end(), r) != e.moves.end() || (e.family && *e.family == r))
                    ids.push(Json(e.id));
            Json u = Json::object();
            u["id"] = Json(r);
            u["entries"] = ids;
            unknown.push(u);
        }
        const Json& threshold = pyItem(pyItem(ft, "round_level"), "threshold");
        Json round = Json::object();
        round["count"] = Json(static_cast<std::int64_t>(counted.size()));
        round["threshold"] = threshold;
        if (!threshold.isNumber()) internal("TypeError: '>=' not supported for the round-level threshold");
        round["met"] = Json(static_cast<double>(counted.size()) >= threshold.asDouble());
        round["reasons"] = strList(counted);
        Json t = Json::object();
        t["schema"] = Json(kClaimSchema);
        t["rules_sha256"] = Json(in.rules);
        t["reasons"] = reasons;
        t["unknown_reasons"] = unknown;
        t["round_level"] = round;
        return t;
    } catch (const PyError& e) {
        internal(e.type + ": " + e.text);
    }
}

std::string claimTableMd(const Json& t) {
    auto c = [](const Json& v) { return cell(v.type() == Json::Type::Double ? Json(pyFormatG(v.asDouble(), "%.6g")) : v); };
    const Json& rl = t["round_level"];
    std::vector<std::string> lines = {
        "# Round 6 claim table", "",
        "Rendered by `python -I scripts/experiments/evidence.py claims table` from family-table.json, the frozen "
        "claim-table rules (sha256 `" + pyStr(t["rules_sha256"]) + "`) and the inventory. Do not edit.",
        "",
        "Round level: " + pyStr(rl["count"]) + " reasons newly backed on the round-level Holm (threshold " +
            pyStr(rl["threshold"]) + ", " + (pyTruthy(rl["met"]) ? "met" : "not met") + ").",
        "", "| reason | claim | before | after | entries | counted with p = 1 |", "|---|---|---|---|---|---|"};
    for (const auto& r : t["reasons"].asArray()) {
        Json ids = Json::array(), p1 = Json::array();
        for (const auto& e : r["entries"].asArray()) ids.push(e["id"]);
        for (const auto& p : r["p1_named"].asArray()) p1.push(p["id"]);
        lines.push_back("| " + pyStr(r["id"]) + " | " + c(r["claim"]) + " | " + c(r["before"]) + " | " + pyStr(r["after"]) +
                        " | " + c(ids) + " | " + c(p1) + " |");
    }
    static const char* cols[] = {"id", "role", "weight", "family", "moves", "outcome", "p_raw", "adjusted_p",
                                 "support_rule", "reason"};
    std::string head = "| reason |", rule = "|";
    for (const char* k : cols) head += std::string(" ") + k + " |";
    for (std::size_t i = 0; i < std::size(cols) + 1; ++i) rule += "---|";
    lines.insert(lines.end(), {"", "## Entries", "", head, rule});
    for (const auto& r : t["reasons"].asArray())
        for (const auto& e : r["entries"].asArray()) {
            std::string l = "| " + pyStr(r["id"]) + " |";
            for (const char* k : cols) l += " " + c(e[k]) + " |";
            lines.push_back(l);
        }
    const auto& unknown = t["unknown_reasons"].asArray();
    if (!unknown.empty()) {
        lines.insert(lines.end(), {"", "## Unknown reasons", ""});
        for (const auto& u : unknown) {
            std::string j;
            for (const auto& x : u["entries"].asArray()) j += (j.empty() ? "" : ", ") + pyStr(x);
            lines.push_back("- " + pyStr(u["id"]) + ": " + j);
        }
    }
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out + "\n";
}

}  // namespace mgevidence
