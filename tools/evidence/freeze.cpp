// See freeze.h. Function names follow freeze.py (check, write, registry, registry_problems, result_p_problems).
#include "freeze.h"

#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/analysis/py_json.h"

#include <algorithm>
#include <charconv>
#include <regex>
#include <set>
#include <utility>

namespace mgevidence {

namespace {

constexpr double kLevel = 0.05;  // Holm alpha of the confirmatory families and BH q of the exploratory ones
const char* const kUnitsField = "Units, sample size and power or precision";
const char* const kConfigurations[] = {"release", "core-release", "fp-fast-probe"};
const char* const kSpace = " \t\n\r\f\v\x1c\x1d\x1e\x1f";  // str.strip() / str.split() over ASCII

const mg::Json& get(const mg::Json& o, std::string_view key) { return o[key]; }

std::string strip(const std::string& s) {
    const auto b = s.find_first_not_of(kSpace);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(kSpace) - b + 1);
}

std::string lower(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }

bool isWord(char c) {
    const auto u = static_cast<unsigned char>(c);
    return (u >= '0' && u <= '9') || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '_';
}

// Python's `$` without re.M also matches before one final "\n".
bool matchPy(const std::string& s, const std::regex& re) {
    if (std::regex_match(s, re)) return true;
    return !s.empty() && s.back() == '\n' && std::regex_match(s.substr(0, s.size() - 1), re);
}

// truthiness of a JSON value as Python sees the loaded object
bool truthy(const mg::Json& v) {
    switch (v.type()) {
        case mg::Json::Type::Null: return false;
        case mg::Json::Type::Bool: return v.asBool();
        case mg::Json::Type::Int: return v.asInt() != 0;
        case mg::Json::Type::Double: return v.asDouble() != 0.0;
        case mg::Json::Type::String: return !v.asString().empty();
        default: return v.size() > 0;
    }
}

std::string pyStr(const mg::Json& v) { return mg::analysis::pyjson::str(v); }
std::string pyStr(const std::optional<std::string>& v) { return v ? *v : "None"; }

std::vector<std::string> listOf(const std::string& value) {  // freeze._list
    const std::string v = strip(value);
    std::vector<std::string> out;
    if (v.empty() || startsWith(lower(v), "none")) return out;
    std::size_t start = 0;
    for (;;) {
        const auto c = v.find(',', start);
        const std::string t = strip(v.substr(start, c == std::string::npos ? std::string::npos : c - start));
        if (!t.empty()) out.push_back(t);
        if (c == std::string::npos) return out;
        start = c + 1;
    }
}

std::string joinComma(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return s;
}

std::optional<std::string> field(const std::map<std::string, std::string>& f, const std::string& k) {
    auto it = f.find(k);
    if (it == f.end()) return std::nullopt;
    return it->second;
}

// `(?<![\w-])c(?![\w-])` over ASCII neighbours
bool hasWord(const std::string& text, const std::string& c) {
    for (auto at = text.find(c); at != std::string::npos; at = text.find(c, at + 1)) {
        const bool before = at > 0 && (isWord(text[at - 1]) || text[at - 1] == '-');
        const std::size_t end = at + c.size();
        const bool after = end < text.size() && (isWord(text[end]) || text[end] == '-');
        if (!before && !after) return true;
    }
    return false;
}

FreezeEntry makeEntry(const std::string& id, const std::string& text, std::optional<std::string> indexSha) {
    static const std::regex fieldRe("- \\*\\*([^\\n]+?)\\*\\*: ([^\\n]*)");
    FreezeEntry e;
    for (const auto& line : splitLf(text)) {
        std::smatch m;
        if (std::regex_match(line, m, fieldRe)) e.fields[strip(m[1].str())] = strip(m[2].str());
    }
    const std::string family = strip(field(e.fields, "Claim family (Holm)").value_or(""));
    const std::string build = field(e.fields, "Build configuration per arm").value_or("");
    e.id = id;
    e.text = text;
    e.sha256 = sha256(text);
    e.indexSha256 = std::move(indexSha);
    e.weight = strip(field(e.fields, "Evidence weight").value_or(""));
    if (!(family.empty() || startsWith(lower(family), "none") || family == "-"))
        e.family = family.substr(0, family.find_first_of(kSpace));
    e.moves = listOf(field(e.fields, "Claim reasons it may move").value_or(""));
    e.methods = listOf(field(e.fields, "Methods (R6-127 ids)").value_or(""));
    const std::string fb = strip(field(e.fields, "Fallback method").value_or(""));
    if (!fb.empty()) e.fallback = fb;
    const std::string sr = strip(field(e.fields, "Support predicate").value_or(""));
    if (!sr.empty()) e.supportRule = sr;
    for (const char* c : kConfigurations)
        if (hasWord(build, c)) e.configurations.push_back(c);
    if (e.configurations.empty()) e.configurations.push_back("release");
    for (const char* k : {"supported", "null", "contrary"})
        e.paper[k] = field(e.fields, std::string("Back to the paper if ") + k);
    e.margin = marginOf(e.paper["null"]);
    e.confirmatory = e.weight == "contrast";
    return e;
}

std::optional<mg::Json> readJsonFile(const fs::path& p, const char* label) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    const auto b = readBytes(p);
    std::string why;
    std::optional<mg::Json> j = b ? parseJson(*b, &why) : std::nullopt;
    if (!j) throw EvidenceError(kExitValidation, "evidence.validation.json", std::string(label) + ": invalid JSON " + why);
    return j;
}

