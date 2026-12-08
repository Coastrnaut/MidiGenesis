// MG-973: see hb_claims_root.h.
#include "hb_claims_root.h"

#include "files.h"
#include "hb_pipeline_root.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numeric>
#include <system_error>

namespace hb::claims {

const char* const kRule = "holm_p < 0.05 and hl_shift(a - b) > 0";
const char* const kRules = "docs/lab/engineering/rounds/round6/claim-table-rules.md";
const char* const kResults = "docs/lab/engineering/rounds/round6/results";

namespace {
const char* const kExperiments = "docs/lab/round6/experiments-r6.md";
const char* const kFrozen = "scripts/experiments/frozen.json";

std::string lf(const std::string& s) {
    std::string o;
    o.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}

std::string two(int n) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d", n);
    return buf;
}

std::string joined(const std::vector<std::string>& v, const std::string& sep) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : sep) + x;
    return s;
}

// A JSON string literal (the texts written here are ASCII).
std::string q(const std::string& s) {
    std::string o = "\"";
    for (char ch : s) {
        if (ch == '"' || ch == '\\') o += '\\';
        o += ch;
    }
    return o + "\"";
}
}  // namespace

const std::vector<std::pair<std::string, std::vector<std::string>>>& inventory() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> v = {
        {"C01", {"both", "experiment-missing", "software-missing", "both"}}, {"C02", {"none", "literature-only"}}};
    return v;
}

std::vector<std::string> inventoryTypes() {
    std::vector<std::string> out;
    for (const auto& [c, types] : inventory()) out.insert(out.end(), types.begin(), types.end());
    return out;
}

std::string rulesSha256(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / kRules, ec)) return "";
    return mgh::sha256Hex(lf(mgh::readBytes(root / kRules)));
}

void freezeRules(const fs::path& root) {
    mgh::writeBytes(root / kFrozen, "{\"claim_table_rules\": {\"path\": " + q(kRules) + ", \"sha256\": " +
                                        q(rulesSha256(root)) + "}}");
}

std::string plant(const fs::path& root, const fs::path& source, const std::vector<Spec>& specs,
                  const std::map<int, Result>& results, const std::optional<std::string>& rulesText) {
    std::vector<std::string> blocks;
    for (const auto& s : specs) {
        std::vector<std::string> lines = {"## E" + two(s.n), "", "**Planted entry " + std::to_string(s.n) + "**", "",
                                          "- **Evidence weight**: " + s.weight, "- **Claim family (Holm)**: " + s.family,
                                          "- **Claim reasons it may move**: " +
                                              (s.moves.empty() ? std::string("none") : joined(s.moves, ", "))};
        if (!s.rule.empty()) lines.push_back("- **Support predicate**: " + s.rule);
        blocks.push_back(joined(lines, "\n"));
    }
    const std::string exp = "# Experiments\n\n" + joined(blocks, "\n\n") + "\n";
    mgh::writeBytes(root / kExperiments, exp);
    std::vector<std::string> inv = {"# Inventory", ""};
    for (const auto& [claim, types] : inventory()) {
        inv.push_back("### " + claim + " - Planted claim " + claim);
        inv.push_back("");
        inv.push_back("| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |");
        inv.push_back("|---|---|---|---|---|---|---|");
        for (std::size_t i = 0; i < types.size(); ++i)
            inv.push_back("| R" + std::to_string(i + 1) + " | says | does `a\\|b` | gap | open | " + types[i] + " | - |");
        inv.push_back("");
    }
    mgh::writeBytes(root / "docs/lab/round6/inventory.md", joined(inv, "\n"));
    std::string rules;
    if (rulesText) {
        rules = *rulesText;
    } else {
        try {
            rules = lf(mgh::readBytes(source / kRules));
        } catch (const std::exception& e) {
            return std::string("repository rules unreadable: ") + e.what();
        }
    }
    mgh::writeBytes(root / kRules, rules);
    freezeRules(root);
    const auto texts = hb::entryTexts(exp);
    for (const auto& [n, r] : results) {
        const auto spec = std::find_if(specs.begin(), specs.end(), [n = n](const Spec& s) { return s.n == n; });
        const std::string id = "E" + two(n);
        const auto text = texts.find(id);
        if (spec == specs.end() || text == texts.end()) return "result for an unplanted entry " + id;
        std::string family = spec->family;
        std::string lower = family;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        const bool none = family.empty() || lower.rfind("none", 0) == 0 || family == "-";
        if (!none) family = family.substr(0, family.find(' '));
        std::string res = "{\"entry\": " + q(id) + ", \"entry_sha256\": " + q(mgh::sha256Hex(text->second)) +
                          ", \"weight\": " + q(spec->weight) + ", \"family\": " + (none ? std::string("null") : q(family)) +
                          ", \"outcome\": " + q(r.outcome) + ", \"primary\": {\"p_raw\": " +
                          (r.p.empty() ? std::string("null") : r.p) + "}";
        if (!r.reason.empty()) res += ", \"reason\": " + q(r.reason);
        res += "}";
        const fs::path folder = root / kResults / ("E-" + two(n));
        mgh::writeBytes(folder / "result.json", res);
        mgh::writeBytes(folder / "manifest.json", "{\"outcome\": " + q(r.outcome) + "}");
    }
    return "";
}

