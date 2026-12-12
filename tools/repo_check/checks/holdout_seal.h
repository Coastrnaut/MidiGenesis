#pragma once
// MG-866: shared pieces of the Round 6 sealed holdout check (holdout-sealed, MG-649 R6-245) used by fixture-manifest
// (MG-659 R6-004): the hash-file parser and renderer, the subset JSON-schema validator and sidecar validation, the
// instrument-path rule, git blob ids, and the main-checkout lookup from the .git file (gitdir, commondir) without
// starting a process. Port of tests/r6/holdout_sealed/check_holdout_sealed.py; header-only, portable standard C++20.
#include <algorithm>
#include <cctype>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "checks/release_util.h"
#include "helpers/py_json.h"
#include "repo_check.h"

namespace mg::repo_check::seal {

namespace fs = std::filesystem;

inline constexpr const char* kHashFile = "tests/fixtures/r6/holdout/sealed.sha256";
inline constexpr const char* kHoldoutDir = "tests/fixtures/r6/holdout/";
// The folder below out/ with the sealed files: checks know its name, only holdout-sealed reads file sizes and hashes there.
inline constexpr const char* kSharedHoldoutFolder = "r6-holdout";
inline constexpr const char* kUnsealFile = "tests/fixtures/r6/holdout/unseal.json";
inline constexpr const char* kSchemaFile = "tests/fixtures/r6/brief-targets.schema.json";
inline constexpr const char* kRecordFile = "tests/fixtures/records/MG-649/holdout-authoring.json";
inline constexpr const char* kIdMap = "docs/lab/engineering/rounds/round6/id-map.json";
inline constexpr const char* kSchemaId = "midigenesis.r6.brief_targets.v1";
inline constexpr const char* kRecordFormat = "midigenesis.r6.holdout_authoring.v1";
inline const std::vector<std::string> kTargets = {"tempo_bpm", "metre", "key", "length_bars", "sections"};
// COUNTS, in Python dict order
inline const std::vector<std::pair<std::string, int>> kCounts = {{"briefs", 30}, {"sidecars", 30}, {"songs", 12}};
inline constexpr const char* kCountsRepr = "{'briefs': 30, 'sidecars': 30, 'songs': 12}";
inline constexpr std::uintmax_t kScanMaxBytes = 1u << 20;
inline constexpr int kBatchLimit = 5;

using Entry = std::pair<std::string, std::string>;  // (sha256, relative path)

inline std::string sha256Hex(std::string_view b) { return rel::sha256Hex(b); }
// git's object id of a blob with these bytes (SHA-1 over 'blob <len>\0' + data).
inline std::string gitBlobId(std::string_view data) {
    std::string hdr = "blob " + std::to_string(data.size());
    hdr.push_back('\0');
    return rel::sha1Hex(hdr + std::string(data));
}

inline bool isHex(std::string_view s, std::size_t n) {
    if (s.size() != n) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

// PATH_RES: kind of a holdout path ("briefs", "sidecars", "songs") and its two-digit number, or nullopt.
inline std::optional<std::pair<std::string, std::string>> pathKind(std::string_view p) {
    auto dd = [](std::string_view s) { return s.size() == 2 && std::isdigit(static_cast<unsigned char>(s[0])) && std::isdigit(static_cast<unsigned char>(s[1])); };
    auto match = [&](std::string_view prefix, std::string_view suffix) -> std::optional<std::string> {
        if (p.size() != prefix.size() + 2 + suffix.size()) return std::nullopt;
        if (p.substr(0, prefix.size()) != prefix || p.substr(prefix.size() + 2) != suffix) return std::nullopt;
        const auto n = p.substr(prefix.size(), 2);
        if (!dd(n)) return std::nullopt;
        return std::string(n);
    };
    if (auto n = match("briefs/brief-", ".md")) return std::make_pair(std::string("briefs"), *n);
    if (auto n = match("sidecars/brief-", ".targets.json")) return std::make_pair(std::string("sidecars"), *n);
    if (auto n = match("songs/song-", ".mgl")) return std::make_pair(std::string("songs"), *n);
    return std::nullopt;
}

// Spec FR-007: instrument paths the authoring agent must not read.
inline bool isInstrumentPath(std::string_view path) {
    std::string p = py::replaceAll(std::string(path), "\\", "/");
    p = py::strip(p);
    const auto cut = p.find(" (");
    if (cut != std::string::npos) p = p.substr(0, cut);
    p = py::strip(p);
    while (p.rfind("./", 0) == 0) p = p.substr(2);
    const std::string low = py::lowerAscii(p);
    if (low == "docs/lab/round6/experiments-r6.md") return true;
    if (low.rfind("tests/fixtures/r6/", 0) == 0 && (low.rfind("tests/fixtures/r6/holdout/", 0) == 0 || low == kSchemaFile))
        return false;
    for (const char* pre : {"scripts/experiments/", "scripts/r6/", "src/analysis/", "src/evolution/", "tests/fixtures/r6/"})
        if (low.rfind(pre, 0) == 0) return true;
    if (low.rfind("src/", 0) == 0)
        for (const char* w : {"metric", "adherence", "theory"})
            if (low.find(w) != std::string::npos) return true;
    return false;
}

// ---------------------------------------------------------------------------------------------- 1. hash file

inline std::vector<std::string> splitLf(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == '\n') {
            out.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    return out;
}

inline std::string joinLf(const std::vector<std::string>& v) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) {
        if (i) out += '\n';
        out += v[i];
    }
    return out;
}