std::optional<std::string> rulesSha256(const fs::path& root) {
    std::error_code ec;
    if (!fs::is_regular_file(root / pathFromUtf8(kRulesFile), ec)) return std::nullopt;
    const auto t = readTextLf(root / pathFromUtf8(kRulesFile));
    if (!t) return std::nullopt;
    return sha256(*t);
}

std::vector<std::string> registryProblems(const fs::path& root, const mg::Json& frozen, const FreezeLoad& l) {
    const mg::Json& rec = get(frozen, "multiplicity_registry");
    if (!truthy(rec)) return {std::string(kMultiplicityFile) + ": not recorded in " + kFrozenFile};
    const std::string text = multiplicityText(multiplicityRegistry(l));
    std::vector<std::string> out;
    const fs::path p = root / pathFromUtf8(kMultiplicityFile);
    std::error_code ec;
    const auto have = fs::is_regular_file(p, ec) ? readTextLf(p) : std::nullopt;
    if (!have || *have != text)
        out.push_back(std::string(kMultiplicityFile) +
                      ": differs from the registry regenerated from the entries (never hand-edited)");
    const std::string got = sha256(text);
    const mg::Json& devs = get(rec, "deviations");
    const bool devOk = truthy(devs) && devs.isArray() && get(devs.asArray().back(), "new") == mg::Json(got);
    if (!(get(rec, "sha256") == mg::Json(got)) && !devOk)
        out.push_back(std::string(kMultiplicityFile) + ": sha256 " + got + " != frozen " + pyStr(get(rec, "sha256")) +
                      " and no deviation entry names it");
    return out;
}

std::vector<std::string> orderedIds(std::vector<std::string> ids) {
    std::stable_sort(ids.begin(), ids.end(),
                     [](const std::string& a, const std::string& b) { return entryNumber(a) < entryNumber(b); });
    return ids;
}