std::map<std::string, std::string> resultHashes(const fs::path& root) {
    std::map<std::string, std::string> out;
    for (const auto& [rel, sha] : hb::digest(root / kResults)) out[std::string(kResults) + "/" + rel] = sha;
    return out;
}

std::string rulesScenario(const fs::path& root, const fs::path& source) {
    const std::vector<Spec> specs = {
        {1, "contrast", "C01-R1", {"C01-R1"}, kRule},  {2, "contrast", "C01-R2", {"C01-R2"}, kRule},
        {3, "contrast", "C01-R2", {"C01-R2"}, kRule},  {4, "contrast", "C01-R3", {"C01-R3"}, kRule},
        {5, "contrast", "C01-R3", {"C01-R3"}, kRule},  {6, "contrast", "C01-R4", {"C01-R4"}, kRule},
        {7, "contrast", "C01-R4", {"C01-R4"}, kRule},  {8, "contrast", "C02-R1", {"C02-R1"}, kRule},
        {9, "contrast", "C02-R1", {"C02-R1"}, kRule},  {10, "census", "none", {"C09-R9"}, ""}};
    const std::map<int, Result> results = {
        {1, {"support", "0.001", ""}},  {2, {"support", "0.001", ""}}, {3, {"contrary", "0.01", ""}},
        {4, {"null", "0.4", ""}},       {5, {"null", "0.7", ""}},      {6, {"support", "0.04", ""}},
        {7, {"null", "0.5", ""}},       {8, {"not_run", "", "freeze_mismatch"}},
        {9, {"not_estimable", "", "no paired units"}}, {10, {"support", "", ""}}};
    return plant(root, source, specs, results);
}

EvidenceRun run(const Bins& bins, const std::vector<std::string>& args) {
    std::vector<std::string> a = {"claims"};
    a.insert(a.end(), args.begin(), args.end());
    return hb::runEvidence(bins, a, {}, {}, 120.0);
}

Both writeBoth(const Bins& bins, const fs::path& root, const fs::path& out) {
    Both b;
    const auto a = run(bins, {"holm", "--root", root.string(), "--out", out.string()});
    const auto t = run(bins, {"table", "--root", root.string(), "--out", out.string()});
    if (a.code() != 0 || t.code() != 0) {
        b.error = "claims failed: " + a.r.err + t.r.err;
        return b;
    }
    try {
        b.ft = mgh::parseJson(mgh::readBytes(out / "family-table.json"));
        b.t = mgh::parseJson(mgh::readBytes(out / "claim-table.json"));
    } catch (const std::exception& e) {
        b.error = std::string("claims output unreadable: ") + e.what();
    }
    return b;
}

std::vector<double> refHolm(const std::vector<double>& ps) {
    const std::size_t m = ps.size();
    std::vector<std::size_t> order(m);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return ps[a] < ps[b] || (ps[a] == ps[b] && a < b);
    });
    std::vector<double> adj(m, 0.0);
    double best = 0.0;
    for (std::size_t rank = 0; rank < m; ++rank) {
        const std::size_t i = order[rank];
        best = std::max(best, std::min(1.0, static_cast<double>(m - rank) * ps[i]));
        adj[i] = best;
    }
    return adj;
}

fs::path fresh(const fs::path& tmp, const std::string& name) {
    const fs::path d = tmp / name;
    mgtest::removeTree(d);
    std::error_code ec;
    fs::create_directories(d, ec);
    return d;
}

double num(const mgh::JsonValue* v) {
    if (!v || v->kind != mgh::JsonValue::Kind::Number) return std::numeric_limits<double>::quiet_NaN();
    try {
        return std::stod(v->text);
    } catch (const std::exception&) {
        return std::numeric_limits<double>::quiet_NaN();
    }
}

bool same(const mgh::JsonValue& a, const mgh::JsonValue& b) {
    using K = mgh::JsonValue::Kind;
    if (a.kind == K::Number && b.kind == K::Number) return num(&a) == num(&b);
    if (a.kind != b.kind) return false;
    switch (a.kind) {
        case K::Null: return true;
        case K::Bool: return a.boolean == b.boolean;
        case K::String: return a.text == b.text;
        case K::Array:
            if (a.items.size() != b.items.size()) return false;
            for (std::size_t i = 0; i < a.items.size(); ++i)
                if (!same(a.items[i], b.items[i])) return false;
            return true;
        case K::Object:
            if (a.members.size() != b.members.size()) return false;
            for (const auto& [k, v] : a.members) {
                const auto it = b.members.find(k);
                if (it == b.members.end() || !same(v, it->second)) return false;
            }
            return true;
        default: return false;
    }
}

bool same(const mgh::JsonValue* a, const std::string& json) {
    if (!a) return false;
    try {
        return same(*a, mgh::parseJson(json));
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace hb::claims