// \S+ on a whole string (Unicode whitespace as Python's str regex).
inline bool noSpaceNonEmpty(std::string_view s) {
    if (s.empty()) return false;
    for (char32_t c : py::codepoints(s))
        if (py::isSpace(c)) return false;
    return true;
}

inline std::vector<std::string> splitSlash(std::string_view s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= s.size(); ++i)
        if (i == s.size() || s[i] == '/') {
            out.emplace_back(s.substr(start, i - start));
            start = i + 1;
        }
    return out;
}

struct Parsed {
    std::vector<Entry> entries;
    std::optional<std::string> setHash;
    std::vector<std::string> errors;
};

inline Parsed parseHashFile(std::string_view text) {
    Parsed r;
    auto& errors = r.errors;
    const bool endsLf = !text.empty() && text.back() == '\n';
    const bool endsLfLf = text.size() >= 2 && text.substr(text.size() - 2) == "\n\n";
    if (!endsLf || endsLfLf) errors.push_back("hash file must end with exactly one LF");
    if (text.find('\r') != std::string_view::npos) errors.push_back("hash file contains CR characters");
    std::vector<std::string> lines;
    if (!text.empty()) {
        std::string_view t = text;
        while (!t.empty() && t.back() == '\n') t.remove_suffix(1);
        lines = splitLf(t);
    }
    if (lines.empty() || lines.back().empty()) {
        r.entries.clear();
        r.setHash.reset();
        errors.push_back("hash file is empty");
        return r;
    }
    const std::string& last = lines.back();
    const bool m = last.size() == 68 && last.rfind("set ", 0) == 0 && isHex(std::string_view(last).substr(4), 64);
    if (m) r.setHash = last.substr(4);
    else errors.push_back("last line must be 'set <sha256>'");
    const std::size_t n = m ? lines.size() - 1 : lines.size();
    for (std::size_t i = 0; i < n; ++i) {
        const std::string& line = lines[i];
        const bool ok = line.size() > 66 && isHex(std::string_view(line).substr(0, 64), 64) && line.substr(64, 2) == "  " &&
                        noSpaceNonEmpty(std::string_view(line).substr(66));
        if (!ok) {
            errors.push_back("line " + std::to_string(i + 1) + ": not '<sha256>  <relative path>': " + py::reprString(line));
            continue;
        }
        const std::string sha = line.substr(0, 64), path = line.substr(66);
        bool dotdot = false;
        for (const auto& part : splitSlash(path))
            if (part == "..") dotdot = true;
        if (path.find('\\') != std::string::npos || path.rfind("/", 0) == 0 || path.find(':') != std::string::npos || dotdot)
            errors.push_back("line " + std::to_string(i + 1) + ": path must be relative with forward slashes: " + path);
        r.entries.emplace_back(sha, path);
    }
    std::vector<std::string> paths;
    for (const auto& e : r.entries) paths.push_back(e.second);
    if (!std::is_sorted(paths.begin(), paths.end())) errors.push_back("file lines are not sorted by path");
    if (std::set<std::string>(paths.begin(), paths.end()).size() != paths.size()) errors.push_back("duplicate path in hash file");
    std::set<std::string> shas;
    for (const auto& e : r.entries) shas.insert(e.first);
    if (shas.size() != r.entries.size()) errors.push_back("duplicate hash in hash file");
    std::map<std::string, std::set<std::string>> kinds;
    for (const auto& k : kCounts) kinds[k.first];
    for (const auto& p : paths) {
        if (auto k = pathKind(p)) kinds[k->first].insert(k->second);
        else errors.push_back("unexpected holdout path: " + p);
    }
    int total = 0;
    for (const auto& [kind, want] : kCounts) {
        total += want;
        if (static_cast<int>(kinds[kind].size()) != want)
            errors.push_back(kind + ": " + std::to_string(kinds[kind].size()) + " files, expected " + std::to_string(want));
    }
    if (kinds["briefs"] != kinds["sidecars"]) errors.push_back("every brief needs the sidecar with the same number");
    if (static_cast<int>(r.entries.size()) != total)
        errors.push_back(std::to_string(r.entries.size()) + " file lines, expected " + std::to_string(total));
    if (r.setHash) {
        const std::vector<std::string> fileLines(lines.begin(), lines.end() - 1);
        const std::string recomputed = sha256Hex(joinLf(fileLines));
        if (recomputed != *r.setHash)
            errors.push_back("set hash does not recompute (recorded " + *r.setHash + ", computed " + recomputed + ")");
    }
    return r;
}