// write_registry: (exit, messages); mutates frozen and writes the registry file unless refused.
FreezeWrite writeRegistry(const fs::path& root, mg::Json& frozen, const FreezeLoad& l,
                          const std::vector<std::string>& added) {
    const mg::Json reg = multiplicityRegistry(l);
    const std::string text = multiplicityText(reg);
    const std::optional<mg::Json> oldReg = readJsonFile(root / pathFromUtf8(kMultiplicityFile), kMultiplicityFile);
    const std::string got = sha256(text);
    const bool recNone = get(frozen, "multiplicity_registry").isNull();
    const mg::Json rec = get(frozen, "multiplicity_registry");
    auto isAdded = [&](const std::string& id) { return std::find(added.begin(), added.end(), id) != added.end(); };
    if (truthy(rec) && !(get(rec, "sha256") == mg::Json(got))) {
        const mg::Json& devs = get(rec, "deviations");
        const bool devOk = truthy(devs) && devs.isArray() && get(devs.asArray().back(), "new") == mg::Json(got);
        if (added.empty() && !devOk)
            return {kExitRefused, {std::string(kMultiplicityFile) + ": regenerated sha256 " + got + " != frozen " +
                                   pyStr(get(rec, "sha256")) +
                                   "; a post-freeze test addition or move needs a deviation entry; refused"}};
        const mg::Json none;
        const mg::Json& oldRows = oldReg ? get(*oldReg, "entries") : none;
        if (oldRows.isObject())
            for (const auto& [eid, row] : oldRows.asObject())
                if (!isAdded(eid) && !(get(get(reg, "entries"), eid) == row))
                    return {kExitRefused,
                            {std::string(kMultiplicityFile) + ": row of recorded entry " + eid + " would change; refused"}};
        const mg::Json& oldFams = oldReg ? get(*oldReg, "families") : none;
        if (oldFams.isObject())
            for (const auto& [fid, fam] : oldFams.asObject()) {
                const mg::Json& now = get(get(get(reg, "families"), fid), "members");
                const mg::Json& was = get(fam, "members");
                if (!was.isArray()) continue;
                for (const auto& m : was.asArray()) {
                    const bool kept = now.isArray() && std::find(now.asArray().begin(), now.asArray().end(), m) !=
                                                           now.asArray().end();
                    if (!kept)
                        return {kExitRefused,
                                {std::string(kMultiplicityFile) + ": family " + fid + " would lose a member; refused"}};
                }
            }
    }
    const fs::path p = root / pathFromUtf8(kMultiplicityFile);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!writeBytes(p, text))
        throw EvidenceError(kExitIo, "evidence.io.write", std::string("cannot write ") + kMultiplicityFile);
    if (recNone) {
        mg::Json r = mg::Json::object();
        r["path"] = mg::Json(kMultiplicityFile);
        r["sha256"] = mg::Json(got);
        r["deviations"] = mg::Json::array();
        frozen["multiplicity_registry"] = r;
        return {kExitOk, {"recorded the multiplicity registry"}};
    }
    if (!added.empty() && !(get(rec, "sha256") == mg::Json(got))) {
        frozen["multiplicity_registry"]["sha256"] = mg::Json(got);
        return {kExitOk, {"recorded the multiplicity registry with the new entries"}};
    }
    return {kExitOk, {}};
}

}  // namespace

const FreezeEntry* FreezeLoad::find(const std::string& id) const {
    for (const auto& e : entries)
        if (e.id == id) return &e;
    return nullptr;
}

FreezeLoad loadFreezeEntries(const fs::path& root) {
    const auto text = readTextLf(root / pathFromUtf8(kExperimentsFile));
    if (!text) throw EvidenceError(kExitIo, "evidence.io.read", std::string("cannot read ") + kExperimentsFile);
    static const std::regex row("\\| \\[(E[0-9]+)\\]\\(#e[0-9]+\\) \\|[^\\n]*\\| `([0-9a-f]{64})` \\|[ \\t\\r\\f\\v]*");
    static const std::regex head("## (E[0-9]+)[ \\t\\r\\f\\v]*");
    FreezeLoad l;
    std::vector<std::string> order;
    for (const auto& line : splitLf(*text)) {
        std::smatch m;
        if (std::regex_match(line, m, row)) l.index[m[1].str()] = m[2].str();
        if (std::regex_match(line, m, head) && std::find(order.begin(), order.end(), m[1].str()) == order.end())
            order.push_back(m[1].str());
    }
    const auto texts = entryTexts(*text);
    for (const auto& id : order) {
        auto it = l.index.find(id);
        l.entries.push_back(makeEntry(id, texts.at(id),
                                      it == l.index.end() ? std::nullopt : std::optional<std::string>(it->second)));
    }
    return l;
}

// MARGIN = \bmargin\b[^0-9\n]{0,12}?(\d+(?:\.\d+)?|\.\d+) (re.I), counted in code points; the first positive match.
std::optional<double> marginOf(const std::optional<std::string>& text) {
    if (!text) return std::nullopt;
    const std::string& s = *text;
    auto digit = [&](std::size_t i) { return i < s.size() && s[i] >= '0' && s[i] <= '9'; };
    auto number = [&](std::size_t i) -> std::size_t {  // end of the number at i, or npos
        std::size_t j = i;
        if (digit(j)) {
            while (digit(j)) ++j;
            if (j < s.size() && s[j] == '.' && digit(j + 1)) {
                ++j;
                while (digit(j)) ++j;
            }
            return j;
        }
        if (j < s.size() && s[j] == '.' && digit(j + 1)) {
            ++j;
            while (digit(j)) ++j;
            return j;
        }
        return std::string::npos;
    };
    std::size_t pos = 0;
    while (pos + 6 <= s.size()) {
        const std::size_t at = pos;
        if (lower(s.substr(at, 6)) != "margin" || (at > 0 && isWord(s[at - 1])) ||
            (at + 6 < s.size() && isWord(s[at + 6]))) {
            ++pos;
            continue;
        }
        std::size_t p = at + 6;
        std::size_t end = std::string::npos;
        for (int k = 0; k <= 12; ++k) {
            end = number(p);
            if (end != std::string::npos) break;
            if (k == 12 || p >= s.size() || s[p] == '\n' || digit(p)) break;
            ++p;
            while (p < s.size() && (static_cast<unsigned char>(s[p]) & 0xC0) == 0x80) ++p;
        }
        if (end == std::string::npos) {
            ++pos;
            continue;
        }
        double v = 0;
        std::from_chars(s.data() + p, s.data() + end, v);
        if (v > 0) return v;
        pos = end;
    }
    return std::nullopt;
}

