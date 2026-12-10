// MG-913: the MGL diagnostic taxonomy of scripts/experiments/corpus.py (MG-739, R6-172). Reads only the diagnostic
// fields of the loader's records plus the P1 refusal rows and writes codes, locators and counts; never message, MGL,
// prompt or reply text. A canary in a read field refuses the run (corpus.unredacted), naming record and field only.
#include <algorithm>
#include <regex>
#include <set>

#include "corpus_util.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/analysis/py_json.h"
#include "midigenesis/core/project.h"

namespace mg::analysis::corpus {

using namespace detail;

namespace {

constexpr const char* kTaxonomySchema = "midigenesis.r6.mgl_error_taxonomy.v1";
const char* const kCanaries[] = {"MG739-CANARY-UNREDACTED", "sk-ant-"};
const char* const kStageFields[] = {"reasons", "reason", "errors", "warnings", "findings"};
const char* const kClasses[] = {"with_diagnostics", "without_diagnostics", "unreadable"};
#define MG_CORPUS_CODE "[a-z][a-z0-9_]*(?:\\.[a-z0-9_]+)+"

const std::regex& codeRe() {
    static const std::regex r(MG_CORPUS_CODE);
    return r;
}
const std::regex& lintRe() {
    static const std::regex r("^(" MG_CORPUS_CODE ") \\| (\\d+):(\\d+) \\|");
    return r;
}
const std::regex& compilerRe() {
    static const std::regex r("(\\d+):(\\d+): (?:error|warning|note) (" MG_CORPUS_CODE "):");
    return r;
}
const std::regex& p1CodeRe() {  // the multiplication sign as its UTF-8 bytes
    static const std::regex r("`(" MG_CORPUS_CODE ")`(?: \xC3\x97(\\d+))?(?: \\(lines? (\\d+(?:-\\d+)?)\\))?");
    return r;
}
const std::regex& dateRe() {
    static const std::regex r("\\d{4}-\\d{2}-\\d{2}");
    return r;
}

const Json& guard(const Json& text, const std::string& rid, const std::string& field) {
    if (text.isString())
        for (const char* c : kCanaries)
            if (text.asString().find(c) != std::string::npos)
                fail("corpus.unredacted", "record " + rid + " field " + field + " holds an unredacted canary string; nothing written");
    return text;
}

Json diag(const std::string& code, const Json& locator, const std::string& field) {
    Json d = Json::object();
    d["code"] = code;
    d["locator"] = locator;
    d["field"] = field.substr(0, field.find('['));
    return d;
}

// (code, locator) of one diagnostic string.
bool parseLine(const std::string& text, std::string& code, std::string& loc) {
    std::smatch m;
    if (std::regex_search(text, m, lintRe())) {
        code = m[1].str();
        loc = m[2].str() + ":" + m[3].str();
        return true;
    }
    if (std::regex_search(text, m, compilerRe())) {
        code = m[3].str();
        loc = m[1].str() + ":" + m[2].str();
        return true;
    }
    return false;
}

std::vector<std::pair<std::string, Json>> stageStrings(const Json& body) {
    std::vector<std::pair<std::string, Json>> out;
    for (const char* key : kStageFields) {
        const Json v = body[key];
        if (v.isArray()) {
            for (std::size_t i = 0; i < v.size(); ++i) out.push_back({std::string(key) + "[" + std::to_string(i) + "]", v.asArray()[i]});
        } else if (!v.isNull()) {
            out.push_back({key, v});
        }
    }
    const Json rev = body["revised"];
    if (rev.isObject() && !rev["reason"].isNull()) out.push_back({"revised.reason", rev["reason"]});
    return out;
}

// Diagnostics of (field, value) pairs; returns the count of strings without a parsable code.
std::int64_t diagnosticsOf(const std::vector<std::pair<std::string, Json>>& items, const std::string& rid, Json& diags) {
    std::int64_t uncoded = 0;
    for (const auto& [field, item] : items) {
        if (item.isObject()) {
            for (const char* k : {"code", "message", "line", "column"}) guard(item[k], rid, field + "." + k);
            if (item["code"].isString() && std::regex_match(item["code"].asString(), codeRe())) {
                Json loc;
                if (item["line"].isInt()) loc = pyStr(item["line"]) + ":" + (item.contains("column") ? pyStr(item["column"]) : std::string("0"));
                diags.push(diag(item["code"].asString(), loc, field));
            }
            continue;
        }
        if (!item.isString()) continue;
        guard(item, rid, field);
        std::string code, loc;
        if (parseLine(item.asString(), code, loc)) diags.push(diag(code, Json(loc), field));
        else if (!strip(item.asString()).empty()) ++uncoded;
    }
    return uncoded;
}

Json attempt(const std::string& id, const std::string& source, const std::string& kind, const Json& provider, const Json& label,
             const std::string& grade) {
    Json a = Json::object();
    a["id"] = id;
    a["source"] = source;
    a["kind"] = kind;
    a["provider"] = provider;
    a["label"] = label;
    a["grade"] = grade;
    a["turn"] = "first";
    a["next"] = Json();
    a["diagnostics"] = Json::array();
    a["class"] = "without_diagnostics";
    a["uncoded"] = 0;
    return a;
}

std::vector<Json> p1Records(const fs::path& path) {
    const std::string text = readTextLf(path);
    std::smatch dm;
    const Json date = std::regex_search(text, dm, dateRe()) ? Json(dm[0].str()) : Json();
    std::vector<Json> out;
    std::string heading;
    bool inTable = false;
    for (const auto& line : splitLines(text)) {
        if (line.rfind("## ", 0) == 0) {
            heading = line.substr(3);
            inTable = false;
        } else if (line.rfind("| run | plan |", 0) == 0) {
            inTable = true;
        } else if (inTable && line.rfind("|", 0) == 0 && line.rfind("|---", 0) != 0) {
            std::string s = strip(line);
            std::size_t lo = 0, hi = s.size();
            while (lo < hi && s[lo] == '|') ++lo;
            while (hi > lo && s[hi - 1] == '|') --hi;
            s = s.substr(lo, hi - lo);
            std::vector<std::string> cells;
            std::size_t start = 0;
            for (std::size_t i = 0; i <= s.size(); ++i)
                if (i == s.size() || s[i] == '|') {
                    cells.push_back(strip(s.substr(start, i - start)));
                    start = i + 1;
                }
            const std::string name = cells[0];
            const std::string plan = cells.size() > 1 ? cells[1] : std::string();
            const auto nameWords = splitWs(name);
            const std::string rid = "p1:" + (nameWords.empty() ? std::string() : nameWords[0]);
            guard(Json(plan), rid, "plan");
            const auto hw = splitWs(heading);
            std::string word;
            if (!heading.empty() && !hw.empty()) {
                word = hw[0];
                for (char& ch : word)
                    if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
            }
            const Json provider = word == "qwen" ? Json("local") : word == "claude" ? Json("claude") : word.empty() ? Json() : Json(word);
            static const std::regex parenRe("\\(([^,)]*)");
            std::smatch pm;
            Json model;
            if (std::regex_search(heading, pm, parenRe) && pm[1].str().find('/') != std::string::npos) model = strip(pm[1].str());
            std::smatch hm;
            const Json hdate = std::regex_search(heading, hm, dateRe()) ? Json(hm[0].str()) : date;
            Json diags = Json::array();
            if (plan.rfind("**refused**", 0) == 0) {
                for (std::sregex_iterator it(plan.begin(), plan.end(), p1CodeRe()), end; it != end; ++it) {
                    const auto& m = *it;
                    const int times = m[2].matched ? std::stoi(m[2].str()) : 1;
                    const Json loc = m[3].matched ? Json("lines " + m[3].str()) : Json();
                    for (int i = 0; i < times; ++i) diags.push(diag(m[1].str(), loc, "plan"));
                }
            }
            static const std::regex repRe("after (\\d+) repair turns?");
            std::smatch rm;
            const bool repair = std::regex_search(plan, rm, repRe) && std::stoll(rm[1].str()) >= 1;
            Json a = attempt(rid, "p1-results", "p1_row", provider,
                             Json("recorded " + (truthy(model) ? model.asString() : std::string("unrecorded-model")) + " " + pyStr(hdate)), "bindable");
            a["turn"] = repair ? "repair" : "first";
            a["diagnostics"] = diags;
            a["class"] = diags.size() ? "with_diagnostics" : "without_diagnostics";
            out.push_back(a);
        } else if (inTable && line.rfind("|", 0) != 0) {
            inTable = false;
        }
    }
    return out;
}

std::vector<Json> attemptsOf(const Corpus& c) {
    std::map<std::pair<std::string, std::string>, std::string> byFile;  // (source, file) -> stage id
    for (const auto& r : c.records)
        if (r["kind"].asString() == "stage") byFile[{r["source"].asString(), r["file"].asString()}] = r["id"].asString();
    static const std::regex turnRe("(.+)\\.turn(\\d+)\\.refused");
    std::vector<Json> out;
    for (const auto& r : c.records) {
        const std::string id = r["id"].asString(), kind = r["kind"].asString();
        Json a = attempt(id, r["source"].asString(), kind, orElse(r["provider"], Json("unrecorded")), r["label"],
                         r["grade"].asString() == "bindable" ? std::string("bindable") : "unbindable:" + pyStr(r["reason"]));
        if (kind == "cell" || kind == "call") {
            auto it = c.raw.find(id);
            const Json raw = it == c.raw.end() ? Json() : it->second.first;
            if (!raw.isObject()) {
                a["class"] = "unreadable";
            } else {
                Json diags = Json::array();
                a["uncoded"] = Json(diagnosticsOf({{"error", raw["error"]}}, id, diags));
                a["diagnostics"] = diags;
                a["turn"] = raw["repairs"].isInt() && raw["repairs"].asInt() >= 1 ? "repair" : "first";
            }
        } else if (kind == "stage") {
            const std::string file = r["file"].asString();
            Json body;
            try {
                auto parsed = Json::parse(readTextLf((c.root / pathOf(file)).lexically_normal()));
                if (parsed.ok()) body = parsed.value();
            } catch (const CorpusError& e) {
                if (e.code == "corpus.holdout_path") throw;
            }
            if (!body.isObject()) {
                a["class"] = "unreadable";
            } else {
                Json diags = Json::array();
                a["uncoded"] = Json(diagnosticsOf(stageStrings(body), id, diags));
                a["diagnostics"] = diags;
                const std::string name = file.substr(file.rfind('/') + 1);
                const std::string stem = name.substr(0, name.size() - 5);
                std::smatch m;
                if (std::regex_match(stem, m, turnRe)) {
                    const long long n = std::stoll(m[2].str());
                    a["turn"] = n == 1 ? "first" : "repair";
                    const std::string folder = file.substr(0, file.rfind('/'));
                    for (const std::string& cand : {m[1].str() + ".turn" + std::to_string(n + 1) + ".refused.json", m[1].str() + ".json"}) {
                        auto nx = byFile.find({r["source"].asString(), folder + "/" + cand});
                        if (nx != byFile.end()) {
                            a["next"] = nx->second;
                            break;
                        }
                    }
                }
                for (const auto& d : diags.asArray())
                    if (d["field"].asString() == "revised.reason") a["turn"] = "repair";
            }
        }
        if (a["class"].asString() != "unreadable" && a["diagnostics"].size()) a["class"] = "with_diagnostics";
        out.push_back(a);
    }
    return out;
}

std::string shown(const fs::path& path, const fs::path& root) {
    const fs::path r = path.lexically_normal().lexically_relative(root);
    if (!r.empty() && utf8Of(*r.begin()) != "..") return utf8Of(fs::path(r.generic_u8string()));
    return utf8Of(path.filename());
}

std::string provKey(const Json& p) { return p.isNull() ? std::string("null") : pyStr(p); }

constexpr const char* kTurnRules =
    "stage <S>.turn1.refused = first turn, turnN (N>1) = repair; its next turn is <S>.turn<N+1>.refused "
    "or the accepted <S>.json (an accepted stage, MGL text included, carries no diagnostic, so a code is removed); revised.reason = repair, final; cell/call error = repair when the row "
    "records repairs >= 1, else first, final; P1 refused row after N >= 1 repair turns = repair, final";
constexpr const char* kBasis =
    "recorded data only (R6-220 loader records plus the P1 refusal rows); 0 USD; no provider contacted; "
    "codes, locators and counts only; observational, feeds the fix ranking only, never a rate claim";

}  // namespace

Result<Json> taxonomy(const std::string& rootText, const std::string& sourcesPath, const std::string& registryPath, const std::string& p1Path) {
    try {
        const fs::path root = absoluteOf(rootText);
        guardPath(root);
        if (p1Path.empty()) fail("corpus.source", "the P1 results file was not given (a path or none)");
        const fs::path sources = sourcesPath.empty() ? (root / kSourcesFile).lexically_normal() : absoluteOf(sourcesPath);
        guardPath(sources);
        std::error_code ec;
        if (!fs::is_regular_file(sources, ec)) fail("corpus.source", "source list " + utf8Of(sources.filename()) + " not found");
        const Json list = readJson(sources);
        std::vector<std::string> missing;
        if (list["sources"].isArray())
            for (const auto& s : list["sources"].asArray()) {
                const fs::path p = (root / pathOf(pyStr(s["path"]))).lexically_normal();
                guardPath(p);
                if (!fs::exists(p, ec)) missing.push_back(pyStr(s["path"]));
            }
        if (!missing.empty())
            fail("corpus.source", std::to_string(missing.size()) + " listed source(s) absent from " + (rootText.empty() ? std::string(".") : rootText) +
                                      ": first " + missing[0]);
        const fs::path regPath = registryPath.empty() ? (root / kRegistryFile).lexically_normal() : absoluteOf(registryPath);
        guardPath(regPath);
        if (!fs::is_regular_file(regPath, ec)) fail("corpus.source", "registry " + utf8Of(regPath.filename()) + " not found");
        // MG-1019: a malformed registry is refused (corpus.registry, the file and the reason) instead of giving a
        // taxonomy with every code unknown.
        std::map<std::string, Json> reg;
        const std::string regName = utf8Of(regPath.filename());
        auto regParsed = Json::parse(readTextLf(regPath));
        if (!regParsed.ok()) fail("corpus.registry", regName + ": not valid JSON");
        const Json regDoc = regParsed.value();
        if (!regDoc.isObject() || !regDoc["codes"].isArray()) fail("corpus.registry", regName + ": no codes array");
        std::size_t regIndex = 0;
        for (const auto& code : regDoc["codes"].asArray()) {
            ++regIndex;
            if (!code.isObject() || !code["code"].isString())
                fail("corpus.registry", regName + ": codes[" + std::to_string(regIndex) + "] has no string code");
            reg[code["code"].asString()] = code;
        }
        auto loaded = load(rootText, sourcesPath.empty() ? utf8Of(sources) : sourcesPath);
        if (!loaded.ok()) fail(loaded.error().code, loaded.error().message);
        const Corpus& corpus = loaded.value();
        std::vector<Json> attempts = attemptsOf(corpus);
        const bool noP1 = p1Path == "none";
        const fs::path p1 = noP1 ? fs::path() : absoluteOf(p1Path);
        if (!noP1) {
            guardPath(p1);
            if (!fs::is_regular_file(p1, ec)) fail("corpus.source", "P1 results " + utf8Of(p1.filename()) + " not found");
            for (auto& a : p1Records(p1)) attempts.push_back(std::move(a));
        }
        std::map<std::string, const Json*> ids;
        for (const auto& a : attempts) ids[a["id"].asString()] = &a;
        struct Row {
            std::map<std::string, std::int64_t> first, repair;
            std::int64_t removed = 0, kept = 0, noNext = 0;
            std::set<std::string> attempts, locators;
        };
        std::map<std::string, Row> rows;
        std::int64_t uncoded = 0;
        for (const auto& a : attempts) {
            uncoded += a["uncoded"].asInt();
            const Json* nxt = nullptr;
            if (truthy(a["next"])) {
                auto it = ids.find(a["next"].asString());
                if (it != ids.end()) nxt = it->second;
            }
            std::set<std::string> nextCodes;
            if (nxt)
                for (const auto& d : (*nxt)["diagnostics"].asArray()) nextCodes.insert(d["code"].asString());
            for (const auto& d : a["diagnostics"].asArray()) {
                const std::string code = d["code"].asString();
                Row& row = rows[code];
                auto& turnMap = a["turn"].asString() == "repair" ? row.repair : row.first;
                ++turnMap[provKey(a["provider"])];
                if (!nxt) ++row.noNext;
                else if (nextCodes.count(code)) ++row.kept;
                else ++row.removed;
                row.attempts.insert(a["id"].asString());
                if (truthy(d["locator"])) row.locators.insert(pyStr(d["locator"]));
            }
        }
        auto mapJson = [](const std::map<std::string, std::int64_t>& m) {
            Json o = Json::object();
            for (const auto& [k, v] : m) o[k] = Json(v);
            return o;
        };
        Json codes = Json::array(), unregistered = Json::array(), families = Json::object();
        for (const auto& [code, row] : rows) {
            const std::int64_t n = row.removed + row.kept;
            std::int64_t occ = 0;
            for (const auto& [k, v] : row.first) occ += v;
            for (const auto& [k, v] : row.repair) occ += v;
            Json out = Json::object();
            out["code"] = code;
            out["first"] = mapJson(row.first);
            out["repair"] = mapJson(row.repair);
            out["removed"] = Json(row.removed);
            out["kept"] = Json(row.kept);
            out["no_next_turn"] = Json(row.noNext);
            out["n_removal"] = Json(n);
            out["removal_rate"] = n ? Json(pyjson::round(static_cast<double>(row.removed) / static_cast<double>(n), 6)) : Json();
            out["attempts"] = Json(static_cast<std::int64_t>(row.attempts.size()));
            out["occurrences"] = Json(occ);
            Json locs = Json::array();
            for (const auto& l : row.locators) locs.push(l);
            out["locators"] = locs;
            auto entry = reg.find(code);
            if (entry == reg.end()) {
                unregistered.push(out);
                continue;
            }
            const std::string fam = code.substr(0, code.rfind('.'));
            out["stage"] = entry->second["stage"];
            out["production"] = entry->second["rule"];
            out["severity"] = entry->second["severity"];
            out["family"] = fam;
            codes.push(out);
            Json& f = families[fam];
            if (!f.isObject()) {
                f = Json::object();
                f["codes"] = Json::array();
                f["occurrences"] = 0;
            }
            f["codes"].push(code);
            f["occurrences"] = Json(f["occurrences"].asInt() + occ);
        }
        auto by = [&](const char* key) {
            Json t = Json::object();
            for (const auto& a : attempts) {
                Json& cnt = t[pyStr(a[key])];
                if (!cnt.isObject()) {
                    cnt = Json::object();
                    for (const char* k : kClasses) cnt[k] = 0;
                }
                const std::string cls = a["class"].asString();
                cnt[cls] = Json(cnt[cls].asInt() + 1);
            }
            return t;
        };
        Json srcs = Json::object();
        for (const auto& [sid, src] : corpus.sources) {
            static const std::map<std::string, std::string> none;
            auto fit = corpus.files.find(sid);
            const auto& files = fit == corpus.files.end() ? none : fit->second;
            std::string text;
            for (const auto& [p, h] : files) text += p + " " + h + "\n";
            Json e = Json::object();
            e["path"] = src["path"];
            e["files"] = Json(static_cast<std::int64_t>(files.size()));
            e["files_sha256"] = sha256Hex(text);
            srcs[sid] = e;
        }
        Json inputs = Json::object();
        inputs["sources"] = srcs;
        Json regIn = Json::object();
        regIn["path"] = shown(regPath, root);
        regIn["sha256"] = sha256LfOf(regPath);
        regIn["codes"] = Json(static_cast<std::int64_t>(reg.size()));
        inputs["registry"] = regIn;
        if (noP1) {
            inputs["p1"] = Json();
        } else {
            Json p1In = Json::object();
            p1In["path"] = shown(p1, root);
            p1In["sha256"] = sha256LfOf(p1);
            inputs["p1"] = p1In;
        }
        Json records = Json::object();
        records["total"] = Json(static_cast<std::int64_t>(attempts.size()));
        records["loader_records"] = Json(static_cast<std::int64_t>(corpus.records.size()));
        Json byClass = Json::object();
        for (const char* k : kClasses) {
            std::int64_t n = 0;
            for (const auto& a : attempts) n += a["class"].asString() == k ? 1 : 0;
            byClass[k] = Json(n);
        }
        records["by_class"] = byClass;
        records["by_source"] = by("source");
        records["by_grade"] = by("grade");
        records["by_provider"] = by("provider");
        std::vector<std::string> unreadable;
        for (const auto& a : attempts)
            if (a["class"].asString() == "unreadable") unreadable.push_back(a["id"].asString());
        std::sort(unreadable.begin(), unreadable.end());
        Json ur = Json::array();
        for (const auto& u : unreadable) ur.push(u);
        records["unreadable"] = ur;
        records["uncoded_error_strings"] = Json(uncoded);
        Json doc = Json::object();
        doc["schema"] = kTaxonomySchema;
        doc["basis"] = kBasis;
        doc["inputs"] = inputs;
        doc["records"] = records;
        doc["codes"] = codes;
        doc["unregistered"] = unregistered;
        doc["families"] = families;
        doc["turn_rules"] = kTurnRules;
        return doc;
    } catch (const CorpusError& e) {
        return Result<Json>::fail(e.code, e.what());
    }
}

std::string taxonomyMarkdown(const Json& doc) {
    auto prov = [](const Json& d) {
        std::string s;
        for (const auto& [k, v] : d.asObject()) s += (s.empty() ? "" : ", ") + k + " " + pyStr(v);
        return s.empty() ? std::string("-") : s;
    };
    const Json& rec = doc["records"];
    std::vector<std::string> lines = {
        "# MGL diagnostic taxonomy of the recorded Round 5 attempts (MG-739, R6-172)", "",
        "Generated by `python -I scripts/experiments/corpus.py taxonomy`; do not edit by hand.", "",
        "Basis: " + doc["basis"].asString() + ".", "",
        "MG-286 cells store only the final error of an attempt, so their first-turn counts are a lower bound. "
        "Cells with small n are reported with their n.",
        "", "## Records", ""};
    std::string classes;
    for (const char* k : kClasses) {
        std::string label = k;
        for (char& ch : label)
            if (ch == '_') ch = ' ';
        classes += (classes.empty() ? "" : ", ") + label + " " + pyStr(rec["by_class"][k]);
    }
    lines.push_back("Total " + pyStr(rec["total"]) + " (" + pyStr(rec["loader_records"]) + " loader records plus P1 rows): " + classes +
                    "; error strings without a parsable code: " + pyStr(rec["uncoded_error_strings"]) + ".");
    lines.push_back("");
    lines.push_back("| group | with diagnostics | without | unreadable |");
    lines.push_back("|---|---|---|---|");
    for (const char* key : {"by_source", "by_grade", "by_provider"})
        for (const auto& [name, c] : rec[key].asObject())
            lines.push_back("| " + std::string(key + 3) + ": " + name + " | " + pyStr(c["with_diagnostics"]) + " | " + pyStr(c["without_diagnostics"]) +
                            " | " + pyStr(c["unreadable"]) + " |");
    std::string unreadable;
    for (const auto& u : rec["unreadable"].asArray()) unreadable += (unreadable.empty() ? "" : ", ") + u.asString();
    lines.insert(lines.end(), {"", "Unreadable records: " + (unreadable.empty() ? std::string("none") : unreadable) + ".", "", "## Codes (registered)", "",
                               "| code | stage | production | family | first turn | repair turn | removed / kept / no next turn | removal rate (n) |",
                               "|---|---|---|---|---|---|---|---|"});
    for (const auto& c : doc["codes"].asArray()) {
        const std::string rate = c["removal_rate"].isNull() ? std::string("-") : pyjson::fixed(c["removal_rate"].asDouble(), 3);
        lines.push_back("| `" + c["code"].asString() + "` | " + pyStr(c["stage"]) + " | " + pyStr(c["production"]) + " | " + pyStr(c["family"]) + " | " +
                        prov(c["first"]) + " | " + prov(c["repair"]) + " | " + pyStr(c["removed"]) + " / " + pyStr(c["kept"]) + " / " +
                        pyStr(c["no_next_turn"]) + " | " + rate + " (" + pyStr(c["n_removal"]) + ") |");
    }
    lines.insert(lines.end(), {"", "## Rule families", "", "| family | codes | occurrences |", "|---|---|---|"});
    for (const auto& [fam, f] : doc["families"].asObject()) {
        std::string cs;
        for (const auto& c : f["codes"].asArray()) cs += (cs.empty() ? "" : ", ") + c.asString();
        lines.push_back("| " + fam + " | " + cs + " | " + pyStr(f["occurrences"]) + " |");
    }
    lines.insert(lines.end(), {"", "## Unregistered codes", ""});
    if (doc["unregistered"].size()) {
        lines.push_back("| code | first turn | repair turn | removed / kept / no next turn |");
        lines.push_back("|---|---|---|---|");
        for (const auto& c : doc["unregistered"].asArray())
            lines.push_back("| `" + c["code"].asString() + "` | " + prov(c["first"]) + " | " + prov(c["repair"]) + " | " + pyStr(c["removed"]) + " / " +
                            pyStr(c["kept"]) + " / " + pyStr(c["no_next_turn"]) + " |");
    } else {
        lines.push_back("None: every observed code has a registry entry.");
    }
    const Json& inp = doc["inputs"];
    lines.insert(lines.end(), {"", "## Inputs", "", "Turn rules: " + doc["turn_rules"].asString() + ".", "",
                               "Registry `" + inp["registry"]["path"].asString() + "` sha256 `" + inp["registry"]["sha256"].asString() + "` (" +
                                   pyStr(inp["registry"]["codes"]) + " codes)."});
    if (truthy(inp["p1"])) lines.push_back("P1 results `" + inp["p1"]["path"].asString() + "` sha256 `" + inp["p1"]["sha256"].asString() + "`.");
    lines.insert(lines.end(), {"", "| source | path | files | files_sha256 |", "|---|---|---|---|"});
    for (const auto& [sid, s] : inp["sources"].asObject())
        lines.push_back("| " + sid + " | " + pyStr(s["path"]) + " | " + pyStr(s["files"]) + " | `" + s["files_sha256"].asString() + "` |");
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out + "\n";
}

}  // namespace mg::analysis::corpus