// Contract format for (sha, path) pairs (stable sort by path).
inline std::string renderHashFile(std::vector<Entry> entries) {
    std::stable_sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.second < b.second; });
    std::vector<std::string> fileLines;
    for (const auto& e : entries) fileLines.push_back(e.first + "  " + e.second);
    const std::string setHash = sha256Hex(joinLf(fileLines));
    fileLines.push_back("set " + setHash);
    return joinLf(fileLines) + "\n";
}

// ---------------------------------------------------------------------------------------------- 2. schema, sidecars

inline bool listHasStr(const py::Value& v, std::string_view s) {
    if (!v.isArr()) return false;
    for (const auto& x : v.items())
        if (x.isStr() && x.str() == s) return true;
    return false;
}

inline std::vector<std::string> checkSchemaDoc(const py::Value& schema) {
    std::vector<std::string> errors;
    if (!schema.isObj()) return {"schema is not a JSON object"};
    const py::Value s = schema.get("$schema", py::Value::string(""));
    if (py::str(s).find("2020-12") == std::string::npos) errors.push_back("schema must declare JSON Schema draft 2020-12");
    const py::Value req = schema.get("required", py::Value::array());
    const py::Value props = schema.get("properties", py::Value::object());
    for (const auto& t : kTargets) {
        if (!listHasStr(req, t)) errors.push_back("schema does not require target " + t);
        const py::Value* tp = props.isObj() ? props.find(t) : nullptr;
        if (!tp || !tp->isObj()) {
            errors.push_back("schema has no property " + t);
            continue;
        }
        const py::Value treq = tp->get("required", py::Value::array());
        if (!(listHasStr(treq, "value") && listHasStr(treq, "stated_in_text")))
            errors.push_back("target " + t + " must require value and stated_in_text");
        const py::Value tprops = tp->get("properties", py::Value::object());
        const py::Value sit = tprops.get("stated_in_text", py::Value::object());
        const py::Value type = sit.get("type");
        if (!(type.isStr() && type.str() == "boolean")) errors.push_back("target " + t + ": stated_in_text must be boolean");
    }
    return errors;
}

inline std::vector<std::string> checkSchemaFile(const fs::path& path) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return {"schema missing: " + utf8(path.filename())};
    const auto text = py::readText(path);
    std::string err;
    const auto schema = text ? py::loads(*text, &err) : std::nullopt;
    if (!schema) return {"schema is not valid JSON: " + err};
    return checkSchemaDoc(*schema);
}

inline bool typeOk(std::string_view t, const py::Value& v) {
    if (t == "object") return v.isObj();
    if (t == "array") return v.isArr();
    if (t == "string") return v.isStr();
    if (t == "integer") return v.isInt();
    if (t == "number") return v.isInt() || v.isFloat();
    if (t == "boolean") return v.isBool();
    return false;
}

// re.search(pattern, value) for the schema's patterns (ECMAScript is equivalent for them).
inline bool patternSearch(const std::string& pattern, const std::string& value) {
    try {
        return std::regex_search(value, std::regex(pattern, std::regex::ECMAScript));
    } catch (const std::regex_error&) {
        return false;
    }
}