std::vector<std::string> entryFamilyProblems(const FreezeEntry& e) {
    static const std::regex familyId("C[0-9][0-9]-R[0-9]+");
    static const std::regex pWord("\\b(?:p|p_\\w+|\\w+_p)\\b");
    std::vector<std::string> out;
    if (e.confirmatory) {
        if (!e.family) out.push_back("contrast entry without a claim family");
        else if (!matchPy(*e.family, familyId))
            out.push_back("claim family " + *e.family + " is not a claim-reason id (Cxx-Rn)");
        else if (std::find(e.moves.begin(), e.moves.end(), *e.family) == e.moves.end())
            out.push_back("claim family " + *e.family + " is not among its moves (" +
                          (e.moves.empty() ? std::string("none") : joinComma(e.moves)) + ")");
    } else if (e.family) {
        out.push_back("claim family " + *e.family + " on a " + (e.weight.empty() ? "non-contrast" : e.weight) +
                      " entry (no inferential p)");
    }
    std::vector<std::string> words;
    const std::string sr = e.supportRule.value_or("");
    for (std::sregex_iterator it(sr.begin(), sr.end(), pWord), end; it != end; ++it) words.push_back(it->str());
    if (words.size() > 1)
        out.push_back("support predicate names " + std::to_string(words.size()) + " p-values (" + joinComma(words) +
                      "); the primary has exactly one");
    return out;
}

std::optional<std::string> entryMarginProblem(const FreezeEntry& e) {
    static const std::regex na("^[ \\t\\n\\r\\f\\v]*(?:n/a|not applicable)\\b", std::regex::icase);
    const std::string null = strip(e.paper.count("null") ? e.paper.at("null").value_or("") : "");
    if (e.confirmatory && !null.empty() && !std::regex_search(null, na, std::regex_constants::match_continuous) &&
        !e.margin)
        return "null branch names no equivalence margin (margin <number>, unit of the primary estimate)";
    return std::nullopt;
}

mg::Json multiplicityRegistry(const FreezeLoad& l) {
    mg::Json fams = mg::Json::object();
    mg::Json rows = mg::Json::object();
    std::vector<std::string> ids;
    for (const auto& e : l.entries) ids.push_back(e.id);
    auto strs = [](const std::vector<std::string>& v) {
        mg::Json a = mg::Json::array();
        for (const auto& s : v) a.push(mg::Json(s));
        return a;
    };
    auto opt = [](const std::optional<std::string>& v) { return v ? mg::Json(*v) : mg::Json(); };
    for (const auto& eid : orderedIds(ids)) {
        const FreezeEntry& e = *l.find(eid);
        std::vector<std::string> keys;
        if (e.confirmatory && e.family) {
            keys.push_back(eid + ".primary");
            if (!fams.contains(*e.family)) {
                mg::Json f = mg::Json::object();
                f["kind"] = mg::Json("confirmatory");
                f["correction"] = mg::Json("holm");
                f["alpha"] = mg::Json(kLevel);
                f["members"] = mg::Json::array();
                fams[*e.family] = f;
            }
            fams[*e.family]["members"].push(mg::Json(keys[0]));
            mg::Json x = mg::Json::object();
            x["kind"] = mg::Json("exploratory");
            x["correction"] = mg::Json("bh");
            x["q"] = mg::Json(kLevel);
            x["member_prefix"] = mg::Json(eid + ".secondary.");
            fams[eid + ":exploratory"] = x;
        }
        mg::Json r = mg::Json::object();
        r["weight"] = mg::Json(e.weight);
        r["family"] = keys.empty() ? mg::Json() : opt(e.family);
        r["moves"] = strs(e.moves);
        r["methods"] = strs(e.methods);
        r["fallback"] = opt(e.fallback);
        r["support_rule"] = opt(e.supportRule);
        r["keys"] = strs(keys);
        rows[eid] = r;
    }
    mg::Json reg = mg::Json::object();
    reg["schema"] = mg::Json(kMultiplicitySchema);
    reg["source"] = mg::Json(kExperimentsFile);
    reg["families"] = fams;
    reg["entries"] = rows;
    return reg;
}

std::string multiplicityText(const mg::Json& reg) { return dumps(reg, Form::Pretty); }

std::vector<std::string> freezeCheck(const fs::path& root, std::size_t* entryCount) {
    const auto frozen = readJsonFile(root / pathFromUtf8(kFrozenFile), kFrozenFile);
    if (!frozen) return {std::string(kFrozenFile) + " missing"};
    const FreezeLoad l = loadFreezeEntries(root);
    if (entryCount) *entryCount = l.entries.size();
    std::set<std::string> idSet;
    for (const auto& [id, sha] : l.index) idSet.insert(id);
    for (const auto& e : l.entries) idSet.insert(e.id);
    std::vector<std::string> out;
    const mg::Json& frozenEntries = get(*frozen, "entries");
    for (const auto& eid : orderedIds(std::vector<std::string>(idSet.begin(), idSet.end()))) {
        const FreezeEntry* e = l.find(eid);
        if (!e) {
            out.push_back(eid + ": in the Index but no entry text");
            continue;
        }
        if (e->indexSha256 != e->sha256)
            out.push_back(eid + ": entry sha256 " + e->sha256 + " != Index " + pyStr(e->indexSha256));
        if (!(get(frozenEntries, eid) == mg::Json(e->sha256)))
            out.push_back(eid + ": entry sha256 " + e->sha256 + " != frozen " + pyStr(get(frozenEntries, eid)));
    }
    const auto got = rulesSha256(root);
    const mg::Json& want = get(get(*frozen, "claim_table_rules"), "sha256");
    if (!got) out.push_back(std::string(kRulesFile) + " missing");
    else if (!(want == mg::Json(*got)))
        out.push_back(std::string(kRulesFile) + ": sha256 " + *got + " != frozen " + pyStr(want));
    for (auto& p : registryProblems(root, *frozen, l)) out.push_back(std::move(p));
    return out;
}

FreezeWrite freezeWrite(const fs::path& root, std::size_t* entryCount) {
    std::optional<mg::Json> read = readJsonFile(root / pathFromUtf8(kFrozenFile), kFrozenFile);
    mg::Json frozen;
    if (read && truthy(*read)) {
        frozen = *read;
    } else {
        frozen = mg::Json::object();
        frozen["schema"] = mg::Json(kFrozenSchema);
        frozen["runner_version"] = mg::Json(kRunnerVersion);
        frozen["entries"] = mg::Json::object();
        frozen["claim_table_rules"]["path"] = mg::Json(kRulesFile);
        frozen["claim_table_rules"]["sha256"] = mg::Json();
    }
    if (!get(frozen, "entries").isObject())
        throw EvidenceError(kExitValidation, "evidence.validation.frozen", std::string(kFrozenFile) + ": no entries object");
    const FreezeLoad l = loadFreezeEntries(root);
    if (entryCount) *entryCount = l.entries.size();
    std::vector<std::string> msgs, added;
    for (const auto& e : l.entries) {
        const mg::Json old = get(get(frozen, "entries"), e.id);
        if (e.indexSha256 != e.sha256)
            return {kExitRefused, {e.id + ": entry sha256 " + e.sha256 + " != Index " + pyStr(e.indexSha256) + "; not frozen"}};
        if (!old.isNull() && !(old == mg::Json(e.sha256)))
            return {kExitRefused, {e.id + ": frozen hash " + pyStr(old) + " would change to " + e.sha256 +
                                   "; refused (add-only)"}};
        if (old.isNull()) {
            auto family = entryFamilyProblems(e);  // MG-709 (recorded entries are never re-judged)
            if (auto m = entryMarginProblem(e)) family.push_back(*m);  // MG-708
            if (!family.empty()) return {kExitRefused, {e.id + ": " + family[0] + "; not frozen"}};
            const std::string units = field(e.fields, kUnitsField).value_or("");
            // MG-705: power below 0.8 is refused unless labelled precision-only with a target half-width
            if (auto problem = mg::xstats::freezeProblem(
                    mg::xstats::sizeEntry(units, mg::xstats::kPowerReps, mg::xstats::kPowerSeed, false)))
                return {kExitRefused, {e.id + ": " + *problem + "; not frozen"}};
            frozen["entries"][e.id] = mg::Json(e.sha256);
            added.push_back(e.id);
            msgs.push_back("added " + e.id);
        }
    }
    const auto got = rulesSha256(root);
    if (get(frozen, "claim_table_rules").isNull()) {
        frozen["claim_table_rules"]["path"] = mg::Json(kRulesFile);
        frozen["claim_table_rules"]["sha256"] = mg::Json();
    }
    if (got) {
        const mg::Json have = get(get(frozen, "claim_table_rules"), "sha256");
        if (!have.isNull() && !(have == mg::Json(*got)))
            return {kExitRefused, {std::string(kRulesFile) + ": frozen hash " + pyStr(have) + " would change to " + *got +
                                   "; refused (add-only)"}};
        if (have.isNull()) {
            frozen["claim_table_rules"]["sha256"] = mg::Json(*got);
            msgs.push_back("recorded claim-table rules");
        }
    }
    frozen["claim_table_rules"]["path"] = mg::Json(kRulesFile);
    FreezeWrite reg = writeRegistry(root, frozen, l, added);
    if (reg.exit != kExitOk) return reg;
    for (auto& m : reg.messages) msgs.push_back(std::move(m));
    frozen["schema"] = mg::Json(kFrozenSchema);
    const fs::path p = root / pathFromUtf8(kFrozenFile);
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    if (!writeBytes(p, dumps(frozen, Form::Pretty)))
        throw EvidenceError(kExitIo, "evidence.io.write", std::string("cannot write ") + kFrozenFile);
    return {kExitOk, msgs};
}