// Subset of JSON Schema used by brief-targets.schema.json (type, const, enum, pattern, minimum, maximum, minItems,
// items, required, properties, additionalProperties false).
inline std::vector<std::string> validate(const py::Value& value, const py::Value& schema, const std::string& where = "$") {
    std::vector<std::string> errors;
    const py::Value* t = schema.find("type");
    if (t && t->truthy() && !typeOk(t->str(), value)) return {where + ": expected " + t->str()};
    if (const py::Value* c = schema.find("const"); c && !py::eq(value, *c)) errors.push_back(where + ": must equal " + py::repr(*c));
    if (const py::Value* e = schema.find("enum")) {
        bool in = false;
        for (const auto& x : e->items())
            if (py::eq(value, x)) in = true;
        if (!in) errors.push_back(where + ": not one of " + py::str(*e));
    }
    if (const py::Value* p = schema.find("pattern"); p && value.isStr() && !patternSearch(p->str(), value.str()))
        errors.push_back(where + ": does not match " + p->str());
    if (const py::Value* m = schema.find("minimum"); m && value.isNumber() && value.real() < m->real())
        errors.push_back(where + ": below " + py::str(*m));
    if (const py::Value* m = schema.find("maximum"); m && value.isNumber() && value.real() > m->real())
        errors.push_back(where + ": above " + py::str(*m));
    if (value.isArr()) {
        const py::Value* mi = schema.find("minItems");
        if (static_cast<double>(value.items().size()) < (mi ? mi->real() : 0.0))
            errors.push_back(where + ": fewer than " + py::str(*mi) + " items");
        if (const py::Value* items = schema.find("items"))
            for (std::size_t i = 0; i < value.items().size(); ++i) {
                auto sub = validate(value.items()[i], *items, where + "[" + std::to_string(i) + "]");
                errors.insert(errors.end(), sub.begin(), sub.end());
            }
    }
    if (value.isObj()) {
        if (const py::Value* req = schema.find("required"))
            for (const auto& r : req->items())
                if (r.isStr() && !value.contains(r.str())) errors.push_back(where + ": missing " + r.str());
        const py::Value* props = schema.find("properties");
        const py::Value* ap = schema.find("additionalProperties");
        for (std::size_t i = 0; i < value.keys().size(); ++i) {
            const std::string& k = value.keys()[i];
            if (props && props->contains(k)) {
                auto sub = validate(value.values()[i], *props->find(k), where + "." + k);
                errors.insert(errors.end(), sub.begin(), sub.end());
            } else if (ap && ap->isBool() && !ap->boolean()) {
                errors.push_back(where + ": unexpected key " + k);
            }
        }
    }
    return errors;
}

inline std::vector<std::string> validateSidecar(const py::Value& doc, const py::Value& schema, const std::string& stem) {
    auto errors = validate(doc, schema);
    if (!errors.empty()) return errors;
    if (!(doc["brief_id"].isStr() && doc["brief_id"].str() == stem))
        errors.push_back("brief_id " + py::str(doc["brief_id"]) + " differs from file stem " + stem);
    long long total = 0;
    for (const auto& s : doc["sections"]["value"].items()) total += s["bars"].integer();
    if (total != doc["length_bars"]["value"].integer())
        errors.push_back("length_bars " + py::str(doc["length_bars"]["value"]) + " differs from the section sum " +
                         std::to_string(total));
    return errors;
}

// rel.split("/")[-1].split(".")[0]
inline std::string stemOf(std::string_view rel) {
    const auto slash = rel.rfind('/');
    std::string base(slash == std::string_view::npos ? rel : rel.substr(slash + 1));
    return base.substr(0, base.find('.'));
}

// ---------------------------------------------------------------------------------------------- main checkout

// Python's main_checkout(repo): the parent of `git rev-parse --git-common-dir`, read from the .git entry without a
// process. A .git folder: the checkout itself. A .git file `gitdir: X`: X's `commondir` file (relative to X) names the
// common dir, else X is it. Anything else: the repository itself (Python's fallback when git fails).
inline fs::path mainCheckout(const fs::path& repo) {
    std::error_code ec;
    const fs::path dotgit = repo / ".git";
    if (fs::is_directory(dotgit, ec)) return repo;
    const auto text = py::readText(dotgit);
    if (!text) return repo;
    std::string line = py::strip(*text);
    if (line.rfind("gitdir:", 0) != 0) return repo;
    fs::path gitdir = pathFromUtf8(py::strip(line.substr(7)));
    if (gitdir.is_relative()) gitdir = repo / gitdir;
    fs::path common = gitdir;
    if (const auto cd = py::readText(gitdir / "commondir")) {
        fs::path c = pathFromUtf8(py::strip(*cd));
        common = c.is_relative() ? gitdir / c : c;
    }
    common = fs::weakly_canonical(common, ec).lexically_normal();
    std::string s = common.generic_string();
    while (s.size() > 3 && s.back() == '/') s.pop_back();
    return pathFromUtf8(s).parent_path();
}

}  // namespace mg::repo_check::seal