std::optional<mg::Json> readFrozen(const fs::path& root) {
    return readJsonFile(root / pathFromUtf8(kFrozenFile), kFrozenFile);
}
std::optional<std::string> claimRulesSha256(const fs::path& root) { return rulesSha256(root); }
std::vector<std::string> multiplicityProblems(const fs::path& root, const mg::Json& frozen, const FreezeLoad& l) {
    return registryProblems(root, frozen, l);
}

std::vector<std::string> resultPProblems(const mg::Json& result, const std::string& entryId, const mg::Json& registry) {
    static const std::regex adjusted("holm|adjust|fdr|q_value", std::regex::icase);
    static const std::regex catalogArm("catalog:[a-z][a-z0-9 -]*");  // C30(a) narrowing pending (see freeze.h)
    static const std::regex pWord("\\b(?:p|p_\\w+|\\w+_p)\\b");
    static const std::regex registeredP("(?:primary\\.p_raw|secondaries\\.[0-9]+\\.p_raw)");
    std::vector<std::string> out, primaryP;
    const bool keyed = truthy(get(get(get(registry, "entries"), entryId), "keys"));
    auto visit = [&](const std::string& path, const std::string& k, const mg::Json& v) {
        if (std::regex_search(k, adjusted) && !matchPy(k, catalogArm)) {
            out.push_back(path + ": adjusted value is not recorded by the runner (raw p only; adjustment runs in R6-090)");
        } else if (std::regex_match(k, pWord) && v.isNumber()) {
            if (startsWith(path, "primary.")) primaryP.push_back(path);
            if (!(keyed && matchPy(path, registeredP))) out.push_back(path + ": p-value without a registry key");
        }
    };
    std::function<void(const mg::Json&, const std::string&)> walk = [&](const mg::Json& o, const std::string& path) {
        if (o.isObject()) {
            for (const auto& [k, v] : o.asObject()) {
                visit(path + k, k, v);
                walk(v, path + k + ".");
            }
        } else if (o.isArray()) {
            for (std::size_t i = 0; i < o.asArray().size(); ++i) walk(o.asArray()[i], path + std::to_string(i) + ".");
        }
    };
    walk(result, "");
    if (primaryP.size() > 1)
        out.push_back("primary carries " + std::to_string(primaryP.size()) + " p-values (" + joinComma(primaryP) +
                      "); exactly one is registered");
    const mg::Json& secs = get(result, "secondaries");
    if (secs.isArray())
        for (std::size_t i = 0; i < secs.asArray().size(); ++i) {
            const mg::Json& s = secs.asArray()[i];
            if (s.isObject() && get(s, "p_raw").isNumber() && !get(s, "id").isString())
                out.push_back("secondaries." + std::to_string(i) + ".p_raw: secondary p-value without an id");
        }
    return out;
}

}  // namespace mgevidence
